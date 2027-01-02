#!/bin/bash
# Build wrestlefestplus_libretro_ps4.self on 64-bit Linux.
# Needs: git curl make python3 gcc, and clang + lld + llvm (18 was used).
#   scripts/build_core.sh [work folder]
set -euo pipefail
R=$(cd "$(dirname "$0")/.." && pwd); W=$(mkdir -p "${1:-$R/work}" && cd "${1:-$R/work}" && pwd); J=$(nproc)
REL=https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/releases/download

get() { # folder url commit
	[ -d "$W/$1/.git" ] && return
	git init -q "$W/$1"; git -C "$W/$1" fetch -q --depth 1 "$2" "$3"
	GIT_LFS_SKIP_SMUDGE=1 git -C "$W/$1" checkout -q FETCH_HEAD
}
echo "== sources"
get mame https://github.com/libretro/mame2003-plus-libretro.git d97e113e5b8ed624716ac837b77d8cc3ff68e96c
get ra https://github.com/sealedace/retroarch-ps4.git 0c103bba7fd2d2fb8fc8a796f75d7d20cec7457a
# v0.4: libraries and crt1.o.  v0.5.2: headers, linker script, create-fself.
[ -d "$W/oo4/lib" ] || { mkdir -p "$W/oo4"; curl -sfL $REL/v0.4/v0.4.tar.gz | tar xz -C "$W/oo4"; }
[ -d "$W/oo5/OpenOrbis" ] || { mkdir -p "$W/oo5"; curl -sfL $REL/v0.5.2/v0.5.2.tar.gz | tar xz -C "$W/oo5"; }
O4=$W/oo4; O5=$W/oo5/OpenOrbis/PS4Toolchain; chmod +x "$O5"/bin/linux/*

echo "== patch MAME 2003-Plus"
cd "$W/mame"; git checkout -q -- .
git apply "$R/src/mame2003-plus.patch"
cp "$R/src/wwfwfestp.c" "$R/src/wwfwfestp_roms.h" src/drivers/
cp "$R/src/driver_ps4.c" "$R/src/wfnet.c" "$R/src/wfnet.h" src/

echo "== compile the core"
B=$W/obj; rm -rf "$B"; mkdir -p "$B"
make -n -B platform=unix 2>/dev/null | grep -oE '^cc -c -o.*' > "$W/cmds" || true
grep -oE 'src/[^ ]*\.c( |$)' "$W/cmds" | tr -d ' ' | sort -u | grep -vE '^src/driver\.c$|rthreads|lib/sljit/' > "$W/srcs"
echo src/driver_ps4.c >> "$W/srcs"
F=$(grep 'wwfwfestp\.c' "$W/cmds" | head -1 | sed -E 's/^cc -c -o[^ ]* [^ ]* //; s/-DGIT_VERSION=[^ ]*"* *[0-9a-f]+"?\\?"* ?//; s/-fvisibility=hidden//; s/-Werror=[a-z-]*//g; s/-W[a-z-]*//g; s/-DHAVE_THREADS//; s/-D_XOPEN_SOURCE=500//; s/-DHAVE_ICONV//; s/-DHAVE_LANGINFO_CODESET//')
TC="--target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -include $W/ra/defines/oosdk_fixups.h -isysroot $O5 -isystem $O5/include -DORBIS -D__ORBIS__ -DHAVE_OOSDK -D_GNU_SOURCE -march=btver2 -w"
export F TC B
one() { x=; [ "$1" = src/libretro-deps/libFLAC/cpu.c ] && x=-U__FreeBSD__
	clang -c $TC $x $F '-DGIT_VERSION=" wfplus"' -o "$B/$(echo "${1%.c}" | tr / _).o" "$1"; }
export -f one
xargs -P"$J" -I{} bash -c 'one {}' < "$W/srcs"
clang -c $TC -o "$B/src_sljit_stub.o" "$R/src/sljit_stub.c"
llvm-ar rcs "$B/libm.a" "$B"/src_*.o
U=; K=
for a in api_version cheat_reset cheat_set deinit get_memory_data get_memory_size get_region get_system_av_info get_system_info init load_game load_game_special reset run serialize serialize_size set_audio_sample set_audio_sample_batch set_controller_port_device set_environment set_input_poll set_input_state set_video_refresh unload_game unserialize; do
	U="$U -u retro_$a"; K="$K --keep-global-symbol=retro_$a"; done
ld.lld -r -m elf_x86_64 $U -o "$B/all.o" "$B/libm.a"
llvm-objcopy $K "$B/all.o" "$B/core.o"          # hide everything but the libretro API
rm -f "$W/core.a"; llvm-ar rcs "$W/core.a" "$B/core.o"

echo "== link into PS4 RetroArch"
M=$W/mo; mkdir -p "$M" "$W/shim"
for f in "$O5"/include/orbis/*.h; do ln -sf "$f" "$W/shim/$(basename "$f" | tr A-Z a-z)"; done
(cd "$M"; llvm-ar x "$O4/lib/libc.a" inet_aton.lo; llvm-objcopy --weaken-symbol=inet_aton inet_aton.lo inet_aton_w.o
 printf 'void _init(void){}\nvoid _fini(void){}\n' > i.c; clang --target=x86_64-pc-freebsd12-elf -fPIC -c i.c -o initfini.o)
clang --target=x86_64-pc-freebsd12-elf -fPIC -O2 -isysroot "$O5" -isystem "$O5/include" -c "$R/src/stream_plugin.c" -o "$M/stream_plugin.o"
cd "$W/ra"; git checkout -q -- .
python3 - "$O4" "$O5" "$W" <<'PY'
import sys
o4, o5, w = sys.argv[1:]
def edit(path, pairs):
    s = open(path).read()
    for a, b in pairs:
        assert a in s, a
        s = s.replace(a, b)
    open(path, 'w').write(s)
edit('Makefile.ps4', [
    # the PS4's own C library first, the static one only for what is left
    ('PS4_LIBS += -lc -lc++ -lc++abi -lkernel -lSceLibcInternal -lSceSysmodule', 'PS4_LIBS += -lkernel -lSceLibcInternal -lScePosix -lSceSysmodule'),
    ('$(LIBS) $(CRT1)', '$(LIBS) -lc++ %s/mo/inet_aton_w.o %s/mo/initfini.o -lc $(CRT1)' % (w, w)),
    ('-L$(OO_PS4_TOOLCHAIN)/lib', '-L%s/lib' % o4),
    # OrbisCast's plugin is loaded before the sound opens, see src/stream_plugin.c
    ('LDFLAGS  := -m elf_x86_64 -pie', 'LDFLAGS  := -m elf_x86_64 -pie --wrap=sceAudioOutInit %s/mo/stream_plugin.o' % w),
    ('$(CRT1): $(OO_PS4_TOOLCHAIN)/lib/crt1.o', '$(CRT1): %s/lib/crt1.o' % o4),
    ('-idirafter gfx/include/ANGLE', '-idirafter gfx/include/ANGLE -idirafter %s/shim' % w)])
edit('libretro-common/include/retro_miscellaneous.h', [
    ('defined(WIIU) || defined(ORBIS)', 'defined(WIIU)'),
    ('#define PATH_MAX_LENGTH 4096', '#if defined(ORBIS)\n#define PATH_MAX_LENGTH 1024\n#else\n#define PATH_MAX_LENGTH 4096\n#endif')])
PY
rm -f retroarch_ps4.elf retroarch_ps4.oelf eboot.bin
OO_PS4_TOOLCHAIN=$O5 make -f Makefile.ps4 -j"$J" HAVE_KEYBOARD=1 CORE="$W/core.a" > "$W/ra.log" 2>&1 || { grep error "$W/ra.log"; exit 1; }
python3 "$R/scripts/check_oelf.py" retroarch_ps4.oelf
mkdir -p "$R/out"; cp eboot.bin "$R/out/wrestlefestplus_libretro_ps4.self"; cp "$R/wrestlefestplus_libretro.info" "$R/out/"
ls -la "$R/out"
