#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

struct ret
{
    int a;
    long b;
    char g[256];
};

void funcA() 
{ 
    printf("A\n"); 
}

void funcB() 
{ 
    printf("B\n"); 
}

// on_exit的清理函数示例
struct my_data 
{
    int done;
    char msg[50];
};

// 清理函数：接收退出状态和用户数据
void cleanup_handler(int status, void *arg) 
{
    struct my_data *msg = (struct my_data *)arg;
    if (msg && !msg->done) {
        msg->done = 1; // 标记清理已完成
    } else {
        printf("[Cleanup] Warning: msg is NULL or already cleaned up.\n");
        return;
    }

    printf("[Cleanup] Process exiting with status: %d\n", status);
    printf("[Cleanup] User message: %s\n", msg ? msg->msg : "NULL");

    if (status == 0) {
        printf("[Cleanup] Success: Performing normal cleanup...\n");
    } else {
        printf("[Cleanup] Error: Performing emergency cleanup...\n");
    }

    free(msg); // 释放动态分配的内存
}

int main(void)
{
    int *p;
    char *l = "fgdgdffdfdfdsfvddfvdvdsvf";
    struct ret *m;
    m = (struct ret *)malloc(sizeof(struct ret));
    m->a = 30;
    m->b = 100L;
    strcpy(m->g, "gfgfgfg-hello, good afternoon. english is very good for us.");
    printf("%lu, %lu, %lu, %s \n", sizeof(p), sizeof(l), sizeof(m), m->g);
    free(m);

    /**
     * atexit 是 C/C++ 标准库中用于注册‌进程正常终止时执行的清理函数‌的机制。
     * 它允许开发者在程序退出前自动执行资源释放、日志保存或状态清理等操作，从而实现“优雅退出”。
     */
    // atexit 是进程级的，所有线程共享。触发条件:1 return from main, 2 显式调用 exit().
    // 执行顺序：后进先出 (LIFO)
    // 重复注册‌：同一个函数可以被多次注册，每次注册都会在退出时执行一次。
    // 如果需要去重，需手动管理或使用 on_exit（非标准，Linux 特有）等替代方案。
    atexit(funcA); //先注册 A
    atexit(funcB); //后注册 B

    /**
     * on_exit 是 Linux 系统下特有的一个库函数，用于注册在进程‌正常终止‌时执行的回调函数。
     * 它是 atexit 的增强版，主要区别在于它允许向清理函数传递参数（包括退出状态码和用户自定义数据）。
     * #include <stdlib.h>
     * int on_exit(void (*function)(int, void *), void *arg);
     * 返回值‌：成功返回 0，失败返回非零值。
     * 
     * 参数 function‌：指向清理函数的指针。该函数必须接受两个参数：
     *  int status：传递给 exit() 的状态码。
     *  void *arg：注册时传入的用户自定义数据指针。
     * 参数 arg‌：用户自定义的数据指针，将在进程退出时原样传递给 function。
     * on_exit 是进程级的，所有线程共享。触发条件:1 return from main, 2 显式调用 exit().
     * on_exit 和 atexit 注册的函数共享同一个内部链表。
     * 
     */
    char *my_data = "Hello from main";
    struct my_data *data = malloc(sizeof(struct my_data));
    data->done = 0;
    strcpy(data->msg, my_data);
    // 注册清理函数，并传递数据指针
    if (on_exit(cleanup_handler, data) != 0) {
        fprintf(stderr, "Failed to register on_exit handler\n");
        return 1;
    }
    sleep(1); // 模拟一些操作

    return 0;
}