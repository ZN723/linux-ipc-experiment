#include "ipc_interface.h"
#include <sys/socket.h>
#include <sys/un.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define SOCKET_PATH "/tmp/ipc_unix_socket"

// Unix套接字私有数据
typedef struct {
    int fd;
} UnixSocketData;

static IPCHandle* unix_server_init() {
    UnixSocketData* data = malloc(sizeof(UnixSocketData));
    if (!data) return NULL;

    int server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server_fd == -1) {
        free(data);
        return NULL;
    }

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path)-1);

    unlink(SOCKET_PATH);
    bind(server_fd, (struct sockaddr*)&addr, sizeof(addr));
    listen(server_fd, 1);

    // 等待客户端连接
    data->fd = accept(server_fd, NULL, NULL);
    close(server_fd);

    if (data->fd == -1) {
        free(data);
        return NULL;
    }

    IPCHandle* handle = malloc(sizeof(IPCHandle));
    handle->type = IPC_UNIX_SOCKET;
    handle->private_data = data;
    return handle;
}

static IPCHandle* unix_client_init() {
    UnixSocketData* data = malloc(sizeof(UnixSocketData));
    if (!data) return NULL;

    data->fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (data->fd == -1) {
        free(data);
        return NULL;
    }

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path)-1);

    if (connect(data->fd, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
        close(data->fd);
        free(data);
        return NULL;
    }

    IPCHandle* handle = malloc(sizeof(IPCHandle));
    handle->type = IPC_UNIX_SOCKET;
    handle->private_data = data;
    return handle;
}

static int unix_send(IPCHandle* handle, const void* data, size_t len) {
    UnixSocketData* us = (UnixSocketData*)handle->private_data;
    return write(us->fd, data, len);
}

static int unix_recv(IPCHandle* handle, void* data, size_t len) {
    UnixSocketData* us = (UnixSocketData*)handle->private_data;
    return read(us->fd, data, len);
}

static void unix_destroy(IPCHandle* handle) {
    UnixSocketData* us = (UnixSocketData*)handle->private_data;
    close(us->fd);
    unlink(SOCKET_PATH);
    free(us);
    free(handle);
}

// 导出Unix套接字接口
const IPCInterface unix_socket_interface = {
    .server_init = unix_server_init,
    .client_init = unix_client_init,
    .send = unix_send,
    .recv = unix_recv,
    .destroy = unix_destroy
};
