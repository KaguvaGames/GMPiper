// ##### extgen :: Auto-generated file do not edit!! #####

#pragma once
#include <cstdint>
#include <string_view>
#include <vector>
#include <array>
#include <optional>
#include "core/GMExtWire.h"

namespace gm_consts
{
}


namespace gm_enums
{
    enum class PiperStatus : std::int32_t
    {
        Ok = 0,
        InvalidHandle = -1,
        InvalidArgument = -2,
        FileNotFound = -3,
        LoadFailed = -4,
        RuntimeMissing = -5,
        NotReady = -6,
        NoPhonemes = -7,
        SynthesisFailed = -8,
        BufferTooSmall = -9,
        WriteFailed = -10,
        OutOfRange = -11,
        Cancelled = -12
    };

    enum class PiperState : std::int32_t
    {
        Waiting = 0,
        Speaking = 1,
        Finished = 2,
        Cancelled = 3,
        Failed = 4
    };

    enum class PiperEventType : std::int32_t
    {
        Audio = 0,
        Finished = 1,
        Cancelled = 2,
        Failed = 3
    };

    enum class PiperAccent : std::int32_t
    {
        None = 0,
        EnglishUS = 1,
        EnglishGB = 2,
        EnglishRP = 3,
        SpanishES = 4,
        SpanishLA = 5,
        Letters = 6
    };

    enum class PiperViseme : std::int32_t
    {
        Rest = 0,
        Closed = 1,
        Teeth = 2,
        Tongue = 3,
        Open = 4,
        Wide = 5,
        Mid = 6,
        Round = 7,
        Pucker = 8,
        Narrow = 9,
        Back = 10
    };

}


namespace gm_structs
{
    struct PiperVoiceOptions;
    struct PiperSpeakOptions;
    struct PiperVoiceInfo;
    struct PiperEvent;
    struct PiperUtteranceInfo;
    struct PiperPhoneme;
    struct PiperWord;
    struct PiperMouth;

    struct PiperVoiceOptions
    {
        std::optional<std::string> config_path;
        std::optional<double> threads;
        std::optional<double> accent;
    };

    struct PiperSpeakOptions
    {
        std::optional<double> speaker;
        std::optional<double> speed;
        std::optional<double> expressiveness;
        std::optional<double> rhythm;
        std::optional<double> volume;
        std::optional<double> sentence_pause;
        std::optional<double> seed;
        std::optional<bool> phonemes;
    };

    struct PiperVoiceInfo
    {
        std::int32_t voice;
        bool ready;
        std::int32_t status;
        std::string error_message;
        std::string language;
        std::int32_t accent;
        std::string quality;
        std::int32_t sample_rate;
        std::int32_t speaker_count;
        bool streams;
        bool has_timings;
        double load_ms;
    };

    struct PiperEvent
    {
        std::int32_t event;
        std::int32_t utterance;
        std::int32_t voice;
        std::int32_t status;
        std::string error_message;
        double first_sample;
        double sample_count;
        double total_samples;
        std::int32_t sample_rate;
    };

    struct PiperUtteranceInfo
    {
        std::int32_t utterance;
        std::int32_t voice;
        std::int32_t state;
        std::int32_t status;
        std::string error_message;
        double sample_count;
        std::int32_t sample_rate;
        double seconds;
        std::int32_t phoneme_count;
        std::int32_t word_count;
        std::int32_t sentence_count;
        std::int32_t sentences_done;
        double seed;
        double first_audio_ms;
        double total_ms;
    };

    struct PiperPhoneme
    {
        bool found;
        std::string symbol;
        double start_time;
        double end_time;
        std::int32_t word;
        std::int32_t viseme;
    };

    struct PiperWord
    {
        bool found;
        std::string word_text;
        std::int32_t text_position;
        std::int32_t text_length;
        bool spoken;
        double start_time;
        double end_time;
    };

    struct PiperMouth
    {
        std::int32_t viseme;
        double open;
        double wide;
        double round;
        double loudness;
        std::int32_t phoneme;
        std::int32_t word;
    };

}

namespace gm::wire::codec
{
    template<>
    inline void writeValue<gm_structs::PiperVoiceOptions>(gm::byteio::IByteWriter& _buf, const gm_structs::PiperVoiceOptions& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.config_path);
        gm::wire::codec::writeValue(_buf, obj.threads);
        gm::wire::codec::writeValue(_buf, obj.accent);
    }

    template<>
    inline gm_structs::PiperVoiceOptions readValue<gm_structs::PiperVoiceOptions>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::PiperVoiceOptions obj;
        obj.config_path = gm::wire::codec::readOptional<std::string>(_buf);
        obj.threads = gm::wire::codec::readOptional<double>(_buf);
        obj.accent = gm::wire::codec::readOptional<double>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::PiperSpeakOptions>(gm::byteio::IByteWriter& _buf, const gm_structs::PiperSpeakOptions& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.speaker);
        gm::wire::codec::writeValue(_buf, obj.speed);
        gm::wire::codec::writeValue(_buf, obj.expressiveness);
        gm::wire::codec::writeValue(_buf, obj.rhythm);
        gm::wire::codec::writeValue(_buf, obj.volume);
        gm::wire::codec::writeValue(_buf, obj.sentence_pause);
        gm::wire::codec::writeValue(_buf, obj.seed);
        gm::wire::codec::writeValue(_buf, obj.phonemes);
    }

    template<>
    inline gm_structs::PiperSpeakOptions readValue<gm_structs::PiperSpeakOptions>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::PiperSpeakOptions obj;
        obj.speaker = gm::wire::codec::readOptional<double>(_buf);
        obj.speed = gm::wire::codec::readOptional<double>(_buf);
        obj.expressiveness = gm::wire::codec::readOptional<double>(_buf);
        obj.rhythm = gm::wire::codec::readOptional<double>(_buf);
        obj.volume = gm::wire::codec::readOptional<double>(_buf);
        obj.sentence_pause = gm::wire::codec::readOptional<double>(_buf);
        obj.seed = gm::wire::codec::readOptional<double>(_buf);
        obj.phonemes = gm::wire::codec::readOptional<bool>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::PiperVoiceInfo>(gm::byteio::IByteWriter& _buf, const gm_structs::PiperVoiceInfo& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.voice);
        gm::wire::codec::writeValue(_buf, obj.ready);
        gm::wire::codec::writeValue(_buf, obj.status);
        gm::wire::codec::writeValue(_buf, obj.error_message);
        gm::wire::codec::writeValue(_buf, obj.language);
        gm::wire::codec::writeValue(_buf, obj.accent);
        gm::wire::codec::writeValue(_buf, obj.quality);
        gm::wire::codec::writeValue(_buf, obj.sample_rate);
        gm::wire::codec::writeValue(_buf, obj.speaker_count);
        gm::wire::codec::writeValue(_buf, obj.streams);
        gm::wire::codec::writeValue(_buf, obj.has_timings);
        gm::wire::codec::writeValue(_buf, obj.load_ms);
    }

    template<>
    inline gm_structs::PiperVoiceInfo readValue<gm_structs::PiperVoiceInfo>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::PiperVoiceInfo obj;
        obj.voice = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.ready = gm::wire::codec::readValue<bool>(_buf);
        obj.status = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.error_message = gm::wire::codec::readValue<std::string>(_buf);
        obj.language = gm::wire::codec::readValue<std::string>(_buf);
        obj.accent = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.quality = gm::wire::codec::readValue<std::string>(_buf);
        obj.sample_rate = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.speaker_count = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.streams = gm::wire::codec::readValue<bool>(_buf);
        obj.has_timings = gm::wire::codec::readValue<bool>(_buf);
        obj.load_ms = gm::wire::codec::readValue<double>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::PiperEvent>(gm::byteio::IByteWriter& _buf, const gm_structs::PiperEvent& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.event);
        gm::wire::codec::writeValue(_buf, obj.utterance);
        gm::wire::codec::writeValue(_buf, obj.voice);
        gm::wire::codec::writeValue(_buf, obj.status);
        gm::wire::codec::writeValue(_buf, obj.error_message);
        gm::wire::codec::writeValue(_buf, obj.first_sample);
        gm::wire::codec::writeValue(_buf, obj.sample_count);
        gm::wire::codec::writeValue(_buf, obj.total_samples);
        gm::wire::codec::writeValue(_buf, obj.sample_rate);
    }

    template<>
    inline gm_structs::PiperEvent readValue<gm_structs::PiperEvent>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::PiperEvent obj;
        obj.event = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.utterance = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.voice = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.status = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.error_message = gm::wire::codec::readValue<std::string>(_buf);
        obj.first_sample = gm::wire::codec::readValue<double>(_buf);
        obj.sample_count = gm::wire::codec::readValue<double>(_buf);
        obj.total_samples = gm::wire::codec::readValue<double>(_buf);
        obj.sample_rate = gm::wire::codec::readValue<std::int32_t>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::PiperUtteranceInfo>(gm::byteio::IByteWriter& _buf, const gm_structs::PiperUtteranceInfo& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.utterance);
        gm::wire::codec::writeValue(_buf, obj.voice);
        gm::wire::codec::writeValue(_buf, obj.state);
        gm::wire::codec::writeValue(_buf, obj.status);
        gm::wire::codec::writeValue(_buf, obj.error_message);
        gm::wire::codec::writeValue(_buf, obj.sample_count);
        gm::wire::codec::writeValue(_buf, obj.sample_rate);
        gm::wire::codec::writeValue(_buf, obj.seconds);
        gm::wire::codec::writeValue(_buf, obj.phoneme_count);
        gm::wire::codec::writeValue(_buf, obj.word_count);
        gm::wire::codec::writeValue(_buf, obj.sentence_count);
        gm::wire::codec::writeValue(_buf, obj.sentences_done);
        gm::wire::codec::writeValue(_buf, obj.seed);
        gm::wire::codec::writeValue(_buf, obj.first_audio_ms);
        gm::wire::codec::writeValue(_buf, obj.total_ms);
    }

    template<>
    inline gm_structs::PiperUtteranceInfo readValue<gm_structs::PiperUtteranceInfo>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::PiperUtteranceInfo obj;
        obj.utterance = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.voice = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.state = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.status = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.error_message = gm::wire::codec::readValue<std::string>(_buf);
        obj.sample_count = gm::wire::codec::readValue<double>(_buf);
        obj.sample_rate = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.seconds = gm::wire::codec::readValue<double>(_buf);
        obj.phoneme_count = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.word_count = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.sentence_count = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.sentences_done = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.seed = gm::wire::codec::readValue<double>(_buf);
        obj.first_audio_ms = gm::wire::codec::readValue<double>(_buf);
        obj.total_ms = gm::wire::codec::readValue<double>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::PiperPhoneme>(gm::byteio::IByteWriter& _buf, const gm_structs::PiperPhoneme& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.found);
        gm::wire::codec::writeValue(_buf, obj.symbol);
        gm::wire::codec::writeValue(_buf, obj.start_time);
        gm::wire::codec::writeValue(_buf, obj.end_time);
        gm::wire::codec::writeValue(_buf, obj.word);
        gm::wire::codec::writeValue(_buf, obj.viseme);
    }

    template<>
    inline gm_structs::PiperPhoneme readValue<gm_structs::PiperPhoneme>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::PiperPhoneme obj;
        obj.found = gm::wire::codec::readValue<bool>(_buf);
        obj.symbol = gm::wire::codec::readValue<std::string>(_buf);
        obj.start_time = gm::wire::codec::readValue<double>(_buf);
        obj.end_time = gm::wire::codec::readValue<double>(_buf);
        obj.word = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.viseme = gm::wire::codec::readValue<std::int32_t>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::PiperWord>(gm::byteio::IByteWriter& _buf, const gm_structs::PiperWord& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.found);
        gm::wire::codec::writeValue(_buf, obj.word_text);
        gm::wire::codec::writeValue(_buf, obj.text_position);
        gm::wire::codec::writeValue(_buf, obj.text_length);
        gm::wire::codec::writeValue(_buf, obj.spoken);
        gm::wire::codec::writeValue(_buf, obj.start_time);
        gm::wire::codec::writeValue(_buf, obj.end_time);
    }

    template<>
    inline gm_structs::PiperWord readValue<gm_structs::PiperWord>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::PiperWord obj;
        obj.found = gm::wire::codec::readValue<bool>(_buf);
        obj.word_text = gm::wire::codec::readValue<std::string>(_buf);
        obj.text_position = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.text_length = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.spoken = gm::wire::codec::readValue<bool>(_buf);
        obj.start_time = gm::wire::codec::readValue<double>(_buf);
        obj.end_time = gm::wire::codec::readValue<double>(_buf);
        return obj;
    }

    template<>
    inline void writeValue<gm_structs::PiperMouth>(gm::byteio::IByteWriter& _buf, const gm_structs::PiperMouth& obj)
    {
        gm::wire::codec::writeValue(_buf, obj.viseme);
        gm::wire::codec::writeValue(_buf, obj.open);
        gm::wire::codec::writeValue(_buf, obj.wide);
        gm::wire::codec::writeValue(_buf, obj.round);
        gm::wire::codec::writeValue(_buf, obj.loudness);
        gm::wire::codec::writeValue(_buf, obj.phoneme);
        gm::wire::codec::writeValue(_buf, obj.word);
    }

    template<>
    inline gm_structs::PiperMouth readValue<gm_structs::PiperMouth>(gm::byteio::BufferReader& _buf)
    {
        gm_structs::PiperMouth obj;
        obj.viseme = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.open = gm::wire::codec::readValue<double>(_buf);
        obj.wide = gm::wire::codec::readValue<double>(_buf);
        obj.round = gm::wire::codec::readValue<double>(_buf);
        obj.loudness = gm::wire::codec::readValue<double>(_buf);
        obj.phoneme = gm::wire::codec::readValue<std::int32_t>(_buf);
        obj.word = gm::wire::codec::readValue<std::int32_t>(_buf);
        return obj;
    }

}

namespace gm::wire::details
{
    template<>
    struct gm_struct_traits<gm_structs::PiperVoiceOptions>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 0;
    };

    template<>
    struct gm_struct_traits<gm_structs::PiperSpeakOptions>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 1;
    };

    template<>
    struct gm_struct_traits<gm_structs::PiperVoiceInfo>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 2;
    };

    template<>
    struct gm_struct_traits<gm_structs::PiperEvent>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 3;
    };

    template<>
    struct gm_struct_traits<gm_structs::PiperUtteranceInfo>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 4;
    };

    template<>
    struct gm_struct_traits<gm_structs::PiperPhoneme>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 5;
    };

    template<>
    struct gm_struct_traits<gm_structs::PiperWord>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 6;
    };

    template<>
    struct gm_struct_traits<gm_structs::PiperMouth>
    {
        static constexpr bool is_gm_struct = true;
        static constexpr std::uint32_t codec_id = 7;
    };

}

std::string piper_get_version();
std::string piper_get_runtime_version();
std::int32_t piper_get_availability();
std::int32_t piper_shutdown();
std::string piper_last_error();
std::int32_t piper_voice_load(std::string_view model_path, const std::optional<gm_structs::PiperVoiceOptions>& options, const gm::wire::GMFunction& callback);
std::int32_t piper_voice_load_buffer(gm::wire::GMBuffer model, std::int32_t offset, std::int32_t size, std::string_view config_json, const std::optional<gm_structs::PiperVoiceOptions>& options, const gm::wire::GMFunction& callback);
std::int32_t piper_voice_free(std::int32_t voice);
bool piper_voice_is_ready(std::int32_t voice);
gm_structs::PiperVoiceInfo piper_voice_get_info(std::int32_t voice);
std::string piper_voice_get_speaker_name(std::int32_t voice, std::int32_t speaker);
std::int32_t piper_voice_find_speaker(std::int32_t voice, std::string_view speaker_name);
std::int32_t piper_speak(std::int32_t voice, std::string_view text, const std::optional<gm_structs::PiperSpeakOptions>& options, const gm::wire::GMFunction& callback);
std::int32_t piper_utterance_cancel(std::int32_t utterance);
std::int32_t piper_cancel_all();
std::int32_t piper_utterance_free(std::int32_t utterance);
bool piper_utterance_is_valid(std::int32_t utterance);
gm_structs::PiperUtteranceInfo piper_utterance_get_info(std::int32_t utterance);
std::int32_t piper_utterance_read(std::int32_t utterance, double first_sample, double sample_count, gm::wire::GMBuffer buffer, std::int32_t offset);
std::int32_t piper_utterance_save_wav(std::int32_t utterance, std::string_view path);
gm_structs::PiperPhoneme piper_utterance_get_phoneme(std::int32_t utterance, std::int32_t index);
gm_structs::PiperWord piper_utterance_get_word(std::int32_t utterance, std::int32_t index);
gm_structs::PiperMouth piper_utterance_get_mouth(std::int32_t utterance, double seconds);
std::string piper_phonemize(std::string_view text, std::int32_t accent);
std::int32_t piper_dictionary_set(std::string_view word, std::string_view phonemes);
std::int32_t piper_dictionary_clear();
