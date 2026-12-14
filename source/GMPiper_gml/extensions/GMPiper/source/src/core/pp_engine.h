// GMPiper: voices and utterances by number, and the order in which they are worked on. The engine itself has no thread:
// step() does one piece of work. native/pp_worker.cpp calls it from a thread, the web version from JavaScript.
#pragma once

#include "pp_voice.h"

#include <functional>
#include <memory>

namespace gpp
{
    enum Status : std::int32_t
    {
        Ok = 0, InvalidHandle = -1, InvalidArgument = -2, FileNotFound = -3, LoadFailed = -4, RuntimeMissing = -5, NotReady = -6, NoPhonemes = -7, SynthesisFailed = -8,
        BufferTooSmall = -9, WriteFailed = -10, OutOfRange = -11, Cancelled = -12
    };
    enum class State : std::int32_t { Waiting, Speaking, Finished, Cancelled, Failed };
    enum class Event : std::int32_t { Audio, Finished, Cancelled, Failed };

    struct VoiceInfo
    {
        int voice = 0;
        bool ready = false;
        std::int32_t status = NotReady;
        std::string error, language, espeak, quality;
        std::int32_t accent = 0, sample_rate = 0, speakers = 0;
        bool streams = false, has_timings = false;
        double load_ms = 0;
    };
    struct VoiceOptions
    {
        int threads = 0;
        int accent = -1; // -1: from the voice's file
    };
    struct SpeakOptions
    {
        int speaker = 0;
        double speed = 1, expressiveness = 1, rhythm = 1, volume = 1, sentence_pause = 0.2;
        std::int64_t seed = 0; // 0: a new one every time
        bool phonemes = false; // the text is phonemes already
    };
    struct UtteranceInfo
    {
        int utterance = 0, voice = 0;
        State state = State::Waiting;
        std::int32_t status = Ok;
        std::string error;
        std::int64_t samples = 0;
        int sample_rate = 0, phonemes = 0, words = 0, sentences = 0, sentences_done = 0;
        double first_audio_ms = 0, generate_ms = 0;
        std::int64_t seed = 0;
    };
    struct AudioEvent
    {
        Event type = Event::Audio;
        int utterance = 0, voice = 0;
        std::int32_t status = Ok;
        std::string error;
        std::int64_t first = 0, count = 0, total = 0; // samples
        int sample_rate = 0;
    };
    struct WordTime
    {
        std::string text;
        std::int32_t text_begin = 0, text_end = 0;
        double begin = 0, end = 0;
        bool spoken = false;
    };
    struct MouthNow
    {
        Viseme viseme = Viseme::Rest;
        float open = 0, wide = 0, round = 0, loud = 0;
        std::int32_t phoneme = -1, word = -1;
    };

    using VoiceCallback = std::function<void(const VoiceInfo&)>;
    using AudioCallback = std::function<void(const AudioEvent&)>;
    // Gives a voice's two files. "" = fine
    using VoiceSource = std::function<std::string(std::string& onnx, std::string& json, std::int32_t& status)>;

    namespace engine
    {
        std::int32_t fail(std::int32_t status, std::string why); // keeps last_error, returns status
        std::string last_error();
        void clear_error();

        // All of these can be called at any time, also while step() runs on another thread
        int voice_load(VoiceSource source, const VoiceOptions& o, VoiceCallback done);
        std::int32_t voice_free(int voice);
        bool voice_info(int voice, VoiceInfo& out);
        std::string speaker_name(int voice, int speaker);
        int find_speaker(int voice, const std::string& name);

        int speak(int voice, const std::string& text, const SpeakOptions& o, AudioCallback callback);
        std::int32_t cancel(int utterance);
        void cancel_all();
        std::int32_t release(int utterance);
        bool info(int utterance, UtteranceInfo& out);
        // Copies 16-bit samples. Returns how many, or an error
        std::int64_t read(int utterance, std::int64_t first, std::int64_t count, std::int16_t* out);
        std::int32_t wav(int utterance, std::string& file); // a whole .wav file
        std::int32_t phoneme(int utterance, int index, PhoneTime& out);
        std::int32_t word(int utterance, int index, WordTime& out);
        std::int32_t mouth(int utterance, double seconds, MouthNow& out);

        std::int32_t dictionary_set(const std::string& word, const std::string& phonemes);
        void dictionary_clear();
        std::shared_ptr<const UserDictionary> dictionary();

        // Does the most urgent piece of work (about 20-200 ms). false: there is none
        bool step();
        // Called whenever there is new work
        void on_work(std::function<void()> wake);
        void reset(); // frees everything; only while no step() runs
    }
}
