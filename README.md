# WrestleFest Plus for PS4 RetroArch

**Stable version 0.1.0** · [Changelog](CHANGELOG.md)

This runs **WWF WrestleFest Plus v3.0**, HeyBotcha's fan expansion of the 1991 Technos arcade game, on a jailbroken PS4 with RetroArch. It has two parts:

1. **A MAME core.** MAME 2003-Plus with a new driver for the extra hardware WrestleFest Plus needs, linked into a PS4 RetroArch core file.
2. **A ROM script.** It turns your own WrestleFest ROM and the official patch into one `wwfwfestp.zip` that uses less than half the memory.

> **No game files are in this repo.** You need your own `wwfwfest.zip` (the World set) and the WrestleFest Plus v3.0 patch from its author.

## Download

| Version | For | Get it |
|---|---|---|
| **0.1.0 Stable** | Everybody. Local play for up to 4 players | [**Download**](https://github.com/livefilesinfo-sys/wrestlefest-plus-ps4/releases/latest/download/WrestleFestPlus-PS4-stable.zip) |
| **0.2.0-beta.1 Online beta** | Testers. Adds online play, not tried on real consoles yet | [Download](https://github.com/livefilesinfo-sys/wrestlefest-plus-ps4/releases/download/v0.2.0-beta.1/WrestleFestPlus-PS4-online-beta.zip) · [source and guide](https://github.com/livefilesinfo-sys/wrestlefest-plus-ps4/tree/online-beta) |

The stable link always gives the newest stable version. All versions are on the [releases page](https://github.com/livefilesinfo-sys/wrestlefest-plus-ps4/releases). No game files are included in any of them.

## Why a patched ROM isn't enough

WrestleFest Plus is more than a ROM hack. Its author added hardware the arcade board never had, and shipped a modified MAME 0.289 (`wwf.exe`, Windows only) to run it. The patch's own readme says it does not run in regular MAME, so no existing PS4 core can load it. This project moves those hardware changes into MAME 2003-Plus, which is small enough to build for the PS4.

## Install on the PS4

You need a PS4 with GoldHEN, RetroArch installed, and an FTP program. The core and info file are in the download. Make the ROM from your own files with `make_rom.py`, also in the download (see [below](#build-it-yourself)).

| File | Copy to |
|---|---|
| `wrestlefestplus_libretro_ps4.self` | `/data/self/retroarch/cores/` |
| `wrestlefestplus_libretro.info` | `/data/retroarch/info/` |
| `wwfwfestp.zip` | any games folder |

1. Copy the files over FTP.
2. **Close RetroArch completely and open it again.** It reads the info files only at startup.
3. Choose **Load Content**, pick `wwfwfestp.zip`, then **Load Archive** (not Browse Archive).
4. If it asks for a core, pick **Arcade (MAME 2003-Plus - WrestleFest Plus)**.

Select inserts a coin. Options is start. Up to four players can play locally.

**Three things that will trip you up**
- The core file name ends in `_ps4`. The info file name must **not**. If it does, RetroArch asks for a core over and over and never lists this one.
- Keep the name `wwfwfestp.zip` and don't unzip it. MAME finds the game by that name.
- This ROM works only with this core, and `wwf.exe` can't use it, because the graphics are stored differently.

## Build it yourself

**The ROM** (Python 3, any system, about a minute and a half):

```
python3 scripts/make_rom.py wwfwfest.zip WrestleFest_Plus_Patch_v3.0 wwfwfestp.zip
```

**The core** (64-bit Linux with git, curl, make, python3, gcc, clang, lld and llvm):

```
bash scripts/build_core.sh
```

It downloads fixed versions of the sources below, so everyone builds from the same code. The results land in `out/`.

| Source | Version |
|---|---|
| [libretro/mame2003-plus-libretro](https://github.com/libretro/mame2003-plus-libretro) | commit `d97e113` |
| [sealedace/retroarch-ps4](https://github.com/sealedace/retroarch-ps4) (RetroArch 1.8.8 for PS4) | commit `0c103bb` |
| [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) | v0.5.2 headers, linker script and `create-fself`; v0.4 libraries |

## How the ROM is repacked

`make_rom.py` does these steps, and stops if any check fails:

1. **Checks your files.** All 15 chips of the World set and all 22 patch files must match the checksums in the patch's own `install.ps1`.
2. **Applies the patch.** `31j10.bps` changes one chip, `31j10.ic73`. The result must have the checksum the official installer expects, `ef97828c`.
3. **Removes duplicate graphics.** Most of the sprite and background space is empty or repeated tiles. Each different tile is stored once, and an index says which tile goes where. Every tile is compared with the original as it is packed.
4. **Swaps the two pixels in each graphics byte** to the order MAME 2003-Plus draws fastest.
5. **Splits large graphics into 16 MB pieces**, so loading never needs a huge temporary buffer.
6. **Writes one zip** with all 40 files and tests it.

| | Before | After |
|---|---:|---:|
| Sprite tiles | 2,621,440 | 753,069 |
| Sprite memory, with index | 335.5 MB | 106.9 MB |
| Background tiles | 393,216 | 158,977 |
| Background memory, with index | 50.3 MB | 21.9 MB |
| **Whole game, unpacked** | **487 MB** | **230 MB** |

Nothing is cut or recompressed with loss. Music, voices, films and program code are the original bytes.

## What was added to MAME

The new driver is [`src/wwfwfestp.c`](src/wwfwfestp.c), ported from the MAME 0.289 changes published with the patch.

| Area | What it does |
|---|---|
| Main CPU | Runs at 18 MHz instead of 12, and 30 MHz in Main Event Heroes |
| Program | Extra program and data space with switchable banks, plus 408 words of program patches that the game turns on and off |
| Graphics | Extra sprite, background and text tiles with hundreds of extra palettes |
| Wide camera | Screen switches between 320x240 and 384x288 for Main Event Heroes |
| Films | Animated story scenes |
| Sound | Two more voice and crowd chips, more banks for the original one, recorded stereo music, and extra music pages for the sound CPU |
| Unlocks | Saved between sessions, like the original project |
| Save states | Cover all of the new hardware |

One fix was needed in MAME 2003-Plus itself: loading a save state shut the core down in games that use its newer screen timing. See [`src/mame2003-plus.patch`](src/mame2003-plus.patch).

**Left out:** controller vibration. Online play is in the separate [online beta](https://github.com/livefilesinfo-sys/wrestlefest-plus-ps4/tree/online-beta).

## Testing

Summary only. The full record, including what was *not* tested, is in [TESTING.md](TESTING.md).

- **On a PC (Linux test build):** 96,000 frames of random four-player input across six runs, with memory-error checking on. No crashes and no memory errors.
- **On the PS4 file:** every internal pointer and system import checked.
- **On a real PS4:** the core loads and the game plays well so far. Testing goes on, see the [changelog](CHANGELOG.md).

## Known limits

- Not tested yet: Survivor Series, IC Title Run, The Circuit, History Mode.
- Speed has not been measured on a PS4.
- The picture and sound were not compared side by side with `wwf.exe`. The port follows its published source.
- The first frame can flash red for an instant when the game starts.

## Reporting a problem

Open an issue with the game mode, the wrestlers, what happened, how many players, your PS4 model and firmware, and whether it happens every time. If RetroArch closes itself, a GoldHEN klog capture is the most useful thing you can add.

## What's in here

| Path | |
|---|---|
| `src/wwfwfestp.c` | the new driver |
| `src/wwfwfestp_roms.h` | file names and checksums the driver expects (no game data) |
| `src/mame2003-plus.patch` | changes to existing MAME 2003-Plus files |
| `src/driver_ps4.c`, `src/sljit_stub.c` | trims the core to the WrestleFest games |
| `scripts/make_rom.py` | builds the ROM from your files |
| `scripts/build_core.sh` | builds the core |
| `scripts/check_oelf.py` | checks the finished PS4 file |
| `.github/workflows/release.yml` | builds a version and publishes the download |
| `test/` | the test program and the random-input script |

## Credits and licenses

- **WrestleFest Plus** and its MAME changes: HeyBotcha
- **WWF WrestleFest**: Technos Japan, 1991
- **MAME** and **MAME 2003-Plus**: MAMEdev and the libretro team. The original WrestleFest driver is by David Haywood
- **RetroArch**: the libretro team. PS4 port by OsirizX, OpenOrbis version by sealedace
- **OpenOrbis**: the PS4 toolchain

The parts keep their own licenses: MAME 2003-Plus uses the old MAME license, which **does not allow commercial use**. RetroArch is GPLv3. The WrestleFest Plus MAME changes were published under GPL-2.0. The downloads are built by GitHub from the source in this repo, and each one links to its exact source.

Free, not for sale. Not affiliated with or endorsed by Technos, WWE, Sony, HeyBotcha, or the MAME, libretro and OpenOrbis teams. All trademarks belong to their owners.
