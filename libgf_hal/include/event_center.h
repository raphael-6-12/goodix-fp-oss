// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <stdint.h>
#include <pthread.h>
#include "gf_fingerprint.h"

namespace goodix {

class HalContext;
class IEventFilter;
class IEventHandler;

class EventCenter {
public:
    class EventQueue {
    public:
        EventQueue();
        ~EventQueue();

        void enqueue(gf_event_type_t event);
        gf_event_type_t dequeue(gf_event_type_t event);
        gf_event_type_t nextEvent();
        bool contains(gf_event_type_t event);
        bool isEmpty();
        void clear();

    private:
        gf_event_type_t mQueue[32];
        uint32_t mHead;
        uint32_t mTail;
        uint32_t mCount;
        pthread_mutex_t mLock;
    };

    EventCenter(HalContext *context);
    virtual ~EventCenter();

    virtual int32_t init();
    virtual void postEvent(gf_event_type_t event);
    virtual void dispatchEvent(gf_event_type_t event);
    virtual int32_t registerFilter(IEventFilter *filter);
    virtual int32_t deregisterFilter(IEventFilter *filter);
    virtual int32_t registerHandler(IEventHandler *handler);
    virtual int32_t deregisterHandler(IEventHandler *handler);
    virtual bool isValidEvent(gf_event_type_t event);
    virtual bool hasDownEvt();
    virtual bool hasUpEvt();
    virtual void threadLoop();

    HalContext *mContext;
    EventQueue mQueue;
    pthread_t mThread;
    bool mRunning;
    pthread_mutex_t mLock;
};

} // namespace goodix
