#!/bin/bash
# Run by GitHub after every test has passed. On main: makes the release if the version in src/main.c is not out yet, otherwise does nothing.
# For a tag or a release made by hand: only adds the files. Needs Living-Grid-Android.apk beside it.
set -e; cd "$(dirname "$0")/.."; V=$(sed -n 's/^#define VERSION "\(.*\)"/\1/p' src/main.c); F="Living-Grid-Android.apk Living-Grid-R36S.zip"
fail() { echo "::error::$1"; exit 1; }
[ -n "$V" ] || fail "no version in src/main.c"
for f in $F; do [ -s "$f" ] || fail "$f is missing"; done
by_hand=0; [ "$GITHUB_REF_TYPE" = tag ] && { by_hand=1; [ "$GITHUB_REF_NAME" = "v$V" ] || fail "the tag is $GITHUB_REF_NAME but the program is $V"; }
out=0; gh release view "v$V" > /dev/null 2>&1 && out=1
if [ $out = 1 ] && [ $by_hand = 0 ]; then echo "v$V is out already: nothing to do"; exit 0; fi
unzip -p Living-Grid-R36S.zip livinggrid/README.txt | head -1 | grep -qwF "$V" || fail "Living-Grid-R36S.zip is not version $V: run ./build.sh"
grep -qF "New in $V:" docs/release-notes.md || fail "docs/release-notes.md does not say what is new in $V"
if [ $out = 1 ]; then gh release upload "v$V" $F --clobber
else gh release create "v$V" $F --latest --target "$GITHUB_SHA" --title "Living Grid $V for Android and the R36S" --notes-file docs/release-notes.md; fi
echo "v$V is out"
