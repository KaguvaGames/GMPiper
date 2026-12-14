// Speaks without GameMaker: say <voice.onnx> <out.wav> [speaker] [speed] < text. Prints the speed; SHOW=1 also the timings.
// It needs the ONNX Runtime library next to the program.
#include "core/pp_engine.h"
#include "native/pp_worker.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <thread>

static std::string slurp(const std::string& p)
{
    std::ifstream f(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), {});
}

int main(int argc, char** argv)
{
    using namespace gpp;
    if (argc < 3) return 1;
    const std::string model = argv[1];
    worker::start();
    const int v = engine::voice_load(
        [model](std::string& onnx, std::string& json, std::int32_t&) {
            onnx = slurp(model);
            json = slurp(model + ".json");
            return std::string(onnx.empty() ? "no file" : "");
        },
        VoiceOptions(), nullptr);
    SpeakOptions o;
    o.seed = 1;
    if (argc > 3) o.speaker = std::atoi(argv[3]);
    if (argc > 4) o.speed = std::atof(argv[4]);
    const std::string text(std::istreambuf_iterator<char>(std::cin), {});
    const int u = engine::speak(v, text, o, nullptr);
    UtteranceInfo i;
    do std::this_thread::sleep_for(std::chrono::milliseconds(5));
    while (engine::info(u, i) && (i.state == State::Waiting || i.state == State::Speaking));
    VoiceInfo vi;
    engine::voice_info(v, vi);
    const double seconds = static_cast<double>(i.samples) / std::max(1, i.sample_rate), spent = std::max(1.0, i.generate_ms - vi.load_ms);
    std::printf("load %.0f ms, streams %d, first audio after %.0f ms, %.2f s of audio in %.0f ms (%.1fx) %s\n", vi.load_ms, vi.streams, i.first_audio_ms - vi.load_ms, seconds, spent,
                seconds * 1000 / spent, i.error.c_str());
    std::string wav;
    if (engine::wav(u, wav) == Ok) std::ofstream(argv[2], std::ios::binary) << wav;
    if (std::getenv("SHOW"))
        for (int k = 0; k < i.phonemes; ++k)
        {
            PhoneTime p;
            WordTime w;
            engine::phoneme(u, k, p);
            if (p.word >= 0) engine::word(u, p.word, w);
            std::printf("%.3f-%.3f %s (%s)\n", p.begin, p.end, encode(p.phone).c_str(), w.text.c_str());
        }
    worker::stop();
    engine::reset();
}
