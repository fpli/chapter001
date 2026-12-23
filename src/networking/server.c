#include <stdio.h>
#include <assert.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>

int main()
{
    // www.daemoncoder.com
    const char *ip = "127.0.0.1";
    int port = 10086;

    int sockfd = socket(PF_INET, SOCK_STREAM, 0);
    // assert(sockfd > 0);
    if (sockfd < 0) {
        perror("socket failed");
    }

    struct sockaddr_in address;
    bzero(&address, sizeof(address));
    address.sin_family = AF_INET;
    // IP 用 inet_pton 优先使用 inet_pton‌：它是现代标准，安全且自动处理字节序，无需手动计算整数。
    inet_pton(AF_INET, ip, &address.sin_addr);

    // 为了代码跨平台兼容，‌必须始终调用 htonl
    // htonl（Host to Network Long）用于将 32 位整数从‌主机字节序‌转换为‌网络字节序‌
    // INADDR_ANY: 通配地址,多网卡支持,动态适应‌：即使服务器的 IP 地址发生变化（如 DHCP 重新分配），只要端口不变，服务依然可用，无需修改代码重新编译。
    // address.sin_addr.s_addr = htonl(INADDR_ANY);


    // 端口用 htons，
    address.sin_port = htons(port);

    int ret = bind(sockfd, (struct sockaddr *)&address, sizeof(address));
    if (-1 == ret) {
        perror("bind failed");
        if (errno == EACCES) {
            exit(1); // 没有权限
        } else if (errno == EADDRINUSE) {
            exit(2); // 端口被占用
        } else {
            exit(errno);
        }
    }

    ret = listen(sockfd, 1024);
    assert(0 == ret);

    int i = 0;
    while (i++ < 3)
    {
        struct sockaddr_in client;
        socklen_t client_addrlen = sizeof(client);
        int connfd = accept(sockfd, (struct sockaddr *)&client, &client_addrlen);
        if (connfd < 0) {
            perror("accept failed");
        } else {
            char client_ip[INET_ADDRSTRLEN];
            printf("connected with %s:%d\n", inet_ntop(AF_INET, &client.sin_addr, client_ip, INET_ADDRSTRLEN), ntohs(client.sin_port));
            char buffer[64] = {0};
            int n = recv(connfd, buffer, sizeof(buffer), 0);
            printf("receive %d bytes, data:%s\n", n, buffer);
            send(connfd, buffer, n, 0);

            char buf[32] = {0};
            int len = read(connfd, buf, sizeof(buf));
            if (len > 0){
                printf("read %d bytes, content=%s\n", len, buf);
            } else if (len == 0) {
                printf("peer closed connection\n");
                continue;
            } else {
                 perror("read failed");
                 continue;
            }
            
        }
    }

    close(sockfd);
    return 0;
}