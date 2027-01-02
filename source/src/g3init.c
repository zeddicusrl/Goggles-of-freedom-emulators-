/* g3init: the emulator's stand-in for DJI's init and boot scripts. PID 1 on a real arm64 Linux kernel.
 *
 * Real here: the kernel, ext4 partitions (/vendor read-only until remounted, /data, /cache, /blackbox), processes,
 * signals, Android's property area and property service protocol (bionic's own client code talks to it), and an rc
 * parser for what Tinkerglass's boot.rc uses.
 * Imitated from Tinkerglass's documents: DJI's start order, the saved command in /cache/upgrade_test that is read,
 * deleted and run about 11 s after the stock menu started, and the check of boot-critical /vendor files.
 * Everything it notices goes to the kernel log as "g3: ..." (the host reads it from the serial console). */
#define _GNU_SOURCE
#include <ctype.h>
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include "buttons.h"
#include <linux/uinput.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mount.h>
#include <sys/reboot.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/sysmacros.h>
#include <sys/system_properties.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static int g_kmsg = -1;
static void say(const char *fmt, ...) {
    char b[900]; va_list ap; va_start(ap, fmt);
    int n = snprintf(b, sizeof b, "<4>g3: "); n += vsnprintf(b + n, sizeof b - (size_t)n - 2, fmt, ap); va_end(ap);
    if (n > (int)sizeof b - 2) n = sizeof b - 2;
    b[n++] = '\n';
    if (g_kmsg < 0) g_kmsg = open("/dev/kmsg", O_WRONLY | O_CLOEXEC);
    (void)!write(g_kmsg >= 0 ? g_kmsg : 2, b, (size_t)n);
}
static double up(void) { struct timespec t; clock_gettime(CLOCK_BOOTTIME, &t); return t.tv_sec + t.tv_nsec / 1e9; }
static void put(const char *p, const char *s) { int fd = open(p, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644); if (fd >= 0) { (void)!write(fd, s, strlen(s)); close(fd); } }
static long get(const char *p, char *b, size_t n) { int fd = open(p, O_RDONLY | O_CLOEXEC); if (fd < 0) return -1; size_t l = 0; ssize_t r; while (l < n - 1 && (r = read(fd, b + l, n - 1 - l)) > 0) l += (size_t)r; close(fd); b[l] = 0; return (long)l; }

/* ---- properties ---- */
static int (*sp_init)(void), (*sp_add)(const char *, unsigned, const char *, unsigned), (*sp_update)(prop_info *, const char *, unsigned);
static void property_info_file(void) {
    /* bionic's serialized property contexts (format 1): one context, one type, a root node that matches everything */
    uint32_t f[64]; memset(f, 0, sizeof f); uint8_t *b = (uint8_t *)f;
    const char *ctx = "u:object_r:default_prop:s0", *type = "string";
    uint32_t strs = 128;
    f[0] = 1; f[1] = 1;                                 /* versions */
    f[3] = 24; f[4] = 32; f[5] = 40;                    /* contexts, types, root node */
    f[6] = 1; f[7] = strs;                              /* contexts: count, offset */
    f[8] = 1; f[9] = strs + 32;                         /* types: count, offset */
    f[10] = 72;                                         /* root: its property entry */
    f[18] = strs + 48; f[19] = 0; f[20] = 0; f[21] = 0; /* entry: name, length, context 0, type 0 */
    strcpy((char *)b + strs, ctx); strcpy((char *)b + strs + 32, type); strcpy((char *)b + strs + 48, "root");
    f[2] = sizeof f;
    int fd = open("/dev/__properties__/property_info", O_WRONLY | O_CREAT | O_TRUNC, 0444);
    (void)!write(fd, f, sizeof f); close(fd);
}
static int prop_put(const char *n, const char *v) {
    size_t nl = strlen(n), vl = strlen(v);
    if (!nl || (vl >= PROP_VALUE_MAX && strncmp(n, "ro.", 3))) return -1;
    prop_info *pi = (prop_info *)__system_property_find(n);
    if (pi) return !strncmp(n, "ro.", 3) ? -1 : sp_update(pi, v, (unsigned)vl);
    return sp_add(n, (unsigned)nl, v, (unsigned)vl);
}
static void prop_get(const char *n, char *v) { v[0] = 0; __system_property_get(n, v); }

/* ---- rc ---- */
#define MAXS 32
#define MAXA 64
typedef struct { char name[64], args[512]; int oneshot, disabled, restart; pid_t pid; double at; int fails; } svc_t;
typedef struct { char prop[128], val[96]; char *cmd[96]; int n; char from[96]; } act_t;
static svc_t S[MAXS]; static int ns;
static act_t A[MAXA]; static int na;
static int g_down;                                      /* 1 power off, 2 reboot */

static svc_t *svc(const char *n) { for (int i = 0; i < ns; i++) if (!strcmp(S[i].name, n)) return &S[i]; return NULL; }
static void svc_state(svc_t *s, const char *st) { char p[96]; snprintf(p, sizeof p, "init.svc.%s", s->name); prop_put(p, st); }
static void svc_start(svc_t *s) {
    if (s->pid) return;
    char a[512], *v[32]; int n = 0; snprintf(a, sizeof a, "%s", s->args);
    for (char *p = strtok(a, " \t"); p && n < 31; p = strtok(NULL, " \t")) v[n++] = p;
    v[n] = NULL;
    if (!n || access(v[0], X_OK)) { say("service %s: cannot run %s: %s", s->name, n ? v[0] : "?", strerror(errno)); return; }
    pid_t p = fork();
    if (!p) {
        setsid(); sigset_t e; sigemptyset(&e); sigprocmask(SIG_SETMASK, &e, NULL);
        for (int i = 1; i < 32; i++) signal(i, SIG_DFL);
        int fd = open("/dev/null", O_RDWR); dup2(fd, 0);
        int out = open("/tmp/services.log", O_WRONLY | O_CREAT | O_APPEND, 0644); if (out < 0) out = fd;
        dup2(out, 1); dup2(out, 2); if (out > 2) close(out); if (fd > 2 && fd != out) close(fd);
        umask(077);                                     /* as DJI's init has it (Tinkerglass's architecture.md) */
        execv(v[0], v); _exit(127);
    }
    s->pid = p; s->at = up(); s->restart = 0; svc_state(s, "running"); say("service %s started (pid %d)", s->name, p);
}
static void svc_stop(svc_t *s) {
    s->restart = 0; s->disabled = 1;
    if (!s->pid) { svc_state(s, "stopped"); return; }
    say("service %s: stop", s->name); svc_state(s, "stopping"); kill(-s->pid, SIGKILL); kill(s->pid, SIGKILL);
}
static void rc_parse(const char *path) {
    static char b[65536];
    if (get(path, b, sizeof b) <= 0) { say("loadrc %s: %s", path, strerror(errno)); return; }
    svc_t *s = NULL; act_t *a = NULL; int nsv = 0, nac = 0;
    for (char *save, *l = strtok_r(b, "\n", &save); l; l = strtok_r(NULL, "\n", &save)) {
        while (isspace((unsigned char)*l)) l++;
        if (!*l || *l == '#') continue;
        char k[32] = ""; sscanf(l, "%31s", k);
        if (!strcmp(k, "service")) {
            char n[64]; int at = 0; sscanf(l, "service %63s %n", n, &at); a = NULL;
            if (svc(n)) { s = NULL; continue; }
            if (ns == MAXS) { say("rc: too many services"); return; }
            s = &S[ns++]; memset(s, 0, sizeof *s); snprintf(s->name, sizeof s->name, "%s", n); snprintf(s->args, sizeof s->args, "%s", l + at); nsv++;
        } else if (!strcmp(k, "on")) {
            char pr[256] = ""; s = NULL; a = NULL;
            if (sscanf(l, "on property:%255[^\n]", pr) != 1) { say("rc: trigger not imitated: %s", l); continue; }
            char *eq = strchr(pr, '='); if (!eq || na == MAXA) continue;
            *eq = 0; a = &A[na++]; memset(a, 0, sizeof *a); snprintf(a->prop, sizeof a->prop, "%s", pr); snprintf(a->val, sizeof a->val, "%s", eq + 1); snprintf(a->from, sizeof a->from, "%s", path); nac++;
        } else if (s) {
            if (!strcmp(k, "oneshot")) s->oneshot = 1; else if (!strcmp(k, "disabled")) s->disabled = 1;
            else if (strcmp(k, "user") && strcmp(k, "group")) say("rc: service option not imitated: %s", l);
        } else if (a && a->n < 96) a->cmd[a->n++] = strdup(l);
    }
    say("rc %s: %d services, %d actions", path, nsv, nac);
}
static void setprop(const char *n, const char *v);
#define N3_PATCHED "emulator stand-in: patched copy"
static int n3, n3_policy; static const char *rc_from = "";
/* a USB function that a program serves: this kernel has no USB device side, so its endpoints are named pipes (g3usb has the other ends). Tinkerglass's own (tgc...) get two, and only once tg-usbd had time to describe them; its placeholders have none */
static void usb_function(const char *name, const char *at) {
    char p[128]; snprintf(p, sizeof p, "%s/ep0", at); mkfifo(p, 0660); if (strncmp(name, "tgc", 3)) return;
    if (!fork()) { usleep(300000); for (int i = 1; i < 3; i++) { snprintf(p, sizeof p, "%s/ep%d", at, i); mkfifo(p, 0660); } _exit(0); }
}
static void rc_run(const char *c) {
    char b[512], *v[16] = { 0 }; int n = 0; snprintf(b, sizeof b, "%s", c);
    for (char *p = b; *p && n < 15;) {                  /* words, "quoted ones" too */
        while (isspace((unsigned char)*p)) p++;
        if (!*p) break;
        if (*p == '"') { v[n++] = ++p; while (*p && *p != '"') p++; } else { v[n++] = p; while (*p && !isspace((unsigned char)*p)) p++; }
        if (*p) *p++ = 0;
    }
    if (!n) return;
    char x[256] = "";
    if (n > 2 && !strncmp(v[2], "${", 2)) { v[2][strcspn(v[2], "}")] = 0; prop_get(v[2] + 2, x); v[2] = x; }
    int r = 0;
    if (!strcmp(v[0], "setprop") && n > 2) setprop(v[1], v[2]);
    else if (!strcmp(v[0], "start") && n > 1) { svc_t *s = svc(v[1]); if (s) svc_start(s); }
    else if (!strcmp(v[0], "stop") && n > 1) { svc_t *s = svc(v[1]); if (s) svc_stop(s); }
    else if (!strcmp(v[0], "mkdir") && n > 1) { r = mkdir(v[1], n > 2 ? (mode_t)strtol(v[2], 0, 8) : 0755); if (r && errno == EEXIST) r = 0; }
    else if (n3 && !strcmp(v[0], "copy") && n > 2) {      /* Goggles N3: init loads the patched copy of the goggles' own SELinux policy */
        char h[64] = ""; get(v[1], h, sizeof h); int ok = !strncmp(h, N3_PATCHED, strlen(N3_PATCHED));
        if (strcmp(v[2], "/sys/fs/selinux/load")) say("rc: command not imitated: %s", c); else if (!strncmp(rc_from, "/vendor", 7)) say("rc: a policy from an rc under /vendor is refused, as on the real ones"); else if (!ok) say("rc: %s is not a patched policy, not loaded", v[1]); else { n3_policy = 1; say("SELinux: patched policy loaded from %s", v[1]); }
    } else if (n3 && !strcmp(v[0], "write") && n > 2 && !strcmp(v[1], "/sys/fs/selinux/enforce")) { if (n3_policy) { put(v[1], v[2]); say("SELinux: enforce %s", v[2]); } else say("SELinux: enforce can't be written, the stock policy forbids it to everyone"); }
    else if (!strcmp(v[0], "write") && n > 2) { int fd = open(v[1], O_WRONLY | O_CREAT | O_CLOEXEC, 0600); r = fd < 0 ? -1 : write(fd, v[2], strlen(v[2])) < 0 ? -1 : 0; if (fd >= 0) close(fd); }
    else if (!strcmp(v[0], "rm") && n > 1) { r = unlink(v[1]); if (r && errno == ENOENT) r = 0; }
    else if (!strcmp(v[0], "symlink") && n > 2) r = symlink(v[1], v[2]);
    else if (!strcmp(v[0], "mount") && n > 3 && !strcmp(v[1], "functionfs")) usb_function(v[2], v[3]);
    else if (!strcmp(v[0], "mount") && n > 3) r = mount(v[2], v[3], v[1], 0, n > 4 ? v[4] : NULL);
    else if (!strcmp(v[0], "wait") && n > 1) { int t = (n > 2 ? atoi(v[2]) : 5) * 10; while (t-- > 0 && access(v[1], F_OK)) usleep(100000); }
    else { say("rc: command not imitated: %s", c); return; }
    if (r) say("rc: %s: %s", c, strerror(errno));
}
static void setprop(const char *n, const char *v) {
    if (!strcmp(n, "ctl.start") || !strcmp(n, "ctl.stop") || !strcmp(n, "ctl.restart")) {
        svc_t *s = svc(v);
        if (!s) { say("%s: no service %s", n, v); return; }
        if (n[4] == 's' && n[6] == 'a') { s->disabled = 0; svc_start(s); } else { svc_stop(s); if (n[4] == 'r') { s->disabled = 0; s->restart = 1; } }
        return;
    }
    if (!strcmp(n, "ctl.loadrc")) { rc_parse(v); return; }
    if (!strcmp(n, "sys.powerctl")) { say("power: %s", v); g_down = !strncmp(v, "reboot", 6) ? 2 : 1; return; }
    prop_put(n, v);
    for (int i = 0; i < na; i++)
        if (!strcmp(A[i].prop, n) && (!strcmp(A[i].val, v) || !strcmp(A[i].val, "*"))) for (int k = 0; k < A[i].n; k++) { rc_from = A[i].from; rc_run(A[i].cmd[k]); }
}
static int rd(int fd, void *p, size_t n) { size_t d = 0; while (d < n) { ssize_t r = read(fd, (char *)p + d, n - d); if (r <= 0) return -1; d += (size_t)r; } return 0; }
static void prop_request(int l) {
    int fd = accept4(l, NULL, NULL, SOCK_CLOEXEC); if (fd < 0) return;
    struct timeval tv = { 2, 0 }; setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    uint32_t cmd, len; char n[256] = "", v[4096] = "";
    if (rd(fd, &cmd, 4)) goto out;
    if (cmd == 0x00020001) {
        if (rd(fd, &len, 4) || len >= sizeof n || rd(fd, n, len)) goto out;
        n[len] = 0;
        if (rd(fd, &len, 4) || len >= sizeof v || rd(fd, v, len)) goto out;
        v[len] = 0; setprop(n, v); uint32_t ok = 0; (void)!write(fd, &ok, 4);
    } else if (cmd == 1) { if (!rd(fd, n, 32) && !rd(fd, v, 92)) { n[31] = v[91] = 0; setprop(n, v); } }
out: close(fd);
}

/* ---- the buttons: event0 (BACK, OK) and event3 (joystick) as on the goggles; the emulator's keyboard feeds them ---- */
#define MAXDEV 9
static int v2; static int g_keyfd[MAXDEV] = { -1, -1, -1, -1, -1, -1, -1, -1, -1 }, g2, pad2, ndev = 7;        /* g2: Goggles 2 or Integra; pad2: Goggles 2, with one button and a touchpad */
static const struct { int from, dev, code; } KEYS[] = { { KEY_ESC, 0, 158 }, { KEY_BACKSPACE, 0, 158 }, { KEY_ENTER, 0, 28 }, { KEY_UP, 3, 108 },
    { KEY_DOWN, 3, 103 }, { KEY_LEFT, 3, 106 }, { KEY_RIGHT, 3, 105 } };
static void axes(int fd, int lo, int hi, int slots) {
    const struct { int c, lo, hi; } ax[] = { { ABS_MT_SLOT, 0, slots - 1 }, { ABS_MT_POSITION_X, lo, hi }, { ABS_MT_POSITION_Y, lo, hi }, { ABS_MT_TRACKING_ID, 0, 65535 } };
    ioctl(fd, UI_SET_EVBIT, EV_ABS); ioctl(fd, UI_SET_KEYBIT, BTN_TOUCH);
    for (int k = 0; k < 4; k++) { struct uinput_abs_setup a = { .code = (uint16_t)ax[k].c, .absinfo = { .minimum = ax[k].lo, .maximum = ax[k].hi } }; ioctl(fd, UI_SET_ABSBIT, ax[k].c); ioctl(fd, UI_ABS_SETUP, &a); }
}
static void buttons_make(void) {
    static const char *const name2[] = { "gpio_keys", "g3-unused1", "g3-unused2", "g3-unused3", "g3-unused4", "g3-unused5", "g3-unused6", "cyttsp5_mt", "g3-mouse" }; if (pad2) ndev = 9; if (v2) ndev = 1;
    static const char *const name[] = { "gpio-keys", "g3-unused1", "g3-unused2", "omc_keys", "ext_touch", "ext_key", "wheel_keys" };      /* the last three: a motion controller; the mouse moves its pointer */
    for (int i = 0; i < ndev; i++) {
        int fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK | O_CLOEXEC); if (fd < 0) { say("uinput: %s", strerror(errno)); return; }
        ioctl(fd, UI_SET_EVBIT, EV_KEY);
        static const int cv[] = { 200, 205, 206, 207, 208, 209 }, c0[] = { 158, 28 }, c3[] = { 108, 103, 106, 105 };
        if (pad2) { if (i == 7) axes(fd, 0, PAD_MAX, 10); else if (i == 8) axes(fd, -10000, 10000, 2); else ioctl(fd, UI_SET_KEYBIT, i ? 240 : G2_BACK); }
        else if (v2) for (int k = 0; k < 6; k++) ioctl(fd, UI_SET_KEYBIT, cv[k]);
        else if (i == 0) for (int k = 0; k < 2; k++) ioctl(fd, UI_SET_KEYBIT, c0[k]);
        else if (i == 3) for (int k = 0; k < 4; k++) ioctl(fd, UI_SET_KEYBIT, c3[k]);
        else if (i == BT_TOUCH) {
            axes(fd, -10000, 10000, 2);
        } else if (i == BT_MOTION_KEY) ioctl(fd, UI_SET_KEYBIT, 158);
        else if (i == BT_WHEEL) { static const int cw[] = { 104, 109, 102, 107, 333, 335, 336 }; for (int k = 0; k < 7; k++) ioctl(fd, UI_SET_KEYBIT, cw[k]); }
        else ioctl(fd, UI_SET_KEYBIT, 240);
        struct uinput_setup u = { .id = { .bustype = BUS_VIRTUAL, .vendor = 1, .product = (uint16_t)(i + 1) } }; snprintf(u.name, sizeof u.name, "%s", (pad2 ? name2 : name)[i]);
        ioctl(fd, UI_DEV_SETUP, &u); if (ioctl(fd, UI_DEV_CREATE)) say("uinput create: %s", strerror(errno));
        g_keyfd[i] = fd;
    }
}
static void out(int d, int type, int code, int v) { struct input_event o = { .type = (uint16_t)type, .code = (uint16_t)code, .value = v }; if (d >= 0 && d < ndev) (void)!write(g_keyfd[d], &o, sizeof o); }
/* a finger's movements on Goggles 2's touchpad, as its driver reports them */
static void gesture(int g) {
    static int id = 1000; static const int dx[] = { 0, 1, 0, -1, 0, 0 }, dy[] = { -1, 0, 1, 0, 0, 0 }; const int n = g < G_TAP ? 6 : 1, len = 480; if (g < 0 || g > G_TWO) return;
    for (int s = 0; s <= (g == G_TWO); s++) { out(BT_PAD, EV_ABS, ABS_MT_SLOT, s); out(BT_PAD, EV_ABS, ABS_MT_TRACKING_ID, ++id & 0xffff); out(BT_PAD, EV_ABS, ABS_MT_POSITION_X, 660 - dx[g] * len / 2 + s * 250); out(BT_PAD, EV_ABS, ABS_MT_POSITION_Y, 660 - dy[g] * len / 2 + id % 3); }
    out(BT_PAD, EV_KEY, BTN_TOUCH, 1); out(BT_PAD, EV_SYN, 0, 0);
    for (int i = 1; i <= n; i++) { usleep(g < G_TAP ? 16000 : 60000); if (g < G_TAP) { out(BT_PAD, EV_ABS, ABS_MT_POSITION_X, 660 + dx[g] * (len * i / n - len / 2)); out(BT_PAD, EV_ABS, ABS_MT_POSITION_Y, 660 + dy[g] * (len * i / n - len / 2)); out(BT_PAD, EV_SYN, 0, 0); } }
    for (int s = g == G_TWO; s >= 0; s--) { out(BT_PAD, EV_ABS, ABS_MT_SLOT, s); out(BT_PAD, EV_ABS, ABS_MT_TRACKING_ID, -1); }
    out(BT_PAD, EV_KEY, BTN_TOUCH, 0); out(BT_PAD, EV_SYN, 0, 0);
}
static void *buttons_run(void *x) {
    (void)x; int fd = -1;
    while (fd < 0) {                                    /* the emulator's keyboard appears after ours */
        for (int i = ndev; i < 20 && fd < 0; i++) {
            char p[64], n[80] = ""; snprintf(p, sizeof p, "/dev/input/event%d", i); int f = open(p, O_RDONLY | O_CLOEXEC); if (f < 0) continue;
            ioctl(f, EVIOCGNAME(sizeof n - 1), n); if (strstr(n, "Keyboard")) fd = f; else close(f);
        }
        if (fd < 0) usleep(300000);
    }
    mkfifo(BT_PIPE, 0600); struct pollfd pf[2] = { { fd, POLLIN, 0 }, { open(BT_PIPE, O_RDWR | O_CLOEXEC), POLLIN, 0 } };
    struct input_event e; bt_t m;
    for (;;) {
        poll(pf, 2, -1);
        if (pf[1].revents && read(pf[1].fd, &m, sizeof m) == sizeof m) { if (m.dev == BT_GESTURE) { if (pad2) gesture(m.code); } else out(pad2 && m.dev == BT_TOUCH ? 8 : m.dev, m.type, m.code, m.value); }
        if (!pf[0].revents) continue; if (read(fd, &e, sizeof e) != sizeof e) return NULL;
        if (e.type != EV_KEY) continue;
        if (pad2) {
            static const int k2[] = { KEY_UP, KEY_RIGHT, KEY_DOWN, KEY_LEFT, KEY_ENTER }; for (int i = 0; i < 5; i++) if (e.value == 1 && e.code == k2[i]) gesture(i);
            if (e.value == 1 && e.code == KEY_TAB) gesture(G_TWO);
            if (e.code == KEY_SPACE && e.value != 2) {      /* a finger that rests on the touchpad */
                static int id = 30000; if (e.value) { out(BT_PAD, EV_ABS, ABS_MT_SLOT, 0); out(BT_PAD, EV_ABS, ABS_MT_TRACKING_ID, id++); out(BT_PAD, EV_ABS, ABS_MT_POSITION_X, 660); out(BT_PAD, EV_ABS, ABS_MT_POSITION_Y, 660 + id % 3); } else out(BT_PAD, EV_ABS, ABS_MT_TRACKING_ID, -1);
                out(BT_PAD, EV_KEY, BTN_TOUCH, e.value); out(BT_PAD, EV_SYN, 0, 0); }
            if ((e.code == KEY_ESC || e.code == KEY_BACKSPACE) && e.value != 2) { out(0, EV_KEY, G2_BACK, e.value); out(0, EV_SYN, 0, 0); }
            continue;
        }
        if (v2) {                                           /* everything on event0, with the codes that Tinker V2 reads */
            static const int kv[][2] = { { KEY_UP, 206 }, { KEY_DOWN, 205 }, { KEY_LEFT, 207 }, { KEY_RIGHT, 208 }, { KEY_ENTER, 209 }, { KEY_ESC, 200 }, { KEY_BACKSPACE, 200 } };
            if (e.value != 2) for (int i = 0; i < 7; i++) if (kv[i][0] == e.code) { out(0, EV_KEY, kv[i][1], e.value); out(0, EV_SYN, 0, 0); }
            continue;
        }
        for (size_t i = 0; i < sizeof KEYS / sizeof KEYS[0]; i++) if (KEYS[i].from == e.code) {
            struct input_event o[2] = { { .type = EV_KEY, .code = (uint16_t)KEYS[i].code, .value = e.value }, { .type = EV_SYN } };
            if (e.value != 2) (void)!write(g_keyfd[KEYS[i].dev], o, sizeof o);
        }
    }
}

/* ---- start-up ---- */
static void bind_children(const char *from, const char *to, const char *skip) {
    DIR *d = opendir(from); struct dirent *e; char a[512], b[512];
    while (d && (e = readdir(d))) {
        if (e->d_name[0] == '.' || (skip && !strcmp(e->d_name, skip))) continue;
        snprintf(a, sizeof a, "%s/%s", from, e->d_name); snprintf(b, sizeof b, "%s/%s", to, e->d_name);
        struct stat st; if (lstat(a, &st)) continue;
        if (S_ISLNK(st.st_mode)) { char t[512]; ssize_t n = readlink(a, t, sizeof t - 1); if (n > 0) { t[n] = 0; symlink(t, b); } continue; }
        if (S_ISDIR(st.st_mode)) mkdir(b, 0755); else close(open(b, O_CREAT | O_WRONLY, 0644));
        mount(a, b, NULL, MS_BIND | MS_REC, NULL);
    }
    if (d) closedir(d);
}
static void sys_make(void) {
    /* sysfs, plus the few goggles' files Tinkerglass and Analog look at */
    mkdir("/dev/g3", 0755); mkdir("/dev/g3/realsys", 0755);
    mount("sysfs", "/dev/g3/realsys", "sysfs", 0, 0);
    mount("tmpfs", "/sys", "tmpfs", 0, "mode=755");
    bind_children("/dev/g3/realsys", "/sys", "zz");
    umount("/sys/devices"); umount("/sys/class");
    bind_children("/dev/g3/realsys/devices", "/sys/devices", "platform"); mkdir("/sys/devices/platform", 0755);
    bind_children("/dev/g3/realsys/devices/platform", "/sys/devices/platform", NULL);
    bind_children("/dev/g3/realsys/class", "/sys/class", "gpio");
    if (v2) goto rest;
    if (g2) {                                           /* Goggles 2 has no bootmode file; gpio0 is the radio's reset line */
        mkdir("/sys/class/gpio", 0755); mkdir("/sys/class/gpio/gpio0", 0755); put("/sys/class/gpio/export", ""); put("/sys/class/gpio/gpio0/direction", "out\n"); put("/sys/class/gpio/gpio0/value", "1\n"); goto rest;
    }
    mkdir("/sys/devices/platform/soc", 0755); mkdir("/sys/devices/platform/soc/soc:bootmode", 0755); put("/sys/devices/platform/soc/soc:bootmode/bootmode", "0\n");
    mkdir("/sys/class/gpio", 0755);
    static const int pin[] = { 0, 96, 99, 56, 83, 91 };        /* the radio: reset, power, power; the 2.4 GHz module: reset, sync, amplifier */
    for (int i = 0; i < 6; i++) { char p[96]; snprintf(p, sizeof p, "/sys/class/gpio/gpio%d", pin[i]); mkdir(p, 0755); strcat(p, "/value"); put(p, "1\n"); }
rest:
    if (n3) { mkdir("/sys/fs", 0755); umount("/sys/fs/selinux"); mkdir("/sys/fs/selinux", 0755); mount("tmpfs", "/sys/fs/selinux", "tmpfs", 0, "mode=755"); put("/sys/fs/selinux/enforce", "1"); }     /* the kernel here has no SELinux running: init answers for it */
    else mount("selinuxfs", "/sys/fs/selinux", "selinuxfs", 0, 0);
    /* DJI's USB gadget as init and tgd see it: only files that remember what was written. usbcable.py makes the USB device */
    if (v2) { mount("configfs", "/sys/kernel/config", "configfs", 0, 0); return; }
    mkdir("/sys/kernel/config", 0755); mount("tmpfs", "/sys/kernel/config", "tmpfs", 0, "mode=755");
    { static const char *const d[] = { "", "/functions", "/os_desc", "/configs", "/configs/c.1", "/configs/c.1/strings", "/configs/c.1/strings/0x409", "/functions/rndis.0", "/functions/mass_storage.0", "/functions/ffs.bulk", "/functions/ffs.bulk4", "/functions/ffs.adb" }; char p[128]; mkdir("/sys/kernel/config/usb_gadget", 0755);
      for (size_t i = 0; i < sizeof d / sizeof *d; i++) { snprintf(p, sizeof p, "/sys/kernel/config/usb_gadget/g1%s", d[i]); mkdir(p, 0755); } put("/sys/kernel/config/usb_gadget/g1/UDC", "f9100000.usb"); }
}
static void modules(const char *list) {
    char b[4096], *save; if (get(list, b, sizeof b) <= 0) return;
    for (char *l = strtok_r(b, "\n", &save); l; l = strtok_r(NULL, "\n", &save)) {
        char p[256]; snprintf(p, sizeof p, "/system/lib/modules/%s", l); int fd = open(p, O_RDONLY | O_CLOEXEC);
        if (fd < 0 || (syscall(__NR_finit_module, fd, "", strstr(l, ".zst") ? 4 : 0) && errno != EEXIST)) say("module %s: %s", l, strerror(errno));
        if (fd >= 0) close(fd);
    }
}
static int run(const char *cmd) {
    pid_t p = fork();
    if (!p) { sigset_t e; sigemptyset(&e); sigprocmask(SIG_SETMASK, &e, NULL); execl("/system/bin/sh", "sh", "-c", cmd, (char *)NULL); _exit(127); }
    int st = -1; waitpid(p, &st, 0); return st;
}
static void part(const char *dev, const char *at, unsigned long fl, const char *opt) {
    mkdir(at, 0755);
    if (mount(dev, at, "ext4", fl, opt)) say("BRICK: cannot mount %s: %s", at, strerror(errno)); else say("mounted %s", at);
}
/* what the real goggles do with a saved command: read it, delete both files, run it (docs/safety.md, "Boot start") */
static void *saved_command(void *x) {
    double wait = *(double *)x;
    while (up() < wait) usleep(50000);
    static char tags[131072], blk[4097]; long v = -1;
    const char *tp = "/cache/upgrade_test/upgrade_info", *bp = "/cache/upgrade_test/UP_INFO_BLK_UP_TEST_SAVED_CMD";
    get(tp, tags, sizeof tags);
    char *t = strstr(tags, "upgrade_tag:client_saved_cmd_size\nvalue:"); if (t) sscanf(t + 40, "%lx", (unsigned long *)&v);
    long n = get(bp, blk, sizeof blk);
    unlink(tp); unlink(bp); close(open(tp, O_CREAT | O_WRONLY, 0600)); sync();
    if (v <= 0 || v >= 4096 || n < v) { say("start-up: no saved command, stock menu stays"); return NULL; }
    blk[v] = 0;
    if (!strstr(blk, "upgrade_test")) { say("start-up: saved command without marker, not run"); return NULL; }
    say("start-up: saved command runs: %s", blk);
    pid_t p = fork(); if (!p) { sigset_t e; sigemptyset(&e); sigprocmask(SIG_SETMASK, &e, NULL); execl("/system/bin/sh", "sh", "-c", blk, (char *)NULL); _exit(127); }
    return NULL;
}
/* ---- FPV Goggles V2: what a mod for them looks at ---- */
#define V2_EMMC "/dev/block/platform/soc/f0000000.ahb/f0400000.dwmmc0/by-name/"
static void hide(const char *path, const char *with, const char *text) { put(with, text); if (mount(with, path, NULL, MS_BIND, NULL)) say("%s: %s", path, strerror(errno)); }
static void v2_start(const char *cmdline) {
    /* WTFOS lives on /blackbox and shows as /opt; the menu's files are on a system partition that WTFOS makes writable */
    if (access("/blackbox/wtfos/ready", F_OK)) { if (run("rm -rf /blackbox/wtfos; cp -r /system/etc/wtfos /blackbox/wtfos && chmod -R 755 /blackbox/wtfos && ln -s /tmp /blackbox/wtfos/opt/tmp && ln -s /opt/etc/preload.d/dji_gls_wm150 /blackbox/wtfos/opt/etc/preload.d/diy_glasses && ln -s /opt/etc/preload.d/dji_glasses /blackbox/wtfos/opt/etc/preload.d/fpv_glasses && sync && echo ok >/blackbox/wtfos/ready && sync")) say("WTFOS could not be put in place"); else say("WTFOS put in place"); }
    mount("/blackbox/wtfos/gui", "/system/gui", NULL, MS_BIND, NULL);
    const char *other = strstr(cmdline, "g3.fw=other"); const char *slot = strstr(cmdline, "g3.slot=2") ? "2" : "1"; char c[400];
    hide("/proc/version", "/dev/g3/version", other ? "Linux version 4.9.130-rt125-emulator-other-firmware (emulator stand-in) #1 SMP PREEMPT RT\n" : "Linux version 4.9.130-rt125-647248-g7084ccf23c3c (emulator stand-in) #1 SMP PREEMPT RT\n");
    snprintf(c, sizeof c, "console=ttyS1,921600 androidboot.hardware=pigeon androidboot.slot_suffix=%s mp_state=production emulator\n", slot); hide("/proc/cmdline", "/dev/g3/cmdline", c);
    if (strstr(cmdline, "g3.slow=1")) put("/dev/g3/slow", "1");
    put("/proc/sys/kernel/sched_rt_runtime_us", "-1");      /* the pretend radio must not be paused */
    if (run("mkdir -p " V2_EMMC)) say("no " V2_EMMC);
    /* the radio firmware is DJI's and not in here: a stand-in that names the fingerprint the emulator's busybox then answers with; or the user's own copy */
    const char *r = strstr(cmdline, "g3.radio="), *sum = r && !strncmp(r + 9, "1070", 4) ? "f8e65a675a9750b45953af267d5280c2" : r && !strncmp(r + 9, "other", 5) ? "00000000000000000000000000000000" : "a0e9edc6c6f9b84ac1b788da4ae39005";
    char p[256]; for (int i = 0; i < 2; i++) { snprintf(p, sizeof p, "%s%s", V2_EMMC, i ? "cp_2" : "cp"); if (!access("/tmp/inbox/cp.img", R_OK)) { symlink("/tmp/inbox/cp.img", p); say("radio firmware check: your own cp.img"); continue; }
        static char b[8192]; memset(b, 0, sizeof b); snprintf(b, sizeof b, "EMULATOR STAND-IN, no radio firmware. fingerprint=%s\n", sum); int f = open(p, O_WRONLY | O_CREAT | O_CLOEXEC, 0600); if (f >= 0) { (void)!write(f, b, sizeof b); close(f); } }
}
static void nothing(int s) { (void)s; }

int main(void) {
    umask(022);
    mkdir("/dev/pts", 0755); mount("devpts", "/dev/pts", "devpts", 0, 0);
    mkdir("/dev/socket", 0755); if (!is_v2()) mkdir("/dev/__properties__", 0755);      /* Android 6 makes a file of that name */
     mkdir("/dev/usb-ffs", 0755); mkdir("/dev/usb-ffs/adb", 0755); close(open("/dev/usb-ffs/adb/ep2", O_CREAT | O_WRONLY, 0660)); mkdir("/dev/bus", 0755); mkdir("/dev/bus/usb", 0755);
    symlink("/proc/self/fd", "/dev/fd");
    g2 = is_g2(); pad2 = has_pad(); n3 = is_n3(); v2 = is_v2(); if (g2) setenv("LD_PRELOAD", "/system/lib64/libg2ashmem.so", 1); say("power-on (Goggles %s emulator, not real goggles)", is_int() ? "Integra" : g2 ? "2" : n3 ? "N3" : v2 ? "V2" : "3");
    mount("tmpfs", "/tmp", "tmpfs", 0, "mode=1777");
    if (g2) modules("/system/lib/modules/order-usb");         /* before /sys is put together: the pretend radio's USB socket has to be in it */
    if (!g2 && !n3 && !v2) modules("/system/lib/modules/order-bt");      /* Bluetooth, for the same reason */
    sys_make(); buttons_make(); modules("/system/lib/modules/order"); { const char *v = "/sys/devices/platform/vhci_hcd.0"; if (!g2 && !access("/dev/g3/realsys/devices/platform/vhci_hcd.0", F_OK)) { mkdir(v, 0755); mount("/dev/g3/realsys/devices/platform/vhci_hcd.0", v, NULL, MS_BIND, NULL); } }
    /* where Tinkerglass finds the stock kernel's SELinux word: a file in memory that says "enforcing" at every power-on */
    if (!v2) unlink("/dev/mem"); int mem = n3 || v2 ? -1 : open("/dev/mem", O_RDWR | O_CREAT | O_CLOEXEC, 0600); const uint32_t word = g2 ? 1 : 0x01000100; if (mem >= 0) { ftruncate(mem, 64 << 20); if (!is_int()) pwrite(mem, &word, 4, g2 ? 0x12c85b4 : 0x17b6648); close(mem); }     /* no address is known for the N3 and the Integra: on the Integra that memory reads 0, so a mod with another model's address finds nothing there */
    /* that file is no real memory, so the list of memory names only what the file has, all of it taken: Analog 0.9 looks for free memory there, maps it from /dev/mem and would run off the file's end */
    if (mem >= 0) { int m = open("/dev/g3/iomem", O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0444); if (m >= 0) { dprintf(m, "00000000-03ffffff : System RAM\n  00000000-03ffffff : reserved\n"); close(m); if (mount("/dev/g3/iomem", "/proc/iomem", NULL, MS_BIND, NULL)) say("iomem: %s", strerror(errno)); } }
    const char *dv[] = { g2 || v2 ? "/dev/ion" : "/dev/ion0", "/dev/dji_display", "/dev/vdec0" }; for (int i = 0; i < 3 - v2; i++) close(open(dv[i], O_CREAT | O_WRONLY, 0666));

    { struct ifreq q = { .ifr_name = "lo" }; int k = socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0); if (k >= 0) { q.ifr_flags = IFF_UP | IFF_RUNNING; if (ioctl(k, SIOCSIFFLAGS, &q)) say("lo: %s", strerror(errno)); close(k); } }      /* programs in here talk to each other through 127.0.0.1 */
    if (!g2 && !v2) setenv("KOOKA_SH", "/system/etc/g3/radio/sh", 1);      /* a pretend radio for the Kookaburra mod, see etc/radio/sh */
    char cmdline[1024] = ""; get("/proc/cmdline", cmdline, sizeof cmdline);
    char *tm = strstr(cmdline, "g3.time="); if (tm) { struct timespec ts = { atol(tm + 8), 0 }; clock_settime(CLOCK_REALTIME, &ts); }
    part("/dev/vdb", "/vendor", MS_RDONLY, NULL);
    part("/dev/vdc", "/data", MS_NOATIME, NULL); part("/dev/vdd", "/cache", MS_NOATIME, NULL); part("/dev/vde", "/blackbox", MS_NOATIME, NULL);
    char ser[24] = ""; get("/sys/block/vdf/serial", ser, sizeof ser); if (!access("/dev/vdf", F_OK) && strncmp(ser, "LIVE", 4) && strncmp(ser, "SDCARD", 6)) { mkdir("/tmp/inbox", 0755); if (mount("/dev/vdf", "/tmp/inbox", "ext4", MS_RDONLY, NULL) && run(v2 ? "/system/etc/wtfos/opt/bin/busybox.real tar -xf /dev/vdf -C /tmp/inbox" : "tar -xf /dev/vdf -C /tmp/inbox")) say("inbox: neither a disk nor a tar file"); }
    if (run(v2 ? "B=/system/etc/wtfos/opt/bin/busybox.real; $B sha256sum -c /system/etc/g3/vendor.sha256 >/dev/null 2>&1" : "cut -c67- /system/etc/g3/vendor.sha256 | xargs sha256sum >/tmp/vendor.now 2>&1; cmp /tmp/vendor.now /system/etc/g3/vendor.sha256 >/dev/kmsg 2>&1")) {
        say("BRICK: a boot-critical file on /vendor is damaged; the real goggles would not start"); sync();
        for (;;) pause();
    }

    if (v2) v2_start(cmdline);
    void *h = RTLD_DEFAULT;
    sp_init = dlsym(h, "__system_property_area_init"); sp_add = dlsym(h, "__system_property_add"); sp_update = dlsym(h, "__system_property_update");
    if (!sp_init || !sp_add || !sp_update) { say("no property functions in libc"); }
    if (!v2) property_info_file();
    int pr = sp_init(); if (pr) say("property area: %d", pr);
    char props[4096], *save; get("/system/etc/g3/props", props, sizeof props);
    char *fw = strstr(cmdline, "g3.fw="); if (fw && !strncmp(fw + 6, "01.14", 5) && g2) {        /* the other firmware mods are made for; only its numbers differ in here */
        static const char *const v[][2] = { { "10.00.81.84", "10.00.81.97" }, { "01.12.0000", "01.14.0000" } }; for (int i = 0; i < 2; i++) { char *q = strstr(props, v[i][0]); if (q) memcpy(q, v[i][1], strlen(v[i][1])); }
        int f = open("/tmp/.build.prop", O_WRONLY | O_CREAT | O_CLOEXEC, 0644); if (f >= 0) { (void)!write(f, props, strlen(props)); close(f); mount("/tmp/.build.prop", "/system/build.prop", NULL, MS_BIND, NULL); }
    }
    char *bn = strstr(cmdline, "g3.build="), *at_ = strstr(props, "ro.dji.build.version="); if (bn && at_) {       /* settings.txt: the build number a mod asks for */
        char rest[4096]; bn += 9; snprintf(rest, sizeof rest, "%s", at_ + strcspn(at_, "\n")); at_ += 21; snprintf(at_, sizeof props - (size_t)(at_ - props), "%.*s%s", (int)strcspn(bn, " \n"), bn, rest);
        int f = open("/tmp/.build.prop", O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644); if (f >= 0) { (void)!write(f, props, strlen(props)); close(f); mount("/tmp/.build.prop", "/system/build.prop", NULL, MS_BIND, NULL); }
    }
    for (char *l = strtok_r(props, "\n", &save); l; l = strtok_r(NULL, "\n", &save)) { char *e = strchr(l, '='); if (e) { *e = 0; prop_put(l, e + 1); } }
    if (v2 && strstr(cmdline, "g3.mode=fpv")) { prop_put("dji.glasses_wm150_service", "0"); prop_put("dji.glasses_service", "1"); }
    int ls = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0); struct sockaddr_un sa = { .sun_family = AF_UNIX, .sun_path = "/dev/socket/property_service" };
    bind(ls, (struct sockaddr *)&sa, sizeof sa); chmod(sa.sun_path, 0666); listen(ls, 16);

    signal(SIGCHLD, nothing); signal(SIGPIPE, SIG_IGN);
    mkdir("/data/local", 0771); mkdir("/data/local/tmp", 0771); if (g2) mkdir("/data/dji", 0771); mkdir("/cache/upgrade_test", 0700); mkdir("/blackbox/system", 0755);
    rc_parse("/system/etc/g3/init.rc");
    pthread_t t; pthread_create(&t, NULL, buttons_run, NULL);
    for (int i = 0; i < ns; i++) if (!S[i].disabled) svc_start(&S[i]);
    static double at; at = up() + (g2 ? 4 : 11); if (!v2 && !strstr(cmdline, "g3.noboot")) pthread_create(&t, NULL, saved_command, &at);
    say("start-up done after %.1f s", up());

    while (!g_down) {
        struct pollfd p = { ls, POLLIN, 0 };
        if (poll(&p, 1, 250) > 0) prop_request(ls);
        int st; pid_t pid;
        while ((pid = waitpid(-1, &st, WNOHANG)) > 0)
            for (int i = 0; i < ns; i++) if (S[i].pid == pid) {
                svc_t *s = &S[i]; s->pid = 0; if (!s->oneshot) kill(-pid, SIGKILL);      /* as Android 9's init (Service::Reap): what a oneshot service started lives on */
                if (WIFSIGNALED(st)) say("service %s ended by signal %d", s->name, WTERMSIG(st)); else say("service %s ended, exit %d", s->name, WEXITSTATUS(st));
                if (s->oneshot || (s->disabled && !s->restart)) { s->disabled = 1; svc_state(s, "stopped"); } else { s->restart = 1; svc_state(s, "restarting"); }
            }
        for (int i = 0; i < ns; i++) if (S[i].restart && !S[i].pid && up() - S[i].at > 5) svc_start(&S[i]);
    }
    say("%s", g_down == 2 ? "restart" : "power off");
    kill(-1, SIGTERM); usleep(800000); kill(-1, SIGKILL); usleep(200000); sync();
    mount(NULL, "/vendor", NULL, MS_REMOUNT | MS_RDONLY, NULL); umount("/data"); umount("/cache"); umount("/blackbox"); sync();
    reboot(g_down == 2 ? RB_AUTOBOOT : RB_POWER_OFF);
    for (;;) pause();
}
