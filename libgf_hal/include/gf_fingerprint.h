// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    GF_EVENT_UNKNOWN = 0,
    GF_EVENT_FINGER_DOWN = 2,
    GF_EVENT_FINGER_UP = 4,
    GF_EVENT_UI_READY = 0x3fc,
    GF_EVENT_UI_DISAPPEAR = 0x3fb,
} gf_event_type_t;

typedef enum {
    GF_FINGERPRINT_ERROR = -1,
    GF_FINGERPRINT_ACQUIRED = 1,
    GF_FINGERPRINT_TEMPLATE_ENROLLING = 2,
    GF_FINGERPRINT_TEMPLATE_REMOVED = 3,
    GF_FINGERPRINT_AUTHENTICATED = 4,
    GF_FINGERPRINT_ENUMERATED = 5,
} gf_fingerprint_msg_type_t;

typedef struct {
    uint32_t gid;
    uint32_t fid;
    uint16_t samples_remaining;
    uint16_t reserved;
} gf_fingerprint_enroll_t;

typedef struct {
    uint32_t gid;
    uint32_t fid;
    uint8_t hat[69];
    uint8_t reserved[3];
} gf_fingerprint_auth_t;

typedef struct {
    uint32_t gid;
    uint32_t fid;
    uint32_t count;
} gf_fingerprint_remove_t;

typedef struct {
    uint32_t acquired_info;
} gf_fingerprint_acquired_t;

typedef struct {
    int32_t error;
} gf_fingerprint_error_t;

typedef struct gf_fingerprint_msg {
    int32_t type;
    uint32_t alignment;
    union {
        gf_fingerprint_error_t error;
        gf_fingerprint_enroll_t enroll;
        gf_fingerprint_remove_t remove;
        gf_fingerprint_acquired_t acquired;
        gf_fingerprint_auth_t authenticated;
        uint8_t raw[80];
    } data;
} gf_fingerprint_msg_t;

static_assert(sizeof(gf_fingerprint_msg_t) == 88, "Goodix message extent must be 88 bytes");
static_assert(offsetof(gf_fingerprint_msg_t, data) == 8, "Goodix message data offset");

typedef void (*gf_fingerprint_notify_t)(const gf_fingerprint_msg_t *);

#ifdef __cplusplus
}
#endif
