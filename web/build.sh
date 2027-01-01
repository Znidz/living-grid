#!/bin/bash
# Builds docs/index.html, the web version: web/page.html round the engine and picture of the preview. Run preview/build.sh first.
set -e; cd "$(dirname "$0")"; python3 -I - <<'P'
import re,base64,hashlib
s=open('../preview/index.html').read();core=s[s.index("const $=i=>document"):s.index('// ---- controls')];wasm=re.search(r'<script id="wasm" type="text/plain">(.*?)</script>',s,re.S).group(1)
core=core.replace("else{$('say').textContent='This browser can\\u2019t draw the live picture. The small pictures above show each look.'}","");assert "small pictures" not in core
o=open('page.html').read().replace('@@CORE@@',core).replace('@@WASM@@',wasm).replace('@@FONT@@',base64.b64encode(open('osd.woff2','rb').read()).decode()).replace('@@VERSION@@',re.search(r'#define VERSION "(.*?)"',open('../src/main.c').read()).group(1));open('../docs/index.html','w').write(o);open('../docs/sw.js','w').write(open('sw.js').read().replace('@@V@@',hashlib.sha1(o.encode()).hexdigest()[:10]));print(len(o))
P
