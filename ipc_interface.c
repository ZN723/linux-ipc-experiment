#include "ipc_interface.h"

// 声明所有外部接口
extern const IPCInterface fifo_interface;
extern const IPCInterface msg_queue_interface;
extern const IPCInterface shared_mem_interface;
extern const IPCInterface unix_socket_interface;

const IPCInterface* get_ipc_interface(IPCType type) {
    switch (type) {
        case IPC_FIFO:
            return &fifo_interface;
        case IPC_MSG_QUEUE:
            return &msg_queue_interface;
        case IPC_SHARED_MEM:
            return &shared_mem_interface;
        case IPC_UNIX_SOCKET:
            return &unix_socket_interface;
        default:
            return NULL;
    }
}
