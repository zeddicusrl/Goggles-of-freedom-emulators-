/* g3pad: the pretend controllers of the Goggles 3 emulator, and what is around them inside the goggles. SPDX: MIT
 *   g3pad radio     the sticks: moving by themselves, or as the computer says (the port "pad"); and DJI's 2.4 GHz chip, /dev/slave_nrf52810_rx
 *   g3pad chip      the Bluetooth chip and the controllers near it (btchip.c)
 *   g3pad ...       for the keyboard: see usage()
 *   dji_gfsk_agent  a stand-in for DJI's program of that name: reads the chip and sends the sticks on to /duss/mb/0x1c01, at the real one's file numbers
 *   insmod          toybox's, and it knows DJI's driver of the Bluetooth chip
 * DJI's formats are from Riebart's dji-fpv-rc-3 (RESEARCH_LOG.md) and skermiebro's docs/DJI-CONTROLLER.md, both measured on real Goggles 3. */
#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <poll.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/system_properties.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>
#include "pad.h"
void pad_say(const char *fmt, ...) { char b[300]; va_list a; int n = snprintf(b, sizeof b, "<4>g3: "), f = open("/dev/kmsg", O_WRONLY | O_CLOEXEC); va_start(a, fmt); n += vsnprintf(b + n, sizeof b - 8, fmt, a); va_end(a); if (n > 298) n = 298; b[n++] = '\n'; if (f >= 0) { (void)!write(f, b, (size_t)n); close(f); } }
pad_t *pad_open(void) {
    mkdir("/dev/g3", 0755); mkdir(PAD_DIR, 0755); int f = open(PAD_DIR "/state", O_RDWR | O_CREAT | O_CLOEXEC, 0666); struct stat s; if (f < 0 || fstat(f, &s)) return NULL;
    int fresh = s.st_size < (long)sizeof(pad_t); if (fresh) (void)!ftruncate(f, sizeof(pad_t)); pad_t *p = mmap(NULL, sizeof *p, PROT_READ | PROT_WRITE, MAP_SHARED, f, 0); close(f); if (p == MAP_FAILED) return NULL;
    if (fresh) { for (int i = 0; i < 4; i++) p->ax[i] = 32768; p->dial = 32768; p->moving = 1; } return p;
}
static const char *const AXN[] = { "lx", "ly", "rx", "ry", "lt", "rt" }, *const BTN[] = { "a", "b", "x", "y", "lb", "rb", "view", "menu", "ls", "rs", "guide", "share" };
static int clamp(long v) { return v < 0 ? 0 : v > 65535 ? 65535 : (int)v; }
/* one word: lx=-100..100 (up and right are +), lt=0..100, dial=-100..100, hat=0..8, a=1, raw=... from the computer, still, moving, forget, away, back. 0 if understood */
static int word(pad_t *p, const char *w) {
    if (!strcmp(w, "still")) { p->moving = 0; for (int i = 0; i < 4; i++) p->ax[i] = 32768; p->ax[LT] = p->ax[RT] = 0; p->dial = 32768; p->buttons = p->hat = 0; return 0; }
    if (!strcmp(w, "trace")) { close(open(PAD_DIR "/trace", O_CREAT | O_WRONLY, 0644)); return 0; }
    if (!strcmp(w, "moving")) { p->moving = 1; return 0; } if (!strcmp(w, "forget")) { p->forget = 1; return 0; } if (!strcmp(w, "away") || !strcmp(w, "back")) { p->away = *w == 'a'; return 0; }
    unsigned a[6], b, h, d; if (sscanf(w, "raw=%u,%u,%u,%u,%u,%u,%x,%u,%u", a, a + 1, a + 2, a + 3, a + 4, a + 5, &b, &h, &d) == 9) { p->moving = 0; for (int i = 0; i < 6; i++) p->ax[i] = clamp(a[i]); p->buttons = b & 0xfff; p->hat = h > 8 ? 0 : h; p->dial = clamp(d); return 0; }
    const char *eq = strchr(w, '='); if (!eq) return -1; char *end; double v = strtod(eq + 1, &end); size_t n = (size_t)(eq - w); if (end == eq + 1 || *end) return -1;
    for (int i = 0; i < AX; i++) if (n == 2 && !strncmp(w, AXN[i], 2)) { p->moving = 0; p->ax[i] = clamp(i >= LT ? lround(v * 655.35) : lround(32767.5 + (i & 1 ? -v : v) * 327.675)); return 0; }
    for (int i = 0; i < BN; i++) if (n == strlen(BTN[i]) && !strncmp(w, BTN[i], n)) { p->moving = 0; if (v != 0) p->buttons |= 1u << i; else p->buttons &= ~(1u << i); return 0; }
    if (n == 3 && !strncmp(w, "hat", 3) && v >= 0 && v <= 8) { p->moving = 0; p->hat = (unsigned)v; return 0; } if (n == 4 && !strncmp(w, "dial", 4)) { p->moving = 0; p->dial = clamp(lround(32767.5 + v * 327.675)); return 0; } return -1;
}
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
static void move(pad_t *p) {                                /* a calm movement, a button and the hat now and then */
    double t = now(); for (int i = 0; i < 4; i++) p->ax[i] = clamp(lround(32767.5 + 29000 * sin(t * (.9 + .23 * i) + i))); for (int i = 0; i < 2; i++) p->ax[LT + i] = clamp(lround(32767.5 - 32767.5 * cos(t * (.7 + .2 * i)))); p->dial = clamp(lround(32767.5 + 30000 * sin(t * .5)));
    p->buttons = 1u << (long)t % BN; p->hat = (unsigned)((long)(t / 2) % 9);
}
static int stick(int v) { return 364 + (int)((long)v * 1320 / 65535); }
static void put11(uint8_t *b, int bit, int v) { for (int i = 0; i < 11; i++) if (v >> i & 1) b[(bit + i) / 8] |= (uint8_t)(1 << (bit + i) % 8); }
static int get11(const uint8_t *b, int bit) { int v = 0; for (int i = 0; i < 11; i++) v |= (b[(bit + i) / 8] >> (bit + i) % 8 & 1) << i; return v; }
/* DJI's controller sends 200 records a second; each read() gives one. One in 200 is another kind of record without sticks in it */
static void nrf(pad_t *p, int fd, unsigned k) {
    static uint8_t b[4096]; uint8_t *f = b + 32; memset(b, 0, 64); f[0] = 0x96; f[1] = 0x14;
    if (k % 200 == 199) { static const uint8_t o[16] = { 2, 2, 0, 1, 0x91, 0x90, 0x26, 0, 0, 0, 0, 0, 0x1c, 0xee, 0x2a, 0 }; memcpy(f + 4, o, 16); }
    else {
        f[4] = 2; f[5] = 2; f[16] = 0x0c; const int v[5] = { stick(p->ax[RX]), stick(65535 - p->ax[RY]), stick(65535 - p->ax[LY]), stick(p->ax[LX]), stick(p->dial) }; for (int i = 0; i < 5; i++) put11(f + 4, 32 + 11 * i, v[i]);
        f[18] = p->buttons >> B_X & 1 ? 8 : p->buttons >> B_Y & 1 ? 4 : 0x0c; f[19] = (uint8_t)((p->buttons >> B_RB & 1) | (p->buttons >> B_LB & 1) << 4 | (p->buttons >> B_A & 1 ? 4 : p->buttons >> B_B & 1 ? 8 : 0));
    }
    for (int i = 5; i < 20; i++) f[3] = (uint8_t)(f[3] + f[i]); (void)!write(fd, b, sizeof b);      /* in packets: who reads 1031 bytes gets one record, as from the real driver */
}
static int mbox(const char *name) { struct sockaddr_un a = { .sun_family = AF_UNIX }; int s = socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0), n = snprintf(a.sun_path + 1, sizeof a.sun_path - 1, "%s", name); if (bind(s, (struct sockaddr *)&a, (socklen_t)(sizeof a.sun_family + 1 + (size_t)n))) pad_say("controller: %s: %s", name, strerror(errno)); return s; }
static int port(void) { char p[80], n[16]; for (int i = 0; i < 64; i++) { snprintf(p, sizeof p, "/sys/class/virtio-ports/vport%dp%d/name", i / 8, i % 8); int f = open(p, O_RDONLY | O_CLOEXEC); if (f < 0) continue; ssize_t k = read(f, n, sizeof n); close(f); if (k >= 3 && !strncmp(n, "pad", 3)) { snprintf(p, sizeof p, "/dev/vport%dp%d", i / 8, i % 8); return open(p, O_RDWR | O_NONBLOCK | O_CLOEXEC); } } return -1; }
static int radio(void) {
    pad_t *p = pad_open(); if (!p) return 1; static const char *const dev[] = { "/dev/master_nrf52810_rx", "/dev/slave_nrf52810_rx" }; int f[2];
    for (int i = 0; i < 2; i++) { unlink(dev[i]); mkfifo(dev[i], 0600); f[i] = open(dev[i], O_RDWR | O_NONBLOCK | O_CLOEXEC); fcntl(f[i], F_SETFL, O_NONBLOCK | O_DIRECT); }
    int sys = mbox("/duss/mb/0x1c01"), in = port(), n = 0; char b[1024], junk[256]; double next = now(); unsigned k = 0;
    for (;;) {
        struct pollfd q = { in, POLLIN, 0 }; double w = (next - now()) * 1000; poll(&q, in >= 0, w > 0 ? (int)w + 1 : 0);
        if (q.revents & POLLIN) { ssize_t r = read(in, b + n, sizeof b - 1 - (size_t)n); if (r > 0) { b[n += (int)r] = 0; char *s = b, *e; while ((e = strchr(s, '\n'))) { *e = 0; word(p, s); s = e + 1; } memmove(b, s, (size_t)(n -= (int)(s - b))); if (n > 900) n = 0; } }
        else if (q.revents & POLLHUP && w > 0) usleep((useconds_t)(w * 1000));
        if (now() < next) continue; next += .005; if (now() - next > .1) next = now();
        if (p->moving) move(p); while (recv(sys, junk, sizeof junk, 0) > 0) ; if (!p->away) nrf(p, f[1], k++);
    }
}
static int agent(void) {                                    /* file numbers as on real ones: 4 and 5 the chip, 13 the socket */
    int s, m; for (int i = 3; i < 64; i++) close(i); s = mbox("/duss/mb/0xe03"); while ((m = open("/dev/slave_nrf52810_rx", O_RDWR | O_NONBLOCK)) < 0) usleep(200000);
    dup2(s, 13); int t = fcntl(m, F_DUPFD, 20); close(s); close(m); open("/dev/null", O_RDWR); open("/dev/master_nrf52810_rx", O_RDWR | O_NONBLOCK); dup2(t, 5); close(t); int ep = epoll_create1(0); epoll_create1(0); eventfd(0, EFD_NONBLOCK); struct epoll_event e = { .events = EPOLLIN }; epoll_ctl(ep, EPOLL_CTL_ADD, 5, &e);
    struct sockaddr_un a = { .sun_family = AF_UNIX, .sun_path = "\0/duss/mb/0x1c01" }; static uint8_t b[1031]; uint8_t seq = 0;
    for (;;) {
        epoll_wait(ep, &e, 1, -1); if (read(5, b, sizeof b) != sizeof b) continue; const uint8_t *f = b + 32; if (f[0] != 0x96 || f[1] != 0x14 || f[16] == 0x1c) continue;
        uint8_t d[37] = { 0x21, 0x12, 0xad, 0xde, 0, 0, 0, 0x1c, 3, 0x0e, 0, 0, seq++ }; for (int i = 0; i < 5; i++) put11(d, 200 + 11 * i, get11(f + 4, 32 + 11 * i));
        d[33] = 0x0c; d[35] = 0x0c; d[34] = f[18] == 8 ? 0x80 : f[18] == 4 ? 0x40 : 0; d[36] = f[19] & 0x0c ? f[19] & 0x0c : 4; sendto(13, d, sizeof d, 0, (struct sockaddr *)&a, sizeof a.sun_family + 16);
    }
}
static int usage(void) { puts("The pretend controllers (Bluetooth: ELRS Joystick, Xbox Wireless Controller, BLE Gamepad; and DJI's own one) all do what is set here:\n  g3pad                     shows it\n  g3pad moving | still      by itself, or sticks in the middle\n  g3pad lx=50 ry=-100 a=1   sticks -100..100 (lx ly rx ry), triggers 0..100 (lt rt), buttons 0 or 1 (a b x y lb rb view menu ls rs guide share), hat 0..8, dial -100..100\n  g3pad forget              the Bluetooth ones forget that they were paired\n  g3pad away | back         switched off, on again\n  g3pad trace               before Bluetooth is started: every message to and from the chip, in hex, in /dev/g3/pad/trace"); return 2; }
int main(int c, char **v) {
    const char *me = strrchr(v[0], '/'); me = me ? me + 1 : v[0]; signal(SIGPIPE, SIG_IGN);
    if (!strcmp(me, "dji_gfsk_agent")) return agent();
    if (!strcmp(me, "bt_light_bluez_app")) for (;;) pause();         /* DJI's own Bluetooth program: here it only exists, to be stopped */
    if (!strcmp(me, "insmod")) {
        const char *f = c > 1 ? strrchr(v[1], '/') : NULL; if (!f || strcmp(f, "/sprdbt_tty.ko") || access(v[1], F_OK)) { execv("/system/bin/toybox", v); return 127; }
        if (!access("/dev/ttyBT0", F_OK)) { fprintf(stderr, "insmod: failed to load %s: File exists\n", v[1]); return 1; } __system_property_set("ctl.start", "g3bt"); return 0;
    }
    if (c > 1 && !strcmp(v[1], "radio")) return radio(); if (c > 1 && !strcmp(v[1], "chip")) return chip_main();
    pad_t *p = pad_open(); if (!p) return 1; for (int i = 1; i < c; i++) if (word(p, v[i])) return usage(); if (c > 1) return 0;
    printf("%s%s\n", p->moving ? "moving by itself" : "held", p->away ? ", switched off" : ""); for (int i = 0; i < AX; i++) printf("%s=%.0f ", AXN[i], i >= LT ? p->ax[i] / 655.35 : (p->ax[i] - 32767.5) / (i & 1 ? -327.675 : 327.675)); printf("dial=%.0f hat=%u", (p->dial - 32767.5) / 327.675, p->hat); for (int i = 0; i < BN; i++) if (p->buttons >> i & 1) printf(" %s", BTN[i]); puts(""); return 0;
}
