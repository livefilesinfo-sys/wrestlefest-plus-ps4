/*******************************************************************************
 WWF WrestleFest Plus v3.0 (fan expansion by HeyBotcha)

 Backport to MAME 2003-Plus of the MAME 0.289 driver changes published with the
 patch (wrestlefest_plus_driver.patch, wfmusic.h). Online play: see wfnet.h and
 "Online play" below.

 The tile ROMs are expected in repacked form: duplicate tiles removed, an index
 of 32-bit little endian tile numbers, left pixel in the low nibble.
*******************************************************************************/

#include "driver.h"
#include "state.h"
#include "vidhrdw/generic.h"
#include "cpu/m68000/m68000.h"
#include "cpu/z80/z80.h"
#include "wfnet.h"

#define R_OKI    REGION_SOUND1
#define R_VOX    REGION_SOUND2
#define R_CROWD  REGION_SOUND3
#define R_MUS    REGION_SOUND4
#define R_SND    REGION_SOUND5
#define R_SPR    REGION_GFX4
#define R_SPRIX  REGION_GFX5
#define R_BG     REGION_GFX6
#define R_BGIX   REGION_GFX7
#define R_FG     REGION_GFX8
#define R_PRG    REGION_USER1
#define R_DAT    REGION_USER2
#define R_X      REGION_USER3
#define R_Y      REGION_USER4
#define R_Z      REGION_USER5
#define R_LOOK   REGION_USER6
#define R_W      REGION_USER7
#define R_MOV    REGION_USER8

enum { B_PRG = 1, B_DAT, B_XLO, B_XHI, B_LOOK0, B_LOOK1, B_Y, B_Z0, B_Z1, B_W0, B_W1, B_W2, B_W3, B_W4, B_SND };

static struct tilemap *fg0_tilemap, *bg0_tilemap, *bg1_tilemap;
static data16_t *fg0_ram, *bg0_ram, *bg1_ram;            /* text, layer 0 (4 bytes a tile), layer 1 (2 bytes a tile) */
static data16_t *p_ext, *p_fg0, *p_work, *p_ram, *p_net;
static data8_t *z80_ram;
static int net_on;                                       /* playing together: buttons and switches come from wfnet */
static UINT16 net_in[4];
static UINT32 net_dsw[2];
static UINT16 ext_copy[0x200];
static UINT16 scroll[4];
static UINT16 p_bg, p_wide, p_front, p_bg1[2], p_on, look_sel[2], w_sel;
static UINT8 pri_reg, oki_lo, oki_hi, vox_bank, snd_bank, snd_ok, p_fast;
static UINT8 sndq[64];
static UINT32 sndq_in, sndq_out;
static void *scan_timer, *sndq_timer;

static struct { UINT32 addr; UINT16 on, off; } *patch;
static int patches;

/* a byte write of the 68000 puts the byte on both halves of the bus */
INLINE UINT16 smear(data16_t data, data16_t mem_mask)
{
	if ((mem_mask & 0xff00) == 0xff00) return (data & 0xff) | (data << 8);
	if ((mem_mask & 0x00ff) == 0x00ff) return (data & 0xff00) | (data >> 8);
	return data;
}

/*******************************************************************************
 Recorded music
*******************************************************************************/
static const UINT8 *mus_rom;
static UINT32 mus_len, mus_off, mus_count, mus_loop, mus_pos;
static INT32 mus_fade, mus_gain, mus_playing, mus_pred[2], mus_idx[2], mus_lpred[2], mus_lidx[2];
static int mus_stream = -1;
#define GMAX 32000

static UINT32 rd32(const UINT8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (UINT32)p[3] << 24; }
static UINT32 rd16(const UINT8 *p) { return p[0] | p[1] << 8; }

INLINE void mus_step(int c, int n)
{
	static const UINT16 st[89] = {
		7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,
		307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,
		4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767 };
	static const INT8 ix[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };
	const int s = st[mus_idx[c]];
	int d = s >> 3, v;
	if (n & 1) d += s >> 2;
	if (n & 2) d += s >> 1;
	if (n & 4) d += s;
	v = mus_pred[c] + ((n & 8) ? -d : d);
	mus_pred[c] = v < -32768 ? -32768 : v > 32767 ? 32767 : v;
	v = mus_idx[c] + ix[n & 7];
	mus_idx[c] = v < 0 ? 0 : v > 88 ? 88 : v;
}

static void mus_update(int param, INT16 **buffer, int length)
{
	int i, c;
	for (i = 0; i < length && mus_playing; i++)
	{
		UINT8 b;
		if (mus_pos == mus_loop) for (c = 0; c < 2; c++) { mus_lpred[c] = mus_pred[c]; mus_lidx[c] = mus_idx[c]; }
		b = mus_rom[mus_off + mus_pos];
		mus_step(0, b & 15); mus_step(1, b >> 4);
		for (c = 0; c < 2; c++) buffer[c][i] = (INT16)((INT64)mus_pred[c] * mus_gain / GMAX);
		if (mus_fade && --mus_gain <= 0) mus_playing = 0;
		if (++mus_pos >= mus_count)
		{
			mus_pos = mus_loop;
			for (c = 0; c < 2; c++) { mus_pred[c] = mus_lpred[c]; mus_idx[c] = mus_lidx[c]; }
		}
	}
	for (; i < length; i++) buffer[0][i] = buffer[1][i] = 0;
}

/* d = the sound command; returns what the sound processor shall get */
static UINT8 mus_command(UINT8 d)
{
	UINT32 i;
	if (!mus_rom || mus_stream < 0) return d;
	if (d > 0x1f && d != 0xff) return d;
	stream_update(mus_stream, 0);
	if (d == 0x1f) { if (mus_playing) mus_fade = 1; return d; }
	for (i = 0; d >= 0x01 && d <= 0x1e && i < rd32(mus_rom + 8) && i < 30; i++)
	{
		const UINT8 *p = mus_rom + 16 + i * 16;
		UINT32 off, n;
		if (rd32(p) != d) continue;
		off = rd32(p + 4); n = rd32(p + 8);
		if (!n || (UINT64)off + n > mus_len) break;
		mus_off = off; mus_count = n; mus_loop = rd32(p + 12) < n ? rd32(p + 12) : 0;
		mus_pos = 0; mus_fade = 0; mus_gain = GMAX; mus_playing = 1;
		memset(mus_pred, 0, sizeof(mus_pred)); memset(mus_idx, 0, sizeof(mus_idx));
		memset(mus_lpred, 0, sizeof(mus_lpred)); memset(mus_lidx, 0, sizeof(mus_lidx));
		return 0x00;
	}
	mus_playing = 0;
	return d;
}

static int mus_start(const struct MachineSound *msound)
{
	static const char *names[2] = { "Recorded music L", "Recorded music R" };
	static const int levels[2] = { MIXER(60, MIXER_PAN_LEFT), MIXER(60, MIXER_PAN_RIGHT) };
	const UINT8 *r = memory_region(R_MUS);
	mus_rom = NULL; mus_playing = 0; mus_stream = -1;
	if (!Machine->sample_rate) return 0;
	if (r && !memcmp(r, "WFMU", 4)) { mus_rom = r; mus_len = memory_region_length(R_MUS); }
	mus_stream = stream_init_multi(2, names, levels, mus_rom ? rd32(mus_rom + 4) : 32000, 0, mus_update);
	state_save_register_UINT32("wfmusic", 0, "off", &mus_off, 1);
	state_save_register_UINT32("wfmusic", 0, "count", &mus_count, 1);
	state_save_register_UINT32("wfmusic", 0, "loop", &mus_loop, 1);
	state_save_register_UINT32("wfmusic", 0, "pos", &mus_pos, 1);
	state_save_register_INT32("wfmusic", 0, "fade", &mus_fade, 1);
	state_save_register_INT32("wfmusic", 0, "gain", &mus_gain, 1);
	state_save_register_INT32("wfmusic", 0, "playing", &mus_playing, 1);
	state_save_register_INT32("wfmusic", 0, "pred", mus_pred, 2);
	state_save_register_INT32("wfmusic", 0, "idx", mus_idx, 2);
	state_save_register_INT32("wfmusic", 0, "lpred", mus_lpred, 2);
	state_save_register_INT32("wfmusic", 0, "lidx", mus_lidx, 2);
	return mus_stream < 0;
}

/*******************************************************************************
 Banks and program patches
*******************************************************************************/
static void set_look(int i)
{
	memory_set_bankptr(B_LOOK0 + i, look_sel[i] ? memory_region(R_LOOK) + (look_sel[i] - 1) * 0x30000
	                                     : memory_region(R_X) + 0x28000 + i * 0x30000);
}

static void set_w(void)
{
	int i;
	for (i = 0; i < 5; i++) memory_set_bankptr(B_W0 + i, memory_region(R_W) + w_sel * 0xf0000 + i * 0x30000);
}

static void set_snd(void)
{
	const int n = snd_ok ? snd_bank : 0;
	memory_set_bankptr(B_SND, n ? memory_region(R_SND) + n * 0x4000 : memory_region(REGION_CPU2) + 0x8000);
}

static void apply_patches(void)
{
	UINT16 *rom = (UINT16 *)memory_region(REGION_CPU1);
	int i;
	for (i = 0; i < patches; i++) rom[patch[i].addr >> 1] = p_on ? patch[i].on : patch[i].off;
}

static void apply_wide(void)
{
	struct rectangle r;
	r.min_x = 0; r.min_y = 8;
	r.max_x = p_wide ? 383 : 319; r.max_y = p_wide ? 295 : 247;
	screen_configure(448, p_wide ? 312 : 272, &r, screen_frame_period());
}

static void set_speed(void) { cpunum_set_clockscale(0, p_fast ? 30.0 / 18.0 : 1.0); }

static int mov_scene, mov_scale;
static int mov_start;
static const UINT8 *mov;

static void plus_postload(void)
{
	set_look(0); set_look(1); set_w(); set_snd();
	apply_patches();
	set_speed();
	mov_scene = -1;
	tilemap_mark_all_tiles_dirty(ALL_TILEMAPS);
}

/*******************************************************************************
 Write handlers
*******************************************************************************/
static WRITE16_HANDLER( fg0_w )
{
	fg0_ram[offset] = smear(data, mem_mask) & 0xff;
	p_fg0[offset / 2] = 0;
	tilemap_mark_tile_dirty(fg0_tilemap, offset / 2);
}
static WRITE16_HANDLER( p_fg0_w ) { COMBINE_DATA(&p_fg0[offset]); tilemap_mark_tile_dirty(fg0_tilemap, offset); }
static WRITE16_HANDLER( bg0_w ) { COMBINE_DATA(&bg0_ram[offset]); tilemap_mark_tile_dirty(bg0_tilemap, offset / 2); }
static WRITE16_HANDLER( bg1_w ) { COMBINE_DATA(&bg1_ram[offset]); if (offset < 0x400) tilemap_mark_tile_dirty(bg1_tilemap, offset); }

static READ16_HANDLER( pal_r ) { return paletteram16[(offset & 0x000f) | (offset & 0x7fc0) >> 2]; }
static WRITE16_HANDLER( pal_w ) { paletteram16_xxxxBBBBGGGGRRRR_word_w((offset & 0x000f) | (offset & 0x7fc0) >> 2, data, mem_mask); }
static WRITE16_HANDLER( p_pal_w ) { paletteram16_xxxxBBBBGGGGRRRR_word_w(0x2000 + offset, data, mem_mask); }
static WRITE16_HANDLER( p_bgpal_w ) { paletteram16_xxxxBBBBGGGGRRRR_word_w(0x3000 + offset, data, mem_mask); }

static READ16_HANDLER( scroll_r ) { return scroll[offset]; }
static WRITE16_HANDLER( scroll_w ) { COMBINE_DATA(&scroll[offset]); }
static WRITE16_HANDLER( flip_w ) { flip_screen_set(data & 1); }
static WRITE16_HANDLER( pri_w ) { if (ACCESSING_LSB) pri_reg = data & 0xff; }
static WRITE16_HANDLER( irqack_w ) { cpunum_set_input_line(0, offset ? 2 : 3, CLEAR_LINE); }

static WRITE16_HANDLER( sprbuf_w )
{
	buffer_spriteram16_w(0, 0, 0);
	memcpy(ext_copy, p_ext, sizeof(ext_copy));
}

static WRITE16_HANDLER( p_on_w )
{
	const UINT16 on = smear(data, mem_mask) ? 1 : 0;
	if (on != p_on) { p_on = on; apply_patches(); tilemap_mark_all_tiles_dirty(fg0_tilemap); }
}
static WRITE16_HANDLER( p_bg_w )
{
	const UINT16 old = p_bg;
	COMBINE_DATA(&p_bg);
	if (p_bg != old) { tilemap_mark_all_tiles_dirty(bg0_tilemap); tilemap_mark_all_tiles_dirty(bg1_tilemap); }
}
static WRITE16_HANDLER( p_wide_w )
{
	const UINT16 old = p_wide;
	COMBINE_DATA(&p_wide);
	if (!p_wide != !old) apply_wide();
}
static WRITE16_HANDLER( p_front_w ) { COMBINE_DATA(&p_front); }
static WRITE16_HANDLER( p_bg1_w )
{
	const UINT16 old = p_bg1[offset];
	COMBINE_DATA(&p_bg1[offset]);
	if (p_bg1[offset] != old) tilemap_mark_all_tiles_dirty(bg1_tilemap);
}
static WRITE16_HANDLER( p_wsel_w ) { w_sel = smear(data, mem_mask) & 1; set_w(); }
static WRITE16_HANDLER( p_look_w ) { data = smear(data, mem_mask); look_sel[offset] = data < 97 ? data : 0; set_look(offset); }
static WRITE16_HANDLER( p_voxbank_w ) { if (ACCESSING_LSB) { vox_bank = data & 7; OKIM6295_set_bank_base(1, vox_bank * 0x40000); } }

/*******************************************************************************
 Sound commands wait 250 us each, so the faster main CPU can't outrun the Z80
*******************************************************************************/
static void sndq_next(int param)
{
	if (sndq_out == sndq_in) { timer_adjust(sndq_timer, TIME_NEVER, 0, 0); return; }
	soundlatch_w(0, sndq[sndq_out++ & 63]);
	cpunum_set_input_line(1, INPUT_LINE_NMI, PULSE_LINE);
	timer_adjust(sndq_timer, TIME_IN_USEC(250), 0, 0);
}
static WRITE16_HANDLER( sound_w )
{
	sndq[sndq_in++ & 63] = mus_command(smear(data, mem_mask) & 0xff);
	if (timer_timeleft(sndq_timer) >= TIME_NEVER) sndq_next(0);
}

static WRITE8_HANDLER( oki_lo_w ) { oki_lo = data & 1; OKIM6295_set_bank_base(0, ((oki_hi << 1) | oki_lo) * 0x40000); }
static WRITE8_HANDLER( oki_hi_w ) { oki_hi = data & 7; OKIM6295_set_bank_base(0, ((oki_hi << 1) | oki_lo) * 0x40000); }
static WRITE8_HANDLER( snd_bank_w ) { snd_bank = data & 7; set_snd(); }

static int port_r(int n)
{
	if (net_on)
	{
		if (n < 4) return ~net_in[n] & 0xff;
		if (n == 4) return ((net_in[0] | net_in[1] | net_in[2] | net_in[3]) & 0x100) ? 0xfe : 0xff;
		if (n >= 6) return net_dsw[n - 6];
	}
	return readinputport(n);
}
static READ16_HANDLER( inputs_r )
{
	switch (offset)
	{
	case 0: return ((port_r(0) | port_r(4) << 8) & 0xcfff) | ((port_r(7) & 0xc0) << 6);
	case 1: return (port_r(1) & 0xc0ff) | 0xc000 | ((port_r(7) & 0x3f) << 8);
	case 2: return (port_r(2) & 0xc0ff) | 0xc000 | ((port_r(6) & 0x3f) << 8);
	}
	return ((port_r(3) | port_r(5) << 8) & 0xfcff) | ((port_r(6) & 0xc0) << 2);
}

/*******************************************************************************
 Memory maps
*******************************************************************************/
#define BANK(lo, hi, n) AM_RANGE(lo, hi) AM_READWRITE(MRA16_BANK##n, MWA16_NOP)

static ADDRESS_MAP_START( map, ADDRESS_SPACE_PROGRAM, 16 )
	AM_RANGE(0x000000, 0x07ffff) AM_READWRITE(MRA16_ROM, MWA16_ROM)
	AM_RANGE(0x080000, 0x080fff) AM_READWRITE(MRA16_RAM, bg0_w) AM_BASE(&bg0_ram)
	AM_RANGE(0x082000, 0x082fff) AM_READWRITE(MRA16_RAM, bg1_w) AM_BASE(&bg1_ram)
	BANK(0x090000, 0x0bffff, 10)
	AM_RANGE(0x0c0000, 0x0c1fff) AM_READWRITE(MRA16_RAM, fg0_w) AM_BASE(&fg0_ram)
	AM_RANGE(0x0c2000, 0x0c3fff) AM_RAM AM_BASE(&spriteram16) AM_SIZE(&spriteram_size)
	AM_RANGE(0x100000, 0x100007) AM_READWRITE(scroll_r, scroll_w)
	AM_RANGE(0x10000a, 0x10000b) AM_WRITE(flip_w)
	BANK(0x110000, 0x13ffff, 11)
	AM_RANGE(0x140000, 0x140003) AM_WRITE(irqack_w)
	AM_RANGE(0x140008, 0x140009) AM_WRITE(sprbuf_w)
	AM_RANGE(0x14000c, 0x14000d) AM_WRITE(sound_w)
	AM_RANGE(0x140010, 0x140011) AM_WRITE(pri_w)
	AM_RANGE(0x140020, 0x140027) AM_READ(inputs_r)
	BANK(0x150000, 0x17ffff, 12)
	AM_RANGE(0x180000, 0x18ffff) AM_READWRITE(pal_r, pal_w) AM_BASE(&paletteram16)
	BANK(0x190000, 0x1bffff, 13)
	AM_RANGE(0x1c0000, 0x1c3fff) AM_RAM AM_BASE(&p_ram)
	BANK(0x1d0000, 0x1fffff, 14)
	BANK(0x200000, 0x3fffff, 1)
	AM_RANGE(0x400000, 0x43ffff) AM_RAM AM_BASE(&p_work)
	AM_RANGE(0x440000, 0x441fff) AM_WRITE(p_pal_w)
	AM_RANGE(0x442000, 0x443fff) AM_WRITE(p_bgpal_w)
	BANK(0x444000, 0x47ffff, 7)
	AM_RANGE(0x480000, 0x4803ff) AM_RAM AM_BASE(&p_ext)
	AM_RANGE(0x484000, 0x484fff) AM_READWRITE(MRA16_RAM, p_fg0_w) AM_BASE(&p_fg0)
	AM_RANGE(0x488000, 0x4883ff) AM_RAM AM_BASE(&generic_nvram16) AM_SIZE(&generic_nvram_size)
	BANK(0x490000, 0x4bffff, 8)
	AM_RANGE(0x4c0000, 0x4c0001) AM_WRITE(p_on_w)
	AM_RANGE(0x4c0010, 0x4c0011) AM_READWRITE(OKIM6295_status_1_lsb_r, OKIM6295_data_1_lsb_w)
	AM_RANGE(0x4c0012, 0x4c0013) AM_WRITE(p_voxbank_w)
	AM_RANGE(0x4c0014, 0x4c0015) AM_READWRITE(OKIM6295_status_2_lsb_r, OKIM6295_data_2_lsb_w)
	AM_RANGE(0x4c0020, 0x4c0021) AM_WRITE(p_bg_w)
	AM_RANGE(0x4c0022, 0x4c0023) AM_WRITE(p_wide_w)
	AM_RANGE(0x4c0024, 0x4c0025) AM_WRITE(p_front_w)
	AM_RANGE(0x4c0026, 0x4c0029) AM_WRITE(p_bg1_w)
	AM_RANGE(0x4c002a, 0x4c002b) AM_WRITE(p_wsel_w)
	AM_RANGE(0x4c002c, 0x4c002f) AM_WRITE(p_look_w)
	AM_RANGE(0x4c0100, 0x4c01ff) AM_RAM AM_BASE(&p_net)      /* online play: words between the program and wfnet */
	BANK(0x4d0000, 0x4fffff, 9)
	BANK(0x500000, 0x527fff, 3)
	BANK(0x528000, 0x557fff, 5)
	BANK(0x558000, 0x587fff, 6)
	BANK(0x588000, 0x7fffff, 4)
	BANK(0x800000, 0xffffff, 2)
ADDRESS_MAP_END

static ADDRESS_MAP_START( map_sound, ADDRESS_SPACE_PROGRAM, 8 )
	AM_RANGE(0x0000, 0x7fff) AM_READWRITE(MRA8_ROM, MWA8_ROM)
	AM_RANGE(0x8000, 0xbfff) AM_READWRITE(MRA8_BANK15, MWA8_NOP)
	AM_RANGE(0xc000, 0xc7ff) AM_RAM AM_BASE(&z80_ram)
	AM_RANGE(0xc800, 0xc800) AM_WRITE(YM2151_register_port_0_w)
	AM_RANGE(0xc801, 0xc801) AM_READWRITE(YM2151_status_port_0_r, YM2151_data_port_0_w)
	AM_RANGE(0xd800, 0xd800) AM_READWRITE(OKIM6295_status_0_r, OKIM6295_data_0_w)
	AM_RANGE(0xe000, 0xe000) AM_READ(soundlatch_r)
	AM_RANGE(0xe800, 0xe800) AM_WRITE(oki_lo_w)
	AM_RANGE(0xf000, 0xf000) AM_WRITE(oki_hi_w)
	AM_RANGE(0xf800, 0xf800) AM_WRITE(snd_bank_w)
ADDRESS_MAP_END

/*******************************************************************************
 Video
*******************************************************************************/
static const UINT32 *bg_ix, *spr_ix;
static UINT32 bg_n, spr_n;
static const UINT8 *bg_rom, *spr_rom, *fg_rom;
static struct GfxElement gfx_orig_plus;      /* the original sprite tiles with the Plus palettes */

static void plus_tile(const UINT8 *data, int base, int color)
{
	tile_info.tile_number = 0;
	tile_info.pen_data = data;
	tile_info.pal_data = &Machine->remapped_colortable[base + color * 16];
	tile_info.pen_usage = 0;
	tile_info.flags = TILE_4BPP;
}

static void get_fg0_tile_info(int tile_index)
{
	const data16_t *t = &fg0_ram[tile_index * 2];
	const int tileno = (t[0] & 0xff) | ((t[1] & 0x0f) << 8), colbank = (t[1] & 0xf0) >> 4;
	const UINT16 e = p_fg0[tile_index];
	if (e & 0xff)
	{
		const UINT32 num = ((((UINT32)(e & 0xff) - 1) << 12) | tileno) & 0x1ffff;
		plus_tile(fg_rom + num * 32, (e >> 8) ? 0x2000 : 0, (e >> 8) ? e >> 8 : colbank);
		return;
	}
	SET_TILE_INFO(0, tileno, colbank, 0)
}

static void get_bg0_tile_info(int tile_index)
{
	const data16_t *t = &bg0_ram[tile_index * 2];
	if (p_bg)
	{
		plus_tile(bg_rom + bg_ix[(t[1] | ((UINT32)(t[0] & 0xff00) << 8)) % bg_n] * 128, 0x3000, t[0] & 0xff);
		return;
	}
	SET_TILE_INFO(2, t[1] & 0x0fff, t[0] & 0x000f, TILE_FLIPYX((t[0] & 0x00c0) >> 6))
}

static void get_bg1_tile_info(int tile_index)
{
	const data16_t a = bg1_ram[tile_index];
	if (p_bg & 2)
	{
		plus_tile(bg_rom + bg_ix[(((UINT32)(p_bg1[0] & 0x3ff) << 12) | (a & 0x0fff)) % bg_n] * 128, 0x3000, (p_bg1[1] + (a >> 12)) & 0xff);
		return;
	}
	SET_TILE_INFO(3, a & 0x0fff, a >> 12, 0)
}

static void draw_tile(struct mame_bitmap *bitmap, const struct rectangle *clip, UINT32 num, int color, int flipx, int flipy, int sx, int sy)
{
	const UINT32 u = spr_ix[num % spr_n];
	const UINT8 *src;
	const pen_t *pal;
	int x, y, x0, x1, y0, y1;
	if (!u) return;                                       /* tile 0 of the packed set is the empty one */
	x0 = sx < clip->min_x ? clip->min_x : sx; x1 = sx + 15 > clip->max_x ? clip->max_x : sx + 15;
	y0 = sy < clip->min_y ? clip->min_y : sy; y1 = sy + 15 > clip->max_y ? clip->max_y : sy + 15;
	if (x0 > x1 || y0 > y1) return;
	src = spr_rom + u * 128;
	pal = &Machine->remapped_colortable[color];
	for (y = y0; y <= y1; y++)
	{
		const UINT8 *l = src + (flipy ? 15 - (y - sy) : y - sy) * 8;
		UINT16 *d = (UINT16 *)bitmap->line[y];
		for (x = x0; x <= x1; x++)
		{
			const int px = flipx ? 15 - (x - sx) : x - sx;
			const int p = (px & 1) ? l[px >> 1] >> 4 : l[px >> 1] & 15;
			if (p) d[x] = pal[p];
		}
	}
}

static void draw_sprites(struct mame_bitmap *bitmap, const struct rectangle *cliprect, int pass)
{
	const data16_t *source = buffered_spriteram16;
	int i;
	for (i = 0; i < 0x200; i++, source += 8)
	{
		int xpos, ypos, flipx, flipy, chain, count, col, bank, pal, mask;
		UINT32 num;
		const UINT16 e = ext_copy[i & 0x1ff];
		const struct GfxElement *g = Machine->gfx[1];

		if (!(source[1] & 1)) continue;
		xpos = (source[5] & 0xff) | (source[1] & 4) << 6;
		if (xpos > 512 - 16) xpos -= 512;
		ypos = (source[0] & 0xff) | (source[1] & 2) << 7;
		ypos = ((256 - ypos) & 0x1ff) - 16;
		flipx = (source[1] >> 4) & 1;
		flipy = (source[1] >> 3) & 1;
		chain = (source[1] & 0xe0) >> 5;
		for (mask = 0; mask < chain; ) mask = mask * 2 + 1;
		num = ((source[2] & 0xff) | (source[3] & 0xff) << 8) & ~mask;
		col = source[4] & 0x0f;
		bank = e & 0xff; pal = e >> 8;
		if (bank) num |= (UINT32)(bank - 1) << 16;
		else if (pal) g = &gfx_orig_plus;
		if (pal) col = pal;
		if (pass)
		{
			const int lo = p_front >> 8, hi = p_front & 0xff;
			const int front = pal && pal >= lo && pal <= hi && (((lo ^ hi) & 4) || !((pal ^ lo) & 4));
			if (front != (pass == 2)) continue;
		}
		if (flip_screen)
		{
			flipy = !flipy; flipx = !flipx;
			ypos = 240 - ypos; xpos = 304 - xpos;
		}
		for (count = 0; count <= chain; count++)
		{
			int y;
			if (flip_screen) y = !flipy ? ypos + 16 * chain - 16 * count : ypos + 16 * count;
			else y = flipy ? ypos - 16 * chain + 16 * count : ypos - 16 * count;
			if (y > cliprect->max_y || y + 15 < cliprect->min_y) continue;
			if (bank) draw_tile(bitmap, cliprect, num + count, (pal ? 0x2000 : 0x0400) + col * 16, flipx, flipy, xpos, y);
			else drawgfx(bitmap, g, num + count, col, flipx, flipy, xpos, y, cliprect, TRANSPARENCY_PEN, 0);
		}
	}
}

/* moving pictures of the story, drawn over the still they belong to */
static void draw_movie(struct mame_bitmap *bitmap, const struct rectangle *cliprect)
{
	enum { PX = 60, PY = 12, PW = 264, PH = 176, PEN = 0x4000 };
	int sx, sy, cell, code, sc = -1, n, i, x, y, scale, x0, x1, y0, y1;
	UINT32 sum = 0, ref, np, k, rate;
	const UINT8 *e, *row, *til, *fmap;

	if (!mov || !p_wide || !p_bg) return;
	sx = pri_reg == 0x78 ? scroll[0] : scroll[2];
	sy = pri_reg == 0x78 ? scroll[1] : scroll[3];
	cell = ((((PY + PH / 2 + sy) & 511) >> 4) << 5) | (((PX + PW / 2 + sx) & 511) >> 4);
	code = (int)(bg0_ram[cell * 2 + 1] | ((UINT32)(bg0_ram[cell * 2] & 0xff00) << 8)) - 0x14000;
	n = rd16(mov + 6);
	for (i = 0; i < n && sc < 0 && code > 0; i++)
		if (code >= (int)rd16(mov + 16 + i * 32) && code <= (int)rd16(mov + 18 + i * 32)) sc = i;
	if (sc < 0) { mov_scene = -1; return; }
	e = mov + 16 + sc * 32;
	for (i = 0; i < 0x1000; i++) { const UINT16 c = paletteram16[0x3000 + i]; sum += (c & 15) + ((c >> 4) & 15) + ((c >> 8) & 15); }
	ref = rd32(e + 4); if (!ref) ref = 1;
	scale = (sum * 16 + ref / 2) / ref; if (scale > 16) scale = 16;
	if (!scale) { mov_scene = -1; return; }
	if (sc != mov_scene || scale != mov_scale)
	{
		const UINT8 *p = mov + rd32(e + 8);
		if (sc != mov_scene) mov_start = screen_frame_number();
		mov_scene = sc; mov_scale = scale;
		for (i = 0; i < 0x1000; i++, p += 2)
		{
			const UINT32 c = rd16(p);
			palette_set_color(PEN + i, (c & 15) * 17 * scale / 16, ((c >> 4) & 15) * 17 * scale / 16, ((c >> 8) & 15) * 17 * scale / 16);
		}
	}
	np = rd16(e + 24); if (!np) np = 1;
	rate = rd16(e + 28); if (!rate) rate = 15000;
	k = (UINT32)((UINT64)(screen_frame_number() - mov_start) * rate / 57444);
	k = rd16(e + 26) ? (k < np - 1 ? k : np - 1) : k % np;
	row = mov + rd32(e + 12); til = mov + rd32(e + 16); fmap = mov + rd32(e + 20) + k * 187 * 2;
	x0 = cliprect->min_x > PX ? cliprect->min_x : PX; x1 = cliprect->max_x < PX + PW - 1 ? cliprect->max_x : PX + PW - 1;
	y0 = cliprect->min_y > PY ? cliprect->min_y : PY; y1 = cliprect->max_y < PY + PH - 1 ? cliprect->max_y : PY + PH - 1;
	for (y = y0; y <= y1; y++)
	{
		UINT16 *d = (UINT16 *)bitmap->line[y];
		const int ty = (y - PY) >> 4, yy = (y - PY) & 15;
		for (x = x0; x <= x1; )
		{
			const UINT32 t = rd16(fmap + (ty * 17 + ((x - PX) >> 4)) * 2);
			const UINT8 *l = til + t * 128 + yy * 8;
			const pen_t *c = &Machine->remapped_colortable[PEN + row[t] * 16];
			do { const int xx = (x - PX) & 15; d[x] = c[(xx & 1) ? l[xx >> 1] & 15 : l[xx >> 1] >> 4]; x++; } while (((x - PX) & 15) && x <= x1);
		}
	}
}

static VIDEO_UPDATE( wwfwfestp )
{
	const int a = pri_reg == 0x78 ? 0 : 2;                /* scroll pair of layer 0; layer 1 has the other */
	tilemap_set_scrollx(bg0_tilemap, 0, scroll[a]);
	tilemap_set_scrolly(bg0_tilemap, 0, scroll[a + 1]);
	tilemap_set_scrollx(bg1_tilemap, 0, scroll[2 - a]);
	tilemap_set_scrolly(bg1_tilemap, 0, scroll[3 - a]);

	if (pri_reg == 0x7b)
	{
		tilemap_draw(bitmap, cliprect, bg0_tilemap, TILEMAP_IGNORE_TRANSPARENCY, 0);
		draw_movie(bitmap, cliprect);
		tilemap_draw(bitmap, cliprect, bg1_tilemap, 0, 0);
		draw_sprites(bitmap, cliprect, 0);
	}
	if (pri_reg == 0x7c)
	{
		tilemap_draw(bitmap, cliprect, bg0_tilemap, TILEMAP_IGNORE_TRANSPARENCY, 0);
		draw_movie(bitmap, cliprect);
		draw_sprites(bitmap, cliprect, p_front ? 1 : 0);
		tilemap_draw(bitmap, cliprect, bg1_tilemap, 0, 0);
		if (p_front) draw_sprites(bitmap, cliprect, 2);
	}
	if (pri_reg == 0x78)
	{
		tilemap_draw(bitmap, cliprect, bg1_tilemap, TILEMAP_IGNORE_TRANSPARENCY, 0);
		tilemap_draw(bitmap, cliprect, bg0_tilemap, 0, 0);
		draw_movie(bitmap, cliprect);
		draw_sprites(bitmap, cliprect, 0);
	}
	if (p_wide)
	{
		struct rectangle c = *cliprect;                   /* the text layer is 256 lines tall */
		if (c.max_y > 255) c.max_y = 255;
		if (c.min_y <= c.max_y) tilemap_draw(bitmap, &c, fg0_tilemap, 0, 0);
	}
	else tilemap_draw(bitmap, cliprect, fg0_tilemap, 0, 0);
}

/* 3.1: the unlocks are written once they have changed and stood still for a second, not only when the
   game is closed (a console can be switched off, or RetroArch closed, without asking) */
static int net_guest;                                    /* online, and not the host: never writes the host's unlocks */
static UINT32 save_seen, save_done;
static int save_tick;
static void autosave(void)
{
	UINT32 h = 2166136261U;
	const UINT16 *d = generic_nvram16;
	mame_file *file;
	int i;
	if (net_guest || ++save_tick % 60) return;
	for (i = 0; i < 0x200; i++) h = (h ^ d[i]) * 16777619U;
	if (save_tick == 60) { save_seen = save_done = h; return; }
	if (h != save_seen) { save_seen = h; return; }
	if (h == save_done) return;
	save_done = h;
	file = mame_fopen(Machine->gamedrv->name, 0, FILETYPE_NVRAM, 1);
	if (!file) return;
	mame_fwrite(file, d, 0x400);
	mame_fclose(file);
}

/* a ROM made from another patch version must not point outside the tiles */
static void check_index(int ix, int tiles)
{
	UINT32 *p = (UINT32 *)memory_region(ix);
	const UINT32 n = memory_region_length(ix) / 4, max = memory_region_length(tiles) / 128;
	UINT32 i;
	for (i = 0; i < n; i++) if (p[i] >= max) p[i] = 0;
}

/* interrupt 2 every 16 lines, interrupt 3 on line 248 */
static void scanline(int line)
{
	int next;
	if (line % 16 == 0)
	{
		if (line > 0) force_partial_update(line - 1);
		cpunum_set_input_line(0, 2, ASSERT_LINE);
	}
	if (line == 248)
	{
		UINT8 f = p_work[0xe000 / 2] == 1;
		if (!f)                                          /* 3.1: a full ring (Rumble, Survivor Series) too */
		{
			int i, men = 0;
			for (i = 0; i < 9; i++) men += p_ram[(0x5b0 + i * 0x10c) / 2] >> 15;
			f = men >= 5;
		}
		force_partial_update(line - 1);
		cpunum_set_input_line(0, 3, ASSERT_LINE);
		if (f != p_fast) { p_fast = f; set_speed(); }     /* street mode and five men or more: 30 MHz, everything else 18 */
		autosave();
	}
	next = line == 240 ? 248 : line == 248 ? 256 : line + 16;
	if (next >= screen_height()) next = 0;
	timer_adjust(scan_timer, screen_time_until_pos(next, 0), next, 0);
}

static VIDEO_START( wwfwfestp )
{
	fg0_tilemap = tilemap_create(get_fg0_tile_info, tilemap_scan_rows, TILEMAP_TRANSPARENT, 8, 8, 64, 32);
	bg1_tilemap = tilemap_create(get_bg1_tile_info, tilemap_scan_rows, TILEMAP_TRANSPARENT, 16, 16, 32, 32);
	bg0_tilemap = tilemap_create(get_bg0_tile_info, tilemap_scan_rows, TILEMAP_TRANSPARENT, 16, 16, 32, 32);
	if (!fg0_tilemap || !bg0_tilemap || !bg1_tilemap) return 1;
	tilemap_set_transparent_pen(fg0_tilemap, 0);
	tilemap_set_transparent_pen(bg1_tilemap, 0);
	tilemap_set_transparent_pen(bg0_tilemap, 0);

	gfx_orig_plus = *Machine->gfx[1];
	gfx_orig_plus.colortable = &Machine->remapped_colortable[0x2000];
	gfx_orig_plus.total_colors = 256;

	scan_timer = timer_alloc(scanline);
	sndq_timer = timer_alloc(sndq_next);
	return 0;
}

/*******************************************************************************
 Online play. The host makes a code, up to three friends type it in; then every
 copy starts from the same machine state and runs a frame only with everybody's
 buttons for it. The program has the screens; it talks through words at 4C0100.
*******************************************************************************/
extern int  (*online_frame)(void);                       /* mame2003.c: called before every frame, 0 = not yet */
extern void (*online_stop)(void);
size_t state_get_dump_size(void);
bool retro_serialize(void *data, size_t size);
bool retro_unserialize_now(const void *data, size_t size);

enum { NW_CMD, NW_STATUS, NW_ERR, NW_MASK, NW_SLOT, NW_PING, NW_ONLINE, NW_HERE, NW_CODE };
enum { NET_ALONE, NET_MEET, NET_PLAY };
static int net_state, net_lost, net_sent, net_dups;
static UINT8 *net_zero;                                  /* the machine before its first frame */
static size_t net_zero_len;
static UINT8 net_own[1024];                              /* a friend's own unlocks */
static int net_guest, net_other, net_told;
static UINT32 net_ver;

static UINT32 fnv(UINT32 h, const void *p, size_t n)
{
	const UINT32 *d = (const UINT32 *)p;
	for (n /= 4; n; n--) h = (h ^ *d++) * 16777619U;
	return h;
}

static UINT32 net_version(void)                          /* same files, same rules */
{
	static const int r[] = { R_PRG, R_DAT, R_X, R_Y, R_Z, R_W, R_LOOK, R_SND, R_VOX, R_CROWD };
	UINT32 h = fnv(2166136261U, "mame2003-plus wfp online 2  ", 28);
	int i;
	if (net_ver) return net_ver;
	for (i = 0; i < (int)(sizeof(r) / sizeof(r[0])); i++) h = fnv(h, memory_region(r[i]), memory_region_length(r[i]));
	for (i = 0; i < 2; i++) { const INT32 c = (INT32)(options.cpu_clock_scale[i] * 100); h = fnv(h, &c, 4); }
	return net_ver = h ? h : 1;
}

static UINT32 net_hash(void)
{
	UINT32 h = 2166136261U;
	h = fnv(h, p_ram, 0x4000); h = fnv(h, p_work, 0x40000); h = fnv(h, bg0_ram, 0x1000); h = fnv(h, bg1_ram, 0x1000);
	h = fnv(h, fg0_ram, 0x2000); h = fnv(h, spriteram16, 0x2000); h = fnv(h, p_ext, 0x400); h = fnv(h, p_fg0, 0x1000);
	h = fnv(h, generic_nvram16, 0x400); h = fnv(h, z80_ram, 0x800);
	return h;
}

static void net_restart(const UINT8 *nv)                 /* back to the very first frame, with these unlocks */
{
	UINT8 keep[1024];
	memcpy(keep, nv, sizeof(keep));
	retro_unserialize_now(net_zero, net_zero_len);
	memcpy(generic_nvram16, keep, sizeof(keep));
	memset(p_net, 0, 0x100);
}

static void net_leave(void)                              /* also when the game is closed: before the unlocks are written */
{
	wfnet_end();
	if (net_guest) memcpy(generic_nvram16, net_own, sizeof(net_own));
	net_guest = net_on = 0;
	net_state = NET_ALONE;
}
static void net_stop(void) { net_leave(); free(net_zero); net_zero = NULL; online_frame = NULL; online_stop = NULL; }

static void net_over(int why) { net_leave(); net_restart((UINT8 *)generic_nvram16); net_lost = why; }

static int net_frame(void)
{
	wfnet_info i;
	int k;

	if (!net_zero)                                       /* first call: nothing has run yet */
	{
		net_zero_len = state_get_dump_size();
		net_zero = malloc(net_zero_len);
		if (!net_zero || !retro_serialize(net_zero, net_zero_len)) { log_cb(RETRO_LOG_ERROR, LOGPRE "online play is not available\n"); online_frame = NULL; return 1; }
		net_state = NET_ALONE; net_guest = net_on = net_lost = 0; net_ver = 0;
	}

	if (net_state == NET_ALONE)
	{
		p_net[NW_HERE] = 0x5746;
		if (net_lost) { p_net[NW_STATUS] = 9; p_net[NW_ERR] = net_lost; net_lost = 0; }
		if (p_net[NW_CMD])
		{
			const int cmd = p_net[NW_CMD];
			p_net[NW_CMD] = 0;
			if (cmd == 1 || cmd == 2)
			{
				char code[9];
				for (k = 0; k < 8; k++) code[k] = p_net[NW_CODE + k] & 0x7f;
				code[8] = 0;
				p_net[NW_ERR] = 0; p_net[NW_MASK] = 1; p_net[NW_STATUS] = 1; net_other = net_told = 0;
				if (!wfnet_room(cmd == 1, code, net_version(), generic_nvram16[0x1f8])) { p_net[NW_STATUS] = 9; p_net[NW_ERR] = cmd == 1 ? 1 : 2; }
				else for (k = 0; k < 8; k++) p_net[NW_CODE + k] = (UINT8)code[k];
			}
			else if (cmd == 3) wfnet_go();
			else { wfnet_end(); p_net[NW_STATUS] = p_net[NW_ERR] = p_net[NW_MASK] = 0; }
		}
		wfnet_poll(&i);
		if (i.open)
		{
			/* 3.1.5: say what is the matter. 4883F0 = which game the host opened, 4883F2 = whose page this player is on */
			if (i.err == 4) usrintf_showmessage_secs(8, "YOUR FRIEND HAS ANOTHER VERSION - BOTH GET THE NEWEST");
			else if (i.host && i.other > net_other) { net_other = i.other; usrintf_showmessage_secs(8, "A FRIEND HAS ANOTHER VERSION - BOTH GET THE NEWEST"); }
			else if (!i.host && i.linked && i.mode >= 0 && !net_told)
			{
				const int sn = i.mode == 0x534e;
				net_told = 1;
				if (sn != (generic_nvram16[0x1f9] == 0x534e)) usrintf_showmessage_secs(8, sn ? "YOUR FRIEND HOSTS SATURDAY NIGHT'S MAIN EVENT" : "YOUR FRIEND HOSTS MAIN EVENT HEROES");
			}
			p_net[NW_MASK] = i.mask; p_net[NW_SLOT] = i.slot; p_net[NW_PING] = i.ping; p_net[NW_ERR] = i.err;
			p_net[NW_STATUS] = i.go ? 3 : i.err ? 9 : i.linked ? 2 : 1;
			if (i.go)
			{
				wfnet_session s;
				memset(&s, 0, sizeof(s));
				s.dsw[0] = readinputport(6); s.dsw[1] = readinputport(7);
				memcpy(s.nv, generic_nvram16, sizeof(s.nv));
				memcpy(net_own, s.nv, sizeof(net_own));
				net_guest = !i.host;
				net_restart(s.nv);
				net_state = NET_MEET; net_dups = 0;
				wfnet_ready(&s);
			}
			else if (i.err) wfnet_end();
		}
		if (net_state == NET_ALONE) return 1;
	}

	if (net_state == NET_MEET)
	{
		wfnet_session s;
		k = wfnet_started(&s);
		if (k < 0 || ++net_dups > 60 * 60) { net_over(6); return 1; }
		if (!k) return 0;
		net_dsw[0] = s.dsw[0]; net_dsw[1] = s.dsw[1];
		memcpy(generic_nvram16, s.nv, sizeof(s.nv));
		memset(net_in, 0, sizeof(net_in));
		net_on = 1; net_sent = net_dups = 0; net_state = NET_PLAY;
	}

	if (!net_sent)
	{
		UINT32 f;
		memset(p_net, 0, 0x100);                         /* the same words on every copy */
		p_net[NW_HERE] = 0x5746; p_net[NW_ONLINE] = 1; p_net[NW_MASK] = wfnet_mask();
		if (wfnet_want_hash(&f))
		{
			wfnet_hash(f, net_hash());
			wfnet_poll(&i);
			if (i.bad) usrintf_showmessage_secs(3, "THE GAMES HAVE DRIFTED APART - PLEASE HOST AGAIN");
		}
		wfnet_put((~readinputport(0) & 0xbf) | ((~readinputport(4) & 1) << 8));
		net_sent = 1;
	}
	k = wfnet_get(net_in, 30);
	if (k < 0) { net_over(6); return 1; }
	if (!k)
	{
		if (++net_dups == 50) usrintf_showmessage_secs(2, "WAITING FOR THE OTHER PLAYERS");
		return 0;
	}
	net_sent = net_dups = 0;
	return 1;
}

/* save states would tear the players apart */
int wwfwfestp_together(void) { return net_state != NET_ALONE; }

static MACHINE_INIT( wwfwfestp )
{
	memset(scroll, 0, sizeof(scroll));
	p_bg = p_front = p_bg1[0] = p_bg1[1] = 0;
	p_wide = 0; apply_wide();
	look_sel[0] = look_sel[1] = w_sel = 0;
	save_tick = 0; p_fast = 0; sndq_in = sndq_out = 0; mus_playing = 0; mov_scene = -1;
	memory_set_bankptr(B_PRG, memory_region(R_PRG));
	memory_set_bankptr(B_DAT, memory_region(R_DAT));
	memory_set_bankptr(B_XLO, memory_region(R_X));
	memory_set_bankptr(B_XHI, memory_region(R_X) + 0x88000);
	memory_set_bankptr(B_Y, memory_region(R_Y));
	memory_set_bankptr(B_Z0, memory_region(R_Z));
	memory_set_bankptr(B_Z1, memory_region(R_Z) + 0x30000);
	set_look(0); set_look(1); set_w(); set_snd(); set_speed();
	timer_adjust(sndq_timer, TIME_NEVER, 0, 0);
	timer_adjust(scan_timer, screen_time_until_pos(0, 0), 0, 0);
}

static DRIVER_INIT( wwfwfestp )
{
	UINT16 *rom = (UINT16 *)memory_region(REGION_CPU1);
	const UINT16 *prg = (const UINT16 *)memory_region(R_PRG);
	const UINT32 words = memory_region_length(R_PRG) / 2;
	UINT8 *z = memory_region(REGION_CPU2);
	const UINT8 *s = memory_region(R_SND);
	int i, k, pass;

	check_index(R_BGIX, R_BG); check_index(R_SPRIX, R_SPR);
	bg_ix = (const UINT32 *)memory_region(R_BGIX); bg_n = memory_region_length(R_BGIX) / 4; bg_rom = memory_region(R_BG);
	spr_ix = (const UINT32 *)memory_region(R_SPRIX); spr_n = memory_region_length(R_SPRIX) / 4; spr_rom = memory_region(R_SPR);
	fg_rom = memory_region(R_FG);
	mov = memory_region(R_MOV);
	if (mov && memcmp(mov, "WFMV", 4)) mov = NULL;
	p_on = p_wide = 0; oki_lo = oki_hi = vox_bank = snd_bank = snd_ok = 0;
	patches = 0; patch = NULL;

	/* program patches: (u32 address, u16 length, bytes)..., 0xffffffff ends, 0xfffffffe continues elsewhere */
	for (pass = 0; pass < 2 && prg[0] == 0x5746 && prg[1] == 0x5031; pass++)
	{
		UINT32 p = 2, lim = 0x1000;
		int jumps = 0, count = 0;
		while (p + 2 <= lim)
		{
			UINT32 addr = ((UINT32)prg[p] << 16) | prg[p + 1];
			int n, always;
			if (addr == 0xffffffff) break;
			if (addr == 0xfffffffe)
			{
				UINT32 off;
				if (p + 4 > lim || ++jumps > 16) break;
				off = ((UINT32)prg[p + 2] << 16) | prg[p + 3];
				if ((off & 1) || off / 2 < 2 || off / 2 >= words) break;
				p = off / 2; lim = words;
				continue;
			}
			always = addr >> 31;
			addr &= 0xffffff;
			if (addr >= 0x80000) break;
			n = prg[p + 2]; p += 3;
			if (lim > 0x1000 && p + (n + 1) / 2 > lim) break;
			for (i = 0; i < n / 2; i++)
			{
				if (always) { if (pass) rom[(addr >> 1) + i] = prg[p + i]; continue; }
				if (pass)
				{
					patch[count].addr = addr + 2 * i;
					patch[count].on = prg[p + i];
					patch[count].off = rom[(addr >> 1) + i];
				}
				count++;
			}
			p += (n + 1) / 2;
		}
		if (!pass) { patch = auto_malloc((count + 1) * sizeof(*patch)); if (!patch) return; }
		else patches = count;
	}

	/* more music pages for the sound processor */
	{
		static const UINT8 stub[16] = {0x32, 0x07, 0xc0, 0xf5, 0xd6, 0x13, 0x30, 0x02, 0x3e, 0xff, 0x3c, 0x32, 0x00, 0xf8, 0xf1, 0xc9};
		int room = 1;
		for (i = 0; i < 16; i++) if (z[0x43 + i]) room = 0;
		if (!memcmp(s, "WFSN", 4) && s[4] >= 1 && s[4] <= 7 && room && z[0x369] == 0x32 && z[0x36a] == 0x07 && z[0x36b] == 0xc0)
		{
			snd_ok = 1;
			memcpy(z + 0x43, stub, 16);
			z[0x369] = 0xcd; z[0x36a] = 0x43; z[0x36b] = 0x00;
			for (k = 0; k < s[4]; k++) memcpy(z + 0x2524 + (0x13 - 1 + k) * 20, s + 8 + k * 20, 20);
		}
	}
	log_cb(RETRO_LOG_INFO, LOGPRE "WrestleFest Plus: %d patch words, sound pages %s, films %s\n", patches, snd_ok ? "on" : "off", mov ? "on" : "off");

	state_save_register_UINT16("plus", 0, "ext", ext_copy, 0x200);
	state_save_register_UINT16("plus", 0, "scroll", scroll, 4);
	state_save_register_UINT16("plus", 0, "bg", &p_bg, 1);
	state_save_register_UINT16("plus", 0, "wide", &p_wide, 1);
	state_save_register_UINT16("plus", 0, "front", &p_front, 1);
	state_save_register_UINT16("plus", 0, "bg1", p_bg1, 2);
	state_save_register_UINT16("plus", 0, "on", &p_on, 1);
	state_save_register_UINT16("plus", 0, "look", look_sel, 2);
	state_save_register_UINT16("plus", 0, "w", &w_sel, 1);
	state_save_register_UINT8("plus", 0, "pri", &pri_reg, 1);
	state_save_register_UINT8("plus", 0, "okilo", &oki_lo, 1);
	state_save_register_UINT8("plus", 0, "okihi", &oki_hi, 1);
	state_save_register_UINT8("plus", 0, "vox", &vox_bank, 1);
	state_save_register_UINT8("plus", 0, "snd", &snd_bank, 1);
	state_save_register_UINT8("plus", 0, "fast", &p_fast, 1);
	state_save_register_UINT8("plus", 0, "sndq", sndq, 64);
	state_save_register_UINT32("plus", 0, "sndqin", &sndq_in, 1);
	state_save_register_UINT32("plus", 0, "sndqout", &sndq_out, 1);
	state_save_register_func_postload(plus_postload);
	online_frame = net_frame; online_stop = net_stop; net_state = NET_ALONE; net_on = 0;
}

/*******************************************************************************
 Machine
*******************************************************************************/
INPUT_PORTS_START( wwfwfestp )
	PORT_START	/* Player 1 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_UP )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON1 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON2 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_START1 )

	PORT_START /* Player 2 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER2 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT | IPF_PLAYER2 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_UP | IPF_PLAYER2 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN | IPF_PLAYER2 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER2 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER2 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_START2 )

	PORT_START /* Player 3 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER3 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT | IPF_PLAYER3 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_UP | IPF_PLAYER3 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN | IPF_PLAYER3 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER3 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER3 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_START3 )

	PORT_START /* Player 4 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_JOYSTICK_RIGHT | IPF_PLAYER4 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_JOYSTICK_LEFT | IPF_PLAYER4 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_JOYSTICK_UP | IPF_PLAYER4 )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_JOYSTICK_DOWN | IPF_PLAYER4 )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_BUTTON1 | IPF_PLAYER4 )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_BUTTON2 | IPF_PLAYER4 )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_UNUSED )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_START4 )

	PORT_START /* Misc 1 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_COIN1 )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_SERVICE1 )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_UNKNOWN )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_UNKNOWN )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_UNKNOWN )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_UNKNOWN )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_UNKNOWN )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_UNKNOWN )

	PORT_START /* Misc 2 */
	PORT_BIT( 0x0001, IP_ACTIVE_LOW, IPT_UNKNOWN )
	PORT_BIT( 0x0002, IP_ACTIVE_LOW, IPT_UNKNOWN )
	PORT_BIT( 0x0004, IP_ACTIVE_LOW, IPT_VBLANK )
	PORT_BIT( 0x0008, IP_ACTIVE_LOW, IPT_UNKNOWN )
	PORT_BIT( 0x0010, IP_ACTIVE_LOW, IPT_UNKNOWN )
	PORT_BIT( 0x0020, IP_ACTIVE_LOW, IPT_UNKNOWN )
	PORT_BIT( 0x0040, IP_ACTIVE_LOW, IPT_UNKNOWN )
	PORT_BIT( 0x0080, IP_ACTIVE_LOW, IPT_UNKNOWN )

	/* Nb:  There are actually 3 dips on the board, 2 * 8, and 1 *4 */

	PORT_START /* Dips 1 */
	PORT_DIPNAME( 0x03, 0x03, DEF_STR( Coin_A ) )
	PORT_DIPSETTING(	0x00, DEF_STR( 3C_1C )  )
	PORT_DIPSETTING(	0x01, DEF_STR( 2C_1C )  )
	PORT_DIPSETTING(	0x03, DEF_STR( 1C_1C )  )
	PORT_DIPSETTING(	0x02, DEF_STR( 1C_2C )  )
	PORT_DIPNAME( 0x04, 0x04, "Buy In Price"  )
	PORT_DIPSETTING(    0x04, "1 Coin" )
	PORT_DIPSETTING(    0x00, "As start price" )
	PORT_DIPNAME( 0x08, 0x08, "Regain Power Price"  )
	PORT_DIPSETTING(    0x08, "1 Coin" )
	PORT_DIPSETTING(    0x00, "As start price" )
	PORT_DIPNAME( 0x10, 0x00, "Continue Price"  )
	PORT_DIPSETTING(    0x10, "1 Coin" )
	PORT_DIPSETTING(    0x00, "As start price" )
	PORT_DIPNAME( 0x20, 0x20, DEF_STR( Demo_Sounds ) )
	PORT_DIPSETTING(    0x00, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x20, DEF_STR( On ) )
	PORT_DIPNAME( 0x40, 0x40, DEF_STR( Flip_Screen )  )
	PORT_DIPSETTING(    0x40, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x00, DEF_STR( On ) )
	PORT_DIPNAME( 0x80, 0x80, "FBI Logo" )
	PORT_DIPSETTING(    0x00, DEF_STR( Off ) )
	PORT_DIPSETTING(    0x80, DEF_STR( On ) )

	PORT_START /* Dips 2 */
	PORT_DIPNAME( 0x03, 0x03, DEF_STR( Difficulty ) )
	PORT_DIPSETTING(    0x02, "Easy" )
	PORT_DIPSETTING(    0x03, "Normal" )
	PORT_DIPSETTING(    0x01, "Hard" )
	PORT_DIPSETTING(    0x00, "Hardest" )
	PORT_DIPNAME( 0x0c, 0x0c, "Players" )
/*	PORT_DIPSETTING(	0x00, "2" )*/
	PORT_DIPSETTING(	0x04, "2" )
	PORT_DIPSETTING(	0x08, "3" )
	PORT_DIPSETTING(	0x0c, "4" )
	PORT_DIPNAME( 0x10, 0x10, DEF_STR( Unused ) )
	PORT_DIPSETTING(	0x00, DEF_STR( Off ) )
	PORT_DIPSETTING(	0x10, DEF_STR( On ) )
	PORT_DIPNAME( 0x60, 0x60, "Clear Stage Power Up" )
	PORT_DIPSETTING(	0x00, "0" )
	PORT_DIPSETTING(	0x20, "12" )
	PORT_DIPSETTING(	0x60, "24" )
	PORT_DIPSETTING(	0x40, "32" )
	PORT_DIPNAME( 0x80, 0x80, "Championship Game" )
	PORT_DIPSETTING(	0x00, "4th" )
	PORT_DIPSETTING(	0x80, "5th" )
INPUT_PORTS_END

static struct GfxLayout tiles8x8_layout =
{
	8,8, RGN_FRAC(1,1), 4,
	{ 0, 2, 4, 6 },
	{ 1, 0, 8*8+1, 8*8+0, 16*8+1, 16*8+0, 24*8+1, 24*8+0 },
	{ 0*8, 1*8, 2*8, 3*8, 4*8, 5*8, 6*8, 7*8 },
	32*8
};
static struct GfxLayout tile_layout =
{
	16,16, 4096, 4,
	{ 8, 0, 0x40000*8+8 , 0x40000*8+0 },
	{ 0, 1, 2, 3, 4, 5, 6, 7, 32*8+0, 32*8+1, 32*8+2, 32*8+3, 32*8+4, 32*8+5, 32*8+6, 32*8+7 },
	{ 0*16, 1*16, 2*16, 3*16, 4*16, 5*16, 6*16, 7*16, 16*8, 16*9, 16*10, 16*11, 16*12, 16*13, 16*14, 16*15 },
	64*8
};
static struct GfxLayout sprite_layout =
{
	16,16, RGN_FRAC(1,4), 4,
	{ 0, 0x200000*8, 2*0x200000*8 , 3*0x200000*8 },
	{ 0, 1, 2, 3, 4, 5, 6, 7, 16*8+0, 16*8+1, 16*8+2, 16*8+3, 16*8+4, 16*8+5, 16*8+6, 16*8+7 },
	{ 0*8, 1*8, 2*8, 3*8, 4*8, 5*8, 6*8, 7*8, 8*8, 9*8, 10*8, 11*8, 12*8, 13*8, 14*8, 15*8 },
	32*8
};
static struct GfxDecodeInfo gfxdecodeinfo[] =
{
	{ REGION_GFX1, 0, &tiles8x8_layout, 0x0000, 16 },
	{ REGION_GFX2, 0, &sprite_layout,   0x0400, 16 },
	{ REGION_GFX3, 0, &tile_layout,     0x1000, 16 },
	{ REGION_GFX3, 0, &tile_layout,     0x0c00, 16 },
	{ -1 }
};

static void ymirq(int irq) { cpunum_set_input_line(1, 0, irq ? ASSERT_LINE : CLEAR_LINE); }

static struct YM2151interface ym2151_interface =
{
	1, 3579545,
	{ YM3012_VOL(33,MIXER_PAN_CENTER,33,MIXER_PAN_CENTER) },
	{ ymirq }
};
static struct OKIM6295interface okim6295_interface =
{
	3, { 8000, 8000, 8000 }, { R_OKI, R_VOX, R_CROWD }, { 66, 66, 66 }
};
static struct CustomSound_interface music_interface = { mus_start, 0, 0 };

static MACHINE_DRIVER_START( wwfwfestp )
	MDRV_CPU_ADD(M68000, 18000000)
	MDRV_CPU_PROGRAM_MAP(map, 0)

	MDRV_CPU_ADD(Z80, 3579545)
	MDRV_CPU_FLAGS(CPU_AUDIO_CPU)
	MDRV_CPU_PROGRAM_MAP(map_sound, 0)

	MDRV_MACHINE_INIT(wwfwfestp)
	MDRV_NVRAM_HANDLER(generic_0fill)

	MDRV_VIDEO_ATTRIBUTES(VIDEO_TYPE_RASTER | VIDEO_BUFFERS_SPRITERAM)
	/* 7 MHz, 448 x 272; declared 312 lines tall (same frame rate) so that the bitmap has room for
	   the wide camera. MACHINE_INIT goes back to 272 */
	MDRV_SCREEN_RAW_PARAMS(8029412, 448, 0, 384, 312, 8, 296)
	MDRV_GFXDECODE(gfxdecodeinfo)
	MDRV_PALETTE_LENGTH(0x5000)
	MDRV_VIDEO_START(wwfwfestp)
	MDRV_VIDEO_UPDATE(wwfwfestp)

	MDRV_SOUND_ATTRIBUTES(SOUND_SUPPORTS_STEREO)
	MDRV_SOUND_ADD(YM2151, ym2151_interface)
	MDRV_SOUND_ADD(OKIM6295, okim6295_interface)
	MDRV_SOUND_ADD(CUSTOM, music_interface)
MACHINE_DRIVER_END

#include "wwfwfestp_roms.h"

GAME( 2026, wwfwfestp, 0, wwfwfestp, wwfwfestp, wwfwfestp, ROT0, "Technos Japan / HeyBotcha", "WWF WrestleFest Plus" )
