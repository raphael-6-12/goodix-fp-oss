// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <stdint.h>
#include <stddef.h>
#include "gf_error.h"
#include "gf_fingerprint.h"

namespace goodix {

class HalContext;

class FingerprintCore {
public:
    struct EnrollContext {
        uint32_t gid;
        uint32_t fid;
        uint16_t samples_remaining;
    };

    struct AuthenticateContext {
        uint64_t operation_id;
        uint32_t gid;
        uint32_t result;
        uint32_t retry_count;
    };

    FingerprintCore(HalContext *context);
    virtual ~FingerprintCore();

    virtual int32_t init();
    virtual uint64_t preEnroll();
    virtual int32_t enroll(const void *hat, uint32_t gid, uint32_t timeout);
    virtual int32_t postEnroll();
    virtual uint64_t getAuthenticatorId();
    virtual int32_t cancel(bool client_cancel);
    virtual int32_t enumerate();
    virtual int32_t remove(uint32_t gid, uint32_t fid);
    virtual int32_t setActiveGroup(uint32_t gid, const char *path);
    virtual int32_t authenticate(uint64_t operation_id, uint32_t gid);
    virtual void setNotify(gf_fingerprint_notify_t notify);

    virtual void notifyAuthNotMatched();
    virtual int32_t removeTemplates(uint32_t gid, uint32_t fid);
    virtual bool isIdValid(uint32_t gid, uint32_t fid);
    virtual int32_t enrollResume();

    HalContext *mContext;
    gf_fingerprint_notify_t mNotify;
    uint32_t mGroupId;
    char mPath[256];
    uint64_t mAuthenticatorId;
    uint64_t mChallenge;
    bool mEnrollActive;
    bool mAuthActive;
    bool mClientCancel;
    uint32_t mWorkMode;
};

class SZFingerprintCore : public FingerprintCore {
public:
    SZFingerprintCore(HalContext *context);
    virtual ~SZFingerprintCore() override;

    virtual void onAfterEnrollCapture(EnrollContext *context);
};

class XiaoMiFingerprintCore : public SZFingerprintCore {
public:
    XiaoMiFingerprintCore(HalContext *context);
    virtual ~XiaoMiFingerprintCore() override;

    virtual int32_t isWorkMode();
    virtual void setClientCancel(bool cancel);
    virtual bool getClientCancel();
    virtual void prepareAuthRequest();
    virtual void prepareEnrollRequest();
    virtual void onAfterAuthCapture(AuthenticateContext *context);
    virtual void onAfterAuthSuccess(AuthenticateContext *context);
    virtual void onAfterAuthRetry(AuthenticateContext *context);
    virtual void onAfterAuthAlgo(AuthenticateContext *context);
    virtual void onAuthUpEvt();
    virtual void onAuthError(AuthenticateContext *context);
    virtual void onEnrollError(EnrollContext *context);
    virtual void onError(gf_error_t error);
    virtual void notifyAcquiredInfo(int32_t info);
    virtual void notifyErrorInfo(int32_t error);
    virtual int32_t convertAcquiredInfo(int32_t info);
};

} // namespace goodix
