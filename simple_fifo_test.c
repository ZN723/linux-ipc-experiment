#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <string.h>

// 定义两个管道文件
#define FIFO_S2C "test_fifo_s2c"
#define FIFO_C2S "test_fifo_c2s"

// 单次往返通信（客户端发，服务端收，再发回响应）
double single_round_trip(int data_size) {
    char* send_buf = malloc(data_size);
    char* recv_buf = malloc(data_size);
    memset(send_buf, 'A', data_size);

    // 客户端：先写后读（和服务端顺序相反，避免死锁）
    int fd_write = open(FIFO_C2S, O_WRONLY);
    int fd_read = open(FIFO_S2C, O_RDONLY);

    struct timeval start, end;
    gettimeofday(&start, NULL);

    write(fd_write, send_buf, data_size);
    read(fd_read, recv_buf, data_size);

    gettimeofday(&end, NULL);

    close(fd_write);
    close(fd_read);
    free(send_buf);
    free(recv_buf);

    return (end.tv_sec - start.tv_sec) * 1000000.0 + (end.tv_usec - start.tv_usec);
}

int main() {
    // 1. 创建管道文件
    unlink(FIFO_S2C);
    unlink(FIFO_C2S);
    mkfifo(FIFO_S2C, 0666);
    mkfifo(FIFO_C2S, 0666);

    printf("=== FIFO 性能测试 ===\n");
    printf("数据包大小 | 平均延迟(μs) | 吞吐量(MB/s)\n");
    printf("-----------|---------------|-------------\n");

    // 2. 服务端进程（fork后自动运行）
    pid_t pid = fork();
    if (pid == 0) {
        // 服务端：先读后写
        int fd_read = open(FIFO_C2S, O_RDONLY);
        int fd_write = open(FIFO_S2C, O_WRONLY);

        char buf[1024*1024];
        for (int i = 0; i < 5; i++) {
            int size = (i == 0) ? 1 : (i == 1) ? 64 : (i == 2) ? 1024 : (i == 3) ? 65536 : 1048576;
            read(fd_read, buf, size);
            write(fd_write, buf, size);
        }

        close(fd_read);
        close(fd_write);
        unlink(FIFO_S2C);
        unlink(FIFO_C2S);
        exit(0);
    }

    // 3. 客户端进程（主进程）
    int test_sizes[5] = {1, 64, 1024, 65536, 1048576};
    for (int i = 0; i < 5; i++) {
        int size = test_sizes[i];
        double total_time = 0;

        // 每个大小测试100次往返
        for (int j = 0; j < 100; j++) {
            total_time += single_round_trip(size);
        }

        double avg_latency = total_time / 100;
        double throughput = (size * 100 * 2) / 1024.0 / 1024.0 / (total_time / 1000000.0);

        printf("%8d B | %13.2f | %12.2f\n", size, avg_latency, throughput);
    }

    waitpid(pid, NULL, 0);
    unlink(FIFO_S2C);
    unlink(FIFO_C2S);
    return 0;
}
