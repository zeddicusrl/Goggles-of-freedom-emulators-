/* The pretend radio chip of the Goggles 3: what a mod sees when it loads its own receiver into the Sparrow2 and takes the samples off USB. The mods run unchanged on it.
 * It is a USB device made with the kernel's own USB/IP host (vhci-hcd), so /dev/bus/usb, claiming, URBs and unplugging are the real thing. Its three lives, as on the goggles:
 *   2ca3:0040   the chip's boot ROM, after every reset (gpio0): takes the first boot loader
 *   18d1:d00d   that boot loader: fastboot on USB and a console on /dev/ttyS1; takes the radio's programs into its memory, and the mod's hook
 *   2ca3:1020   the radio. Started by DJI's service, or by a mod without its hook: does nothing here. With a hook: answers on interface 10 and sends samples.
 * No DJI software is in here and none is run: whatever comes as firmware is only counted, and the hook's program is not run either, this program answers in its place.
 * What the messages are was learned from the public sources of Tinkerglass's Analog mod (github.com/tinkerglass-org/tinkerglass, mods/analog, AGPL-3.0) and Falcon (github.com/djedenn/Tinkerglass-Mod-Falcon, AGPL-3.0); the code is our own.
 * Signal: a line "MHZ FILE" in /dev/g3/radio/signal. FILE is a pipe or a file, 64 bytes FIQ1 header (Falcon's src/ofdm/fiq1.h) and 15.36 million samples a second, one antenna or four, signed bytes; a file is played over and over.
 * Slow motion: the next piece goes out only when the goggles' processor has nothing left to do, so nothing is lost although it is far too slow.   SPDX-License-Identifier: MIT */
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/inotify.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/system_properties.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#define DIR "/dev/g3/radio"
#define VHCI "/dev/g3/realsys/devices/platform/vhci_hcd.0"
#define RESET "/sys/class/gpio/gpio0/value"
enum { OFF, ROM, FASTBOOT, STOCK, HOOKED, OWN };
static const char *const LIFE[] = { "in reset", "boot ROM", "boot loader", "stock radio", "a mod's receiver", "a mod's own radio program" };
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER; static pthread_cond_t cv;
static int life, usb = -1, turn; static char doing[64];
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec + (double)t.tv_nsec / 1e9; }
static void say(const char *f, ...) { char b[300]; int n = snprintf(b, sizeof b, "<6>g3radio: "); va_list a; va_start(a, f); n += vsnprintf(b + n, sizeof b - (size_t)n, f, a); va_end(a); int k = open("/dev/kmsg", O_WRONLY | O_CLOEXEC); if (k >= 0) { (void)!write(k, b, strlen(b)); close(k); } }
static void state(const char *f, ...) { char b[200]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); int k = open(DIR "/.s", O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644); if (k >= 0) { (void)!write(k, b, strlen(b)); close(k); rename(DIR "/.s", DIR "/state"); } }

/* ---- the radio's memory: words by address ---- */
static uint8_t *loaded; static uint32_t loaded_n; static struct page { uint32_t at; struct page *next; uint32_t w[1024]; } *pages[4096];
static uint32_t *cell(uint32_t a) { const uint32_t n = a >> 12; struct page **p = &pages[n % 4096]; while (*p && (*p)->at != n) p = &(*p)->next; if (!*p) { *p = calloc(1, sizeof **p); (*p)->at = n; } return &(*p)->w[a >> 2 & 1023]; }
static void forget(void) { for (int i = 0; i < 4096; i++) for (struct page *p; (p = pages[i]); free(p)) pages[i] = p->next; loaded_n = 0; }
static void words(const uint32_t (*w)[2], int n) { for (int i = 0; i < n; i++) *cell(w[i][0]) = w[i][1]; }
#define LOAD_AT 0x61128000u
static uint8_t peek(uint32_t a) { if (a >= LOAD_AT && a - LOAD_AT < loaded_n) return loaded[a - LOAD_AT]; return (uint8_t)(*cell(a) >> 8 * (a & 3)); }
static void poke(uint32_t a, uint8_t v) { uint32_t *c = cell(a); const int s = 8 * (int)(a & 3); *c = (*c & ~(0xffu << s)) | (uint32_t)v << s; }
/* the words by which the mods know firmware 01.00.1600, and those of the running radio that they change */
static const uint32_t FIRMWARE[][2] = { { 0x898, 0x0000a625 }, { 0x71047078, 0x09ea08ec }, { 0x71047084, 0x0a8009eb }, { 0x71047088, 0x00575d3c }, { 0x71047090, 0x0ab30a81 }, { 0x710493f4, 0x08ec0888 }, { 0x710493f8, 0x0a8109eb }, { 0x71049408, 0x009600ff }, { 0x7104940c, 0x02270032 }, { 0x70004118, 0xe7fdbf30 } };
static const uint32_t RUNNING[][2] = { { 0x71277468, 0x0aec1900 }, { 0x7127746c, 0x06121e2d }, { 0x712775a4, 0x0aec1900 }, { 0x712775a8, 0x06121e2d }, { 0x712776e0, 0x0aec1900 }, { 0x712776e4, 0x06121e2d }, { 0x7127781c, 0x0aec1900 }, { 0x71277820, 0x06121e28 }, { 0x71277958, 0x0aec1900 }, { 0x7127795c, 0x06121e2d },
    { 0x7120ebd4, 0x01000100 }, { 0x7120ebf0, 0x01000100 }, { 0x7120ec0c, 0x01000100 }, { 0x7120ec28, 0x01000100 }, { 0x7120ec44, 0x01000100 }, { 0x7120ec60, 0x01000100 }, { 0x7120ec7c, 0x01000100 }, { 0x7120ec98, 0x01000100 }, { 0x7302a690, 0xe027e146 }, { 0x71286ab0, 0x00040a00 } };
#define SCAN 0x71286ab0u
#define TUNED 0x71248f7cu
#define GAIN 0x71277468u
#define HOOK 0x51000u
static int mhz(void) { const uint32_t c = *cell(TUNED) & 0xffff; return c >= 2284 && c <= 2284 + 600 ? (int)c - 2284 + 5470 : 0; }

/* ---- USB/IP: the kernel's pretend host on one end of a socket, this program on the other ---- */
struct pdu { uint32_t cmd, seq, dev, in, ep, a, b, c, d, e; uint8_t setup[8]; };
struct urb { uint32_t seq, ep, len; struct urb *next; }; static struct urb *waiting;        /* the host's open reads, oldest first */
struct box { uint32_t ep, len; struct box *next; uint8_t b[]; }; static struct box *mail, **mail_end = &mail;      /* what came, for the radio's program */
static int all(int f, void *p, size_t n, int out) { for (size_t k = 0; k < n;) { ssize_t r = out ? send(f, (char *)p + k, n - k, MSG_NOSIGNAL) : recv(f, (char *)p + k, n - k, 0); if (r <= 0) { if (r < 0 && errno == EINTR) continue; return -1; } k += (size_t)r; } return 0; }
static void answer(uint32_t seq, int status, uint32_t len, const void *d, size_t n) { struct pdu p = { .cmd = htonl(3), .seq = htonl(seq), .a = htonl((uint32_t)status), .b = htonl(len) }; if (usb >= 0 && !all(usb, &p, sizeof p, 1) && n) all(usb, (void *)d, n, 1); }
/* one transfer to the host, cut only where the host's buffer ends. 0, or -1 if nobody reads any more */
static int give(int t, uint32_t ep, const void *d, size_t n) {
    size_t at = 0; int r = 0; const double end = now() + 4; pthread_mutex_lock(&mu);
    do {
        struct urb **u, *x; for (;;) { for (u = &waiting; *u && (*u)->ep != ep; u = &(*u)->next) ; if (*u || t != turn || now() > end) break; struct timespec s; clock_gettime(CLOCK_MONOTONIC, &s); s.tv_sec++; pthread_cond_timedwait(&cv, &mu, &s); }
        if (t != turn || !(x = *u)) { r = -1; break; }
        *u = x->next; const size_t k = n - at < x->len ? n - at : x->len; answer(x->seq, 0, (uint32_t)k, (const char *)d + at, k); at += k; free(x);
    } while (at < n);
    pthread_mutex_unlock(&mu); return r;
}
static struct box *take(int t, int ms) {
    struct timespec s; clock_gettime(CLOCK_MONOTONIC, &s); s.tv_nsec += (long)(ms % 1000) * 1000000; s.tv_sec += ms / 1000 + s.tv_nsec / 1000000000; s.tv_nsec %= 1000000000;
    pthread_mutex_lock(&mu); while (t == turn && !mail && !pthread_cond_timedwait(&cv, &mu, &s)) ; struct box *m = t == turn ? mail : NULL; if (m && !(mail = m->next)) mail_end = &mail; pthread_mutex_unlock(&mu); return m;
}
static size_t config(int l, uint8_t *o) {                 /* the configuration: one interface with two ends, or the radio's many */
    const int many = l >= STOCK && l != OWN ? 12 : 1; size_t n = 9;
    for (int i = 0; i < many; i++) {
        const uint8_t f[23] = { 9, 4, (uint8_t)i, 0, 2, 0xff, l == FASTBOOT ? 0x42 : 0xff, l == FASTBOOT ? 3 : 0xff, 0, 7, 5, (uint8_t)(0x81 + i), 2, 0, 2, 0, 7, 5, (uint8_t)(1 + i), 2, 0, 2, 0 }; memcpy(o + n, f, 23); n += 23;
    }
    const uint8_t c[9] = { 9, 2, (uint8_t)n, (uint8_t)(n >> 8), (uint8_t)many, 1, 0, 0x80, 50 }; memcpy(o, c, 9); return n;
}
static void control(const struct pdu *p, uint32_t len) {
    static const uint16_t ID[][2] = { { 0, 0 }, { 0x2ca3, 0x0040 }, { 0x18d1, 0xd00d }, { 0x2ca3, 0x1020 }, { 0x2ca3, 0x1020 }, { 0x1209, 0x5332 } }; uint8_t o[1024] = { 0 }; size_t n = 0; int st = 0; const uint8_t *s = p->setup; const int l = life;
    if (s[1] == 6 && s[3] == 1) { const uint8_t d[18] = { 18, 1, 0, 2, 0, 0, 0, 64, (uint8_t)ID[l][0], (uint8_t)(ID[l][0] >> 8), (uint8_t)ID[l][1], (uint8_t)(ID[l][1] >> 8), 0, 1, 0, 1, 0, 1 }; memcpy(o, d, n = 18); }
    else if (s[1] == 6 && s[3] == 2) n = config(l, o);
    else if (s[1] == 6 && s[3] == 3) { if (!s[2]) { memcpy(o, "\4\3\11\4", n = 4); } else { const char *t = "Emulator radio"; n = 2 + 2 * strlen(t); o[0] = (uint8_t)n; o[1] = 3; for (size_t i = 0; t[i]; i++) o[2 + 2 * i] = (uint8_t)t[i]; } }
    else if (s[1] == 0) n = 2; else if (s[1] == 8) { o[0] = 1; n = 1; } else if (s[1] == 10) n = 1; else if (s[1] == 9 || s[1] == 11 || s[1] == 1 || s[1] == 3 || s[1] == 5) n = 0; else st = -EPIPE;
    if (n > len) n = len; answer(ntohl(p->seq), st, p->in ? (uint32_t)n : len, o, p->in ? n : 0);
}
static void *host(void *arg) {                          /* everything the host asks, until the device is unplugged */
    const int f = (int)(intptr_t)arg; struct pdu p;
    while (!all(f, &p, sizeof p, 0)) {
        const uint32_t cmd = ntohl(p.cmd), ep = ntohl(p.ep), len = ntohl(p.b), seq = ntohl(p.seq); const int in = p.in != 0;
        if (cmd == 1) {
            struct box *m = NULL; if (!in) { if (len > 1 << 20 || !(m = malloc(sizeof *m + len + 1)) || all(f, m->b, len, 0)) break; m->ep = ep; m->len = len; m->next = NULL; }
            pthread_mutex_lock(&mu);
            if (!ep) { control(&p, len); free(m); }
            else if (in) { struct urb *u = malloc(sizeof *u), **q = &waiting; *u = (struct urb){ seq, ep, len, NULL }; while (*q) q = &(*q)->next; *q = u; pthread_cond_broadcast(&cv); }
            else { *mail_end = m; mail_end = &m->next; answer(seq, 0, len, NULL, 0); pthread_cond_broadcast(&cv); }
            pthread_mutex_unlock(&mu);
        } else if (cmd == 2) {
            const uint32_t gone = ntohl(p.a); pthread_mutex_lock(&mu); for (struct urb **q = &waiting; *q; q = &(*q)->next) if ((*q)->seq == gone) { struct urb *u = *q; *q = u->next; free(u); answer(gone, -ECONNRESET, 0, NULL, 0); break; }
            struct pdu r = { .cmd = htonl(4), .seq = p.seq }; all(f, &r, sizeof r, 1); pthread_mutex_unlock(&mu);
        } else break;
    }
    return NULL;
}
static pthread_t host_t;
static void unplug(void) {
    pthread_mutex_lock(&mu); const int f = usb; usb = -1; turn++; if (f >= 0) shutdown(f, SHUT_RDWR); pthread_cond_broadcast(&cv); pthread_mutex_unlock(&mu); if (f < 0) return;
    pthread_join(host_t, NULL); close(f); pthread_mutex_lock(&mu); for (struct urb *u; (u = waiting); free(u)) waiting = u->next; for (struct box *m; (m = mail); free(m)) mail = m->next; mail_end = &mail; pthread_mutex_unlock(&mu);
}
static int plug(int l) {
    unplug(); int s[2]; if (socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, s)) return -1; int big = 1 << 20; setsockopt(s[0], SOL_SOCKET, SO_SNDBUF, &big, sizeof big);
    pthread_mutex_lock(&mu); life = l; usb = s[0]; turn++; pthread_mutex_unlock(&mu); pthread_create(&host_t, NULL, host, (void *)(intptr_t)s[0]);
    static unsigned id; int ok = 0; for (int i = 0; i < 80 && !ok; i++) { char b[80]; const int n = snprintf(b, sizeof b, "%d %d %u 3", i % 8, s[1], 0x10000 + id++ % 200 + 2), f = open(VHCI "/attach", O_WRONLY | O_CLOEXEC); ok = f >= 0 && write(f, b, (size_t)n) == n; if (f >= 0) close(f); if (!ok) usleep(25000); }
    close(s[1]); if (!ok) { say("the USB device could not be plugged in: %s", strerror(errno)); unplug(); } state("%s\n", LIFE[l]); return ok ? 0 : -1;
}

/* ---- the boot loader's console ---- */
static int tty = -1, slave = -1; static volatile int own; static double awake;      /* open-avatar: its own program starts; since when its first core runs */
#define CORE 0x71200000u
static void put(const char *f, ...) { char b[400]; va_list a; va_start(a, f); int n = vsnprintf(b, sizeof b, f, a); va_end(a); (void)!write(tty, b, (size_t)n); }
static void *console(void *arg) {
    char l[256]; size_t n = 0; (void)arg;
    for (;;) {
        char c; if (read(tty, &c, 1) != 1) { usleep(100000); continue; } if (life != FASTBOOT) { n = 0; continue; }     /* on the goggles the running radio has its console elsewhere */
        if (c != '\r' && c != '\n') { if (n < sizeof l - 1) { l[n++] = c; put("%c", c); } continue; }
        l[n] = 0; n = 0; put("\r\n"); char w[8] = ""; unsigned a = 0, b = 0, d = 0; const int k = sscanf(l, "%7s %x %x %x", w, &a, &b, &d); pthread_mutex_lock(&mu);
        if (awake && a == CORE) { const uint32_t v[4] = { 0x4c314650, 1, (uint32_t)((now() - awake) * 1000), 1 }; for (int i = 0; i < 4; i++) *cell(CORE + 4 * i) = v[i]; *cell(CORE + 0x2c) = 1; }
        if (k < 1) ; else if (!strcmp(w, "chain")) own = 1; else if (!strcmp(w, "dw") && k > 2) { for (unsigned i = 0; i < b && i < 256; i += 4) { if (i % 16 == 0) put("%s0x%08x:", i ? "\r\n" : "", a + i); put(" %02x%02x%02x%02x", peek(a + i + 3), peek(a + i + 2), peek(a + i + 1), peek(a + i)); } put("\r\n"); }
        else if (!strcmp(w, "mw") && k > 2) { *cell(a) = b; if (a == 0x4000107c && *cell(0x71000000)) awake = now(); } else if (!strcmp(w, "mb") && k > 2) poke(a, (uint8_t)b);
        else if (!strcmp(w, "mc") && k > 3 && d <= 0x80000) { for (unsigned i = 0; i < d; i++) poke(b + i, peek(a + i)); } else put("unknown command\r\n");
        pthread_mutex_unlock(&mu); put("] ");
    }
}

/* ---- the air ---- */
static struct { char spec[300], path[256]; int f, mhz, four, file, wide; struct timespec at; } sig = { .f = -1 };
static signed char noise[1 << 16]; static int16_t turnwave[1024];
static void air_open(void) {                             /* the signal that is on now; looked at again now and then */
    struct stat s; if (stat(DIR "/signal", &s)) { if (sig.f >= 0) close(sig.f); sig.f = -1; sig.spec[0] = 0; return; } if (sig.spec[0] && !memcmp(&s.st_mtim, &sig.at, sizeof sig.at)) return;
    sig.at = s.st_mtim; if (sig.f >= 0) close(sig.f); sig.f = -1; int f = open(DIR "/signal", O_RDONLY | O_CLOEXEC); ssize_t n = f >= 0 ? read(f, sig.spec, sizeof sig.spec - 1) : 0; if (f >= 0) close(f); sig.spec[n > 0 ? n : 0] = 0;
    if (sscanf(sig.spec, "%d %255s", &sig.mhz, sig.path) != 2) return;
    if ((sig.f = open(sig.path, O_RDONLY | O_NONBLOCK | O_CLOEXEC)) < 0) { say("signal %s: %s", sig.path, strerror(errno)); return; }
    fstat(sig.f, &s); sig.file = S_ISREG(s.st_mode); uint8_t h[64]; for (int k = 0, t = 0; k < 64 && t < 500; t++) { ssize_t r = read(sig.f, h + k, 64 - (size_t)k); if (r > 0) k += (int)r; else usleep(10000); if (k == 64) t = 1000; }
    uint32_t rate; memcpy(&rate, h + 8, 4); sig.four = h[17] == 4; if (memcmp(h, "FIQ1", 4) || (rate != 15360000 && (rate != 27000000 || h[17] != 1)) || (h[17] != 1 && h[17] != 4)) { say("signal %s: not 15.36 million samples a second (or 27, one antenna) with a FIQ1 header", sig.path); close(sig.f); sig.f = -1; return; }
    sig.wide = rate == 27000000; say("signal %s on %d MHz, %s", sig.path, sig.mhz, sig.four ? "four antennas" : "one antenna");
}
static int air_read(void *d, size_t n) {
    for (size_t k = 0, idle = 0; k < n;) { ssize_t r = read(sig.f, (char *)d + k, n - k); if (r > 0) { k += (size_t)r; idle = 0; } else if (!r && sig.file) { if (lseek(sig.f, 64, SEEK_SET) != 64 || idle++) return -1; } else { struct pollfd p = { sig.f, POLLIN, 0 }; if (idle++ > 10) return -1; if (!r || poll(&p, 1, 50) < 0) usleep(20000); } }
    return 0;
}
static int8_t s8(int v) { return (int8_t)(v > 127 ? 127 : v < -127 ? -127 : v); }
/* n samples of all four antennas as the radio hears them on its channel with its gain; the biggest value */
static int listen_now(int8_t *o, int n, int wide, int ants) {      /* wide: OpenOFDM's 27 million samples a second, their middle half a MHz above the channel */
    static int8_t x[4000 * 8]; static uint32_t ph, seed = 1; const int d = sig.f >= 0 && sig.wide == wide ? sig.mhz - mhz() : 99, hear = abs(d) < 9 && !air_read(x, (size_t)n * (sig.four ? 8 : 2)); const int g = (int8_t)(*cell(GAIN) >> 24); int peak = 0;
    static const float A[4] = { .65f, .8f, 1, .5f }; const float v = powf(10, (float)(g - 10) / 20); const int nz = (int)(128 * (v * 1.1f + .5f) / 16);
    if (hear && (d || wide)) for (int i = 0, w = sig.four ? 4 : 1; i < n; i++) { ph += (uint32_t)(int32_t)((wide ? (d - .5) / 27 : d / 15.36) * 4294967296.); const int c = turnwave[(ph >> 22) + 256 & 1023], s = turnwave[ph >> 22]; for (int a = 0; a < w; a++) { int8_t *z = x + 2 * (i * w + a); const int re = z[0] * c - z[1] * s, im = z[0] * s + z[1] * c; z[0] = s8(re >> 14); z[1] = s8(im >> 14); } }
    for (int a = 0; a < 4; a++) if (ants >> a & 1) { seed = seed * 1664525u + 1013904223u; const signed char *q = noise + (seed >> 8) % (sizeof noise - 8000); const int k = hear ? (int)(256 * v * (sig.four ? 1 : A[a])) : 0, w = sig.four ? 4 : 1, b = sig.four ? a : 0;
        for (int i = 0; i < 2 * n; i++) { const int j = (i >> 1) * 2 * w + 2 * b + (i & 1), y = s8((k ? x[j] * k >> 8 : 0) + (q[i] * nz + 64 >> 7)); o[(i >> 1) * 8 + 2 * a + (i & 1)] = (int8_t)y; if (abs(y) > peak) peak = abs(y); } }
    return peak;
}
static void breathe(double *due, double len, int patient) {          /* not faster than the real one, and not before the processor is free */
    double t = now(); *due += len; if (*due < t - .05) *due = t; if (*due > t) usleep((useconds_t)((*due - t) * 1e6));
    for (int i = 0; patient && i < 200; i++) { static char b[16384]; int f = open("/proc/stat", O_RDONLY | O_CLOEXEC); ssize_t n = f >= 0 ? read(f, b, sizeof b - 1) : 0; if (f >= 0) close(f); b[n > 0 ? n : 0] = 0; const char *r = strstr(b, "procs_running "); if (!r || atoi(r + 14) <= 1) return; usleep(1500); }
}

/* ---- the radio's program with a mod's hook ---- */
#define OUT 0x8b
struct req { uint32_t magic, cmd, a[4]; }; struct rsp { uint32_t magic, cmd, status, len; }; struct frame { uint32_t magic; uint16_t seq; uint8_t fmt, shift; uint16_t n, peak; uint32_t lost; };
static int reply(int t, uint32_t cmd, uint32_t st, const void *d, uint32_t n) { const struct rsp r = { 0x494a444f, cmd, st, n }; return give(t, 11, &r, sizeof r) || (n && give(t, 11, d, n)) ? -1 : 0; }
static int report, proved, kept, row;                 /* how long the report is, in bytes */
static void stream(int t, const struct req *q) {
    static uint8_t b[70000]; static int8_t x[65536 * 8 / 8 * 8]; static uint8_t phase[256][256]; static uint16_t seq; static double due; static int armed; const uint32_t fl = q->a[3], frames = q->a[0] & 0xffff ? q->a[0] & 0xffff : 256, four = (q->a[1] & 255) == 15;     /* above them Analog 0.9 tells where the picture's fields are */
    /* The report after a request is 14 words for older mods (Analog to 0.4, Falcon) and 18 for Analog 0.9, and nobody says which. 0.9 shows itself by what it asks; else a stream that is begun anew without having been closed, before a third request, was the wrong guess */
    if ((fl & 0x200000 && q->a[2] == 2016) || q->a[0] >> 16 || q->a[1] >> 8) report = 72, proved = 1; else if (!(fl & 2)) { if (kept && !proved) report ^= 72 ^ 56; row = 0; } if (++row >= 3) proved = 1; kept = fl & 4;
    if (fl & 0x200000 && q->a[2] == 2016) { const struct rsp no = { 0x494a444f, 15, 0, 72 }; const uint32_t z[18] = { 0x53505149 }; kept = 0; if (!give(t, 11, &no, sizeof no)) give(t, 11, z, sizeof z); return; }     /* 0.9 asks the radio's second core to combine the antennas: "it does not answer", the mod then does it itself */
   
    uint32_t n = q->a[2] ? q->a[2] : 32752;
    if (!phase[0][1]) for (int i = 0; i < 256; i++) for (int j = 0; j < 256; j++) phase[i][j] = (uint8_t)lrint(atan2((int8_t)j + .5, (int8_t)i + .5) * 128 / M_PI);
    const int wide = !!(fl & 0x40400000), fmt = wide ? 9 : fl & 1 ? 2 : four && fl & 0x80 ? 4 : four && fl & 0x40 ? 3 : 1, size = fmt == 4 ? 8 : fmt == 3 ? 2 : 1, pre = fmt == 3 ? 4 : 0; if (fmt == 4 && n > 3966) n = 3966; if (n > 65520 / (unsigned)size) n = 65520 / (unsigned)size;
    const double rate = wide ? 27e6 : 15.36e6; if (wide) n = n > 21152 ? 21152 : n & ~1u;
    uint32_t tot = wide ? n * 3 / 2 + 16 : (n * (unsigned)size + (unsigned)pre + 16) & ~1023u; if (tot < 1024) tot = 1024; if (!wide) n = (tot - 16 - (unsigned)pre) / (unsigned)size; const uint32_t len = wide ? tot : n * (unsigned)size + (unsigned)pre + 16; const int cont = fl & 2 && armed; uint32_t st[18] = { 0x53505149 }; if (!cont) due = now();
    const struct rsp r = { 0x494a444f, 15, n | (unsigned)fmt << 16 | (unsigned)cont << 24, frames * len + (unsigned)report }; armed = 0; air_open(); state("%s, %d MHz, gain %d dB\n", LIFE[life], mhz(), (int8_t)(*cell(GAIN) >> 24)); if (give(t, 11, &r, sizeof r)) return;
    static double t0; static uint64_t done, sent; if (!cont) { t0 = now(); done = sent = 0; }
    for (uint32_t i = 0; i < frames; i++) {
        struct frame *h = (struct frame *)b; int peak = 0; uint8_t *p = b + 16 + pre; const int s8x4 = fmt == 4;
        for (uint32_t k = 0; k < n; k += 3966) { const int m = (int)(n - k < 3966 ? n - k : 3966); int8_t *y = s8x4 ? (int8_t *)p : x; const int z = listen_now(y, m, wide, fmt == 4 ? 15 : fmt == 3 ? 6 : 4);        /* only the antennas that are asked for: it saves time */ if (z > peak) peak = z; if (!s8x4) for (int j = 0; j < m; j++) { const uint8_t *w = (uint8_t *)y + j * 8; const uint32_t o = k + (uint32_t)j; if (wide) { const int8_t a = (int8_t)(w[4]) >> 2, c = (int8_t)(w[5]) >> 2; const uint32_t v = (uint32_t)(a & 63) | (uint32_t)(c & 63) << 6; uint8_t *z = p + o / 2 * 3; if (o & 1) { z[1] |= (uint8_t)(v << 4); z[2] = (uint8_t)(v >> 4); } else { z[0] = (uint8_t)v; z[1] = (uint8_t)(v >> 8); } } else if (fmt == 1) p[o] = phase[w[4]][w[5]]; else if (fmt == 3) { p[2 * o] = phase[w[2]][w[3]]; p[2 * o + 1] = phase[w[4]][w[5]]; } else p[o] = (uint8_t)((w[4] >> 4) | (w[5] & 0xf0)); } }
        *h = (struct frame){ 0x31505149, seq++, (uint8_t)(fmt | (fmt == 3 ? 1 << 4 : fmt == 1 && four ? 2 << 4 : 0)), (uint8_t)(wide ? 8 : fl & 0x100000 ? 100 + (int8_t)(*cell(GAIN) >> 24) : 0), (uint16_t)n, (uint16_t)(s8x4 ? peak : peak * 64), 0 }; if (fmt == 3) { p[-4] = 2; p[-3] = h->shift; p[-2] = 1; p[-1] = 0; }
        breathe(&due, n / rate, sent > 1100000);        /* the first 70 ms go at once: a search listens to 65 channels for that long */ if (give(t, 11, b, len)) return; st[1]++; st[2] += n; done += n; sent += n;
        if (now() - t0 > 4) { char s[64]; int f = open(DIR "/speed", O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644); if (f >= 0) { (void)!write(f, s, (size_t)snprintf(s, sizeof s, "%.0f\n", rate * (now() - t0) / (double)done)); close(f); } t0 = now(); done = 0; }
    }
    st[4] = (uint32_t)(n * frames / (rate / 1000)); st[7] = 400000; armed = fl & 4; give(t, 11, st, (size_t)report);
}
static void hooked(int t) {
    double up = now(); int late = 0; report = 56; proved = kept = row = 0;
    while (t == turn) {
        struct box *m = take(t, 100); if (!late && now() - up > .3) { pthread_mutex_lock(&mu); words(RUNNING, sizeof RUNNING / sizeof *RUNNING); *cell(TUNED) = 0x0a00; pthread_mutex_unlock(&mu); late = 1; } if (!m) continue;
        const struct req *q = (const struct req *)m->b; if (m->ep != 11 || m->len < sizeof *q || q->magic != 0x494a444f) { free(m); continue; }
        if (q->cmd == 1) { const uint32_t i[8] = { (uint32_t)(now() * 1000) }; reply(t, 1, 3, i, sizeof i);        /* 3: the version of the hook's language, which OpenOFDM asks for */ }
        else if (q->cmd == 4) { const uint32_t n = q->a[1] < 1 << 20 ? q->a[1] : 1 << 20; uint8_t *d = malloc(n + 1); pthread_mutex_lock(&mu); for (uint32_t i = 0; i < n; i++) d[i] = n > 65536 ? 0 : peek(q->a[0] + i); pthread_mutex_unlock(&mu); reply(t, 4, 0, d, n); free(d); }
        else if (q->cmd == 8) { uint32_t n = q->a[0]; const uint32_t *w = (const uint32_t *)(q + 1); if (n > 64 || m->len < sizeof *q + n * 8) n = 0; pthread_mutex_lock(&mu); for (uint32_t i = 0; i < n; i++) { *cell(w[2 * i]) = w[2 * i + 1]; if (w[2 * i] == SCAN) *cell(TUNED) = w[2 * i + 1] & 0xffff; } pthread_mutex_unlock(&mu); reply(t, 8, n, NULL, 0); }
        else if (q->cmd == 9) { const uint32_t c = q->a[0] & 0xffff; uint32_t r[2] = { c, 1 }; if (c < 2284 || c > 2284 + 505) { r[0] = 0xe0000002; reply(t, 9, r[0], r, 4); } else { pthread_mutex_lock(&mu); *cell(TUNED) = c; pthread_mutex_unlock(&mu); say("tuned to %d MHz", mhz()); reply(t, 9, 0, r, 8); } }
        else if (q->cmd == 15) stream(t, q);
        else if (q->cmd == 14) { const uint32_t v = 0x00040a00; pthread_mutex_lock(&mu); *cell(SCAN) = v; pthread_mutex_unlock(&mu); reply(t, 14, 0, &v, 4); }
        else reply(t, q->cmd, 0xdead0001, NULL, 0);
        free(m);
    }
}

#include "moonlight.h"
/* ---- the lives, one after the other ---- */
static int rom(int t) {                                 /* 1 when the first boot loader is there */
    uint32_t want = 0, sum = 0, got = 0, add = 0; int step = 0; uint32_t w = 0;
    while (t == turn) {
        struct box *m = take(t, 1000); if (!m) { char v[PROP_VALUE_MAX] = ""; static double idle; if (step) continue; if (!idle) idle = now(); __system_property_get("init.svc.dji_sdrs_agent", v); if (strcmp(v, "running")) idle = now(); else if (now() - idle > 2) { idle = 0; return 2; } continue; }      /* DJI's service loads the radio itself */
        if (step == 0 && m->len == 4) { give(t, 1, "D", 1); step = 1; }
        else if (step == 1 && m->len == 16) { uint32_t h[4]; memcpy(h, m->b, 16); want = h[1]; sum = h[2]; if (h[0] == 0x7c2a5242 && h[3] == h[0] + h[1] + h[2]) { give(t, 1, "J", 1); step = 2; } else { say("boot ROM: a bad header"); give(t, 1, "E", 1); } }
        else if (step == 2) { for (uint32_t i = 0; i < m->len; i++, got++) { w |= (uint32_t)m->b[i] << 8 * (got & 3); if ((got & 3) == 3) { add += w; w = 0; } } if (got >= want) { free(m); if (add != sum) { say("boot ROM: the boot loader's sum is wrong"); give(t, 1, "E", 1); return 0; } give(t, 1, "I", 1); return 1; } }
        free(m);
    }
    return 0;
}
static int fastboot(int t) {                            /* 1 when the radio starts */
    uint32_t want = 0, got = 0; put("\r\nemulator boot loader\r\n] ");
    while (t == turn) {
        struct box *m = take(t, 200); if (own) { free(m); return 2; } if (!m) continue; m->b[m->len] = 0; const char *c = (const char *)m->b; int go = 0;
        if (want) { const uint32_t k = m->len < want - got ? m->len : want - got; memcpy(loaded + got, m->b, k); if ((got += k) == want) { pthread_mutex_lock(&mu); loaded_n = got; pthread_mutex_unlock(&mu); want = 0; give(t, 1, "OKAY", 4); } }
        else if (!strncmp(c, "download:", 9)) { want = (uint32_t)strtoul(c + 9, NULL, 16); got = 0; char r[20]; if (!want || want > 1 << 24) { want = 0; give(t, 1, "FAILsize", 8); } else { loaded_n = 0; loaded = realloc(loaded, want); snprintf(r, sizeof r, "DATA%08x", want); give(t, 1, r, 12); } }
        else if (!strncmp(c, "flash:", 6)) { const char *n = c + 6; if (!strcmp(n, "modem-sparrow-ap")) { pthread_mutex_lock(&mu); words(FIRMWARE, sizeof FIRMWARE / sizeof *FIRMWARE); pthread_mutex_unlock(&mu); go = peek(0x6110bcc9) != 0x57; } else if (!strcmp(n, "modem-sparrow-dsp")) go = peek(0x6110bcca) == 6; if (!loaded_n) give(t, 1, "FAILno data", 11); else give(t, 1, "OKAY", 4); }
        else give(t, 1, "FAILunknown command", 19);
        free(m); if (go) return 1;
    }
    return 0;
}
/* a mod may write "0" and then "1" with the same open file: the kernel's own file takes the second for the new value, in this one it lands behind the first. The last digit counts, then the file is put right */
static int pin(void) { char c[8] = "1"; int f = open(RESET, O_RDWR | O_CLOEXEC); ssize_t n = f >= 0 ? pread(f, c, 7, 0) : 0; int v = 1, k = 0; for (ssize_t i = 0; i < n; i++) if (c[i] == '0' || c[i] == '1') { v = c[i] - '0'; k++; } if (k > 1) { c[0] = (char)('0' + v); c[1] = '\n'; ftruncate(f, 0); pwrite(f, c, 2, 0); } if (f >= 0) close(f); return v; }
static volatile int resets;
static void *lives(void *arg) {
    (void)arg; int next = STOCK, seen = resets;
    for (;;) {
        if (seen != resets || !pin()) { unplug(); life = OFF; seen = resets; state("%s\n", LIFE[0]); while (!pin()) usleep(20000); usleep(250000); if (seen != resets) continue; next = ROM; pthread_mutex_lock(&mu); own = 0; awake = 0; forget(); pthread_mutex_unlock(&mu); }
        if (plug(next)) { sleep(2); continue; } const int t = turn; int r; if (seen != resets) continue;
        if (next == ROM) { r = rom(t); if (seen != resets) continue; next = r == 2 ? STOCK : r ? FASTBOOT : ROM; usleep(100000); }
        else if (next == FASTBOOT) { r = fastboot(t); if (seen != resets) continue; if (r == 2) { say("a mod starts its own radio program"); next = OWN; } else if (r) { const int hook = *cell(0x898) == (HOOK | 1) && *cell(HOOK); say("the radio starts %s", hook ? "with a mod's receiver" : "without a hook"); next = hook ? HOOKED : STOCK; } usleep(100000); }
        else if (next == HOOKED) hooked(t); else if (next == OWN) bridge(t); else while (t == turn) { struct box *m = take(t, 5000); free(m); }
    }
}
int main(void) {
    signal(SIGPIPE, SIG_IGN); pthread_condattr_t ca; pthread_condattr_init(&ca); pthread_condattr_setclock(&ca, CLOCK_MONOTONIC); pthread_cond_init(&cv, &ca); mkdir(DIR, 0755); (void)doing;
    { char m[8] = ""; int f = open("/system/etc/g3/model", O_RDONLY | O_CLOEXEC); if (f >= 0) { (void)!read(f, m, 7); close(f); } if (strncmp(m, "g3", 2)) return 0; }      /* the other models have their radio wired differently */
    if (access(VHCI "/attach", F_OK)) { say("no pretend USB host in this kernel, so no radio"); return 0; }
    uint32_t r = 12345; for (size_t i = 0; i < sizeof noise; i++) { float s = 0; for (int k = 0; k < 6; k++) { r = r * 1664525u + 1013904223u; s += (float)(r >> 16) / 65536 - .5f; } noise[i] = (signed char)lrintf(s * 1.414f * 16); } for (int i = 0; i < 1024; i++) turnwave[i] = (int16_t)lrint(16384 * sin(i * M_PI / 512));
    tty = posix_openpt(O_RDWR | O_NOCTTY | O_CLOEXEC); grantpt(tty); unlockpt(tty); char p[64]; if (!ptsname_r(tty, p, sizeof p)) { slave = open(p, O_RDWR | O_NOCTTY | O_CLOEXEC); struct termios t; tcgetattr(slave, &t); cfmakeraw(&t); tcsetattr(slave, TCSANOW, &t); unlink("/dev/ttyS1"); symlink(p, "/dev/ttyS1"); }
    pthread_t t; pthread_create(&t, NULL, console, NULL); const int in = inotify_init1(IN_CLOEXEC | IN_NONBLOCK); inotify_add_watch(in, RESET, IN_MODIFY); pthread_create(&t, NULL, lives, NULL);
    for (;;) { char b[4096]; struct pollfd q = { in, POLLIN, 0 }; if (poll(&q, 1, -1) > 0 && read(in, b, sizeof b) > 0) { pin(); while (read(in, b, sizeof b) > 0) ; resets++; pthread_mutex_lock(&mu); turn++; pthread_cond_broadcast(&cv); pthread_mutex_unlock(&mu); } }
}
