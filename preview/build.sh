#!/bin/bash
# Builds index.html: GROOVE-36's engine as WebAssembly, plus the page. Uses the engine in ../src/engine. Needs: pip install ziglang
set -e; cd "$(dirname "$0")"; S=../src/engine; T=$(mktemp -d); W="python3 -m ziglang cc -target wasm32-wasi -O3 -ffast-math -fno-sanitize=all -w -I$S"
$W -Deng_voice=demo_voice -c $S/evolve.c -o $T/evolve.o
$W -mexec-model=reactor -o $T/eng.wasm glue.c $T/evolve.o $S/engine.c $S/glitch.c $S/song.c $S/oldskool.c $S/still.c $S/x0x/*.c -Wl,--strip-all
python3 -I - "$T/eng.wasm" <<'P'
import base64,sys,json,os
b=lambda p:base64.b64encode(open(p,'rb').read()).decode()
th=[('data:image/jpeg;base64,'+b(f'thumb{i}.jpg')) if os.path.exists(f'thumb{i}.jpg') else '' for i in range(11)]
import re
lk=re.findall(r'(?ms)^#define (\w+) GL\((.*?)\)\n(?=#define|/\*|\Z)',open('../src/looks.h').read());assert len(lk)==13,len(lk)   # the looks the program has too, and the light of PRISM
ray={n:c.replace('\\\n','\n') for n,c in lk[11:]};lk=lk[:11]
lk='const TOP=HEAD+`\n#define RINGS 8\n#define SHEETS 7\n#define ECHOES 7\n'+lk[0][1].replace('\\\n','\n')+'`;\nconst LOOKS=['+',\n'.join('`'+c.replace('\\\n','\n')+'`' for _,c in lk[1:])+'],RAYS_VS=`precision highp float;'+ray['RAYS_VS']+'`,RAYS=HEAD+`'+ray['RAYS']+'`;'
s=open('page.html').read().replace('@@LOOKS@@',lk).replace('@@WASM@@',b(sys.argv[1])).replace('@@THUMBS@@',json.dumps(th))
open('index.html','w').write(s);print(len(s))
P
rm -rf $T
