/* WrestleFest Plus online play: up to four copies of the game in step over the internet.
   Only button presses travel, straight between the players. C port of wfnet/wfroom that
   came with the WrestleFest Plus v3.0 patch; same packets, no emulator code in here. */
#ifndef WFNET_H
#define WFNET_H
#include <stdint.h>
#include <stddef.h>

typedef struct { uint32_t dsw[2]; uint8_t nv[1024]; } wfnet_session;
typedef struct { int open, host, linked, go, err, mask, slot, ping, bad, mode, other; } wfnet_info;
/* mode: which game the host opened, -1 not known yet; other: friends who came with another version
   err: 1 no internet, 2 nobody has this code, 3 the routers do not let them through,
        4 another version of the game, 5 full or already running, 6 the host is gone */

int  wfnet_room(int host, char code[9], uint32_t version, uint16_t mode);  /* host: makes the code; friend: goes to it */
void wfnet_poll(wfnet_info *i);
void wfnet_go(void);                         /* the host starts with everybody who is there */
void wfnet_ready(const wfnet_session *s);    /* this copy stands at frame 0 */
int  wfnet_started(wfnet_session *s);        /* 0 not yet, 1 yes (friends get the host's session), -1 over */
int  wfnet_mask(void);                       /* who plays, known from the start on */
void wfnet_put(uint16_t local);              /* own buttons for the next frame */
int  wfnet_get(uint16_t out[4], int wait_ms);/* 1 the set for this frame, 0 not here yet, -1 over */
int  wfnet_want_hash(uint32_t *frame);       /* frames whose memory is compared */
void wfnet_hash(uint32_t frame, uint32_t h);
void wfnet_end(void);
#endif
