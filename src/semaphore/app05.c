/**
 * 七、有名信号量
 *   有名信号量名称形如/someone ,以一个斜线开头\0字符结尾，类似于有名管道，打头斜线之后不许再出现斜线，
 *   不同的进程可以通过相同的信号量名称访问同一个信号量，类似于有名管道 
 *   有名信号量通常用于进程间通信
 * 
 * 八、有名信号量在文件系统的表示
 *     /dev/shm 目录下可以看到创建的有名信号量
 *  
 * 有名信号量用做二进制信号量:
 */
#include <stdio.h>
#include <semaphore.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>

// 高性能数据传输‌	‌共享内存 + 信号量‌	共享内存负责传数据，信号量负责同步，兼顾速度与正确性。
int main()
{
	char *sem_name = "/named_sem";
	char *shm_name = "/named_sem_shm";

	//初始化命名信号量
	sem_t *sem = sem_open(sem_name, O_CREAT, 0666, 1);

	//初始化共享内存  shm_open打开共享内存文件
	//第一个权限和第二个权限分别是写给谁？
	int fd = shm_open(shm_name , O_CREAT | O_RDWR ,0666);

	//调整共享内存大小
	ftruncate(fd, sizeof(int));

	//映射    前后权限写给谁?
	int *value = mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

	//初始化共享变量指针
	*value = 0;


	//创建子进程
	pid_t pid = fork();

	if (pid < 0) {
		perror("fork");
	}
	
    //一个进程执行完另一个执行
    sem_wait(sem);  
    int tmp = *value + 1;
    sleep(1);
    *value = tmp;
    sem_post(sem);

    //每个进程在使用完毕后关闭对信号量的连接
    sem_close(sem);

	if (pid > 0) {

		//父进程要等待子进程执行完毕
		waitpid(pid,NULL,0);

		printf("子进程执行结束 value = %d\n",*value);

		//有名信号量的取消链接只能执行一次 跟释放共享内存道理一样
		sem_unlink(sem_name);
	}


	//父子进程都要解除映射
	munmap(value, sizeof(int));

	//父子进程都要关闭文件描述符
	close(fd);


	//删除共享内存 只需要删除一次 父进程来做              如果调用时别的进程真在使用共享对象则等待
	//所有进程释放资源后才会销毁相关资源
	if (pid > 0) {
	    int ret = shm_unlink(shm_name);
		if (ret != 0) {
		    perror("shm_unlink");
		    return 1;
		}
	}
	
    return 0;
}
