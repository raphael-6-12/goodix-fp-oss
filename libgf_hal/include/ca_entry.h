// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <stdint.h>
#include <pthread.h>

namespace goodix {

class HalContext;

class CaEntry {
public:
    CaEntry(HalContext *context);
    virtual ~CaEntry();

    virtual int32_t startTap();
    virtual int32_t shutdownTap();
    virtual int32_t sendCommand(void *payload, uint32_t len);
    virtual int32_t getCarveoutIonHandle(int32_t *fd, uint32_t *len);

    HalContext *mContext;
    void *mQseeHandle;
    int32_t mQseeFd;
    int32_t mIonFd;
    int32_t mCarveoutFd;
    uint32_t mCarveoutLen;
    uint32_t mSequence;
    pthread_mutex_t mCommandMutex;
};

} // namespace goodix
