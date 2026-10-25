// SPDX-License-Identifier: Apache-2.0
#include "hal_context.h"
#include "fingerprint_core.h"
#include "event_center.h"
#include "device.h"
#include "ca_entry.h"
#include "hal_dsp.h"
#include <android/log.h>
#include <string.h>

#define TAG "[GF_HAL][HalContext]"

namespace goodix {

HalContext::HalContext()
    : mFingerprintCore(nullptr), mExtModules(nullptr), mSensor(nullptr),
      mAlgo(nullptr), mEventCenter(nullptr), mDevice(nullptr),
      mCaEntry(nullptr), mHalDsp(nullptr), mHalDump(nullptr),
      mMsgBus(nullptr)
{
    memset(mReserved, 0, sizeof(mReserved));
}

HalContext::~HalContext()
{
    destroy();
}

int32_t HalContext::init()
{
    __android_log_print(ANDROID_LOG_INFO, TAG, "[%s] HalContext::init enter", "HalContext");
    if (!mDevice) mDevice = new Device(this);
    if (!mCaEntry) mCaEntry = new CaEntry(this);
    if (!mHalDsp) mHalDsp = new HalDsp(this);
    if (!mEventCenter) mEventCenter = new EventCenter(this);

    mDevice->openDevice();
    mDevice->enablePower();
    mDevice->reset();
    mCaEntry->startTap();
    mEventCenter->init();

    int32_t carveout_fd = -1;
    uint32_t carveout_len = 0;
    mCaEntry->getCarveoutIonHandle(&carveout_fd, &carveout_len);
    mHalDsp->initDsp(carveout_fd, carveout_len);

    __android_log_print(ANDROID_LOG_INFO, TAG, "[%s] HalContext::init exit success", "HalContext");
    return 0;
}

int32_t HalContext::deinit()
{
    __android_log_print(ANDROID_LOG_INFO, TAG, "[%s] HalContext::deinit enter", "HalContext");
    if (mHalDsp) mHalDsp->deinitDsp();
    if (mCaEntry) mCaEntry->shutdownTap();
    if (mDevice) mDevice->closeDevice();
    return 0;
}

void HalContext::destroy()
{
    deinit();
    delete mFingerprintCore; mFingerprintCore = nullptr;
    delete mEventCenter; mEventCenter = nullptr;
    delete mDevice; mDevice = nullptr;
    delete mCaEntry; mCaEntry = nullptr;
    delete mHalDsp; mHalDsp = nullptr;
}

int32_t HalContext::reInit()
{
    deinit();
    return init();
}

int32_t HalContext::invokeCommand(void *cmd, int32_t len)
{
    if (mCaEntry)
        return mCaEntry->sendCommand(cmd, len);
    return 0;
}

int32_t HalContext::onExtModuleCommand(int32_t cmd, const int8_t *in, uint32_t in_len, int8_t **out, uint32_t *out_len)
{
    (void)in; (void)in_len; (void)out; (void)out_len;
    __android_log_print(ANDROID_LOG_DEBUG, TAG, "[%s] onExtModuleCommand: 0x%x", "HalContext", cmd);
    return 0;
}

void HalContext::createExtModules(void *)
{
}

HalDsp *HalContext::getDsp()
{
    return mHalDsp;
}

void HalContext::onUiReady()
{
    __android_log_print(ANDROID_LOG_INFO, TAG, "[%s] onUiReady", "HalContext");
    if (mEventCenter)
        mEventCenter->postEvent(GF_EVENT_UI_READY);
}

void HalContext::onUiVanished()
{
    __android_log_print(ANDROID_LOG_INFO, TAG, "[%s] onUiVanished", "HalContext");
    if (mEventCenter)
        mEventCenter->postEvent(GF_EVENT_UI_DISAPPEAR);
}

void HalContext::onReserved1() {}
void HalContext::onReserved2() {}
void HalContext::onReserved3() {}
void HalContext::onReserved4() {}
void HalContext::onReserved5() {}
void HalContext::onReserved6() {}

void HalContext::onHbmReady(uint32_t param, uint32_t extra)
{
    __android_log_print(ANDROID_LOG_INFO, TAG, "[%s] onHbmReady param=%u extra=%u", "HalContext", param, extra);
}

HalContextExt::HalContextExt()
{
    memset(mExtReserved, 0, sizeof(mExtReserved));
    mFingerprintCore = new XiaoMiFingerprintCore(this);
    mEventCenter = new EventCenter(this);
    mDevice = new Device(this);
    mCaEntry = new CaEntry(this);
    mHalDsp = new HalDsp(this);
}

HalContextExt::~HalContextExt()
{
}

int32_t HalContextExt::init()
{
    return HalContext::init();
}

int32_t HalContextExt::deinit()
{
    return HalContext::deinit();
}

} // namespace goodix
