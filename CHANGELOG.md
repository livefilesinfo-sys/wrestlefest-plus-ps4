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

## 0.2.0-beta.3 - 2027-01-01

**New: stream with sound**
- With [OrbisCast](https://github.com/livefilesinfo-sys/orbiscast) v01.17 or newer installed, its YouTube stream gets the game's sound and a microphone plugged into the controller. v01.20 is the best choice: it fixes streams that stop or lose video. The core loads OrbisCast's plugin itself. Use the OrbisCast linked here: other versions don't find the sound inside RetroArch.
- Without OrbisCast nothing changes. To turn it off, create `/data/GoldHEN/orbiscast_wrestlefest.off` on the PS4.

**Updating:** replace the `.self` file. Your game file and unlocks stay.

A test build of the stable version with a similar addition was streamed from a real PS4 for 2.5 hours. **This version has not been tried on a PS4 yet.** It can play online with 0.2.0-beta.2.

## 0.2.0-beta.2 - 2026-12-31

**New: WrestleFest Plus v3.1.5**
- The game is now made from the author's v3.1.5 patch, as refreshed on December 31. His [page](https://heybotgaming.itch.io/wrestlefest-plus) lists what changed.
- **Unlocks are saved a second or two after you win them.** Before, they were saved only when the game was closed properly.
- Less slowdown when five or more wrestlers are in the ring, as in the author's own version.

**Updating**
1. Leave the old version with Quick Menu → Close Content, so your last unlocks are saved.
2. Replace the `.self` file.
3. Make a new `wwfwfestp.zip` from the v3.1.5 patch and replace the old one.

**Your unlocks stay.** Don't load save states from the old version.

**Changed**
- The ROM script always makes files of the same size, so this core also takes later patches that change only game data. It uses the newest patch in the folder and gives clearer messages.
- Mixing a core and a ROM from different patch versions no longer reads outside the graphics.

**Online**
- The game tells you when a friend has another version, and when the host opened the other online game than the one you picked.
- A guest's console never saves the host's unlocks.
- Everybody needs this version and a game file made from the refreshed v3.1.5 patch. It can't play with 0.2.0-beta.1.

Tested between copies on one computer. **This online version has not been tried on a real PS4 yet.** The stable version with the same game code has.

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
