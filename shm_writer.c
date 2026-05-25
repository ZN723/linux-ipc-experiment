#include "shm_common.h"

int main() {
    int shmid, semid;
    char *shmaddr;
    union semun sem_arg;
    char input_buf[SHM_SIZE];

    // 创建共享内存
    shmid = shmget(SHM_KEY, SHM_SIZE, IPC_CREAT | 0666);
    if (shmid == -1) {
        perror("创建共享内存失败");
        exit(EXIT_FAILURE);
    }

    // 创建信号量
    semid = semget(SEM_KEY, 1, IPC_CREAT | 0666);
    if (semid == -1) {
        perror("创建信号量失败");
        exit(EXIT_FAILURE);
    }

    // 初始化信号量为0（表示无数据可读）
    sem_arg.val = 0;
    if (semctl(semid, 0, SETVAL, sem_arg) == -1) {
        perror("初始化信号量失败");
        exit(EXIT_FAILURE);
    }

    // 将共享内存挂载到进程地址空间
    shmaddr = shmat(shmid, NULL, 0);
    if (shmaddr == (char*)-1) {
        perror("挂载共享内存失败");
        exit(EXIT_FAILURE);
    }
    printf("[共享内存写进程] 启动成功\n");

    // 手动输入要写入的内容
    printf("请输入要写入共享内存的内容：");
    fgets(input_buf, SHM_SIZE, stdin);
    input_buf[strcspn(input_buf, "\n")] = 0;

    // 写入共享内存
    strncpy(shmaddr, input_buf, SHM_SIZE-1);
    printf("[共享内存写进程] 已写入：%s\n", input_buf);

    // 通知读进程可以读取（V操作）
    sem_v(semid);
    printf("[共享内存写进程] 已通知读进程\n");

    // 等待读进程读取完成（P操作）
    sem_p(semid);
    printf("[共享内存写进程] 收到读进程确认，通信完成\n");

    // 清理资源
    shmdt(shmaddr);  // 卸载共享内存
    shmctl(shmid, IPC_RMID, NULL);  // 删除共享内存
    semctl(semid, 0, IPC_RMID);     // 删除信号量
    printf("[共享内存写进程] 资源已清理，程序退出\n");

    return 0;
}
