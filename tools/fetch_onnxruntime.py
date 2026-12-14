"""Downloads Microsoft's ONNX Runtime (MIT) into the extension GMONNXRuntime. Every file is checked against a SHA-256.
Python 3.8+, nothing to install.

    python tools/fetch_onnxruntime.py            Windows, macOS, Linux and iOS
    python tools/fetch_onnxruntime.py windows    only these platforms
    python tools/fetch_onnxruntime.py web        onnxruntime-web, for HTML5 exports (datafiles/piper/web)

Android needs no download: Gradle fetches com.microsoft.onnxruntime:onnxruntime-android when the game is built.

The version is pinned on purpose. Version 1.23.2 has no telemetry that leaves the device. Microsoft's later binaries hold
its "1DS" telemetry client (seen in 1.32.0 for macOS, Linux and Android): read docs/LICENSING.md before changing it."""
import hashlib, io, os, sys, tarfile, urllib.request, zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GML = os.path.join(ROOT, "source", "GMPiper_gml")
EXT = os.path.join(GML, "extensions", "GMONNXRuntime")
VERSION = "1.23.2"
NUGET = ("https://www.nuget.org/api/v2/package/Microsoft.ML.OnnxRuntime/" + VERSION, "25fe172f7fcdf34f2b5b02c8b997f6b88abc282956849d4af4335af23d0c4e4a")
MAC = ("https://github.com/microsoft/onnxruntime/releases/download/v%s/onnxruntime-osx-universal2-%s.tgz" % (VERSION, VERSION),
       "49ae8e3a66ccb18d98ad3fe7f5906b6d7887df8a5edd40f49eb2b14e20885809")
WEB = ("https://registry.npmjs.org/onnxruntime-web/-/onnxruntime-web-%s.tgz" % VERSION, "0b8707d7efab9a2bea63564d66cad79e897cfd0bd627e5ae000488ffc1c45c7d")
WEB_FILES = ["ort.wasm.min.js", "ort-wasm-simd-threaded.wasm", "ort-wasm-simd-threaded.mjs"]


def get(what):
    url, want = what
    print("downloading", url, flush=True)
    with urllib.request.urlopen(urllib.request.Request(url, headers={"User-Agent": "fetch"})) as r:
        data = r.read()
    got = hashlib.sha256(data).hexdigest()
    if got != want:
        sys.exit("checksum of %s is wrong:\n  got  %s\n  want %s" % (url, got, want))
    return data


def put(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(data)
    print("  %s  %.1f MB" % (os.path.relpath(path, ROOT), len(data) / 1e6))


def main():
    want = sys.argv[1:] or ["windows", "mac", "linux", "ios"]
    bad = [w for w in want if w not in ("windows", "mac", "linux", "ios", "web")]
    if bad:
        sys.exit(__doc__)
    if {"windows", "linux", "ios"} & set(want):
        z = zipfile.ZipFile(io.BytesIO(get(NUGET)))
        if "windows" in want:
            put(os.path.join(EXT, "onnxruntime.dll"), z.read("runtimes/win-x64/native/onnxruntime.dll"))
        if "linux" in want:
            put(os.path.join(EXT, "libonnxruntime.so"), z.read("runtimes/linux-x64/native/libonnxruntime.so"))
        if "ios" in want:  # GameMaker wants <name>.zip with <name>.xcframework in it: it is one already
            put(os.path.join(EXT, "iOSSourceFromMac", "onnxruntime.zip"), z.read("runtimes/ios/native/onnxruntime.xcframework.zip"))
        put(os.path.join(EXT, "LICENSE.txt"), z.read("LICENSE"))
        put(os.path.join(EXT, "ThirdPartyNotices.txt"), z.read("ThirdPartyNotices.txt"))
    if "mac" in want:
        t = tarfile.open(fileobj=io.BytesIO(get(MAC)))
        name = "onnxruntime-osx-universal2-%s/lib/libonnxruntime.%s.dylib" % (VERSION, VERSION)
        member = [m for m in t.getmembers() if m.name.lstrip("./") == name][0]
        put(os.path.join(EXT, "libonnxruntime.dylib"), t.extractfile(member).read())
    if "web" in want:
        t = tarfile.open(fileobj=io.BytesIO(get(WEB)))
        for n in WEB_FILES:
            put(os.path.join(GML, "datafiles", "piper", "web", n), t.extractfile("package/dist/" + n).read())
    print("done. Now: python tools/gen_project.py")


if __name__ == "__main__":
    main()
