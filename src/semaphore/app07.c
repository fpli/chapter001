/**
 * sem_open 是 POSIX 标准中用于创建或打开命名信号量的函数‌，
 * 主要用于进程间同步，成功时返回信号量指针，失败返回 SEM_FAILED。‌‌
 * 
 * #include <semaphore.h>
 * #include <fcntl.h>
 * #include <sys/stat.h>
 * sem_t *sem_open(const char *name, int oflag, mode_t mode, unsigned int value);
 * ‌name‌：信号量名称，不同进程必须使用完全一致的字符串，信号量文件默认存储在 /dev/shm 目录下, sem.前缀， 区别于共享内存文件。
 *‌ oflag‌：打开标志，常用 O_CREAT（不存在则创建）、O_CREAT | O_EXCL（不存在才创建，已存在则报错），可配合 O_RDWR 使用 。
 * ‌mode‌：权限位，仅在 O_CREAT 时有效，如 0644 表示用户可读写、其他用户只读 。
 * ‌value‌：初始值，范围 0 到 SEM_VALUE_MAX（小于 32767），互斥场景设 1，同步场景可设 0，已存在时被忽略 。‌‌‌
 * 
 * note: 
 * O_CREAT 和 O_EXCL 区别‌：O_CREAT 信号量已存在时不会报错，仅打开；O_CREAT | O_EXCL 已存在时会返回错误，确保创建的是新信号量 。
 * ‌销毁要分两步‌：sem_close() 只关闭当前进程的引用，sem_unlink() 才从系统删除信号量对象，两者都需调用 。
 * ‌初始值仅创建时生效‌：打开已存在的信号量时，mode 和 value 参数可省略，传了也无害但会被忽略 。‌‌
 */

#include <semaphore.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>

int main() 
{
    // based shared memory semaphore example
    sem_t *sem = sem_open("/my_semaphore", O_CREAT | O_RDWR, 0644, 1);
    if (sem == SEM_FAILED) {
        perror("sem_open failed");
        exit(EXIT_FAILURE);
    }
    sem_wait(sem);    // P 操作，拿不到就阻塞
    // 访问共享资源...
    sleep(120);       // 模拟访问共享资源的耗时操作

    sem_post(sem);    // V 操作，释放资源
    sem_close(sem);                    // 关闭信号量
    sem_unlink("/my_semaphore");       // 从系统删除（可选）
    return 0;
}
