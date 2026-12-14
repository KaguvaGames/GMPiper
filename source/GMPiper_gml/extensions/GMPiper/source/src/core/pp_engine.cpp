#include "pp_engine.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <map>
#include <mutex>

namespace gpp
{
    namespace
    {
        using Clock = std::chrono::steady_clock;
        double ms_since(Clock::time_point t) { return std::chrono::duration<double, std::milli>(Clock::now() - t).count(); }

        struct Voice
        {
            VoiceInfo info;
            VoiceOptions options;
            VoiceSource source;
            VoiceCallback callback;
            bool gone = false; // freed while it was loading
            // from here: written by step() before the voice is ready
            VoiceConfig config;
            VoiceGraphs graphs; // the ONNX bytes are dropped after loading
            std::unique_ptr<Model> models[2];
            std::map<int, float> gain; // by speaker
        };

        struct Utterance
        {
            UtteranceInfo info;
            std::shared_ptr<Voice> voice;
            SpeakOptions options;
            std::string text;
            AudioCallback callback;
            bool cancel = false;
            Clock::time_point asked, sounding;
            bool started = false;
            Script script;
            std::size_t sentence = 0;
            std::unique_ptr<SentenceJob> job;
            bool timed = false;
            std::vector<std::int16_t> audio;
            std::vector<PhoneTime> phones;
            std::vector<WordTime> words;
        };

        std::mutex g_lock;       // everything below
        std::mutex g_error_lock; // the last error
        std::string g_error;
        std::map<int, std::shared_ptr<Voice>> g_voices;
        std::map<int, std::shared_ptr<Utterance>> g_utterances;
        int g_next_voice = 1, g_next_utterance = 1;
        std::uint64_t g_seed = 0;
        std::function<void()> g_wake;
        std::shared_ptr<const UserDictionary> g_dictionary;

        constexpr float kLoudness = 0.1f; // -20 dB: what a voice's speech is brought to

        bool over(State s) { return s != State::Waiting && s != State::Speaking; }

        void wake()
        {
            std::function<void()> f;
            {
                const std::lock_guard<std::mutex> hold(g_lock);
                f = g_wake;
            }
            if (f) f();
        }

        std::shared_ptr<Voice> voice_of(int v)
        {
            const std::lock_guard<std::mutex> hold(g_lock);
            const auto it = g_voices.find(v);
            return it == g_voices.end() ? nullptr : it->second;
        }
        std::shared_ptr<Utterance> utterance_of(int u)
        {
            const std::lock_guard<std::mutex> hold(g_lock);
            const auto it = g_utterances.find(u);
            return it == g_utterances.end() ? nullptr : it->second;
        }

        float limit(float x)
        {
            const float a = std::fabs(x);
            if (a <= 0.7f) return x;
            const float y = 0.7f + 0.28f * std::tanh((a - 0.7f) / 0.28f);
            return x < 0 ? -y : y;
        }

        // How loud the speaking parts are
        float speech_level(const std::vector<float>& a, int rate)
        {
            const std::size_t n = static_cast<std::size_t>(std::max(1, rate / 50));
            std::vector<double> power;
            double top = 0;
            for (std::size_t i = 0; i + n <= a.size(); i += n)
            {
                double p = 0;
                for (std::size_t k = 0; k < n; ++k) p += static_cast<double>(a[i + k]) * a[i + k];
                power.push_back(p / static_cast<double>(n));
                top = std::max(top, power.back());
            }
            double sum = 0;
            std::size_t count = 0;
            for (double p : power)
                if (p > top * 0.01)
                {
                    sum += p;
                    ++count;
                }
            return count ? static_cast<float>(std::sqrt(sum / static_cast<double>(count))) : 0.0f;
        }

        // One model run. false: the job failed
        bool advance(Voice& v, SentenceJob& job, std::vector<float>& audio)
        {
            std::vector<Tensor> in, out;
            const int which = job.request(in, out);
            std::string why;
            if (!v.models[which]->run(in, out, why))
            {
                if (which == 0 && job.retry()) return true;
                job.fail(why);
                return false;
            }
            job.accept(out, audio);
            return job.error().empty();
        }

        // Says a few syllables for nobody: the first run of a network is slow, and voices differ a lot in loudness
        std::string measure(Voice& v, int speaker)
        {
            const std::u32string t = U"mˈana nˈomo sˈela, dˈami";
            Sentence s;
            s.phones = t;
            s.word.assign(t.size(), -1);
            SynthOptions o;
            o.speaker = speaker;
            SentenceJob job(v.config, v.graphs, s, o);
            std::vector<float> a;
            for (int k = 0; k < 200 && !job.done(); ++k)
                if (!advance(v, job, a)) return job.error();
            for (float x : a)
                if (!std::isfinite(x)) return "the voice gives broken audio";
            const float level = speech_level(a, v.config.sample_rate);
            v.gain[speaker] = level > 1e-5f ? std::min(8.0f, std::max(0.2f, kLoudness / level)) : 1.0f;
            return "";
        }

        void load(const std::shared_ptr<Voice>& v)
        {
            const auto t0 = Clock::now();
            std::int32_t status = Ok;
            std::string why = Runtime::open();
            if (!why.empty()) status = RuntimeMissing;
            else
            {
                std::string onnx, json;
                why = v->source(onnx, json, status);
                if (why.empty()) why = read_config(json, v->config);
                if (why.empty())
                {
                    v->graphs = prepare_voice(reinterpret_cast<const std::uint8_t*>(onnx.data()), onnx.size());
                    why = v->graphs.error;
                }
                std::string().swap(onnx);
                if (why.empty()) v->models[0] = Runtime::load(v->graphs.encoder, v->options.threads, why);
                std::string().swap(v->graphs.encoder);
                if (why.empty() && v->graphs.split) v->models[1] = Runtime::load(v->graphs.decoder, v->options.threads, why);
                std::string().swap(v->graphs.decoder);
                if (v->options.accent >= 0) v->config.accent = static_cast<Accent>(v->options.accent);
                if (why.empty()) why = measure(*v, 0);
                if (!why.empty() && status == Ok) status = LoadFailed;
            }
            VoiceInfo info;
            VoiceCallback callback;
            {
                const std::lock_guard<std::mutex> hold(g_lock);
                VoiceInfo& i = v->info;
                i.ready = status == Ok;
                i.status = status;
                i.error = why;
                i.language = v->config.language;
                i.espeak = v->config.espeak;
                i.quality = v->config.quality;
                i.accent = static_cast<std::int32_t>(v->config.accent);
                i.sample_rate = v->config.sample_rate;
                i.speakers = v->config.speakers;
                i.streams = v->graphs.split;
                i.has_timings = !v->graphs.durations.empty();
                i.load_ms = ms_since(t0);
                info = i;
                v->source = nullptr;
                callback = std::move(v->callback);
                v->callback = nullptr;
                if (v->gone) callback = nullptr;
            }
            if (status != Ok) engine::fail(status, why);
            if (callback) callback(info);
        }

        void event(const std::shared_ptr<Utterance>& u, Event type, std::int64_t first, std::int64_t count)
        {
            if (!u->callback) return;
            AudioEvent e;
            e.type = type;
            e.utterance = u->info.utterance;
            e.voice = u->info.voice;
            e.status = u->info.status;
            e.error = u->info.error;
            e.first = first;
            e.count = count;
            e.total = static_cast<std::int64_t>(u->audio.size());
            e.sample_rate = u->info.sample_rate;
            u->callback(e);
        }

        void finish(const std::shared_ptr<Utterance>& u, State state, std::int32_t status, const std::string& why)
        {
            {
                const std::lock_guard<std::mutex> hold(g_lock);
                u->info.state = state;
                u->info.status = status;
                u->info.error = why;
                u->info.generate_ms = ms_since(u->asked);
                u->job.reset();
            }
            if (state == State::Failed) engine::fail(status, why);
            event(u, state == State::Finished ? Event::Finished : state == State::Cancelled ? Event::Cancelled : Event::Failed, 0, 0);
            u->callback = nullptr; // an utterance has exactly one end
        }

        void begin(const std::shared_ptr<Utterance>& u)
        {
            Script s;
            const VoiceConfig& c = u->voice->config;
            if (u->options.phonemes)
            {
                Sentence one;
                one.phones = decode(u->text);
                one.word.assign(one.phones.size(), -1);
                s.sentences.push_back(std::move(one));
            }
            else
            {
                const auto d = engine::dictionary();
                s = phonemize(u->text, c.accent, d.get());
            }
            const std::lock_guard<std::mutex> hold(g_lock);
            u->script = std::move(s);
            for (const Word& w : u->script.words)
            {
                WordTime t;
                t.text = w.text;
                t.text_begin = w.begin;
                t.text_end = w.end;
                u->words.push_back(std::move(t));
            }
            u->info.state = State::Speaking;
            u->info.sentences = static_cast<int>(u->script.sentences.size());
            u->info.words = static_cast<int>(u->words.size());
            u->info.sample_rate = c.sample_rate;
            u->started = true;
        }

        // The phonemes of a sentence that has just been through the encoder
        void add_times(Utterance& u, int rate)
        {
            const double at = static_cast<double>(u.audio.size()) / rate;
            for (PhoneTime p : u.job->times())
            {
                p.begin += at;
                p.end += at;
                if (p.word >= 0 && static_cast<std::size_t>(p.word) < u.words.size())
                {
                    WordTime& w = u.words[static_cast<std::size_t>(p.word)];
                    if (!w.spoken) w.begin = p.begin;
                    w.end = p.end;
                    w.spoken = true;
                }
                u.phones.push_back(std::move(p));
            }
            u.info.phonemes = static_cast<int>(u.phones.size());
        }

        void work(const std::shared_ptr<Utterance>& u, bool cancelled)
        {
            if (cancelled) return finish(u, State::Cancelled, Cancelled, "");
            Voice& v = *u->voice;
            if (!v.info.ready) return finish(u, State::Failed, v.info.status, "the voice could not be loaded: " + v.info.error);
            if (!u->started) begin(u);
            const SpeakOptions& o = u->options;
            if (o.speaker >= v.config.speakers) return finish(u, State::Failed, OutOfRange, "the voice has " + std::to_string(v.config.speakers) + " speakers, numbered from 0");
            const int rate = v.config.sample_rate;
            if (!u->job && u->sentence < u->script.sentences.size())
            {
                if (!v.gain.count(o.speaker))
                {
                    const std::string why = measure(v, o.speaker);
                    if (!why.empty()) return finish(u, State::Failed, SynthesisFailed, why);
                }
                SynthOptions so;
                so.speaker = o.speaker;
                so.speed = o.speed;
                so.noise_scale = v.config.noise_scale * o.expressiveness;
                so.noise_w = v.config.noise_w * o.rhythm;
                so.seed = static_cast<std::uint64_t>(u->info.seed) * 1000003u + u->sentence;
                u->job = std::make_unique<SentenceJob>(v.config, v.graphs, u->script.sentences[u->sentence], so);
                u->timed = false;
            }
            std::vector<float> a;
            if (u->job && !u->job->done() && !advance(v, *u->job, a)) return finish(u, State::Failed, SynthesisFailed, u->job->error());

            std::int64_t first = 0, count = 0;
            bool last = false;
            {
                const std::lock_guard<std::mutex> hold(g_lock);
                if (u->job && u->job->timed() && !u->timed)
                {
                    u->timed = true;
                    add_times(*u, rate);
                }
                first = static_cast<std::int64_t>(u->audio.size());
                const float gain = u->job ? v.gain[o.speaker] * static_cast<float>(o.volume) : 1.0f;
                for (float x : a) u->audio.push_back(static_cast<std::int16_t>(std::lrintf(limit(std::isfinite(x) ? x * gain : 0.0f) * 32767.0f)));
                if (!u->job || u->job->done())
                {
                    if (u->sentence < u->script.sentences.size())
                    {
                        const Sentence& s = u->script.sentences[u->sentence];
                        const bool more = u->sentence + 1 < u->script.sentences.size();
                        const double pause = s.pause >= 0 ? s.pause : more ? o.sentence_pause : 0;
                        u->audio.insert(u->audio.end(), static_cast<std::size_t>(std::min(60.0, std::max(0.0, pause)) * rate), static_cast<std::int16_t>(0));
                        ++u->sentence;
                        u->info.sentences_done = static_cast<int>(u->sentence);
                    }
                    u->job.reset();
                    last = u->sentence >= u->script.sentences.size();
                }
                count = static_cast<std::int64_t>(u->audio.size()) - first;
                u->info.samples = static_cast<std::int64_t>(u->audio.size());
                if (count > 0 && first == 0)
                {
                    u->sounding = Clock::now();
                    u->info.first_audio_ms = ms_since(u->asked);
                }
                u->info.generate_ms = ms_since(u->asked);
            }
            if (count > 0) event(u, Event::Audio, first, count);
            if (!last) return;
            if (u->audio.empty()) finish(u, State::Failed, NoPhonemes, "there is nothing to say in this text, or the voice has none of its phonemes");
            else finish(u, State::Finished, Ok, "");
        }
    }

    namespace engine
    {
        std::int32_t fail(std::int32_t status, std::string why)
        {
            const std::lock_guard<std::mutex> hold(g_error_lock);
            g_error = std::move(why);
            return status;
        }
        std::string last_error()
        {
            const std::lock_guard<std::mutex> hold(g_error_lock);
            return g_error;
        }
        void clear_error() { fail(Ok, ""); }

        int voice_load(VoiceSource source, const VoiceOptions& o, VoiceCallback done)
        {
            auto v = std::make_shared<Voice>();
            v->options = o;
            v->source = std::move(source);
            v->callback = std::move(done);
            int id;
            {
                const std::lock_guard<std::mutex> hold(g_lock);
                id = v->info.voice = g_next_voice++;
                g_voices.emplace(id, std::move(v));
            }
            wake();
            return id;
        }

        std::int32_t voice_free(int voice)
        {
            {
                const std::lock_guard<std::mutex> hold(g_lock);
                const auto it = g_voices.find(voice);
                if (it == g_voices.end()) return fail(InvalidHandle, "not a voice, or it was freed");
                it->second->gone = true;
                if (it->second->info.status == NotReady)
                {
                    it->second->info.status = InvalidHandle;
                    it->second->info.error = "it was freed";
                }
                for (auto& u : g_utterances)
                    if (u.second->voice == it->second && !over(u.second->info.state)) u.second->cancel = true;
                g_voices.erase(it);
            }
            wake();
            return Ok;
        }

        bool voice_info(int voice, VoiceInfo& out)
        {
            const std::lock_guard<std::mutex> hold(g_lock);
            const auto it = g_voices.find(voice);
            if (it == g_voices.end()) return false;
            out = it->second->info;
            return true;
        }

        std::string speaker_name(int voice, int speaker)
        {
            const auto v = voice_of(voice);
            VoiceInfo i;
            if (!v || !voice_info(voice, i) || !i.ready || speaker < 0 || speaker >= i.speakers) return "";
            return v->config.speaker_names[static_cast<std::size_t>(speaker)];
        }

        int find_speaker(int voice, const std::string& name)
        {
            const auto v = voice_of(voice);
            VoiceInfo i;
            if (!v || !voice_info(voice, i)) return fail(InvalidHandle, "not a voice, or it was freed");
            if (!i.ready) return fail(NotReady, "the voice is not loaded yet");
            for (std::size_t k = 0; k < v->config.speaker_names.size(); ++k)
                if (v->config.speaker_names[k] == name) return static_cast<int>(k);
            return fail(OutOfRange, "the voice has no speaker called " + name);
        }

        int speak(int voice, const std::string& text, const SpeakOptions& o, AudioCallback callback)
        {
            const auto good = [](double x, double a, double b) { return std::isfinite(x) && x >= a && x <= b; };
            if (!good(o.speed, 0.25, 4)) return fail(InvalidArgument, "speed must be between 0.25 and 4");
            if (!good(o.expressiveness, 0, 3) || !good(o.rhythm, 0, 3)) return fail(InvalidArgument, "expressiveness and rhythm must be between 0 and 3");
            if (!good(o.volume, 0, 4)) return fail(InvalidArgument, "volume must be between 0 and 4");
            if (!good(o.sentence_pause, 0, 60)) return fail(InvalidArgument, "sentence_pause must be between 0 and 60 seconds");
            if (text.size() > 200000) return fail(InvalidArgument, "the text is longer than 200,000 bytes");
            auto u = std::make_shared<Utterance>();
            u->options = o;
            u->text = text;
            u->callback = std::move(callback);
            u->asked = Clock::now();
            int id;
            {
                const std::lock_guard<std::mutex> hold(g_lock);
                const auto it = g_voices.find(voice);
                if (it == g_voices.end()) return fail(InvalidHandle, "not a voice, or it was freed");
                const VoiceInfo& i = it->second->info;
                if (!i.ready && i.status != NotReady) return fail(i.status, "the voice could not be loaded: " + i.error);
                if (o.speaker < 0 || (i.ready && o.speaker >= i.speakers)) return fail(OutOfRange, "the voice has " + std::to_string(i.speakers) + " speakers, numbered from 0");
                u->voice = it->second;
                id = u->info.utterance = g_next_utterance++;
                u->info.voice = voice;
                u->info.sample_rate = i.sample_rate;
                if (o.seed) u->info.seed = o.seed;
                else
                {
                    if (!g_seed) g_seed = static_cast<std::uint64_t>(Clock::now().time_since_epoch().count());
                    g_seed = g_seed * 6364136223846793005ull + 1442695040888963407ull;
                    u->info.seed = static_cast<std::int64_t>((g_seed >> 33) | 1); // a real in GML holds it exactly
                }
                g_utterances.emplace(id, std::move(u));
            }
            wake();
            return id;
        }

        std::int32_t cancel(int utterance)
        {
            const auto u = utterance_of(utterance);
            if (!u) return fail(InvalidHandle, "not an utterance, or it was freed");
            {
                const std::lock_guard<std::mutex> hold(g_lock);
                if (!over(u->info.state)) u->cancel = true;
            }
            wake();
            return Ok;
        }

        void cancel_all()
        {
            {
                const std::lock_guard<std::mutex> hold(g_lock);
                for (auto& u : g_utterances)
                    if (!over(u.second->info.state)) u.second->cancel = true;
            }
            wake();
        }

        std::int32_t release(int utterance)
        {
            const std::lock_guard<std::mutex> hold(g_lock);
            const auto it = g_utterances.find(utterance);
            if (it == g_utterances.end()) return fail(InvalidHandle, "not an utterance, or it was freed");
            if (!over(it->second->info.state)) return fail(NotReady, "the utterance is still being made: cancel it, and free it when its last event arrives");
            g_utterances.erase(it);
            return Ok;
        }

        bool info(int utterance, UtteranceInfo& out)
        {
            const std::lock_guard<std::mutex> hold(g_lock);
            const auto it = g_utterances.find(utterance);
            if (it == g_utterances.end()) return false;
            out = it->second->info;
            return true;
        }

        std::int64_t read(int utterance, std::int64_t first, std::int64_t count, std::int16_t* out)
        {
            const auto u = utterance_of(utterance);
            if (!u) return fail(InvalidHandle, "not an utterance, or it was freed");
            const std::lock_guard<std::mutex> hold(g_lock);
            const std::int64_t n = static_cast<std::int64_t>(u->audio.size());
            if (first < 0 || first > n || count < 0) return fail(OutOfRange, "the utterance has " + std::to_string(n) + " samples so far");
            count = std::min(count, n - first);
            std::copy(u->audio.begin() + static_cast<std::ptrdiff_t>(first), u->audio.begin() + static_cast<std::ptrdiff_t>(first + count), out);
            return count;
        }

        std::int32_t wav(int utterance, std::string& file)
        {
            const auto u = utterance_of(utterance);
            if (!u) return fail(InvalidHandle, "not an utterance, or it was freed");
            const std::lock_guard<std::mutex> hold(g_lock);
            if (u->info.state != State::Finished) return fail(NotReady, "the utterance is not finished");
            const auto put = [&file](std::uint32_t v, int bytes) {
                for (int k = 0; k < bytes; ++k) file.push_back(static_cast<char>((v >> (8 * k)) & 255));
            };
            const std::uint32_t n = static_cast<std::uint32_t>(u->audio.size() * 2), rate = static_cast<std::uint32_t>(u->info.sample_rate);
            file.clear();
            file.reserve(n + 44);
            file += "RIFF";
            put(36 + n, 4);
            file += "WAVEfmt ";
            put(16, 4);
            put(1, 2);
            put(1, 2);
            put(rate, 4);
            put(rate * 2, 4);
            put(2, 2);
            put(16, 2);
            file += "data";
            put(n, 4);
            for (std::int16_t s : u->audio) put(static_cast<std::uint16_t>(s), 2);
            return Ok;
        }

        std::int32_t phoneme(int utterance, int index, PhoneTime& out)
        {
            const auto u = utterance_of(utterance);
            if (!u) return fail(InvalidHandle, "not an utterance, or it was freed");
            const std::lock_guard<std::mutex> hold(g_lock);
            if (index < 0 || static_cast<std::size_t>(index) >= u->phones.size()) return fail(OutOfRange, "the utterance has " + std::to_string(u->phones.size()) + " phonemes so far");
            out = u->phones[static_cast<std::size_t>(index)];
            return Ok;
        }

        std::int32_t word(int utterance, int index, WordTime& out)
        {
            const auto u = utterance_of(utterance);
            if (!u) return fail(InvalidHandle, "not an utterance, or it was freed");
            const std::lock_guard<std::mutex> hold(g_lock);
            if (index < 0 || static_cast<std::size_t>(index) >= u->words.size()) return fail(OutOfRange, "the utterance has " + std::to_string(u->words.size()) + " words so far");
            out = u->words[static_cast<std::size_t>(index)];
            return Ok;
        }

        std::int32_t mouth(int utterance, double t, MouthNow& out)
        {
            out = MouthNow();
            const auto u = utterance_of(utterance);
            if (!u) return fail(InvalidHandle, "not an utterance, or it was freed");
            const std::lock_guard<std::mutex> hold(g_lock);
            const int rate = std::max(1, u->info.sample_rate);
            const double n = static_cast<double>(u->audio.size());
            if (!std::isfinite(t) || t < 0 || t * rate >= n) return Ok;
            // loudness around this moment, 1 = normal speech
            const std::int64_t mid = static_cast<std::int64_t>(t * rate), half = rate / 60, a = std::max<std::int64_t>(0, mid - half), b = std::min(static_cast<std::int64_t>(n), mid + half);
            double p = 0;
            for (std::int64_t i = a; i < b; ++i)
            {
                const double x = u->audio[static_cast<std::size_t>(i)] / 32768.0;
                p += x * x;
            }
            out.loud = static_cast<float>(std::min(1.0, std::sqrt(p / static_cast<double>(std::max<std::int64_t>(1, b - a))) / (kLoudness * 1.6)));

            const auto& v = u->phones;
            auto it = std::upper_bound(v.begin(), v.end(), t, [](double x, const PhoneTime& q) { return x < q.begin; });
            if (it == v.begin()) return Ok;
            --it;
            if (t >= it->end) return Ok; // a pause
            out.phoneme = static_cast<std::int32_t>(it - v.begin());
            out.word = it->word;
            out.viseme = viseme_of(it->phone);
            // the mouth moves into the next shape before its sound starts
            Mouth m = mouth_of(out.viseme);
            const auto shape = [](bool near, const std::u32string& phone) { return near ? mouth_of(viseme_of(phone)) : Mouth{0, 0, 0}; };
            const auto towards = [&m](const Mouth& o, float k) { m = {m.open * (1 - k) + o.open * k, m.wide * (1 - k) + o.wide * k, m.round * (1 - k) + o.round * k}; };
            const double blend = std::min(0.06, (it->end - it->begin) * 0.5), into = t - (it->end - blend);
            const auto next = it + 1;
            if (into > 0) towards(next == v.end() ? Mouth{0, 0, 0} : shape(next->begin - it->end < 0.02, next->phone), static_cast<float>(0.5 * into / blend));
            else if (t - it->begin < blend)
                towards(it == v.begin() ? Mouth{0, 0, 0} : shape(it->begin - (it - 1)->end < 0.02, (it - 1)->phone), static_cast<float>(0.5 * (1 - (t - it->begin) / blend)));
            out.open = m.open * (0.45f + 0.55f * out.loud);
            out.wide = m.wide;
            out.round = m.round;
            return Ok;
        }

        std::int32_t dictionary_set(const std::string& word, const std::string& phonemes)
        {
            const std::u32string w = lower(decode(word));
            if (w.empty() || std::any_of(w.begin(), w.end(), [](char32_t c) { return is_space(c); })) return fail(InvalidArgument, "the dictionary takes one word at a time, without spaces");
            const std::lock_guard<std::mutex> hold(g_lock);
            auto d = g_dictionary ? std::make_shared<UserDictionary>(*g_dictionary) : std::make_shared<UserDictionary>();
            if (phonemes.empty()) d->erase(encode(w));
            else (*d)[encode(w)] = decode(phonemes);
            g_dictionary = std::move(d);
            return Ok;
        }
        void dictionary_clear()
        {
            const std::lock_guard<std::mutex> hold(g_lock);
            g_dictionary.reset();
        }
        std::shared_ptr<const UserDictionary> dictionary()
        {
            const std::lock_guard<std::mutex> hold(g_lock);
            return g_dictionary;
        }

        bool step()
        {
            std::shared_ptr<Voice> loading;
            std::shared_ptr<Utterance> best;
            double least = 1e30;
            bool cancelled = false;
            {
                const std::lock_guard<std::mutex> hold(g_lock);
                for (auto& v : g_voices)
                    if (v.second->info.status == NotReady)
                    {
                        loading = v.second;
                        break;
                    }
                for (auto& k : g_utterances)
                {
                    Utterance& u = *k.second;
                    if (over(u.info.state)) continue;
                    if (u.cancel)
                    {
                        best = k.second;
                        cancelled = true;
                        break;
                    }
                    if (u.voice->info.status == NotReady) continue; // its voice is still loading
                    // seconds of audio that the listener has left, if it started to play at once
                    const double lead = u.info.samples == 0 ? 0 : static_cast<double>(u.info.samples) / std::max(1, u.info.sample_rate) - ms_since(u.sounding) / 1000;
                    if (lead < least)
                    {
                        least = lead;
                        best = k.second;
                    }
                }
            }
            if (loading && !cancelled && (!best || least > 2)) load(loading);
            else if (best) work(best, cancelled);
            else return false;
            return true;
        }

        void on_work(std::function<void()> f)
        {
            const std::lock_guard<std::mutex> hold(g_lock);
            g_wake = std::move(f);
        }

        void reset()
        {
            const std::lock_guard<std::mutex> hold(g_lock);
            g_utterances.clear();
            g_voices.clear();
        }
    }
}
