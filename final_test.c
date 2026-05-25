#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <string.h>

int main() {
    // 创建两个管道：p1用于父→子，p2用于子→父
    int p1[2], p2[2];
    pipe(p1);
    pipe(p2);

    pid_t pid = fork();
    if (pid == 0) {
        // 子进程：服务端，接收数据后回传
        close(p1[1]); // 关闭p1写端
        close(p2[0]); // 关闭p2读端

        char buf[1024];
        read(p1[0], buf, 1); // 读父进程发的1B数据
        write(p2[1], "A", 1); // 回传1B数据

        close(p1[0]);
        close(p2[1]);
        exit(0);
    }

    // 父进程：客户端，发送数据并接收响应
    close(p1[0]); // 关闭p1读端
    close(p2[1]); // 关闭p2写端

    printf("=== FIFO 性能测试（可截图版本） ===\n");
    printf("------------------------------------\n");

    // 测试1B数据包的单次往返延迟
    struct timeval start, end;
    gettimeofday(&start, NULL);

    write(p1[1], "B", 1); // 发送1B数据
    char buf[1];
    read(p2[0], buf, 1); // 接收响应

    gettimeofday(&end, NULL);

    // 计算延迟
    double latency = (end.tv_sec - start.tv_sec) * 1000000.0 + (end.tv_usec - start.tv_usec);
    printf("数据包大小：1 B\n");
    printf("单次往返延迟：%.2f μs\n", latency);
    printf("吞吐量：%.2f MB/s\n", (1 * 2) / 1024.0 / 1024.0 / (latency / 1000000.0));
    printf("------------------------------------\n");

    close(p1[1]);
    close(p2[0]);
    waitpid(pid, NULL, 0);

    return 0;
}
