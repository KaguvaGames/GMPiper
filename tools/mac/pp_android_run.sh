#!/bin/bash
# On the Mac mini: installs an autotest APK on the shared emulator, waits for "done RESULT" and prints the test's log.
#     bash pp_android_run.sh <apk> [seconds]
# Like ~/tools/emu_run.sh and with the same lock (one user at a time), but it goes on when adb loses the emulator for a
# while: opening an app with 300 MB of voices on a busy Mac does that.
export JAVA_HOME=~/tools/jdk17/Contents/Home ANDROID_HOME=~/Library/Android/sdk
A="$ANDROID_HOME/platform-tools/adb -s emulator-5554"
P=com.kaguva.gmpiper; O=~/emu/$P; L=~/emu/.lock
for i in $(seq 1 1400); do
    mkdir $L 2>/dev/null && { echo $$ > $L/pid; break; }
    P0=$(cat $L/pid 2>/dev/null); [ -n "$P0" ] && ! kill -0 "$P0" 2>/dev/null && rm -rf $L
    sleep 5
done
[ "$(cat $L/pid 2>/dev/null)" = $$ ] || { echo "emulator busy"; exit 9; }
trap 'rm -rf $L' EXIT
bash ~/tools/emu_start.sh </dev/null >/dev/null 2>&1
rm -rf $O; mkdir -p $O
$A uninstall $P >/dev/null 2>&1
$A install -r -g "$1" 2>&1 | tail -1
$A logcat -G 8M; $A logcat -c
$A shell am start -n "$P/$P.RunnerActivity" >/dev/null 2>&1
END=$(( $(date +%s) + ${2:-900} )); R="time limit"; GONE=0
while [ $(date +%s) -lt $END ]; do
    if grep -q "page: a conversation" $O/log.txt 2>/dev/null; then sleep 0.5; else sleep 4; fi
    $A logcat -d > $O/new.txt 2>/dev/null && [ -s $O/new.txt ] && mv $O/new.txt $O/log.txt
    grep -q "GMPIPER done RESULT" $O/log.txt 2>/dev/null && { R="finished"; break; }
    S=$($A shell "echo alive; pidof $P" 2>/dev/null)   # nothing at all: adb lost the emulator, wait
    if echo "$S" | grep -q alive && [ "$(echo "$S" | wc -l)" -lt 2 ]; then
        GONE=$((GONE + 1)); [ $GONE -ge 4 ] && { R="the app is gone"; break; }
    else GONE=0; fi
    if [ ! -s $O/shot.png ] && grep -q "screenshot type" $O/log.txt 2>/dev/null; then $A exec-out screencap -p > $O/shot.png; fi
done
echo "end: $R"
grep -E "FATAL|signal [0-9]+ \(SIG|UnsatisfiedLink|dlopen failed|Force finishing.*$P|Killing.*$P" $O/log.txt | head -8
grep "GMPIPER" $O/log.txt | sed 's/.*GMPIPER //'
$A shell am force-stop $P; $A uninstall $P >/dev/null 2>&1
