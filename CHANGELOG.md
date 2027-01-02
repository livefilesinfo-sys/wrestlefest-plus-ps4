# Changelog

Newest first. Versions without `-beta` are stable. Online play is in its own branch until it is stable too: [online-beta changelog](https://github.com/livefilesinfo-sys/wrestlefest-plus-ps4/blob/online-beta/CHANGELOG.md).

## Unreleased

**Added on December 31, 2026**
- **A Windows builder.** Double-click one file, choose your ROM, and the finished package is in a folder with the steps to copy it to the PS4. No Python needed. It is an extra download for 0.1.1 and 0.2.0-beta.2; the cores and the other downloads are the same. It works with the v3.1.5 patch from before the evening of December 31, not with 3.1.5B. Tested on Windows 11: the game file is identical to the one from the ROM script. Also tested on a real PS4: its `data` folder was copied over by FTP and the game runs.

**Still to check**
- [ ] Survivor Series, IC Title Run, The Circuit and History Mode
- [ ] A full run of Main Event Heroes, with 2 to 4 players
- [ ] Unlocks still there after closing RetroArch
- [ ] Save and load a state on the PS4
- [ ] Steady speed in the busiest scenes

## 0.1.2 - 2027-01-01

**New: stream with sound**
- With [OrbisCast](https://github.com/livefilesinfo-sys/orbiscast) v01.17 or newer installed, its YouTube stream gets the game's sound and a microphone plugged into the controller. v01.20 is the best choice: it fixes streams that stop or lose video. The core loads OrbisCast's plugin itself. Use the OrbisCast linked here: other versions don't find the sound inside RetroArch.
- Without OrbisCast nothing changes. To turn it off, create `/data/GoldHEN/orbiscast_wrestlefest.off` on the PS4.

**Updating:** replace the `.self` file. Your game file and unlocks stay.

Streaming was played on a real PS4 for 2.5 hours with OrbisCast v01.19, with the game's sound and the microphone. That was a test build of this core, which hands its sound to OrbisCast in a slightly different way. This exact download has not been streamed from a PS4 yet. (Corrected on January 2, 2027: this used to say that the download itself was tested.)

## 0.1.1 - 2026-12-31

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

Tested on a PC, including Manager Mode, History Mode and The Circuit, and tried on a real PS4 before release. 0.1.0 is still on the releases page.

## 0.1.0 - 2026-12-30

First stable version. Local play for 1 to 4 players, no online play.

- The core is built from the same source as 0.1.0-beta.2, which works well on a real PS4.
- Ready-made downloads on the releases page.

Not tested yet: Survivor Series, IC Title Run, The Circuit and History Mode.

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
