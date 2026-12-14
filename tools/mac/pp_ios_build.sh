#!/bin/bash
# Builds GMPiper.xcframework and links the whole demo app with it, without signing:
#     bash tools/mac/pp_ios_build.sh [work folder] [iphoneos|iphonesimulator]
# Needs extensions/GMONNXRuntime/iOSSourceFromMac/onnxruntime.zip (tools/fetch_onnxruntime.py ios). It proves the app
# builds and links with both libraries; it runs nothing (the Mac's iOS 27 simulator refuses GameMaker 2024.14 apps:
# "UIScene life cycle is required").
set -u
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
WORK="${1:-/tmp/gmx_gmpiper_ios}"
SDK="${2:-iphoneos}"
export PATH="$HOME/tools/bin:$PATH"
RT=$(ls -d /Users/Shared/GameMakerStudio2/Cache/runtimes/runtime-* | sort -V | tail -1)
IGOR="$RT/bin/igor/osx/arm64/Igor"
UF=$(dirname "$(ls -t "$HOME/Library/Application Support/GameMakerStudio2"/*/licence.plist | head -1)")
OUT="$WORK/out"
rm -rf "$WORK"; mkdir -p "$WORK/proj" "$OUT"

echo "== xcframework"
EXT="$ROOT/source/GMPiper_gml/extensions/GMPiper/source"
(cd "$EXT" && cmake --preset ios-xcframework-native-release > "$OUT/cmake.log" 2>&1 \
    && cmake --build out/build/ios-xcframework-native-release --config Release --target package_ios_xcframework >> "$OUT/cmake.log" 2>&1) \
    || { echo "XCFRAMEWORK BUILD FAILED"; grep -E "error" "$OUT/cmake.log" | head -20; exit 1; }
grep -E "warning:" "$OUT/cmake.log" | grep -v "has no symbols" | sort -u | head -10

echo "== igor ($(basename "$RT"))"
# build a copy of the project, never the repo folder (Igor writes beside it)
cp -R "$ROOT/source/GMPiper_gml/." "$WORK/proj/"
rm -rf "$WORK/proj/extensions/GMPiper/source/out"
(cd "$WORK" && "$IGOR" -j=8 "--project=$WORK/proj/GMPiper.yyp" --config=Default "--rp=$RT" "--uf=$UF" \
    "--cache=$WORK/cache" "--temp=$WORK/temp" "--of=$WORK/bin/game.ios" "--tf=$WORK/bin/GMPiper.ipa" -r=VM -- ios Package \
    > "$OUT/igor.log" 2>&1)
XP="$WORK/bin/GMPiper"
[ -d "$XP/GMPiper.xcodeproj" ] || { echo "IGOR MADE NO XCODE PROJECT"; grep -iE "error" "$OUT/igor.log" | head -20; exit 1; }
# Igor leaves Fw/ empty when it runs on the Mac itself (the IDE unzips the framework when it builds remotely)
unzip -q -o "$WORK/proj/extensions/GMPiper/iOSSourceFromMac/GMPiper.zip" -d "$XP/Fw"
unzip -q -o "$WORK/proj/extensions/GMONNXRuntime/iOSSourceFromMac/onnxruntime.zip" -d "$XP/Fw"
ls "$XP/Fw"

echo "== xcodebuild ($SDK, no signing)"
[ "$SDK" = iphoneos ] && DEST="generic/platform=iOS" || DEST="generic/platform=iOS Simulator"
(cd "$XP" && xcodebuild -project GMPiper.xcodeproj -scheme GMPiper -configuration Release -sdk "$SDK" \
    -destination "$DEST" -derivedDataPath "$WORK/dd" CODE_SIGNING_ALLOWED=NO \
    IPHONEOS_DEPLOYMENT_TARGET=15.0 build > "$OUT/xcodebuild.log" 2>&1)
if ! grep -q "BUILD SUCCEEDED" "$OUT/xcodebuild.log"; then
    echo "XCODEBUILD FAILED"; grep -E "error:|Undefined symbols|referenced from" "$OUT/xcodebuild.log" | sort -u | head -30; exit 1
fi
APP="$WORK/dd/Build/Products/Release-$SDK/GMPiper.app"
echo "build ok: $APP"
lipo -info "$APP/GMPiper"
echo "piper functions in the app: $(nm "$APP/GMPiper" 2>/dev/null | grep -c '__EXT_NATIVE__piper_')"
echo "ONNX Runtime in the app: $(nm "$APP/GMPiper" 2>/dev/null | grep -c 'OrtGetApiBase')"
ls "$APP/Frameworks" 2>/dev/null; ls -la "$APP/GMPiper"
find "$APP" -iname "*.onnx*" | sed 's|.*/GMPiper.app/||'
du -sh "$APP"
