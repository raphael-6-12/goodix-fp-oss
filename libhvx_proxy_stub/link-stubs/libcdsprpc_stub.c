#include <stdint.h>

typedef uint64_t remote_handle64;
typedef struct { void *pv; uint64_t nLen; } remote_buf;
typedef union { remote_buf buf; uint64_t handle; } remote_arg;

int remote_handle64_open(const char *uri, remote_handle64 *handle)
{ (void)uri; (void)handle; return -1; }
int remote_handle64_close(remote_handle64 handle)
{ (void)handle; return -1; }
int remote_handle64_invoke(remote_handle64 handle, uint32_t scalars, remote_arg *args)
{ (void)handle; (void)scalars; (void)args; return -1; }
int remote_register_dma_handle(int fd, int length)
{ (void)fd; (void)length; return -1; }
int remote_register_dma_handle_attr(int fd, int length, uint32_t attr)
{ (void)fd; (void)length; (void)attr; return -1; }
