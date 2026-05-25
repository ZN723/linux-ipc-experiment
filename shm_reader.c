#include "shm_common.h"

int main() {
    int shmid, semid;
    char *shmaddr;

    // 获取共享内存
    shmid = shmget(SHM_KEY, SHM_SIZE, 0666);
    if (shmid == -1) {
        perror("获取共享内存失败（请先启动写进程）");
        exit(EXIT_FAILURE);
    }

    // 获取信号量
    semid = semget(SEM_KEY, 1, 0666);
    if (semid == -1) {
        perror("获取信号量失败");
        exit(EXIT_FAILURE);
    }

    // 挂载共享内存
    shmaddr = shmat(shmid, NULL, 0);
    if (shmaddr == (char*)-1) {
        perror("挂载共享内存失败");
        exit(EXIT_FAILURE);
    }
    printf("[共享内存读进程] 启动成功\n");

    // 等待写进程写入数据（P操作）
    printf("[共享内存读进程] 等待写进程写入数据...\n");
    sem_p(semid);

    // 读取共享内存数据
    printf("[共享内存读进程] 读取到数据：%s\n", shmaddr);

    // 通知写进程读取完成（V操作）
    sem_v(semid);
    printf("[共享内存读进程] 已通知写进程\n");

    // 清理资源
    shmdt(shmaddr);
    printf("[共享内存读进程] 程序退出\n");

    return 0;
}
