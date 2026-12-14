// GMPiper: prepares a Piper voice (.onnx) in memory, without changing the file and without any ONNX library.
//
// A Piper voice is one graph: phonemes in, audio out. It is split into two so that audio can be streamed, and changed so
// that the length of every phoneme comes out and the same seed always gives the same speech:
//   encoder: input, input_lengths, scales [, sid], noise_0, noise_1  ->  z, durations [, speaker]
//   decoder: z [, speaker]  ->  output
// The decoder is a plain convolution network, so it can run over a window of z at a time.
// When a file doesn't look like that, `split` is false and encoder holds the whole graph (still with durations and noise).
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace gpp
{
    struct VoiceGraphs
    {
        bool split = false;
        std::string encoder; // ONNX files
        std::string decoder;
        std::string z, durations, speaker; // tensor names; speaker and durations may be empty
        std::string audio;                 // the output's name
        std::vector<std::string> noise;    // names of the noise inputs
        bool has_sid = false;
        std::string error; // not empty: not a Piper voice
    };

    VoiceGraphs prepare_voice(const std::uint8_t* data, std::size_t size);
}
