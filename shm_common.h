#ifndef SHM_COMMON_H
#define SHM_COMMON_H

#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define SHM_KEY 5678    // 共享内存唯一标识
#define SEM_KEY 9012    // 信号量唯一标识
#define SHM_SIZE 4096   // 共享内存大小（4KB）

// 信号量操作联合体（必须定义，否则semctl会报错）
union semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
};

// P操作：信号量减1，若为0则阻塞
int sem_p(int semid) {
    struct sembuf sb = {0, -1, SEM_UNDO};
    return semop(semid, &sb, 1);
}

// V操作：信号量加1，唤醒阻塞的进程
int sem_v(int semid) {
    struct sembuf sb = {0, 1, SEM_UNDO};
    return semop(semid, &sb, 1);
}

#endif
