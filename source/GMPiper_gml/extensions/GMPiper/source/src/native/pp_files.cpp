#include "pp_files.h"

#include <cstdio>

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
#ifdef __ANDROID__
#include <android/asset_manager.h>
#include <android/asset_manager_jni.h>
#include <jni.h>
#endif

namespace gpp::files
{
    namespace
    {
#ifdef _WIN32
        std::wstring wide(const std::string& s)
        {
            const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
            std::wstring w(static_cast<std::size_t>(n > 0 ? n : 0), L'\0');
            if (n > 0) MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), &w[0], n);
            return w;
        }
#endif
        std::FILE* open(const std::string& path, const char* mode)
        {
#ifdef _WIN32
            std::FILE* f = nullptr;
            return _wfopen_s(&f, wide(path).c_str(), wide(mode).c_str()) == 0 ? f : nullptr;
#else
            return std::fopen(path.c_str(), mode);
#endif
        }

        bool whole(const std::string& path, std::string& out)
        {
            std::FILE* f = open(path, "rb");
            if (!f) return false;
            out.clear();
            bool good = true;
#ifdef _WIN32
            if (_fseeki64(f, 0, SEEK_END) == 0)
            {
                const long long n = _ftelli64(f);
#else
            if (std::fseek(f, 0, SEEK_END) == 0)
            {
                const long n = std::ftell(f);
#endif
                good = n >= 0 && n < 0x7FFFFFFF; // a folder answers with a silly size
                if (good)
                {
                    out.resize(static_cast<std::size_t>(n));
                    std::rewind(f);
                    good = out.empty() || std::fread(&out[0], 1, out.size(), f) == out.size();
                }
            }
            else good = false;
            std::fclose(f);
            return good;
        }

#ifndef __ANDROID__
        std::string game_folder() // ends with a slash
        {
#ifdef _WIN32
            return ""; // the game's folder is the current one
#else
            Dl_info info{};
            if (!dladdr(reinterpret_cast<void*>(&whole), &info) || !info.dli_fname) return "";
            const std::string p = info.dli_fname;
            const std::size_t i = p.rfind('/');
            return i == std::string::npos ? std::string("./") : p.substr(0, i + 1);
#endif
        }
#endif

#ifdef __ANDROID__
        AAssetManager* g_assets = nullptr;
        std::string g_save; // the app's own folder

        bool asset(const std::string& name, std::string& out)
        {
            AAsset* a = g_assets ? AAssetManager_open(g_assets, name.c_str(), AASSET_MODE_STREAMING) : nullptr;
            if (!a) return false;
            out.resize(static_cast<std::size_t>(AAsset_getLength64(a)));
            std::size_t done = 0;
            while (done < out.size())
            {
                const int n = AAsset_read(a, &out[done], out.size() - done);
                if (n <= 0) break;
                done += static_cast<std::size_t>(n);
            }
            AAsset_close(a);
            return done == out.size();
        }
#endif
    }

    bool read(const std::string& path, std::string& out)
    {
        if (path.empty()) return false;
        if (whole(path, out)) return true;
        // Igor makes the names of included files lower-case everywhere but on Windows
        std::string low = path;
        for (char& c : low)
            if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
#ifdef __ANDROID__
        if (path[0] != '/') return asset(path, out) || asset(low, out) || whole(g_save + path, out);
        // working_directory + "piper/voice.onnx"
        for (std::size_t i = path.find('/'); i != std::string::npos; i = path.find('/', i + 1))
            if (asset(low.substr(i + 1), out)) return true;
        return false;
#else
        const std::string dir = game_folder();
        if (path[0] != '/')
        {
            for (const char* sub : {"", "games/", "../Resources/", "assets/", "../"}) // games/: iOS
                for (const std::string& p : {path, low})
                    if (whole(dir + sub + p, out)) return true;
            return false;
        }
        // A full path: the folders above the game keep their capitals, so the names are made lower-case one by one
        for (std::size_t i = path.rfind('/'); i != 0 && i != std::string::npos; i = path.rfind('/', i - 1))
            if (whole(path.substr(0, i) + low.substr(i), out)) return true;
        return false;
#endif
    }

    bool write(const std::string& path, const std::string& data)
    {
#ifdef __ANDROID__
        std::FILE* f = open(!path.empty() && path[0] == '/' ? path : g_save + path, "wb");
#else
        std::FILE* f = open(path, "wb");
#endif
        if (!f) return false;
        const bool good = std::fwrite(data.data(), 1, data.size(), f) == data.size();
        return std::fclose(f) == 0 && good;
    }
}

#ifdef __ANDROID__
// AndroidSource/Java/GMPiperEngine.java calls this when the game starts
extern "C" JNIEXPORT void JNICALL Java_com_gamemaker_piper_GMPiperEngine_nativeAttach(JNIEnv* env, jclass, jobject assets, jstring folder)
{
    using namespace gpp::files;
    if (g_assets) return;
    if (const char* c = env->GetStringUTFChars(folder, nullptr))
    {
        g_save = std::string(c) + "/";
        env->ReleaseStringUTFChars(folder, c);
    }
    g_assets = AAssetManager_fromJava(env, env->NewGlobalRef(assets)); // the reference keeps it alive
}
#endif
