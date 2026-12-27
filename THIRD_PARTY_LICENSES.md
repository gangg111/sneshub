# Third-party code and assets

## Snes9x (libretro): SNES emulator core

`libgbcplayer.so` statically links Snes9x (https://github.com/libretro/snes9x, commit 204ea1c),
free for personal, NON-COMMERCIAL use. The full licence with the list of authors is in
[licenses/snes9x.txt](licenses/snes9x.txt). Local change: `tools/snes9x-joyreads.patch`
(counts joypad reads for the FPS/slowdown meter).

## NTSC filter
snes_ntsc 0.2.2, Copyright (C) 2006-2007 Shay Green (Blargg), LGPL 2.1 or later; part of the
Snes9x sources above.

## libc++
`libc++_shared.so` is LLVM's C++ runtime: Apache License 2.0 with LLVM Exceptions
(https://libcxx.llvm.org).

## On-screen controller artwork

Colours and proportions of the touch overlay follow `kontroler_nes.svg`, supplied by the
owner of this project.

## CRT shader (crt-lottes)
`app/src/main/java/com/dklab/nes/CrtShader.kt` ports Timothy Lottes' "CRT styled scan-line
shader" from libretro/glsl-shaders (`crt/shaders/crt-lottes.glsl`), released by its author
into the PUBLIC DOMAIN.

## TV bezel
`app/src/main/assets/bezels/tv.png`: made for this project by its owner (generated with Gemini),
21:9, 2552x1096 (made at 7656x3288, scaled down), transparent opening x 570..1980, y 8..1085.

## Teletext font (hub menu, "Gra przez sieć")
Bedstead Extended by Ben Harris (https://bjh21.me.uk/bedstead/), an outline version of the
Mullard SAA5050 teletext character generator, dedicated to the PUBLIC DOMAIN; embedded in
`hub/menu.html` as a subset (woff2). The TV around that window (`NEShub` frame) was made for
this project by its owner (generated with Gemini).

## Sound: TV power switch

`hub/music/crt.mp3` (also embedded in `hub/menu.html`), the click at start-up, was generated with
[ElevenLabs](https://elevenlabs.io) (AI-generated sound), then trimmed and converted to mono MP3.
