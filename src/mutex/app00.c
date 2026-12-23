/**
 * POSIX 互斥锁（pthread_mutex_t）默认仅用于‌同一进程内的线程间同步‌。
 * 要实现‌跨进程‌的共享内存同步，必须将互斥锁放置在共享内存中，并显式设置其属性为“进程间共享”。 
 * 1. 核心实现步骤
    第一步：创建或打开共享内存
    使用 shm_open POSIX 接口或 mmap 系统调用创建一块多个进程均可访问的内核内存区域。
    互斥锁变量必须位于这块内核内存中，而不能是某个进程的栈或堆变量。

    第二步：配置互斥锁属性
    这是最关键的一步。需要初始化一个 pthread_mutexattr_t 属性对象，并将其 pshared 属性设置为 PTHREAD_PROCESS_SHARED。

    PTHREAD_PROCESS_PRIVATE（默认值）：仅限同一进程内的线程使用。
    PTHREAD_PROCESS_SHARED：允许不同进程中的线程共享该锁。
    
    第三步：在共享内存中初始化互斥锁
    调用 pthread_mutex_init，传入共享内存中互斥锁变量的地址和配置好的属性对象。
    ‌注意:必须在所有进程开始使用该锁之前，由其中一个进程完成初始化。

    第四步：正常加锁与解锁
    各进程在访问共享数据前调用pthread_mutex_lock，访问结束后调用pthread_mutex_unlock。用法与线程间同步完全一致。
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <pthread.h>
#include <errno.h>
#include <sys/wait.h>

#define SHM_NAME "/my_shm_mutex"
#define SHM_SIZE 4096

// 定义共享数据结构，包含互斥锁和业务数据
typedef struct {
    int done;               // 标志位，表示互斥锁是否已初始化
    pthread_mutex_t mutex;  // 互斥锁必须放在结构体头部或固定偏移
    int counter;            // 共享业务数据
} SharedData;

int main() {
    int fd;
    SharedData *shared;
    pthread_mutexattr_t attr;

    // 1. 创建共享内存
    fd = shm_open(SHM_NAME, O_CREAT | O_RDWR, 0666);
    if (fd == -1) {
        perror("shm_open");
        exit(EXIT_FAILURE);
    }
    
    // 设置共享内存大小
    ftruncate(fd, sizeof(SharedData));

    // 2. 映射共享内存到当前进程地址空间
    shared = mmap(NULL, sizeof(SharedData), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (shared == MAP_FAILED) {
        perror("mmap");
        close(fd);
        exit(EXIT_FAILURE);
    }

    // 3. 配置互斥锁属性为进程间共享
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_setpshared(&attr, PTHREAD_PROCESS_SHARED);
    
    // 【可选但推荐】设置健壮性属性，防止持有锁的进程崩溃导致死锁
    pthread_mutexattr_setrobust(&attr, PTHREAD_MUTEX_ROBUST);

    // 4. 在共享内存中初始化互斥锁
    // 注意：通常由第一个创建共享内存的进程执行初始化，其他进程直接lock即可
    // 实际生产中需配合标志位确保只初始化一次
    if (!shared->done) {
        pthread_mutex_init(&shared->mutex, &attr);
        shared->done = 1; // 标记互斥锁已初始化
    }
    // pthread_mutex_init(&shared->mutex, &attr);
    
    // 销毁属性对象（锁已初始化，属性对象可销毁）
    pthread_mutexattr_destroy(&attr);

    // --- 模拟业务逻辑 ---
    // 创建子进程，父子进程共享同一块共享内存
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        exit(EXIT_FAILURE);
    }

    // 加锁
    int ret = pthread_mutex_lock(&shared->mutex);
    if (ret == EOWNERDEAD) {
        // 如果上一个持有锁的进程崩溃了，会返回此错误
        printf("Previous owner died. Recovering state...\n");
        pthread_mutex_consistent(&shared->mutex); // 标记状态一致
    } else if (ret != 0) {
        perror("pthread_mutex_lock");
    }

    // 临界区：安全访问共享数据
    shared->counter++;
    printf("Process %d: Attempting to lock mutex, Counter: %d\n", getpid(), shared->counter);

    // 解锁
    pthread_mutex_unlock(&shared->mutex);

    if (pid > 0) {
        wait(NULL); // 父进程等待子进程结束
        // 5. 清理资源
        // --- 清理工作（通常由最后一个使用的进程执行） ---
        pthread_mutex_destroy(&shared->mutex); // 销毁锁
        munmap(shared, sizeof(SharedData));    // 解除映射
        close(fd);                             // 关闭文件描述符
        shm_unlink(SHM_NAME);                  // 删除共享内存对象
    }
    
    return 0;
}
/**
 * 3. 关键注意事项
    A. 内存位置限制
    互斥锁变量‌必须‌位于共享内存段（通过 mmap 映射）或 System V 共享内存中。
    如果将锁放在普通 malloc 分配的堆内存或栈上，其他进程无法访问该地址，同步将失效。

    B. 初始化时机
    pthread_mutex_init 必须在任何进程尝试 lock 之前执行。
    通常的做法是：
        创建共享内存的进程负责初始化锁。
        或者使用一个额外的标志位（也在共享内存中）来确保只有一个进程执行初始化。
    
    C. 进程崩溃处理（Robust Mutex）
    普通互斥锁如果持有者进程崩溃（Crash）而未解锁，其他等待的进程将永久阻塞（死锁）。
    解决方案‌：使用 pthread_mutexattr_setrobust(&attr, PTHREAD_MUTEX_ROBUST)。
    效果‌：当持有锁的进程终止时，下一个调用 pthread_mutex_lock 的进程会收到 EOWNERDEAD 错误码。
        此时，该进程应检查数据一致性，调用 pthread_mutex_consistent() 修复状态，然后继续执行并最终解锁。
    
    D. 性能优势
    相比于 System V 信号量或文件锁，基于 PTHREAD_PROCESS_SHARED 的互斥锁在Linux底层通常基于 ‌Futex‌（Fast Userspace Mutex）实现。在无竞争情况下，它完全在用户态运行，无需系统调用，因此性能极高，是跨进程互斥的首选方案。

    E. 销毁顺序
    程序退出时，应先调用 pthread_mutex_destroy，再 munmap 解除映射，最后 shm_unlink 删除共享内存对象。确保没有进程正在使用该锁时才进行销毁。
 */