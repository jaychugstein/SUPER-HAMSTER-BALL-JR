#!/bin/sh
# Plays the whole game on a computer. From the project's folder: sh test/run.sh
set -e; mkdir -p out; L="main/render.c main/gfx.c main/text.c -lm"; Q="-D_GNU_SOURCE -DHOST -O2 -g -w -include stdlib.h -fsanitize=address,undefined -fno-sanitize-recover=all"
for t in play fuzz; do gcc $Q -o out/$t test/$t.c main/game.c $L; done; for t in checks crack menu sounds edge hush; do gcc $Q -o out/$t test/$t.c $L; done; gcc $Q -DSTRICT=1 '-DAUDIO="../main/audio.h"' '-DNOW=a_now+=5000' -Imain -o out/noise test/noise.c -lm; for t in save feel; do gcc $Q -o out/$t test/$t.c -lm; done
out/checks; out/crack; out/edge; out/menu; out/sounds; out/hush; out/noise; out/save; out/feel      # every star can be reached, nowhere to get stuck, no way out of the stunt park, the menus, the noises, the saves, and the tilt
for l in 0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19; do WAIT=1 FPS=28 out/play $l 1 1 1; done      # a robot player finishes every level
for s in 1 2 3; do FULL=1 WAIT=1 FPS=28 out/play 0 .95 1 $s | tail -3; done      # and the whole game, from a new save to the stunt park
for s in 1 2 3; do out/fuzz $s 10 | tail -1; done      # and silly hands on every button
