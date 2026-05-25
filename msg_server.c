#include "msg_common.h"

int msgqid;

void cleanup(int sig) {
    printf("\n[消息队列服务端] 收到信号%d，正在清理消息队列...\n", sig);
    if (msgctl(msgqid, IPC_RMID, NULL) == -1) {
        perror("删除消息队列失败");
    }
    exit(EXIT_SUCCESS);
}

int main() {
    struct msgbuf msg;
    int i;

    msgqid = msgget(MSG_KEY, IPC_CREAT | 0666);
    if (msgqid == -1) {
        perror("创建消息队列失败");
        exit(EXIT_FAILURE);
    }
    printf("[消息队列服务端] 启动成功，队列ID：%d\n", msgqid);

    for (i = 1; i < NSIG; i++) {
        if (i != SIGKILL && i != SIGSTOP) {
            signal(i, cleanup);
        }
    }

    printf("[消息队列服务端] 等待客户端消息...\n");
    while (1) {
        // 接收类型为1的消息（阻塞模式）
        if (msgrcv(msgqid, &msg, sizeof(msg.mtext), MSG_TYPE_CLIENT, 0) == -1) {
            perror("接收消息失败");
            continue;
        }
        printf("Server receives a message from %d!\n", msg.mtext);

        // 发送响应：类型为客户端PID，内容为服务端PID
        msg.mtype = msg.mtext;
        msg.mtext = getpid();
        if (msgsnd(msgqid, &msg, sizeof(msg.mtext), 0) == -1) {
            perror("发送响应失败");
        }
    }

    return 0;
}
