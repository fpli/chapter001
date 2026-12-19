/**
 * 注意事项与常见问题
 * 权限问题：shm_open的mode参数需合理设置（如0644），否则其他进程可能无法访问。
 * 对象名称规范：共享内存对象名称需以/开头（如/my_shm），否则shm_open会失败。
 * 内存释放顺序：先通过munmap取消映射，再通过shm_unlink删除对象，避免内存泄漏。
 * 数据同步：共享内存无默认同步机制，多进程并发读写时需配合信号量、互斥锁等同步手段，避免数据竞争。
 * 大小匹配：mmap的length需与ftruncate设置的共享内存大小一致，否则可能出现访问越界。
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/wait.h>
 
#define SHM_NAME "/my_shared_mem"  // 共享内存对象名称
#define SHM_SIZE 1024             // 共享内存大小（1KB）
 
int main() {
    int shm_fd;
    char *shm_addr;
 
    // 1. 创建共享内存对象（读写模式，权限0644）
    shm_fd = shm_open(SHM_NAME, O_CREAT | O_RDWR, 0644);
    if (shm_fd == -1) {
        perror("shm_open failed");
        exit(EXIT_FAILURE);
    }
 
    // 2. 设置共享内存大小
    if (ftruncate(shm_fd, SHM_SIZE) == -1) {
        perror("ftruncate failed");
        shm_unlink(SHM_NAME);
        exit(EXIT_FAILURE);
    }
 
    // 3. 映射共享内存到虚拟地址空间
    shm_addr = (char *)mmap(NULL, SHM_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (shm_addr == MAP_FAILED) {
        perror("mmap failed");
        shm_unlink(SHM_NAME);
        exit(EXIT_FAILURE);
    }
 
    // 关闭共享内存文件描述符（映射后可关闭，不影响映射关系）
    close(shm_fd);
 
    // 4. 创建子进程
    pid_t pid = fork();
    if (pid == -1) {
        perror("fork failed");
        munmap(shm_addr, SHM_SIZE);
        shm_unlink(SHM_NAME);
        exit(EXIT_FAILURE);
    }
 
    if (pid == 0) {  // 子进程：读取共享内存数据
        printf("子进程：等待父进程写入数据...\n");
        sleep(2);  // 等待父进程写入
 
        // 读取共享内存内容
        printf("子进程：从共享内存读取到：%s\n", shm_addr);
 
        // 子进程取消映射
        if (munmap(shm_addr, SHM_SIZE) == -1) {
            perror("munmap failed (child)");
            exit(EXIT_FAILURE);
        }
        sleep(100); // 确保父进程有时间清理共享内存
        exit(EXIT_SUCCESS);
    } else {  // 父进程：写入数据到共享内存
        const char *msg = "Hello, 共享内存！这是父进程的消息";
        strncpy(shm_addr, msg, SHM_SIZE - 1);  // 留一个字节存'\0'
        shm_addr[SHM_SIZE - 1] = '\0';  // 确保字符串结束符
        printf("父进程：已写入数据到共享内存\n");
 
        // 等待子进程结束
        wait(NULL);
 
        // 父进程取消映射
        if (munmap(shm_addr, SHM_SIZE) == -1) {
            perror("munmap failed (parent)");
            exit(EXIT_FAILURE);
        }
 
        // 删除共享内存对象
        if (shm_unlink(SHM_NAME) == -1) {
            perror("shm_unlink failed");
            exit(EXIT_FAILURE);
        }
        printf("父进程：共享内存已释放\n");
    }
 
    return 0;
}