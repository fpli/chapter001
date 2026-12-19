/**
 * 使用信号量解决进程间同步的问题：
 * ①　开启两块共享内存，一块存信号量，一块存读写内容
 * ②　打开共享内存，的得到文件描述符
 * ③　设置共享内存大小
 * ④　映射
 * ⑤　初始化共享变量 信号量sem_init(sem,1,1）;
 * ⑥　 父进程/子进程调用sem_wait(sem) 相当于获取锁
 * ⑦　执行完 sem_post(sem) 另一进程再获取锁执行
 * ⑧　waitpid(pid,NULL,0) 父进程等待子进程执行完毕
 * ⑨　父进程销毁信号量
 * ⑩　父子进程都要解除映射
 * ⑪　父子进程都要关闭文件描述符
 * ⑫　父进程删除两个内存shm_unlink()
 * 解除映射 关闭文件描述符都要做 但是销毁、删除只要做一次
 */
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
	char *shm_sem_name = "unnamed_sem_shm_sem";
	char *shm_value_name = "unnamed_sem_shm_value";
	//开启一块共享内存
	int sem_fd = shm_open(shm_sem_name, O_RDWR | O_CREAT ,0666);
	int shm_fd = shm_open(shm_value_name, O_RDWR | O_CREAT ,0666);

	//设置共享内存大小
	int ret = ftruncate(sem_fd,sizeof(sem_t));
	if (ret != 0) {
		perror("ftruncate");
	}
	
	ret = ftruncate(shm_fd,sizeof(int));
	if (ret != 0) {
		perror("ftruncate");
	}

	//映射        信号量必须置于共享内存区域
	sem_t *sem = mmap(NULL,sizeof(sem_t),PROT_READ | PROT_WRITE,MAP_SHARED, sem_fd, 0);

	int *value = mmap(NULL,sizeof(int),PROT_READ | PROT_WRITE,MAP_SHARED, shm_fd, 0);
	if (sem == MAP_FAILED) {
		perror("sem共享内存对象映射到内存失败!\n");
	}

	if (value == MAP_FAILED) { 
		perror("value共享内存对象映射到内存失败!\n");
	}

	//初始化共享变量 和信号量
	*value = 0;
	sem_init(sem,1,1); // sem_init()的第二个参数应设置为非零值，来告诉操作系统内核，这个信号量是用来进程间通信的

	//创建子进程
	pid_t pid = fork();

	if (pid < 0) {
		perror("fork");
	}

	if (pid == 0) {
		//子进程
		sem_wait(sem);
		int tmp = *value + 1;
		sleep(1);
		*value = tmp;
		sem_post(sem);

	} else if (pid > 0) {
		//父进程
		sem_wait(sem);
		int tmp = *value + 1;
		sleep(1);
		*value = tmp;
		sem_post(sem);

		//父进程要等待子进程执行完毕
		waitpid(pid,NULL,0);
		printf("this is father,child finishe\n");
		printf("the final value is %d\n",*value);

	} else {
        perror("fork");
    }

	//到这一步说明子进程已经结束
	if (pid > 0) { //没必要吧
		if (sem_destroy(sem) == -1) {
			perror("sem_destroy");
		}
	}

	//父子进程都要解除映射
	munmap(sem,sizeof(sem));
	ret = munmap(value,sizeof(int));
	if (ret != 0) {
		perror("munmap");
	}

	//父子进程都要关闭文件描述符
	close(sem_fd);
	ret = close(shm_fd);
	if (ret == -1) {
		perror("close");
	}

	//删除共享内存 只需要删除一次 父进程来做              如果调用时别的进程真在使用共享对象则等待
	//所有进程释放资源后才会销毁相关资源
	if (pid > 0) {
	    shm_unlink(shm_sem_name);
	    ret = shm_unlink(shm_value_name);
        if (ret != 0) {
            perror("shm_unlink");
            return 1;
        }
	}
	
	
}
