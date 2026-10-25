#include <assert.h>
#include <stdint.h>
#include <string.h>

typedef uint64_t remote_handle64;
typedef struct { void *pv; size_t nLen; } remote_buf;
typedef union { remote_buf buf; uint64_t handle; } remote_arg;

extern const uintptr_t proxy_slim[7];
extern int gf_proxy_dsp_init(int fd, int length);
extern int gf_proxy_dsp_deinit(void);
extern int gf_proxy_send_cmd_to_dsp(uint32_t command);
extern int gf_proxy_set_high_dsp_freq(uint32_t a, uint32_t b, uint32_t c);
extern int gf_proxy_set_normal_dsp_freq(void);

static uint32_t last_method;
static int invoke_count;
static int registered_fd;
static int registered_size;
static int registered_attr;

int remote_handle64_open(const char *uri, remote_handle64 *handle)
{
    assert(strcmp(uri, "file:///libproxy_skel.so?proxy_skel_handle_invoke&_modver=1.0&_dom=cdsp") == 0);
    *handle = 0x1234;
    return 0;
}

int remote_handle64_close(remote_handle64 handle)
{
    assert(handle == 0x1234);
    return 0;
}

int remote_register_dma_handle_attr(int fd, int length, uint32_t attr)
{
    registered_fd = fd;
    registered_size = length;
    registered_attr = (int)attr;
    return 0;
}

int remote_register_dma_handle(int fd, int length)
{
    assert(fd == registered_fd && length == registered_size);
    return 0;
}

int remote_handle64_invoke(remote_handle64 handle, uint32_t method, remote_arg *args)
{
    assert(handle == 0x1234);
    last_method = method;
    ++invoke_count;
    if (method == UINT32_C(0x03010000)) {
        assert(args && args[0].buf.nLen == 4);
        assert(*(uint32_t *)args[0].buf.pv == 9);
    } else if (method == UINT32_C(0x07010000)) {
        assert(args && args[0].buf.nLen == 12);
    } else if (method == UINT32_C(0x04010010)) {
        assert(args && args[0].buf.nLen == 4);
        assert(*(int32_t *)args[0].buf.pv == 5);
        assert(args[1].handle == 42);
    } else {
        assert(args == 0);
    }
    return 0;
}

int __android_log_print(int priority, const char *tag, const char *format, ...)
{
    (void)priority; (void)tag; (void)format;
    return 0;
}

int main(void)
{
    assert(proxy_slim[0] == 8);
    assert(proxy_slim[1] != 0 && proxy_slim[4] != 0 && proxy_slim[5] != 0 && proxy_slim[6] != 0);
    assert(gf_proxy_dsp_init(42, 4096) == 0);
    assert(registered_fd == 42 && registered_size == 4096 && registered_attr == 0x10);
    assert(last_method == UINT32_C(0x04010010));
    assert(gf_proxy_send_cmd_to_dsp(9) == 0);
    assert(last_method == UINT32_C(0x03010000));
    assert(gf_proxy_set_high_dsp_freq(0, 1000, 0) == 0);
    assert(last_method == UINT32_C(0x07010000));
    assert(gf_proxy_set_normal_dsp_freq() == 0);
    assert(last_method == UINT32_C(0x06000000));
    assert(gf_proxy_dsp_deinit() == 0);
    assert(last_method == UINT32_C(0x05000000));
    assert(invoke_count == 6);
    return 0;
}
