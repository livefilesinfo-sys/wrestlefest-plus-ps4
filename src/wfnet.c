/* see wfnet.h. One thread does everything: finding each other by code, then the game.
   The host collects everybody's buttons for a frame and sends the set back; a copy runs
   frame n only with the set for frame n.
   Tests: WFNET_BROKERS, WFNET_DNS, WFNET_STUN = host:port lists; WFNET_LAG, WFNET_JIT = ms;
   WFNET_LOSS = percent; WFNET_LOG = file; WFNET_NOLOCAL = hide the address at home;
   WFNET_CODE = the host's code */
#include "wfnet.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
typedef int slen;
typedef HANDLE thread_t;
typedef CRITICAL_SECTION mutex_t;
#define CLOSESOCK closesocket
#define LOCK(m) EnterCriticalSection(m)
#define UNLOCK(m) LeaveCriticalSection(m)
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <pthread.h>
#include <time.h>
typedef int SOCKET;
typedef socklen_t slen;
typedef pthread_t thread_t;
typedef pthread_mutex_t mutex_t;
#define INVALID_SOCKET (-1)
#define CLOSESOCK close
#define LOCK(m) pthread_mutex_lock(m)
#define UNLOCK(m) pthread_mutex_unlock(m)
#endif
#ifdef ORBIS
/* the toolchain's headers carry the Linux numbers here, the PS4 kernel wants its own.
   errno values differ too, so nothing below looks at errno */
#undef SO_ERROR
#define SO_ERROR 0x1007
#undef SO_NOSIGPIPE
#define SO_NOSIGPIPE 0x0800
int sceKernelDebugOutText(int channel, const char *text);
#endif
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif
#if defined(ORBIS)
#define SENDFLAGS 0x80                                        /* MSG_DONTWAIT; the socket option keeps SIGPIPE away */
#define RECVFLAGS 0x80
#else
#define SENDFLAGS MSG_NOSIGNAL
#define RECVFLAGS 0
#endif

typedef struct sockaddr_in addr_t;
typedef struct { uint32_t ip; uint16_t port; } cand_t;      /* network order */

#define MAGIC 0x31504657u                                     /* WFP1 */
#define RING 4096
#define HASH_EVERY 64
#define HR (RING / HASH_EVERY)
#define MAXP 4
#define DROP_MS 15000
#define MAXF 64
#define NBROK 4
enum { T_HELLO = 1, T_WELCOME, T_START, T_INPUT, T_SET, T_BYE, T_FULL, T_PUNCH };

/* ---- small things ---- */
static void sleep_ms(int ms)
{
#ifdef _WIN32
	Sleep(ms);
#else
	struct timeval t; t.tv_sec = ms / 1000; t.tv_usec = (ms % 1000) * 1000; select(0, NULL, NULL, NULL, &t);
#endif
}
static uint64_t now_us(void)
{
#ifdef _WIN32
	LARGE_INTEGER c, f; QueryPerformanceCounter(&c); QueryPerformanceFrequency(&f);
	return (uint64_t)((double)c.QuadPart * 1e6 / (double)f.QuadPart);
#else
	struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint64_t)t.tv_sec * 1000000u + t.tv_nsec / 1000;
#endif
}
static uint32_t now_ms(void) { static uint64_t t0; if (!t0) t0 = now_us(); return (uint32_t)((now_us() - t0) / 1000) + 1; }

static uint32_t ror(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }
static void sha256(const uint8_t *d, size_t n, uint8_t out[32])
{
	static const uint32_t K[64] = {
		0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
		0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
		0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
		0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2 };
	uint32_t h[8] = { 0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19 };
	const size_t total = (n + 8) / 64 * 64 + 64;
	size_t o; int i;
	for (o = 0; o < total; o += 64)
	{
		uint8_t b[64]; uint32_t w[64], v[8];
		for (i = 0; i < 64; i++) { const size_t p = o + i; b[i] = p < n ? d[p] : p == n ? 0x80 : p >= total - 8 ? (uint8_t)(((uint64_t)n * 8) >> (8 * (total - 1 - p))) : 0; }
		for (i = 0; i < 16; i++) w[i] = (uint32_t)b[4*i] << 24 | (uint32_t)b[4*i+1] << 16 | (uint32_t)b[4*i+2] << 8 | b[4*i+3];
		for (; i < 64; i++) w[i] = w[i-16] + (ror(w[i-15], 7) ^ ror(w[i-15], 18) ^ (w[i-15] >> 3)) + w[i-7] + (ror(w[i-2], 17) ^ ror(w[i-2], 19) ^ (w[i-2] >> 10));
		memcpy(v, h, sizeof v);
		for (i = 0; i < 64; i++)
		{
			const uint32_t x = v[7] + (ror(v[4], 6) ^ ror(v[4], 11) ^ ror(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + K[i] + w[i];
			const uint32_t y = (ror(v[0], 2) ^ ror(v[0], 13) ^ ror(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
			v[7] = v[6]; v[6] = v[5]; v[5] = v[4]; v[4] = v[3] + x; v[3] = v[2]; v[2] = v[1]; v[1] = v[0]; v[0] = x + y;
		}
		for (i = 0; i < 8; i++) h[i] += v[i];
	}
	for (i = 0; i < 32; i++) out[i] = (uint8_t)(h[i / 4] >> (24 - 8 * (i % 4)));
}
static void hmac(const uint8_t k[32], const void *m, size_t n, uint8_t out[32])   /* 32 byte key, n <= 256 */
{
	uint8_t a[64 + 256], b[96]; int i;
	memset(a, 0x36, 64); memset(b, 0x5c, 64);
	for (i = 0; i < 32; i++) { a[i] ^= k[i]; b[i] ^= k[i]; }
	memcpy(a + 64, m, n); sha256(a, 64 + n, b + 64); sha256(b, 96, out);
}

static uint8_t pool[32];
static void stir(void)
{
	uint8_t x[32 + 64]; uint64_t t = now_us(); void *p = &t;
	memset(x, 0, sizeof x); memcpy(x, pool, 32); memcpy(x + 32, &t, 8); memcpy(x + 40, &p, sizeof p);
#ifdef _WIN32
	{ FILETIME f; DWORD q = GetCurrentProcessId(); GetSystemTimeAsFileTime(&f); memcpy(x + 48, &f, sizeof f); memcpy(x + 56, &q, 4); }
#else
	{ struct timeval v; FILE *f; gettimeofday(&v, NULL); memcpy(x + 48, &v, sizeof v < 16 ? sizeof v : 16);
	  f = fopen("/dev/urandom", "rb"); if (f) { if (fread(x + 64, 1, 32, f)) {} fclose(f); } }
#endif
	sha256(x, sizeof x, pool);
}
static uint32_t rnd(void) { static uint32_t c; uint8_t o[32]; uint32_t r; c++; hmac(pool, &c, 4, o); memcpy(&r, o, 4); return r; }

/* ---- packets ---- */
typedef struct { int n; uint8_t b[1400]; } out_t;
static void p8(out_t *o, uint8_t v) { if (o->n < (int)sizeof o->b) o->b[o->n++] = v; }
static void p16(out_t *o, uint16_t v) { p8(o, (uint8_t)v); p8(o, (uint8_t)(v >> 8)); }
static void p32(out_t *o, uint32_t v) { p16(o, (uint16_t)v); p16(o, (uint16_t)(v >> 16)); }
typedef struct { const uint8_t *p; int n, i, bad; } in_t;
static uint8_t g8(in_t *r) { if (r->i >= r->n) { r->bad = 1; return 0; } return r->p[r->i++]; }
static uint16_t g16(in_t *r) { const uint16_t a = g8(r); return (uint16_t)(a | g8(r) << 8); }
static uint32_t g32(in_t *r) { const uint32_t a = g16(r); return a | (uint32_t)g16(r) << 16; }

typedef struct { int used, on, ready; addr_t a; uint32_t heard, rtt, samples, ack, id; } peer_t;
typedef struct { uint8_t type; uint32_t id; int n; cand_t c[8]; } note_t;
typedef struct { char host[64]; uint16_t port; uint32_t ip; uint32_t asked; } name_t;
typedef struct { name_t to; int state; SOCKET s; uint32_t t0, ping, sent; int ok, first, failed, n; uint8_t in[4096]; } broker_t;
enum { B_NAME, B_DIAL, B_TALK, B_REST };
typedef struct { uint32_t at; addr_t a; int n; uint8_t *b; } late_t;

typedef struct
{
	mutex_t m; thread_t th; volatile int quit;
	SOCKET s, dns; int host, n, slot; uint32_t token; int delay, started, over;
	peer_t p[MAXP]; addr_t haddr; uint32_t myid, myrtt, mysamples, hheard;
	uint16_t in[RING][MAXP], set[RING][MAXP];
	uint32_t got[MAXP], settop, mytop, hostack, cur, lastsend;
	uint32_t hh[HR], hf[HR], lasth, lasthf; int bad;
	uint32_t stalls, stallms, worst, hashes, waitfrom;
	wfnet_session ses; int lag, jit, loss; late_t late[256]; int nlate;
	FILE *log;
	/* the room */
	int linked, go_on, ready, err; char code[9]; uint32_t ver, born, lastknock, lastoffer, laststun, lastpunch;
	uint8_t mask, startmask; int mode, nother; uint32_t others[16];
	int keyed; uint8_t kenc[32], kmac[32]; char topic[40];
	broker_t br[NBROK]; int nbr; struct { int n; uint8_t b[128]; } box[16]; uint32_t boxn;   /* newest notes to send */
	name_t stun[2]; int nstun, ndns; addr_t dnsa[3];
	cand_t mine[1], pub[4]; int nmine, npub;
	struct { addr_t a; uint32_t until; } tg[32]; int ntg; uint8_t txid[12];
} net_t;
static net_t *N;
static const char ALPHA[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";

static void say(net_t *t, const char *f, ...)
{
	char x[300]; va_list v;
	va_start(v, f); vsnprintf(x, sizeof x, f, v); va_end(v);
	if (t->log) { fprintf(t->log, "%u %s\n", now_ms(), x); fflush(t->log); }
#ifdef ORBIS
	sceKernelDebugOutText(0, "[WFNET] "); sceKernelDebugOutText(0, x); sceKernelDebugOutText(0, "\n");
#endif
}
static addr_t mk(uint32_t ip, uint16_t port)
{
	addr_t a; memset(&a, 0, sizeof a);
#ifdef ORBIS
	a.sin_len = sizeof a;
#endif
	a.sin_family = AF_INET; a.sin_addr.s_addr = ip; a.sin_port = port; return a;
}
static int same(const addr_t *a, const addr_t *b) { return a->sin_addr.s_addr == b->sin_addr.s_addr && a->sin_port == b->sin_port; }
static void nonblock(SOCKET s)
{
#ifdef _WIN32
	u_long nb = 1; ioctlsocket(s, FIONBIO, &nb);
#else
	fcntl(s, F_SETFL, O_NONBLOCK);
#endif
#ifdef ORBIS
	{ int on = 1; setsockopt(s, SOL_SOCKET, SO_NOSIGPIPE, &on, sizeof on); setsockopt(s, SOL_SOCKET, 0x1200 /* SO_NBIO */, &on, sizeof on); }
#endif
}
static SOCKET udp(void)
{
	SOCKET s = socket(AF_INET, SOCK_DGRAM, 0); addr_t b = mk(INADDR_ANY, 0);
	if (s == INVALID_SOCKET) return s;
	if (bind(s, (struct sockaddr *)&b, sizeof b)) { CLOSESOCK(s); return INVALID_SOCKET; }
	nonblock(s);
#ifdef _WIN32
	{ BOOL off = FALSE; DWORD br; WSAIoctl(s, 0x9800000C, &off, sizeof off, NULL, 0, &br, NULL, NULL); }  /* a friend who is gone must not break the socket */
#endif
	return s;
}
static void raw(SOCKET s, const addr_t *a, const uint8_t *b, int n) { sendto(s, (const char *)b, n, SENDFLAGS, (const struct sockaddr *)a, sizeof *a); }
static void out(net_t *t, const addr_t *a, const out_t *o)
{
	if (t->loss && (int)(rnd() % 100) < t->loss) return;
	if ((t->lag || t->jit) && t->nlate < 256)
	{
		late_t *l = &t->late[t->nlate]; l->b = malloc(o->n); if (!l->b) return;
		memcpy(l->b, o->b, o->n); l->n = o->n; l->a = *a; l->at = now_ms() + t->lag + (t->jit ? rnd() % t->jit : 0); t->nlate++;
	}
	else raw(t->s, a, o->b, o->n);
}
static void head(net_t *t, out_t *o, uint8_t type) { o->n = 0; p32(o, MAGIC); p32(o, t->token); p8(o, type); }

/* ---- names: asks public name servers itself, whatever the console is set to ---- */
static uint32_t ip4(const char *s) { unsigned a, b, c, d; char x; uint8_t o[4]; uint32_t r; if (sscanf(s, "%u.%u.%u.%u%c", &a, &b, &c, &d, &x) != 4 || a > 255 || b > 255 || c > 255 || d > 255) return 0; o[0] = a; o[1] = b; o[2] = c; o[3] = d; memcpy(&r, o, 4); return r; }
static int names(const char *l, name_t *v, int max)
{
	int n = 0;
	while (l && *l && n < max)
	{
		const char *e = strchr(l, ','); size_t k = e ? (size_t)(e - l) : strlen(l); char x[80], *c;
		if (k > 79) k = 79;
		memcpy(x, l, k); x[k] = 0; c = strrchr(x, ':');
		if (c) { *c = 0; memset(&v[n], 0, sizeof v[n]); snprintf(v[n].host, sizeof v[n].host, "%.63s", x); v[n].port = htons((uint16_t)atoi(c + 1)); v[n].ip = ip4(x); n++; }
		l = e ? e + 1 : NULL;
	}
	return n;
}
static name_t *name_at(net_t *t, int i) { return i < t->nbr ? &t->br[i].to : &t->stun[i - t->nbr]; }
static void dns_tick(net_t *t, uint32_t now)
{
	int i, k; uint8_t b[600];
	for (i = 0; i < t->nbr + t->nstun; i++)
	{
		name_t *x = name_at(t, i); const char *h = x->host; out_t o;
		if (x->ip || (x->asked && now - x->asked < 1000)) continue;
		x->asked = now; o.n = 0; p8(&o, 0x57); p8(&o, (uint8_t)i); p8(&o, 1); p8(&o, 0); p8(&o, 0); p8(&o, 1); for (k = 0; k < 6; k++) p8(&o, 0);
		while (*h) { const char *e = strchr(h, '.'); const int l = e ? (int)(e - h) : (int)strlen(h); p8(&o, (uint8_t)l); for (k = 0; k < l; k++) p8(&o, (uint8_t)h[k]); h += l + (e ? 1 : 0); }
		p8(&o, 0); p8(&o, 0); p8(&o, 1); p8(&o, 0); p8(&o, 1);
		for (k = 0; k < t->ndns; k++) raw(t->dns, &t->dnsa[k], o.b, o.n);
	}
	for (;;)
	{
		addr_t a; slen l = sizeof a; int n = (int)recvfrom(t->dns, (char *)b, sizeof b, RECVFLAGS, (struct sockaddr *)&a, &l), p = 12, c; name_t *x;
		if (n <= 0) break;
		if (n < 17 || b[0] != 0x57 || b[1] >= t->nbr + t->nstun || !(b[2] & 0x80)) continue;
		for (k = 0; k < t->ndns && !same(&a, &t->dnsa[k]); k++) {}
		if (k == t->ndns) continue;
		x = name_at(t, b[1]); c = b[6] << 8 | b[7];
		while (p < n && b[p]) p += b[p] + 1;
		p += 5;
		while (c-- > 0 && p + 12 <= n && !x->ip)
		{
			int l2;
			while (p < n && b[p] && !(b[p] & 0xc0)) p += b[p] + 1;
			p += p < n && (b[p] & 0xc0) ? 2 : 1;
			if (p + 10 > n) break;
			l2 = b[p + 8] << 8 | b[p + 9];
			if (b[p] == 0 && b[p + 1] == 1 && l2 == 4 && p + 14 <= n) memcpy(&x->ip, b + p + 10, 4);
			p += 10 + l2;
		}
	}
}

/* ---- the room: public message brokers carry scrambled notes with the own address, only until the start ---- */
static void keys(net_t *t)                                       /* slow on purpose: makes guessing codes hard */
{
	uint8_t k[32], x[32]; char s[40]; int i;
	snprintf(s, sizeof s, "wrestlefest plus room %s", t->code); sha256((const uint8_t *)s, strlen(s), k);
	for (i = 0; i < 60000 && !t->quit; i++) { hmac(k, k, 32, x); memcpy(k, x, 32); }
	hmac(k, "enc", 3, t->kenc); hmac(k, "mac", 3, t->kmac);
	hmac(k, "topic", 5, x); strcpy(t->topic, "wfp1/"); for (i = 0; i < 12; i++) sprintf(t->topic + 5 + 2 * i, "%02x", x[i]);
	hmac(k, "token", 5, x); memcpy(&t->token, x, 4);
	t->keyed = 1;
}
static void crypt12(net_t *t, uint8_t *d, int n, const uint8_t *nonce)
{
	int o, i; uint8_t x[13], s[32];
	for (o = 0; o < n; o += 32) { memcpy(x, nonce, 12); x[12] = (uint8_t)(o / 32); hmac(t->kenc, x, 13, s); for (i = 0; i < 32 && o + i < n; i++) d[o + i] ^= s[i]; }
}
static void note_out(net_t *t, uint8_t type, uint32_t id)
{
	uint8_t o[128], mac[32]; int i, n = 12; uint32_t r;
	for (i = 0; i < 3; i++) { r = rnd(); memcpy(o + 4 * i, &r, 4); }
	o[n++] = type; for (i = 0; i < 4; i++) o[n++] = (uint8_t)(id >> (8 * i));
	o[n++] = (uint8_t)(t->npub + t->nmine);
	for (i = 0; i < t->npub + t->nmine; i++) { const cand_t *c = i < t->npub ? &t->pub[i] : &t->mine[i - t->npub]; memcpy(o + n, &c->ip, 4); memcpy(o + n + 4, &c->port, 2); n += 6; }
	crypt12(t, o + 12, n - 12, o); hmac(t->kmac, o, n, mac); memcpy(o + n, mac, 16); n += 16;
	i = t->boxn++ % 16; memcpy(t->box[i].b, o, n); t->box[i].n = n;
}
static int note_in(net_t *t, const uint8_t *p, int n, note_t *r)
{
	uint8_t d[200], mac[32], x = 0; int i;
	if (n < 12 + 6 + 16 || n > 200) return 0;
	hmac(t->kmac, p, n - 16, mac); for (i = 0; i < 16; i++) x |= mac[i] ^ p[n - 16 + i];
	if (x) return 0;
	n -= 28; memcpy(d, p + 12, n); crypt12(t, d, n, p);
	r->type = d[0]; r->id = d[1] | d[2] << 8 | d[3] << 16 | (uint32_t)d[4] << 24; r->n = d[5];
	if (r->n > 8 || n < 6 + 6 * r->n) return 0;
	for (i = 0; i < r->n; i++) { memcpy(&r->c[i].ip, d + 6 + 6 * i, 4); memcpy(&r->c[i].port, d + 10 + 6 * i, 2); }
	return 1;
}
static void aim(net_t *t, addr_t a, uint32_t now)
{
	int i;
	for (i = 0; i < t->ntg; i++) if (same(&t->tg[i].a, &a)) { t->tg[i].until = now + 20000; return; }
	if (t->ntg < 32) { t->tg[t->ntg].a = a; t->tg[t->ntg++].until = now + 20000; }
}
static void note_got(net_t *t, const note_t *n, uint32_t now)
{
	int i;
	if (t->host && n->type == 1 && !t->go_on)
	{
		for (i = 0; i < n->n; i++) aim(t, mk(n->c[i].ip, n->c[i].port), now);
		if (now - t->lastoffer > 300) { t->lastoffer = now; note_out(t, 2, n->id); }
	}
	if (!t->host && n->type == 2 && !t->linked)
	{
		if (!t->hheard) say(t, "the host answered");
		t->hheard = now; for (i = 0; i < n->n; i++) aim(t, mk(n->c[i].ip, n->c[i].port), now);
	}
}
/* the smallest useful part of MQTT 3.1.1 */
static int mq_put(SOCKET s, uint8_t type, const uint8_t *b, int n)
{
	uint8_t o[256]; int k = 0, l = n;
	o[k++] = type; do { uint8_t c = l & 127; l >>= 7; if (l) c |= 128; o[k++] = c; } while (l);
	if (k + n > (int)sizeof o) return 0;
	if (n) memcpy(o + k, b, n);
	return send(s, (const char *)o, k + n, SENDFLAGS) == k + n;
}
static int mq_str(uint8_t *b, const char *s) { const int n = (int)strlen(s); b[0] = 0; b[1] = (uint8_t)n; memcpy(b + 2, s, n); return n + 2; }
static void br_close(broker_t *b, uint32_t now, int polite)
{
	if (b->s != INVALID_SOCKET) { if (polite && b->ok) mq_put(b->s, 0xe0, NULL, 0); CLOSESOCK(b->s); }
	b->s = INVALID_SOCKET; if (!b->ok) b->failed = 1;
	b->ok = 0; b->state = B_REST; b->t0 = now;
}
static void br_tick(net_t *t, broker_t *b, uint32_t now)
{
	fd_set f; struct timeval z; uint8_t q[200]; int n;
	z.tv_sec = z.tv_usec = 0;
	switch (b->state)
	{
	case B_NAME:
		if (!b->to.ip) { if (now - b->t0 > 6000) br_close(b, now, 0); return; }
		b->s = socket(AF_INET, SOCK_STREAM, 0);
		if (b->s == INVALID_SOCKET) { br_close(b, now, 0); return; }
		nonblock(b->s); { addr_t a = mk(b->to.ip, b->to.port); connect(b->s, (struct sockaddr *)&a, sizeof a); }
		b->state = B_DIAL; b->t0 = now; return;
	case B_DIAL:
	{
		int e = 1; slen l = sizeof e; char id[18];
		FD_ZERO(&f); FD_SET(b->s, &f);
		if (select((int)b->s + 1, NULL, &f, NULL, &z) != 1) { if (now - b->t0 > 5000) br_close(b, now, 0); return; }
		if (getsockopt(b->s, SOL_SOCKET, SO_ERROR, (char *)&e, &l) || e) { br_close(b, now, 0); return; }
		n = mq_str(q, "MQTT"); q[n++] = 4; q[n++] = 2; q[n++] = 0; q[n++] = 60;
		id[0] = 'w'; for (e = 1; e < 17; e++) id[e] = ALPHA[rnd() & 31]; id[17] = 0; n += mq_str(q + n, id);
		if (!mq_put(b->s, 0x10, q, n)) { br_close(b, now, 0); return; }
		b->state = B_TALK; b->t0 = b->ping = now; b->n = 0; b->first = 1; return;
	}
	case B_TALK:
		for (;;)
		{
			FD_ZERO(&f); FD_SET(b->s, &f);
			if (select((int)b->s + 1, &f, NULL, NULL, &z) != 1) break;
			n = (int)recv(b->s, (char *)b->in + b->n, sizeof b->in - b->n, RECVFLAGS);
			if (n <= 0) { br_close(b, now, 0); return; }
			b->n += n;
			for (;;)
			{
				int len = 0, i = 1, sh = 0, whole = 0; const uint8_t ty = b->in[0] & 0xf0;
				while (i < b->n && i < 5) { len |= (b->in[i] & 127) << sh; sh += 7; if (!(b->in[i++] & 128)) { whole = 1; break; } }
				if (whole && len > (int)sizeof b->in - 8) { br_close(b, now, 0); return; }
				if (!whole || b->n < i + len) break;
				if (ty == 0x20 && len == 2 && !b->in[i + 1])
				{
					char x[44]; snprintf(x, sizeof x, "%s%s", t->topic, t->host ? "/h" : "/f");
					q[0] = 0; q[1] = 1; n = 2 + mq_str(q + 2, x); q[n++] = 0; mq_put(b->s, 0x82, q, n);
				}
				else if (ty == 0x90) { if (!b->ok) { b->ok = 1; b->failed = 0; say(t, "meeting point %s reached", b->to.host); } }
				else if (ty == 0x30 && len > 2) { const int l = b->in[i] << 8 | b->in[i + 1]; note_t x; if (len >= 2 + l && note_in(t, b->in + i + 2 + l, len - 2 - l, &x)) note_got(t, &x, now); }
				b->n -= i + len; memmove(b->in, b->in + i + len, b->n);
			}
		}
		if (!b->ok) { if (now - b->t0 > 8000) br_close(b, now, 0); return; }
		if (b->first) { b->first = 0; b->sent = t->boxn ? t->boxn - 1 : 0; }
		if (t->boxn - b->sent > 16) b->sent = t->boxn - 16;
		while (b->sent != t->boxn)
		{
			char x[44]; const int i = b->sent++ % 16; snprintf(x, sizeof x, "%s%s", t->topic, t->host ? "/f" : "/h");
			n = mq_str(q, x); memcpy(q + n, t->box[i].b, t->box[i].n); mq_put(b->s, 0x30, q, n + t->box[i].n);
		}
		if (now - b->ping > 25000) { b->ping = now; mq_put(b->s, 0xc0, NULL, 0); }
		return;
	default:
		if (now - b->t0 > 3000) { b->state = B_NAME; b->t0 = now; }
	}
}
static int online(net_t *t) { int i, up = 0, down = 0; for (i = 0; i < t->nbr; i++) { up += t->br[i].ok; down += t->br[i].failed; } return up ? up : down >= t->nbr ? -1 : 0; }

static void got_stun(net_t *t, const uint8_t *d, int n)
{
	int i, k;
	if (n < 20 || memcmp(d + 8, t->txid, 12)) return;
	for (i = 20; i + 4 <= n;)
	{
		const int ty = d[i] << 8 | d[i + 1], l = d[i + 2] << 8 | d[i + 3];
		if (i + 4 + l > n) break;
		if ((ty == 0x20 || ty == 1) && l >= 8 && d[i + 5] == 1)
		{
			uint8_t x[6]; cand_t a; memcpy(x, d + i + 6, 6);
			if (ty == 0x20) for (k = 0; k < 6; k++) x[k] ^= d[4 + (k < 2 ? k : k - 2)];
			memcpy(&a.port, x, 2); memcpy(&a.ip, x + 2, 4);
			for (k = 0; k < t->npub; k++) if (t->pub[k].ip == a.ip && t->pub[k].port == a.port) return;
			if (t->npub < 4) { t->pub[t->npub++] = a; say(t, "own address found (%d)%s", t->npub, t->npub > 1 ? ", the router changes it for every partner" : ""); }
			return;
		}
		i += 4 + ((l + 3) & ~3);
	}
}
static void fail(net_t *t, int e) { t->err = e; say(t, "failed: %d", e); }
static void hello(net_t *t, const addr_t *a, uint32_t now) { out_t o; head(t, &o, T_HELLO); p32(&o, t->myid); p32(&o, now); p32(&o, t->myrtt); p32(&o, t->mysamples); p32(&o, t->ver); p8(&o, (uint8_t)t->ready); out(t, a, &o); }

static void room_tick(net_t *t, uint32_t now)
{
	int i;
	dns_tick(t, now);
	if (now - t->laststun >= (t->npub ? 15000u : 400u))
	{
		uint8_t b[20] = { 0, 1, 0, 0, 0x21, 0x12, 0xa4, 0x42 }; t->laststun = now; memcpy(b + 8, t->txid, 12);
		for (i = 0; i < t->nstun; i++) if (t->stun[i].ip) { addr_t a = mk(t->stun[i].ip, t->stun[i].port); raw(t->s, &a, b, 20); }
	}
	for (i = 0; i < t->nbr; i++) br_tick(t, &t->br[i], now);
	if (t->host)
	{
		t->mask = 1;
		for (i = 1; i < MAXP; i++)
		{
			if (t->p[i].used && now - t->p[i].heard > (t->go_on ? 60000u : 8000u)) { say(t, "player %d left the room", i + 1); memset(&t->p[i], 0, sizeof t->p[i]); }
			if (t->p[i].used) t->mask |= (uint8_t)(1 << i);
		}
		if (online(t) < 0 && !t->err) fail(t, 1);
	}
	else if (!t->linked && !t->err)
	{
		if ((t->npub || now - t->born > 2500) && now - t->lastknock > 1500 && online(t) > 0) { t->lastknock = now; note_out(t, 1, t->myid); }
		if (online(t) < 0) fail(t, 1);
		else if (now - t->born > 20000 && !t->hheard) fail(t, 2);
		else if (t->hheard && now - t->born > 40000) fail(t, 3);
	}
	if (now - t->lastpunch >= 60)
	{
		t->lastpunch = now;
		for (i = 0; i < t->ntg;)
		{
			if ((int32_t)(now - t->tg[i].until) > 0) { t->tg[i] = t->tg[--t->ntg]; continue; }
			if (t->host) { out_t o; head(t, &o, T_PUNCH); out(t, &t->tg[i].a, &o); }
			else if (!t->linked) hello(t, &t->tg[i].a, now);
			i++;
		}
	}
}

/* ---- the game ---- */
static void go(net_t *t)
{
	int i; const uint32_t now = now_ms();
	t->settop = t->mytop = (uint32_t)t->delay; for (i = 0; i < MAXP; i++) { t->got[i] = (uint32_t)t->delay; t->p[i].heard = now; }
	t->started = 1; t->hheard = now; say(t, "start: %d players, me %d, delay %d frames", t->n, t->slot + 1, t->delay);
	for (i = 0; i < t->nbr; i++) { br_close(&t->br[i], now, 1); }
}
static void merge(net_t *t)                                      /* host: every frame that is complete */
{
	const uint32_t now = now_ms(); int i;
	for (i = 1; i < t->n; i++) if (t->p[i].on && now - t->p[i].heard > DROP_MS) { t->p[i].on = 0; say(t, "player %d is gone at frame %u", i + 1, t->got[i]); }
	while (t->settop - t->cur < RING / 2)
	{
		const uint32_t f = t->settop;
		for (i = 0; i < t->n; i++) if (t->got[i] <= f && (i == 0 || t->p[i].on)) return;
		for (i = 0; i < MAXP; i++) t->set[f % RING][i] = i < t->n && t->got[i] > f ? t->in[f % RING][i] : 0;
		t->settop++;
	}
}
static void check(net_t *t, int who, uint32_t f, uint32_t h)
{
	const uint32_t k = f / HASH_EVERY % HR;
	if (!f || t->hf[k] != f) return;
	t->hashes++; if (t->hh[k] != h && t->bad++ < 5) say(t, "OUT OF STEP player %d frame %u: %08x host %08x", who + 1, f, h, t->hh[k]);
}
static void startmsg(net_t *t, int k)
{
	out_t o; int i; head(t, &o, T_START); p8(&o, (uint8_t)t->n); p8(&o, (uint8_t)k); p8(&o, (uint8_t)t->delay); p8(&o, t->startmask);
	p32(&o, t->ses.dsw[0]); p32(&o, t->ses.dsw[1]); for (i = 0; i < 1024; i++) p8(&o, t->ses.nv[i]);
	out(t, &t->p[k].a, &o);
}
static void recv_one(net_t *t, const addr_t *a, const uint8_t *d, int len)
{
	in_t r; uint8_t ty; int i, k = -1; const uint32_t now = now_ms();
	r.p = d; r.n = len; r.i = r.bad = 0;
	if (g32(&r) != MAGIC || g32(&r) != t->token) return;
	ty = g8(&r);
	if (r.bad) return;
	if (t->host)
	{
		if (ty == T_HELLO)
		{
			const uint32_t id = g32(&r), ts = g32(&r), rtt = g32(&r), sm = g32(&r), v = g32(&r); const uint8_t rd = g8(&r);
			if (r.bad) return;
			for (i = 1; i < MAXP; i++) if (t->p[i].used && t->p[i].id == id) k = i;
			if (k < 0)
			{
				int why = t->started || t->go_on ? 5 : v != t->ver ? 4 : 0;
				if (!why) { for (i = 1; i < MAXP && k < 0; i++) if (!t->p[i].used) k = i; if (k < 0) why = 5; }
				if (why == 4) { for (i = 0; i < t->nother && t->others[i] != id; i++) {} if (i == t->nother && i < 16) { t->others[t->nother++] = id; say(t, "a friend with another version: %08x, here %08x", v, t->ver); } }
				if (why) { out_t o; head(t, &o, T_FULL); p8(&o, (uint8_t)why); out(t, a, &o); return; }
				memset(&t->p[k], 0, sizeof t->p[k]); t->p[k].used = t->p[k].on = 1; t->p[k].id = id; say(t, "player %d is here", k + 1);
			}
			t->p[k].a = *a; t->p[k].heard = now; t->p[k].rtt = rtt; t->p[k].samples = sm; t->p[k].ready = rd;
			if (!t->started)
			{
				uint8_t mask = 1; int c = 1, top = 0, ok = 1; uint32_t w = 0; out_t o;
				for (i = 1; i < MAXP; i++) if (t->p[i].used) { mask |= (uint8_t)(1 << i); c++; top = i; if (t->p[i].samples < 8 || !t->p[i].ready) ok = 0; if (t->p[i].rtt > w) w = t->p[i].rtt; }
				head(t, &o, T_WELCOME); p32(&o, ts); p8(&o, (uint8_t)k); p8(&o, mask); p8(&o, (uint8_t)t->go_on); p16(&o, (uint16_t)t->mode); out(t, a, &o);
				if (ok && t->go_on && t->ready && c > 1) { t->n = top + 1; t->startmask = mask; t->delay = (int)(w * 10 / 174) + 3; if (t->delay > 14) t->delay = 14; go(t); }
			}
			if (t->started) startmsg(t, k);
			return;
		}
		if (!t->started) return;
		{
			const uint8_t sl = g8(&r); const uint32_t id = g32(&r); uint32_t ack, f1, h1, f0; int c;
			if (r.bad || sl < 1 || sl >= t->n || t->p[sl].id != id) return;
			k = sl;
			if (ty == T_BYE) { if (t->p[k].on) { t->p[k].on = 0; say(t, "player %d left at frame %u", k + 1, t->got[k]); merge(t); } return; }
			if (ty != T_INPUT || !t->p[k].on) return;
			t->p[k].a = *a; t->p[k].heard = now;
			ack = g32(&r); f1 = g32(&r); h1 = g32(&r); f0 = g32(&r); c = g8(&r); if (r.bad) return;
			for (i = 0; i < c; i++) { const uint16_t v = g16(&r); if (r.bad) return; if (f0 + i == t->got[k] && t->got[k] - t->cur < RING / 2) { t->in[t->got[k] % RING][k] = v; t->got[k]++; } }
			if ((int32_t)(ack - t->p[k].ack) > 0 && ack <= t->settop) t->p[k].ack = ack;
			check(t, k, f1, h1); merge(t);
		}
		return;
	}
	/* a friend */
	if (!t->linked)
	{
		if (ty == T_PUNCH) { aim(t, *a, now); hello(t, a, now); return; }
		if (ty == T_FULL) { const int w = g8(&r); if (!t->err) fail(t, w); return; }
		if (ty != T_WELCOME) return;
		t->haddr = *a; t->linked = 1; t->err = 0; t->ntg = 0; say(t, "connected to the host");
	}
	if (!same(a, &t->haddr)) return;
	t->hheard = now;
	if (ty == T_FULL && !t->started) { say(t, "the game is full or already running"); t->over = 1; }
	else if (ty == T_WELCOME && !t->started)
	{
		const uint32_t q = now - g32(&r); const int s = g8(&r); const uint8_t mask = g8(&r), g = g8(&r);
		if (r.bad || s < 1 || s >= MAXP) return;
		{ const uint16_t md = g16(&r); if (!r.bad) t->mode = md; }
		if (g && !t->go_on) { t->go_on = 1; say(t, "the host starts the game"); }
		t->mask = mask; t->slot = s; t->myrtt = t->mysamples ? (q > t->myrtt ? q : (t->myrtt * 7 + q) / 8) : q; t->mysamples++;
	}
	else if (ty == T_START && !t->started && t->ready)
	{
		wfnet_session x; const int n = g8(&r), s = g8(&r), dl = g8(&r); const uint8_t sm = g8(&r);
		x.dsw[0] = g32(&r); x.dsw[1] = g32(&r); for (i = 0; i < 1024; i++) x.nv[i] = g8(&r);
		if (r.bad || n < 2 || n > MAXP || s < 1 || s >= n || dl < 1 || dl > 60) return;
		t->n = n; t->slot = s; t->delay = dl; t->startmask = sm; t->ses = x; go(t);
	}
	else if (ty == T_SET && t->started)
	{
		const uint32_t ack = g32(&r), f0 = g32(&r); const int c = g8(&r); int j;
		if (r.bad) return;
		if ((int32_t)(ack - t->hostack) > 0 && ack <= t->mytop) t->hostack = ack;
		for (i = 0; i < c; i++)
		{
			uint16_t v[MAXP] = { 0, 0, 0, 0 }; for (j = 0; j < t->n; j++) v[j] = g16(&r);
			if (r.bad) break;
			if (f0 + i == t->settop && t->settop - t->cur < RING / 2) { memcpy(t->set[t->settop % RING], v, sizeof v); t->settop++; }
		}
	}
	else if (ty == T_BYE && !t->over) { say(t, "the host closed the game"); t->over = 1; }
}
static void push(net_t *t)                                       /* what the others still miss */
{
	int i, j, k, c; out_t o; t->lastsend = now_ms();
	if (t->host)
	{
		for (k = 1; k < t->n; k++) if (t->p[k].on)
		{
			uint32_t f0; if (t->p[k].ack < (uint32_t)t->delay) t->p[k].ack = t->delay;
			f0 = t->p[k].ack; c = (int)(t->settop - f0); if (c > MAXF) c = MAXF;
			head(t, &o, T_SET); p32(&o, t->got[k]); p32(&o, f0); p8(&o, (uint8_t)c);
			for (i = 0; i < c; i++) for (j = 0; j < t->n; j++) p16(&o, t->set[(f0 + i) % RING][j]);
			out(t, &t->p[k].a, &o);
		}
	}
	else
	{
		if (t->hostack < (uint32_t)t->delay) t->hostack = t->delay;
		c = (int)(t->mytop - t->hostack); if (c > MAXF) c = MAXF;
		head(t, &o, T_INPUT); p8(&o, (uint8_t)t->slot); p32(&o, t->myid); p32(&o, t->settop); p32(&o, t->lasthf); p32(&o, t->lasth); p32(&o, t->hostack); p8(&o, (uint8_t)c);
		for (i = 0; i < c; i++) p16(&o, t->in[(t->hostack + i) % RING][t->slot]);
		out(t, &t->haddr, &o);
	}
}
static void run(net_t *t)
{
	uint8_t b[2048]; uint32_t last = 0; int i;
	keys(t);
	LOCK(&t->m); t->born = now_ms(); for (i = 0; i < t->nbr; i++) t->br[i].t0 = t->born; UNLOCK(&t->m);
	while (!t->quit)
	{
		fd_set f; struct timeval tv; uint32_t now;
		FD_ZERO(&f); FD_SET(t->s, &f); tv.tv_sec = 0; tv.tv_usec = 2000;
		if (select((int)t->s + 1, &f, NULL, NULL, &tv) < 0) sleep_ms(2);
		LOCK(&t->m);
		for (i = 0; i < 200; i++)
		{
			addr_t a; slen l = sizeof a; const int r = (int)recvfrom(t->s, (char *)b, sizeof b, RECVFLAGS, (struct sockaddr *)&a, &l);
			if (r <= 0) break;
			if (r >= 20 && b[0] == 1 && b[1] == 1 && b[4] == 0x21 && b[5] == 0x12) got_stun(t, b, r); else recv_one(t, &a, b, r);
		}
		now = now_ms();
		for (i = 0; i < t->nlate;) if ((int32_t)(now - t->late[i].at) >= 0) { raw(t->s, &t->late[i].a, t->late[i].b, t->late[i].n); free(t->late[i].b); t->nlate--; memmove(&t->late[i], &t->late[i + 1], (t->nlate - i) * sizeof t->late[0]); } else i++;
		if (!t->started)
		{
			room_tick(t, now);
			if (!t->host && t->linked && now - last >= 60) { last = now; hello(t, &t->haddr, now); }
			if (!t->host && t->linked && !t->over && now - t->hheard > 10000) { t->over = 1; t->err = 6; say(t, "the host is gone"); }
		}
		else
		{
			if (t->host) merge(t);
			if (now - t->lastsend >= 12) push(t);
			if (!t->host && !t->over && now - t->hheard > DROP_MS) { t->over = 1; say(t, "the host is gone"); }
		}
		UNLOCK(&t->m);
	}
}
#ifdef _WIN32
static DWORD WINAPI entry(LPVOID x) { run((net_t *)x); return 0; }
#else
static void *entry(void *x) { run((net_t *)x); return NULL; }
#endif

static int envi(const char *n) { const char *e = getenv(n); return e ? atoi(e) : 0; }

int wfnet_room(int host, char code[9], uint32_t version, uint16_t mode)
{
	net_t *t; const char *e; name_t d[3]; int i; SOCKET q; addr_t me; slen l;
	wfnet_end(); stir();
#ifdef _WIN32
	{ WSADATA w; WSAStartup(MAKEWORD(2, 2), &w); }
#endif
	if (host) { for (i = 0; i < 8; i++) code[i] = ALPHA[rnd() & 31]; code[8] = 0; if ((e = getenv("WFNET_CODE")) && strlen(e) == 8) memcpy(code, e, 8); }
	else for (i = 0; i < 8; i++) { if (code[i] >= 'a' && code[i] <= 'z') code[i] -= 32; if (!code[i] || !strchr(ALPHA, code[i])) return 0; }
	t = calloc(1, sizeof *t); if (!t) return 0;
	memcpy(t->code, code, 8); t->host = host; t->linked = host; t->ver = version; t->mode = host ? mode : -1; t->delay = 3; t->n = 1; t->mask = t->startmask = 1; t->myid = rnd();
	for (i = 0; i < 12; i++) t->txid[i] = (uint8_t)rnd();
	t->lag = envi("WFNET_LAG"); t->jit = envi("WFNET_JIT"); t->loss = envi("WFNET_LOSS"); if ((e = getenv("WFNET_LOG"))) t->log = fopen(e, "w");
	{
		name_t bn[NBROK]; e = getenv("WFNET_BROKERS"); t->nbr = names(e ? e : "broker.hivemq.com:1883,broker.emqx.io:1883,test.mosquitto.org:1883", bn, NBROK);
		for (i = 0; i < t->nbr; i++) { t->br[i].to = bn[i]; t->br[i].s = INVALID_SOCKET; }
	}
	e = getenv("WFNET_STUN"); t->nstun = names(e ? e : "stun.l.google.com:19302,stun.cloudflare.com:3478", t->stun, 2);
	e = getenv("WFNET_DNS"); t->ndns = names(e ? e : "1.1.1.1:53,8.8.8.8:53,9.9.9.9:53", d, 3); for (i = 0; i < t->ndns; i++) t->dnsa[i] = mk(d[i].ip, d[i].port);
	t->s = udp(); t->dns = udp();
	if (t->s == INVALID_SOCKET || t->dns == INVALID_SOCKET) { say(t, "no socket"); if (t->s != INVALID_SOCKET) CLOSESOCK(t->s); if (t->dns != INVALID_SOCKET) CLOSESOCK(t->dns); if (t->log) fclose(t->log); free(t); return 0; }
	if (host) t->p[0].used = t->p[0].on = 1;
	l = sizeof me; if (!getsockname(t->s, (struct sockaddr *)&me, &l))     /* the address at home (nothing is sent) */
	{
		const uint16_t port = me.sin_port; addr_t away = mk(htonl(0x08080808), htons(53));
		q = socket(AF_INET, SOCK_DGRAM, 0);
		if (q != INVALID_SOCKET)
		{
			if (!connect(q, (struct sockaddr *)&away, sizeof away) && (l = sizeof me, !getsockname(q, (struct sockaddr *)&me, &l)) && !getenv("WFNET_NOLOCAL")) { t->mine[0].ip = me.sin_addr.s_addr; t->mine[0].port = port; t->nmine = 1; }
			CLOSESOCK(q);
		}
	}
	say(t, host ? "room opened" : "looking for the room");
#ifdef _WIN32
	InitializeCriticalSection(&t->m); t->th = CreateThread(NULL, 0, entry, t, 0, NULL); i = t->th == NULL;
#else
	pthread_mutex_init(&t->m, NULL); i = pthread_create(&t->th, NULL, entry, t);
#endif
	if (i) { CLOSESOCK(t->s); CLOSESOCK(t->dns); if (t->log) fclose(t->log); free(t); return 0; }
	N = t; return 1;
}
void wfnet_poll(wfnet_info *i)
{
	net_t *t = N; memset(i, 0, sizeof *i); i->mode = -1; if (!t) return;
	LOCK(&t->m); i->open = 1; i->host = t->host; i->linked = t->linked && !t->over && (!t->host || online(t) > 0); i->go = t->go_on; i->err = t->err; i->mask = t->mask; i->slot = t->slot; i->ping = (int)t->myrtt; i->bad = t->bad; i->mode = t->mode; i->other = t->nother; UNLOCK(&t->m);
}
void wfnet_go(void) { net_t *t = N; if (!t) return; LOCK(&t->m); if (t->host && t->mask > 1 && !t->go_on) { t->go_on = 1; say(t, "go"); } UNLOCK(&t->m); }
void wfnet_ready(const wfnet_session *s) { net_t *t = N; if (!t) return; LOCK(&t->m); t->ses = *s; t->ready = 1; UNLOCK(&t->m); }
int wfnet_started(wfnet_session *s) { net_t *t = N; int r; if (!t) return -1; LOCK(&t->m); r = t->over ? -1 : t->started; if (r > 0) *s = t->ses; UNLOCK(&t->m); return r; }
int wfnet_mask(void) { return N ? N->startmask : 1; }
void wfnet_put(uint16_t local)
{
	net_t *t = N; if (!t) return;
	LOCK(&t->m); t->in[t->mytop % RING][t->slot] = local; t->mytop++; if (t->host) { t->got[0] = t->mytop; merge(t); } push(t); t->waitfrom = 0; UNLOCK(&t->m);
}
int wfnet_get(uint16_t o[4], int wait_ms)
{
	net_t *t = N; const uint32_t t0 = now_ms(); int r = 0, i; if (!t) return -1;
	for (;;)
	{
		LOCK(&t->m);
		if (t->settop > t->cur)
		{
			if (t->waitfrom) { const uint32_t d = now_ms() - t->waitfrom; if (d > 2) t->stalls++; t->stallms += d; if (d > t->worst) t->worst = d; t->waitfrom = 0; }
			for (i = 0; i < 4; i++) o[i] = i < t->n ? t->set[t->cur % RING][i] : 0;
			t->cur++; r = 1;
			if (t->cur % 1800 == 0) { say(t, "frame %u: waits %u, %u ms in all, longest %u ms, compared %u, out of step %d", t->cur, t->stalls, t->stallms, t->worst, t->hashes, t->bad); t->worst = 0; }
		}
		else if (t->over) r = -1;
		else if (!t->waitfrom) t->waitfrom = now_ms();
		UNLOCK(&t->m);
		if (r || now_ms() - t0 >= (uint32_t)wait_ms) return r;
		sleep_ms(1);
	}
}
int wfnet_want_hash(uint32_t *f) { net_t *t = N; if (!t) return 0; *f = t->cur; return *f && *f % HASH_EVERY == 0; }
void wfnet_hash(uint32_t f, uint32_t h) { net_t *t = N; if (!t) return; LOCK(&t->m); if (t->host) { t->hh[f / HASH_EVERY % HR] = h; t->hf[f / HASH_EVERY % HR] = f; } else { t->lasth = h; t->lasthf = f; } UNLOCK(&t->m); }
void wfnet_end(void)
{
	net_t *t = N; int i, k; if (!t) return;
	LOCK(&t->m);
	say(t, "end at frame %u: waits %u, compared %u, out of step %d", t->cur, t->stalls, t->hashes, t->bad);
	if (t->started) for (i = 0; i < 4; i++)
	{
		out_t o; head(t, &o, T_BYE); p8(&o, (uint8_t)t->slot); p32(&o, t->myid);
		if (t->host) { for (k = 1; k < t->n; k++) if (t->p[k].on) raw(t->s, &t->p[k].a, o.b, o.n); } else raw(t->s, &t->haddr, o.b, o.n);
	}
	for (i = 0; i < t->nbr; i++) br_close(&t->br[i], now_ms(), 1);
	t->quit = 1; UNLOCK(&t->m);
#ifdef _WIN32
	WaitForSingleObject(t->th, INFINITE); CloseHandle(t->th); DeleteCriticalSection(&t->m);
#else
	pthread_join(t->th, NULL); pthread_mutex_destroy(&t->m);
#endif
	for (i = 0; i < t->nlate; i++) free(t->late[i].b);
	CLOSESOCK(t->s); CLOSESOCK(t->dns); if (t->log) fclose(t->log);
	N = NULL; free(t);
}
