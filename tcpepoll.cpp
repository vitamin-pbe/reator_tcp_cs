#include <signal.h>
#include "EchoServer.h"

EchoServer *echoserver;
void Stop(int sig)
{
    printf("sig=%d\n", sig);
    //调用EchoServer的Stop()函数，停止服务器
    echoserver->Stop();
    printf("EchoServer已停止.\n");
    delete echoserver;
    printf("EchoServer对象已删除.\n");
    exit(0);
}

int main(int argc,char *argv[])
{
    if (argc != 3) 
    { 
        printf("usage: ./echoepoll ip port\n"); 
        printf("example: ./echoepoll 192.168.150.128 5085\n\n"); 
        return -1; 
    }

    signal(SIGTERM, Stop);   //信号15，系统kill或1killall命令默认发送的信号
    signal(SIGINT, Stop);    //信号2，Ctrl+C发送的信号

    echoserver = new EchoServer(argv[1], atoi(argv[2]), 3, 2);
    echoserver->Start();
    return 0;
}  
