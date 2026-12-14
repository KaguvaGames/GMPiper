// GMPiper: what the engine needs from a neural network runtime. Two sides exist:
//   native/pp_ort.cpp  ONNX Runtime's C API, loaded at run time (Windows, macOS, Linux, Android, iOS)
//   web/               onnxruntime-web, driven from JavaScript
#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace gpp
{
    struct Tensor
    {
        std::string name;
        std::vector<std::int64_t> shape;
        std::vector<float> f;        // float values, or
        std::vector<std::int64_t> i; // whole numbers
    };

    class Model
    {
    public:
        virtual ~Model() = default;
        // Fills the f and shape of every output by name. false: error says why
        virtual bool run(const std::vector<Tensor>& in, std::vector<Tensor>& out, std::string& error) = 0;
    };

    struct Runtime
    {
        // "" when it works. Opens the library the first time
        static std::string open();
        static std::string version(); // "" when it isn't there
        static std::unique_ptr<Model> load(const std::string& onnx, int threads, std::string& error);
    };
}
