#include "pp_voice.h"

#include "pp_json.h"

#include <algorithm>
#include <cmath>

namespace gpp
{
    namespace
    {
        // Frames around a window that the decoder needs to give the same audio as the whole sentence at once. Its
        // convolutions reach 11 (x_low, medium) or 14 (high) frames
        constexpr std::int64_t kAround = 16;
        // The first piece is short, so that speech starts soon
#ifdef GPP_WHOLE_SENTENCES // tools/check_windows.sh compares the pieces with whole sentences
        constexpr int kWindows[] = {1 << 20, 1 << 20, 1 << 20, 1 << 20};
#else
        constexpr int kWindows[] = {28, 56, 112, 200};
#endif

        Accent accent_of(const std::string& espeak)
        {
            const auto starts = [&](const char* s) { return espeak.rfind(s, 0) == 0; };
            if (espeak == "es-419" || starts("es-") ) return Accent::SpanishLA;
            if (espeak == "es") return Accent::SpanishES;
            if (starts("en-us")) return Accent::EnglishUS;
            if (starts("en-gb-x-rp")) return Accent::EnglishRP;
            if (starts("en")) return Accent::EnglishGB;
            return Accent::None;
        }

        bool joins_before(char32_t c) { return c == 0x2D0 || c == 0x2D1 || c == 0x2B0 || c == 0x2B2 || c == 0x329 || c == 0x303 || c == 0x2DE || c == 0x32F || c == 0x361; }
        bool is_stress(char32_t c) { return c == 0x2C8 || c == 0x2CC; }
        bool is_mark(char32_t c)
        {
            switch (c)
            {
            case U'.': case U',': case U'!': case U'?': case U':': case U';': case U'(': case U')': case U'-': case U'\'': case U'"': case U'^': case U'$': case U'_': case U'#':
            case 0xA1: case 0xBF: case 0x2014: case 0x2013: case 0x2026: case 0x201C: case 0x201D: return true;
            default: return false;
            }
        }

        std::uint64_t mix(std::uint64_t& s) // splitmix64
        {
            std::uint64_t z = (s += 0x9E3779B97F4A7C15ull);
            z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
            z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
            return z ^ (z >> 31);
        }
    }

    std::string read_config(std::string_view json, VoiceConfig& c)
    {
        Json j;
        if (!parse_json(json, j) || j.type != Json::Type::Object) return "the voice's .json file is not JSON";
        const Json* map = j.find("phoneme_id_map");
        if (!map || map->members.empty()) return "the voice's .json file has no phoneme_id_map: it is not the .onnx.json file of a Piper voice";
        for (const auto& m : map->members)
        {
            std::vector<std::int64_t> v;
            for (const Json& n : m.second.items) v.push_back(static_cast<std::int64_t>(n.number));
            const std::u32string key = decode(m.first);
            if (v.empty() || key.empty()) continue;
            c.longest = std::max(c.longest, key.size());
            c.ids.emplace(key, std::move(v));
        }
        if (const Json* a = j.find("audio"))
        {
            c.sample_rate = static_cast<int>(a->number_or("sample_rate", c.sample_rate));
            c.quality = a->string_or("quality", "");
        }
        if (c.sample_rate < 8000 || c.sample_rate > 96000) return "the voice's .json file has an impossible sample rate";
        if (const Json* i = j.find("inference"))
        {
            c.noise_scale = i->number_or("noise_scale", c.noise_scale);
            c.length_scale = i->number_or("length_scale", c.length_scale);
            c.noise_w = i->number_or("noise_w", c.noise_w);
        }
        c.hop = std::max(1, static_cast<int>(j.number_or("hop_length", 256)));
        c.speakers = std::max(1, static_cast<int>(j.number_or("num_speakers", 1)));
        if (const Json* e = j.find("espeak")) c.espeak = e->string_or("voice", "");
        if (const Json* l = j.find("language")) c.language = l->string_or("code", "");
        c.accent = j.string_or("phoneme_type", "espeak") == "text" ? Accent::Letters : accent_of(c.espeak);
        c.speaker_names.assign(static_cast<std::size_t>(c.speakers), "");
        if (const Json* s = j.find("speaker_id_map"))
            for (const auto& m : s->members)
                if (m.second.number >= 0 && m.second.number < c.speakers) c.speaker_names[static_cast<std::size_t>(m.second.number)] = m.first;
        return "";
    }

    std::vector<float> normal_noise(std::uint64_t seed, std::size_t count)
    {
        std::vector<float> v(count);
        std::uint64_t s = seed;
        for (std::size_t i = 0; i < count; i += 2)
        {
            const double a = (static_cast<double>(mix(s) >> 11) + 1) / 9007199254740993.0, b = static_cast<double>(mix(s) >> 11) / 9007199254740992.0;
            const double r = std::sqrt(-2 * std::log(a)), t = 6.283185307179586 * b;
            v[i] = static_cast<float>(r * std::cos(t));
            if (i + 1 < count) v[i + 1] = static_cast<float>(r * std::sin(t));
        }
        return v;
    }

    std::u32string fit_to_voice(const std::u32string& in, const VoiceConfig& v, std::vector<std::int32_t>* word)
    {
        // what to write when a voice doesn't know a symbol: the nearest that it may know
        static const struct { char32_t c; const char32_t* a; const char32_t* b; } kOther[] = {
            {0x25A, U"əɹ", U"ər"}, {0x1D7B, U"ɪ", U"i"}, {0x27E, U"t", U"r"}, {0x294, U"t", U""}, {0x250, U"ə", U"a"}, {0x329, U"", U""}, {0x2B2, U"", U""}, {0x252, U"ɔ", U"o"},
            {0x279, U"r", U"r"}, {0x3B2, U"b", U"b"}, {0xF0, U"d", U"d"}, {0x263, U"ɡ", U"g"}, {0x261, U"g", U"g"}, {0x29D, U"j", U"i"}, {0x28E, U"ʝ", U"l"}, {0x3B8, U"s", U"s"},
            {0x28C, U"ə", U"a"}, {0x25C, U"ə", U"e"}, {0x259, U"e", U"e"}, {0x254, U"o", U"o"}, {0x25B, U"e", U"e"}, {0x26A, U"i", U"i"}, {0x28A, U"u", U"u"}, {0xE6, U"a", U"a"},
            {0x251, U"a", U"a"}, {0x14B, U"n", U"n"}, {0x272, U"n", U"n"}, {0x283, U"s", U"s"}, {0x292, U"z", U"z"}, {0x2014, U",", U""}, {0x2026, U".", U"."}, {U';', U",", U""}, {U':', U",", U""}};
        std::u32string o;
        std::vector<std::int32_t> w;
        for (std::size_t i = 0; i < in.size(); ++i)
        {
            const std::int32_t at = word ? (*word)[i] : -1;
            const std::u32string one(1, in[i]);
            // ʲ, the syllabic mark: in every voice's list, but only some were trained with them
            if (v.has(one))
            {
                o.push_back(in[i]);
                w.push_back(at);
                continue;
            }
            for (const auto& k : kOther)
            {
                if (k.c != in[i]) continue;
                const auto known = [&](const std::u32string& s) { return std::all_of(s.begin(), s.end(), [&](char32_t c) { return v.has(std::u32string(1, c)); }); };
                const std::u32string s = known(k.a) ? k.a : known(k.b) ? k.b : U"";
                o += s;
                w.insert(w.end(), s.size(), at);
                break;
            }
        }
        if (word) *word = std::move(w);
        return o;
    }

    bool is_spoken(const std::u32string& p) { return !p.empty() && !is_space(p[0]) && !is_mark(p[0]) && !(p.size() == 1 && is_stress(p[0])); }

    Viseme viseme_of(const std::u32string& p)
    {
        for (char32_t c : p)
        {
            switch (c)
            {
            case U'p': case U'b': case U'm': case 0x3B2: return Viseme::Closed;
            case U'f': case U'v': return Viseme::Teeth;
            case 0x3B8: case 0xF0: case U'l': case 0x28E: return Viseme::Tongue;
            case U'a': case 0x251: case 0xE6: case 0x28C: case 0x250: case 0x252: return Viseme::Open;
            case U'e': case 0x25B: case 0x259: case 0x25C: case 0x25A: return Viseme::Mid;
            case U'i': case 0x26A: case U'j': case 0x1D7B: case 0x29D: case 0x272: return Viseme::Wide;
            case U'o': case 0x254: return Viseme::Round;
            case U'u': case 0x28A: case U'w': case 0x279: return Viseme::Pucker;
            case U's': case U'z': case U't': case U'd': case U'n': case 0x283: case 0x292: case 0x27E: case U'r': case U'c': return Viseme::Narrow;
            case U'k': case 0x261: case U'g': case 0x14B: case U'x': case U'h': case 0x263: case 0x294: return Viseme::Back;
            default: break; // stress marks
            }
        }
        // letters of other alphabets: something that moves
        return is_spoken(p) ? Viseme::Mid : Viseme::Rest;
    }

    Mouth mouth_of(Viseme v)
    {
        switch (v)
        {
        case Viseme::Closed: return {0.0f, 0.1f, 0.1f};
        case Viseme::Teeth: return {0.12f, 0.2f, 0.0f};
        case Viseme::Tongue: return {0.3f, 0.3f, 0.0f};
        case Viseme::Open: return {1.0f, 0.4f, 0.0f};
        case Viseme::Wide: return {0.35f, 1.0f, 0.0f};
        case Viseme::Mid: return {0.6f, 0.5f, 0.1f};
        case Viseme::Round: return {0.7f, 0.0f, 0.7f};
        case Viseme::Pucker: return {0.3f, 0.0f, 1.0f};
        case Viseme::Narrow: return {0.18f, 0.5f, 0.0f};
        case Viseme::Back: return {0.35f, 0.3f, 0.0f};
        default: return {0.0f, 0.0f, 0.0f};
        }
    }

    // =================================================================================================================

    SentenceJob::SentenceJob(const VoiceConfig& voice, const VoiceGraphs& graphs, const Sentence& sentence, const SynthOptions& options) : v_(voice), g_(graphs), o_(options)
    {
        std::vector<std::int32_t> word = sentence.word;
        word.resize(sentence.phones.size(), -1);
        const std::u32string p = fit_to_voice(sentence.phones, voice, &word);
        const auto id = [&](const char32_t* s) { const auto it = voice.ids.find(s); return it == voice.ids.end() ? std::vector<std::int64_t>() : it->second; };
        const std::vector<std::int64_t> pad = id(U"_"), begin = id(U"^"), end = id(U"$");
        const auto add = [&](const std::vector<std::int64_t>& v) { ids_.insert(ids_.end(), v.begin(), v.end()); };
        add(begin);
        if (!begin.empty()) add(pad);
        bool any = false;
        for (std::size_t i = 0; i < p.size();)
        {
            // the longest symbol that fits: newer voices have one for "aɪ"
            std::size_t n = std::min(voice.longest, p.size() - i);
            auto it = voice.ids.end();
            for (; n > 0; --n)
                if ((it = voice.ids.find(p.substr(i, n))) != voice.ids.end()) break;
            if (n == 0)
            {
                ++i;
                continue;
            }
            const std::size_t first = ids_.size();
            add(it->second);
            add(pad);
            const std::u32string s = p.substr(i, n);
            any = any || is_spoken(s);
            pieces_.push_back({s, word[i], first, ids_.size() - first});
            i += n;
        }
        add(end);
        if (!any) done_ = true; // only punctuation: nothing to say
    }

    void SentenceJob::fail(std::string why)
    {
        error_ = std::move(why);
        done_ = true;
    }

    int SentenceJob::request(std::vector<Tensor>& in, std::vector<Tensor>& out)
    {
        in.clear();
        out.clear();
        const auto named = [](std::string name) { Tensor t; t.name = std::move(name); return t; };
        if (!encoded_)
        {
            const std::int64_t n = static_cast<std::int64_t>(ids_.size());
            Tensor t = named("input");
            t.shape = {1, n};
            t.i = ids_;
            in.push_back(std::move(t));
            t = named("input_lengths");
            t.shape = {1};
            t.i = {n};
            in.push_back(std::move(t));
            t = named("scales");
            t.shape = {3};
            const double speed = std::min(4.0, std::max(0.25, o_.speed));
            // The voice rounds every sound up to whole frames, about half a frame each, at any speed. A sound has 2.5 frames
            // on average, so plain 1 / speed would make "twice as fast" only 1.7 times
            const double stretch = std::max(0.05, 1.2 / speed - 0.2);
            t.f = {static_cast<float>(o_.noise_scale < 0 ? v_.noise_scale : o_.noise_scale), static_cast<float>(v_.length_scale * stretch), static_cast<float>(o_.noise_w < 0 ? v_.noise_w : o_.noise_w)};
            in.push_back(std::move(t));
            if (g_.has_sid)
            {
                t = named("sid");
                t.shape = {1};
                t.i = {std::min(std::max(o_.speaker, 0), v_.speakers - 1)};
                in.push_back(std::move(t));
            }
            // the first noise is for the rhythm (2 values per id), the second for the sound (192 per frame). A voice speaks
            // about 2-5 frames per id; when it isn't enough the model says so, and it is asked again with more
            for (std::size_t k = 0; k < g_.noise.size(); ++k)
            {
                t = named(g_.noise[k]);
                const std::size_t per_id = (k == 0 && g_.noise.size() > 1 ? 4 : 192 * 3);
                const std::size_t count = static_cast<std::size_t>(static_cast<double>(per_id * ids_.size() + 192 * 64) * std::max(1.0, 1 / speed)) << (2 * tries_);
                t.shape = {static_cast<std::int64_t>(count)};
                t.f = normal_noise(o_.seed * 31 + k, count);
                in.push_back(std::move(t));
            }
            if (g_.split)
            {
                out.push_back(named(g_.z));
                out.push_back(named(g_.durations));
                if (!g_.speaker.empty()) out.push_back(named(g_.speaker));
            }
            else
            {
                out.push_back(named(g_.audio));
                if (!g_.durations.empty()) out.push_back(named(g_.durations));
            }
            return 0;
        }
        const std::int64_t length = kWindows[std::min(window_, 3)];
        from_ = next_;
        to_ = std::min(frames_, from_ + length);
        if (frames_ - to_ < 24) to_ = frames_; // no tiny last piece
        const std::int64_t a = std::max<std::int64_t>(0, from_ - kAround), b = std::min(frames_, to_ + kAround);
        const std::int64_t channels = z_.shape[1];
        Tensor t = named(g_.z);
        t.shape = {1, channels, b - a};
        t.f.resize(static_cast<std::size_t>(channels * (b - a)));
        for (std::int64_t c = 0; c < channels; ++c)
            std::copy(z_.f.begin() + static_cast<std::ptrdiff_t>(c * frames_ + a), z_.f.begin() + static_cast<std::ptrdiff_t>(c * frames_ + b), t.f.begin() + static_cast<std::ptrdiff_t>(c * (b - a)));
        in.push_back(std::move(t));
        if (!g_.speaker.empty())
        {
            in.push_back(speaker_);
            in.back().name = g_.speaker;
        }
        out.push_back(named(g_.audio));
        return 1;
    }

    void SentenceJob::accept(std::vector<Tensor>& out, std::vector<float>& audio)
    {
        if (!encoded_)
        {
            encoded_ = true;
            if (!g_.split)
            {
                done_ = true;
                if (out.empty() || out[0].f.empty()) return fail("the voice gave no audio");
                audio.insert(audio.end(), out[0].f.begin(), out[0].f.end());
                timings(out.size() > 1 ? &out[1] : nullptr, out[0].f.size());
                return;
            }
            z_ = std::move(out[0]);
            if (out.size() > 2) speaker_ = std::move(out[2]);
            if (z_.shape.size() != 3 || z_.shape[2] < 1 || z_.shape[1] < 1 || z_.f.size() != static_cast<std::size_t>(z_.shape[1] * z_.shape[2])) return fail("the voice gave no audio");
            frames_ = z_.shape[2];
            timings(&out[1], static_cast<std::size_t>(frames_ * v_.hop));
            return;
        }
        const std::int64_t a = std::max<std::int64_t>(0, from_ - kAround), b = std::min(frames_, to_ + kAround);
        const std::vector<float>& s = out[0].f;
        if (s.empty() || s.size() % static_cast<std::size_t>(b - a) != 0) return fail("the voice's decoder gave audio of an unexpected length");
        const std::int64_t hop = static_cast<std::int64_t>(s.size()) / (b - a);
        audio.insert(audio.end(), s.begin() + static_cast<std::ptrdiff_t>((from_ - a) * hop), s.begin() + static_cast<std::ptrdiff_t>((to_ - a) * hop));
        next_ = to_;
        ++window_;
        done_ = next_ >= frames_;
    }

    void SentenceJob::timings(const Tensor* d, std::size_t samples)
    {
        timed_ = true;
        if (!d || d->f.size() != ids_.size()) return;
        std::vector<double> at(ids_.size() + 1, 0.0);
        for (std::size_t i = 0; i < ids_.size(); ++i) at[i + 1] = at[i] + static_cast<double>(d->f[i]);
        if (at.back() <= 0) return;
        const double scale = static_cast<double>(samples) / at.back() / v_.sample_rate; // seconds per frame
        double stress_from = -1;
        std::u32string stress;
        for (const Piece& p : pieces_)
        {
            const double b = at[p.first] * scale, e = at[p.first + p.count] * scale;
            if (p.phone.size() == 1 && is_stress(p.phone[0]))
            {
                // a stress mark takes time of its own, which belongs to the vowel after it
                stress_from = b;
                stress = p.phone;
                continue;
            }
            const bool tail = p.phone.size() == 1 && joins_before(p.phone[0]);
            if ((tail || p.phone == U" ") && !times_.empty() && b - times_.back().end < 1e-6)
            {
                times_.back().end = e;
                if (tail) times_.back().phone += p.phone;
            }
            else if (is_spoken(p.phone)) times_.push_back({stress + p.phone, p.word, stress_from >= 0 ? stress_from : b, e});
            stress_from = -1;
            stress.clear();
        }
    }
}
