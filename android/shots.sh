#!/bin/bash
K=$1; P=com.znidz.livinggrid; ADB=$(command -v adb); adb() { timeout -k 5 60 "$ADB" "$@"; }; mkdir -p shots
snap() { adb exec-out screencap -p > "shots/$K-$1.png"; }
key() { for k in "$@"; do adb shell input keyevent $k; sleep .7; done; }
adb shell settings put secure immersive_mode_confirmations confirmed; adb shell settings put system accelerometer_rotation 0
adb shell run-as $P true 2>/dev/null; adb install build/Living-Grid-Android.apk || exit 1; [ "$K" = tv ] && sleep 40
adb shell run-as $P sh -c "'mkdir -p files; touch files/debug'"
for t in 1 2 3; do adb shell am start -W -n $P/.GridActivity | grep Status && break; sleep 5; done; sleep 15
foc() { echo "FOCUS $1: $(adb shell dumpsys window | grep -m1 mCurrentFocus)"; }
foc start; snap 00; key BACK; sleep 2; foc back1; snap b1; adb shell run-as $P cat files/log.txt | tail -5; adb shell pidof $P || echo "GONE"
adb logcat -d | grep -E "FATAL|AndroidRuntime|livinggrid|ActivityTaskManager" | tail -40 | cut -c1-220
adb shell am start -W -n $P/.GridActivity | grep Status; sleep 6; key BACK; sleep 1; foc back2; key BACK; sleep 1; foc back3
adb shell am start -W -n $P/.GridActivity | grep Status; sleep 4
W=1080; H=2400; bar() { adb shell "input tap $((W/2)) $((H/3)); sleep 1; input tap $1 $((H*95/100))"; }
for l in 01 02 03 04 05 06 07 08 09 10 11; do bar $((W/2)); sleep 1; bar $((W*30/100)); sleep 9; snap $l; done
foc end
pip3 install -q --break-system-packages pillow; python3 android/emit.py
