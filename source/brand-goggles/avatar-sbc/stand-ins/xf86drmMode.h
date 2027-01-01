/* Stand-in for libdrm's mode functions, see xf86drm.h. SPDX: GPL-2.0-only */
#pragma once
#include "xf86drm.h"
#define DRM_MODE_CONNECTED 1
#define DRM_MODE_CONNECTOR_DisplayPort 10
#define DRM_MODE_CONNECTOR_HDMIA 11
#define DRM_MODE_CONNECTOR_WRITEBACK 18
#define DRM_MODE_FLAG_INTERLACE (1 << 4)
typedef struct { uint32_t clock; uint16_t hdisplay, htotal, vdisplay, vtotal; uint32_t vrefresh, flags; } drmModeModeInfo;
typedef struct { int count_crtcs, count_connectors; uint32_t *crtcs, *connectors; } drmModeRes;
typedef struct { uint32_t connector_id, connector_type; int connection, count_modes, count_encoders; drmModeModeInfo *modes; uint32_t *encoders; } drmModeConnector;
typedef struct { uint32_t encoder_id, possible_crtcs; } drmModeEncoder;
typedef struct { uint32_t count_planes, *planes; } drmModePlaneRes;
typedef struct { uint32_t count_formats, *formats, plane_id, fb_id, possible_crtcs; } drmModePlane;
drmModeRes *drmModeGetResources(int fd); void drmModeFreeResources(drmModeRes *);
drmModeConnector *drmModeGetConnector(int fd, uint32_t id); void drmModeFreeConnector(drmModeConnector *);
drmModeEncoder *drmModeGetEncoder(int fd, uint32_t id); void drmModeFreeEncoder(drmModeEncoder *);
drmModePlaneRes *drmModeGetPlaneResources(int fd); void drmModeFreePlaneResources(drmModePlaneRes *);
drmModePlane *drmModeGetPlane(int fd, uint32_t id); void drmModeFreePlane(drmModePlane *);
int drmModeAddFB(int fd, uint32_t w, uint32_t h, uint8_t depth, uint8_t bpp, uint32_t pitch, uint32_t handle, uint32_t *fb);
int drmModeAddFB2(int fd, uint32_t w, uint32_t h, uint32_t format, const uint32_t h4[4], const uint32_t p4[4], const uint32_t o4[4], uint32_t *fb, uint32_t flags);
int drmModeRmFB(int fd, uint32_t fb);
int drmModeSetCrtc(int fd, uint32_t crtc, uint32_t fb, uint32_t x, uint32_t y, uint32_t *conn, int n, drmModeModeInfo *m);
int drmModeSetPlane(int fd, uint32_t plane, uint32_t crtc, uint32_t fb, uint32_t flags, int32_t x, int32_t y, uint32_t w, uint32_t h, uint32_t sx, uint32_t sy, uint32_t sw, uint32_t sh);
