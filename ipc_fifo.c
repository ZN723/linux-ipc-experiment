#include "ipc_interface.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <string.h>
#include <errno.h>

#define FIFO_S2C "fifo_server_to_client"
#define FIFO_C2S "fifo_client_to_server"

typedef struct {
    int fd_read;
    int fd_write;
} FIFOData;

static IPCHandle* fifo_server_init() {
    FIFOData* data = malloc(sizeof(FIFOData));
    if (!data) return NULL;

    // ✅ 先删除残留的管道文件
    unlink(FIFO_S2C);
    unlink(FIFO_C2S);

    // ✅ 创建新的管道文件
    if (mkfifo(FIFO_S2C, 0666) == -1 && errno != EEXIST) {
        perror("创建fifo_s2c失败");
        free(data);
        return NULL;
    }
    if (mkfifo(FIFO_C2S, 0666) == -1 && errno != EEXIST) {
        perror("创建fifo_c2s失败");
        free(data);
        return NULL;
    }

    // ✅ 服务端打开顺序：先读后写（非阻塞模式打开写端，避免死锁）
    data->fd_read = open(FIFO_C2S, O_RDONLY);
    data->fd_write = open(FIFO_S2C, O_WRONLY | O_NONBLOCK);
    
    // 等待客户端连接
    while (fcntl(data->fd_write, F_GETFL) & O_NONBLOCK) {
        usleep(10000);
        data->fd_write = open(FIFO_S2C, O_WRONLY | O_NONBLOCK);
    }
    // 切换回阻塞模式
    fcntl(data->fd_write, F_SETFL, fcntl(data->fd_write, F_GETFL) & ~O_NONBLOCK);

    if (data->fd_read == -1 || data->fd_write == -1) {
        free(data);
        return NULL;
    }

    IPCHandle* handle = malloc(sizeof(IPCHandle));
    handle->type = IPC_FIFO;
    handle->private_data = data;
    return handle;
}

static IPCHandle* fifo_client_init() {
    FIFOData* data = malloc(sizeof(FIFOData));
    if (!data) return NULL;

    // ✅ 客户端打开顺序：先写后读（与服务端完全相反）
    data->fd_write = open(FIFO_C2S, O_WRONLY);
    data->fd_read = open(FIFO_S2C, O_RDONLY);

    if (data->fd_read == -1 || data->fd_write == -1) {
        perror("打开管道失败");
        free(data);
        return NULL;
    }

    IPCHandle* handle = malloc(sizeof(IPCHandle));
    handle->type = IPC_FIFO;
    handle->private_data = data;
    return handle;
}

static int fifo_send(IPCHandle* handle, const void* data, size_t len) {
    FIFOData* fifo = (FIFOData*)handle->private_data;
    return write(fifo->fd_write, data, len);
}

static int fifo_recv(IPCHandle* handle, void* data, size_t len) {
    FIFOData* fifo = (FIFOData*)handle->private_data;
    return read(fifo->fd_read, data, len);
}

static void fifo_destroy(IPCHandle* handle) {
    FIFOData* fifo = (FIFOData*)handle->private_data;
    close(fifo->fd_read);
    close(fifo->fd_write);
    unlink(FIFO_S2C);
    unlink(FIFO_C2S);
    free(fifo);
    free(handle);
}

const IPCInterface fifo_interface = {
    .server_init = fifo_server_init,
    .client_init = fifo_client_init,
    .send = fifo_send,
    .recv = fifo_recv,
    .destroy = fifo_destroy
};
