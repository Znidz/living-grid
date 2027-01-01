#!/bin/bash
# Run by android/build.sh when PLAY=1. Packs what it has compiled as build/Living-Grid-Play.aab, the file Google Play takes,
# and makes the app that Play would install from it, build/Living-Grid-Android.apk, for android/try.sh.
set -e; BUNDLETOOL=1.18.1; SUM=675786493983787ffa11550bdb7c0715679a44e1643f3ff980a529e9c822595c; B=$OUT/bundle; AAB=$ROOT/build/Living-Grid-Play.aab; T=$DEPS/bundletool-$BUNDLETOOL.jar
[ -f "$T" ] || curl -fsSL -o "$T" "https://github.com/google/bundletool/releases/download/$BUNDLETOOL/bundletool-all-$BUNDLETOOL.jar"; echo "$SUM  $T" | sha256sum -c - > /dev/null
rm -rf "$B" "$AAB"; mkdir -p "$B/base/manifest" "$B/base/dex"
"$BT/aapt2" compile --dir "$ROOT/android/res" -o "$B/res.zip"
"$BT/aapt2" link --proto-format --auto-add-overlay ${DEBUG:+--debug-mode} --manifest "$OUT/AndroidManifest.xml" -I "$JAR" -A "$OUT/assets" -o "$B/linked.zip" "$B/res.zip"
(cd "$B/base" && unzip -q ../linked.zip && mv AndroidManifest.xml manifest/ && cp "$OUT/dex/classes.dex" dex/)
for a in $ABIS; do mkdir -p "$B/base/lib/$a"; cp "$OUT/lib/$a/libSDL2.so" "$OUT/lib/$a/libmain.so" "$B/base/lib/$a/"; done
(cd "$B/base" && zip -q -r -D ../base.zip .)
echo '{"optimizations":{"uncompressNativeLibraries":{"enabled":true,"alignment":"PAGE_ALIGNMENT_16K"}}}' > "$B/config.json"
java -jar "$T" build-bundle --modules="$B/base.zip" --config="$B/config.json" --output="$AAB"
ALIAS=$(keytool -list -keystore "$KEYSTORE_FILE" -storepass:env KEYSTORE_PASS 2> /dev/null | sed -n 's/^\([^,]*\),.*PrivateKeyEntry.*/\1/p' | head -1)
jarsigner -keystore "$KEYSTORE_FILE" -storepass:env KEYSTORE_PASS -keypass:env KEYSTORE_PASS "$AAB" "$ALIAS" > /dev/null
( umask 077; printf %s "$KEYSTORE_PASS" > "$B/pass" ); trap 'rm -f "$B/pass"' EXIT
java -jar "$T" build-apks --bundle="$AAB" --mode=universal --ks="$KEYSTORE_FILE" --ks-key-alias="$ALIAS" --ks-pass="file:$B/pass" --key-pass="file:$B/pass" --output="$B/app.apks"
unzip -p "$B/app.apks" universal.apk > "$ROOT/build/Living-Grid-Android.apk"
"$BT/zipalign" -c -P 16 4 "$ROOT/build/Living-Grid-Android.apk" && echo "ready for 16 KB pages"
"$BT/aapt2" dump badging "$ROOT/build/Living-Grid-Android.apk" | grep -E "^package|targetSdk|uses-permission|native-code|leanback"; ls -la "$AAB"
if "$BT/aapt2" dump permissions "$ROOT/build/Living-Grid-Android.apk" | grep -E "INTERNET|REQUEST_INSTALL"; then echo "the Play version must not ask for these"; exit 1; fi
