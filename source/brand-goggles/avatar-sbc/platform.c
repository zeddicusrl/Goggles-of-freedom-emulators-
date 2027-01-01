/* What the board's display and video chip are to AVATAR-SBC-VRX's screen program (view.c, unchanged), for the emulator. Linked into it.
 * Display: one monitor of 1920 x 1080 at 60 Hz with three layers, as view.c looks for them: the picture (NV12), and two with see-through dots for the
 * flight display and the menu. The two are put together and go to the emulator's screen (/dev/shm/fb0). Where the picture lies is passed on in
 * /dev/shm/hw: the emulator draws it itself, underneath. Video chip: nothing is decoded, every packet counts as a picture.
 * SPDX-License-Identifier: GPL-2.0-only */
#define _GNU_SOURCE
#include "drm_fourcc.h"
#include "vdecoder.h"
#include "xf86drmMode.h"
#include "../src/hw.h"
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
enum { W = 1920, H = 1080, CRTC = 1, CONN = 2, ENC = 3, VIDEO = 31, LOW = 32, HIGH = 33 };
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static hw_t *hw; static uint32_t *fb0;
static struct { uint64_t at, len; } mem[64]; static uint32_t nmem; static uint64_t end;      /* picture memory: parts of the file that stands for the display driver */
static struct { uint32_t handle, format; int used; } fbs[128];
static struct { uint32_t fb; } pl[2]; static uint8_t *view[2]; static uint32_t shown[2];
static void *map(const char *p, size_t n) { const int f = open(p, O_RDWR | O_CLOEXEC); void *m = f < 0 ? MAP_FAILED : mmap(0, n, PROT_READ | PROT_WRITE, MAP_SHARED, f, 0); if (f >= 0) close(f); return m == MAP_FAILED ? 0 : m; }

/* the display reads its memory 60 times a second. Here: 25 times, and only changed lines are passed on */
static void *scanout(void *fdp) {
    const int fd = (int)(intptr_t)fdp; static uint32_t was[2][W * H]; int fresh = 1;
    for (;; usleep(40000)) {
        int ch = 0; pthread_mutex_lock(&mu);
        for (int i = 0; i < 2; i++) if (pl[i].fb != shown[i]) {
            if (view[i]) munmap(view[i], W * H * 4); view[i] = 0; shown[i] = pl[i].fb; fresh = 1;
            if (pl[i].fb) { void *m = mmap(0, W * H * 4, PROT_READ, MAP_SHARED, fd, (off_t)mem[fbs[pl[i].fb].handle].at); view[i] = m == MAP_FAILED ? 0 : m; }
            if (!view[i]) memset(was[i], 0, sizeof was[i]);
        }
        for (int y = 0; y < H; y++) {
            int d = fresh; for (int i = 0; i < 2; i++) { uint32_t *o = was[i] + y * W; const uint8_t *n = view[i] ? view[i] + (size_t)y * W * 4 : 0; if (n && memcmp(o, n, W * 4)) { memcpy(o, n, W * 4); d = 1; } }
            if (!d) continue; ch = 1; const uint32_t *a = was[0] + y * W, *b = was[1] + y * W; uint32_t *o = fb0 + y * W;
            for (int x = 0; x < W; x++) { const uint32_t t = b[x], k = 255 - (t >> 24); if (!k || !a[x]) { o[x] = t; continue; } const uint32_t m = k + (k >> 7); o[x] = t + (((a[x] & 0xff00ff) * m >> 8) & 0xff00ff) + (((a[x] >> 8 & 0xff00ff) * m) & 0xff00ff00); }      /* both have their colours multiplied already */
        }
        fresh = 0; pthread_mutex_unlock(&mu); if (ch) __sync_fetch_and_add(&hw->pushes, 1);
    }
    return 0;
}
int drmSetClientCap(int fd, uint64_t cap, uint64_t v) { return 0; }
int drmSetMaster(int fd) {
    if (hw) return 0; hw = map(HW_PATH, sizeof *hw); fb0 = map(FB_PATH, FB_LEN); if (!hw || !fb0) { hw = 0; errno = ENODEV; return -1; }
    (void)!ftruncate(fd, 0); memset(fb0, 0, W * H * 4); hw->w = W; hw->h = H; hw->alpha = 2; hw->video = 0; __sync_fetch_and_add(&hw->pushes, 1); pthread_t t; pthread_create(&t, 0, scanout, (void *)(intptr_t)fd); return 0;
}
int drmIoctl(int fd, unsigned long what, void *arg) {
    if (what == DRM_IOCTL_MODE_CREATE_DUMB) { struct drm_mode_create_dumb *d = arg; if (nmem >= 63) { errno = ENOMEM; return -1; } d->pitch = d->width * d->bpp / 8; d->size = ((uint64_t)d->pitch * d->height + 4095) & ~4095ull;
        d->handle = ++nmem; mem[nmem].at = end; mem[nmem].len = d->size; end += d->size; return ftruncate(fd, (off_t)end); }
    if (what == DRM_IOCTL_MODE_MAP_DUMB) { struct drm_mode_map_dumb *m = arg; if (!m->handle || m->handle > nmem) { errno = ENOENT; return -1; } m->offset = mem[m->handle].at; return 0; }
    errno = EINVAL; return -1;
}
int drmPrimeFDToHandle(int fd, int prime, uint32_t *h) { *h = 64; return 0; }                /* the video chip's memory: nobody reads it */
drmModeRes *drmModeGetResources(int fd) { static uint32_t c = CRTC, o = CONN; static drmModeRes r = { 1, 1, &c, &o }; if (!hw) { errno = ENODEV; return 0; } return &r; }
drmModeConnector *drmModeGetConnector(int fd, uint32_t id) { static drmModeModeInfo m = { 148500, W, 2200, H, 1125, 60, 0 }; static uint32_t e = ENC; static drmModeConnector c; c = (drmModeConnector){ CONN, DRM_MODE_CONNECTOR_DisplayPort, DRM_MODE_CONNECTED, 1, 1, &m, &e }; return &c; }
drmModeEncoder *drmModeGetEncoder(int fd, uint32_t id) { static drmModeEncoder e = { ENC, 1 }; return &e; }
drmModePlaneRes *drmModeGetPlaneResources(int fd) { static uint32_t p[] = { VIDEO, LOW, HIGH }; static drmModePlaneRes r = { 3, p }; return &r; }
drmModePlane *drmModeGetPlane(int fd, uint32_t id) { static uint32_t v = DRM_FORMAT_NV12, a = DRM_FORMAT_ARGB8888; static __thread drmModePlane p; p = (drmModePlane){ 1, id == VIDEO ? &v : &a, id, id == VIDEO ? 0 : pl[id - LOW].fb, 1 }; return &p; }
void drmModeFreeResources(drmModeRes *p) {} void drmModeFreeConnector(drmModeConnector *p) {} void drmModeFreeEncoder(drmModeEncoder *p) {} void drmModeFreePlaneResources(drmModePlaneRes *p) {} void drmModeFreePlane(drmModePlane *p) {}
static int add(uint32_t handle, uint32_t format, uint32_t *fb) { pthread_mutex_lock(&mu); for (uint32_t i = 1; i < 128; i++) if (!fbs[i].used) { fbs[i].used = 1; fbs[i].handle = handle; fbs[i].format = format; *fb = i; pthread_mutex_unlock(&mu); return 0; } pthread_mutex_unlock(&mu); errno = ENOMEM; return -1; }
int drmModeAddFB(int fd, uint32_t w, uint32_t h, uint8_t depth, uint8_t bpp, uint32_t pitch, uint32_t handle, uint32_t *fb) { return add(handle, 0, fb); }
int drmModeAddFB2(int fd, uint32_t w, uint32_t h, uint32_t format, const uint32_t h4[4], const uint32_t p4[4], const uint32_t o4[4], uint32_t *fb, uint32_t flags) { return add(h4[0], format, fb); }
int drmModeRmFB(int fd, uint32_t fb) { pthread_mutex_lock(&mu); if (fb < 128) fbs[fb].used = 0; for (int i = 0; i < 2; i++) if (fb && pl[i].fb == fb) pl[i].fb = 0; pthread_mutex_unlock(&mu); return 0; }
int drmModeSetCrtc(int fd, uint32_t crtc, uint32_t fb, uint32_t x, uint32_t y, uint32_t *conn, int n, drmModeModeInfo *m) { return 0; }
int drmModeSetPlane(int fd, uint32_t plane, uint32_t crtc, uint32_t fb, uint32_t flags, int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t sx, uint32_t sy, uint32_t sw, uint32_t sh) {
    if (plane == LOW || plane == HIGH) { pthread_mutex_lock(&mu); const int ok = !fb || (fb < 128 && fbs[fb].used && fbs[fb].format == DRM_FORMAT_ARGB8888); if (ok) pl[plane - LOW].fb = fb; pthread_mutex_unlock(&mu); if (!ok) errno = EINVAL; return ok ? 0 : -1; }
    if (plane != VIDEO) { errno = EINVAL; return -1; } if (!fb) { hw->video = 0; return 0; }
    if (!w || !h || !sw || x < 0 || y < 0 || x + w > W || y + h > H) { errno = ERANGE; return -1; }
    hw->at[0] = (uint32_t)x; hw->at[1] = (uint32_t)y; hw->at[2] = w; hw->at[3] = h; hw->at[4] = sx >> 16; hw->at[5] = sw >> 16; hw->video = 1;
    struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); const uint64_t per = 16667, now = (uint64_t)t.tv_sec * 1000000 + (uint64_t)t.tv_nsec / 1000; usleep((useconds_t)(per - now % per)); return 0;      /* the real one returns at the next refresh */
}

/* ------------------------------------------------ video chip */
struct VideoDecoder { int x; }; static struct VideoDecoder dec; static struct ScMemOpsS ops; static char inbuf[(2 << 20) + 64], pix[1280 * 736 * 3 / 2];
static VideoPicture pics[8]; static int state[8]; static int64_t queue[8]; static int qn; static pthread_mutex_t vm = PTHREAD_MUTEX_INITIALIZER;      /* state: 0 free, 1 finished, 2 with the program */
struct ScMemOpsS *MemAdapterGetOpsS(void) { return &ops; } int CdcMemOpen(struct ScMemOpsS *m) { return 0; } void CdcMemClose(struct ScMemOpsS *m) {} void CdcMemFlushCache(struct ScMemOpsS *m, void *p, int n) {}
VideoDecoder *CreateVideoDecoder(void) { return &dec; } void DestroyVideoDecoder(VideoDecoder *d) {} int InitializeVideoDecoder(VideoDecoder *d, VideoStreamInfo *i, VConfig *c) { return 0; } int ReopenVideoEngine(VideoDecoder *d, VConfig *c, VideoStreamInfo *i) { return 0; }
int RequestVideoStreamBuffer(VideoDecoder *d, int n, char **a, int *an, char **b, int *bn, int x) { *a = inbuf; *an = n <= (int)sizeof inbuf ? n : 0; *b = 0; *bn = 0; return n <= (int)sizeof inbuf ? 0 : -1; }
int SubmitVideoStreamData(VideoDecoder *d, VideoStreamDataInfo *i, int x) { pthread_mutex_lock(&vm); if (qn < 8) queue[qn++] = i->nPts; pthread_mutex_unlock(&vm); return 0; }
int DecodeVideoStream(VideoDecoder *d, int a, int b, int c, int64_t t) {
    int r = VDECODE_RESULT_NO_BITSTREAM; pthread_mutex_lock(&vm);
    if (qn) { r = VDECODE_RESULT_NO_FRAME_BUFFER; for (int i = 0; i < 8; i++) if (!state[i]) { pics[i] = (VideoPicture){ 1280, 736, 1280, 100 + i, 0, queue[0], pix, pix + 1280 * 736 }; state[i] = 1; memmove(queue, queue + 1, sizeof queue - sizeof *queue); qn--; r = VDECODE_RESULT_FRAME_DECODED; break; } }
    pthread_mutex_unlock(&vm); return r;
}
VideoPicture *RequestPicture(VideoDecoder *d, int x) { VideoPicture *p = 0; pthread_mutex_lock(&vm); for (int i = 0; i < 8 && !p; i++) if (state[i] == 1) { state[i] = 2; p = &pics[i]; } pthread_mutex_unlock(&vm); return p; }
int ReturnPicture(VideoDecoder *d, VideoPicture *p) { pthread_mutex_lock(&vm); state[p - pics] = 0; pthread_mutex_unlock(&vm); return 0; }
/* view.c loads the H.265 part of the closed library by hand */
static void plugin(void) {} void *emu_dlopen(const char *n, int f) { return &dec; } void *emu_dlsym(void *h, const char *n) { return !strcmp(n, "CedarPluginVDInit") ? (void *)plugin : 0; } char *emu_dlerror(void) { return "stand-in"; }
