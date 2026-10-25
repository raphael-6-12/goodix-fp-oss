// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <stdint.h>
#include <pthread.h>

namespace goodix {

class HalContext;

class Device {
public:
    Device(HalContext *context);
    virtual ~Device();

    virtual int32_t openDevice();
    virtual int32_t closeDevice();
    virtual int32_t reset();
    virtual int32_t enablePower();
    virtual int32_t disablePower();
    virtual int32_t enableSpiClk();
    virtual int32_t disableSpiClk();
    virtual int32_t enableIrq();
    virtual int32_t disableIrq();

    HalContext *mContext;
    int32_t mFd;
    pthread_mutex_t mDeviceLock;
};

} // namespace goodix
