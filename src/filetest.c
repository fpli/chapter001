#include <stdio.h>
#include <string.h>
#include <strings.h>

int main(int argc, const char *argv[])
{
    if (argc < 2) {
        return 0;
    }
    FILE *fp = fopen(argv[1], "r");
    char buf[1024] = {0};
    memset(buf, 0, 1024);
    fgets(buf, 1024, fp);
    printf("%s \n", buf);
    while (!feof(fp))
    {
        memset(buf, 0, 1024);
        fgets(buf, 1024, fp);
        printf("%s \n", buf);
    }

    if (NULL != fp) {
        fclose(fp);
    }
    return 0;
}

void readFile(const char *filename)
{
    FILE *f = fopen(filename, "r");
    char buffer[4096] = {0};
    
    while (fgets(buffer, 4096, f) != NULL)
    {
        /* code */
        printf("%s", buffer);
        //recommended memset for zeroing out the buffer
        // memset(buffer, 0, 4096); 
    
        bzero(buffer, sizeof(buffer)); // 在 ‌POSIX.1-2008‌ 中正式‌移除‌
    }

    if (NULL != f) {
        fclose(f);
    }
}