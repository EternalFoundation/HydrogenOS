/* SPDX-License-Identifier: MIT */
#ifndef HYPRX_DRM_H
#define HYPRX_DRM_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    HYPRX_GPU_VENDOR_UNKNOWN = 0,
    HYPRX_GPU_VENDOR_AMD,       /* amdgpu */
    HYPRX_GPU_VENDOR_INTEL,     /* i915 / xe */
    HYPRX_GPU_VENDOR_VIRTIO,    /* virtio_gpu */
    HYPRX_GPU_VENDOR_SIMPLEDRM  /* fallback UEFI/GOP */
} hyprx_gpu_vendor_t;

typedef struct {
    int drm_fd;
    char device_path[64];
    char driver_name[32];
    hyprx_gpu_vendor_t vendor;
    bool supports_atomic_kms;
    bool supports_gbm;
    bool supports_vulkan_hint;
    uint32_t preferred_width;
    uint32_t preferred_height;
    uint32_t refresh_hz;
} hyprx_display_device_t;

/* Opens and inspects a DRM node (e.g. "/dev/dri/card0") via libdrm. */
int hyprx_drm_probe(const char *node_path, hyprx_display_device_t *out_dev);

/* Closes an opened DRM descriptor safely. */
void hyprx_drm_close(hyprx_display_device_t *dev);

/* Maps kernel DRM driver name (e.g. "amdgpu", "i915", "xe") to vendor enum. */
hyprx_gpu_vendor_t hyprx_classify_driver(const char *driver_name);

#ifdef __cplusplus
}
#endif

#endif /* HYPRX_DRM_H */
