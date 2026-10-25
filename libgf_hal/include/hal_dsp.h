// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <stdint.h>

namespace goodix {

class HalContext;

class HalDsp {
public:
    HalDsp(HalContext *context);
    virtual ~HalDsp();

    virtual int32_t initDsp(int32_t carveout_fd, uint32_t length);
    virtual int32_t reinitDsp(int32_t carveout_fd, uint32_t length);
    virtual int32_t deinitDsp();
    virtual int32_t setHighClock();
    virtual int32_t setNormalClock();
    virtual int32_t sendCmdToDsp(uint32_t command);
    virtual int32_t getDspResult();
    virtual bool checkDspValid();

    HalContext *mContext;
    void *mHvxHandle;
    bool mValid;
};

} // namespace goodix
