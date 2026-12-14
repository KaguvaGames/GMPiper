"""Downloads Piper voices (they are not in this repository: each is 28-137 MB). Every file is checked against a SHA-256.
Python 3.8+, nothing to install.

    python tools/fetch_voices.py                        the demo's voices
    python tools/fetch_voices.py en_US-norman-medium    these voices
    python tools/fetch_voices.py --list                 the voices this repository knows, with size and licence
    python tools/fetch_voices.py --to <folder> ...      another folder than the demo's datafiles/piper

Only voices that a commercial game may use are here (arctic is the exception: read LICENSING.md before shipping any)."""
import argparse, hashlib, os, sys, urllib.request

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FOLDER = os.path.join(ROOT, "source", "GMPiper_gml", "datafiles", "piper")
REVISION = "5e5cbfd83ff2692b1220d72e3effc4a4a62c6dd7"
BASE = "https://huggingface.co/rhasspy/piper-voices/resolve/" + REVISION + "/"
DEMO = ["en_US-joe-medium", "en_US-kristin-medium", "en_GB-vctk-medium", "es_ES-davefx-medium", "es_ES-carlfm-x_low"]

# name: (folder, bytes, sha-256 of .onnx, sha-256 of .onnx.json, licence, what it is)
VOICES = {
    "en_US-joe-medium": ("en/en_US/joe/medium", 63221984, "abf4b998e34045cbd00eaf050de2de620f81ded6eb8b85a24b022a1c2b3f08d2",
        "9b91a652090ffa8a49e36569afa9acc8ead2b3a22a950e8e6ca11914f3e85d56", "CC0", "American man"),
    "en_US-kristin-medium": ("en/en_US/kristin/medium", 63531379, "5849957f929cbf720c258f8458692d6103fff2f0e3d3b19c8259474bb06a18d4",
        "5681426d4aead22195de70531eeeeddb46493cfaffc5764b2ea3db73428b651c", "public domain", "American woman"),
    "en_US-norman-medium": ("en/en_US/norman/medium", 63531379, "b9739443232a80a59c7d18810dd856899bf16a7964725f5ab81ea49b1351cb71",
        "6c2db7f558a4a8deb9fe822583c1c5105f6c4e834dd0f9de8ad17a888ee9fe1d", "public domain", "American man, older"),
    "en_US-ljspeech-medium": ("en/en_US/ljspeech/medium", 63531379, "6f52a751e2349abe7a76735eb09dc1875298c77ea2342ffd2fef79ff81b87f22",
        "141d612cc0a95ed7efc1ca936b845c2364967f2e9217c5dbfcf69fc4d6c65860", "public domain", "American woman, reads aloud"),
    "en_US-ljspeech-high": ("en/en_US/ljspeech/high", 114199011, "5d4f08ba6a2a48c44592eed3ce56bf85e9de3dd4e20df90541ae68a8310c029a",
        "7e1f4634af596d83cca997fb7a931ba80b70f8a316a2655ee69c55365e0ace14", "public domain", "the same, larger and better"),
    "en_US-john-medium": ("en/en_US/john/medium", 63531379, "789c6c875726e627ddee93d51d8727859abe9c091c3d141591f4b83c2072e988",
        "af60f177b6b550f3d7a302720c0fb89e7f94a82b5dca464775ef63b1c69ba09a", "public domain", "American man"),
    "en_US-bryce-medium": ("en/en_US/bryce/medium", 63531379, "dc9caa6c313199ffb5ac698b6e542fa6cba388aeaf2731e25262e33b9810aef1",
        "7ceb1bc4af6d4e41b6d1edbb86c67e91e01eaa71f66db4cd0ae92ac704d415be", "public domain", "American man"),
    "en_US-arctic-medium": ("en/en_US/arctic/medium", 76786611, "9b803538c3d507a8cc74d8df2361419ddd8101a4927b6c6765f86d5dd9fa65a4",
        "732249ec179685eddad8dcf03ee5514cd80325aebe6103e95ff63561a2194b4d", "CMU / unclear", "18 speakers; only some have a clear licence, see LICENSING.md"),
    "en_GB-cori-medium": ("en/en_GB/cori/medium", 63221984, "2e0a55e140de672aa19b182602b407607bd2e6c35fc6020c0b1516053c02e995",
        "7204f5ead17759278419129290e51ebb414f09f7ac6cd0e567532592956bbbac", "CC BY 4.0", "British woman"),
    "en_GB-cori-high": ("en/en_GB/cori/high", 114219352, "470b4dd634c98f8a4850d7626ffc3dfc90774628eeef6605a6dd8f88f30a5903",
        "9e7fb5b5671612c22f3c81cbe46c1ae87b031a4632bcb509e499dad6f1e2adec", "public domain", "British woman, larger and better"),
    "en_GB-vctk-medium": ("en/en_GB/vctk/medium", 76972979, "fc3d92d266b1a6c03af2a38215e0eee430ca7fb360f641d7c3dcb17c7670c0f3",
        "8cc5a7678bf893c35cb6fde5d0812fb7e2b63e1eef54db250afd525277471f2d", "CC BY 4.0", "109 speakers, many accents of English"),
    "en_US-libritts-high": ("en/en_US/libritts/high", 136673811, "9127a559e11603f10b366d1a20ac7426826081dbc521de4c2420c57728d73f0f",
        "2efdc6d7f954588b8180132cbd9b8001933fdd00932c92bc92fd0d2028a9eb3d", "CC BY 4.0", "904 speakers"),
    "es_ES-davefx-medium": ("es/es_ES/davefx/medium", 63221984, "d2c9224e122321aac3c33343957fff4d0f465226cb74c66b0f520ca3f8c0dd07",
        "7d82d069eccca0f87963bd23c33166fe1ef6d24a6b231543931bfe692397f256", "CC0", "Spanish man, Spain"),
    "es_ES-carlfm-x_low": ("es/es_ES/carlfm/x_low", 28130791, "d69677323a907cd4963f42b29c20a98b5d6bfa7f3e64df339915e4650c00d125",
        "d9bdfa9ff01eb2bc9e62e7d2593939d1e4c4d8eb7cf75f972731539d12399966", "public domain", "Spanish man, Spain; the smallest and fastest"),
    "es_ES-sharvard-medium": ("es/es_ES/sharvard/medium", 76753841, "234dc4cf0fdb53ccb76b9b2c4d7ef1330364762674c1b78c1b62d8608c528a54",
        "c3d92a576c2fb5ac5120c9feeb6dd09e6577a564e20c75b91981ee1ceb441a90", "CC BY 3.0", "a man and a woman, Spain"),
    "es_MX-ald-medium": ("es/es_MX/ald/medium", 63221984, "6ca4b9bc22b3fa19792c212822186fa0f34cb73c1bdced6be83e4038aa946e10",
        "94bd0137c7736b2b13ec5c04943e4a0a121b2793ad4bf20c64d625365839edc9", "Unlicense", "Mexican man"),
}


def digest(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def fetch(url, path, want):
    if os.path.exists(path) and digest(path) == want:
        print("  have", os.path.basename(path))
        return
    print("  " + url, flush=True)
    part = path + ".part"
    with urllib.request.urlopen(url, timeout=120) as r, open(part, "wb") as f:
        for block in iter(lambda: r.read(1 << 20), b""):
            f.write(block)
    got = digest(part)
    if got != want:
        os.remove(part)
        sys.exit("%s is not the file this repository was tested with (sha-256 %s)" % (os.path.basename(path), got))
    os.replace(part, path)


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("voices", nargs="*")
    a.add_argument("--list", action="store_true")
    a.add_argument("--to", default=FOLDER)
    o = a.parse_args()
    if o.list:
        for n, v in VOICES.items():
            print("%-24s %4d MB  %-14s %s" % (n, v[1] // 1000000, v[4], v[5]))
        return
    for n in o.voices:
        if n not in VOICES:
            sys.exit("%s is not in the list (see --list). Other voices work too: download both files from %s" % (n, BASE))
    os.makedirs(o.to, exist_ok=True)
    for n in o.voices or DEMO:
        folder, _, onnx, config, _, _ = VOICES[n]
        for ext, want in ((".onnx.json", config), (".onnx", onnx)):
            fetch(BASE + folder + "/" + n + ext, os.path.join(o.to, n + ext), want)
    print("done")


main()
