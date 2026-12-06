#pragma once
#include "EventLoop.h"
#include "Socket.h"
#include "Channel.h"
#include "Acceptor.h"
#include "Connection.h"
#include "ThreadPool.h"
#include <map>
#include <mutex>
#include <memory>

class TcpServer
{
private:
    
    std::unique_ptr<EventLoop> mainloop_;               // 主事件循环
    std::vector<std::unique_ptr<EventLoop>> subloops_;  //从事件循环
    Acceptor accpetor_;                   //一个TcpServer只有一个Acceptor对象
    int threadnum_;                       //线程池的大小，即为事件循环的个数
    ThreadPool threadpool_;               //线程池
    std::mutex mmutex_;                   //保护conns_的互斥锁
    std::map<int, spConnection> conns_;   //一个TcpServer有多个Connection对象，存在map容器中。
    
    std::function<void(spConnection)> newconnectioncb_;
    std::function<void(spConnection)> closeconnectioncb_;
    std::function<void(spConnection)> errorconnectioncb_;
    std::function<void(spConnection, std::string &message)> onmessagecb_;
    std::function<void(spConnection)>  sendcompletecb_;
    std::function<void(EventLoop*)> timeoutcb_;

public:
    TcpServer(const std::string &ip, const uint16_t port, int threadnum = 3);
    ~TcpServer();

    void start();
    void stop();

    void newconnetction(std::unique_ptr<Socket> clientsock);  //处理新客户端连接请求
    void closeconnection(spConnection conn);    //关闭客户端连接，在ConnConnection类中回调此函数
    void errorconnection(spConnection conn);    //客户端的链接错误，在Connection类中回调此函数  
    void onmessage(spConnection conn, std::string& message);     //处理客户端的请求报文，在Connection类中回调此函数
    void sendcomplete(spConnection conn);       //数据发送完成后，在Connection类中回调此函数
    void epolltimeout(EventLoop *loop);         //epoll_wait()超时，在EventLoop类中回调此函数

    void setnewconnectioncb(std::function<void(spConnection)> fn);
    void setcloseconnectioncb(std::function<void(spConnection)> fn);
    void seterrorconnectioncb(std::function<void(spConnection)> fn);
    void setonmessagecb(std::function<void(spConnection,std::string &message)> fn);
    void setsendcompletecb(std::function<void(spConnection)> fn);
    void settimeoutcb(std::function<void(EventLoop*)> fn);

    void removeconn(int fd);                    //从conns_中删除Connection对象，在Eventloop:handletimer()中调用此函数删除超时的连接

};