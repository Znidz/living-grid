#!/bin/bash
# UPDATE in the menu of Living Grid on a handheld.   update.sh look     prints the newest version on GitHub
#                                                    update.sh get 0.8  fetches it and puts it in place of this one. Settings stay
cd "$(dirname "$0")" || exit 1; FROM=${LG_FROM:-https://github.com/Znidz/living-grid/releases}; T=update.tmp
case $1 in
look) if command -v curl > /dev/null; then H=$(curl -sI -m 20 "$FROM/latest"); else H=$(wget -S --spider --max-redirect=0 -T 20 "$FROM/latest" 2>&1); fi
  V=$(printf '%s\n' "$H" | tr -d '\r' | sed -n 's/^ *[Ll]ocation: .*\/v\([0-9][0-9.]*\)\( .*\)*$/\1/p' | head -1); [ -n "$V" ] || exit 1; echo "$V" ;;
get) case $2 in ''|*[!0-9.]*) exit 1;; esac; rm -rf "$T"; mkdir "$T" || exit 1; trap 'rm -rf "$T"' EXIT; U="$FROM/download/v$2/Living-Grid-R36S.zip"
  if command -v curl > /dev/null; then curl -sfL -m 300 -o "$T/new.zip" "$U"; else wget -q -T 60 -O "$T/new.zip" "$U"; fi || exit 1
  if command -v unzip > /dev/null; then unzip -q "$T/new.zip" -d "$T"; else python3 -c 'import sys,zipfile;z=zipfile.ZipFile(sys.argv[1]);sys.exit(1) if z.testzip() else z.extractall(sys.argv[2])' "$T/new.zip" "$T"; fi || exit 2
  head -1 "$T/livinggrid/README.txt" | grep -qwF "$2" && [ -s "$T/livinggrid/livinggrid" ] || exit 2
  chmod +x "$T/livinggrid/livinggrid" "$T/Living Grid.sh" 2> /dev/null; sync
  for f in "$T"/livinggrid/*; do mv -f "$f" . || exit 3; done      # each file changes places in one go, so a power cut leaves the old one or the new one
  [ -f "../Living Grid.sh" ] && { cp "$T/Living Grid.sh" "../.lg.new" && mv -f "../.lg.new" "../Living Grid.sh"; }; sync ;;
*) exit 1 ;;
esac
