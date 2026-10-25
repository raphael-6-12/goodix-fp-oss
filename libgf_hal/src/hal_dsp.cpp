// SPDX-License-Identifier: Apache-2.0
#include "hal_dsp.h"
#include <android/log.h>
#include <dlfcn.h>

#define TAG "[GF_HAL][HalDsp]"

namespace goodix {

using DspInitFn = int (*)(int, int);
using DspReinitFn = int (*)(int, int);
using DspDeinitFn = int (*)(void);
using SetHighFreqFn = int (*)(uint32_t, uint32_t, uint32_t);
using SetNormalFreqFn = int (*)(void);
using SendCmdFn = int (*)(uint32_t);
using GetResultFn = int32_t (*)(void);

extern "C" {
    void *g_proxy_handle = nullptr;
    DspInitFn gf_proxy_dsp_init = nullptr;
    DspReinitFn gf_proxy_dsp_reinit = nullptr;
    DspDeinitFn gf_proxy_dsp_deinit = nullptr;
    SetHighFreqFn gf_proxy_set_high_dsp_freq = nullptr;
    SetNormalFreqFn gf_proxy_set_normal_dsp_freq = nullptr;
    SendCmdFn gf_proxy_send_cmd_to_dsp = nullptr;
    GetResultFn gf_proxy_get_dsp_result = nullptr;
    void *gf_proxy_get_sem = nullptr;
}

HalDsp::HalDsp(HalContext *context) : mContext(context), mHvxHandle(nullptr), mValid(false)
{
    mHvxHandle = dlopen("libhvx_proxy_stub.so", RTLD_NOW);
    if (mHvxHandle) {
        g_proxy_handle = mHvxHandle;
        gf_proxy_dsp_init = (DspInitFn)dlsym(mHvxHandle, "gf_proxy_dsp_init");
        gf_proxy_dsp_reinit = (DspReinitFn)dlsym(mHvxHandle, "gf_proxy_dsp_reinit");
        gf_proxy_dsp_deinit = (DspDeinitFn)dlsym(mHvxHandle, "gf_proxy_dsp_deinit");
        gf_proxy_set_high_dsp_freq = (SetHighFreqFn)dlsym(mHvxHandle, "gf_proxy_set_high_dsp_freq");
        gf_proxy_set_normal_dsp_freq = (SetNormalFreqFn)dlsym(mHvxHandle, "gf_proxy_set_normal_dsp_freq");
        gf_proxy_send_cmd_to_dsp = (SendCmdFn)dlsym(mHvxHandle, "gf_proxy_send_cmd_to_dsp");
        gf_proxy_get_dsp_result = (GetResultFn)dlsym(mHvxHandle, "gf_proxy_get_dsp_result");
        gf_proxy_get_sem = dlsym(mHvxHandle, "gf_proxy_get_sem");
        mValid = (gf_proxy_dsp_init != nullptr);
        __android_log_print(ANDROID_LOG_INFO, TAG, "[%s] loaded libhvx_proxy_stub.so valid=%d", "HalDsp", mValid);
    }
}

HalDsp::~HalDsp()
{
    if (mHvxHandle) {
        dlclose(mHvxHandle);
        mHvxHandle = nullptr;
        g_proxy_handle = nullptr;
    }
}

int32_t HalDsp::initDsp(int32_t carveout_fd, uint32_t length)
{
    if (gf_proxy_dsp_init)
        return gf_proxy_dsp_init(carveout_fd, length);
    return 0;
}

int32_t HalDsp::reinitDsp(int32_t carveout_fd, uint32_t length)
{
    if (gf_proxy_dsp_reinit)
        return gf_proxy_dsp_reinit(carveout_fd, length);
    return 0;
}

int32_t HalDsp::deinitDsp()
{
    if (gf_proxy_dsp_deinit)
        return gf_proxy_dsp_deinit();
    return 0;
}

int32_t HalDsp::setHighClock()
{
    if (gf_proxy_set_high_dsp_freq)
        return gf_proxy_set_high_dsp_freq(0, 1000, 0);
    return 0;
}

int32_t HalDsp::setNormalClock()
{
    if (gf_proxy_set_normal_dsp_freq)
        return gf_proxy_set_normal_dsp_freq();
    return 0;
}

int32_t HalDsp::sendCmdToDsp(uint32_t command)
{
    if (gf_proxy_send_cmd_to_dsp)
        return gf_proxy_send_cmd_to_dsp(command);
    return 0;
}

int32_t HalDsp::getDspResult()
{
    if (gf_proxy_get_dsp_result)
        return gf_proxy_get_dsp_result();
    return 0;
}

bool HalDsp::checkDspValid()
{
    return mValid;
}

} // namespace goodix
