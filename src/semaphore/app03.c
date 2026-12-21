/**
 * 五、计数信号量控制线程执行顺序
 *   信号量的功能强于互斥锁 强在计数功能 计数信号量起到了“控制顺序”的作用，明确了“谁先执行”、“谁后执行”
 *   流程：
 *   ①　初始化两个信号量 一个为empty 一个为full
 *   ②　empty初始值为1所以先进入写，full初始值为0所以等发出信号才能读
 *   ③　创建读写线程
 *   ④　写线程中 sem_wait(&empty) … sem_post(&full)
 *   ⑤　读线程中sem_wait(&full) … sem_post(&empty)
 *   ⑥　主线程中调用pthread_join来挂起等待子线程运行结束
 *   ⑦　主线程销毁信号量
 * 
 * 本例只展示了一个生产者和一个消费者在缓冲区为1时的协同工作，如果我们增加生产者和消费者的数量，信号量的取值范围自然就不再是0和1了。
 */
#include <stdio.h>
#include <unistd.h>
#include <semaphore.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>

// anonymous semaphore  匿名信号量
sem_t empty;
sem_t full;

int shared_num;

int rand_num()
{
    srand(time(NULL));
    return rand();
}

void *read_task(void *arg)
{
    for (int i = 0; i < 5; i++)
    {
        sem_wait(&full);
        printf("reader has read data\n");
        printf("the shared_num is %d\n", shared_num);
        sem_post(&empty);
    }
}

void *write_task(void *arg)
{
    for (int i = 0; i < 5; i++)
    {
        sem_wait(&empty);
        printf("\n==========> 第 %d 轮数据传输 <=========\n\n", i + 1);
        sleep(1);
        shared_num = rand_num();
        printf("writer has sent data\n");
        sem_post(&full);
    }
}

int main()
{
    // 初始化信号量
    // empty = malloc(sizeof(sem_t));
    // full = malloc(sizeof(sem_t));

    sem_init(&empty, 0, 1); // 初始化信号量为1 所以先进入写
    sem_init(&full, 0, 0);  // 初始化信号量为0 等些发出读信号才读

    // 创建读写线程
    pthread_t reader, writer;
    pthread_create(&reader, NULL, read_task, NULL);
    pthread_create(&writer, NULL, write_task, NULL);

    // 挂起等待读写线程结束
    pthread_join(reader, NULL);
    pthread_join(writer, NULL);

    // 销毁信号量
    sem_destroy(&empty);
    sem_destroy(&full);

    return 0;
}
