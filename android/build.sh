#!/bin/bash
# Builds build/Living-Grid-Android.apk. Needs the Android SDK and NDK (ANDROID_HOME, ANDROID_NDK_HOME), a JDK and curl. No Gradle.
#   ABIS="arm64-v8a armeabi-v7a"     the processors it is for. Many televisions are 32-bit. x86_64 is for the emulator
#   DEBUG=1                          lets adb look into the app's own folder (android/try.sh)
#   APP_VERSION=9.9 APK=x.apk       call it another version and put it elsewhere, to try an update with
#   PLAY=1                           for Google Play: no UPDATE in the menu, no internet, and build/Living-Grid-Play.aab (android/play.sh)
#   KEYSTORE_FILE, KEYSTORE_PASS     the signing key; without them a throwaway one is made
set -e; cd "$(dirname "$0")/.."; ROOT=$PWD; OUT=$ROOT/build/android${PLAY:+-play}; DEPS=$ROOT/build/deps; ABIS=${ABIS:-arm64-v8a armeabi-v7a}; SDL=2.30.10
BT=$(ls -d "$ANDROID_HOME"/build-tools/3[4-9]* | sort -V | tail -1); JAR=$(ls "$ANDROID_HOME"/platforms/android-3[4-9]/android.jar | sort -V | tail -1); echo "tools: $BT, $JAR, $ANDROID_NDK_HOME"
mkdir -p "$DEPS/inc"; [ -d "$DEPS/SDL2" ] || { curl -fsSL "https://github.com/libsdl-org/SDL/releases/download/release-$SDL/SDL2-$SDL.tar.gz" | tar xz -C "$DEPS"; mv "$DEPS/SDL2-$SDL" "$DEPS/SDL2"; }; ln -sfn ../SDL2/include "$DEPS/inc/SDL2"

"$ANDROID_NDK_HOME/ndk-build" -j"$(nproc)" NDK_PROJECT_PATH="$OUT" LG_PLAY="$PLAY" APP_BUILD_SCRIPT="$ROOT/android/jni/Android.mk" NDK_APPLICATION_MK="$ROOT/android/jni/Application.mk" NDK_OUT="$OUT/obj" NDK_LIBS_OUT="$OUT/lib" LG_ROOT="$ROOT" LG_DEPS="$DEPS" APP_ABI="$ABIS"

rm -rf "$OUT/classes" "$OUT/dex" "$OUT/assets"; mkdir -p "$OUT/classes" "$OUT/dex" "$OUT/assets"
javac -nowarn -source 8 -target 8 -Xlint:-options -classpath "$JAR" -d "$OUT/classes" $(find "$DEPS/SDL2/android-project/app/src/main/java" "$ROOT/android/java" ${PLAY:+"$ROOT/android/play"} -name '*.java' ${PLAY:+! -path "$ROOT/android/java/*/Update.java"})
"$BT/d8" --release --min-api 24 --lib "$JAR" --output "$OUT/dex" $(find "$OUT/classes" -name '*.class')

cp LICENSE CREDITS.md OFL.txt "$OUT/assets/"; cp src/engine/x0x/LICENSE "$OUT/assets/LICENSE-ReplicantX0X.txt"; cp "$DEPS/SDL2/LICENSE.txt" "$OUT/assets/LICENSE-SDL2.txt"
VERSION=$(sed -n 's/^#define VERSION "\(.*\)"/\1/p' src/main.c); VERSION=${APP_VERSION:-$VERSION}; sed "s/versionCode=\"[0-9]*\"/versionCode=\"${VERSION_CODE:-1}\"/; s/versionName=\"[^\"]*\"/versionName=\"$VERSION\"/${DEBUG:+; s/<application /<application android:usesCleartextTraffic=\"true\" /}" android/AndroidManifest.xml > "$OUT/AndroidManifest.xml"
# Play wants Android 16 (36) as the target. From there on Back no longer comes as a key unless the app asks for it
[ -z "$PLAY" ] || sed -i '/for UPDATE in the menu/d; /android.permission.INTERNET/d; /REQUEST_INSTALL_PACKAGES/d; s/targetSdkVersion="[0-9]*"/targetSdkVersion="36"/; s/<application /<application android:enableOnBackInvokedCallback="false" /' "$OUT/AndroidManifest.xml"
rm -f "$OUT/un.apk" "$OUT/al.apk"; "$BT/aapt" package -f ${DEBUG:+--debug-mode} -M "$OUT/AndroidManifest.xml" -S android/res -A "$OUT/assets" -I "$JAR" -F "$OUT/un.apk"
(cd "$OUT/dex" && "$BT/aapt" add "$OUT/un.apk" classes.dex > /dev/null); (cd "$OUT" && for a in $ABIS; do for l in SDL2 main; do "$BT/aapt" add un.apk lib/$a/lib$l.so > /dev/null; done; done)
"$BT/zipalign" -f -p 4 "$OUT/un.apk" "$OUT/al.apk"
if [ -z "$KEYSTORE_FILE" ]; then KEYSTORE_FILE=$OUT/throwaway.keystore; KEYSTORE_PASS=throwaway; echo "signing with a throwaway key"; [ -f "$KEYSTORE_FILE" ] || keytool -genkeypair -keystore "$KEYSTORE_FILE" -storepass throwaway -keypass throwaway -alias grid -keyalg RSA -keysize 2048 -validity 20000 -dname "CN=Living Grid" 2> /dev/null; fi
export KEYSTORE_PASS; [ -z "$PLAY" ] || { export ROOT OUT DEPS BT JAR ABIS KEYSTORE_FILE; exec bash android/play.sh; }
APK=${APK:-$ROOT/build/Living-Grid-Android.apk}; "$BT/apksigner" sign --ks "$KEYSTORE_FILE" --ks-pass env:KEYSTORE_PASS --key-pass env:KEYSTORE_PASS --out "$APK" "$OUT/al.apk"; "$BT/apksigner" verify --print-certs "$APK" | grep -E "DN|SHA-256" | head -2; ls -la "$APK"
