#!/bin/bash
# Tries the app in the emulator that is running: starts it, touches it (or, on a television, presses the remote), turns the screen, leaves and
# comes back. Pictures go to shots/. Fails if the app is not running at the end.   android/try.sh phone|tv
K=$1; P=com.znidz.livinggrid; ADB=$(command -v adb); adb() { timeout -k 5 ${T:-60} "$ADB" "$@"; }; mkdir -p shots
snap() { adb exec-out screencap -p > "shots/$K-$1.png"; }
key() { for k in "$@"; do adb shell input keyevent $k; sleep .6; done; }
adb shell settings put secure immersive_mode_confirmations confirmed; adb shell settings put system accelerometer_rotation 0
adb install build/Living-Grid-Android.apk || exit 1
for t in 1 2 3; do T=40 adb shell am start -W -n $P/.GridActivity 2>&1 | grep -E "Status|TotalTime" && break; echo "the start got stuck, try $t"; adb shell am force-stop $P; sleep 5; done
sleep 12; snap 1; SZ=$(adb shell wm size | grep -oE '[0-9]+x[0-9]+' | tail -1); W=${SZ%x*}; H=${SZ#*x}; echo "screen $W x $H"
if [ "$K" = tv ]; then
  key DPAD_LEFT DPAD_UP DPAD_CENTER; snap 2; key BACK; sleep 1; snap 3; key DPAD_DOWN DPAD_CENTER; sleep 1; snap 4; key BACK; sleep 4; snap 5
else
  adb shell input tap $((W/2)) $((H/3)); sleep 1; snap 2; adb shell input swipe $((W/2)) $((H/2)) $((W*9/10)) $((H/3)) 1500; snap 3
  adb shell input tap $((W/10)) $((H*95/100)); sleep 2; snap 4; adb shell input tap $((W/2)) $((H/50)); sleep 1
  adb shell settings put system user_rotation 1; sleep 6; snap 5; adb shell settings put system user_rotation 0; sleep 4
fi
key HOME; sleep 3; adb shell am start -W -n $P/.GridActivity > /dev/null; sleep 6; snap 6
echo "--- its own log"; adb shell run-as $P cat files/log.txt; adb shell run-as $P cat files/settings.txt | tr '\n' ' '; echo
adb logcat -d > shots/log-$K.txt; grep -E " F |FATAL|UnsatisfiedLink|AndroidRuntime: |backtrace|#0[0-9] pc" shots/log-$K.txt | cut -c20-220 | tail -40
adb shell pidof $P > /dev/null && echo "$K: still running" || { echo "$K: NOT RUNNING"; exit 1; }
