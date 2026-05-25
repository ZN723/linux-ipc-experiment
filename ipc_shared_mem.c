#include "ipc_interface.h"
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define SHM_KEY 5678
#define SEM_KEY 9012
#define SHM_SIZE (1024*1024 + 4) // 1MB数据+4字节长度

union semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
};

// 共享内存私有数据
typedef struct {
    int shmid;
    int semid;
    char* shmaddr;
} SharedMemData;

// 信号量P/V操作
static int sem_p(int semid, int semnum) {
    struct sembuf sb = {semnum, -1, SEM_UNDO};
    return semop(semid, &sb, 1);
}

// 信号量V操作：semid=信号量ID，semnum=信号量编号
static int sem_v(int semid, int semnum) {
    struct sembuf sb = {semnum, 1, SEM_UNDO};
    return semop(semid, &sb, 1);
}

static IPCHandle* shm_server_init() {
    SharedMemData* data = malloc(sizeof(SharedMemData));
    if (!data) return NULL;

    // 创建共享内存和信号量
    data->shmid = shmget(SHM_KEY, SHM_SIZE, IPC_CREAT | 0666);
    data->semid = semget(SEM_KEY, 2, IPC_CREAT | 0666);

    // 初始化信号量：0=客户端就绪，1=服务端就绪
    union semun sem_arg;
    sem_arg.val = 0;
    semctl(data->semid, 0, SETVAL, sem_arg);
    semctl(data->semid, 1, SETVAL, sem_arg);

    // 挂载共享内存
    data->shmaddr = shmat(data->shmid, NULL, 0);
    if (data->shmaddr == (char*)-1) {
        free(data);
        return NULL;
    }

    IPCHandle* handle = malloc(sizeof(IPCHandle));
    handle->type = IPC_SHARED_MEM;
    handle->private_data = data;
    return handle;
}

static IPCHandle* shm_client_init() {
    SharedMemData* data = malloc(sizeof(SharedMemData));
    if (!data) return NULL;

    // 获取共享内存和信号量
    data->shmid = shmget(SHM_KEY, SHM_SIZE, 0666);
    data->semid = semget(SEM_KEY, 2, 0666);

    // 挂载共享内存
    data->shmaddr = shmat(data->shmid, NULL, 0);
    if (data->shmaddr == (char*)-1) {
        free(data);
        return NULL;
    }

    IPCHandle* handle = malloc(sizeof(IPCHandle));
    handle->type = IPC_SHARED_MEM;
    handle->private_data = data;
    return handle;
}

static int shm_send(IPCHandle* handle, const void* data, size_t len) {
    SharedMemData* shm = (SharedMemData*)handle->private_data;
    // 写入长度和数据
    *(int*)shm->shmaddr = len;
    memcpy(shm->shmaddr + 4, data, len);
    // 通知对方
    sem_v(shm->semid, 0);
    // 等待确认
    sem_p(shm->semid, 1);
    return len;
}

static int shm_recv(IPCHandle* handle, void* data, size_t len) {
    SharedMemData* shm = (SharedMemData*)handle->private_data;
    // 等待数据
    sem_p(shm->semid, 0);
    // 读取长度和数据
    int recv_len = *(int*)shm->shmaddr;
    if (recv_len > len) recv_len = len;
    memcpy(data, shm->shmaddr + 4, recv_len);
    // 发送确认
    sem_v(shm->semid, 1);
    return recv_len;
}

static void shm_destroy(IPCHandle* handle) {
    SharedMemData* shm = (SharedMemData*)handle->private_data;
    shmdt(shm->shmaddr);
    shmctl(shm->shmid, IPC_RMID, NULL);
    semctl(shm->semid, 0, IPC_RMID);
    free(shm);
    free(handle);
}

// 导出共享内存接口
const IPCInterface shared_mem_interface = {
    .server_init = shm_server_init,
    .client_init = shm_client_init,
    .send = shm_send,
    .recv = shm_recv,
    .destroy = shm_destroy
};
