# WrestleFest Plus for PS4 RetroArch: online beta

> **This is the online test version, 0.2.0-beta.2.** Online play has not been tried on real consoles yet. For normal play use the [**stable version**](https://github.com/livefilesinfo-sys/wrestlefest-plus-ps4).

**[Download the online beta](https://github.com/livefilesinfo-sys/wrestlefest-plus-ps4/releases/download/v0.2.0-beta.2/WrestleFestPlus-PS4-online-beta.zip)** · [All versions](https://github.com/livefilesinfo-sys/wrestlefest-plus-ps4/releases) · [Changelog](CHANGELOG.md)

> **Note, December 31, 2026: wait before downloading the newest patch.** The author put out newer files this evening (the title screen says 3.1.5B). Windows Security flagged that patch download as a trojan on our PC. This may be a false alarm, but we don't know yet. Until that is cleared up, please don't download it, and don't turn off or override your antivirus to install it. This version was made and tested with the earlier v3.1.5 files, not with 3.1.5B. If you already have a working `wwfwfestp.zip`, keep using it.

For the WrestleFest Plus v3.1.5 patch as refreshed on December 31, 2026. Already have stable 0.1.1? Only the `.self` file changes. Your unlocks stay. Both cores have the same file name, so one replaces the other. The ROM works with both.

This runs **WWF WrestleFest Plus v3.1.5**, HeyBotcha's fan expansion of the 1991 Technos arcade game, on a jailbroken PS4 with RetroArch. It has two parts:

1. **A MAME core.** MAME 2003-Plus with a new driver for the extra hardware WrestleFest Plus needs, linked into a PS4 RetroArch core file.
2. **A ROM script.** It turns your own WrestleFest ROM and the official patch into one `wwfwfestp.zip` that uses less than half the memory.

> **No game files are in this repo.** You need your own `wwfwfest.zip` (the World set) and the WrestleFest Plus v3.1.5 patch from its author.

## Why a patched ROM isn't enough

WrestleFest Plus is more than a ROM hack. Its author added hardware the arcade board never had, and shipped a modified MAME 0.289 (`wwf.exe`, Windows only) to run it. The patch's own readme says it does not run in regular MAME, so no existing PS4 core can load it. This project moves those hardware changes into MAME 2003-Plus, which is small enough to build for the PS4.

## On Windows: double-click and done

1. **[Download the Windows builder for the online beta](https://github.com/livefilesinfo-sys/wrestlefest-plus-ps4/releases/download/v0.2.0-beta.2/ONLINE-BETA-WrestleFestPlus-PS4-Windows-Builder.zip)**. Right-click the zip and choose **Extract All**.
2. Double-click **`BUILD_FOR_PS4`** in the new folder and choose your own `wwfwfest.zip`. It finds the v3.1.5 patch in your Downloads folder, or asks for it.
3. After about a minute the folder **`READY_FOR_PS4`** opens, with the finished package and the steps to copy it to your PS4.

Nothing to install. It takes only the v3.1.5 patch from before the evening of December 31, 2026, not 3.1.5B.

## Install on the PS4

You need a PS4 with GoldHEN, RetroArch installed, and an FTP program.

| File | Copy to |
|---|---|
| `wrestlefestplus_libretro_ps4.self` | `/data/self/retroarch/cores/` |
| `wrestlefestplus_libretro.info` | `/data/retroarch/info/` |
| `wwfwfestp.zip` | any games folder |

1. Copy the files over FTP.
2. **Close RetroArch completely and open it again.** It reads the info files only at startup.
3. Choose **Load Content**, pick `wwfwfestp.zip`, then **Load Archive** (not Browse Archive).
4. If it asks for a core, pick **Arcade (MAME 2003-Plus - WrestleFest Plus)**.

Select inserts a coin. Options is start. Up to four players can play locally or online.

**Three things that will trip you up**
- The core file name ends in `_ps4`. The info file name must **not**. If it does, RetroArch asks for a core over and over and never lists this one.
- Keep the name `wwfwfestp.zip` and don't unzip it. MAME finds the game by that name.
- This ROM works only with this core, and `wwf.exe` can't use it, because the graphics are stored differently.

## Play online

Two to four players, in **Tag Match** and **Main Event Heroes** (the two modes the game offers it in).

1. Everybody installs the same version of the core and the same ROM.
2. **Host:** insert a coin, press start, pick the mode, then **HOST A GAME**. An 8-character code appears. Send it to your friends any way you like.
3. **Friends:** same menu, **JOIN A FRIEND**. Up and down pick a letter, left and right move, button 1 connects.
4. When everybody shows as HERE, the host picks **START THE GAME**. Everyone uses their own first controller.

**How it works.** There is no game server. The consoles use free public services for a few seconds to swap encrypted addresses under the code (MQTT brokers from HiveMQ, EMQX and Mosquitto, and address lookup from Google and Cloudflare). After that, button presses go straight from console to console. PSN is not used, so a console that is kept off PSN can play as long as it has ordinary internet. Players in the same room can see each other's internet address, as in any direct game.

**Limits**
- Some routers and mobile or shared connections block direct links. The game then says it can't get through; try another player as host.
- The farther apart the players are, the longer a button takes to act: about 50 ms at best, up to 250 ms.
- One slow connection slows down everybody. If a player leaves, the others go on. If the host leaves, the game ends.
- Save states and reset are off during an online game. A friend's own unlocks come back afterwards.
- It can't play with the original Windows `wwf.exe`.

## Build it yourself

**The ROM** (Python 3, any system, about a minute and a half):

```
python3 scripts/make_rom.py wwfwfest.zip WrestleFest_Plus_Patch_v3.1.5 wwfwfestp.zip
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
5. **Splits large graphics into 16 MB pieces**, so loading never needs a huge temporary buffer. The pieces are always the same size, so the core also accepts later patch versions that change only game data.
6. **Writes one zip** with all 40 files and tests it.

| | Before | After |
|---|---:|---:|
| Sprite tiles | 2,621,440 | 753,870 |
| Sprite memory, with index | 335.5 MB | 111.1 MB |
| Background tiles | 393,216 | 158,977 |
| Background memory, with index | 50.3 MB | 35.1 MB |
| **Whole game, unpacked** | **487 MB** | **247 MB** |

Nothing is cut or recompressed with loss. Music, voices, films and program code are the original bytes.

## What was added to MAME

The new driver is [`src/wwfwfestp.c`](src/wwfwfestp.c), ported from the MAME 0.289 changes published with the patch.

| Area | What it does |
|---|---|
| Main CPU | Runs at 18 MHz instead of 12, and 30 MHz in Main Event Heroes and when five or more wrestlers are in the ring |
| Program | Extra program and data space with switchable banks, plus 408 words of program patches that the game turns on and off |
| Graphics | Extra sprite, background and text tiles with hundreds of extra palettes |
| Wide camera | Screen switches between 320x240 and 384x288 for Main Event Heroes |
| Films | Animated story scenes |
| Sound | Two more voice and crowd chips, more banks for the original one, recorded stereo music, and extra music pages for the sound CPU |
| Unlocks | Saved a second or two after they change, and when the game closes |
| Save states | Cover all of the new hardware |
| Online play | [`src/wfnet.c`](src/wfnet.c), a C version of the patch's own network code with the same messages |

One fix was needed in MAME 2003-Plus itself: loading a save state shut the core down in games that use its newer screen timing. See [`src/mame2003-plus.patch`](src/mame2003-plus.patch).

**Left out:** controller vibration.

## Testing

Summary only. The full record, including what was *not* tested, is in [TESTING.md](TESTING.md).

- **On a PC (Linux test build):** 96,000 frames of random four-player input across six runs, with memory-error checking on. No crashes and no memory errors.
- **Online, on a PC:** two to four copies playing each other with random buttons, delay and lost packets. Every copy stayed identical.
- **On the PS4 file:** every internal pointer and system import checked.
- **On a real PS4:** the stable version, with the same game code, was played on one. This online version has not been, so please report how it goes.

## Known limits

- Not tested yet: Survivor Series, IC Title Run.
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
| `src/wfnet.c`, `src/wfnet.h` | online play |
| `src/driver_ps4.c`, `src/sljit_stub.c` | trims the core to the WrestleFest games |
| `scripts/make_rom.py` | builds the ROM from your files |
| `scripts/build_core.sh` | builds the core |
| `scripts/check_oelf.py` | checks the finished PS4 file |
| `test/` | the test program, the random-input script and the online tests |

## Credits and licenses

- **WrestleFest Plus** and its MAME changes: HeyBotcha
- **WWF WrestleFest**: Technos Japan, 1991
- **MAME** and **MAME 2003-Plus**: MAMEdev and the libretro team. The original WrestleFest driver is by David Haywood
- **RetroArch**: the libretro team. PS4 port by OsirizX, OpenOrbis version by sealedace
- **OpenOrbis**: the PS4 toolchain

The parts keep their own licenses: MAME 2003-Plus uses the old MAME license, which **does not allow commercial use**. RetroArch is GPLv3. The WrestleFest Plus MAME changes were published under GPL-2.0. The downloads are built by GitHub from the source in this repo, and each one links to its exact source.

Free, not for sale. Not affiliated with or endorsed by Technos, WWE, Sony, HeyBotcha, or the MAME, libretro and OpenOrbis teams. All trademarks belong to their owners.
