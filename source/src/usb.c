/* g3usb: the goggles' end of the pretend USB cable (usbcable.py is the computer's end). SPDX-License-Identifier: MIT
 * It tells the computer which USB mode the goggles are in (sys.usb.state, as init and Tinkerglass's tgd set it), switches to DJI's adb mode when the
 * computer's end got that command, and carries the bytes of Tinkerglass's two link interfaces. Their endpoints are named pipes here (g3init makes them
 * where boot.rc mounts functionfs); tgemu, the Tinkerglass team's own emulator, showed that core.link is happy with pipes.
 * Messages on the port: kind, channel, length (2 bytes, little endian), data.
 *   to the computer: M mode | D channel bytes | A channel (a D arrived in the goggles; the upper 4 bits say which)      from it: D channel bytes | R channel size (2 bytes) | K channel (that D is cancelled) | E (adb on) | X (cable out: forget everything) */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/system_properties.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#define NL 2
#define CHUNK 16384
static int port = -1;
static struct { int out, in, want; uint8_t b[65536]; int n, at, due, tag; } L[NL];      /* out: to the goggles' program (ep1), in: from it (ep2) */
static int all(int fd, void *p, size_t n, int wr) { uint8_t *b = p; while (n) { ssize_t k = wr ? write(fd, b, n) : read(fd, b, n); if (k < 0 && (errno == EINTR || errno == EAGAIN)) { struct pollfd f = { fd, wr ? POLLOUT : POLLIN, 0 }; poll(&f, 1, 200); if (f.revents & POLLHUP) return -1; continue; } if (k <= 0) return -1; b += k; n -= (size_t)k; } return 0; }
static void tell(char kind, int ch, const void *p, int n) { static uint8_t b[4 + 65536]; b[0] = (uint8_t)kind; b[1] = (uint8_t)ch; b[2] = n & 255; b[3] = (uint8_t)(n >> 8); memcpy(b + 4, p, (size_t)n); all(port, b, 4 + (size_t)n, 1); }
static void shut(int i) { if (L[i].out >= 0) close(L[i].out); if (L[i].in >= 0) close(L[i].in); memset(&L[i], 0, sizeof L[i]); L[i].out = L[i].in = -1; }
static const char *adb_config(void) {      /* the composition each model's own init.e3t.usb.rc switches to for root ADB */
    char d[PROP_VALUE_MAX] = ""; __system_property_get("ro.product.device", d);
    if (!strcmp(d, "e3t_zv900") || !strcmp(d, "e3t_zv901")) return "uvc,bulk,adb";
    if (!strcmp(d, "e3t_zv300")) return "rndis,mass_storage,bulk,acm,adb";
    return "acm,adb";
}
static void adb_on(void) {        /* as DJI's own command does: the cable "comes out" and back in, with adb */
    const char *cfg = adb_config(); if (fork()) return; __system_property_set("sys.usb.config", "none"); sleep(1); __system_property_set("sys.usb.config", cfg); _exit(0);
}
int main(void) {
    int mode_next = 0;
    char p[80], n[32], mode[PROP_VALUE_MAX] = "", was[PROP_VALUE_MAX] = "?"; signal(SIGPIPE, SIG_IGN); signal(SIGCHLD, SIG_IGN); L[0].out = L[0].in = L[1].out = L[1].in = -1;
    for (int w = 0; port < 0; w++) {
        for (int i = 0; i < 64 && port < 0; i++) { snprintf(p, sizeof p, "/sys/class/virtio-ports/vport%dp%d/name", i / 8, i % 8); int f = open(p, O_RDONLY); if (f < 0) continue; ssize_t k = read(f, n, sizeof n - 1); close(f); if (k >= 5 && !strncmp(n, "cable", 5)) { snprintf(p, sizeof p, "/dev/vport%dp%d", i / 8, i % 8); port = open(p, O_RDWR | O_NONBLOCK | O_CLOEXEC); } }
        if (port < 0) { if (w > 20) return 0; usleep(300000); }        /* started without the cable */
    }
    for (;;) {
        struct pollfd f[1 + NL] = { { port, POLLIN, 0 } }; mode[0] = 0; __system_property_get("sys.usb.state", mode);
        /* tgd's own switch waits a second with the cable "out". An installer waits 5 seconds in all, and these goggles are slower than real ones: so come back at once */
        if (!strcmp(mode, "none") && (mode_next || (strncmp(was, "tinkerglass", 11) && strlen(was) > 4))) { char u[PROP_VALUE_MAX] = ""; __system_property_get("dji.tinkerglass.usb", u); mode_next = !strcmp(u, "1"); if (mode_next) strcpy(mode, "tinkerglass"); } else mode_next = 0;
        const int ours = !strncmp(mode, "tinkerglass", 11);
        for (int i = 0; i < NL; i++) {
            char e[64]; if (!ours) { shut(i); continue; }
            snprintf(e, sizeof e, "/dev/usb-ffs/tgc%d/ep2", i); if (L[i].in < 0) L[i].in = open(e, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
            e[strlen(e) - 1] = '1'; if (L[i].out < 0) L[i].out = open(e, O_WRONLY | O_NONBLOCK | O_CLOEXEC);       /* works once core.link reads there */
            f[1 + i] = (struct pollfd){ L[i].want && L[i].in >= 0 ? L[i].in : -1, POLLIN, 0 };
        }
        int busy = 0; for (int i = 0; i < NL; i++) busy |= L[i].n > 0;
        poll(f, 1 + NL, busy ? 5 : 100);
        if (f[0].revents & POLLHUP) { for (int i = 0; i < NL; i++) shut(i); was[0] = '?'; usleep(200000); continue; }       /* nobody at the other end */
        if (strcmp(mode, was)) { tell('M', 0, mode, (int)strlen(mode)); strcpy(was, mode); }
        if (f[0].revents & POLLIN) {
            uint8_t h[4]; static uint8_t b[65536]; if (all(port, h, 4, 0)) continue; const int k = h[2] | h[3] << 8, c = (h[1] & 15) % NL; if (all(port, b, (size_t)k, 0)) continue;
            if (h[0] == 'E') adb_on();
            else if (h[0] == 'X') { for (int i = 0; i < NL; i++) shut(i); }
            else if (h[0] == 'K') L[c].n = L[c].due = 0;
            else if (h[0] == 'R') L[c].want = b[0] | b[1] << 8;
            else if (h[0] == 'D' && ours) { memcpy(L[c].b, b, (size_t)k); L[c].n = k; L[c].at = 0; L[c].due = 1; L[c].tag = h[1] & 0xf0; }      /* the computer sends the next one only after our A */
        }
        for (int i = 0; i < NL; i++) {
            if (L[i].n && L[i].out >= 0) { ssize_t k = write(L[i].out, L[i].b + L[i].at, (size_t)L[i].n); if (k > 0) { L[i].at += (int)k; L[i].n -= (int)k; } else if (k < 0 && errno != EAGAIN) { close(L[i].out); L[i].out = -1; } }
            if (L[i].due && !L[i].n) { L[i].due = 0; tell('A', i | L[i].tag, "", 0); }
            if (L[i].want && L[i].in >= 0 && f[1 + i].revents) {
                static uint8_t b[CHUNK]; ssize_t k = read(L[i].in, b, L[i].want < CHUNK ? (size_t)L[i].want : CHUNK);
                if (k > 0) { L[i].want = 0; tell('D', i, b, (int)k); } else if (!k) { usleep(20000); close(L[i].in); L[i].in = -1; }      /* core.link closed it: a fresh one */
            }
        }
    }
}
