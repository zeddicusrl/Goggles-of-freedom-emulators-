/* The pretend Bluetooth chip of the Goggles 3 and three pretend controllers near it.
 *
 * It sits behind /dev/ttyBT0 and talks H4 HCI, so everything above it is real: the kernel's Bluetooth, its pairing and encryption set-up, BlueZ's
 * tools, and the mod. The controllers are Bluetooth LE ones with HID over GATT. They want "Just Works" pairing before they give anything away.
 * After skermiebro's notes from real Goggles 3 (docs/BLUETOOTH.md in tinkerglass-mod-btcontroller-POC) and the Bluetooth Core and HOGP documents.
 * Nothing is sent by radio. SPDX: MIT */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#include "pad.h"
typedef uint8_t u8; typedef uint16_t u16;
static pad_t *P; static int M = -1;                         /* our end of the serial line */
static long long ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000LL + t.tv_nsec / 1000000; }

/* ---- AES-128, one block, for pairing ---- */
static u8 SB[256];
static u8 xt(u8 x) { return (u8)(x << 1 ^ (x >> 7) * 0x1b); }
static void aes_init(void) { u8 p = 1, q = 1; do { p = (u8)(p ^ xt(p)); q ^= q << 1; q ^= q << 2; q ^= q << 4; if (q & 0x80) q ^= 9; SB[p] = (u8)(q ^ (q << 1 | q >> 7) ^ (q << 2 | q >> 6) ^ (q << 3 | q >> 5) ^ (q << 4 | q >> 4) ^ 0x63); } while (p != 1); SB[0] = 0x63; }
static void aes(const u8 *k, const u8 *in, u8 *out) {
    u8 w[176], s[16], t[16], rc = 1; memcpy(w, k, 16);
    for (int i = 16; i < 176; i += 4) { u8 a[4]; memcpy(a, w + i - 4, 4); if (!(i % 16)) { u8 z = a[0]; a[0] = SB[a[1]] ^ rc; a[1] = SB[a[2]]; a[2] = SB[a[3]]; a[3] = SB[z]; rc = xt(rc); } for (int j = 0; j < 4; j++) w[i + j] = w[i + j - 16] ^ a[j]; }
    for (int i = 0; i < 16; i++) s[i] = in[i] ^ w[i];
    for (int r = 1; r <= 10; r++) {
        for (int i = 0; i < 16; i++) t[i] = SB[s[(i + 4 * (i % 4)) % 16]];
        for (int c = 0; c < 16 && r < 10; c += 4) { u8 a = t[c] ^ t[c + 1] ^ t[c + 2] ^ t[c + 3], f = t[c]; for (int j = 0; j < 4; j++) { u8 n = j < 3 ? t[c + j + 1] : f; s[c + j] = t[c + j] ^ a ^ xt(t[c + j] ^ n); } }
        if (r == 10) memcpy(s, t, 16);
        for (int i = 0; i < 16; i++) s[i] ^= w[r * 16 + i];
    }
    memcpy(out, s, 16);
}
/* Bluetooth sends these numbers lowest byte first */
static void e(const u8 *k, const u8 *in, u8 *out) { u8 a[16], b[16], c[16]; for (int i = 0; i < 16; i++) { a[i] = k[15 - i]; b[i] = in[15 - i]; } aes(a, b, c); for (int i = 0; i < 16; i++) out[i] = c[15 - i]; }
static void rnd(u8 *p, size_t n) { int f = open("/dev/urandom", O_RDONLY | O_CLOEXEC); (void)!read(f, p, n); close(f); }

/* ---- the controllers ---- */
static const u8 map_elrs[] = { 5,1, 9,4, 0xa1,1, 5,9, 0x19,1, 0x29,8, 0x15,0, 0x25,1, 0x75,1, 0x95,8, 0x81,2, 5,1, 9,0x30, 9,0x31, 9,0x32, 9,0x33, 9,0x34, 9,0x35, 9,0x36, 9,0x37, 0x15,0, 0x26,0xff,0x7f, 0x75,16, 0x95,8, 0x81,2, 0xc0 };
/* the layout of an Xbox controller over Bluetooth LE, with a report ID: sticks, triggers, hat, 15 buttons, share. Written after public descriptions, not copied from a real one */
static const u8 map_xbox[] = { 5,1, 9,5, 0xa1,1, 0x85,1,
    9,1, 0xa1,0, 9,0x30, 9,0x31, 0x15,0, 0x27,0xff,0xff,0,0, 0x95,2, 0x75,16, 0x81,2, 0xc0,
    9,1, 0xa1,0, 9,0x32, 9,0x35, 0x15,0, 0x27,0xff,0xff,0,0, 0x95,2, 0x75,16, 0x81,2, 0xc0,
    5,2, 9,0xc5, 0x15,0, 0x26,0xff,3, 0x95,1, 0x75,10, 0x81,2, 0x15,0, 0x25,0, 0x75,6, 0x95,1, 0x81,3,
    5,2, 9,0xc4, 0x15,0, 0x26,0xff,3, 0x95,1, 0x75,10, 0x81,2, 0x15,0, 0x25,0, 0x75,6, 0x95,1, 0x81,3,
    5,1, 9,0x39, 0x15,1, 0x25,8, 0x35,0, 0x46,0x3b,1, 0x66,0x14,0, 0x75,4, 0x95,1, 0x81,0x42, 0x75,4, 0x95,1, 0x15,0, 0x25,0, 0x35,0, 0x45,0, 0x65,0, 0x81,3,
    5,9, 0x19,1, 0x29,15, 0x15,0, 0x25,1, 0x75,1, 0x95,15, 0x81,2, 0x15,0, 0x25,0, 0x75,1, 0x95,1, 0x81,3,
    5,12, 0x0a,0xb2,0, 0x15,0, 0x25,1, 0x95,1, 0x75,1, 0x81,2, 0x15,0, 0x25,0, 0x75,7, 0x95,1, 0x81,3, 0xc0 };
/* a plain gamepad: report ID 3, signed 8-bit sticks, a hat that is 0..7 with 8 for none, 16 buttons */
static const u8 map_plain[] = { 5,1, 9,5, 0xa1,1, 0x85,3, 9,0x30, 9,0x31, 9,0x32, 9,0x35, 0x15,0x81, 0x25,0x7f, 0x75,8, 0x95,4, 0x81,2,
    9,0x39, 0x15,0, 0x25,7, 0x75,4, 0x95,1, 0x81,0x42, 0x75,4, 0x95,1, 0x81,3, 5,9, 0x19,1, 0x29,16, 0x15,0, 0x25,1, 0x75,1, 0x95,16, 0x81,2, 0xc0 };
static int rep_elrs(u8 *o) {
    const int v[8] = { P->ax[RX] >> 1, 32767 - (P->ax[RY] >> 1), 32767 - (P->ax[LY] >> 1), P->ax[LX] >> 1, P->buttons >> B_LB & 1 ? 32767 : 0, P->buttons >> B_RB & 1 ? 32767 : 0, P->ax[LT] >> 1, P->ax[RT] >> 1 };
    o[0] = (u8)P->buttons; for (int i = 0; i < 8; i++) { o[1 + 2 * i] = (u8)v[i]; o[2 + 2 * i] = (u8)(v[i] >> 8); } return 17;
}
static int rep_xbox(u8 *o) {
    static const u8 bit[BN] = { [B_A] = 0, [B_B] = 1, [B_X] = 3, [B_Y] = 4, [B_LB] = 6, [B_RB] = 7, [B_VIEW] = 10, [B_MENU] = 11, [B_GUIDE] = 12, [B_LS] = 13, [B_RS] = 14 }; unsigned b = 0;
    for (int i = 0; i < 4; i++) { o[2 * i] = (u8)P->ax[i]; o[2 * i + 1] = (u8)(P->ax[i] >> 8); }
    for (int i = 0; i < 2; i++) { int t = P->ax[LT + i] >> 6; o[8 + 2 * i] = (u8)t; o[9 + 2 * i] = (u8)(t >> 8); }
    for (int i = 0; i < B_SHARE; i++) if (P->buttons >> i & 1) b |= 1u << bit[i];
    o[12] = (u8)P->hat; o[13] = (u8)b; o[14] = (u8)(b >> 8); o[15] = P->buttons >> B_SHARE & 1; return 16;
}
static int rep_plain(u8 *o) { for (int i = 0; i < 4; i++) { int v = (P->ax[i] >> 8) - 128; o[i] = (u8)(v < -127 ? -127 : v); } o[4] = P->hat ? (u8)(P->hat - 1) : 8; o[5] = (u8)P->buttons; o[6] = (u8)(P->buttons >> 8); return 7; }
static const struct pers { const char *name; u8 addr[6], random; const u8 *map; int nmap, id, first, (*rep)(u8 *); } C[] = {          /* addresses: lowest byte first; the made-up maker number 02:G3 can't belong to a real device */
    { "ELRS Joystick", { 0x01, 0, 0, 0x33, 0x47, 0x02 }, 0, map_elrs, sizeof map_elrs, 0, 30, rep_elrs },                 /* its report is handle 39 (0x27), as on the radio that skermiebro tested */
    { "Xbox Wireless Controller", { 0x02, 0, 0, 0x33, 0x47, 0x02 }, 0, map_xbox, sizeof map_xbox, 1, 17, rep_xbox },
    { "BLE Gamepad", { 0x03, 0, 0, 0x33, 0x47, 0xc2 }, 1, map_plain, sizeof map_plain, 3, 17, rep_plain } };       /* a "random" address, as many cheap ones have */
#define NC 3
typedef struct { u16 h, uuid; u8 need, n; u8 v[24]; } attr;        /* need: only after pairing */
static attr A[48]; static int na; static u16 h_report, h_map;
static void at(int h, int uuid, int need, const void *v, int n) { attr *a = &A[na++]; a->h = (u16)h; a->uuid = (u16)uuid; a->need = (u8)need; a->n = (u8)n; if (n) memcpy(a->v, v, (size_t)n); }
static void service(int h, int uuid) { u8 v[2] = { (u8)uuid, (u8)(uuid >> 8) }; at(h, 0x2800, 0, v, 2); }
static int chr(int h, int props, int uuid, int need, const void *v, int n) { u8 d[5] = { (u8)props, (u8)(h + 1), (u8)((h + 1) >> 8), (u8)uuid, (u8)(uuid >> 8) }; at(h, 0x2803, 0, d, 5); at(h + 1, uuid, need, v, n); return h + 2; }
static void table(const struct pers *c) {
    static const u8 zero[2], look[] = { 0xc4, 3 }, pnp[] = { 2, 0, 0, 0, 0, 0, 1 }, batt = 87, info[] = { 0x11, 1, 0, 3 }, proto = 1; na = 0; int h = 1;
    service(h++, 0x1800); h = chr(h, 2, 0x2a00, 0, c->name, (int)strlen(c->name)); h = chr(h, 2, 0x2a01, 0, look, 2);
    service(h++, 0x1801); h = chr(h, 0x20, 0x2a05, 0, NULL, 0); at(h++, 0x2902, 0, zero, 2);
    service(h++, 0x180a); h = chr(h, 2, 0x2a50, 0, pnp, 7);
    service(h++, 0x180f); h = chr(h, 0x12, 0x2a19, 0, &batt, 1); at(h++, 0x2902, 0, zero, 2);
    h = c->first; service(h++, 0x1812); h = chr(h, 2, 0x2a4a, 1, info, 4); h_map = (u16)(h + 1); h = chr(h, 2, 0x2a4b, 1, NULL, 0); h = chr(h, 4, 0x2a4c, 1, zero, 1);
    h = chr(h, 6, 0x2a4e, 1, &proto, 1) ; h_report = (u16)(h + 1); h = chr(h, 0x12, 0x2a4d, 1, NULL, 0); at(h++, 0x2902, 1, zero, 2); { u8 r[2] = { (u8)c->id, 1 }; at(h++, 0x2908, 1, r, 2); }
}

/* ---- the chip ---- */
static struct { int scan, active, filter, dup, policy; long long next; unsigned seen; } S;
static struct { int on, type, own; u8 addr[6]; int list; long long at; } W;      /* a connection that the goggles are waiting for */
static struct { u8 type, addr[6]; } L[8]; static int nl;                          /* the accept list */
static u8 own_random[6]; static const u8 BD[6] = { 0x00, 0xee, 0xff, 0x33, 0x47, 0x02 };
static struct { int on, h, enc, mtu; const struct pers *c; u8 ia[6], iat, preq[7], pres[7], mconf[16], mrnd[16], srnd[16], stk[16]; int have_stk, give; u8 rx[600]; int nrx, want; long long next, credit; unsigned long sent; } K;
static struct { int on; u8 ltk[16], rand[8], ediv[2]; } Bond[NC];
static int handles = 0x40;
/* everything that goes through the line, in hex, if /dev/g3/pad/trace is there (g3pad trace) */
static void trace(const char *who, const u8 *b, int n) { static int f = -2; if (f == -2) f = open(PAD_DIR "/trace", O_WRONLY | O_APPEND | O_CLOEXEC); if (f < 0) return; char t[1800]; int l = snprintf(t, sizeof t, "%lld.%03lld %s", ms() / 1000, ms() % 1000, who); for (int i = 0; i < n && l < 1790; i++) l += snprintf(t + l, sizeof t - (size_t)l, " %02x", b[i]); t[l++] = '\n'; (void)!write(f, t, (size_t)l); }
static void raw(const u8 *b, int n) { trace("chip   ", b, n); while (n > 0) { ssize_t r = write(M, b, (size_t)n); if (r < 0) { if (errno == EAGAIN) { struct pollfd p = { M, POLLOUT, 0 }; if (poll(&p, 1, 200) > 0) continue; } if (errno == EINTR) continue; return; } b += r; n -= (int)r; } }
static void event(int code, const u8 *p, int n) { u8 b[260] = { 4, (u8)code, (u8)n }; memcpy(b + 3, p, (size_t)n); raw(b, n + 3); }
static void done(int op, const u8 *p, int n) { u8 b[256] = { 1, (u8)op, (u8)(op >> 8) }; memcpy(b + 3, p, (size_t)n); event(0x0e, b, n + 3); }
static void ok(int op) { u8 z = 0; done(op, &z, 1); }
static void fail(int op, int why) { u8 z = (u8)why; done(op, &z, 1); }
static void status(int op, int st) { u8 b[4] = { (u8)st, 1, (u8)op, (u8)(op >> 8) }; event(0x0f, b, 4); }
static void l2(int cid, const u8 *p, int n) { u8 b[600] = { 2, (u8)K.h, (u8)(K.h >> 8 | 0x20), (u8)(n + 4), (u8)((n + 4) >> 8), (u8)n, (u8)(n >> 8), (u8)cid, 0 }; if (!K.on || n > 500) return; memcpy(b + 9, p, (size_t)n); raw(b, n + 9); }
static void gone(int why) { if (!K.on) return; u8 b[4] = { 0, (u8)K.h, (u8)(K.h >> 8), (u8)why }; pad_say("Bluetooth: \"%s\" disconnected after %lu reports", K.c->name, K.sent); K.on = 0; event(0x05, b, 4); }
static void le_connected(int st, const struct pers *c) {
    u8 b[19] = { 1, (u8)st }; if (!st) { memset(&K, 0, sizeof K); K.on = 1; K.h = handles++; if (handles > 0xe00) handles = 0x40; K.c = c; K.mtu = 23; K.iat = (u8)(W.own & 1); memcpy(K.ia, K.iat ? own_random : BD, 6); table(c);
        b[2] = (u8)K.h; b[3] = (u8)(K.h >> 8); b[5] = c->random; memcpy(b + 6, c->addr, 6); b[12] = 12; b[16] = 200; pad_say("Bluetooth: \"%s\" connected", c->name); }       /* every 15 ms, given up after 2 s */
    W.on = 0; event(0x3e, b, 19);
}
static void reset(void) { memset(&S, 0, sizeof S); memset(&W, 0, sizeof W); K.on = 0; nl = 0; }
static void command(int op, const u8 *p, int n) {
    u8 b[256] = { 0 };
    switch (op) {
    case 0x0c03: reset(); ok(op); return;
    case 0x1001: b[1] = 9; b[4] = 9; b[5] = 0xec; b[6] = 1; done(op, b, 9); return;                /* Bluetooth 5.0, made by 0x01ec (UNISOC) */
    case 0x1002: b[1 + 5] = 0xc0; b[1 + 14] = 0xe8; b[1 + 15] = 2; b[1 + 24] = 0x60; b[1 + 25] = 0xf7; b[1 + 26] = 0xff; b[1 + 27] = 0xe7; b[1 + 28] = 9; done(op, b, 65); return;
    case 0x1003: { static const u8 f[8] = { 0xff, 0xff, 0x8f, 0xfe, 0xd8, 0x3f, 0x5b, 0x87 }; memcpy(b + 1, f, 8); done(op, b, 9); return; }
    case 0x1004: b[1] = p[0]; b[2] = 1; { static const u8 f[8] = { 0xff, 0xff, 0x8f, 0xfe, 0xd8, 0x3f, 0x5b, 0x87 }; if (!p[0]) memcpy(b + 3, f, 8); else b[3] = 3; } done(op, b, 11); return;
    case 0x1005: b[1] = 0xfd; b[2] = 3; b[3] = 64; b[4] = 8; b[6] = 1; done(op, b, 8); return;
    case 0x1009: memcpy(b + 1, BD, 6); done(op, b, 7); return;
    case 0x0c14: snprintf((char *)b + 1, 200, "pretend goggles"); done(op, b, 249); return;
    case 0x0c23: done(op, b, 4); return;
    case 0x0c25: b[1] = 0x60; done(op, b, 3); return;
    case 0x0c38: b[1] = 1; done(op, b, 2); return;
    case 0x0c39: b[1] = 1; b[2] = 0x33; b[3] = 0x8b; b[4] = 0x9e; done(op, b, 5); return;
    case 0x0c58: done(op, b, 2); return;
    case 0x0c0d: done(op, b, 5); return;
    case 0x080d: case 0x1405: b[1] = p[0]; b[2] = p[1]; b[3] = op == 0x1405 ? (u8)-48 : 0; done(op, b, op == 0x1405 ? 4 : 5); return;
    case 0x0401: status(op, 0); { u8 z = 0; event(1, &z, 1); } return;                              /* a search for older Bluetooth: nothing there */
    case 0x0406: if (K.on && (p[0] | (p[1] & 15) << 8) == K.h) { status(op, 0); gone(0x16); } else status(op, 2); return;
    case 0x041d: status(op, 0); { u8 v[8] = { 0, p[0], p[1], 9, 0xff, 0xff, 0, 0 }; event(0x0c, v, 8); } return;
    case 0x2002: b[1] = 251; b[3] = 8; done(op, b, 4); return;
    case 0x2003: b[1] = 1; done(op, b, 9); return;                                                 /* encryption */
    case 0x2005: memcpy(own_random, p, 6); ok(op); return;
    case 0x2007: done(op, b, 2); return;
    case 0x200b: if (S.scan) { fail(op, 0x0c); return; } S.active = p[0]; S.policy = p[6]; ok(op); return;      /* not while a search runs: a killed "hcitool lescan" leaves it running, as on the real chip */
    case 0x200c: S.scan = p[0]; S.dup = p[1]; S.seen = 0; S.next = ms() + 40; ok(op); return;
    case 0x200d: if (W.on || S.scan || K.on) { status(op, S.scan ? 0x0c : W.on ? 0x0c : 0x09); return; }      /* skermiebro: an active scan blocks a direct connect on this chip */
        W.on = 1; W.list = p[4]; W.type = p[5]; memcpy(W.addr, p + 6, 6); W.own = p[12]; W.at = ms() + 60; status(op, 0); return;
    case 0x200e: if (!W.on) { fail(op, 0x0c); return; } ok(op); le_connected(2, NULL); return;
    case 0x200f: b[1] = 8; done(op, b, 2); return;
    case 0x2010: nl = 0; ok(op); return;
    case 0x2011: if (nl == 8) { fail(op, 7); return; } L[nl].type = p[0]; memcpy(L[nl++].addr, p + 1, 6); ok(op); return;
    case 0x2012: for (int i = 0; i < nl; i++) if (L[i].type == p[0] && !memcmp(L[i].addr, p + 1, 6)) L[i] = L[--nl]; ok(op); return;
    case 0x2013: status(op, 0); { u8 v[10] = { 3, 0, p[0], p[1], p[4], p[5], p[6], p[7], p[8], p[9] }; event(0x3e, v, 10); } return;
    case 0x2016: status(op, 0); { u8 v[12] = { 4, 0, p[0], p[1], 1 }; event(0x3e, v, 12); } return;
    case 0x2017: e(p, p + 16, b + 1); done(op, b, 17); return;
    case 0x2018: rnd(b + 1, 8); done(op, b, 9); return;
    case 0x2019: {                                                                                  /* start encryption: handle, rand, ediv, key */
        if (!K.on) { status(op, 2); return; }
        int i = (int)(K.c - C), good = K.have_stk && !memcmp(p + 12, K.stk, 16); if (!good && Bond[i].on) good = !memcmp(p + 2, Bond[i].rand, 8) && !memcmp(p + 10, Bond[i].ediv, 2) && !memcmp(p + 12, Bond[i].ltk, 16);
        status(op, 0); u8 v[4] = { good ? 0 : 6, (u8)K.h, (u8)(K.h >> 8), (u8)good }; event(0x08, v, 4); K.enc = good; if (!good) { pad_say("Bluetooth: \"%s\" doesn't know the goggles' key (any more): pair again", K.c->name); return; }
        if (K.have_stk) {                                                                           /* freshly paired: the key for next time */
            K.have_stk = 0; if (!K.give) { pad_say("Bluetooth: paired with \"%s\", no key for next time was asked for", K.c->name); return; }
            Bond[i].on = 1; rnd(Bond[i].ltk, 16); rnd(Bond[i].rand, 8); rnd(Bond[i].ediv, 2); u8 k[17] = { 6 }, m[11] = { 7 }; memcpy(k + 1, Bond[i].ltk, 16); memcpy(m + 1, Bond[i].ediv, 2); memcpy(m + 3, Bond[i].rand, 8); l2(6, k, 17); l2(6, m, 11); pad_say("Bluetooth: paired with \"%s\"", K.c->name);
        } return; }
    case 0x201c: b[1] = 0xff; b[2] = 0xff; b[3] = 0xff; b[4] = 0x1f; done(op, b, 9); return;
    /* settings that change nothing here */
    case 0x0c01: case 0x0c05: case 0x0c13: case 0x0c16: case 0x0c18: case 0x0c1a: case 0x0c1c: case 0x0c24: case 0x0c45: case 0x0c47: case 0x0c52: case 0x0c56: case 0x0c63: case 0x0c6d: case 0x0c12: case 0x080f: case 0x0c3a: case 0x0402: case 0x2001: case 0x2006: case 0x2008: case 0x2009: case 0x200a: ok(op); return;
    default: { char t[80]; int l = 0; t[0] = 0; for (int i = 0; i < n && i < 16; i++) l += snprintf(t + l, sizeof t - (size_t)l, " %02x", p[i]); pad_say("Bluetooth: command 0x%04x is not imitated:%s", op, t); fail(op, 1); } }
}

/* ---- the controller's side of a connection ---- */
static void smp(const u8 *p, int n) {
    if (p[0] == 1 && n == 7) {                              /* pairing request */
        memcpy(K.preq, p, 7); const u8 r[7] = { 2, 3, 0, 1, 16, 0, p[6] & 1 }; K.give = (p[6] & 1) && (p[3] & 3); memcpy(K.pres, r, 7); if (!K.give) K.pres[6] = 0; l2(6, K.pres, 7);      /* no buttons, no screen; the older way of pairing */
    } else if (p[0] == 3 && n == 17) {                      /* the goggles' check number: ours back */
        memcpy(K.mconf, p + 1, 16); rnd(K.srnd, 16); u8 o[17] = { 3 }, z[16] = { 0 }, x[16]; u8 p1[16] = { K.iat, K.c->random }, p2[16] = { 0 }; memcpy(p1 + 2, K.preq, 7); memcpy(p1 + 9, K.pres, 7); memcpy(p2, K.c->addr, 6); memcpy(p2 + 6, K.ia, 6);
        for (int i = 0; i < 16; i++) x[i] = K.srnd[i] ^ p1[i]; e(z, x, x); for (int i = 0; i < 16; i++) x[i] ^= p2[i]; e(z, x, o + 1); l2(6, o, 17);
    } else if (p[0] == 4 && n == 17) {
        u8 z[16] = { 0 }, x[16], p1[16] = { K.iat, K.c->random }, p2[16] = { 0 }; memcpy(p1 + 2, K.preq, 7); memcpy(p1 + 9, K.pres, 7); memcpy(p2, K.c->addr, 6); memcpy(p2 + 6, K.ia, 6); memcpy(K.mrnd, p + 1, 16);
        for (int i = 0; i < 16; i++) x[i] = K.mrnd[i] ^ p1[i]; e(z, x, x); for (int i = 0; i < 16; i++) x[i] ^= p2[i]; e(z, x, x);
        if (memcmp(x, K.mconf, 16)) { const u8 f[2] = { 5, 4 }; l2(6, f, 2); pad_say("Bluetooth: pairing failed, the numbers don't match"); return; }
        u8 o[17] = { 4 }; memcpy(o + 1, K.srnd, 16); l2(6, o, 17); memcpy(x, K.mrnd, 8); memcpy(x + 8, K.srnd, 8); e(z, x, K.stk); K.have_stk = 1;
    } else if (p[0] == 5) pad_say("Bluetooth: the goggles gave up pairing, reason %d", n > 1 ? p[1] : 0);
}
static attr *find(int h) { for (int i = 0; i < na; i++) if (A[i].h == h) return &A[i]; return NULL; }
static int value(const attr *a, const u8 **v, u8 *t) { if (a->h == h_map) { *v = K.c->map; return K.c->nmap; } if (a->h == h_report) { *v = t; return K.c->rep(t); } *v = a->v; return a->n; }
static void err(int op, int h, int why) { const u8 b[5] = { 1, (u8)op, (u8)h, (u8)(h >> 8), (u8)why }; l2(4, b, 5); }
static void att(const u8 *p, int n) {
    u8 o[260], t[64]; const u8 *v; int op = p[0], h = n > 2 ? p[1] | p[2] << 8 : 0, h2 = n > 4 ? p[3] | p[4] << 8 : 0, max = K.mtu; attr *a;
#define NEED(x) if ((x)->need && !K.enc) { err(op, (x)->h, 5); return; }
    switch (op) {
    case 2: { int m = h; o[0] = 3; o[1] = 247; o[2] = 0; l2(4, o, 3); K.mtu = m < 23 ? 23 : m > 247 ? 247 : m; return; }
    case 4: { int k = 2; o[0] = 5; o[1] = 1; if (!h || h > h2) { err(op, h, 1); return; } for (int i = 0; i < na && k + 4 <= max; i++) if (A[i].h >= h && A[i].h <= h2) { o[k++] = (u8)A[i].h; o[k++] = (u8)(A[i].h >> 8); o[k++] = (u8)A[i].uuid; o[k++] = (u8)(A[i].uuid >> 8); } if (k == 2) err(op, h, 10); else l2(4, o, k); return; }
    case 6: case 8: case 16: {                              /* find a service, read by type, read the services */
        int u = n > 6 ? p[5] | p[6] << 8 : 0, k = op == 6 ? 1 : 2, each = 0; if (!h || h > h2) { err(op, h, 1); return; } o[0] = (u8)(op + 1); if (op == 16 && u != 0x2800) { err(op, h, 16); return; }
        for (int i = 0; i < na; i++) {
            if (A[i].h < h || A[i].h > h2 || A[i].uuid != u) continue; int l = value(&A[i], &v, t), end = 0xffff; for (int j = i + 1; j < na; j++) if (A[j].uuid == 0x2800) { end = A[j - 1].h; break; }
            if (op == 6) { if (l != n - 7 || memcmp(v, p + 7, (size_t)l)) continue; if (k + 4 > max) break; o[k++] = (u8)A[i].h; o[k++] = (u8)(A[i].h >> 8); o[k++] = (u8)end; o[k++] = (u8)(end >> 8); continue; }
            if (A[i].need && !K.enc) { if (k == 2) { err(op, A[i].h, 5); return; } break; }
            int head = op == 16 ? 4 : 2; if (l > max - 2 - head) l = max - 2 - head; if (each && l + head != each) break; if (k + l + head > max) break; each = l + head; o[1] = (u8)each;
            o[k++] = (u8)A[i].h; o[k++] = (u8)(A[i].h >> 8); if (op == 16) { o[k++] = (u8)end; o[k++] = (u8)(end >> 8); } memcpy(o + k, v, (size_t)l); k += l;
        }
        if (k == (op == 6 ? 1 : 2)) err(op, h, 10); else l2(4, o, k); return; }
    case 10: case 12: { a = find(h); int off = op == 12 ? h2 : 0; if (!a) { err(op, h, 1); return; } NEED(a) int l = value(a, &v, t); if (off > l) { err(op, h, 7); return; } l -= off; if (l > max - 1) l = max - 1; o[0] = (u8)(op + 1); memcpy(o + 1, v + off, (size_t)l); l2(4, o, l + 1); return; }
    case 0x12: case 0x52: a = find(h); if (!a) { if (op == 0x12) err(op, h, 1); return; } if (a->need && !K.enc) { if (op == 0x12) err(op, h, 5); return; } if (a->uuid != 0x2902 && a->uuid != 0x2a4e && a->uuid != 0x2a4c) { if (op == 0x12) err(op, h, 3); return; }
        if (n - 3 <= (int)sizeof a->v) { a->n = (u8)(n - 3); memcpy(a->v, p + 3, a->n); } if (a->uuid == 0x2902 && a->h == h_report + 1) pad_say("Bluetooth: \"%s\" %s", K.c->name, a->v[0] & 1 ? "sends its sticks and buttons now" : "stopped sending"); if (op == 0x12) { o[0] = 0x13; l2(4, o, 1); } return;
    case 0x1e: return;
    default: if (!(op & 0x40) && (op & 1) == 0) err(op, 0, 6); }
}
static void data(const u8 *p, int n) {                      /* handle and flags, length, then L2CAP in one or more pieces */
    int h = p[0] | (p[1] & 15) << 8, more = (p[1] >> 4 & 3) == 1; { u8 b[5] = { 1, (u8)h, (u8)(h >> 8), 1, 0 }; event(0x13, b, 5); } p += 4; n -= 4; if (!K.on || h != K.h) return;
    if (!more) { K.nrx = 0; if (n < 4) return; K.want = (p[0] | p[1] << 8) + 4; } if (K.nrx + n > (int)sizeof K.rx || !K.want) { K.want = 0; return; } memcpy(K.rx + K.nrx, p, (size_t)n); K.nrx += n; if (K.nrx < K.want) return;
    int cid = K.rx[2] | K.rx[3] << 8, l = K.want - 4; K.want = 0; if (l < 1) return;
    if (cid == 4) att(K.rx + 4, l); else if (cid == 6) smp(K.rx + 4, l); else if (cid == 5 && !(K.rx[4] & 1)) { const u8 r[6] = { 1, K.rx[5], 2, 0, 0, 0 }; l2(5, r, 6); }
}
static int listed(const struct pers *c) { for (int i = 0; i < nl; i++) if (L[i].type == c->random && !memcmp(L[i].addr, c->addr, 6)) return 1; return 0; }
static void advertise(void) {
    for (int i = 0; i < NC; i++) {
        const struct pers *c = &C[i]; if ((K.on && K.c == c) || ((S.policy & 1) && !listed(c)) || (S.dup && S.seen >> i & 1)) continue; S.seen |= 1u << i;
        u8 b[64] = { 2, 1, 0, c->random }; memcpy(b + 4, c->addr, 6); const u8 ad[] = { 2, 1, 6, 3, 3, 0x12, 0x18, 3, 0x19, 0xc4, 3 }; b[10] = sizeof ad; memcpy(b + 11, ad, sizeof ad); b[11 + sizeof ad] = (u8)(-50 - 6 * i); event(0x3e, b, 12 + (int)sizeof ad);
        if (S.active) { int l = (int)strlen(c->name); b[2] = 4; b[10] = (u8)(l + 2); b[11] = (u8)(l + 1); b[12] = 9; memcpy(b + 13, c->name, (size_t)l); b[13 + l] = (u8)(-50 - 6 * i); event(0x3e, b, 14 + l); }        /* the name comes in a second packet, only if asked */
    }
}
static void tick(void) {
    long long t = ms(); if (P->forget) { P->forget = 0; memset(Bond, 0, sizeof Bond); pad_say("Bluetooth: the controllers forgot the goggles"); } if (P->away) { gone(8); return; }
    if (S.scan && t >= S.next) { S.next = t + 100; advertise(); }
    if (W.on && t >= W.at) for (int i = 0; i < NC && W.on; i++) if (W.list ? listed(&C[i]) : (W.type & 1) == C[i].random && !memcmp(W.addr, C[i].addr, 6)) le_connected(0, &C[i]);
    if (K.on && K.enc && t >= K.next) { attr *a = find(h_report + 1); K.next = t + 15; if (a && a->v[0] & 1) { u8 b[40] = { 0x1b, (u8)h_report, (u8)(h_report >> 8) }; int l = K.c->rep(b + 3); if (l + 3 > K.mtu) l = K.mtu - 3; l2(4, b, l + 3); K.sent++; } }
}
/* Linux since 5.8 asks a program whether a "Just Works" pairing is wanted (a question with "hint" 1). The goggles' 5.4 pairs without asking, so here the question is answered with yes, or a mod that works on real ones would wait for ever */
static int asked_open(void) { struct { u16 family, dev, channel; } a = { 31, 0xffff, 3 }; int s = socket(31, SOCK_RAW | SOCK_CLOEXEC | SOCK_NONBLOCK, 1); if (s >= 0 && bind(s, (struct sockaddr *)&a, sizeof a)) { close(s); s = -1; } if (s < 0) pad_say("Bluetooth: no answers to pairing questions: %s", strerror(errno)); return s; }
static void asked(int s) { u8 b[1024]; ssize_t n; while ((n = read(s, b, sizeof b)) > 0) if (n >= 18 && b[0] == 0x0f && !b[1] && b[13]) { u8 r[13] = { 0x1c, 0, b[2], b[3], 7 }; memcpy(r + 6, b + 6, 7); (void)!write(s, r, 13); } }
int chip_main(void) {
    static u8 b[8192]; int n = 0, up = 0; P = pad_open(); aes_init(); if (!P) return 1;
    M = open("/dev/ptmx", O_RDWR | O_NOCTTY | O_CLOEXEC | O_NONBLOCK); if (M < 0 || grantpt(M) || unlockpt(M)) { pad_say("Bluetooth: no serial line: %s", strerror(errno)); return 1; }
    struct termios tio; if (!tcgetattr(M, &tio)) { cfmakeraw(&tio); tcsetattr(M, TCSANOW, &tio); } unlink("/dev/ttyBT0"); if (symlink(ptsname(M), "/dev/ttyBT0")) return 1; pad_say("Bluetooth: /dev/ttyBT0 is there"); int ask = asked_open();
    for (;;) {
        struct pollfd q[2] = { { M, POLLIN, 0 }, { ask, POLLIN, 0 } }, p; poll(q, 2, K.on || S.scan || W.on ? 5 : 100); p = q[0]; if (q[1].revents & POLLIN) asked(ask);
        if (p.revents & POLLIN) { ssize_t r = read(M, b + n, sizeof b - (size_t)n); if (r > 0) { n += (int)r; if (!up) { up = 1; reset(); } } }
        else if (p.revents & POLLHUP) { if (up) { pad_say("Bluetooth: nobody at /dev/ttyBT0 any more"); reset(); up = 0; } n = 0; usleep(50000); continue; }
        int at = 0;
        while (n - at >= 4) { u8 *q = b + at; int l = q[0] == 1 ? 4 + q[3] : q[0] == 2 ? n - at < 5 ? 1 << 20 : 5 + (q[3] | q[4] << 8) : 0; if (!l) { at++; continue; } if (l > n - at) break; trace("goggles", q, l); if (q[0] == 1) command(q[1] | q[2] << 8, q + 4, q[3]); else data(q + 1, l - 1); at += l; }
        memmove(b, b + at, (size_t)(n -= at)); if (n == sizeof b) n = 0; if (up) tick();
    }
}
