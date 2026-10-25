#include <assert.h>
#include <semaphore.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef struct {
    void *pv;
    size_t nLen;
} test_remote_buf;

typedef union {
    test_remote_buf buf;
    uint64_t handle;
} test_remote_arg;

extern int32_t arm_proxy_notify(int32_t command, int32_t result);
extern int32_t arm_proxy_skel_invoke(uint32_t scalars, test_remote_arg *args);
extern const uintptr_t arm_proxy_slim[7];

static sem_t test_sem;
static int post_count;
static int set_count;
static int32_t last_dsp_result;

sem_t *gf_proxy_get_sem(void)
{
    return &test_sem;
}

void gf_proxy_set_dsp_result(int32_t result)
{
    ++set_count;
    last_dsp_result = result;
}

int sem_post(sem_t *sem)
{
    assert(sem == &test_sem);
    ++post_count;
    return 0;
}

int __android_log_print(int priority, const char *tag, const char *format, ...)
{
    (void)priority;
    (void)tag;
    (void)format;
    return 0;
}

static void check_descriptor(void)
{
    const uintptr_t *descriptor = (const uintptr_t *)arm_proxy_slim[1];
    const char *strings = (const char *)arm_proxy_slim[6];
    uint32_t mode;

    assert(sizeof(arm_proxy_slim) == 56);
    assert(arm_proxy_slim[0] == 1);
    assert(descriptor[0] == (uintptr_t)&descriptor[1]);
    assert(descriptor[1] == UINT64_C(0x0000000800010000));
    assert(descriptor[2] == UINT64_C(0x0000000200000000));
    assert(strcmp(strings, "command") == 0);
    assert(strcmp(strings + 8, "result") == 0);
    assert(strcmp(strings + 15, "notify") == 0);
    memcpy(&mode, strings + 24, sizeof(mode));
    assert(mode == 4);
    assert(descriptor[4] == (uintptr_t)(strings + 24));
    assert(descriptor[5] == 4);
    assert(descriptor[6] == (uintptr_t)(strings + 24));
}

static int32_t invoke_notification(int32_t command, int32_t result)
{
    int32_t payload[2] = {command, result};
    test_remote_arg args = {.buf = {payload, sizeof(payload)}};
    return arm_proxy_skel_invoke(UINT32_C(0x00010000), &args);
}

int main(void)
{
    int32_t payload[2] = {2, 0x1357};
    test_remote_arg args = {.buf = {payload, sizeof(payload)}};

    check_descriptor();
    assert((uint32_t)arm_proxy_skel_invoke(UINT32_C(0x01010000), &args) == 0x80000414);
    assert((uint32_t)arm_proxy_skel_invoke(0, &args) == 0x8000040e);
    args.buf.nLen = 7;
    assert((uint32_t)arm_proxy_skel_invoke(UINT32_C(0x00010000), &args) == 0x8000040e);
    args.buf.nLen = sizeof(payload);

    assert(invoke_notification(2, 0x1357) == 0);
    assert(set_count == 1 && last_dsp_result == 0x1357 && post_count == 1);
    assert(invoke_notification(4, 0x2468) == 0);
    assert(set_count == 1 && post_count == 1);
    assert(invoke_notification(5, 1) == 0);
    assert(set_count == 1 && post_count == 1);
    assert(invoke_notification(5, 0) == 0);
    assert(set_count == 2 && last_dsp_result == 0 && post_count == 2);
    assert(invoke_notification(9, 0) == 0);
    assert(set_count == 2 && post_count == 2);
    return 0;
}
