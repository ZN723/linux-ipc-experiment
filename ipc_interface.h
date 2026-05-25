#ifndef IPC_INTERFACE_H
#define IPC_INTERFACE_H

#include <stddef.h>


typedef enum {
    IPC_FIFO,
    IPC_MSG_QUEUE,
    IPC_SHARED_MEM,
    IPC_UNIX_SOCKET
} IPCType;


typedef struct {
    IPCType type;
    void* private_data;
} IPCHandle;

typedef struct {

    IPCHandle* (*server_init)();

    IPCHandle* (*client_init)();

    int (*send)(IPCHandle* handle, const void* data, size_t len);

    int (*recv)(IPCHandle* handle, void* data, size_t len);

    void (*destroy)(IPCHandle* handle);
} IPCInterface;

const IPCInterface* get_ipc_interface(IPCType type);

#endif
