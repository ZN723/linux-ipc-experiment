#include "msg_common.h"

int main() {
    int msgqid;
    struct msgbuf msg;
    pid_t client_pid = getpid();
    char input_buf[100];

    // 获取消息队列
    msgqid = msgget(MSG_KEY, 0666);
    if (msgqid == -1) {
        perror("获取消息队列失败（请先启动服务端）");
        exit(EXIT_FAILURE);
    }
    printf("[消息队列客户端] 连接队列成功，客户端PID：%d\n", client_pid);

    // 手动输入消息
    printf("请输入要发送的数字：");
    fgets(input_buf, sizeof(input_buf), stdin);
    msg.mtext = atoi(input_buf);  // 将输入的字符串转为数字

    // 发送消息
    msg.mtype = MSG_TYPE_CLIENT;
    if (msgsnd(msgqid, &msg, sizeof(msg.mtext), 0) == -1) {
        perror("发送消息失败");
        exit(EXIT_FAILURE);
    }
    printf("[消息队列客户端] 已发送消息：%d\n", msg.mtext);

    // 接收响应
    if (msgrcv(msgqid, &msg, sizeof(msg.mtext), client_pid, 0) == -1) {
        perror("接收响应失败");
        exit(EXIT_FAILURE);
    }
    printf("Client receives a message from %d!\n", msg.mtext);

    return 0;
}
