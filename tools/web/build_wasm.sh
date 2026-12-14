#!/bin/bash
# Compiles the extension to WebAssembly on the Mac (emsdk 4.0.15) and makes GMPiper.js here. From the laptop, Git Bash.
set -e
cd "$(dirname "$0")/../.."
bash tools/sync_mac.sh
cat > _dl/wasm_mac.sh <<'R'
source ~/tools/emsdk/emsdk_env.sh >/dev/null 2>&1
S=~/Github/GMPiper/source/GMPiper_gml/extensions/GMPiper/source; O=~/gmpiper_wasm; mkdir -p $O; cd $O
INC="-I$S -I$S/src -I$S/src/native -I$S/src/core -I$S/code_gen"
F="-O2 -DNDEBUG -fno-exceptions -fno-rtti -fvisibility=hidden -ffunction-sections -fdata-sections"
rm -f $(ls *.o 2>/dev/null | grep -v en_data)
for f in $S/src/core/*.cpp $S/src/native/GMPiper_native.cpp $S/src/web/*.cpp $S/code_gen/native/*.cpp $S/code_gen/core/*.cpp; do
  [ -s $(basename $f).o ] && [ $(basename $f) = pp_en_data.cpp ] || em++ -std=c++17 $F -Wall -Wextra $INC -c $f -o $(basename $f).o &
done; wait
EXPORTS=$(grep -o '__EXT_NATIVE__[A-Za-z0-9_]*' $S/code_gen/native/GMPiperInternal_exports.h | sort -u | sed 's/^/,_/' | tr -d '\n')
em++ $F *.o -o raw.wasm -sSTANDALONE_WASM --no-entry -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=32MB -sMAXIMUM_MEMORY=2GB -sSTACK_SIZE=1MB \
  -sEXPORTED_FUNCTIONS=_malloc,_free,_gpp_web_step$EXPORTS -sERROR_ON_UNDEFINED_SYMBOLS=0 -sFILESYSTEM=0 -Wl,--gc-sections
WO=$(find ~/tools/emsdk -name wasm-opt -type f | head -1)
$WO raw.wasm -o GMPiper.wasm --all-features --asyncify --pass-arg=asyncify-imports@env.gpp_web_fetch,env.gpp_web_load,env.gpp_web_run -O2
ls -la raw.wasm GMPiper.wasm
R
scp -q _dl/wasm_mac.sh macmini:/tmp/gmpiper_wasm_mac.sh
ssh macmini '~/tools/heavy.sh bash /tmp/gmpiper_wasm_mac.sh </dev/null' 2>&1 | grep -v "^\*\*"
scp -q macmini:gmpiper_wasm/GMPiper.wasm _dl/
python tools/web/make_web.py _dl/GMPiper.wasm
