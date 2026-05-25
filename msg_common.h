#ifndef MSG_COMMON_H
#define MSG_COMMON_H

#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>

#define MSG_KEY 1234        // 消息队列唯一标识
#define MSG_TYPE_CLIENT 1   // 客户端消息类型

struct msgbuf {
    long mtype;     // 消息类型
    pid_t mtext;    // 消息内容：进程ID
};

#endif
