/**
 * 有名信号量用做计数信号量:
 *  通过有名信号量阻塞父进程运行 先执行子进程 实现控制执行顺序的功能
 *  
 */
#include <stdio.h>
#include <semaphore.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>

int main()
{
    // 运行时生成 /dev/shm/sem.named_sem
	char *sem_name = "/named_sem";

	//初始化有名信号量 通过sem_open（）直接创建并初始化一个信号量，返回值就是信号量
	sem_t *sem = sem_open(sem_name, O_CREAT, 0666, 0);

	//创建子进程
	pid_t pid = fork();

	if (pid < 0) {
		perror("fork");
	}
	
	if (pid > 0) {

		sem_wait(sem);
		
		printf("this is father\n");

		//等待回收子进程
		waitpid(pid,NULL,0);

		//释放引用  每个进程在使用完信号量后还要关闭对信号量的连接 sem_close 用专门的函数
		sem_close(sem);

		int ret = sem_unlink(sem_name); //父进程 最后要sem_unlink()一下
		if (ret != 0) {
		    perror("sem_unlink");
		    return 1;
		}
	} else if (pid == 0) {
		sleep(1);
		printf("this is son\n");
		sem_post(sem);

		//释放引用 每个进程在使用完信号量后还要关闭对信号量的连接 sem_close 用专门的函数
		sem_close(sem);
	}

	return 0;
}
