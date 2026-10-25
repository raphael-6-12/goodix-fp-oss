#pragma once

#include <stddef.h>
#include <stdint.h>

struct hw_module_t;
struct hw_device_t;

struct hw_module_methods_t {
    int (*open)(const hw_module_t *, const char *, hw_device_t **);
};

struct hw_module_t {
    uint32_t tag;
    uint16_t module_api_version;
    uint16_t hal_api_version;
    const char *id;
    const char *name;
    const char *author;
    hw_module_methods_t *methods;
    void *dso;
    uint64_t reserved[25];
};

struct hw_device_t {
    uint32_t tag;
    uint32_t version;
    hw_module_t *module;
    uint64_t reserved[12];
    int (*close)(hw_device_t *);
};

using fingerprint_notify_t = void (*)(const void *);

struct fingerprint_device_t {
    hw_device_t common;
    fingerprint_notify_t notify;
    int (*set_notify)(fingerprint_device_t *, fingerprint_notify_t);
    uint64_t (*pre_enroll)(fingerprint_device_t *);
    int (*enroll)(fingerprint_device_t *, const void *, uint32_t, uint32_t);
    int (*post_enroll)(fingerprint_device_t *);
    uint64_t (*get_authenticator_id)(fingerprint_device_t *);
    int (*cancel)(fingerprint_device_t *);
    int (*enumerate)(fingerprint_device_t *);
    int (*remove)(fingerprint_device_t *, uint32_t, uint32_t);
    int (*set_active_group)(fingerprint_device_t *, uint32_t, const char *);
    int (*authenticate)(fingerprint_device_t *, uint64_t, uint32_t);
    int (*ext_cmd)(fingerprint_device_t *, int32_t, int32_t);
    void *reserved[3];
};

struct fingerprint_module_t {
    hw_module_t common;
};

static_assert(sizeof(hw_module_t) == 248, "arm64 hw_module_t ABI");
static_assert(sizeof(hw_device_t) == 120, "arm64 hw_device_t ABI");
static_assert(offsetof(hw_device_t, close) == 0x70, "hw_device close slot");
static_assert(offsetof(fingerprint_device_t, notify) == 0x78, "notify slot");
static_assert(offsetof(fingerprint_device_t, ext_cmd) == 0xd0, "extCmd slot");
static_assert(sizeof(fingerprint_device_t) == 0xf0, "captured allocation extent");

constexpr uint32_t HARDWARE_MODULE_TAG = 0x48574d54;
constexpr uint32_t HARDWARE_DEVICE_TAG = 0x48574454;
constexpr uint32_t FINGERPRINT_MODULE_API_VERSION_2_1 = 0x0201;
constexpr uint16_t HARDWARE_HAL_API_VERSION = 0x0100;
