# SNES Hub

An Android app that plays SNES games: a hub menu (an HTML page in a WebView) with a
cartridge shelf and a 16-bit console, and a native player built on the
[Snes9x](https://github.com/libretro/snes9x) core (libretro port). It is the sibling of
[NES Hub](https://github.com/gangg111/neshub) and shares its menu, player and network code.

**No games are included.** Add your own cartridge dumps (`.sfc` / `.smc`) with the "+"
cartridge on the shelf. The hub only accepts games it has a module for (see below),
and it makes the cartridge itself: the logo, the title screen and a gameplay clip are
rendered on the phone from your dump by recipes in `hub/art.json` (`tools/artgen.c` runs a
recipe on a PC). Descriptions, controls and tags are in `hub/catalog.js`.

## Install

Download the APK from [Releases](https://github.com/gangg111/sneshub/releases) and open it
on the phone. It needs Android 10 or newer on a 64-bit ARM device; the CRT shader needs
Android 13. The hub menu is in Polish and English, the menu inside a game in Polish only.

## Games it knows

Each game has a module (`app/src/main/cpp/games/*.c`) that recognises it by the CRC32 of
ROM banks and adds modifications to the in-game menu. The modules are made for the USA
versions.

| Game | Modifications |
|---|---|
| Disney's Aladdin | lives, apples, invincibility, infinite lives, infinite apples; the game's slowdown is removed |
| Alien 3 | energy, invincibility, infinite ammo |
| Stargate | lives, grenades, invincibility, infinite lives, infinite grenades, no gun overheating |
| The Addams Family | lives, invincibility, infinite lives |
| The Mask | lives, invincibility, infinite lives, infinite mask power |
| Tiny Toon Adventures: Buster Busts Loose! | lives, invincibility, infinite lives |

## What it does

- **Two players over the network**: Wi-Fi (same router or hotspot) or Wi-Fi Direct.
  Player 1 creates a game in the hub, player 2 joins and its hub follows player 1's
  shelf; both run the same deterministic emulation in lockstep, with RAM-hash checks
  and automatic state resync. Both phones need the same version of the app.
- **Picture**: the crt-lottes CRT shader (GPU, AGSL), Blargg's NTSC filter (RF, composite,
  S-Video, RGB) and an optional TV bezel.
- **Controls**: a touch overlay with A/B/X/Y and L/R, movable and resizable, or a gamepad.
- **Player**: save-state slots with thumbnails, autosave, rewind, fast-forward, turbo and
  IPS/BPS patches from the phone.

## Building (on the phone, in Termux)

The built native library is in the repository, so the app alone needs only the last two steps.

```
git clone https://github.com/libretro/snes9x ~/snes9x-src
tools/build_native.sh             # Snes9x + tools/snes9x-joyreads.patch + game modules -> libgbcplayer.so
python3 tools/hub_assets.py       # hub/menu.html -> app/src/main/assets/hub/
./gradlew assembleDebug
```

Built-in games for a private build go in `app/src/main/assets/games/<id>.sfc` with
their pictures in `hub/games.js` (`window.NESHUB_GAMES = [...]`); both are kept out of
this repository. A private build's own app id and key go in `local.conf` (see `game.conf`).

`tools/render3d/` holds the Blender scripts behind the console, the cartridges and the
cabinet in the menu. The 3D models of the console and the cartridge are not included.

## Licences

See [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md). **Snes9x is free for personal,
non-commercial use only** ([full text](licenses/snes9x.txt)), and that covers this app and
its APK too: do not sell them. The crt-lottes shader and the Bedstead teletext font are
public domain.

Super NES and Super Nintendo Entertainment System are trademarks of Nintendo. This project
is not affiliated with Nintendo or with the publishers of the games; the names only say
which cartridges it works with.
