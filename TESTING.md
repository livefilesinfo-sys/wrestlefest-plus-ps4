# Testing

What was tested, how, and what was not. Last updated 2026-12-31, 0.2.0-beta.1 and 0.2.0-beta.2.

## Update to WrestleFest Plus v3.1.5 (0.1.1 and 0.2.0-beta.2)

| Check | Result |
|---|---|
| Patch files | 7 of 23 data files differ from v3.0; all match the patch's checksums. The refresh of December 31 changed two of them again |
| Refreshed files: Manager Mode with four players, 14,000 frames of random input with memory-error checking | no crash, no memory error |
| Refreshed files: online, two players, 5,000 frames, 2% lost | identical |
| First v3.1.5 files: random four-player input with memory-error checking, 11,000 frames each: Royal Rumble, a tag match, a History Mode cage match, The Circuit | no crash, no memory error |
| One save file with every arena unlocked, loaded in v3.0 and v3.1.5 | the four arenas looked at are open in both, and the file is unchanged afterwards |
| The game's own save and load code in v3.0 and v3.1.5 | identical |
| Program killed without warning after an unlock changed | already saved |
| New core with an old v3.0 ROM | runs |
| Online build: four players in Main Event Heroes, 9,000 frames, 20-30 ms delay, 2% lost | identical on all four |

**On a real PS4:** stable 0.1.1 was tried on one. The online version was not.

**Not tested:** Survivor Series and IC Title Run.

## 1. ROM

| Check | Result |
|---|---|
| 15 original chips and 22 patch files against the checksums in the patch's `install.ps1` | all match |
| Patched `31j10.ic73` | `ef97828c`, as the official installer expects |
| Packed tiles compared with the originals | every sprite and background tile |
| Finished zip | 40 files, passes the zip test |
| Loaded by the core | no missing files, no wrong checksums |

## 2. Game, on a PC

The same source was built as a normal Linux core and run by a small program without a screen ([`test/harness.c`](test/harness.c)). It presses buttons from a script, saves pictures, measures sound level and frame time, and saves and loads states. The pictures were then looked at.

**Scripted runs**

| Run | Looked at |
|---|---|
| Attract mode, 7,200 frames | title, demo matches, high scores, new menu, colors, sound |
| Tag Match | menu, arena and player select, entrances, match |
| Main Event Heroes | story films, map, widescreen street level, recorded music, switching between both screen sizes |
| Save states in Main Event Heroes | saved at frame 5,000, loaded at 6,000 and 6,500: same place and same score each time |

**Random-input runs.** Six runs of 16,000 frames each, 96,000 in all, about 28 minutes of game time. Four players press random buttons ([`test/random_input.py`](test/random_input.py)). These used a build with AddressSanitizer and UndefinedBehaviorSanitizer, which stop at memory errors. The CPU cores this game doesn't use were built without them.

| Run | Mode |
|---|---|
| 1 | Royal Rumble |
| 2 | Singles Match |
| 3 | Main Event Heroes, all four players joined |
| 4 | Manager Mode |
| 5 | WWF Title Run |
| 6 | Tag Match |

Result: no crashes and no memory errors. There was one harmless warning, in existing MAME 2003-Plus code that calculates a hash at startup (`mame-memory.c`, signed integer overflow).

**Speed on the PC** (Intel Xeon, 2.1 GHz): about 1,200 to 1,600 frames per second without the checks, slowest single frame about 2.5 ms. The game needs 57.4 frames per second, so 17.4 ms a frame. PS4 cores are a lot slower than this, and PS4 speed has not been measured.

## 3. PS4 file, before the first start

[`scripts/check_oelf.py`](scripts/check_oelf.py) reads the finished file:

| Check | Result |
|---|---|
| Internal pointers that land outside the program | 0 of 99,536 |
| Relocations outside the program | 0 |
| Imports without a name | 0 of 322 |
| Imports missing from the PS4 system libraries it links to | none |

**Repeatable build.** `scripts/build_core.sh` was run from an empty folder. For beta.2 the emulator core came out byte for byte the same as the one in the beta; only addresses in the RetroArch part around it moved. `make_rom.py` was run on the original files and gave 40 files with the same checksums as the beta ROM.

## 4. Online play, on a PC

Several copies of the game ran as separate programs on one computer and found each other the way consoles do. The public services were replaced by small stand-ins ([`test/net_servers.py`](test/net_servers.py)), because the test computer can't reach the real ones. The code was entered with the controller, as a player would. Every 64 frames the host compares a checksum of the game's memory with each friend's.

| Run | Result |
|---|---|
| Tag Match, 4 players, random buttons, 14,000 frames, 25-40 ms delay each way, 4% of packets lost | identical |
| Main Event Heroes, 4 players, 12,000 frames, 20-30 ms delay, 2% lost. One friend had played a match before, one joined from the Tag Match menu | identical |
| Copies built with two different compilers (gcc and clang), Main Event Heroes and Tag Match, 14,000 frames each | identical |
| Two players with memory-error checking on, 3,500 frames, 5% lost | identical, no errors |
| One of three players leaves | the other two go on, still identical |
| Host leaves | friend sees THE CONNECTION TO THE HOST IS LOST, then can play on alone |
| Wrong code | refused after 20 seconds |
| No internet | NO INTERNET CONNECTION |

"Identical" means no checksum differed and the pictures saved near the end were the same file on every copy.

**Not tested:** real consoles, the real public services, real routers, and the Windows build.

## 5. Real PS4

| Check | Result |
|---|---|
| Core starts | yes |
| Info file found, core listed for the game | fixed in beta.2 |
| Game loads and plays | yes, works well so far |
| Everything else | in beta test, see the list in the [changelog](CHANGELOG.md) |

## Not tested

- Survivor Series, IC Title Run, The Circuit, History Mode
- A complete playthrough of any mode
- Side-by-side comparison with the original `wwf.exe`
- Speed, save states and saved unlocks on the PS4
- Online play on real consoles
- PS4 models or firmware other than the one used for the beta

## Run the tests again

```
gcc -O2 -I work/mame/src/libretro-common/include -o harness test/harness.c -ldl
mkdir shots
EVERY=300 ./harness core.so wwfwfestp.zip 16000 "$(python3 test/random_input.py 1 70 16000)" shots
```

For online play, start the stand-ins, then two to four copies for 5,000 online frames:

```
python3 test/net_servers.py &
python3 test/net_test.py 4 shots 5000 rnd=5 rndf=100 LAG=25 JIT=15 LOSS=4
```

`core.so` is the Linux core: run `make` in `work/mame` after `build_core.sh` has patched it. The second number of `random_input.py` moves through the menu (7 right, 6 left, 5 down, 4 up, 0 button 1), and `EVERY` is how often to save a picture.
