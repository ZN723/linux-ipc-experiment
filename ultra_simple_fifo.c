#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/wait.h>

// 管道文件
#define S2C "s2c"
#define C2S "c2s"

int main() {
    // 1. 先删除残留管道
    unlink(S2C);
    unlink(C2S);
    // 2. 创建管道
    mkfifo(S2C, 0666);
    mkfifo(C2S, 0666);

    printf("=== 极简FIFO测试（只跑1次1B数据） ===\n");

    // 3. 创建子进程（服务端）
    pid_t pid = fork();
    if (pid == 0) {
        // 子进程：服务端，先读后写（只跑1次）
        int fd_read = open(C2S, O_RDONLY);
        int fd_write = open(S2C, O_WRONLY);

        char buf[1];
        read(fd_read, buf, 1);  // 读客户端发的1B数据
        write(fd_write, "A", 1); // 发回1B响应

        close(fd_read);
        close(fd_write);
        unlink(S2C);
        unlink(C2S);
        exit(0);
    }

    // 父进程：客户端，先写后读（只跑1次）
    int fd_write = open(C2S, O_WRONLY);
    int fd_read = open(S2C, O_RDONLY);

    struct timeval start, end;
    gettimeofday(&start, NULL);

    write(fd_write, "B", 1); // 发1B数据给服务端
    char buf[1];
    read(fd_read, buf, 1);  // 读服务端的响应

    gettimeofday(&end, NULL);

    // 计算延迟
    double latency = (end.tv_sec - start.tv_sec) * 1000000.0 + (end.tv_usec - start.tv_usec);
    printf("1B数据包单次往返延迟：%.2f μs\n", latency);

    close(fd_write);
    close(fd_read);
    waitpid(pid, NULL, 0);
    unlink(S2C);
    unlink(C2S);

    return 0;
}
