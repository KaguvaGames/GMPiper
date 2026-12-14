// GMPiper in a browser: the engine is the same C++ as WebAssembly. Networks, files and the clockwork are the browser's:
//   - ONNX Runtime is Microsoft's own JavaScript package, onnxruntime-web, in a worker of its own
//   - there are no threads, so JavaScript calls gpp_web_step() as long as there is work (tools/web/bridge.js)
// The gpp_web_* imports below take time. The module stops in the middle of the call and goes on when the browser has the
// answer (Binaryen's Asyncify); meanwhile the game can call every piper_* function.
#include "core/pp_engine.h"
#include "core/pp_runtime.h"
#include "native/pp_files.h"
#include "native/pp_worker.h"

#include <cstdlib>
#include <cstring>

#define IMPORT(name) __attribute__((import_module("env"), import_name(#name)))
#define EXPORT extern "C" __attribute__((used, visibility("default")))

namespace
{
    struct Value // JavaScript reads and writes these: 6 numbers of 4 bytes
    {
        const char* name;
        std::int32_t type; // 0 float, 1 int64
        std::int32_t* dims;
        std::int32_t rank;
        void* data;
        std::int32_t count;
    };
    // Both return 0, or an error text made with malloc
    extern "C" IMPORT(gpp_web_fetch) char* gpp_web_fetch(const char* path, void** data, std::int32_t* size);
    extern "C" IMPORT(gpp_web_load) char* gpp_web_load(const void* onnx, std::int32_t size, std::int32_t* model);
    extern "C" IMPORT(gpp_web_run) char* gpp_web_run(std::int32_t model, const Value* in, std::int32_t in_count, Value* out, std::int32_t out_count);
    extern "C" IMPORT(gpp_web_release) void gpp_web_release(std::int32_t model);
    extern "C" IMPORT(gpp_web_wake) void gpp_web_wake();

    std::string take(char* text)
    {
        if (!text) return "";
        std::string s = text;
        std::free(text);
        return s.empty() ? "unknown error" : s;
    }

    class WebModel final : public gpp::Model
    {
    public:
        explicit WebModel(std::int32_t id) : id_(id) {}
        ~WebModel() override { gpp_web_release(id_); }

        bool run(const std::vector<gpp::Tensor>& in, std::vector<gpp::Tensor>& out, std::string& error) override
        {
            std::vector<std::vector<std::int32_t>> dims(in.size());
            std::vector<Value> a(in.size()), b(out.size());
            for (std::size_t k = 0; k < in.size(); ++k)
            {
                const gpp::Tensor& t = in[k];
                dims[k].assign(t.shape.begin(), t.shape.end());
                const bool whole = !t.i.empty();
                a[k] = {t.name.c_str(), whole ? 1 : 0, dims[k].data(), static_cast<std::int32_t>(dims[k].size()),
                        whole ? const_cast<void*>(static_cast<const void*>(t.i.data())) : const_cast<void*>(static_cast<const void*>(t.f.data())),
                        static_cast<std::int32_t>(whole ? t.i.size() : t.f.size())};
            }
            for (std::size_t k = 0; k < out.size(); ++k) b[k] = {out[k].name.c_str(), 0, nullptr, 0, nullptr, 0};
            error = take(gpp_web_run(id_, a.data(), static_cast<std::int32_t>(a.size()), b.data(), static_cast<std::int32_t>(b.size())));
            for (std::size_t k = 0; k < out.size(); ++k)
            {
                const float* f = static_cast<const float*>(b[k].data);
                if (f) out[k].f.assign(f, f + b[k].count);
                if (b[k].dims) out[k].shape.assign(b[k].dims, b[k].dims + b[k].rank);
                std::free(b[k].data);
                std::free(b[k].dims);
            }
            return error.empty();
        }

    private:
        std::int32_t id_;
    };
}

namespace gpp
{
    // The library is fetched with the first voice: what is wrong then is told by the voice's callback
    std::string Runtime::open() { return ""; }
    std::string Runtime::version() { return "1.23.2"; }
    std::unique_ptr<Model> Runtime::load(const std::string& onnx, int, std::string& error)
    {
        std::int32_t id = -1;
        error = take(gpp_web_load(onnx.data(), static_cast<std::int32_t>(onnx.size()), &id));
        return error.empty() ? std::make_unique<WebModel>(id) : nullptr;
    }

    namespace files
    {
        bool read(const std::string& path, std::string& out)
        {
            void* data = nullptr;
            std::int32_t size = 0;
            const std::string why = take(gpp_web_fetch(path.c_str(), &data, &size));
            if (why.empty()) out.assign(static_cast<const char*>(data), static_cast<std::size_t>(size));
            std::free(data);
            return why.empty();
        }
        bool write(const std::string&, const std::string&) { return false; } // a page can't write files
    }

    namespace worker
    {
        void start()
        {
            static const bool once = (engine::on_work(gpp_web_wake), true);
            static_cast<void>(once);
        }
        void stop() {}
    }
}

EXPORT std::int32_t gpp_web_step() { return gpp::engine::step() ? 1 : 0; }
