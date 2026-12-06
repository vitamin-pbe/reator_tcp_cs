#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <cstring>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cerrno>
#include <time.h>

int main(int argc, char *argv[])
{
    if(argc != 3)
    {
        printf("usage:./client ip port \n");
        printf("example:./client 192.168.150.128 6066\n\n");
        return -1;
    }
    int sockfd;
    struct sockaddr_in servaddr;
    char buf[1024];

    if((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
    {
        printf("socket() failed.\n");return -1;
    }

    //初始化
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(atoi(argv[2]));
    servaddr.sin_addr.s_addr = inet_addr(argv[1]);

    if(connect(sockfd, (struct sockaddr *) & servaddr, sizeof(servaddr)) != 0)
    {
        printf("connect(%s:%s)failed:%s.\n", argv[1], argv[2], strerror(errno));
        close(sockfd);return -1;
    }

    printf("connect ok.\n");
    printf("开始时间：%d\n", time(0));

    for(int ii = 0; ii < 100000; ii++)
    {
        memset(buf, 0, sizeof(buf));
        sprintf(buf, "我是老%d", ii);

        char tmpbuf[1024];
        memset(tmpbuf, 0, sizeof(tmpbuf));
        int len = strlen(buf);
        memcpy(tmpbuf, &len, 4);
        memcpy(tmpbuf + 4, buf, len);

        send(sockfd, tmpbuf, len + 4, 0);
        
        recv(sockfd, &len, 4, 0);

        memset(buf, 0, sizeof(buf));
        recv(sockfd, buf, len, 0);

        // printf("recv:%s\n", buf);
    }
    printf("结束时间：%d\n", time(0));

}

    