/* SPDX-License-Identifier: MIT */
#include "hyprx/hyprx_drm.h"

#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include <xf86drm.h>
#include <xf86drmMode.h>

hyprx_gpu_vendor_t hyprx_classify_driver(const char *driver_name) {
    if (!driver_name) return HYPRX_GPU_VENDOR_UNKNOWN;
    if (strcmp(driver_name, "amdgpu") == 0) return HYPRX_GPU_VENDOR_AMD;
    if (strcmp(driver_name, "i915") == 0 || strcmp(driver_name, "xe") == 0) {
        return HYPRX_GPU_VENDOR_INTEL;
    }
    if (strcmp(driver_name, "virtio_gpu") == 0) return HYPRX_GPU_VENDOR_VIRTIO;
    if (strcmp(driver_name, "simpledrm") == 0) return HYPRX_GPU_VENDOR_SIMPLEDRM;
    return HYPRX_GPU_VENDOR_UNKNOWN;
}

int hyprx_drm_probe(const char *node_path, hyprx_display_device_t *out_dev) {
    if (!node_path || !out_dev) return -EINVAL;
    memset(out_dev, 0, sizeof(*out_dev));
    out_dev->drm_fd = -1;

    int fd = open(node_path, O_RDWR | O_CLOEXEC);
    if (fd < 0) return -errno;

    drmVersionPtr ver = drmGetVersion(fd);
    if (!ver) {
        close(fd);
        return -EIO;
    }

    out_dev->drm_fd = fd;
    strncpy(out_dev->device_path, node_path, sizeof(out_dev->device_path) - 1);
    if (ver->name) {
        strncpy(out_dev->driver_name, ver->name, sizeof(out_dev->driver_name) - 1);
    }
    out_dev->vendor = hyprx_classify_driver(out_dev->driver_name);
    out_dev->supports_atomic_kms = (drmSetClientCap(fd, DRM_CLIENT_CAP_ATOMIC, 1) == 0);
    out_dev->supports_gbm = true; /* Verified at runtime during gbm_create_device() */
    out_dev->supports_vulkan_hint = (out_dev->vendor == HYPRX_GPU_VENDOR_AMD ||
                                     out_dev->vendor == HYPRX_GPU_VENDOR_INTEL ||
                                     out_dev->vendor == HYPRX_GPU_VENDOR_VIRTIO);
    drmFreeVersion(ver);

    drmModeResPtr res = drmModeGetResources(fd);
    if (res) {
        for (int i = 0; i < res->count_connectors; ++i) {
            drmModeConnectorPtr conn = drmModeGetConnector(fd, res->connectors[i]);
            if (!conn) continue;
            if (conn->connection == DRM_MODE_CONNECTED && conn->count_modes > 0) {
                const drmModeModeInfo *m = &conn->modes[0];
                out_dev->preferred_width = m->hdisplay;
                out_dev->preferred_height = m->vdisplay;
                out_dev->refresh_hz = m->vrefresh;
                drmModeFreeConnector(conn);
                break;
            }
            drmModeFreeConnector(conn);
        }
        drmModeFreeResources(res);
    }

    return 0;
}

void hyprx_drm_close(hyprx_display_device_t *dev) {
    if (!dev) return;
    if (dev->drm_fd >= 0) {
        close(dev->drm_fd);
        dev->drm_fd = -1;
    }
}
