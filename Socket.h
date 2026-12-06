#pragma once

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/types.h>          
#include <arpa/inet.h>
#include <sys/fcntl.h>
#include <sys/epoll.h>
#include <netinet/tcp.h>      // TCP_NODELAY需要包含这个头文件。
#include "InetAddress.h"

//创建一个非阻塞的socket
int createnoblocking();

class Socket
{
private:
    const int fd_;       //socket持有的fd，在构造函数中传进来
    std::string ip_;     //如果是listenfd，存放服务端监听的ip,如果是客户端连接的fd，存放对端的ip
    uint16_t port_;      //如果是listenfd，存放服务端监听的port,如果是客户端连接的fd，存放外部端口 

public:
    Socket(int fd);      //构造函数，传入一个已经准备好的fd
    ~Socket();           //在析构函数中将关闭fd

    int fd() const;                         //返回fd_成员
    std::string ip() const;                 //返回ip_成员
    uint16_t port() const;                  //返回port_成员
    void setipport(const std::string &ip, uint16_t port);         //设置ip_，port_成员
    
    void setreuseaddr(bool on);             //设置SO_REUSEADDR选项，true-打开，false-关闭
    void setreuseport(bool on);             //设置SO_REUSEPORT选项
    void settcpnodelay(bool on);            //设置TCP_NODELAY选项
    void setkeepalive(bool on);             //设置SO_KEEPALIVE选项
    void bind(const InetAddress& servaddr); //服务端的socket将调用此函数
    void listen(int nn = 128);              //服务端的socket将调用此函数
    int accept(InetAddress& clientaddr);    //服务端的socket将调用此函数
};

