#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

struct person
{
    /* data */
    int id;
    char name[256];
    int age;
};

// mmap返回的地址位于堆和栈之间，通常远高于堆，低于栈地址
int seekAddress() {
    // 1. 栈地址
    int stack_var;
    printf("Stack address: %p\n", &stack_var);

    // 2. 堆地址
    void *heap_ptr = malloc(1024);
    printf("Heap address:  %p\n", heap_ptr);

    // 3. mmap 地址
    void *mmap_ptr = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (mmap_ptr != MAP_FAILED) {
        printf("mmap address:  %p\n", mmap_ptr);
        munmap(mmap_ptr, 4096);
    }

    free(heap_ptr);
    return 0;
}

int main(int argc, char const *argv[])
{
    /* code */
    int fd = open("student", O_CREAT|O_RDWR|O_TRUNC, 0644);
    size_t s = sizeof(struct person);
    ftruncate(fd, s);
    struct person *p = mmap(NULL, s, PROT_READ|PROT_WRITE, MAP_SHARED, fd, 0);

    close(fd);

    struct person person = {1, "王宝强", 20};
    for (size_t i = 0; i < 100000; i++)
    {
        /* code */
        memcpy(p, &person, s);
        person.id++;
        sleep(1);
    }
    
    unlink("student");

    return 0;
}
