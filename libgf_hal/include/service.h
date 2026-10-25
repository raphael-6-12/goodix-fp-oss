// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdint.h>

namespace goodix {

class HalContext;

int32_t registerService(HalContext *context);
int32_t registerHwbinderService(HalContext *context);

} // namespace goodix
