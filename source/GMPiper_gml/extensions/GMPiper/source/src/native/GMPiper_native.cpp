// GMPiper: the GML functions of spec.gmidl on top of src/core. The same file on every native platform.
#include "GMPiper_native.h"

#include "core/pp_engine.h"
#include "pp_files.h"
#include "pp_worker.h"

#include <algorithm>
#include <cmath>
#include <cstring>

using gm::wire::GMBuffer;
using gm::wire::GMFunction;

namespace
{
    constexpr const char* kVersion = "1.0.0";
    namespace engine = gpp::engine;

    // A real from GML -> a whole number. NaN and out-of-range values become -1, which every check refuses
    int to_int(double v) { return std::isfinite(v) && std::fabs(v) < 2.0e9 ? static_cast<int>(v) : -1; }

    gpp::VoiceOptions read_options(const std::optional<gm_structs::PiperVoiceOptions>& in)
    {
        gpp::VoiceOptions o;
        if (!in) return o;
        if (in->threads) o.threads = std::min(64, std::max(0, to_int(*in->threads)));
        if (in->accent) o.accent = to_int(*in->accent);
        return o;
    }

    bool good_accent(int a) { return a >= -1 && a <= static_cast<int>(gpp::Accent::Letters); }

    gm_structs::PiperVoiceInfo describe(const gpp::VoiceInfo& i)
    {
        gm_structs::PiperVoiceInfo o{};
        o.voice = i.voice;
        o.ready = i.ready;
        o.status = i.status;
        o.error_message = i.error;
        o.language = i.language;
        o.accent = i.accent;
        o.quality = i.quality;
        o.sample_rate = i.sample_rate;
        o.speaker_count = i.speakers;
        o.streams = i.streams;
        o.has_timings = i.has_timings;
        o.load_ms = i.load_ms;
        return o;
    }

    std::int32_t load(gpp::VoiceSource source, const std::optional<gm_structs::PiperVoiceOptions>& options, const GMFunction& callback)
    {
        const gpp::VoiceOptions o = read_options(options);
        if (!good_accent(o.accent)) return engine::fail(gpp::InvalidArgument, "accent must be a PiperAccent");
        gpp::VoiceCallback done;
        if (callback) done = [callback](const gpp::VoiceInfo& i) { callback.call(describe(i)); };
        gpp::worker::start();
        return engine::voice_load(std::move(source), o, std::move(done));
    }
}

// =====================================================================================================================
// Library
// =====================================================================================================================

std::string piper_get_version() { return kVersion; }

std::string piper_get_runtime_version() { return gpp::Runtime::version(); }

std::int32_t piper_get_availability()
{
    const std::string why = gpp::Runtime::open();
    if (!why.empty()) return engine::fail(gpp::RuntimeMissing, why);
    return gpp::Ok;
}

std::int32_t piper_shutdown()
{
    gpp::worker::stop();
    engine::reset();
    return gpp::Ok;
}

std::string piper_last_error() { return engine::last_error(); }

// =====================================================================================================================
// Voices
// =====================================================================================================================

std::int32_t piper_voice_load(std::string_view model_path, const std::optional<gm_structs::PiperVoiceOptions>& options, const GMFunction& callback)
{
    const std::string model(model_path), config = options && options->config_path ? std::string(*options->config_path) : model + ".json";
    if (model.empty()) return engine::fail(gpp::InvalidArgument, "model_path is empty");
    return load(
        [model, config](std::string& onnx, std::string& json, std::int32_t& status) -> std::string {
            const bool first = gpp::files::read(model, onnx);
            if (first && gpp::files::read(config, json)) return "";
            status = gpp::FileNotFound;
            return (first ? config : model) + " was not found, or can't be read";
        },
        options, callback);
}

std::int32_t piper_voice_load_buffer(GMBuffer model, std::int32_t offset, std::int32_t size, std::string_view config_json, const std::optional<gm_structs::PiperVoiceOptions>& options,
                                     const GMFunction& callback)
{
    if (!model.data() || offset < 0 || size <= 0 || static_cast<std::uint64_t>(offset) + static_cast<std::uint64_t>(size) > model.length())
        return engine::fail(gpp::BufferTooSmall, "the offset and size do not fit in the buffer");
    auto bytes = std::make_shared<std::string>(reinterpret_cast<const char*>(model.data()) + offset, static_cast<std::size_t>(size));
    return load(
        [bytes, config = std::string(config_json)](std::string& onnx, std::string& json, std::int32_t&) -> std::string {
            onnx = std::move(*bytes);
            json = config;
            return "";
        },
        options, callback);
}

std::int32_t piper_voice_free(std::int32_t voice) { return engine::voice_free(voice); }

bool piper_voice_is_ready(std::int32_t voice)
{
    gpp::VoiceInfo i;
    return engine::voice_info(voice, i) && i.ready;
}

gm_structs::PiperVoiceInfo piper_voice_get_info(std::int32_t voice)
{
    gpp::VoiceInfo i;
    if (!engine::voice_info(voice, i))
    {
        i.status = engine::fail(gpp::InvalidHandle, "not a voice, or it was freed");
        i.error = engine::last_error();
    }
    return describe(i);
}

std::string piper_voice_get_speaker_name(std::int32_t voice, std::int32_t speaker) { return engine::speaker_name(voice, speaker); }

std::int32_t piper_voice_find_speaker(std::int32_t voice, std::string_view speaker_name) { return engine::find_speaker(voice, std::string(speaker_name)); }

// =====================================================================================================================
// Speaking
// =====================================================================================================================

std::int32_t piper_speak(std::int32_t voice, std::string_view text, const std::optional<gm_structs::PiperSpeakOptions>& options, const GMFunction& callback)
{
    gpp::SpeakOptions o;
    if (options)
    {
        if (options->speaker) o.speaker = to_int(*options->speaker);
        o.speed = options->speed.value_or(o.speed);
        o.expressiveness = options->expressiveness.value_or(o.expressiveness);
        o.rhythm = options->rhythm.value_or(o.rhythm);
        o.volume = options->volume.value_or(o.volume);
        o.sentence_pause = options->sentence_pause.value_or(o.sentence_pause);
        if (options->seed)
        {
            if (!std::isfinite(*options->seed) || std::fabs(*options->seed) > 9007199254740991.0) return engine::fail(gpp::InvalidArgument, "seed must be a whole number");
            o.seed = static_cast<std::int64_t>(*options->seed);
        }
        o.phonemes = options->phonemes.value_or(false);
    }
    gpp::AudioCallback done;
    if (callback)
        done = [callback](const gpp::AudioEvent& e) {
            gm_structs::PiperEvent o{};
            o.event = static_cast<std::int32_t>(e.type);
            o.utterance = e.utterance;
            o.voice = e.voice;
            o.status = e.status;
            o.error_message = e.error;
            o.first_sample = static_cast<double>(e.first);
            o.sample_count = static_cast<double>(e.count);
            o.total_samples = static_cast<double>(e.total);
            o.sample_rate = e.sample_rate;
            callback.call(o);
        };
    return engine::speak(voice, std::string(text), o, std::move(done));
}

std::int32_t piper_utterance_cancel(std::int32_t utterance) { return engine::cancel(utterance); }

std::int32_t piper_cancel_all()
{
    engine::cancel_all();
    return gpp::Ok;
}

std::int32_t piper_utterance_free(std::int32_t utterance) { return engine::release(utterance); }

bool piper_utterance_is_valid(std::int32_t utterance)
{
    gpp::UtteranceInfo i;
    return engine::info(utterance, i);
}

gm_structs::PiperUtteranceInfo piper_utterance_get_info(std::int32_t utterance)
{
    gpp::UtteranceInfo i;
    if (!engine::info(utterance, i))
    {
        i.state = gpp::State::Failed;
        i.status = engine::fail(gpp::InvalidHandle, "not an utterance, or it was freed");
        i.error = engine::last_error();
    }
    gm_structs::PiperUtteranceInfo o{};
    o.utterance = i.utterance;
    o.voice = i.voice;
    o.state = static_cast<std::int32_t>(i.state);
    o.status = i.status;
    o.error_message = i.error;
    o.sample_count = static_cast<double>(i.samples);
    o.sample_rate = i.sample_rate;
    o.seconds = i.sample_rate > 0 ? static_cast<double>(i.samples) / i.sample_rate : 0;
    o.phoneme_count = i.phonemes;
    o.word_count = i.words;
    o.sentence_count = i.sentences;
    o.sentences_done = i.sentences_done;
    o.seed = static_cast<double>(i.seed);
    o.first_audio_ms = i.first_audio_ms;
    o.total_ms = i.generate_ms;
    return o;
}

std::int32_t piper_utterance_read(std::int32_t utterance, double first_sample, double sample_count, GMBuffer buffer, std::int32_t offset)
{
    const auto whole = [](double v) { return std::isfinite(v) && v >= 0 && v < 1.0e12; };
    if (!whole(first_sample) || !whole(sample_count)) return engine::fail(gpp::InvalidArgument, "first_sample and sample_count must be 0 or more");
    gpp::UtteranceInfo i;
    if (!engine::info(utterance, i)) return engine::fail(gpp::InvalidHandle, "not an utterance, or it was freed");
    const std::int64_t first = static_cast<std::int64_t>(first_sample), n = std::min<std::int64_t>(static_cast<std::int64_t>(sample_count), std::max<std::int64_t>(0, i.samples - first));
    if (!buffer.data() || offset < 0 || static_cast<std::uint64_t>(offset) + static_cast<std::uint64_t>(n) * 2 > buffer.length())
        return engine::fail(gpp::BufferTooSmall, "the buffer is too small for " + std::to_string(n) + " samples (2 bytes each) at that offset");
    if (n == 0) return static_cast<std::int32_t>(engine::read(utterance, first, 0, nullptr));
    std::vector<std::int16_t> samples(static_cast<std::size_t>(n)); // the buffer's offset may be odd
    const std::int64_t got = engine::read(utterance, first, n, samples.data());
    if (got > 0) std::memcpy(reinterpret_cast<std::uint8_t*>(buffer.data()) + offset, samples.data(), static_cast<std::size_t>(got) * 2);
    return static_cast<std::int32_t>(got);
}

std::int32_t piper_utterance_save_wav(std::int32_t utterance, std::string_view path)
{
    std::string file;
    const std::int32_t status = engine::wav(utterance, file);
    if (status != gpp::Ok) return status;
    if (!gpp::files::write(std::string(path), file)) return engine::fail(gpp::WriteFailed, "can't write " + std::string(path) + " (games may write to game_save_id)");
    return gpp::Ok;
}

// =====================================================================================================================
// Timings and mouths
// =====================================================================================================================

gm_structs::PiperPhoneme piper_utterance_get_phoneme(std::int32_t utterance, std::int32_t index)
{
    gm_structs::PiperPhoneme o{};
    gpp::PhoneTime p;
    o.word = -1;
    if (engine::phoneme(utterance, index, p) != gpp::Ok) return o;
    o.found = true;
    o.symbol = gpp::encode(p.phone);
    o.start_time = p.begin;
    o.end_time = p.end;
    o.word = p.word;
    o.viseme = static_cast<std::int32_t>(gpp::viseme_of(p.phone));
    return o;
}

gm_structs::PiperWord piper_utterance_get_word(std::int32_t utterance, std::int32_t index)
{
    gm_structs::PiperWord o{};
    gpp::WordTime w;
    if (engine::word(utterance, index, w) != gpp::Ok) return o;
    o.found = true;
    o.word_text = w.text;
    o.text_position = w.text_begin + 1; // strings start at 1 in GML
    o.text_length = w.text_end - w.text_begin;
    o.spoken = w.spoken;
    o.start_time = w.begin;
    o.end_time = w.end;
    return o;
}

gm_structs::PiperMouth piper_utterance_get_mouth(std::int32_t utterance, double seconds)
{
    gpp::MouthNow m;
    engine::mouth(utterance, seconds, m);
    gm_structs::PiperMouth o{};
    o.viseme = static_cast<std::int32_t>(m.viseme);
    o.open = m.open;
    o.wide = m.wide;
    o.round = m.round;
    o.loudness = m.loud;
    o.phoneme = m.phoneme;
    o.word = m.word;
    return o;
}

// =====================================================================================================================
// Pronunciation
// =====================================================================================================================

std::string piper_phonemize(std::string_view text, std::int32_t accent)
{
    if (accent < 0 || !good_accent(accent))
    {
        engine::fail(gpp::InvalidArgument, "accent must be a PiperAccent");
        return "";
    }
    const auto d = engine::dictionary();
    const gpp::Script s = gpp::phonemize(text, static_cast<gpp::Accent>(accent), d.get());
    std::string out;
    for (const gpp::Sentence& x : s.sentences)
    {
        if (!out.empty()) out += ' ';
        out += gpp::encode(x.phones);
    }
    return out;
}

std::int32_t piper_dictionary_set(std::string_view word, std::string_view phonemes) { return engine::dictionary_set(std::string(word), std::string(phonemes)); }

std::int32_t piper_dictionary_clear()
{
    engine::dictionary_clear();
    return gpp::Ok;
}
