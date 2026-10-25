// SPDX-License-Identifier: Apache-2.0
#include "event_center.h"
#include <android/log.h>
#include <string.h>

#define EXPORT __attribute__((visibility("default")))
#define TAG "[GF_HAL][EventCenter]"

namespace goodix {

EventCenter::EventQueue::EventQueue() : mHead(0), mTail(0), mCount(0)
{
    pthread_mutex_init(&mLock, nullptr);
    memset(mQueue, 0, sizeof(mQueue));
}

EventCenter::EventQueue::~EventQueue()
{
    pthread_mutex_destroy(&mLock);
}

void EventCenter::EventQueue::enqueue(gf_event_type_t event)
{
    pthread_mutex_lock(&mLock);
    if (mCount < sizeof(mQueue) / sizeof(mQueue[0])) {
        mQueue[mTail] = event;
        mTail = (mTail + 1) % (sizeof(mQueue) / sizeof(mQueue[0]));
        mCount++;
    }
    pthread_mutex_unlock(&mLock);
}

gf_event_type_t EventCenter::EventQueue::dequeue(gf_event_type_t event)
{
    (void)event;
    pthread_mutex_lock(&mLock);
    gf_event_type_t ret = GF_EVENT_UNKNOWN;
    if (mCount > 0) {
        ret = mQueue[mHead];
        mHead = (mHead + 1) % (sizeof(mQueue) / sizeof(mQueue[0]));
        mCount--;
    }
    pthread_mutex_unlock(&mLock);
    return ret;
}

gf_event_type_t EventCenter::EventQueue::nextEvent()
{
    return dequeue(GF_EVENT_UNKNOWN);
}

bool EventCenter::EventQueue::contains(gf_event_type_t event)
{
    pthread_mutex_lock(&mLock);
    bool found = false;
    for (uint32_t i = 0; i < mCount; ++i) {
        uint32_t idx = (mHead + i) % (sizeof(mQueue) / sizeof(mQueue[0]));
        if (mQueue[idx] == event) {
            found = true;
            break;
        }
    }
    pthread_mutex_unlock(&mLock);
    return found;
}

bool EventCenter::EventQueue::isEmpty()
{
    pthread_mutex_lock(&mLock);
    bool empty = (mCount == 0);
    pthread_mutex_unlock(&mLock);
    return empty;
}

void EventCenter::EventQueue::clear()
{
    pthread_mutex_lock(&mLock);
    mHead = 0;
    mTail = 0;
    mCount = 0;
    pthread_mutex_unlock(&mLock);
}

EventCenter::EventCenter(HalContext *context)
    : mContext(context), mThread(0), mRunning(false)
{
    pthread_mutex_init(&mLock, nullptr);
}

EventCenter::~EventCenter()
{
    mRunning = false;
    pthread_mutex_destroy(&mLock);
}

int32_t EventCenter::init()
{
    mRunning = true;
    return 0;
}

void EventCenter::postEvent(gf_event_type_t event)
{
    __android_log_print(ANDROID_LOG_INFO, TAG, "[%s] postEvent: %d", "EventCenter", (int)event);
    mQueue.enqueue(event);
    dispatchEvent(event);
}

void EventCenter::dispatchEvent(gf_event_type_t event)
{
    __android_log_print(ANDROID_LOG_DEBUG, TAG, "[%s] dispatchEvent: %d", "EventCenter", (int)event);
}

int32_t EventCenter::registerFilter(IEventFilter *)
{
    return 0;
}

int32_t EventCenter::deregisterFilter(IEventFilter *)
{
    return 0;
}

int32_t EventCenter::registerHandler(IEventHandler *)
{
    return 0;
}

int32_t EventCenter::deregisterHandler(IEventHandler *)
{
    return 0;
}

bool EventCenter::isValidEvent(gf_event_type_t event)
{
    return event == GF_EVENT_FINGER_DOWN || event == GF_EVENT_FINGER_UP ||
           event == GF_EVENT_UI_READY || event == GF_EVENT_UI_DISAPPEAR;
}

bool EventCenter::hasDownEvt()
{
    return mQueue.contains(GF_EVENT_FINGER_DOWN);
}

bool EventCenter::hasUpEvt()
{
    return mQueue.contains(GF_EVENT_FINGER_UP);
}

void EventCenter::threadLoop()
{
}

} // namespace goodix
