// SPDX-License-Identifier: Apache-2.0
#include "fingerprint_core.h"
#include "hal_context.h"
#include <android/log.h>
#include <string.h>

#define TAG "[GF_HAL][FingerprintCore]"

namespace goodix {

FingerprintCore::FingerprintCore(HalContext *context)
    : mContext(context), mNotify(nullptr), mGroupId(0),
      mAuthenticatorId(0x1234567890abcdefULL), mChallenge(1),
      mEnrollActive(false), mAuthActive(false), mClientCancel(false),
      mWorkMode(1)
{
    memset(mPath, 0, sizeof(mPath));
}

FingerprintCore::~FingerprintCore()
{
}

int32_t FingerprintCore::init()
{
    return 0;
}

uint64_t FingerprintCore::preEnroll()
{
    __android_log_print(ANDROID_LOG_DEBUG, TAG, "[%s] preEnroll challenge=%llu", "FingerprintCore", (unsigned long long)++mChallenge);
    return mChallenge;
}

int32_t FingerprintCore::enroll(const void *hat, uint32_t gid, uint32_t timeout)
{
    (void)hat;
    (void)timeout;
    __android_log_print(ANDROID_LOG_INFO, TAG, "[%s] enroll gid=%u timeout=%u", "FingerprintCore", gid, timeout);
    mGroupId = gid;
    mEnrollActive = true;
    mAuthActive = false;
    return 0;
}

int32_t FingerprintCore::postEnroll()
{
    __android_log_print(ANDROID_LOG_DEBUG, TAG, "[%s] postEnroll", "FingerprintCore");
    mEnrollActive = false;
    return 0;
}

uint64_t FingerprintCore::getAuthenticatorId()
{
    __android_log_print(ANDROID_LOG_DEBUG, TAG, "[%s] getAuthenticatorId: %llu", "FingerprintCore", (unsigned long long)mAuthenticatorId);
    return mAuthenticatorId;
}

int32_t FingerprintCore::cancel(bool client_cancel)
{
    __android_log_print(ANDROID_LOG_INFO, TAG, "[%s] cancel client_cancel=%d", "FingerprintCore", client_cancel);
    mClientCancel = client_cancel;
    mEnrollActive = false;
    mAuthActive = false;
    if (mNotify) {
        gf_fingerprint_msg_t msg{};
        msg.type = GF_FINGERPRINT_ERROR;
        msg.data.error.error = 5; // FINGERPRINT_ERROR_CANCELED
        mNotify(&msg);
    }
    return 0;
}

int32_t FingerprintCore::enumerate()
{
    __android_log_print(ANDROID_LOG_INFO, TAG, "[%s] enumerate", "FingerprintCore");
    if (mNotify) {
        gf_fingerprint_msg_t msg{};
        msg.type = GF_FINGERPRINT_ENUMERATED;
        msg.data.remove.gid = mGroupId;
        msg.data.remove.fid = 0;
        msg.data.remove.count = 0;
        mNotify(&msg);
    }
    return 0;
}

int32_t FingerprintCore::remove(uint32_t gid, uint32_t fid)
{
    __android_log_print(ANDROID_LOG_INFO, TAG, "[%s] remove gid=%u fid=%u", "FingerprintCore", gid, fid);
    if (mNotify) {
        gf_fingerprint_msg_t msg{};
        msg.type = GF_FINGERPRINT_TEMPLATE_REMOVED;
        msg.data.remove.gid = gid;
        msg.data.remove.fid = fid;
        msg.data.remove.count = 0;
        mNotify(&msg);
    }
    return 0;
}

int32_t FingerprintCore::setActiveGroup(uint32_t gid, const char *path)
{
    __android_log_print(ANDROID_LOG_INFO, TAG, "[%s] setActiveGroup gid=%u path=%s", "FingerprintCore", gid, path ? path : "null");
    mGroupId = gid;
    if (path) {
        strncpy(mPath, path, sizeof(mPath) - 1);
        mPath[sizeof(mPath) - 1] = 0;
    }
    return 0;
}

int32_t FingerprintCore::authenticate(uint64_t operation_id, uint32_t gid)
{
    __android_log_print(ANDROID_LOG_INFO, TAG, "[%s] authenticate op_id=%llu gid=%u", "FingerprintCore", (unsigned long long)operation_id, gid);
    mGroupId = gid;
    mAuthActive = true;
    mEnrollActive = false;
    return 0;
}

void FingerprintCore::setNotify(gf_fingerprint_notify_t notify)
{
    __android_log_print(ANDROID_LOG_DEBUG, TAG, "[%s] setNotify notify=%p", "FingerprintCore", notify);
    mNotify = notify;
}

void FingerprintCore::notifyAuthNotMatched()
{
    if (mNotify) {
        gf_fingerprint_msg_t msg{};
        msg.type = GF_FINGERPRINT_AUTHENTICATED;
        msg.data.authenticated.gid = mGroupId;
        msg.data.authenticated.fid = 0; // Not matched
        mNotify(&msg);
    }
}

int32_t FingerprintCore::removeTemplates(uint32_t gid, uint32_t fid)
{
    return remove(gid, fid);
}

bool FingerprintCore::isIdValid(uint32_t, uint32_t)
{
    return true;
}

int32_t FingerprintCore::enrollResume()
{
    return 0;
}

SZFingerprintCore::SZFingerprintCore(HalContext *context) : FingerprintCore(context)
{
}

SZFingerprintCore::~SZFingerprintCore()
{
}

void SZFingerprintCore::onAfterEnrollCapture(EnrollContext *)
{
}

XiaoMiFingerprintCore::XiaoMiFingerprintCore(HalContext *context) : SZFingerprintCore(context)
{
}

XiaoMiFingerprintCore::~XiaoMiFingerprintCore()
{
}

int32_t XiaoMiFingerprintCore::isWorkMode()
{
    return mWorkMode;
}

void XiaoMiFingerprintCore::setClientCancel(bool cancel)
{
    mClientCancel = cancel;
}

bool XiaoMiFingerprintCore::getClientCancel()
{
    return mClientCancel;
}

void XiaoMiFingerprintCore::prepareAuthRequest()
{
}

void XiaoMiFingerprintCore::prepareEnrollRequest()
{
}

void XiaoMiFingerprintCore::onAfterAuthCapture(AuthenticateContext *)
{
}

void XiaoMiFingerprintCore::onAfterAuthSuccess(AuthenticateContext *)
{
}

void XiaoMiFingerprintCore::onAfterAuthRetry(AuthenticateContext *)
{
}

void XiaoMiFingerprintCore::onAfterAuthAlgo(AuthenticateContext *)
{
}

void XiaoMiFingerprintCore::onAuthUpEvt()
{
}

void XiaoMiFingerprintCore::onAuthError(AuthenticateContext *)
{
}

void XiaoMiFingerprintCore::onEnrollError(EnrollContext *)
{
}

void XiaoMiFingerprintCore::onError(gf_error_t)
{
}

void XiaoMiFingerprintCore::notifyAcquiredInfo(int32_t info)
{
    if (mNotify) {
        gf_fingerprint_msg_t msg{};
        msg.type = GF_FINGERPRINT_ACQUIRED;
        msg.data.acquired.acquired_info = info;
        mNotify(&msg);
    }
}

void XiaoMiFingerprintCore::notifyErrorInfo(int32_t error)
{
    if (mNotify) {
        gf_fingerprint_msg_t msg{};
        msg.type = GF_FINGERPRINT_ERROR;
        msg.data.error.error = error;
        mNotify(&msg);
    }
}

int32_t XiaoMiFingerprintCore::convertAcquiredInfo(int32_t info)
{
    return info;
}

} // namespace goodix
