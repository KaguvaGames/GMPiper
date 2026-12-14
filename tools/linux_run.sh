#!/bin/bash
# Builds libGMPiper.so in the Ubuntu VM (ssh ubuntuvm; its 22.04 area, so that it also loads there), brings it here,
# then compiles the demo for Linux and runs its autotest on the VM's desktop. Result in _dl/linux.log.
#     bash tools/linux_run.sh [build|run]
cd "$(dirname "$0")/.."
X=source/GMPiper_gml/extensions/GMPiper
if [ "${1:-build}" = build ]; then
    tar cf - -C "$X" --exclude=out source | ssh ubuntuvm 'mkdir -p ~/Github/GMPiper/ext && cd ~/Github/GMPiper/ext && tar xf - 2>/dev/null'
    ssh ubuntuvm 'cd ~/Github/GMPiper/ext/source && touch src/*/*.cpp && jammy cmake --preset linux-clang-x64-release </dev/null 2>&1 | grep -i "error" ; jammy cmake --build --preset linux-clang-x64-release -j3 </dev/null 2>&1 | grep -E "error|warning:|Linking|Copying" | head -30; ls -la ..'
    scp -q ubuntuvm:Github/GMPiper/ext/libGMPiper.so "$X/" || exit 1
fi
bash "${GM_LINUX:?set it to your script that builds a GameMaker project for Linux}" source/GMPiper_gml/GMPiper.yyp gmpiper || exit 1
ssh ubuntuvm 'LXRUN_TIMEOUT=1200 lxrun gmpiper GMPIPER_AUTOTEST=1 </dev/null' > _dl/linux.log 2>&1
grep -v "PASS" _dl/linux.log
scp -q 'ubuntuvm:.config/GMPiper/gmpiper_autotest_*.png' _dl/ 2>/dev/null
