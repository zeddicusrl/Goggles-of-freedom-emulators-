/* The outside of the pretend goggles, in one program: starts the pretend computer (init), draws the goggles' screen, a picture from the PC and the buttons,
 * turns keys and mouse into the goggles' own dial and buttons, answers as the two receiver processors (serial lines), and gives the PC a command line. SPDX: MIT */
#define _GNU_SOURCE
#include "gfx.h"
#include "hw.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/mount.h>
#include <sys/prctl.h>
#include <sys/reboot.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/sysmacros.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec + (double)t.tv_nsec / 1e9; }
static hw_t *hw; static char model[16] = "goggle"; static int ascent, sbc;      /* ascent: also true for AVATAR-SBC-VRX, whose program works the same way: a screen with see-through dots, a d-pad */
static void put(const char *p, const char *f, ...) { char b[256]; va_list a; va_start(a, f); int n = vsnprintf(b, sizeof b, f, a); va_end(a); int d = open(p, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0666); if (d >= 0) { (void)!write(d, b, (size_t)n); close(d); } }
static void *map(const char *p, size_t n) { int f = open(p, O_RDWR | O_CREAT | O_CLOEXEC, 0666); if (ftruncate(f, (off_t)n)) return 0; void *m = mmap(0, n, PROT_READ | PROT_WRITE, MAP_SHARED, f, 0); close(f); return m == MAP_FAILED ? 0 : m; }
static void setup(void) { if (!(hw = map(HW_PATH, sizeof *hw))) exit(1); int f = open("/etc/model", O_RDONLY); if (f >= 0) { ssize_t n = read(f, model, sizeof model - 1); if (n > 0) { model[n] = 0; model[strcspn(model, "\n")] = 0; } close(f); } sbc = !strcmp(model, "avatar-sbc"); ascent = sbc || !strcmp(model, "ascent"); }
static int findblk(const char *serial, char *path) {
    for (int i = 0; i < 26; i++) { char p[64], n[32] = ""; snprintf(p, sizeof p, "/realsys/block/vd%c/serial", 'a' + i); int f = open(p, O_RDONLY | O_CLOEXEC); if (f < 0) continue; ssize_t k = read(f, n, sizeof n - 1); close(f); if (k < 0 || strncmp(n, serial, strlen(serial))) continue; sprintf(path, "/realdev/vd%c", 'a' + i); return 1; }
    return 0;
}

/* ------------------------------------------------ the two receiver processors (DM5680) on serial lines: 0 as the program numbers them: 0 is /dev/ttyS2 (flight data), 1 is /dev/ttyS1 (right button) */
static int uart[2] = { -1, -1 }; static pthread_mutex_t ulock[2] = { PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER };
/* the radio chip's number for channels R1-R8, E1, F1, F2, F4, L1-L8 (dm6302.c) */
static const uint32_t CH[20] = { 0x3741, 0x379D, 0x37FA, 0x3856, 0x38B3, 0x390F, 0x396C, 0x39C8, 0x38DF, 0x3938, 0x3840, 0x38A4, 0x3574, 0x35D2, 0x3631, 0x368F, 0x36ED, 0x374C, 0x37AA, 0x3809 };
static const char *const CN[20] = { "R1", "R2", "R3", "R4", "R5", "R6", "R7", "R8", "E1", "F1", "F2", "F4", "L1", "L2", "L3", "L4", "L5", "L6", "L7", "L8" };
static int tuned(void) { return hw->signal && (hw->channel == 0 || hw->spi[3][0x120] == hw->channel); }
static void say(int s, int cmd, const uint8_t *d, int n) { uint8_t b[256] = { 0xcc, 0x33, (uint8_t)(n + 1), (uint8_t)cmd }; memcpy(b + 4, d, (size_t)n); pthread_mutex_lock(&ulock[s]); (void)!write(uart[s], b, (size_t)n + 4); pthread_mutex_unlock(&ulock[s]); }
static void *receiver(void *arg) {
    const int s = (int)(intptr_t)arg; uint8_t b[256]; int n = 0;
    for (;;) {
        uint8_t c; if (read(uart[s], &c, 1) != 1) { usleep(20000); continue; }
        if ((n == 0 && c != 0xaa) || (n == 1 && c != 0x55)) { n = 0; continue; }
        b[n++] = c; if (n < 4 || n < 3 + b[2]) continue; n = 0; const int on = tuned();
        if (b[3] == 0x01) say(s, 1, (uint8_t[]){ 0x15 }, 1);
        else if (b[3] == 0x11) say(s, 0x11, (uint8_t[]){ (uint8_t)on }, 1);
        else if (b[3] == 0x12) { uint8_t r = on ? 0x0a : 0xa0; say(s, 0x12, (uint8_t[]){ r, r, (uint8_t)(on ? 0xff : 0), (uint8_t)on, (uint8_t)(r + r + (on ? 0xff : 0) + on) }, 5); }
        else if (b[3] == 0x14) say(s, 0x14, (uint8_t[]){ 1, 0x10, 0, 0x11 }, 4);
        else if (b[3] == 0x19) say(s, 0x19, (uint8_t[]){ 0 }, 1);
        else if (b[3] == 0x03) hw->beep = b[4];
    }
    return 0;
}
/* the text of a flight controller, as an HDZero transmitter passes it on */
static uint8_t crc8(uint8_t c, uint8_t d) { c ^= d; for (int i = 0; i < 8; i++) c = (uint8_t)(c & 128 ? c << 1 ^ 0xd5 : c << 1); return c; }
static void frame(int index, const uint8_t *d, int n) {
    uint8_t f[96] = { 0x56, 0x80, (uint8_t)index, (uint8_t)n }, a = 0, c = 0; memcpy(f + 4, d, (size_t)n); for (int i = 0; i < n + 4; i++) { a ^= f[i]; c = crc8(c, f[i]); }
    f[n + 4] = a; f[n + 5] = c; say(0, 0x15, f, n + 6);
}
static void row(int y, int x, const char *t) {
    uint8_t d[64] = { 0 }; int n = 7, k = 0; for (int i = 0; t[i] && x + i < 50 && k < 40; i++) if (t[i] != ' ') { d[(x + i) >> 3] |= (uint8_t)(1 << ((x + i) & 7)); d[n++] = (uint8_t)t[i]; k++; }
    n += (k + 7) / 8; frame(1 << 5 | y, d, n);
}
static void *flight(void *a) {
    const double t0 = now(); int lq = 0; (void)a;
    for (int k = 0;; k++) {
        usleep(125000); if (!tuned() || uart[0] < 0) continue;
        frame(0xff, (uint8_t[]){ 0x99, 'B', 'T', 'F', 'L', (uint8_t)++lq, 0x84, 0, 0x10, 1, 1, 0x55 }, 12);
        if (!hw->osd) { if (hw->osd == 0 && k % 4 == 0) for (int y = 0; y < 18; y += 1) if ((k / 4) % 18 == y) row(y, 0, ""); continue; }
        const int t = (int)(now() - t0), mv = 1650 - t % 300; char s[60];
        switch (k % 5) { case 0: row(1, 17, "EMULATOR TEST"); break; case 1: case 2: snprintf(s, sizeof s, "\x90%d.%02dV                             \x9c%02d:%02d", mv / 100, mv % 100, t / 60 % 100, t % 60); row(15, 3, s); break; case 3: row(9, 24, "\x72\x73\x74"); break; case 4: row(16, 20, t % 20 < 4 ? "ANGLE" : "ACRO "); break; }
    }
    return 0;
}

/* ------------------------------------------------ the goggles' own dial and buttons */
static int dial = -1, knob = -1;
static int uinp(const char *name, int rel, const int *keys) {
    int f = open("/realdev/uinput", O_WRONLY | O_NONBLOCK | O_CLOEXEC); if (f < 0) return -1; ioctl(f, UI_SET_EVBIT, EV_SYN);
    if (rel) { ioctl(f, UI_SET_EVBIT, EV_REL); ioctl(f, UI_SET_RELBIT, REL_Y); }
    if (keys) { ioctl(f, UI_SET_EVBIT, EV_KEY); ioctl(f, UI_SET_EVBIT, EV_REP); for (; *keys; keys++) ioctl(f, UI_SET_KEYBIT, *keys); }
    struct uinput_setup u = { .id = { BUS_HOST, 1, 1, 1 } }; snprintf(u.name, sizeof u.name, "%s", name); ioctl(f, UI_DEV_SETUP, &u); ioctl(f, UI_DEV_CREATE); return f;
}
static void node(const char *name, int k) {                 /* the program sees only these devices, as event0, event1 */
    for (int t = 0; t < 100; t++, usleep(20000)) for (int i = 0; i < 32; i++) {
        char p[80], n[80] = "", q[40]; snprintf(p, sizeof p, "/realsys/class/input/event%d/device/name", i); int f = open(p, O_RDONLY); if (f < 0) continue; ssize_t l = read(f, n, sizeof n - 1); close(f); if (l <= 0) continue; n[strcspn(n, "\n")] = 0; if (strcmp(n, name)) continue;
        struct stat s; snprintf(p, sizeof p, "/realdev/input/event%d", i); if (stat(p, &s)) continue; snprintf(q, sizeof q, "/dev/input/event%d", k); unlink(q); mknod(q, S_IFCHR | 0666, s.st_rdev); return; }
}
static void ev(int f, int type, int code, int v) { struct input_event e[2] = { { .type = (uint16_t)type, .code = (uint16_t)code, .value = v }, { .type = EV_SYN } }; (void)!write(f, e, sizeof e); }

/* ------------------------------------------------ buttons beside the picture, laid out for 320 x 720 */
enum { A_UP, A_DOWN, A_PRESS, A_RIGHT, A_LEFTB, A_OK, A_BACK, A_PAIR, A_N };
typedef struct { int x, y, w, h, act, key, key2; const char *t; } btn_t;
static const btn_t HZ[] = { { 60, 60, 200, 62, A_UP, KEY_UP, 0, "Dial up" }, { 60, 130, 200, 76, A_PRESS, KEY_ENTER, KEY_KPENTER, "Press the dial" }, { 60, 214, 200, 62, A_DOWN, KEY_DOWN, 0, "Dial down" }, { 60, 300, 200, 56, A_RIGHT, KEY_SPACE, KEY_R, "Right button" }, { 0 } },
    AS[] = { { 110, 48, 100, 58, A_UP, KEY_UP, 0, "Up" }, { 8, 112, 96, 66, A_LEFTB, KEY_LEFT, 0, "Left" }, { 110, 112, 100, 66, A_OK, KEY_ENTER, KEY_KPENTER, "OK" }, { 216, 112, 96, 66, A_RIGHT, KEY_RIGHT, 0, "Right" }, { 110, 184, 100, 58, A_DOWN, KEY_DOWN, 0, "Down" }, { 8, 256, 304, 50, A_BACK, KEY_ESC, KEY_BACKSPACE, "Back" }, { 8, 312, 148, 50, A_PRESS, KEY_SPACE, KEY_R, "Record" }, { 164, 312, 148, 50, A_PAIR, KEY_L, 0, "Pair" }, { 0 } },
    SB[] = { { 110, 48, 100, 58, A_UP, KEY_UP, 0, "Up" }, { 8, 112, 96, 66, A_LEFTB, KEY_LEFT, 0, "Left" }, { 110, 112, 100, 66, A_OK, KEY_ENTER, KEY_KPENTER, "OK" }, { 216, 112, 96, 66, A_RIGHT, KEY_RIGHT, 0, "Right" }, { 110, 184, 100, 58, A_DOWN, KEY_DOWN, 0, "Down" }, { 8, 256, 304, 50, A_BACK, KEY_ESC, KEY_BACKSPACE, "Back" }, { 8, 312, 304, 50, A_PRESS, KEY_SPACE, KEY_R, "Record" }, { 0 } };
static const btn_t *B; static int held[8], sw, sh, pw, st; static double rdown; static volatile int redraw = 1; static cv_t strip;
/* the Ascent's keys: millivolts on the key chip, as in fpvOS's bsp/ascent_panel.hpp (gnd401) */
static const int AK[A_N] = { [A_UP] = 800, [A_DOWN] = 1600, [A_PRESS] = 400, [A_RIGHT] = 1200, [A_LEFTB] = 1000, [A_OK] = 1400, [A_BACK] = 600, [A_PAIR] = 1800 }; static double kdown; static int krel;
static void akey(int mv) { const int w = ((mv * 256 + 1650) / 3300) << 4; hw->i2c[1][0x54][0] = (uint8_t)(w >> 8); hw->i2c[1][0x54][1] = (uint8_t)w; }
static void act(int a, int v) {
    if (sbc) { static const int K[A_N] = { KEY_UP, KEY_DOWN, KEY_RECORD, KEY_RIGHT, KEY_LEFT, KEY_ENTER, KEY_BACK, 0 }; ev(knob, EV_KEY, K[a], v); return; }
    if (ascent) { if (v) { akey(AK[a]); kdown = now(); krel = 0; } else krel = 1; return; }
    if (a == A_UP || a == A_DOWN) { if (v) ev(dial, EV_REL, REL_Y, a == A_UP ? -1 : 1); }
    else if (a == A_PRESS) ev(knob, EV_KEY, KEY_ENTER, v);
    else if (v) rdown = now(); else if (rdown > 0) { rdown = 0; say(1, 0x20, (uint8_t[]){ 0 }, 1); }
}
static const char *const *KEYS_; static const char *const KH[] = { "Keys", "", "Up, Down", "turn the dial", "Enter", "press the dial", "hold Enter", "menu / picture", "Space", "right button", "Ctrl+Alt+G", "free the mouse", "", "", "Mouse", "", "Wheel", "turn the dial", "Click", "the buttons", 0 }, *const KA[] = { "Keys", "", "Arrow keys", "move", "Enter", "OK", "Esc", "back", "Space", "record", "L", "pair", "Ctrl+Alt+G", "free the mouse", 0 }, *const KS[] = { "Keys", "", "Arrow keys", "move", "Enter", "OK, open menu", "Esc", "back", "Space", "record", "Ctrl+Alt+G", "free the mouse", 0 };
static void strip_draw(void) {
    const float k = (float)strip.h / 720; const font_t *f = k > 1.3f ? &F25 : &F17; cv_t *c = &strip; for (int i = 0; i < c->w * c->h; i++) c->p[i] = 0xff24272bu;
#define N(v) ((int)((float)(v) * k))
    g_mid(c, f, N(160), N(18), sbc ? "AVATAR-SBC-VRX" : ascent ? "Ascent goggles" : !strcmp(model, "boxpro") ? "HDZero BoxPro" : !strcmp(model, "goggle2") ? "HDZero Goggle 2" : "HDZero Goggle", 0xffffffffu);
    for (int i = 0; B[i].t; i++) { const btn_t *b = &B[i]; g_box(c, N(b->x), N(b->y), N(b->w), N(b->h), 14 * k, held[i] ? 0xffb08c00u : 0xff3b4046u); g_mid(c, f, N(b->x + b->w / 2), N(b->y + b->h / 2) - f->h / 2, b->t, 0xffffffffu); }
    int y = ascent ? 384 : 380; for (const char *const *s = KEYS_; *s; s += 2) { if (!**s) { y += 8; continue; } const int t = !*s[1]; g_text(c, f, N(16), N(y), s[0], t ? 0xffffcc00u : 0xffffffffu); g_text(c, f, N(140), N(y), s[1], 0xffb4bcc3u); y += 23; }
    static const char *const foot[] = { "This tests programs and menus.", "It has no radio and can't show", "heat. It is no proof that", "something is safe on real goggles." }; y = 626; for (int i = 0; i < 4; i++, y += 21) g_text(c, f, N(16), N(y), foot[i], 0xff8d959cu);
}
static int input(const char *part) { for (int i = 0; i < 20; i++) { char p[64], n[80] = ""; snprintf(p, sizeof p, "/realdev/input/event%d", i); int f = open(p, O_RDONLY | O_NONBLOCK | O_CLOEXEC); if (f < 0) continue; ioctl(f, EVIOCGNAME(sizeof n - 1), n); if (strstr(n, part)) { ioctl(f, EVIOCGRAB, 1); return f; } close(f); } return -1; }
static void push(int i, int v) { if (held[i] == v) return; held[i] = v; redraw = 1; act(B[i].act, v); }
static void *inputs(void *a) {
    struct pollfd f[2] = { { -1, POLLIN, 0 }, { -1, POLLIN, 0 } }; int tx = 0, ty = 0, mouse = -1; (void)a;
    for (;;) {
        if (f[0].fd < 0) f[0].fd = input("Tablet"); if (f[1].fd < 0) f[1].fd = input("Keyboard");
        poll(f, 2, 50); struct input_event e;
        if (rdown > 0 && now() - rdown > .8) { rdown = 0; say(1, 0x20, (uint8_t[]){ 1 }, 1); }                  /* the receiver tells short from long itself */
        if (krel && now() - kdown > .2) { akey(0); krel = 0; }
        while (f[1].fd >= 0 && read(f[1].fd, &e, sizeof e) == sizeof e) if (e.type == EV_KEY) for (int i = 0; B[i].t; i++) if (e.code && (e.code == B[i].key || e.code == B[i].key2)) { if (e.value == 2) { if (!ascent && B[i].act <= A_DOWN) act(B[i].act, 1); } else push(i, e.value); }
        while (f[0].fd >= 0 && read(f[0].fd, &e, sizeof e) == sizeof e) {
            if (e.type == EV_ABS && e.code == ABS_X) tx = (int)((int64_t)e.value * sw / 32768); else if (e.type == EV_ABS && e.code == ABS_Y) ty = (int)((int64_t)e.value * sh / 32768);
            else if (e.type == EV_REL && e.code == REL_WHEEL && e.value) { const int b = e.value > 0 ? A_UP : A_DOWN; act(b, 1); act(b, 0); }
            else if (e.type == EV_KEY && e.code == BTN_LEFT) {
                if (e.value) { const int x = (tx - pw) * 720 / sh, y = ty * 720 / sh; mouse = -1; for (int i = 0; B[i].t; i++) if (x >= B[i].x && x < B[i].x + B[i].w && y >= B[i].y && y < B[i].y + B[i].h) mouse = i; if (mouse >= 0) push(mouse, 1); }
                else if (mouse >= 0) { push(mouse, 0); mouse = -1; }
            }
        }
    }
    return 0;
}

/* ------------------------------------------------ a picture from the PC (live.py): the pretend disk LIVE. Reading its beginning waits for the next message */
typedef struct { uint32_t magic, kind, w, h, dw, dh, len, num; } msg_t;
static uint8_t pic[2][1920 * 1080 * 3 + 4096] __attribute__((aligned(4096))); static volatile uint32_t pf, pn, pdrawn; static volatile int pw_[2], ph_[2], pdw[2], pdh[2], have;
static void *live(void *a) {
    char p[40]; (void)a; if (!findblk("LIVE", p)) return 0; int d = open(p, O_RDONLY | O_DIRECT | O_CLOEXEC); static uint8_t h[4096] __attribute__((aligned(4096))); double last = 0;
    for (;;) {
        if (pread(d, h, sizeof h, 0) != sizeof h) { have = 0; hw->signal = 0; usleep(500000); continue; }
        msg_t m; memcpy(&m, h, sizeof m); if (m.magic != 0x564c3347) { usleep(500000); continue; }
        if (m.kind == 1 && m.w >= 2 && m.h >= 2 && m.w <= 1920 && m.h <= 1080 && m.dw >= 2 && m.dh >= 2 && m.dw <= 1920 && m.dh <= 1080 && m.len == m.w * m.h * 3) {
            const uint32_t k = !pf; size_t n = (m.len + 4095) & ~4095ul, g = 0; while (g < n) { ssize_t r = pread(d, pic[k] + g, n - g, (off_t)((1 << 20) + g)); if (r <= 0) break; g += (size_t)r; } if (g < n) continue;
            pw_[k] = (int)m.w; ph_[k] = (int)m.h; pdw[k] = (int)m.dw; pdh[k] = (int)m.dh; __sync_synchronize(); pf = k; have = 1; hw->signal = 1; last = now(); hw->pics++; const uint32_t q = ++pn; for (int i = 0; i < 60 && (int32_t)(pdrawn - q) < 0; i++) usleep(2000);
        } else if (m.kind == 2) { have = 0; hw->signal = 0; pn++; }
        else if (now() - last > 5 && have) { have = 0; hw->signal = 0; pn++; }
    }
    return 0;
}

/* ------------------------------------------------ drawing */
#define KEY_ 0x7f7f7fu                                       /* what the FPGA leaves out over video: the goggles' own background colour */
#define MIX(p, q, t) ((((((p) & 0xff00ff) * (256 - (t)) + ((q) & 0xff00ff) * (t)) >> 8) & 0xff00ff) | (((((p) & 0xff00) * (256 - (t)) + ((q) & 0xff00) * (t)) >> 8) & 0xff00))
static uint32_t vrow[2560];
/* the picture's place in the window: in the middle, or where the program has put it. cx, cw: what is cut off at the sides */
static void place(uint32_t k, int *X, int *Y, int *W, int *H, int *cx, int *cw) {
    float x = (float)(1920 - pdw[k]) / 2, y = (float)(1080 - pdh[k]) / 2, w = (float)pdw[k], h = (float)pdh[k], l = 0, r = 1920;
    if (sbc && hw->at[2] && hw->at[5]) { const float ax = (float)hw->at[0], ay = (float)hw->at[1], aw = (float)hw->at[2], ah = (float)hw->at[3], sx = (float)hw->at[4], sw_ = (float)hw->at[5]; l = ax; r = ax + aw;
        if (hw->at[5] == 720) { const float f = aw / w > ah / h ? aw / w : ah / h; w *= f; h *= f; x = ax + (aw - w) / 2; y = ay + (ah - h) / 2; } else { const float f = aw / sw_; x = ax + (x / 1.5f - sx) * f; w = w / 1.5f * f; y = ay + y * ah / 1080; h = h * ah / 1080; } }      /* 720: an analog picture, which fills its place; what is too wide is cut off */
    const float f = (float)pw / 1920; *X = (int)(x * f); *W = (int)(w * f); *Y = (int)(y * f); *H = (int)(h * f); *cx = (int)(l * f); *cw = (int)(r * f);
}
static void video_row(int y) {
    int X, Y, W, H, cx, cw; const uint32_t k = pf; const int w = pw_[k], h = ph_[k]; place(k, &X, &Y, &W, &H, &cx, &cw); memset(vrow, 0, (size_t)pw * 4);
    if (y < Y || y >= Y + H || !W) return; int fy = (int)(((int64_t)(y - Y) * 2 + 1) * h * 128 / H) - 128; if (fy < 0) fy = 0; int a = fy >> 8, t = fy & 255; if (a >= h - 1) { a = h - 1; t = 0; }
    const uint8_t *p = pic[k] + (size_t)a * (size_t)w * 3, *q = t ? p + w * 3 : p; const int step = w * 65536 / W; int fx = step / 2 - 32768;
    for (int x = 0; x < W && X + x < cw; x++, fx += step) { if (X + x < cx) continue; int f = fx < 0 ? 0 : fx, i = f >> 16, u = f >> 8 & 255; if (i >= w - 1) { i = w - 1; u = 0; } const uint8_t *c = p + i * 3, *e = q + i * 3; const int n = u ? 3 : 0;
        uint32_t A = (uint32_t)(c[0] << 16 | c[1] << 8 | c[2]), C = (uint32_t)(e[0] << 16 | e[1] << 8 | e[2]); if (u) { uint32_t b = (uint32_t)(c[n] << 16 | c[n + 1] << 8 | c[n + 2]), g = (uint32_t)(e[n] << 16 | e[n + 1] << 8 | e[n + 2]); A = MIX(A, b, (uint32_t)u); C = MIX(C, g, (uint32_t)u); } vrow[X + x] = t ? MIX(A, C, (uint32_t)t) : A; }
}
static inline uint32_t over(uint32_t s, uint32_t v) {        /* one dot of the goggles over the video */
    if (!hw->alpha) return (s & 0xffffff) == KEY_ ? v : s & 0xffffff; const uint32_t a = s >> 24; if (a == 255) return s & 0xffffff; if (!a) return v; if (hw->alpha == 2) { const uint32_t m = 256 - a - (a >> 7); return (s & 0xffffff) + ((((v & 0xff00ff) * m) >> 8) & 0xff00ff) + ((((v & 0xff00) * m) >> 8) & 0xff00); } return MIX(v, s, a + (a >> 7)); }
static int alive(void) { static double at; static int r = 1; if (now() - at < 1) return r; at = now(); r = 0; DIR *d = opendir("/proc"); struct dirent *e; while (d && (e = readdir(d))) { if (*e->d_name < '1' || *e->d_name > '9') continue; char p[300], n[20] = ""; snprintf(p, sizeof p, "/proc/%s/comm", e->d_name); int f = open(p, O_RDONLY); if (f < 0) continue; (void)!read(f, n, sizeof n - 1); close(f); if (!strncmp(n, sbc ? "view\n" : ascent ? "kestrel" : "HDZGOGGLE", sbc ? 5 : 7)) { r = 1; break; } } if (d) closedir(d); return r; }
static void panel(void) {
    int fb = -1; while ((fb = open("/realdev/fb0", O_RDWR)) < 0) usleep(100000);
    struct fb_var_screeninfo v; struct fb_fix_screeninfo fx; ioctl(fb, FBIOGET_VSCREENINFO, &v); ioctl(fb, FBIOGET_FSCREENINFO, &fx); ioctl(fb, FBIOPAN_DISPLAY, &v);
    sw = (int)v.xres; sh = (int)v.yres; pw = sh * 16 / 9; if (pw > sw) pw = sw; st = sw - pw; B = sbc ? SB : ascent ? AS : HZ; KEYS_ = sbc ? KS : ascent ? KA : KH; if (st) strip = (cv_t){ malloc((size_t)st * (size_t)sh * 4), st, sh };
    uint8_t *m = calloc(1, fx.line_length * (size_t)sh), *ch = calloc(1, (size_t)sh + 1); uint32_t *s = map(FB_PATH, FB_LEN), *was = calloc(1, FB_LEN); uint32_t seen = hw->pushes, vs = pn; int lw = 0, vlast = -1, dead = 0; cv_t note = { malloc((size_t)pw * 60 * 4), pw, 60 };
    pthread_t t; pthread_create(&t, 0, inputs, 0); pthread_create(&t, 0, live, 0); if (!ascent) { pthread_create(&t, 0, receiver, (void *)0); pthread_create(&t, 0, receiver, (void *)1); pthread_create(&t, 0, flight, 0); }
    for (;;) {
        const int src = hw->i2c[1][0x64][0x8c], on = ascent ? (int)hw->video : hw->i2c[1][0x64][0x20] && src && hw->pushes, pics = on && have && (ascent || src != 1 || tuned()), mode = on | pics << 1 | src << 2; static uint32_t spot[6]; const int moved = sbc && memcmp(spot, (const void *)(uintptr_t)hw->at, sizeof spot); if (moved) memcpy(spot, (const void *)(uintptr_t)hw->at, sizeof spot); const int d = now() > 12 && !alive();
        const uint32_t n = hw->pushes, q = pn; int all = moved || mode != vlast || (pics && q != vs) || d != dead || lw != (int)hw->w; if (n == seen && !all && !redraw) { usleep(4000); continue; } vlast = mode; vs = q; dead = d;
        const int w = hw->w ? (int)hw->w : 1920, h = hw->h ? (int)hw->h : 1080; if (n != seen || all) {
            static uint8_t diff[1300]; for (int y = 0; y < h; y++) { diff[y] = (uint8_t)(all || memcmp(s + y * w, was + y * w, (size_t)w * 4)); if (diff[y]) memcpy(was + y * w, s + y * w, (size_t)w * 4); } diff[h] = 0;
            const int step = w * 65536 / pw, own = w == pw && h == sh;
            for (int y = 0; y < sh; y++) {
                int fy = (int)(((int64_t)y * 2 + 1) * h * 128 / sh) - 128; if (fy < 0) fy = 0; int a = fy >> 8; uint32_t ty = (uint32_t)fy & 255; if (a >= h - 1) { a = h - 1; ty = 0; } if (!diff[a] && !(ty && diff[a + 1])) continue; ch[y] = 1;
                uint32_t *o = (uint32_t *)(void *)(m + (size_t)y * fx.line_length); const uint32_t *p = was + a * w, *r = ty ? p + w : p; if (on) { if (pics) video_row(y); else memset(vrow, 0, (size_t)pw * 4); }
                if (own) { if (!on) memcpy(o, p, (size_t)pw * 4); else for (int x = 0; x < pw; x++) o[x] = over(p[x], vrow[x]); continue; }
                int f = step / 2 - 32768; for (int x = 0; x < pw; x++, f += step) { const int i0 = f < 0 ? 0 : f >> 16, i = i0 >= w - 1 ? w - 1 : i0, j = i < w - 1 ? i + 1 : i; const uint32_t u = f < 0 ? 0 : (uint32_t)f >> 8 & 255; uint32_t A = p[i], C = p[j], D = r[i], E = r[j];
                    if (on) { A = over(A, vrow[x]); C = over(C, vrow[x]); D = over(D, vrow[x]); E = over(E, vrow[x]); } if (A == C && A == D && A == E) { o[x] = A; continue; } o[x] = MIX(MIX(A, C, u), MIX(D, E, u), ty); }
            }
            if (d) { for (int i = 0; i < pw * 60; i++) note.p[i] = 0xff7a1010u; g_mid(&note, &F25, pw / 2, 18, "The goggles' program has stopped. Type: cut  to start again, or: log  to see why.", 0xffffffffu); for (int y = 0; y < 60; y++) { memcpy(m + (size_t)y * fx.line_length, note.p + y * pw, (size_t)pw * 4); ch[y] = 1; } }
            seen = n; hw->shown = n; pdrawn = q; lw = (int)hw->w;
        }
        if (redraw && st) { redraw = 0; strip_draw(); for (int y = 0; y < sh; y++) { memcpy(m + (size_t)y * fx.line_length + pw * 4, strip.p + y * st, (size_t)st * 4); ch[y] = 1; } } redraw = 0;
        for (int a = 0, b; a < sh; a = b + 1) { for (b = a; ch[b]; b++) ch[b] = 0; if (b > a) (void)!pwrite(fb, m + (size_t)a * fx.line_length, (size_t)(b - a) * fx.line_length, (off_t)a * fx.line_length); }
    }
}

/* ------------------------------------------------ the PC's command line: "<seconds> <command>" in, output and "\x01<exit>\n" back */
static void out(int fd, const char *p, size_t n) { while (n) { ssize_t w = write(fd, p, n); if (w <= 0) { usleep(1000); continue; } p += w; n -= (size_t)w; } }
static void shell(void) {
    int c = open("/realdev/hvc0", O_RDWR | O_CLOEXEC); struct termios t; tcgetattr(c, &t); cfmakeraw(&t); tcsetattr(c, TCSANOW, &t); static char line[65536]; size_t n = 0; out(c, "\x02", 1);
    for (;;) {
        char ch; if (read(c, &ch, 1) != 1) { usleep(100000); continue; } if (ch != '\n') { if (n < sizeof line - 1) line[n++] = ch; continue; }
        line[n] = 0; n = 0; char *cmd; double lim = strtod(line, &cmd); if (*cmd) cmd++; int p[2]; pipe2(p, O_CLOEXEC); pid_t pid = fork();
        if (!pid) { setsid(); int nul = open("/dev/null", O_RDONLY); dup2(nul, 0); dup2(p[1], 1); dup2(p[1], 2); execl("/bin/sh", "sh", "-c", cmd, (char *)NULL); _exit(127); }
        close(p[1]); double end = now() + lim; char b[8192]; int s = 0, done = 0;
        for (;;) { struct pollfd f = { p[0], POLLIN, 0 }; int r = poll(&f, 1, 50); if (r > 0) { ssize_t k = read(p[0], b, sizeof b); if (k > 0) { out(c, b, (size_t)k); continue; } } if (!done && waitpid(pid, &s, WNOHANG) == pid) { done = 1; continue; } if (done) break; if (now() > end) { kill(-pid, SIGKILL); waitpid(pid, &s, 0); s = 124 << 8; break; } }
        close(p[0]); int k = snprintf(b, sizeof b, "\x01%d\n", WIFSIGNALED(s) ? 128 + WTERMSIG(s) : WEXITSTATUS(s)); out(c, b, (size_t)k);
    }
}

/* ------------------------------------------------ settings of the pretend world: hz set battery 7.9 | channel R4 | osd on | move on | temp 45 */
static void battery(double v) { hw->battery = (uint32_t)(v * 1000); const int n = (int)((v * 1000 - 270) / 6.5 + .5); hw->i2c[1][0x64][0x12] = (uint8_t)n; hw->i2c[1][0x64][0x13] = (uint8_t)(n >> 8); put("/run/battery", "%d\n", (int)(v * 1000)); put("/sys/class/hwmon/hwmon0/in0_input", "%d\n", (int)(v * 1000)); }
static int set(int c, char **v) {
    if (c < 2) return 1; const int on = !strcasecmp(v[1], "on") || !strcasecmp(v[1], "yes"); setup();
    if (!strcmp(v[0], "battery")) battery(atof(v[1])); else if (!strcmp(v[0], "osd")) hw->osd = (uint32_t)on; else if (!strcmp(v[0], "move")) hw->moving = (uint32_t)on; else if (!strcmp(v[0], "temp")) { put("/sys/class/hwmon/hwmon0/temp1_input", "%d\n", atoi(v[1]) * 1000); if (sbc) put("/sys/class/thermal/thermal_zone0/temp", "%d\n", atoi(v[1]) * 1000); for (int i = 0; i < 4; i++) { char p[80]; snprintf(p, sizeof p, "/sys/bus/iio/devices/iio:device%d/in_voltage0_raw", i); put(p, "%d\n", atoi(v[1]) * 10); } }
    else if (!strcmp(v[0], "channel")) { for (int i = 0; i < 20; i++) if (!strcasecmp(v[1], CN[i])) { hw->channel = CH[i]; hw->vtx = (uint32_t)i; return 0; } if (!strcasecmp(v[1], "any")) { hw->channel = 0; return 0; } return 1; } else return 1;
    return 0;
}

/* ------------------------------------------------ start */
static pid_t run(const char *const *a, const char *log) { pid_t p = fork(); if (p) return p; setsid(); if (log) { int f = open(log, O_WRONLY | O_CREAT | O_TRUNC, 0666); dup2(f, 1); dup2(f, 2); } execv(a[0], (char *const *)(uintptr_t)a); _exit(127); }
#define RUN(log, ...) run((const char *const[]){ __VA_ARGS__, NULL }, log)
static void sysnode(const char *n, int ma, int mi) { char p[40]; snprintf(p, sizeof p, "/dev/%s", n); mknod(p, S_IFCHR | 0666, makedev((unsigned)ma, (unsigned)mi)); chmod(p, 0666); }
static void init_(void) {
    umask(0); static const char *const dirs[] = { "/proc", "/sys", "/realsys", "/dev", "/realdev", "/run", "/tmp", "/mnt", "/mnt/app", "/mnt/extsd", "/mnt/UDISK", "/root", "/var", 0 }; for (int i = 0; dirs[i]; i++) mkdir(dirs[i], 0755);
    mount("proc", "/proc", "proc", 0, 0); mount("sys", "/realsys", "sysfs", 0, 0); mount("dev", "/realdev", "devtmpfs", 0, 0); mount("tmp", "/dev", "tmpfs", 0, "mode=755"); mount("tmp", "/run", "tmpfs", 0, 0); mount("tmp", "/tmp", "tmpfs", 0, 0); mount("tmp", "/sys", "tmpfs", 0, 0);
    mkdir("/dev/pts", 0755); mkdir("/dev/shm", 0777); mkdir("/dev/input", 0755); mount("pts", "/dev/pts", "devpts", 0, "mode=666,ptmxmode=666"); mount("shm", "/dev/shm", "tmpfs", 0, "size=200m");
    sysnode("null", 1, 3); sysnode("zero", 1, 5); sysnode("full", 1, 7); sysnode("random", 1, 8); sysnode("urandom", 1, 9); sysnode("tty", 5, 0); sysnode("console", 5, 1); (void)!symlink("pts/ptmx", "/dev/ptmx"); (void)!symlink("/proc/self/fd", "/dev/fd"); for (int i = 1; i < 4; i++) { char p[20]; snprintf(p, sizeof p, "/dev/i2c-%d", i); put(p, ""); } put("/dev/fb0", "");
    FILE *f = fopen("/lib/modules/order", "r"); char l[200]; while (f && fgets(l, sizeof l, f)) { l[strcspn(l, "\r\n")] = 0; if (!*l) continue; char p[260]; snprintf(p, sizeof p, "/lib/modules/%s", l); int d = open(p, O_RDONLY | O_CLOEXEC); if (d < 0 || syscall(SYS_finit_module, d, "", 4)) printf("module %s: %m\n", l); if (d >= 0) close(d); } if (f) fclose(f);
    f = fopen("/proc/cmdline", "r"); static char cmd[4096]; (void)!fgets(cmd, sizeof cmd, f); fclose(f); char *q = strstr(cmd, "hz.time="); if (q) { struct timespec t = { atoll(q + 8), 0 }; clock_settime(CLOCK_REALTIME, &t); }
    put("/proc/sys/kernel/printk", "3 4 1 3"); setup(); hw->w = 1920; hw->h = 1080; hw->channel = CH[0]; hw->spi[6][0xff0] = 0x18;
    put("/dev/rtc", "");
    /* files of chips that have a driver of their own on the goggles */
    RUN(0, "/bin/mkdir", "-p", "/sys/class/gpio", "/sys/class/sunxi_dump", "/sys/bus/iio/devices/iio:device0", "/sys/bus/iio/devices/iio:device1", "/sys/bus/iio/devices/iio:device2", "/sys/bus/iio/devices/iio:device3", "/sys/class/hwmon/hwmon0", "/sys/class/thermal/thermal_zone0"); wait(0);
    static const int gp[] = { 128, 129, 130, 131, 132, 133, 134, 136, 224, 228, 258, 0 }; for (int i = 0; gp[i]; i++) { char p[80]; snprintf(p, sizeof p, "/sys/class/gpio/gpio%d", gp[i]); mkdir(p, 0755); strcat(p, "/value"); put(p, gp[i] == 136 ? "1\n" : "0\n"); strcpy(strrchr(p, '/'), "/direction"); put(p, "in\n"); } put("/sys/class/gpio/export", "");
    char *t[] = { "temp", "38" }; set(2, t); battery(8.0);
    char d[40]; if (findblk("APP", d) && mount(d, "/mnt/app", "ext4", MS_NOATIME, "")) printf("app disk: %m\n");
    if (findblk("SDCARD", d)) { struct stat s; stat(d, &s); mknod("/dev/mmcblk0", S_IFBLK | 0666, s.st_rdev); if (mount(d, "/mnt/extsd", "vfat", MS_NOATIME, "umask=0000")) printf("sd card: %m\n"); }
    if (findblk("SDFILES", d)) { RUN("/tmp/sdfiles.log", "/bin/tar", "-xof", d, "-C", "/mnt/extsd"); wait(0); }
    if (sbc) { put("/sys/class/thermal/thermal_zone0/type", "cpul_thermal_zone\n"); static const int k[] = { KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_ENTER, KEY_BACK, KEY_RECORD, 0 }; knob = uinp("receiver buttons", 0, k); node("receiver buttons", 0); }
    else if (ascent) { put("/sys/class/hwmon/hwmon0/name", "ar9311_temp\n"); }
    else { static const int k[] = { KEY_ENTER, 0 }; dial = uinp("goggles dial", 1, 0); knob = uinp("goggles button", 0, k); node("goggles dial", 0); node("goggles button", 1);
        for (int i = 0; i < 3; i++) { int a = posix_openpt(O_RDWR | O_NOCTTY | O_CLOEXEC); grantpt(a); unlockpt(a); struct termios r; tcgetattr(a, &r); cfmakeraw(&r); tcsetattr(a, TCSANOW, &r); char p[20]; snprintf(p, sizeof p, "/dev/ttyS%d", i + 1); (void)!symlink(ptsname(a), p); int keep = open(p, O_RDWR | O_NOCTTY | O_CLOEXEC); (void)keep; if (i < 2) uart[!i] = a; } }
    setenv("PATH", "/usr/local/bin:/bin:/sbin:/usr/bin:/usr/sbin", 1); setenv("HOME", "/root", 1);
    if (!fork()) { prctl(PR_SET_NAME, "hz-panel"); panel(); } if (!fork()) { prctl(PR_SET_NAME, "hz-shell"); shell(); }
    if (!strstr(cmd, "hz.nostart")) RUN("/tmp/goggles.log", "/bin/sh", "/etc/start.sh");
    for (;;) { if (wait(0) < 0) usleep(200000); }
}
int main(int c, char **v) {
    const char *n = strrchr(v[0], '/'); n = n ? n + 1 : v[0]; signal(SIGPIPE, SIG_IGN);
    if (getpid() == 1) init_();
    if (!strcmp(n, "dispw")) { setup(); for (int i = 1; i < c; i++) if (!strncmp(v[i], "1080p", 5)) { hw->w = 1920; hw->h = 1080; } else if (!strncmp(v[i], "720p", 4)) { hw->w = 1280; hw->h = 720; } return 0; }
    if (!strcmp(n, "aww") || !strcmp(n, "insmod") || !strcmp(n, "fw_setenv")) return 0;
    if (c > 2 && !strcmp(v[1], "set")) return set(c - 2, v + 2);
    if (c > 1 && !strcmp(v[1], "off")) { char d[40]; if (findblk("SDOUT", d)) { sync(); RUN("/tmp/sdout.log", "/bin/tar", "-cf", d, "-C", "/mnt/extsd", "."); wait(0); } umount2("/mnt/extsd", MNT_DETACH); umount2("/mnt/app", MNT_DETACH); sync(); reboot(RB_POWER_OFF); }
    return 1;
}
