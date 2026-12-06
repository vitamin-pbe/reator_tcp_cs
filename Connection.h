#pragma once
#include <functional>
#include "Socket.h"
#include "InetAddress.h"
#include "Channel.h"
#include "EventLoop.h"
#include "Buffer.h"
#include "Timestamp.h"
#include <memory>
#include <atomic>
#include <sys/syscall.h>

class EventLoop;
class Channel;
class Connection;
using spConnection = std::shared_ptr<Connection>;

class Connection:public std::enable_shared_from_this<Connection>
{
private:
    EventLoop* loop_;           //Connection对应的事件循环，在构造函数中传入
    std::unique_ptr<Socket> clientsock_;        //与客户端通讯的socket,在构造函数中创建
    std::unique_ptr<Channel> clientchannel_;    //Connection对应的channel,在析构函数中创建
    Buffer inputbuffer_;
    Buffer outputbuffer_;
    std::atomic_bool disconnect_;   //客户端连接是否断开，若已断开则设置为true

    std::function<void(spConnection)> closecallback_;    //关闭fd_的回调函数，将回调TcpServer::closeconnection()
    std::function<void(spConnection)> errocallback_;    //fd_发生了错误的回调函数，将回调TcpServer::errorconnection()
    std::function<void(spConnection, std::string&)> onmessagecallback_;   //处理报文的回调函数，将回调TcpServer::onmessage()
    std::function<void(spConnection)> sendcompletecallback_;    //发送数据完毕后的回调函数，将回调TcpServer::sendcomplete()
    Timestamp lasttime_;            //时间戳，创建Connection对象时为当前时间，每接收到一个报文，把时间戳更新为当前时间

public:
    Connection(EventLoop* loop, std::unique_ptr<Socket> clientsock);
    ~Connection();
    
    int fd() const;                  //返回fd_成员
    std::string ip() const;          //返回ip_成员
    uint16_t port() const;           //返回port_成员

    void onmessage();                //处理对端发送过来的消息
    void closecallback();            //TCP连接关闭(断开)的回调函数，供Channel回调
    void errocallback();             //TCP链接错误的回调函数，供Channel回调
    void writcallback();             //处理写事件的回调函数，供Channel回调

    void setclosecallback(std::function<void(spConnection)>  fn);
    void seterrocallback(std::function<void(spConnection)>  fn);
    void setonmessagecallback(std::function<void(spConnection, std::string&)> fn);    //设置处理报文的回调函数
    void setsendcompletecallback(std::function<void(spConnection)> fn);                       //设置发送数据完毕后的回调函数，将回调TcpServer::sendcomplete()

    //发送数据，不管在任何线程中，都是调用此函数发送数据
    void send(const char *data, size_t size);  
    //发送数据，如果当前线程是IO线程，直接调用此函数，如果是工作线程，将此函数传给IO线程
    void sendinloop(const char *data, size_t size);
    
    bool timeout(time_t now, int val);    //判断是否超时，若当前时间与上次接收报文的时间戳的差值大于30秒，则返回true，否则返回false

};
