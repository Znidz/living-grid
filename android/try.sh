#!/bin/bash
# Tries the app in the emulator that is running: starts it, touches it (or, on a television, presses the remote), turns the screen, leaves and
# comes back. Pictures go to shots/. Fails if the app is not running at the end.   android/try.sh phone|tv
K=$1; P=com.znidz.livinggrid; ADB=$(command -v adb); adb() { timeout -k 5 ${T:-60} "$ADB" "$@"; }; mkdir -p shots; rm -f shots/gone shots/remote-bad
snap() { adb exec-out screencap -p > "shots/$K-$1.png"; }
key() { for k in "$@"; do adb shell input keyevent $k; sleep .6; done; }
adb shell settings put secure immersive_mode_confirmations confirmed; adb shell settings put system accelerometer_rotation 0
adb install build/Living-Grid-Android.apk || exit 1
adb shell run-as $P sh -c "'mkdir -p files; touch files/debug'"; [ "$K" = tv ] && sleep 40                # a debug file: it logs touches. A television takes its time to show its own home screen
for t in 1 2 3; do T=40 adb shell am start -W -n $P/.GridActivity 2>&1 | grep -E "Status|TotalTime" && break; echo "the start got stuck, try $t"; adb shell am force-stop $P; sleep 5; done
sleep 12; adb shell dumpsys window | grep -m1 mCurrentFocus | grep $P || { echo "something else is in front: starting it again"; adb shell am start -W -n $P/.GridActivity > /dev/null; sleep 10; }; snap 1; SZ=$(adb shell wm size | grep -oE '[0-9]+x[0-9]+' | tail -1); W=${SZ%x*}; H=${SZ#*x}; echo "screen $W x $H"
if [ "$K" = tv ]; then
  key DPAD_LEFT DPAD_UP DPAD_CENTER; snap 2; key BACK; sleep 1; snap 3; for l in 2 3 4 5 6 7 8 9 10 11; do key DPAD_CENTER; sleep 3; snap look$l; done; key DPAD_DOWN DPAD_CENTER; sleep 1; snap 4; key BACK; sleep 4; snap 5
  key BACK DPAD_UP DPAD_UP DPAD_UP DPAD_CENTER; sleep 1; snap 8; key BACK; sleep 1; snap 9; key BACK      # the last line but one is ABOUT; Back leads to the menu, and Back again out of it
  # a remote as Android sees a real one (arrows, OK and Back on one device), because "input keyevent" comes from no device at all and SDL treats the two differently
  log() { adb shell run-as $P cat files/log.txt | grep -cE "$1"; }; M=$(log '^menu'); F=$(log '^freeze')
  r() { printf '{"id":1,"command":"inject","events":[1,%d,1,0,0,0]}{"id":1,"command":"delay","duration":150}{"id":1,"command":"inject","events":[1,%d,0,0,0,0]}{"id":1,"command":"delay","duration":2500}' $1 $1; }
  { printf '{"id":1,"command":"register","name":"Test remote","vid":6353,"pid":37888,"bus":"bluetooth","configuration":[{"type":100,"data":[1]},{"type":101,"data":[103,105,106,108,158,172,353]}]}{"id":1,"command":"delay","duration":5000}'; r 353; r 158; r 108; r 158; } > build/remote.json
  adb push build/remote.json /data/local/tmp/remote.json > /dev/null; adb shell uinput /data/local/tmp/remote.json; sleep 2; snap 7
  M=$(($(log '^menu') - M)); F=$(($(log '^freeze') - F)); adb shell run-as $P cat files/log.txt | grep controller; echo "tv remote: Back twice gave $M menu changes and $F freezes"; [ "$M $F" = "2 0" ] || touch shots/remote-bad
else
  adb shell input tap $((W/2)) $((H/3)); sleep 1; snap 2; adb shell input swipe $((W/2)) $((H/2)) $((W*9/10)) $((H/3)) 1500; snap 3
  adb shell input tap $((W/10)) $((H*95/100)); sleep 4; snap 4; adb shell input tap $((W/2)) $((H/50)); sleep 1
  adb shell cmd window user-rotation lock 1; sleep 8; snap 5; adb shell dumpsys window displays | grep -E "mRotation|mLastOrientation|mUserRotation" | head -5; adb shell cmd window user-rotation lock 0; sleep 4
fi
key HOME; sleep 3; adb shell am start -W -n $P/.GridActivity > /dev/null; sleep 6; snap 6
lk() { adb shell "input tap $((W/2)) $((H/3)); sleep 1; input tap $((W/2)) $((H*95/100))"; sleep 2; }      # the buttons hide after 5 seconds: a touch brings them back, then LOOK
if [ "$K" = phone ]; then for l in 02 03 04 05 06 07 08 09 10 11; do lk; snap look$l; done; lk; adb shell run-as $P grep -q MANDALA files/log.txt || { sleep 12; adb shell run-as $P grep -q MANDALA files/log.txt; } || echo "phone: LOOK DID NOT GET ROUND"; fi
echo "--- its own log"; adb shell run-as $P cat files/log.txt; adb shell run-as $P cat files/settings.txt | tr '\n' ' '; echo
adb logcat -d > shots/log-$K.txt; grep -E " F |FATAL|UnsatisfiedLink|AndroidRuntime: |backtrace|#0[0-9] pc" shots/log-$K.txt | cut -c20-220 | tail -40
pip3 install -q --break-system-packages pillow; python3 - $K <<'P'                                              # the pictures, small, into the log
import glob,base64,io,sys
from PIL import Image
o=Image.new('RGB',(1500,1620),(60,60,60)); x=y=0
for f in sorted(glob.glob('shots/'+sys.argv[1]+'-*.png')):
    i=Image.open(f).convert('RGB'); i.thumbnail((490,500) if i.width>i.height else (230,500))
    if x+i.width>1500: x=0; y+=505 if sys.argv[1]=='phone' else 290
    o.paste(i,(x,y)); x+=i.width+8
b=io.BytesIO(); o.save(b,'JPEG',quality=70); s=base64.b64encode(b.getvalue()).decode()
for i in range(0,len(s),4000): print('PIC',s[i:i+4000])
P
[ "$(adb get-state 2> /dev/null)" = device ] || { echo "$K: the emulator itself is gone"; touch shots/gone; exit 1; }
adb shell pidof $P > /dev/null && echo "$K: still running" || { echo "$K: NOT RUNNING"; exit 1; }
[ ! -e shots/remote-bad ] || { echo "$K: BACK ON A REMOTE DOES NOT OPEN AND SHUT THE MENU"; exit 1; }
