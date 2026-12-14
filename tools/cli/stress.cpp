// Says sentences with random seeds and options for a long time, several at once, and stops when one takes over 60 seconds:
//     stress <voice.onnx> <minutes>
#include "core/pp_engine.h"
#include "native/pp_worker.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <thread>
#include <vector>
int main(int argc, char** argv)
{
    using namespace gpp;
    const std::string model = argv[1];
    const double minutes = argc > 2 ? std::atof(argv[2]) : 1;
    worker::start();
    const int v = engine::voice_load(
        [model](std::string& onnx, std::string& json, std::int32_t&) {
            const auto slurp = [](const std::string& p) { std::ifstream f(p, std::ios::binary); return std::string(std::istreambuf_iterator<char>(f), {}); };
            onnx = slurp(model);
            json = slurp(model + ".json");
            return std::string();
        }, VoiceOptions(), nullptr);
    const char* texts[] = {"The river runs to the sea.", "Yes.", "Good morning, captain! The old lighthouse needs three new lamps.", "One, two and three. Four? Five!", "Uno, dos y tres."};
    const auto begin = std::chrono::steady_clock::now();
    const auto since = [](std::chrono::steady_clock::time_point t) { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count(); };
    int said = 0;
    while (since(begin) < minutes * 60)
    {
        std::vector<int> u;
        for (int k = 0; k < 16; ++k)
        {
            SpeakOptions o;
            o.speed = (std::rand() % 3 == 0) ? 0.5 + (std::rand() % 30) / 10.0 : 1;
            u.push_back(engine::speak(v, texts[std::rand() % 5], o, nullptr));
            if (std::rand() % 8 == 0) engine::cancel(u.back());
        }
        const auto t = std::chrono::steady_clock::now();
        for (bool busy = true; busy;)
        {
            busy = false;
            for (int x : u)
            {
                UtteranceInfo i;
                engine::info(x, i);
                if (i.state == State::Waiting || i.state == State::Speaking) busy = true;
                if (busy && since(t) > 60)
                {
                    std::printf("STUCK: utterance %d state %d samples %lld seed %lld after %d utterances\n", x, static_cast<int>(i.state), static_cast<long long>(i.samples), static_cast<long long>(i.seed), said);
                    std::fflush(stdout);
                    std::this_thread::sleep_for(std::chrono::seconds(600)); // time to look at the threads
                    return 1;
                }
                if (i.state == State::Failed) std::printf("failed: %s\n", i.error.c_str());
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        for (int x : u) engine::release(x);
        said += 16;
    }
    std::printf("fine: %d utterances\n", said);
    worker::stop();
}
