/* A small answering end for Google's own "adb" program: adb shell, push, pull and forward to the pretend goggles. Written from the published description of adb's
 * protocol; no Android code in it. QEMU joins the port named "adb" to a network port of this computer only (127.0.0.1); a second one, "files", serves g3emu.py's own push and pull. It asks for no key: everything in here is pretend. */
#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <stddef.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#include <utime.h>
#define ID(a, b, c, d) ((uint32_t)(a) | (uint32_t)(b) << 8 | (uint32_t)(c) << 16 | (uint32_t)(d) << 24)
enum { CNXN = ID('C', 'N', 'X', 'N'), OPEN = ID('O', 'P', 'E', 'N'), OKAY = ID('O', 'K', 'A', 'Y'), CLSE = ID('C', 'L', 'S', 'E'), WRTE = ID('W', 'R', 'T', 'E'), AUTH = ID('A', 'U', 'T', 'H') };
#define MAXP 65536
#define NS 48
typedef struct { uint32_t cmd, a0, a1, len, sum, magic; } msg_t;
static struct { uint32_t peer; int fd, ready; pid_t pid; uint8_t *out; size_t n, at; } S[NS];      /* our number of a stream is its place here plus 1 */
static int port = -1, own; static uint32_t maxp = 4096;

static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec + (double)t.tv_nsec / 1e9; }
static int all(int fd, void *p, size_t n, int wr) { uint8_t *b = p; while (n) { ssize_t k = wr ? write(fd, b, n) : read(fd, b, n); if (k < 0 && errno == EINTR) continue; if (k < 0 && errno == EAGAIN) { struct pollfd f = { fd, wr ? POLLOUT : POLLIN, 0 }; if (poll(&f, 1, 5000) <= 0 || f.revents & POLLHUP) return -1; continue; } if (k <= 0) return -1; b += k; n -= (size_t)k; } return 0; }
#define RD(fd, p, n) all(fd, p, n, 0)
#define WR(fd, p, n) all(fd, (void *)(uintptr_t)(p), n, 1)
static void put(uint32_t cmd, uint32_t a0, uint32_t a1, const void *p, uint32_t len) {
    msg_t m = { cmd, a0, a1, len, 0, ~cmd }; for (uint32_t i = 0; i < len; i++) m.sum += ((const uint8_t *)p)[i];
    static uint8_t b[sizeof m + MAXP]; memcpy(b, &m, sizeof m); if (len) memcpy(b + sizeof m, p, len); WR(port, b, sizeof m + len);
}

/* ---- the services: each is a child that talks through one socket ---- */
static pid_t start(const char *cmd, int pty, int *in, int *out, int *err) {      /* a shell; err NULL: with out */
    int i[2] = { -1, -1 }, o[2] = { -1, -1 }, e[2] = { -1, -1 }, m = -1; char name[64] = "";
    if (pty) { m = posix_openpt(O_RDWR | O_NOCTTY | O_CLOEXEC); if (m < 0 || grantpt(m) || unlockpt(m) || ptsname_r(m, name, sizeof name)) { if (m >= 0) close(m); m = -1; } }
    if (m < 0) { if (pipe2(i, O_CLOEXEC) || pipe2(o, O_CLOEXEC) || (err && pipe2(e, O_CLOEXEC))) return -1; }
    pid_t p = fork(); if (p) { if (m >= 0) { *in = *out = m; if (err) *err = -1; } else { close(i[0]); close(o[1]); *in = i[1]; *out = o[0]; if (err) { close(e[1]); *err = e[0]; } } return p; }
    setsid(); umask(0); signal(SIGPIPE, SIG_DFL); signal(SIGCHLD, SIG_DFL); if (m >= 0) { int s = open(name, O_RDWR); ioctl(s, TIOCSCTTY, 0); dup2(s, 0); dup2(s, 1); dup2(s, 2); if (s > 2) close(s); setenv("TERM", "xterm", 0); } else { dup2(i[0], 0); dup2(o[1], 1); dup2(err ? e[1] : o[1], 2); }
    if (chdir("/")) { } if (*cmd) execl("/system/bin/sh", "sh", "-c", cmd, (char *)NULL); else execl("/system/bin/sh", m >= 0 ? "-sh" : "sh", (char *)NULL); _exit(127);
}
static int code(int st) { return WIFSIGNALED(st) ? 128 + WTERMSIG(st) : WEXITSTATUS(st); }
static int pack(int s, uint8_t id, const void *p, uint32_t n) { uint8_t h[5] = { id }; memcpy(h + 1, &n, 4); return WR(s, h, 5) || (n && WR(s, p, n)); }
static void shell(int s, const char *cmd, int v2, int pty) {
    int in, out, err = -1; pid_t p = start(cmd, pty, &in, &out, v2 && !pty ? &err : NULL); if (p < 0) _exit(1);
    static uint8_t b[32768]; int st = 0, done = 0; double last = now();
    for (;;) {
        struct pollfd f[3] = { { s, POLLIN, 0 }, { out, POLLIN, 0 }, { err, POLLIN, 0 } }; int r = poll(f, 3, 50), some = 0;
        if (r > 0 && f[0].revents) {
            if (v2) { uint8_t id; uint32_t n; if (RD(s, &id, 1) || RD(s, &n, 4)) { kill(-p, SIGHUP); kill(-p, SIGKILL); _exit(0); }
                if (id == 5) { char w[64] = ""; if (n < sizeof w && !RD(s, w, n)) { struct winsize z = { 0 }; if (sscanf(w, "%hux%hu,%hux%hu", &z.ws_row, &z.ws_col, &z.ws_xpixel, &z.ws_ypixel) >= 2 && pty) ioctl(in, TIOCSWINSZ, &z); } }
                else while (n) { uint32_t k = n < sizeof b ? n : (uint32_t)sizeof b; if (RD(s, b, k)) _exit(0); n -= k; if (id == 0 && in >= 0) WR(in, b, k); }
                if (id == 4 && in >= 0) { if (in != out) { close(in); in = -1; } else WR(in, "\4", 1); } }
            else { ssize_t k = read(s, b, sizeof b); if (k <= 0) { kill(-p, SIGHUP); kill(-p, SIGKILL); _exit(0); } if (in >= 0) WR(in, b, (size_t)k); }
        }
        for (int i = 1; i < 3; i++) if (f[i].fd >= 0 && r > 0 && f[i].revents) { ssize_t k = read(f[i].fd, b, sizeof b); if (k > 0) { some = 1; if (v2 ? pack(s, (uint8_t)i, b, (uint32_t)k) : WR(s, b, (size_t)k)) { kill(-p, SIGHUP); _exit(0); } } else { if (i == 1) { if (in == out) in = -1; out = -1; } else err = -1; close(f[i].fd); } }
        if (some) last = now();
        if (!done && waitpid(p, &st, WNOHANG) == p) { done = 1; last = now(); }
        if (done && ((out < 0 && err < 0) || (!some && now() - last > .2))) break;       /* children it left behind may keep the pipe */
    }
    if (v2) { uint8_t c = (uint8_t)code(st); pack(s, 3, &c, 1); }
    _exit(0);
}
static void answer(int s, uint32_t id, uint32_t v) { uint32_t m[2] = { id, v }; WR(s, m, 8); }
static void fail(int s, const char *what) { char b[300]; int n = snprintf(b, sizeof b, "%s: %s", what, strerror(errno)); answer(s, ID('F', 'A', 'I', 'L'), (uint32_t)n); WR(s, b, (size_t)n); }
static void parents(char *p) { for (char *q = p + 1; *q; q++) if (*q == '/') { *q = 0; mkdir(p, 0755); *q = '/'; } }
static void sync_(int s) {
    static uint8_t b[65536]; uint32_t m[2]; char path[4097];
    for (;;) {
        if (RD(s, m, 8) || m[1] > 4096 || m[0] == ID('Q', 'U', 'I', 'T') || RD(s, path, m[1])) _exit(0); path[m[1]] = 0; struct stat t;
        if (m[0] == ID('S', 'T', 'A', 'T')) { if (lstat(path, &t)) memset(&t, 0, sizeof t); uint32_t a[4] = { m[0], t.st_mode, (uint32_t)t.st_size, (uint32_t)t.st_mtime }; WR(s, a, 16); }
        else if (m[0] == ID('L', 'I', 'S', 'T')) {
            DIR *d = opendir(path); struct dirent *e; while (d && (e = readdir(d))) { char q[4400]; snprintf(q, sizeof q, "%s/%s", path, e->d_name); if (lstat(q, &t)) continue; uint32_t n = (uint32_t)strlen(e->d_name), a[5] = { ID('D', 'E', 'N', 'T'), t.st_mode, (uint32_t)t.st_size, (uint32_t)t.st_mtime, n }; WR(s, a, 20); WR(s, e->d_name, n); }
            if (d) closedir(d); uint32_t a[5] = { ID('D', 'O', 'N', 'E') }; WR(s, a, 20);
        } else if (m[0] == ID('R', 'E', 'C', 'V')) {
            int f = open(path, O_RDONLY | O_CLOEXEC); if (f < 0) { fail(s, "open"); continue; } ssize_t k; while ((k = read(f, b, sizeof b)) > 0) { answer(s, ID('D', 'A', 'T', 'A'), (uint32_t)k); if (WR(s, b, (size_t)k)) _exit(0); } close(f); if (k < 0) fail(s, "read"); else answer(s, ID('D', 'O', 'N', 'E'), 0);
        } else if (m[0] == ID('S', 'E', 'N', 'D')) {
            char *c = strrchr(path, ','); unsigned mode = 0644; if (c) { mode = (unsigned)strtoul(c + 1, NULL, 0); *c = 0; } int bad = 0, f = -1; const int lnk = S_ISLNK(mode);
            if (!lnk) { if (!lstat(path, &t) && !S_ISDIR(t.st_mode)) unlink(path); f = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600); if (f < 0 && errno == ENOENT) { parents(path); f = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600); } if (f < 0) { bad = errno; } }
            for (;;) {
                if (RD(s, m, 8)) _exit(0); if (m[0] == ID('D', 'O', 'N', 'E')) break; if (m[0] != ID('D', 'A', 'T', 'A') || m[1] > sizeof b || RD(s, b, m[1])) _exit(0);
                if (lnk) { b[m[1] < sizeof b ? m[1] : sizeof b - 1] = 0; unlink(path); if (symlink((char *)b, path)) bad = errno; } else if (!bad && WR(f, b, m[1])) bad = errno;
            }
            if (f >= 0) { fchmod(f, mode & 07777); if (close(f) && !bad) bad = errno; struct utimbuf u = { (time_t)m[1], (time_t)m[1] }; utime(path, &u); }
            if (bad) { errno = bad; fail(s, "couldn't create or write file"); } else answer(s, ID('O', 'K', 'A', 'Y'), 0);
        } else { errno = EINVAL; fail(s, "unknown sync request"); _exit(0); }
    }
}
static int service(char *n, pid_t *pid) {
    int tcp = !strncmp(n, "tcp:", 4), k = -1;
    if (tcp) { struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons((uint16_t)atoi(n + 4)), .sin_addr = { htonl(INADDR_LOOPBACK) } }; k = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0); if (connect(k, (struct sockaddr *)&a, sizeof a)) { close(k); return -1; } *pid = 0; return k; }
    if (!strncmp(n, "localabstract:", 14)) { struct sockaddr_un a = { .sun_family = AF_UNIX }; size_t l = strlen(n + 14); if (!l || l > sizeof a.sun_path - 1) return -1; memcpy(a.sun_path + 1, n + 14, l); k = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0); if (connect(k, (struct sockaddr *)&a, (socklen_t)(offsetof(struct sockaddr_un, sun_path) + 1 + l))) { close(k); return -1; } *pid = 0; return k; }
    if (strncmp(n, "shell", 5) && strncmp(n, "exec:", 5) && strcmp(n, "sync:") && strcmp(n, "root:")) return -1;
    int s[2]; if (socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, s)) return -1; pid_t p = fork(); if (p) { close(s[1]); *pid = p; return s[0]; }
    signal(SIGCHLD, SIG_DFL); for (int i = 0; i < NS; i++) if (S[i].peer) close(S[i].fd); close(port); close(s[0]);
    if (!strcmp(n, "sync:")) sync_(s[1]); if (!strcmp(n, "root:")) { WR(s[1], "adbd is already running as root\n", 32); _exit(0); }
    char *c = strchr(n, ':'); if (!c) _exit(1); *c++ = 0; const int v2 = strstr(n, ",v2") != 0, pty = *n == 'e' || strstr(n, ",raw") ? 0 : strstr(n, ",pty") != 0 || !*c; char *t = strstr(n, "TERM="); if (t) { char *e = strchr(t, ','); if (e) *e = 0; setenv("TERM", t + 5, 1); }
    shell(s[1], c, v2, pty); _exit(0);
}

static void drop(int i, int tell) { if (!S[i].peer) return; if (tell) put(CLSE, (uint32_t)i + 1, S[i].peer, NULL, 0); close(S[i].fd); free(S[i].out); memset(&S[i], 0, sizeof S[i]); }
static void took(msg_t *m, uint8_t *p) {
    int i = (int)m->a1 - 1, ok = i >= 0 && i < NS && S[i].peer == m->a0;
    if (m->cmd == CNXN) { for (int k = 0; k < NS; k++) drop(k, 0); maxp = m->a1 < MAXP ? m->a1 : MAXP; static char b[400], v[92] = "goggles"; FILE *f = own ? NULL : popen("getprop ro.product.device", "r"); if (f) { if (fgets(v, sizeof v, f)) v[strcspn(v, "\n")] = 0; pclose(f); } int n = snprintf(b, sizeof b, "device::ro.product.name=%s;ro.product.model=emulator;ro.product.device=%s;features=shell_v2,cmd", v, v); put(CNXN, 0x01000001, MAXP, b, (uint32_t)n); }
    else if (m->cmd == OPEN && m->a0) {
        p[m->len] = 0; int k = 0; while (k < NS && S[k].peer) k++; pid_t pid = 0; int fd = k < NS ? service((char *)p, &pid) : -1; if (fd < 0) { put(CLSE, 0, m->a0, NULL, 0); return; }
        fcntl(fd, F_SETFL, O_NONBLOCK); S[k].peer = m->a0; S[k].fd = fd; S[k].pid = pid; S[k].ready = 1; put(OKAY, (uint32_t)k + 1, m->a0, NULL, 0);
    } else if (m->cmd == OKAY && ok) S[i].ready = 1;
    else if (m->cmd == CLSE) { if (i >= 0 && i < NS && S[i].peer && (S[i].peer == m->a0 || !m->a0)) drop(i, 0); }
    else if (m->cmd == WRTE) { if (!ok) { put(CLSE, 0, m->a0, NULL, 0); return; } S[i].out = realloc(S[i].out, S[i].n + m->len); memcpy(S[i].out + S[i].n, p, m->len); S[i].n += m->len; }
}
int main(int c, char **v) {
    if (c > 1 && sscanf(v[1], "fd:%d", &port) == 1) { own = 1; fcntl(port, F_SETFL, O_NONBLOCK); fcntl(port, F_SETFD, FD_CLOEXEC); }      /* the pretend radio's shell gives it a ready line */
    char p[64], n[32]; signal(SIGPIPE, SIG_IGN); signal(SIGCHLD, SIG_IGN);
    const char *want = c > 1 ? v[1] : "adb"; size_t wl = strlen(want);
    for (int w = 0; port < 0; w++) {
        for (int i = 0; i < 64 && port < 0; i++) { snprintf(p, sizeof p, "/sys/class/virtio-ports/vport%dp%d/name", i / 8, i % 8); int f = open(p, O_RDONLY); if (f < 0) continue; ssize_t k = read(f, n, sizeof n - 1); close(f); if (k > 0 && (size_t)k >= wl && !strncmp(n, want, wl)) { snprintf(p, sizeof p, "/dev/vport%dp%d", i / 8, i % 8); port = open(p, O_RDWR | O_NONBLOCK | O_CLOEXEC); } }
        if (port < 0) { if (w > 20) return 0; usleep(300000); }
    }
    static uint8_t in[sizeof(msg_t) + MAXP + 1]; size_t have = 0; static uint8_t b[MAXP]; static struct pollfd f[NS + 1];
    for (;;) {
        f[0] = (struct pollfd){ port, POLLIN, 0 }; for (int i = 0; i < NS; i++) f[i + 1] = (struct pollfd){ S[i].peer ? S[i].fd : -1, (short)((S[i].ready ? POLLIN : 0) | (S[i].n ? POLLOUT : 0)), 0 };
        poll(f, NS + 1, -1);
        if (own && f[0].revents & POLLHUP) return 0; if (f[0].revents & POLLHUP) { for (int i = 0; i < NS; i++) drop(i, 0); have = 0; usleep(100000); continue; }        /* nobody at the other end */
        if (f[0].revents & POLLIN) { ssize_t k = read(port, in + have, sizeof in - 1 - have); if (k > 0) have += (size_t)k; else if (!k) usleep(50000); }
        while (have >= sizeof(msg_t)) {
            msg_t m; memcpy(&m, in, sizeof m); if (m.magic != ~m.cmd || m.len > MAXP) { memmove(in, in + 1, --have); continue; }       /* the rest of a cut-off message: look for the next */
            if (have < sizeof m + m.len) break; uint8_t keep = in[sizeof m + m.len]; took(&m, in + sizeof m); in[sizeof m + m.len] = keep; have -= sizeof m + m.len; memmove(in, in + sizeof m + m.len, have);
        }
        for (int i = 0; i < NS; i++) { if (!S[i].peer || f[i + 1].fd != S[i].fd) continue; short r = f[i + 1].revents;
            if (S[i].n) { ssize_t k = write(S[i].fd, S[i].out + S[i].at, S[i].n - S[i].at); if (k > 0) S[i].at += (size_t)k; else if (k < 0 && errno != EAGAIN) S[i].at = S[i].n; if (S[i].at == S[i].n) { S[i].n = S[i].at = 0; put(OKAY, (uint32_t)i + 1, S[i].peer, NULL, 0); } }
            if (S[i].ready && r & (POLLIN | POLLHUP)) { ssize_t k = read(S[i].fd, b, maxp); if (k > 0) { S[i].ready = 0; put(WRTE, (uint32_t)i + 1, S[i].peer, b, (uint32_t)k); } else if (!k || errno != EAGAIN) drop(i, 1); }
        }
    }
}
