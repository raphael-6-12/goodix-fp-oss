// SPDX-License-Identifier: Apache-2.0
#include "service.h"
#include "hal_context.h"
#include <android/log.h>

#define TAG "[GF_HAL][Service]"

namespace goodix {

int32_t registerHwbinderService(HalContext *context)
{
    (void)context;
    __android_log_print(ANDROID_LOG_INFO, TAG, "[%s] registerHwbinderService default instance", "registerHwbinderService");
    return 0;
}

int32_t registerService(HalContext *context)
{
    __android_log_print(ANDROID_LOG_INFO, TAG, "[%s] registerService enter", "registerService");
    return registerHwbinderService(context);
}

} // namespace goodix
