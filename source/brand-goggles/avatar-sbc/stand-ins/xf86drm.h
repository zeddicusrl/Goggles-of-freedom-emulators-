/* Stand-in for libdrm in the emulator: only what AVATAR-SBC-VRX's view.c and ui.h use. Bodies: ../platform.c. SPDX: GPL-2.0-only */
#pragma once
#include <stdint.h>
#include <stddef.h>
#define DRM_CLIENT_CAP_UNIVERSAL_PLANES 2
enum { DRM_IOCTL_MODE_CREATE_DUMB = 1, DRM_IOCTL_MODE_MAP_DUMB };
struct drm_mode_create_dumb { uint32_t height, width, bpp, flags, handle, pitch; uint64_t size; };
struct drm_mode_map_dumb { uint32_t handle, pad; uint64_t offset; };
int drmIoctl(int fd, unsigned long what, void *arg);
int drmSetClientCap(int fd, uint64_t cap, uint64_t v);
int drmSetMaster(int fd);
int drmPrimeFDToHandle(int fd, int prime, uint32_t *handle);
