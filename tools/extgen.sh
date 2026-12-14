#!/bin/bash
# Regenerates the extgen glue on the Mac mini (extgen runs there: ~/tools/extgen/extgen) and copies the generated
# files back. Run from Git Bash on the laptop:   bash tools/extgen.sh
# Sends spec.gmidl, config.json and the extension .yy; brings back only generated files (never src/ or the hand-written
# Java / JS), then fixes ExtensionCore for HTML5 and refreshes the .yy files (tools/gen_project.py).
set -eu
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
REMOTE='~/Github/GMPiper'
EXT=source/GMPiper_gml/extensions/GMPiper
cd "$ROOT"
tar cf - "$EXT/source/spec.gmidl" "$EXT/source/config.json" "$EXT/GMPiper.yy" "$EXT/GMPiper.ext" |
    ssh -o BatchMode=yes macmini "mkdir -p $REMOTE && cd $REMOTE && tar xf - && mkdir -p docs source/GMPiper_gml/scripts/GMPiper_API source/GMPiper_gml/scripts/ExtensionCore_api && cd $EXT/source && ~/tools/extgen/extgen --config config.json | tail -15"
ssh -o BatchMode=yes macmini "cd $REMOTE && tar cf - $EXT/source/code_gen $EXT/source/CMakeLists.txt $EXT/source/CMakePresets.json \
    $EXT/source/cmake $EXT/source/extgen.schema.json $EXT/source/config.json $EXT/AndroidSource/Java/code_gen \
    $EXT/injections $EXT/GMPiper.yy source/GMPiper_gml/scripts/GMPiper_API/GMPiper_API.gml \
    source/GMPiper_gml/scripts/ExtensionCore_api/ExtensionCore_api.gml docs/extgen_docs.js" | tar xf -
perl tools/patch_extcore_web.pl source/GMPiper_gml/scripts/ExtensionCore_api/ExtensionCore_api.gml

python tools/gen_project.py
