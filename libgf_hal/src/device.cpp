// SPDX-License-Identifier: Apache-2.0
#include "device.h"
#include <android/log.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <errno.h>

#define TAG "[GF_HAL][Device]"

#define GF_IOC_INIT             0x80016700
#define GF_IOC_RESET            0x6702
#define GF_IOC_ENABLE_IRQ       0x6703
#define GF_IOC_DISABLE_IRQ      0x6704
#define GF_IOC_ENABLE_SPI_CLK   0x40046705
#define GF_IOC_DISABLE_SPI_CLK  0x6706
#define GF_IOC_ENABLE_POWER     0x6707

namespace goodix {

Device::Device(HalContext *context) : mContext(context), mFd(-1)
{
    pthread_mutex_init(&mDeviceLock, nullptr);
}

Device::~Device()
{
    closeDevice();
    pthread_mutex_destroy(&mDeviceLock);
}

int32_t Device::openDevice()
{
    pthread_mutex_lock(&mDeviceLock);
    if (mFd >= 0) {
        pthread_mutex_unlock(&mDeviceLock);
        return 0;
    }
    mFd = open("/dev/goodix_fp", O_RDWR);
    if (mFd < 0) {
        __android_log_print(ANDROID_LOG_ERROR, TAG, "[%s] open /dev/goodix_fp failed: %d", "openDevice", errno);
        pthread_mutex_unlock(&mDeviceLock);
        return -1;
    }
    uint8_t netlink_route = 0;
    ioctl(mFd, GF_IOC_INIT, &netlink_route);
    __android_log_print(ANDROID_LOG_INFO, TAG, "[%s] open /dev/goodix_fp success fd=%d netlink=%d", "openDevice", mFd, netlink_route);
    pthread_mutex_unlock(&mDeviceLock);
    return 0;
}

int32_t Device::closeDevice()
{
    pthread_mutex_lock(&mDeviceLock);
    if (mFd >= 0) {
        close(mFd);
        mFd = -1;
    }
    pthread_mutex_unlock(&mDeviceLock);
    return 0;
}

int32_t Device::reset()
{
    pthread_mutex_lock(&mDeviceLock);
    int32_t ret = 0;
    if (mFd >= 0)
        ret = ioctl(mFd, GF_IOC_RESET, 0);
    pthread_mutex_unlock(&mDeviceLock);
    return ret;
}

int32_t Device::enablePower()
{
    pthread_mutex_lock(&mDeviceLock);
    int32_t ret = 0;
    if (mFd >= 0)
        ret = ioctl(mFd, GF_IOC_ENABLE_POWER, 0);
    pthread_mutex_unlock(&mDeviceLock);
    return ret;
}

int32_t Device::disablePower()
{
    return 0;
}

int32_t Device::enableSpiClk()
{
    pthread_mutex_lock(&mDeviceLock);
    int32_t ret = 0;
    if (mFd >= 0) {
        uint32_t clk = 1;
        ret = ioctl(mFd, GF_IOC_ENABLE_SPI_CLK, &clk);
    }
    pthread_mutex_unlock(&mDeviceLock);
    return ret;
}

int32_t Device::disableSpiClk()
{
    pthread_mutex_lock(&mDeviceLock);
    int32_t ret = 0;
    if (mFd >= 0)
        ret = ioctl(mFd, GF_IOC_DISABLE_SPI_CLK, 0);
    pthread_mutex_unlock(&mDeviceLock);
    return ret;
}

int32_t Device::enableIrq()
{
    pthread_mutex_lock(&mDeviceLock);
    int32_t ret = 0;
    if (mFd >= 0)
        ret = ioctl(mFd, GF_IOC_ENABLE_IRQ, 0);
    pthread_mutex_unlock(&mDeviceLock);
    return ret;
}

int32_t Device::disableIrq()
{
    pthread_mutex_lock(&mDeviceLock);
    int32_t ret = 0;
    if (mFd >= 0)
        ret = ioctl(mFd, GF_IOC_DISABLE_IRQ, 0);
    pthread_mutex_unlock(&mDeviceLock);
    return ret;
}

} // namespace goodix
