// SPDX-License-Identifier: Apache-2.0
#include "hal_abi.h"

#include <android/log.h>
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <poll.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/system_properties.h>
#include <unistd.h>

#define EXPORT __attribute__((visibility("default")))
#define TAG "[GF_HAL]"
#define BOOST_TAG "[GF_HAL][XIAOMI_BOOST]"

EXPORT int get_force_path(char *);
EXPORT void gf_finger_pressure_detecting_thread(void *);
EXPORT void gf_hal_set_hbm_cyan_status(uint32_t);
EXPORT int xiaomi_perf_lock_init();
EXPORT void xiaomi_perf_lock_acquire(int);
EXPORT void xiaomi_perf_lock_release();

extern "C" const char *TP_VENDOR_LIST[3];
extern "C" int hbm_fd;
extern "C" void *goodix_cpp_new(size_t) __asm__("_Znwm");

namespace {

struct HalContextStorage {
    void *vtable;
    void *fingerprint_core;
    void *extension_context;
    uint8_t reserved[0x108];
};

struct GoodixMessage {
    int32_t type;
    uint32_t alignment;
    uint8_t data[80];
};
static_assert(sizeof(GoodixMessage) == 88, "Goodix callback message extent");
static_assert(offsetof(GoodixMessage, data) == 8, "aligned fingerprint message union");
static_assert(sizeof(input_event) == 24, "64-bit Linux input_event ABI");
static_assert(offsetof(input_event, value) == 20, "64-bit input_event value offset");

using GoodixNotify = void (*)(const GoodixMessage *);
using PerfLockAcquire = int (*)(int, int, int *, int);
using PerfLockRelease = int (*)(int);

constexpr size_t kDeviceAllocationSize = 0xf0;
constexpr unsigned long kInputNameIoctl = 0x804f4506;
constexpr int32_t kInputTooLong = 0x3fb;
constexpr int32_t kHbmReady = 0x3fc;
constexpr uint32_t kFingerDownEvent = 2;
constexpr uint32_t kFingerUpEvent = 4;

HalContextStorage *g_context;
pthread_t g_pressure_thread;
void *g_perf_handle;
PerfLockAcquire g_perf_lock_acquire;
PerfLockRelease g_perf_lock_release;
int g_perf_lock_handle;

const int32_t kPerfLockParams[26] = {
    0x40c00000, 1,       0x40804000, 0x0fff, 0x40804100, 0x0fff,
    0x40804200, 0x0fff,  0x40800000, 0x0fff, 0x40800100, 0x0fff,
    0x40800200, 0x0fff,  0x41800000, 0x008c, 0x40400000, 1,
    0x42c10000, 1,       0x43000000, 0x00ff, 0x43400000, 0xffff,
    0x4281c000, 2000,
};
static_assert(sizeof(kPerfLockParams) == 104, "captured perf-lock argument extent");

extern "C" void goodix_hal_context_ctor(void *)
    __asm__("_ZN6goodix13HalContextExtC1Ev");
extern "C" uint64_t goodix_pre_enroll(void *) __asm__("_ZN6goodix15FingerprintCore9preEnrollEv");
extern "C" int32_t goodix_enroll(void *, const void *, uint32_t, uint32_t)
    __asm__("_ZN6goodix15FingerprintCore6enrollEPKvjj");
extern "C" int32_t goodix_post_enroll(void *)
    __asm__("_ZN6goodix15FingerprintCore10postEnrollEv");
extern "C" uint64_t goodix_get_authenticator_id(void *)
    __asm__("_ZN6goodix15FingerprintCore18getAuthenticatorIdEv");
extern "C" int32_t goodix_cancel(void *, bool)
    __asm__("_ZN6goodix15FingerprintCore6cancelEb");
extern "C" int32_t goodix_enumerate(void *)
    __asm__("_ZN6goodix15FingerprintCore9enumerateEv");
extern "C" int32_t goodix_remove(void *, uint32_t, uint32_t)
    __asm__("_ZN6goodix15FingerprintCore6removeEjj");
extern "C" int32_t goodix_set_active_group(void *, uint32_t, const char *)
    __asm__("_ZN6goodix15FingerprintCore14setActiveGroupEjPKc");
extern "C" int32_t goodix_authenticate(void *, uint64_t, uint32_t)
    __asm__("_ZN6goodix15FingerprintCore12authenticateEmj");
extern "C" void goodix_set_notify(void *, GoodixNotify)
    __asm__("_ZN6goodix15FingerprintCore9setNotifyEPFvPK18gf_fingerprint_msgE");
extern "C" void goodix_set_client_cancel(void *, bool)
    __asm__("_ZN6goodix21XiaoMiFingerprintCore15setClientCancelEb");
extern "C" int32_t goodix_is_work_mode(void *)
    __asm__("_ZN6goodix21XiaoMiFingerprintCore10isWorkModeEv");
extern "C" void goodix_event_post(void *, int32_t)
    __asm__("_ZN6goodix11EventCenter9postEventE15gf_event_type_t");
extern "C" void goodix_register_service(void *)
    __asm__("_ZN6goodix15registerServiceEPNS_10HalContextE");

extern "C" int property_get(const char *, char *, const char *);

void *core(HalContextStorage *context)
{
    return *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(context) + 8);
}

void *extension_context(HalContextStorage *context)
{
    return *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(context) + 0x10);
}

void call_context_slot(HalContextStorage *context, size_t slot)
{
    auto *vtable = *reinterpret_cast<void ***>(context);
    reinterpret_cast<void (*)(void *)>(vtable[slot])(context);
}

void notify_acquired(fingerprint_device_t *device, int32_t acquired)
{
    GoodixMessage message{};
    message.type = 1;
    memcpy(message.data, &acquired, sizeof(acquired));
    device->notify(&message);
}

static int close_device(hw_device_t *common)
{
    auto *device = reinterpret_cast<fingerprint_device_t *>(common);
    if (!device || !g_context) {
        __android_log_print(ANDROID_LOG_ERROR, TAG, "no device");
        return -1;
    }
    call_context_slot(g_context, 3);
    free(device);
    call_context_slot(g_context, 1);
    g_context = nullptr;
    return 0;
}

static int set_notify(fingerprint_device_t *device, fingerprint_notify_t callback)
{
    __android_log_print(ANDROID_LOG_DEBUG, TAG, "set_notify_callback");
    device->notify = callback;
    goodix_set_notify(core(g_context), reinterpret_cast<GoodixNotify>(callback));
    return 0;
}

static uint64_t pre_enroll(fingerprint_device_t *)
{
    return goodix_pre_enroll(core(g_context));
}

static int enroll(fingerprint_device_t *, const void *hat, uint32_t gid, uint32_t timeout)
{
    return goodix_enroll(core(g_context), hat, gid, timeout);
}

static int post_enroll(fingerprint_device_t *)
{
    return goodix_post_enroll(core(g_context));
}

static uint64_t get_authenticator_id(fingerprint_device_t *)
{
    return goodix_get_authenticator_id(core(g_context));
}

static int cancel(fingerprint_device_t *)
{
    __android_log_print(ANDROID_LOG_DEBUG, TAG, "fingerprint_cancel");
    goodix_set_client_cancel(core(g_context), true);
    int result = goodix_cancel(core(g_context), true);
    goodix_set_client_cancel(core(g_context), false);
    return result;
}

static int enumerate(fingerprint_device_t *)
{
    __android_log_print(ANDROID_LOG_DEBUG, TAG, "fingerprint_enumerate");
    goodix_set_client_cancel(core(g_context), true);
    int result = goodix_enumerate(core(g_context));
    goodix_set_client_cancel(core(g_context), false);
    return result;
}

static int remove(fingerprint_device_t *, uint32_t gid, uint32_t fid)
{
    __android_log_print(ANDROID_LOG_DEBUG, TAG, "fingerprint_remove");
    goodix_set_client_cancel(core(g_context), true);
    int result = goodix_remove(core(g_context), gid, fid);
    goodix_set_client_cancel(core(g_context), false);
    return result;
}

static int set_active_group(fingerprint_device_t *, uint32_t gid, const char *path)
{
    goodix_set_client_cancel(core(g_context), true);
    int result = goodix_set_active_group(core(g_context), gid, path);
    goodix_set_client_cancel(core(g_context), false);
    return result;
}

static int authenticate(fingerprint_device_t *, uint64_t operation_id, uint32_t gid)
{
    return goodix_authenticate(core(g_context), operation_id, gid);
}

static int ext_cmd(fingerprint_device_t *device, int32_t command, int32_t parameter)
{
    __android_log_print(ANDROID_LOG_INFO, TAG, "[%s]receive MIUI cmd=%u, param=%u",
                        "goodix_extCmd", static_cast<uint32_t>(command),
                        static_cast<uint32_t>(parameter));
    const uint32_t cmd = static_cast<uint32_t>(command) & 0xff;
    uint32_t param = static_cast<uint32_t>(parameter);
    if (cmd == 10 && param != 0) {
        if (param - 3 < 2)
            --param;
        auto *stage = extension_context(g_context);
        auto *vtable = *reinterpret_cast<void ***>(stage);
        reinterpret_cast<void (*)(void *, uint32_t, uint32_t)>(vtable[16])(stage, param, 0);
        reinterpret_cast<void (*)(void *)>(vtable[8])(stage);
        __android_log_print(ANDROID_LOG_INFO, TAG, "[%s] HBM and Green spot ready",
                            "goodix_extCmd");
        notify_acquired(device, kHbmReady);
    } else if (cmd == 10) {
        __android_log_print(ANDROID_LOG_INFO, TAG, "[%s]HBM or Green Spot vanished",
                            "goodix_extCmd");
        auto *stage = extension_context(g_context);
        auto *vtable = *reinterpret_cast<void ***>(stage);
        reinterpret_cast<void (*)(void *)>(vtable[9])(stage);
    } else if (cmd == 11) {
        __android_log_print(ANDROID_LOG_WARN, TAG, "[%s] receive saved layer before lock ",
                            "goodix_extCmd");
        notify_acquired(device, kInputTooLong);
    }
    return 0;
}

static int open_device(const hw_module_t *module, const char *, hw_device_t **out)
{
    if (!out) {
        __android_log_print(ANDROID_LOG_ERROR, TAG, "NULL device on open");
        return -22;
    }

    auto *device = static_cast<fingerprint_device_t *>(malloc(kDeviceAllocationSize));
    if (!device) {
        __android_log_print(ANDROID_LOG_ERROR, TAG, "out of memory");
        return -22;
    }
    memset(device, 0, kDeviceAllocationSize);
    device->common.tag = HARDWARE_DEVICE_TAG;
    device->common.version = FINGERPRINT_MODULE_API_VERSION_2_1;
    device->common.module = const_cast<hw_module_t *>(module);
    device->common.close = close_device;
    device->set_notify = set_notify;
    device->pre_enroll = pre_enroll;
    device->enroll = enroll;
    device->post_enroll = post_enroll;
    device->get_authenticator_id = get_authenticator_id;
    device->cancel = cancel;
    device->enumerate = enumerate;
    device->remove = remove;
    device->set_active_group = set_active_group;
    device->authenticate = authenticate;
    device->ext_cmd = ext_cmd;

    if (g_context)
        call_context_slot(g_context, 1);
    auto *context = static_cast<HalContextStorage *>(goodix_cpp_new(0x120));
    goodix_hal_context_ctor(context);
    g_context = context;
    auto **vtable = *reinterpret_cast<void ***>(context);
    int result = reinterpret_cast<int (*)(void *)>(vtable[2])(context);
    if (result != 0) {
        free(device);
        call_context_slot(g_context, 1);
        g_context = nullptr;
        return -22;
    }

    hbm_fd = open("/sys/class/drm/card0-DSI-1/disp_param", O_RDWR);
    goodix_register_service(context);
    *out = &device->common;
    xiaomi_perf_lock_init();
    result = pthread_create(&g_pressure_thread, nullptr,
                            reinterpret_cast<void *(*)(void *)>(gf_finger_pressure_detecting_thread),
                            nullptr);
    if (result != 0) {
        __android_log_print(ANDROID_LOG_ERROR, TAG,
                            "[%s] finger pressure pthread_create failed",
                            "gf_finger_pressure_detecting_thread");
        return 0x3f9;
    }
    __android_log_print(ANDROID_LOG_INFO, TAG,
                        "[%s] finger pressure pthread_create success",
                        "gf_finger_pressure_detecting_thread");
    return 0;
}

hw_module_methods_t g_module_methods = {open_device};

}  // namespace

extern "C" {
EXPORT fingerprint_module_t HMI = {{
    HARDWARE_MODULE_TAG,
    FINGERPRINT_MODULE_API_VERSION_2_1,
    HARDWARE_HAL_API_VERSION,
    "fingerprint",
    "Goodix Fingerprint HAL",
    "Goodix",
    &g_module_methods,
    nullptr,
    {},
}};

EXPORT const char *TP_VENDOR_LIST[3] = {"fts", "fts_ts", "goodix_ts"};
EXPORT int hbm_fd;
}

EXPORT int get_force_path(char *out)
{
    DIR *directory = opendir("/dev/input");
    if (!directory)
        return 0x438;

    __android_log_print(ANDROID_LOG_DEBUG, TAG,
                        "[%s] TP have %d default vendor", "get_force_path", 3);
    struct dirent *entry;
    char path[200] = {};
    int result = 0x438;
    while ((entry = readdir(directory)) != nullptr) {
        if (entry->d_name[0] == '.')
            continue;
        snprintf(path, sizeof(path), "/dev/input/%s", entry->d_name);
        int fd = open(path, O_RDWR);
        if (fd < 0) {
            __android_log_print(ANDROID_LOG_ERROR, TAG, "[%s] open %s fail",
                                "get_force_path", path);
            continue;
        }
        char name[80] = {};
        int ioctl_result = ioctl(fd, kInputNameIoctl, name);
        close(fd);
        if (ioctl_result > 0)
            __android_log_print(ANDROID_LOG_DEBUG, TAG,
                                "[%s] get %s name=%s for %s",
                                "get_force_path", path, name, "goodix_ts");
        if (ioctl_result > 0 &&
            (strcmp(name, TP_VENDOR_LIST[0]) == 0 ||
             strcmp(name, TP_VENDOR_LIST[1]) == 0 ||
             strcmp(name, TP_VENDOR_LIST[2]) == 0)) {
            memcpy(out, path, strlen(path) + 1);
            __android_log_print(ANDROID_LOG_INFO, TAG,
                                "[%s] touch_event_path = %s",
                                "get_force_path", out);
            result = 0;
            break;
        }
    }
    closedir(directory);
    return result;
}

EXPORT void gf_finger_pressure_detecting_thread(void *argument)
{
    (void)argument;
    __android_log_print(ANDROID_LOG_DEBUG, TAG,
                        "[%s] GF ressure handler thread started, handle=%p",
                        "gf_finger_pressure_detecting_thread", argument);
    char path[264] = {};
    int result = get_force_path(path);
    if (result != 0) {
        __android_log_print(ANDROID_LOG_ERROR, TAG,
                            "[%s] open force file error = %d",
                            "gf_finger_pressure_detecting_thread", result);
        pthread_exit(nullptr);
    }
    int fd = open(path, O_NONBLOCK);
    if (fd < 0) {
        __android_log_print(ANDROID_LOG_ERROR, TAG, "[%s] open error is %s\n",
                            "gf_finger_pressure_detecting_thread", strerror(errno));
        pthread_exit(nullptr);
    }

    struct pollfd poll_fd = {fd, POLLIN, 0};
    for (;;) {
        struct input_event event{};
        int poll_result;
        ssize_t bytes;
        do {
            do {
                poll_result = poll(&poll_fd, 1, -1);
                bytes = read(fd, &event, sizeof(event));
            } while (poll_result != 1);
        } while (bytes == 0 || !(poll_fd.revents & POLLIN) || event.type != EV_KEY ||
                 event.code != 0x152);

        if (event.value == 1) {
            xiaomi_perf_lock_acquire(500);
            if (g_context && (goodix_is_work_mode(core(g_context)) & 1))
                goodix_event_post(*reinterpret_cast<void **>(
                                      reinterpret_cast<uint8_t *>(g_context) + 0x28),
                                  kFingerDownEvent);
            __android_log_print(ANDROID_LOG_INFO, TAG,
                                "[%s] touch panel detected finger down",
                                "gf_finger_pressure_detecting_thread");
        } else if (event.value == 0) {
            if (g_context && (goodix_is_work_mode(core(g_context)) & 1))
                goodix_event_post(*reinterpret_cast<void **>(
                                      reinterpret_cast<uint8_t *>(g_context) + 0x28),
                                  kFingerUpEvent);
            __android_log_print(ANDROID_LOG_INFO, TAG,
                                "[%s] touch panel detected finger up",
                                "gf_finger_pressure_detecting_thread");
        }
    }
}

EXPORT void gf_hal_set_hbm_cyan_status(uint32_t status)
{
    if (hbm_fd < 1) {
        hbm_fd = open("/sys/class/drm/card0-DSI-1/disp_param", O_RDWR);
        if (hbm_fd < 0) {
            __android_log_print(ANDROID_LOG_ERROR, TAG,
                                "[%s]hbm fd : open failed!",
                                "gf_hal_set_hbm_cyan_status");
            return;
        }
    }
    if (status == 0)
        write(hbm_fd, "0xF00000", 8);
    else if (status == 1)
        write(hbm_fd, "0x200000", 8);
}

EXPORT int xiaomi_perf_lock_init()
{
    if (g_perf_handle)
        return 0;
    char library[PROP_VALUE_MAX] = {};
    int result = property_get("ro.vendor.extension_library", library, "");
    if (result < 1) {
        __android_log_print(ANDROID_LOG_ERROR, BOOST_TAG,
                            "[GF_HAL][XIAOMI_BOOST] %s: Failed getting perf property \n",
                            "xiaomi_perf_lock_init");
        return -22;
    }
    g_perf_handle = dlopen(library, RTLD_NOW);
    if (!g_perf_handle) {
        __android_log_print(ANDROID_LOG_ERROR, BOOST_TAG,
                            "[GF_HAL][XIAOMI_BOOST] %s: Failed to open perf handle \n",
                            "xiaomi_perf_lock_init");
        return -22;
    }
    g_perf_lock_acquire = reinterpret_cast<PerfLockAcquire>(dlsym(g_perf_handle, "perf_lock_acq"));
    if (!g_perf_lock_acquire)
        return -22;
    g_perf_lock_release = reinterpret_cast<PerfLockRelease>(dlsym(g_perf_handle, "perf_lock_rel"));
    if (!g_perf_lock_release)
        return -22;
    __android_log_print(ANDROID_LOG_INFO, BOOST_TAG,
                        "[GF_HAL][XIAOMI_BOOST] %s: get Perf lock callback Success \n",
                        "xiaomi_perf_lock_init");
    return 0;
}

EXPORT void xiaomi_perf_lock_acquire(int duration)
{
    if (!g_perf_lock_acquire) {
        __android_log_print(ANDROID_LOG_ERROR, BOOST_TAG,
                            "[GF_HAL][XIAOMI_BOOST] %s: Incorrect params, Failed to acquire perf lock, err ",
                            "_xiaomi_perf_lock_acquire");
        return;
    }
    g_perf_lock_handle = g_perf_lock_acquire(g_perf_lock_handle, duration,
                                             const_cast<int32_t *>(kPerfLockParams), 26);
    __android_log_print(g_perf_lock_handle < 1 ? ANDROID_LOG_ERROR : ANDROID_LOG_DEBUG,
                        BOOST_TAG,
                        "[GF_HAL][XIAOMI_BOOST] %s: %s to acquire perf lock %d\n",
                        "_xiaomi_perf_lock_acquire",
                        g_perf_lock_handle < 1 ? "Failed" : "Success", g_perf_lock_handle);
}

EXPORT void xiaomi_perf_lock_release()
{
    if (g_perf_lock_release && g_perf_lock_handle > 0) {
        g_perf_lock_release(g_perf_lock_handle);
        __android_log_print(ANDROID_LOG_DEBUG, BOOST_TAG,
                            "[GF_HAL][XIAOMI_BOOST] %s: Success to release perf lock  %d\n",
                            "_xiaomi_perf_lock_release", g_perf_lock_handle);
        g_perf_lock_handle = 0;
        return;
    }
    __android_log_print(ANDROID_LOG_ERROR, BOOST_TAG,
                        "[GF_HAL][XIAOMI_BOOST] %s: Perf lock release error %d\n",
                        "_xiaomi_perf_lock_release", g_perf_lock_handle);
}
