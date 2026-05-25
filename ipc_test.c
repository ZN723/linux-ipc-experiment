#include "ipc_interface.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

#define BUF_SIZE 1024

int main(int argc, char* argv[]) {
    if (argc != 3) {
        printf("用法：\n");
        printf("服务端：%s server <ipc类型>\n", argv[0]);
        printf("客户端：%s client <ipc类型>\n", argv[0]);
        printf("IPC类型：0=FIFO, 1=消息队列, 2=共享内存, 3=Unix套接字\n");
        return 1;
    }

    IPCType type = atoi(argv[2]);
    const IPCInterface* ipc = get_ipc_interface(type);
    if (!ipc) {
        printf("无效的IPC类型\n");
        return 1;
    }

    if (strcmp(argv[1], "server") == 0) {
        printf("启动服务端，IPC类型：%d\n", type);
        IPCHandle* server = ipc->server_init();
        if (!server) {
            printf("服务端初始化失败\n");
            return 1;
        }

        char buf[BUF_SIZE];
        while (1) {
            memset(buf, 0, BUF_SIZE);
            int n = ipc->recv(server, buf, BUF_SIZE);
            if (n <= 0) break;
            printf("收到：%s\n", buf);
            ipc->send(server, "收到", 4);
        }

        ipc->destroy(server);
    } else if (strcmp(argv[1], "client") == 0) {
        printf("启动客户端，IPC类型：%d\n", type);
        IPCHandle* client = ipc->client_init();
        if (!client) {
            printf("客户端初始化失败\n");
            return 1;
        }

        char buf[BUF_SIZE] = "Hello from client!";
        ipc->send(client, buf, strlen(buf));
        memset(buf, 0, BUF_SIZE);
        ipc->recv(client, buf, BUF_SIZE);
        printf("收到响应：%s\n", buf);

        ipc->destroy(client);
    }

    return 0;
}
