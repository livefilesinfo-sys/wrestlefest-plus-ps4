# Changelog

Newest first. Versions without `-beta` are stable. Online play is in its own branch until it is stable too: [online-beta changelog](https://github.com/livefilesinfo-sys/wrestlefest-plus-ps4/blob/online-beta/CHANGELOG.md).

## Unreleased

**Still to check**
- [ ] Survivor Series, IC Title Run, The Circuit and History Mode
- [ ] A full run of Main Event Heroes, with 2 to 4 players
- [ ] Unlocks still there after closing RetroArch
- [ ] Save and load a state on the PS4
- [ ] Steady speed in the busiest scenes

## 0.1.0 - 2026-12-30

First stable version. Local play for 1 to 4 players, no online play.

- The core is built from the same source as 0.1.0-beta.2, which works well on a real PS4.
- Ready-made downloads on the releases page.

Not everything has been tested: Survivor Series, IC Title Run, The Circuit and History Mode are still on the list above.

## 0.1.0-beta.2 - 2026-12-30

**Fixed**
- RetroArch asked for a core over and over and never listed this one. The info file was named `wrestlefestplus_libretro_ps4.info`, but PS4 RetroArch drops `_ps4` before looking for it. It is now `wrestlefestplus_libretro.info`.

**Changed**
- The ROM is made by one script, `make_rom.py`, instead of two.
- The core build is one script that downloads fixed source versions.

**Tested**
- First run on a real PS4: the core loads and the game plays well so far.

The core and the ROM contents are the same as in beta.1. Only the info file has to be replaced.

## 0.1.0-beta.1 - 2026-12-30

First version.

**Added**
- WrestleFest Plus v3.0 driver for MAME 2003-Plus, ported from the author's MAME 0.289 changes: extra program space, sprites, backgrounds, text tiles, palettes, wide camera, story films, voices, crowd, recorded music, saved unlocks and save states.
- PS4 RetroArch core file and info file, with its own name so it sits next to an existing MAME core.
- ROM repack: 487 MB down to 230 MB in memory, with no loss.

**Fixed before release**
- Stray sprite pieces on screen. The sprite loop read twice as many entries as the board has.
- Loading a save state closed the core (a bug in MAME 2003-Plus with newer screen timing).
- Some source files were compiled with a different list of sound and CPU chips than the rest. Every file now uses the same list.

**Left out**
- Online play and controller vibration.
