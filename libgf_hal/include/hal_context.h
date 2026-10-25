// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <stdint.h>
#include <stddef.h>
#include "gf_error.h"
#include "gf_fingerprint.h"

namespace goodix {

class FingerprintCore;
class EventCenter;
class Device;
class CaEntry;
class HalDsp;

class HalContext {
public:
    HalContext();
    virtual ~HalContext();

    virtual int32_t init();
    virtual int32_t deinit();
    virtual void destroy();
    virtual int32_t reInit();
    virtual int32_t invokeCommand(void *cmd, int32_t len);
    virtual int32_t onExtModuleCommand(int32_t cmd, const int8_t *in, uint32_t in_len, int8_t **out, uint32_t *out_len);
    virtual void createExtModules(void *param);
    virtual HalDsp *getDsp();

    // Virtual slots expected by fingerprint_hal.cpp wrapper:
    virtual void onUiReady();      // slot 8
    virtual void onUiVanished();   // slot 9
    virtual void onReserved1();    // slot 10
    virtual void onReserved2();    // slot 11
    virtual void onReserved3();    // slot 12
    virtual void onReserved4();    // slot 13
    virtual void onReserved5();    // slot 14
    virtual void onReserved6();    // slot 15
    virtual void onHbmReady(uint32_t param, uint32_t extra); // slot 16

    FingerprintCore *mFingerprintCore; // +0x08
    void *mExtModules;                 // +0x10
    void *mSensor;                     // +0x18
    void *mAlgo;                       // +0x20
    EventCenter *mEventCenter;         // +0x28
    Device *mDevice;                   // +0x30
    CaEntry *mCaEntry;                 // +0x38
    HalDsp *mHalDsp;                   // +0x40
    void *mHalDump;                    // +0x48
    void *mMsgBus;                     // +0x50
    uint8_t mReserved[0xb8];           // padding to 0x110
};

class HalContextExt : public HalContext {
public:
    HalContextExt();
    virtual ~HalContextExt() override;

    virtual int32_t init() override;
    virtual int32_t deinit() override;

    uint8_t mExtReserved[0x10];        // total size 0x120
};

static_assert(sizeof(HalContextExt) == 0x120, "HalContextExt extent must match captured 0x120 bytes");

} // namespace goodix
