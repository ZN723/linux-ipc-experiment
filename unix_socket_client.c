#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <string.h>

#define SOCKET_PATH "/tmp/unix_socket"
#define BUF_SIZE 1024

int main() {
    int sockfd;
    struct sockaddr_un server_addr;
    char buf[BUF_SIZE];
    ssize_t nread;

    // 1. 创建Unix域流式套接字
    sockfd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sockfd == -1) {
        perror("创建套接字失败");
        exit(EXIT_FAILURE);
    }

    // 2. 初始化地址结构
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sun_family = AF_UNIX;
    strncpy(server_addr.sun_path, SOCKET_PATH, sizeof(server_addr.sun_path)-1);

    // 3. 连接服务端
    if (connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) == -1) {
        perror("连接服务端失败（请先启动服务端）");
        close(sockfd);
        exit(EXIT_FAILURE);
    }
    printf("[Unix套接字客户端] 连接服务端成功！\n");

    // 手动输入消息
    printf("请输入要发送的消息：");
    fgets(buf, BUF_SIZE, stdin);
    buf[strcspn(buf, "\n")] = 0;

    // 发送消息
    write(sockfd, buf, strlen(buf));
    printf("[Unix套接字客户端] 已发送：%s\n", buf);

    // 读取响应
    memset(buf, 0, BUF_SIZE);
    nread = read(sockfd, buf, BUF_SIZE);
    if (nread > 0) {
        printf("[Unix套接字客户端] 收到响应：%s\n", buf);
    }

    // 关闭套接字
    close(sockfd);
    printf("[Unix套接字客户端] 程序退出\n");
    return 0;
}
