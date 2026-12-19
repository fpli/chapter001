/**
 * 六、计数信号量用于控制进程执行顺序
 * 通过计数信号量控制了父进程一定晚于子进程运行
 *
 * 流程：
 * ①　打开共享内存
 * ②　调整大小
 * ③　映射
 * ④　初始化信号量 sem_init(sem,1,0);
 * ⑤　父进程中设sem_wait(sem),子进程不设置
 * ⑥　就一定先执行子进程，子进程执行完毕设置sem_post(sem)再执行父进程
 * ⑦　父子进程关闭文件描述符号
 * ⑧　父子进程解除映射
 * ⑨　父进程删除共享内存
 */
#include <pthread.h>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <semaphore.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>

int main()
{
	char *shm_name = "unnamed_shm_name";

	//打开一块共享内存
	int fd = shm_open(shm_name, O_RDWR | O_CREAT, 0666);
    printf("fd = %d\n", fd);
	//调整大小
	ftruncate(fd, sizeof(sem_t));

	//映射
	sem_t *sem = mmap(NULL, sizeof(sem_t), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

	//初始化信号量
	sem_init(sem, 1, 0);

	pid_t pid = fork();

	if (pid < 0) {
		perror("fork");
	}

	if (pid == 0) {
		//子进程
		sleep(1);
		printf("this is son\n");
		sem_post(sem);

        sleep(100); // 确保父进程有时间清理共享内存
	} else if (pid > 0) {
		//父进程
		sem_wait(sem);
		printf("this is father\n");

		//父进程等待子进程退出并回收资源
		waitpid(pid, NULL, 0);
	} else {
        perror("fork");
    }

	//销毁信号量 子进程肯定已经执行完毕
	if (pid > 0) {
		if (sem_destroy(sem) == -1) {
			perror("sem_destroy");
		}
	}

	//父子进程都需要关闭文件描述符 解除映射
	if (munmap(sem,sizeof(sem))==-1){
		perror("munmap");
	}

	if (close(fd) == -1) {
		perror("close");
	}

	//shm_unlink释放共享内存只能调用一次 在父进程中调用
	if (pid > 0) {
		if (shm_unlink(shm_name) == -1) {
			perror("father shm_unlink");
		}
	}
	
	return 0;
}
