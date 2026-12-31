# Changelog

Newest first. This is the online beta. The stable version has [its own changelog](https://github.com/livefilesinfo-sys/wrestlefest-plus-ps4/blob/main/CHANGELOG.md).

## Unreleased

**Still to check**
- [ ] Online: a first game between two real consoles over the internet
- [ ] Online: two consoles at home, and routers that block direct connections
- [ ] Online: PS4 with the Windows test core
- [ ] Survivor Series, IC Title Run, The Circuit and History Mode
- [ ] A full run of Main Event Heroes, with 2 to 4 players
- [ ] Unlocks still there after closing RetroArch
- [ ] Save and load a state on the PS4
- [ ] Steady speed in the busiest scenes

## 0.2.0-beta.1 - 2026-12-30

First online test version. For a few minutes it was called 0.1.0-beta.3; it is the same code.

**Added**
- **Online play for 2 to 4 players** in Tag Match and Main Event Heroes. One player picks HOST A GAME and gets an 8-character code; friends pick JOIN A FRIEND and enter it. No server to run, no account, no port forwarding, no PSN.
- On-screen messages when a player is slow, and when the copies no longer match.
- A Windows build of the same core for testing (built, not yet run on a PC).
- Test programs for online play: `test/net_test.py` and `test/net_servers.py`.

**Changed**
- Save states, reset and loading a state are switched off while playing online, because they would affect only one player.

**Good to know**
- Everybody in a game needs this same version. The stable version has no online play. It can't play with the original Windows `wwf.exe`, which is a different emulator.
- Only the `.self` file has to be replaced. The ROM and the info file are the same.
- Tested between copies on one computer with simulated delay and packet loss, not yet between real consoles.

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
- Online play (added in 0.2.0-beta.1) and controller vibration.
