/* Part of the stand-in for DJI's libduml_hal.so: a pretend H.264/H.265 video chip, "/dev/vdec0", with the calls and the layouts that Tinkerglass's PC Display
 * (mods/pcdisplay/bridge/hwdec.c) uses. It decodes nothing itself: the video goes through a port to the computer outside, where ffmpeg decodes it (videochip.py), and
 * the pictures come back. One program at a time. Slower than the real chip, and it forgives mistakes that the real one may not.   SPDX: MIT */
#define _GNU_SOURCE
#include "vdec.h"
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#define U32(p, o) (*(uint32_t *)((uint8_t *)(p) + (o)))
#define U64(p, o) (*(uint64_t *)((uint8_t *)(p) + (o)))
#define PTR(p, o) (*(void **)((uint8_t *)(p) + (o)))
#define Q 64
typedef int (*cb_t)(void *user, void *desc);
typedef int (*err_t)(void *user, void *desc, uint32_t ev);
typedef struct { uint32_t magic, kind, w, h; uint64_t pts; uint32_t len, codec; } msg_t;      /* kind: 1 begin, 2 a piece of video, 3 the end; back: 4 a picture (NV12), 5 what went wrong, as text, 6 a picture that lies on the pretend disk PICTURES, in place number "codec"; out again: 7 that place is free */
int duss_hal_mem_map(void *p, void **va);
static struct { uint32_t codec; cb_t empty, start, full; err_t err; void *user[4]; int port, on, stop, w, h; void *strm[Q], *frame[Q]; int ns, nf; pthread_t tx, rx; pthread_mutex_t mu, omu; pthread_cond_t cv; int disk; } V = { .port = -1, .disk = -1, .omu = PTHREAD_MUTEX_INITIALIZER, .mu = PTHREAD_MUTEX_INITIALIZER, .cv = PTHREAD_COND_INITIALIZER };
static int port(void) {
    char p[64], n[32];
    for (int i = 0; i < 64; i++) { snprintf(p, sizeof p, "/sys/class/virtio-ports/vport%dp%d/name", i / 8, i % 8); int f = open(p, O_RDONLY | O_CLOEXEC); if (f < 0) continue; ssize_t k = read(f, n, sizeof n - 1); close(f); if (k < 5 || strncmp(n, "video", 5)) continue;
        snprintf(p, sizeof p, "/dev/vport%dp%d", i / 8, i % 8); return open(p, O_RDWR | O_CLOEXEC); }
    errno = ENOENT; return -1;
}
#define PLACE (4u << 20)      /* bytes for each picture on the disk */
static int disk(void) {      /* one request for a whole picture; through the port it takes hundreds */
    char p[64], n[24];
    for (int i = 0; i < 26; i++) { snprintf(p, sizeof p, "/sys/block/vd%c/serial", 'a' + i); int f = open(p, O_RDONLY | O_CLOEXEC); if (f < 0) continue; ssize_t k = read(f, n, sizeof n); close(f); if (k < 8 || strncmp(n, "PICTURES", 8)) continue;
        snprintf(p, sizeof p, "/dev/vd%c", 'a' + i); return open(p, O_RDONLY | O_DIRECT | O_CLOEXEC); }
    return -1;
}
static int get(void *p, size_t n, uint32_t place) { size_t k = 0; while (k < n) { ssize_t r = pread(V.disk, (uint8_t *)p + k, n - k, (off_t)place * PLACE + (off_t)k); if (r <= 0) { if (r < 0 && errno == EINTR) continue; return -1; } k += (size_t)r; } return 0; }
static int out(const void *p, size_t n) { const uint8_t *b = p; while (n) { ssize_t k = write(V.port, b, n); if (k > 0) { b += k; n -= (size_t)k; } else if (k < 0 && errno == EINTR) continue; else return -1; } return 0; }
static int in(void *p, size_t n) { uint8_t *b = p; while (n) { ssize_t k = read(V.port, b, n); if (k > 0) { b += k; n -= (size_t)k; } else if (k < 0 && errno == EINTR) continue; else { if (V.stop) return -1; usleep(50000); } } return 0; }
static void *sender(void *a) {
    (void)a; pthread_setname_np(pthread_self(), "vdec-in");
    for (;;) {
        pthread_mutex_lock(&V.mu); while (!V.ns && !V.stop) pthread_cond_wait(&V.cv, &V.mu); if (V.stop) { pthread_mutex_unlock(&V.mu); return NULL; }
        void *s = V.strm[0]; memmove(V.strm, V.strm + 1, sizeof(void *) * (size_t)--V.ns); pthread_mutex_unlock(&V.mu);
        void *va = NULL; msg_t m = { 0x43563347, 2, U32(s, 0x30), U32(s, 0x34), U64(s, 0x1c0), U32(s, 0x40), V.codec }; int bad = duss_hal_mem_map(PTR(s, 0x20), &va); if (!bad) { pthread_mutex_lock(&V.omu); bad = out(&m, sizeof m) || out(va, m.len); pthread_mutex_unlock(&V.omu); }
        V.empty(V.user[0], s); if (bad && V.err) V.err(V.user[3], s, 1);
    }
}
static void note(void) { FILE *f = fopen("/dev/g3/chip", "w"); if (f) { fprintf(f, "%d\n", getpid()); fclose(f); } }      /* for the menu: a mod's video is on */
static void *reader(void *a) {
    (void)a; pthread_setname_np(pthread_self(), "vdec-out"); static uint8_t b[1920 * 1088 * 3 / 2 + 4096] __attribute__((aligned(4096))); msg_t m; int told = 0;
    while (!in(&m, sizeof m)) {
        if (m.magic != 0x43563347 || m.len > sizeof b - 4096) { vdec_say("the computer outside sent something unknown"); return NULL; }
        if (m.kind != 6 && in(b, m.len)) return NULL;
        if (m.kind == 5) { b[m.len < 300 ? m.len : 300] = 0; vdec_say((char *)b); if (V.err) V.err(V.user[3], NULL, 2); continue; }
        if (m.kind == 3) return NULL;
        if (m.kind != 4 && m.kind != 6) continue;
        pthread_mutex_lock(&V.mu); while (!V.nf && !V.stop) pthread_cond_wait(&V.cv, &V.mu); if (V.stop) { pthread_mutex_unlock(&V.mu); continue; }
        void *f = V.frame[0]; memmove(V.frame, V.frame + 1, sizeof(void *) * (size_t)--V.nf); pthread_mutex_unlock(&V.mu);
        uint8_t *va = NULL; const uint32_t st = U32(f, 0x40), uv = U32(f, 0x60); int fits = !duss_hal_mem_map(PTR(f, 0x20), (void **)&va) && m.w <= st && uv >= st * m.h && m.len == m.w * m.h * 3 / 2, there = 0;
        if (m.kind == 6) {
            if (fits && st == m.w && uv == st * m.h && !(m.len % 512) && !((uintptr_t)va % 4096)) there = !get(va, m.len, m.codec);      /* straight into the mod's frame */
            if (fits && !there && get(b, (m.len + 4095) & ~4095u, m.codec)) { vdec_say("the picture disk can't be read"); fits = -1; }
            msg_t fr = { 0x43563347, 7, 0, 0, 0, 0, m.codec }; pthread_mutex_lock(&V.omu); out(&fr, sizeof fr); pthread_mutex_unlock(&V.omu);
        }
        if (fits <= 0) { if (!fits) vdec_say("a picture that does not fit the frame"); pthread_mutex_lock(&V.mu); V.frame[V.nf++] = f; pthread_mutex_unlock(&V.mu); continue; }
        if (!there) {
            for (uint32_t y = 0; y < m.h; y++) memcpy(va + y * st, b + y * m.w, m.w);
            for (uint32_t y = 0; y < m.h / 2; y++) memcpy(va + uv + y * st, b + (m.h + y) * m.w, m.w);
        }
        U32(f, 0x38) = m.w; U32(f, 0x3c) = m.h; U64(f, 0x30) = m.pts; U32(f, 0x50) = st * m.h; U32(f, 0x6c) = st * m.h / 2;
        if (V.start) V.start(V.user[1], f);
        V.full(V.user[2], f); if (!told++) note();
    }
    return NULL;
}
int vdec_open(void *cfg) {
    if (!cfg) return -1; if (V.port >= 0) return -16;
    V.port = port(); if (V.port < 0) { vdec_say(errno == EBUSY ? "another program has the video chip" : "this emulator was started without a pretend video chip"); return errno == EBUSY ? -16 : -2; }
    V.codec = U32(cfg, 0); V.empty = (cb_t)PTR(cfg, 8); V.start = (cb_t)PTR(cfg, 16); V.full = (cb_t)PTR(cfg, 24); V.err = (err_t)PTR(cfg, 32); for (int i = 0; i < 4; i++) V.user[i] = PTR(cfg, 40 + 8 * i);
    V.ns = V.nf = V.stop = V.on = 0; return 0;
}
int vdec_start(void *cfg) {
    void **pool = cfg ? PTR(cfg, 0x10) : NULL; if (V.port < 0 || V.on || !pool || !V.empty || !V.full) return -1;
    void **fr = pool[0]; if (!fr || !fr[0]) return -1;
    if (V.disk < 0) V.disk = disk();
    msg_t m = { 0x43563347, 1, U32(fr[0], 0x38), U32(fr[0], 0x3c), V.disk >= 0, 0, V.codec };      /* time 1: pictures may come on the disk */ if (out(&m, sizeof m)) return -1;
    if (pthread_create(&V.tx, NULL, sender, NULL)) return -1; if (pthread_create(&V.rx, NULL, reader, NULL)) return -1;
    V.on = 1; return 0;
}
int vdec_decstrm(void **q) {      /* {a frame to fill, or a stream buffer to read} */
    if (V.port < 0 || !q || (!q[0] == !q[1])) return -1; int r = 0; pthread_mutex_lock(&V.mu);
    if (q[0]) { if (V.nf < Q) { U32(q[0], 0x50) = 0; U32(q[0], 0x6c) = 0; V.frame[V.nf++] = q[0]; } else r = -1; } else if (V.ns < Q) V.strm[V.ns++] = q[1]; else r = -1;
    pthread_cond_broadcast(&V.cv); pthread_mutex_unlock(&V.mu); return r;
}
int vdec_stop(void) {
    if (!V.on) return 0; pthread_mutex_lock(&V.mu); V.stop = 1; pthread_cond_broadcast(&V.cv); pthread_mutex_unlock(&V.mu);
    pthread_join(V.tx, NULL); msg_t m = { 0x43563347, 3, 0, 0, 0, 0, 0 }; if (!out(&m, sizeof m)) pthread_join(V.rx, NULL); V.on = 0; return 0;      /* the computer outside says "the end" as well */
}
int vdec_close(void) { vdec_stop(); if (V.disk >= 0) close(V.disk); V.disk = -1; if (V.port >= 0) close(V.port); V.port = -1; return 0; }
