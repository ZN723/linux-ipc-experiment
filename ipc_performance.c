#include "ipc_interface.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

// 严格按照实验要求配置
#define ITERATIONS 1000  // 1000次往返通信
#define TEST_SIZES {1, 64, 1024, 65536, 1048576}  // 1B,64B,1KB,64KB,1MB
#define NUM_SIZES 5

// 获取高精度时间（微秒）
double get_time_us() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec * 1000000.0 + tv.tv_usec;
}

// 服务端测试逻辑
void run_server(const IPCInterface* ipc, size_t data_size) {
    IPCHandle* server = ipc->server_init();
    if (!server) {
        printf("服务端初始化失败\n");
        return;
    }

    char* buf = malloc(data_size);
    for (int i = 0; i < ITERATIONS; i++) {
        ipc->recv(server, buf, data_size);
        ipc->send(server, buf, data_size);
    }

    free(buf);
    ipc->destroy(server);
}

// 客户端测试逻辑
void run_client(const IPCInterface* ipc, size_t data_size) {
    IPCHandle* client = ipc->client_init();
    if (!client) {
        printf("客户端初始化失败\n");
        return;
    }

    char* send_buf = malloc(data_size);
    char* recv_buf = malloc(data_size);
    memset(send_buf, 'A', data_size);

    // 预热：执行10次通信，消除初始化开销
    for (int i = 0; i < 10; i++) {
        ipc->send(client, send_buf, data_size);
        ipc->recv(client, recv_buf, data_size);
    }

    // 正式测试
    double start = get_time_us();
    for (int i = 0; i < ITERATIONS; i++) {
        ipc->send(client, send_buf, data_size);
        ipc->recv(client, recv_buf, data_size);
    }
    double end = get_time_us();

    // 计算指标
    double total_time_us = end - start;
    double avg_latency_us = total_time_us / ITERATIONS;
    double total_bytes = data_size * ITERATIONS * 2;
    double throughput_mbps = (total_bytes / 1024.0 / 1024.0) / (total_time_us / 1000000.0);

    // 输出结果
    printf("%8zu B | %10.2f μs | %10.2f MB/s\n",
           data_size, avg_latency_us, throughput_mbps);

    free(send_buf);
    free(recv_buf);
    ipc->destroy(client);
}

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

    size_t test_sizes[NUM_SIZES] = TEST_SIZES;
    const char* ipc_names[] = {"FIFO", "消息队列", "共享内存", "Unix套接字"};

    if (strcmp(argv[1], "server") == 0) {
        printf("测试 %s 服务端\n", ipc_names[type]);
        for (int i = 0; i < NUM_SIZES; i++) {
            run_server(ipc, test_sizes[i]);
        }
    } else if (strcmp(argv[1], "client") == 0) {
        printf("测试 %s 客户端\n", ipc_names[type]);
        printf("数据包大小 | 平均延迟 | 吞吐量\n");
        printf("-----------|----------|---------\n");
        for (int i = 0; i < NUM_SIZES; i++) {
            run_client(ipc, test_sizes[i]);
        }
    }

    return 0;

}
