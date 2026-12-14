#!/bin/bash
# Proves that streaming is free of joins: builds tools/cli/say.cpp twice (normal, and with whole sentences in one piece)
# and compares the audio of both. Runs on macOS:
#     bash tools/cli/check_windows.sh <work folder with libonnxruntime.dylib> <folder with the voices> <python with numpy>
# Result 2026-12-12: at most 1 of 32768 apart for joe, kristin, vctk, davefx, carlfm and sharvard.
R="$(cd "$(dirname "$0")/../.." && pwd)"; S="$R/source/GMPiper_gml/extensions/GMPiper/source"; V="$(cd "$2" && pwd)"; PY="$3"
cd "$1" || exit 1
for d in A B; do F=""; [ $d = B ] && F=-DGPP_WHOLE_SENTENCES; [ -f data.o ] || clang++ -std=c++17 -O1 -I$S/src -I$S/src/core -c $S/src/core/pp_en_data.cpp -o data.o
 clang++ -std=c++17 -O2 $F -I$S/src -I$S/src/core -I$S/src/native -I$S/third_party/onnxruntime $(ls $S/src/core/*.cpp | grep -v en_data) data.o $S/src/native/pp_ort.cpp $S/src/native/pp_worker.cpp $R/tools/cli/say.cpp -o say$d || exit 1; done
cat > cmp.py <<'P'
import sys,wave,numpy as np
def r(p):
    w=wave.open(p); return np.frombuffer(w.readframes(w.getnframes()),dtype=np.int16).astype(float)
a,b=r(sys.argv[1]),r(sys.argv[2])
n=min(len(a),len(b)); d=a[:n]-b[:n]
ja=np.abs(np.diff(a)); jb=np.abs(np.diff(b))
print("%s len %d %d  diff rms %.2f max %.0f  signal rms %.0f  snr %.1f dB; largest jump pieces %.0f at %d, whole %.0f at %d"%(sys.argv[3],len(a),len(b),np.sqrt((d**2).mean()),np.abs(d).max(),np.sqrt((b**2).mean()),20*np.log10(np.sqrt((b**2).mean())/max(1e-9,np.sqrt((d**2).mean()))),ja.max(),ja.argmax(),jb.max(),jb.argmax()))
P
for v in en_US-joe-medium:0 en_US-kristin-medium:0 en_GB-vctk-medium:5 es_ES-davefx-medium:0 es_ES-carlfm-x_low:0 es_ES-sharvard-medium:1; do n=${v%%:*}; s=${v##*:}; T="Good morning captain, the old lighthouse on the rocks needs three new lamps, some paint, and a keeper who does not sleep."; case $n in es*) T="Buenos días capitán, el viejo faro de las rocas necesita tres lámparas nuevas, pintura y un farero que no se duerma.";; esac
for d in A B; do echo "$T" | ./say$d $V/$n.onnx cmp$d.wav $s > /dev/null; done; $PY cmp.py cmpA.wav cmpB.wav $n; done
