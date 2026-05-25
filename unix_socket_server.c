#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <string.h>
#include <errno.h>

#define SOCKET_PATH "/tmp/unix_socket"  // 套接字文件路径
#define BUF_SIZE 1024
#define BACKLOG 5  // 监听队列长度

int main() {
    int server_fd, client_fd;
    struct sockaddr_un server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);
    char buf[BUF_SIZE];
    ssize_t nread;

    // 1. 创建Unix域流式套接字
    server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server_fd == -1) {
        perror("创建套接字失败");
        exit(EXIT_FAILURE);
    }

    // 2. 初始化地址结构
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sun_family = AF_UNIX;
    strncpy(server_addr.sun_path, SOCKET_PATH, sizeof(server_addr.sun_path)-1);

    // 3. 删除已存在的套接字文件（避免bind失败）
    unlink(SOCKET_PATH);

    // 4. 绑定地址
    if (bind(server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) == -1) {
        perror("绑定地址失败");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    // 5. 开始监听
    if (listen(server_fd, BACKLOG) == -1) {
        perror("监听失败");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    printf("[Unix套接字服务端] 监听地址：%s\n", SOCKET_PATH);

    // 6. 接受客户端连接（阻塞模式）
    printf("[Unix套接字服务端] 等待客户端连接...\n");
    client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &client_len);
    if (client_fd == -1) {
        perror("接受连接失败");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    printf("[Unix套接字服务端] 客户端连接成功！\n");

    // 7. 双向通信循环
    while (1) {
        memset(buf, 0, BUF_SIZE);
        nread = read(client_fd, buf, BUF_SIZE);
        if (nread == -1) {
            perror("读取消息失败");
            break;
        } else if (nread == 0) {
            printf("[Unix套接字服务端] 客户端已断开连接\n");
            break;
        }
        printf("[Unix套接字服务端] 收到：%s\n", buf);

        // 发送响应
        snprintf(buf, BUF_SIZE, "服务端已收到%d字节数据", (int)nread);
        write(client_fd, buf, strlen(buf));
    }

    // 8. 清理资源
    close(client_fd);
    close(server_fd);
    unlink(SOCKET_PATH);  // 删除套接字文件
    printf("[Unix套接字服务端] 资源已清理，程序退出\n");
    return 0;
}
