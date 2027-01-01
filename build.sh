#!/bin/bash
# Builds the R36S (64-bit ARM) program and the zip. Needs: pip install ziglang, libsdl2-dev, libgles2-mesa-dev.
#   ./build.sh pc     builds ./living-grid-pc for this computer: run it with --window
# SDL2 is not bundled: the handheld has its own. We link against an empty stand-in with the same names.
set -e; cd "$(dirname "$0")"; T=$(mktemp -d); E=src/engine; SRC="src/main.c $E/engine.c $E/glitch.c $E/song.c $E/oldskool.c $E/still.c $E/x0x/rx_acid.c $E/x0x/rx_math.c"
if [ "$1" = pc ]; then F="-O3 -ffast-math -w -D_GNU_SOURCE $(sdl2-config --cflags)"; gcc $F -Deng_voice=grid_voice -c $E/evolve.c -o $T/evolve.o; gcc $F -o living-grid-pc $SRC $T/evolve.o $(sdl2-config --libs) -lm; rm -rf $T; exit; fi
CC="python3 -m ziglang cc -target aarch64-linux-gnu.2.27 -mcpu=cortex_a35"
grep -ohE '\bSDL_[A-Z][A-Za-z_0-9]+\(' src/main.c | tr -d '(' | sort -u | grep -vE '^SDL_(BUTTON|HAT|INIT|CONTROLLER)' | sed 's/.*/void &(void){}/' > $T/s.c
mkdir -p $T/SDL2 $T/inc; ln -s "$(sdl2-config --prefix)/include/SDL2" $T/inc/SDL2; ln -s /usr/include/GLES2 /usr/include/KHR $T/inc/; grep -v INTRIN $(find /usr/include -name _real_SDL_config.h | head -1) > $T/SDL2/_real_SDL_config.h
$CC -shared -Wl,-soname,libSDL2-2.0.so.0 -o $T/libSDL2.so $T/s.c
F="-O3 -ffast-math -fno-sanitize=all -s -D_GNU_SOURCE -I$T -I$T/inc -I$T/inc/SDL2 -DSDL_DISABLE_IMMINTRIN_H -Wno-everything"
$CC $F -Deng_voice=grid_voice -c $E/evolve.c -o $T/evolve.o; $CC $F -o $T/livinggrid $SRC $T/evolve.o -L$T -lSDL2 -lm
D=$T/zip/livinggrid; mkdir -p $D; cp $T/livinggrid $D/; cp pack/LICENSE pack/OFL.txt pack/CREDITS.md pack/README.txt pack/update.sh $D/; cp $E/x0x/LICENSE $D/LICENSE-ReplicantX0X.txt; cp "pack/Living Grid.sh" $T/zip/; chmod +x "$T/zip/Living Grid.sh" $D/livinggrid $D/update.sh
(cd $T/zip && python3 -I -c "import shutil;shutil.make_archive('../out','zip','.')"); cp $T/out.zip Living-Grid-R36S.zip; file $T/livinggrid; ls -la Living-Grid-R36S.zip; rm -rf $T
