#!/bin/bash
K=$1; P=com.znidz.livinggrid; ADB=$(command -v adb); adb() { timeout -k 5 60 "$ADB" "$@"; }; mkdir -p shots
snap() { adb exec-out screencap -p > "shots/$K-$1.png"; }
key() { for k in "$@"; do adb shell input keyevent $k; sleep .7; done; }
adb shell settings put secure immersive_mode_confirmations confirmed; adb shell settings put system accelerometer_rotation 0
adb install build/Living-Grid-Android.apk || exit 1; [ "$K" = tv ] && sleep 40
for t in 1 2 3; do adb shell am start -W -n $P/.GridActivity | grep Status && break; sleep 5; done; sleep 15
# a new mood and the next look each time, with the menu shut
for l in 01 02 03 04 05 06 07 08 09 10 11; do key BACK DPAD_CENTER DPAD_DOWN DPAD_CENTER; [ $l = 03 ] && snap menu; key BACK; sleep 9; snap $l; key BACK DPAD_UP BACK; done
pip3 install -q --break-system-packages pillow; python3 android/emit.py
