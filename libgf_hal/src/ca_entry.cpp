// SPDX-License-Identifier: Apache-2.0
#include "ca_entry.h"
#include <android/log.h>
#include <string.h>
#include <sys/time.h>
#include <errno.h>

#define TAG "[GF_HAL][CaEntry]"

extern "C" {
    int QSEECom_start_app(void **handle, const char *path, const char *name, uint32_t sb_size);
    int QSEECom_shutdown_app(void **handle);
    int QSEECom_send_modified_cmd(void *handle, void *send_buf, uint32_t send_len, void *resp_buf, uint32_t resp_len, void *ifd);
}

namespace goodix {

CaEntry::CaEntry(HalContext *context)
    : mContext(context), mQseeHandle(nullptr), mQseeFd(-1), mIonFd(-1),
      mCarveoutFd(-1), mCarveoutLen(4 * 1024 * 1024), mSequence(0)
{
    pthread_mutex_init(&mCommandMutex, nullptr);
}

CaEntry::~CaEntry()
{
    shutdownTap();
    pthread_mutex_destroy(&mCommandMutex);
}

int32_t CaEntry::startTap()
{
    pthread_mutex_lock(&mCommandMutex);
    if (mQseeHandle) {
        pthread_mutex_unlock(&mCommandMutex);
        return 0;
    }
    int ret = QSEECom_start_app(&mQseeHandle, "/vendor/firmware_mnt/image", "gfraph", 0x1000);
    if (ret != 0) {
        __android_log_print(ANDROID_LOG_ERROR, TAG, "[%s] QSEECom_start_app gfraph failed: %d", "startTap", ret);
        pthread_mutex_unlock(&mCommandMutex);
        return ret;
    }
    __android_log_print(ANDROID_LOG_INFO, TAG, "[%s] QSEECom_start_app gfraph success handle=%p", "startTap", mQseeHandle);
    pthread_mutex_unlock(&mCommandMutex);
    return 0;
}

int32_t CaEntry::shutdownTap()
{
    pthread_mutex_lock(&mCommandMutex);
    if (mQseeHandle) {
        QSEECom_shutdown_app(&mQseeHandle);
        mQseeHandle = nullptr;
    }
    pthread_mutex_unlock(&mCommandMutex);
    return 0;
}

int32_t CaEntry::sendCommand(void *payload, uint32_t len)
{
    pthread_mutex_lock(&mCommandMutex);
    if (!mQseeHandle) {
        int ret = startTap();
        if (ret != 0) {
            pthread_mutex_unlock(&mCommandMutex);
            return 0x3ea; // GF_ERROR_OPEN_TA_FAILED
        }
    }

    struct {
        uint32_t payload_pa;
        uint32_t payload_len;
        uint32_t sequence;
        uint32_t reserved0;
        uint64_t timestamp_ms;
        uint32_t reserved1;
        uint32_t ta_status;
        uint32_t carveout_pa;
        uint32_t carveout_len;
        uint8_t padding[24];
    } sb_header;

    memset(&sb_header, 0, sizeof(sb_header));
    sb_header.payload_len = len;
    sb_header.sequence = ++mSequence;

    struct timeval tv;
    gettimeofday(&tv, nullptr);
    sb_header.timestamp_ms = (uint64_t)tv.tv_sec * 1000 + tv.tv_usec / 1000;
    sb_header.carveout_len = mCarveoutLen;

    int ret = QSEECom_send_modified_cmd(mQseeHandle, &sb_header, sizeof(sb_header), &sb_header, sizeof(sb_header), nullptr);
    if (ret != 0) {
        __android_log_print(ANDROID_LOG_ERROR, TAG, "[%s] send_modified_cmd failed: %d", "sendCommand", ret);
        pthread_mutex_unlock(&mCommandMutex);
        return 0x41b; // GF_ERROR_TA_DEAD
    }

    pthread_mutex_unlock(&mCommandMutex);
    return sb_header.ta_status;
}

int32_t CaEntry::getCarveoutIonHandle(int32_t *fd, uint32_t *len)
{
    if (fd) *fd = mCarveoutFd;
    if (len) *len = mCarveoutLen;
    return 0;
}

} // namespace goodix
