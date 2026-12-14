// GMPiper on ONNX Runtime (MIT, Microsoft): its C API, loaded when the first voice is. The library isn't linked, so a
// game starts without it and piper_get_availability() tells what is missing. The same library file can serve other
// extensions (the GMONNXRuntime extension holds it).
#include "core/pp_runtime.h"

#include "onnxruntime_c_api.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#endif
#ifdef __APPLE__
#include <TargetConditionals.h>
#endif

#include <algorithm>
#include <mutex>
#include <thread>

namespace gpp
{
    namespace
    {
        const OrtApi* g_api = nullptr;
        OrtEnv* g_env = nullptr;
        std::string g_version;
        std::mutex g_lock;

        using GetBase = const OrtApiBase*(ORT_API_CALL*)(void);

#if defined(_WIN32)
        GetBase find_library(std::string& why)
        {
            // By its full path: Windows has an older onnxruntime.dll of its own, which a plain name would find
            HMODULE self = nullptr;
            GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&find_library), &self);
            std::wstring w(32768, L'\0');
            w.resize(GetModuleFileNameW(self, &w[0], static_cast<DWORD>(w.size())));
            const std::size_t i = w.find_last_of(L"\\/");
            w = (i == std::wstring::npos ? std::wstring() : w.substr(0, i + 1)) + L"onnxruntime.dll";
            HMODULE m = LoadLibraryExW(w.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
            if (!m)
            {
                why = "onnxruntime.dll could not be opened (Windows error " + std::to_string(GetLastError()) + "). It must be next to the game, and needs the Visual C++ 2015-2022 runtime";
                return nullptr;
            }
            return reinterpret_cast<GetBase>(reinterpret_cast<void*>(GetProcAddress(m, "OrtGetApiBase")));
        }
#elif defined(__APPLE__) && TARGET_OS_IPHONE
        // onnxruntime.xcframework is a static library that the app links
        GetBase find_library(std::string&) { return &OrtGetApiBase; }
#else
        GetBase find_library(std::string& why)
        {
            // Another extension may have opened it
            if (void* f = dlsym(RTLD_DEFAULT, "OrtGetApiBase")) return reinterpret_cast<GetBase>(f);
#if defined(__APPLE__)
            const char* const names[] = {"libonnxruntime.dylib", "onnxruntime.framework/onnxruntime", "../Frameworks/libonnxruntime.dylib"};
#else
            const char* const names[] = {"libonnxruntime.so", "libonnxruntime.so.1"};
#endif
            std::string dir;
#if !defined(__ANDROID__) // Android knows the folder (it can even be inside the .apk)
            Dl_info info{};
            if (dladdr(reinterpret_cast<void*>(&find_library), &info) && info.dli_fname)
            {
                const std::string p = info.dli_fname;
                const std::size_t i = p.rfind('/');
                dir = i == std::string::npos ? std::string("./") : p.substr(0, i + 1);
            }
#endif
            for (const char* n : names)
            {
                if (void* h = dlopen((dir + n).c_str(), RTLD_NOW | RTLD_LOCAL))
                    if (void* f = dlsym(h, "OrtGetApiBase")) return reinterpret_cast<GetBase>(f);
                if (const char* e = dlerror())
                    if (why.empty()) why = e;
            }
            if (why.empty()) why = "the ONNX Runtime library was not found";
            return nullptr;
        }
#endif

        std::string text(OrtStatus* s)
        {
            if (!s) return "";
            std::string t = g_api->GetErrorMessage(s);
            g_api->ReleaseStatus(s);
            return t.empty() ? "unknown ONNX Runtime error" : t;
        }

        class OrtModel final : public Model
        {
        public:
            ~OrtModel() override
            {
                if (memory_) g_api->ReleaseMemoryInfo(memory_);
                if (session_) g_api->ReleaseSession(session_);
            }

            std::string open(const std::string& onnx, int threads)
            {
                OrtSessionOptions* o = nullptr;
                std::string e = text(g_api->CreateSessionOptions(&o));
                if (!e.empty()) return e;
                const unsigned cores = std::max(1u, std::thread::hardware_concurrency());
                const int n = threads > 0 ? threads : static_cast<int>(std::min(4u, std::max(1u, cores / 2)));
                // Waiting threads must sleep: the default keeps every core busy between two runs
                for (OrtStatus* s : {g_api->SetIntraOpNumThreads(o, n), g_api->SetInterOpNumThreads(o, 1), g_api->SetSessionExecutionMode(o, ORT_SEQUENTIAL),
                                     g_api->SetSessionGraphOptimizationLevel(o, ORT_ENABLE_ALL), g_api->AddSessionConfigEntry(o, "session.intra_op.allow_spinning", "0"),
                                     g_api->AddSessionConfigEntry(o, "session.inter_op.allow_spinning", "0")})
                {
                    const std::string t = text(s);
                    if (e.empty()) e = t;
                }
                if (e.empty()) e = text(g_api->CreateSessionFromArray(g_env, onnx.data(), onnx.size(), o, &session_));
                g_api->ReleaseSessionOptions(o);
                if (e.empty()) e = text(g_api->CreateCpuMemoryInfo(OrtArenaAllocator, OrtMemTypeDefault, &memory_));
                return e;
            }

            bool run(const std::vector<Tensor>& in, std::vector<Tensor>& out, std::string& error) override
            {
                std::vector<const char*> in_names, out_names;
                std::vector<OrtValue*> iv(in.size(), nullptr), ov(out.size(), nullptr);
                error.clear();
                for (std::size_t k = 0; k < in.size() && error.empty(); ++k)
                {
                    const Tensor& t = in[k];
                    in_names.push_back(t.name.c_str());
                    const bool whole = !t.i.empty();
                    void* data = whole ? static_cast<void*>(const_cast<std::int64_t*>(t.i.data())) : static_cast<void*>(const_cast<float*>(t.f.data()));
                    error = text(g_api->CreateTensorWithDataAsOrtValue(memory_, data, whole ? t.i.size() * sizeof(std::int64_t) : t.f.size() * sizeof(float), t.shape.data(), t.shape.size(),
                                                                       whole ? ONNX_TENSOR_ELEMENT_DATA_TYPE_INT64 : ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT, &iv[k]));
                }
                for (const Tensor& t : out) out_names.push_back(t.name.c_str());
                if (error.empty()) error = text(g_api->Run(session_, nullptr, in_names.data(), iv.data(), iv.size(), out_names.data(), out_names.size(), ov.data()));
                for (std::size_t k = 0; k < out.size() && error.empty(); ++k) error = take(ov[k], out[k]);
                for (OrtValue* v : iv)
                    if (v) g_api->ReleaseValue(v);
                for (OrtValue* v : ov)
                    if (v) g_api->ReleaseValue(v);
                return error.empty();
            }

        private:
            static std::string take(OrtValue* v, Tensor& t)
            {
                OrtTensorTypeAndShapeInfo* info = nullptr;
                std::string e = text(g_api->GetTensorTypeAndShape(v, &info));
                if (!e.empty()) return e;
                std::size_t rank = 0, count = 0;
                ONNXTensorElementDataType type = ONNX_TENSOR_ELEMENT_DATA_TYPE_UNDEFINED;
                e = text(g_api->GetDimensionsCount(info, &rank));
                t.shape.assign(rank, 0);
                if (e.empty()) e = text(g_api->GetDimensions(info, t.shape.data(), rank));
                if (e.empty()) e = text(g_api->GetTensorShapeElementCount(info, &count));
                if (e.empty()) e = text(g_api->GetTensorElementType(info, &type));
                g_api->ReleaseTensorTypeAndShapeInfo(info);
                if (!e.empty()) return e;
                if (type != ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT) return "the voice's output is not made of floats";
                void* data = nullptr;
                e = text(g_api->GetTensorMutableData(v, &data));
                if (!e.empty()) return e;
                const float* f = static_cast<const float*>(data);
                t.f.assign(f, f + count);
                return "";
            }

            OrtSession* session_ = nullptr;
            OrtMemoryInfo* memory_ = nullptr;
        };
    }

    std::string Runtime::open()
    {
        const std::lock_guard<std::mutex> hold(g_lock);
        if (g_env) return "";
        std::string why;
        const GetBase base = find_library(why);
        if (!base) return why.empty() ? "the library has no OrtGetApiBase" : why;
        g_version = base()->GetVersionString();
        g_api = base()->GetApi(ORT_API_VERSION);
        if (!g_api) return "ONNX Runtime " + g_version + " is older than the 1." + std::to_string(ORT_API_VERSION) + " that GMPiper needs";
        const std::string e = text(g_api->CreateEnv(ORT_LOGGING_LEVEL_FATAL, "gmpiper", &g_env));
        if (!e.empty()) return e;
        (void)text(g_api->DisableTelemetryEvents(g_env)); // Windows: no trace events for Microsoft
        return "";
    }

    std::string Runtime::version()
    {
        (void)open();
        return g_version;
    }

    std::unique_ptr<Model> Runtime::load(const std::string& onnx, int threads, std::string& error)
    {
        error = open();
        if (!error.empty()) return nullptr;
        auto m = std::make_unique<OrtModel>();
        error = m->open(onnx, threads);
        if (!error.empty()) return nullptr;
        return m;
    }
}
