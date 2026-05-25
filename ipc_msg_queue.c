#include "ipc_interface.h"
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MSG_KEY 1234
#define MSG_TYPE 1

// 消息结构体
struct msgbuf {
    long mtype;
    char data[1024*1024]; // 最大支持1MB数据包
};

// 消息队列私有数据
typedef struct {
    int msgqid;
    long send_type;
    long recv_type;
} MsgQueueData;

static IPCHandle* msg_server_init() {
    MsgQueueData* data = malloc(sizeof(MsgQueueData));
    if (!data) return NULL;

    data->msgqid = msgget(MSG_KEY, IPC_CREAT | 0666);
    if (data->msgqid == -1) {
        free(data);
        return NULL;
    }

    data->recv_type = MSG_TYPE;
    data->send_type = getpid(); // 服务端用自己的PID作为发送类型

    IPCHandle* handle = malloc(sizeof(IPCHandle));
    handle->type = IPC_MSG_QUEUE;
    handle->private_data = data;
    return handle;
}

static IPCHandle* msg_client_init() {
    MsgQueueData* data = malloc(sizeof(MsgQueueData));
    if (!data) return NULL;

    data->msgqid = msgget(MSG_KEY, 0666);
    if (data->msgqid == -1) {
        free(data);
        return NULL;
    }

    data->send_type = MSG_TYPE;
    data->recv_type = getpid(); // 客户端用自己的PID作为接收类型

    IPCHandle* handle = malloc(sizeof(IPCHandle));
    handle->type = IPC_MSG_QUEUE;
    handle->private_data = data;
    return handle;
}

static int msg_send(IPCHandle* handle, const void* data, size_t len) {
    MsgQueueData* mq = (MsgQueueData*)handle->private_data;
    struct msgbuf msg;
    msg.mtype = mq->send_type;
    memcpy(msg.data, data, len);
    return msgsnd(mq->msgqid, &msg, len, 0);
}

static int msg_recv(IPCHandle* handle, void* data, size_t len) {
    MsgQueueData* mq = (MsgQueueData*)handle->private_data;
    struct msgbuf msg;
    int ret = msgrcv(mq->msgqid, &msg, len, mq->recv_type, 0);
    if (ret > 0) memcpy(data, msg.data, ret);
    return ret;
}

static void msg_destroy(IPCHandle* handle) {
    MsgQueueData* mq = (MsgQueueData*)handle->private_data;
    msgctl(mq->msgqid, IPC_RMID, NULL);
    free(mq);
    free(handle);
}

// 导出消息队列接口
const IPCInterface msg_queue_interface = {
    .server_init = msg_server_init,
    .client_init = msg_client_init,
    .send = msg_send,
    .recv = msg_recv,
    .destroy = msg_destroy
};
