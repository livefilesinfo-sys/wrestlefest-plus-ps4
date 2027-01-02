# WrestleFest Plus for PS4 RetroArch

**Stable version 0.1.2**, for WrestleFest Plus v3.1.5 · [Changelog](CHANGELOG.md)

WWF WrestleFest Plus v3.1.5, HeyBotcha's fan expansion of the 1991 arcade game, running on a jailbroken PS4 with RetroArch.

## Install guide

No experience needed. Allow about 20 minutes. **You don't have to compile anything:** the download has the finished PS4 file. Your computer only has to make the game file, and one command does that.

### What you need

- A jailbroken PS4 running **GoldHEN**, with **RetroArch** installed and opened at least once
- A Windows, Mac or Linux computer on the same home network as the PS4
- Your own **`wwfwfest.zip`** (WWF WrestleFest, World version) and the **WrestleFest Plus patch, v3.1.5**, from [the author's page](https://heybotgaming.itch.io/wrestlefest-plus). Use the v3.1.5 files from before the evening of December 31, 2026. Later files show 3.1.5B on the title screen, and this version isn't made for them. The file is called **WrestleFest Plus Patch (MAME build, Windows)**, also on a Mac or Linux. They are not in this repo and can't be provided here.

### On Windows: double-click and done

Nothing to install and nothing to type. Windows 10 or 11.

1. **[Download the Windows builder](https://github.com/livefilesinfo-sys/wrestlefest-plus-ps4/releases/latest/download/STABLE-WrestleFestPlus-PS4-Windows-Builder.zip)**. Right-click the zip and choose **Extract All**.
2. Open the new folder and double-click **`BUILD_FOR_PS4`**. Windows may ask whether you want to run it, because it came from the internet.
3. Choose your `wwfwfest.zip` in the window that opens. Don't unzip it. The builder finds the patch by itself if its zip is in your **Downloads** folder or next to the builder. If not, it asks for it.
4. Wait about a minute. The folder **`READY_FOR_PS4`** opens, with the finished package and **`HOW_TO_COPY_TO_PS4`**.

Then do [Step 3](#step-3-connect-to-the-ps4) below. For Step 4, type `/` into the **Remote site** box, press Enter, and drag the one **`data`** folder from `READY_FOR_PS4` to the right side. It's laid out like the PS4, so every file lands in the right place.

The builder takes only the v3.1.5 patch from before the evening of December 31, 2026, not 3.1.5B. It downloads nothing and never runs anything from the patch. You can read what it does in [`windows/`](windows).

**On a Mac or Linux,** do all the steps below.

### Step 1. Put everything in one folder

Mac and Linux. On Windows the builder above does Steps 1 and 2.

1. **[Download the stable version](https://github.com/livefilesinfo-sys/wrestlefest-plus-ps4/releases/latest/download/WrestleFestPlus-PS4-stable.zip)** and unzip it.
2. Open the **WrestleFestPlus-PS4** folder. The right one has a file called `make_rom.py` in it.
3. Copy your `wwfwfest.zip` into it. **Don't unzip this one.**
4. **Unzip** the WrestleFest Plus patch and copy its whole folder in too.

It should look like this:

```
WrestleFestPlus-PS4
├── make_rom.py
├── wrestlefestplus_libretro_ps4.self
├── wrestlefestplus_libretro.info
├── wwfwfest.zip                      <- yours, still zipped
└── WrestleFest_Plus_Patch_v3.1.5     <- the patch, unzipped
```

### Step 2. Make the game file

Click your system:

<details>
<summary><b>Mac</b></summary>

1. Install Python from **[python.org/downloads](https://www.python.org/downloads/)**. Click the big download button, open the file and click through the installer.
2. Open **Terminal**: press **Command + Space**, type `terminal` and press **Return**.
3. Type `cd` and a space, drag the **WrestleFestPlus-PS4** folder onto the Terminal window, and press **Return**.
4. Copy this line, paste it with **Command + V**, and press **Return**:

```
python3 make_rom.py wwfwfest.zip . wwfwfestp.zip
```

If the Mac asks whether Terminal may open files in that folder, click **Allow**.

If your Mac unzipped `wwfwfest.zip` by itself, right-click the `wwfwfest` folder and choose **Compress**. That gives you the zip back.

</details>

<details>
<summary><b>Linux</b></summary>

1. Python is almost always there already. If the command below says it isn't found, on Ubuntu, Mint or Debian run `sudo apt install python3`.
2. Open the **WrestleFestPlus-PS4** folder, right-click an empty spot and choose **Open in Terminal**.
3. Paste this line with **Ctrl + Shift + V** and press **Enter**:

```
python3 make_rom.py wwfwfest.zip . wwfwfestp.zip
```

</details>

Wait a minute or two. When you see **`done: 40 files`**, a new file called **`wwfwfestp.zip`** is in the folder. That is the finished game. Don't unzip or rename it.

### Step 3. Connect to the PS4

1. **On the PS4,** go to **Settings → ★ GoldHEN ★** and turn on the **FTP server**.
2. Find the PS4's address under **Settings → Network → View Connection Status**. Write down the **IP Address**, for example `192.168.1.50`.
3. **On the computer,** install **[FileZilla Client](https://filezilla-project.org/)**. It's free, for Windows, Mac and Linux.
4. Fill in the boxes at the top of FileZilla and click **Quickconnect**:

| Host | Username | Password | Port |
|---|---|---|---|
| your PS4's IP address | leave empty | leave empty | `2121` |

Your computer is now on the left and the PS4 on the right.

### Step 4. Copy three files

Used the Windows builder? Drag its one `data` folder to `/` instead, as described [above](#on-windows-double-click-and-done).

On the left, open the **WrestleFestPlus-PS4** folder. On the right, type the PS4 folder into the **Remote site** box and press Enter. Then drag the file across.

| Drag this file | Into this PS4 folder |
|---|---|
| `wrestlefestplus_libretro_ps4.self` | `/data/self/retroarch/cores/` |
| `wrestlefestplus_libretro.info` | `/data/retroarch/info/` |
| `wwfwfestp.zip` | `/data/games/` |

If `/data/games` doesn't exist, open `/data`, right-click on the right side, choose **Create directory** and name it `games`. Wait until all three files have finished.

### Step 5. Play

1. **Close RetroArch completely and open it again.** It only notices new cores when it starts.
2. Choose **Load Content**, go to `/data/games` and pick **`wwfwfestp.zip`**.
3. Choose **Load Archive** (not Browse Archive).
4. If it asks for a core, pick **Arcade (MAME 2003-Plus - WrestleFest Plus)**.
5. **Select** inserts a coin (usually a press on the touchpad). **Options** is start. Up to four players can play.

**Updating later**
- **New version here:** replace the `.self` file.
- **New WrestleFest Plus patch:** make a new game file with the new patch (Steps 1 and 2, or a new Windows builder), then replace `wwfwfestp.zip` on the PS4.

You keep your unlocks either way, see [below](#do-i-lose-my-unlocks-when-i-update).

### If something goes wrong

| What you see | What to do |
|---|---|
| Windows builder: "another version of the patch" | It works only with the v3.1.5 files from before the evening of December 31, 2026 |
| Windows builder: nothing happens, or "unzip the download first" | Right-click the zip, choose **Extract All**, and start `BUILD_FOR_PS4` from the new folder |
| `python3` is not found | Install Python (Step 2), then close the window and open it again |
| `can't open file ... make_rom.py` | The window is in the wrong folder. Open it from the folder that has `make_rom.py` in it |
| `wwfwfest.zip not found` | Your ROM isn't in that folder, or has another name |
| `install.ps1 not found` | The patch isn't in the folder, or is still zipped |
| "Warnings flagged during ROM loading" | The game file and the core are from different versions. Update both |
| `missing from your ROM (World set needed)` | It's a different version of WrestleFest. You need the World set |
| `damaged patch file` | Get the patch again |
| FileZilla can't connect | Check the IP address, the port `2121`, and that the FTP server is on. Both devices must be on the same network |
| FileZilla connects but shows no files | **Edit → Settings → FTP**, choose **Active**, and connect again |
| `/data/self/retroarch/cores/` isn't there | RetroArch isn't installed, or was never opened |
| RetroArch keeps asking for a core | The info file must be named exactly `wrestlefestplus_libretro.info`, **without** `_ps4`. Then restart RetroArch |

Still stuck? [Open an issue](https://github.com/livefilesinfo-sys/wrestlefest-plus-ps4/issues) and paste what you see.

<details>
<summary><b>Optional: compile the PS4 core yourself</b> (most people can skip this)</summary>

You only need this if you want to change the code or build the `.self` file from source.

**Mac, or any computer: let GitHub do it.** Nothing to install, about 3 minutes.
1. Sign in to GitHub and click **Fork** at the top of this page.
2. In your copy, open **Actions** and click the button to enable workflows.
3. Choose **Publish a version → Run workflow**. Enter the version from the top of [CHANGELOG.md](CHANGELOG.md), choose **stable**, and click **Run workflow**.
4. When it has a green check mark, the zip is under **Releases** in your copy.

**Linux** (Ubuntu 24.04, 64-bit). About 5 to 10 minutes. Open a terminal and run:

```
sudo apt update
sudo apt install -y git curl make gcc python3 clang lld llvm
git clone https://github.com/livefilesinfo-sys/wrestlefest-plus-ps4
cd wrestlefest-plus-ps4
bash scripts/build_core.sh
```

The finished files are in the `out` folder.

**Windows.** Windows can run Ubuntu inside it:
1. Right-click **Start**, open **PowerShell (Admin)** or **Terminal (Admin)**, and run `wsl --install -d Ubuntu-24.04`. Restart if it asks.
2. Open **Ubuntu 24.04** from the Start menu and choose a user name and password.
3. Run the Linux commands above.
4. Run `explorer.exe out` to open the folder with the finished files.

Then carry on with Step 3.

</details>

## Do I lose my unlocks when I update?

**No.** Arenas, outfits and other progress are kept on the PS4 in their own small file, normally here:

`/data/retroarch/savefiles/mame2003-plus/nvram/wwfwfestp.nv`

Replacing the core or the game file doesn't touch it. The same file works with patch v3.0, patch v3.1.5, and both the stable and the online core.

- **Coming from core 0.1.0 or the first online beta?** Those save only when the game is closed properly. With those, always leave the game with **Quick Menu → Close Content**. Closing the whole RetroArch app from the PS4 menu can lose what you just won.
- **From this version on,** unlocks are saved about a second or two after you win them.
- **Don't delete RetroArch's data** or uninstall RetroArch. To be safe, copy the file above to your computer over FTP. Copying it back restores everything.
- **Don't load an old save state** (the RetroArch snapshot feature) after updating. It belongs to the old version, and it also brings back the unlocks from that moment.

This holds as long as the patch's author keeps the same save format. That was checked for v3.0 and v3.1.5.

## Stream it to YouTube

Since 0.1.2 the game can be streamed from the PS4 with its sound and a microphone plugged into the controller, without a capture card. Install [OrbisCast for the SHARE button](https://github.com/livefilesinfo-sys/orbiscast/releases) v01.20 or newer, open it once, then start the game. RetroArch's own menus have no sound on the stream.

## All versions

| Version | For | Get it |
|---|---|---|
| **0.1.2 Stable** | Everybody. Local play for up to 4 players | [**Download**](https://github.com/livefilesinfo-sys/wrestlefest-plus-ps4/releases/latest/download/WrestleFestPlus-PS4-stable.zip) |
| **0.2.0-beta.3 Online beta** | Testers. Adds online play, not tried on real consoles yet | [Download](https://github.com/livefilesinfo-sys/wrestlefest-plus-ps4/releases/download/v0.2.0-beta.3/WrestleFestPlus-PS4-online-beta.zip) · [source and guide](https://github.com/livefilesinfo-sys/wrestlefest-plus-ps4/tree/online-beta) |

The stable link always gives the newest stable version. All versions are on the [releases page](https://github.com/livefilesinfo-sys/wrestlefest-plus-ps4/releases). No game files are included in any of them.

## What this is

This runs **WWF WrestleFest Plus v3.1.5**, HeyBotcha's fan expansion of the 1991 Technos arcade game, on a jailbroken PS4 with RetroArch. It has two parts:

1. **A MAME core.** MAME 2003-Plus with a new driver for the extra hardware WrestleFest Plus needs, linked into a PS4 RetroArch core file.
2. **A ROM script.** It turns your own WrestleFest ROM and the official patch into one `wwfwfestp.zip` that uses less than half the memory.

> **No game files are in this repo.** You need your own `wwfwfest.zip` (the World set) and the WrestleFest Plus v3.1.5 patch from its author.

## Why a patched ROM isn't enough

WrestleFest Plus is more than a ROM hack. Its author added hardware the arcade board never had, and shipped a modified MAME 0.289 (`wwf.exe`, Windows only) to run it. The patch's own readme says it does not run in regular MAME, so no existing PS4 core can load it. This project moves those hardware changes into MAME 2003-Plus, which is small enough to build for the PS4.

**Good to know**
- `wwfwfestp.zip` works only with this core. `wwf.exe` can't use it, because the graphics are stored differently.
- Keep its name. MAME finds the game by that name.

## What the build uses

`scripts/build_core.sh` downloads fixed versions of these, so everyone builds from the same code.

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

One fix was needed in MAME 2003-Plus itself: loading a save state shut the core down in games that use its newer screen timing. See [`src/mame2003-plus.patch`](src/mame2003-plus.patch).

**Left out:** controller vibration. Online play is in the separate [online beta](https://github.com/livefilesinfo-sys/wrestlefest-plus-ps4/tree/online-beta).

## Testing

Summary only. The full record, including what was *not* tested, is in [TESTING.md](TESTING.md).

- **On a PC (Linux test build):** 96,000 frames of random four-player input across six runs, with memory-error checking on. No crashes and no memory errors.
- **On the PS4 file:** every internal pointer and system import checked.
- **On a real PS4:** 0.1.0 and 0.1.1 were played on one before release. As of January 2, 2027 the game has about 8 hours of play on a PS4, across versions. Streaming was played with a test build close to 0.1.2, not with the download itself. Testing goes on, see the [changelog](CHANGELOG.md).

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
