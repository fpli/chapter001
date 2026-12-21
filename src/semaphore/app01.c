/**
 * 基于不同的目的，信号量可以分为两类：用于实现互斥的“二进制信号量”和用于同步的“计数信号量”。
 * 
 * 二进制信号量起到了互斥锁的作用，当多个进程或线程访问共享资源时，确保同一时刻只有一个进程或线程进入了临界区，起到了“互斥”的作用
 * 使用信号量解决线程间同步的问题
 * 无名信号量实现互斥锁：
 * 流程：
 *  ①　创建信号量并初始化 sem_t unnamed_sem(信号量声明为全局变量 ) sem_init(&unnamed_sem,0,1);
 *  ②　线程中调用sem_wait(&unnamed_sem) 信号量-1 相当于加锁
 *  ③　线程内容执行完毕执行sem_post(&unnamed_sem)信号量+1 ，相当于解锁
 */ 
#include <stdio.h>
#include <unistd.h>
#include <semaphore.h>
#include <pthread.h>

sem_t unnamed_sem;
int shard_num = 0;

void *plusOne(void *argv) {
	//信号量互斥 加锁
	sem_wait(&unnamed_sem);
	int tmp = shard_num + 1;
	shard_num = tmp;

	//信号量唤醒 解锁
	sem_post(&unnamed_sem);
}

int main() {
	//初始化信号量
	int ret = sem_init(&unnamed_sem, 0, 1);
	if (ret != 0) {
		perror("sem_init");
		return 1;
	}

	pthread_t tid[10000];
	for (int i = 0; i < 10000; i++) 
    {
	    pthread_create(tid + i, NULL, plusOne, NULL);
	}

	for (int i = 0; i < 10000; i++) 
    {
	    pthread_join(tid[i], NULL);
	}

	ret = sem_destroy(&unnamed_sem);

	if (ret != 0) {
		perror("sem_destroy");
		return 1;
	}

    printf("shard_num is %d\n", shard_num);
    return 0;
}

