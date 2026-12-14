// GMPiper: a voice, and the steps that turn one sentence into audio. No threads and no files here.
#pragma once

#include "pp_onnx.h"
#include "pp_runtime.h"
#include "pp_text.h"

#include <map>

namespace gpp
{
    struct VoiceConfig
    {
        int sample_rate = 22050;
        int hop = 256;
        int speakers = 1;
        double noise_scale = 0.667, length_scale = 1, noise_w = 0.8;
        std::string language; // "en_US"
        std::string espeak;   // the language the voice's phonemes were written with: "en-us"
        std::string quality;
        Accent accent = Accent::None;
        std::map<std::u32string, std::vector<std::int64_t>> ids; // phoneme -> numbers
        std::size_t longest = 1;
        std::vector<std::string> speaker_names; // by number
        bool has(const std::u32string& s) const { return ids.count(s) != 0; }
    };

    // "" when it worked
    std::string read_config(std::string_view json, VoiceConfig& out);

    struct SynthOptions
    {
        int speaker = 0;
        double speed = 1;
        double noise_scale = -1; // expressiveness; -1 = the voice's own
        double noise_w = -1;     // variation of the rhythm; -1 = the voice's own
        std::uint64_t seed = 1;
    };

    struct PhoneTime
    {
        std::u32string phone;
        std::int32_t word = -1; // Script::words
        double begin = 0, end = 0;
    };

    // One sentence. Ask what to run with request(), give the result to accept(), until done() or error()
    class SentenceJob
    {
    public:
        SentenceJob(const VoiceConfig& voice, const VoiceGraphs& graphs, const Sentence& sentence, const SynthOptions& options);

        bool done() const { return done_; }
        const std::string& error() const { return error_; }
        // Which model runs next: 0 = the encoder (or the whole voice), 1 = the decoder
        int request(std::vector<Tensor>& in, std::vector<Tensor>& out);
        // Adds new audio to `audio`
        void accept(std::vector<Tensor>& out, std::vector<float>& audio);
        void fail(std::string why);
        // The encoder failed: asks again with more noise values. false: it was asked often enough
        bool retry() { return !encoded_ && tries_++ < 2; }
        // After the first accept(): when every phoneme sounds, in seconds from the sentence's start. Empty: not known
        const std::vector<PhoneTime>& times() const { return times_; }
        bool timed() const { return timed_; }

    private:
        void timings(const Tensor* durations, std::size_t samples);

        const VoiceConfig& v_;
        const VoiceGraphs& g_;
        SynthOptions o_;
        struct Piece { std::u32string phone; std::int32_t word; std::size_t first, count; }; // ids [first, first + count)
        std::vector<Piece> pieces_;
        std::vector<std::int64_t> ids_;
        std::vector<PhoneTime> times_;
        std::string error_;
        bool done_ = false, timed_ = false, encoded_ = false;
        int tries_ = 0;
        Tensor z_, speaker_;
        std::int64_t frames_ = 0, next_ = 0, from_ = 0, to_ = 0; // decoder windows
        int window_ = 0;
    };

    // The normal numbers that replace the model's own random ones: the same on every platform for the same seed
    std::vector<float> normal_noise(std::uint64_t seed, std::size_t count);

    // Writes a script's phonemes with the symbols this voice has
    std::u32string fit_to_voice(const std::u32string& phones, const VoiceConfig& v, std::vector<std::int32_t>* word);

    enum class Viseme : std::int32_t { Rest, Closed, Teeth, Tongue, Open, Wide, Mid, Round, Pucker, Narrow, Back, Count };
    Viseme viseme_of(const std::u32string& phone);
    struct Mouth { float open, wide, round; };
    Mouth mouth_of(Viseme v);
    bool is_spoken(const std::u32string& phone); // not a space, stress mark or punctuation
}
