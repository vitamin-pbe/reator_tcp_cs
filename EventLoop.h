#pragma once
#include <functional>
#include "Epoll.h"
#include <memory>
#include <unistd.h>
#include <sys/syscall.h>
#include <queue>
#include <mutex>
#include <map>
#include <atomic>
#include <sys/eventfd.h>
#include <sys/timerfd.h>
#include "Connection.h"

class Channel;
class Epoll;
class Connection;
using spConnection = std::shared_ptr<Connection>;

//事件循环类
class EventLoop
{
private:
    int timetvl_;                                           //定时器的时间间隔，单位为秒
    int timeout_;                                           //Connection对象的超时时间，单位为毫秒
    std::unique_ptr<Epoll> ep_;                             //每个事件循环只有一个Epool
    std::function<void(EventLoop*)> epolltimeoutcallback_;  //epoll_wait()超时的回调函数  
    pid_t threadid_;                                        //事件循环所在的线程ID
    std::queue<std::function<void()>> taskqueue_;           //事件循环线程被eventfd唤醒后执行的任务队列
    std::mutex mutex_;                                      //任务队列同步的互斥锁
    int wakeupfd_;                                          //事件循环线程被唤醒的文件描述符
    std::unique_ptr<Channel> wakeupchannel_;                //wakeupfd_对应的channel
    int timerfd_;                                           //定时器文件描述符
    std::unique_ptr<Channel> timerchannel_;                 //timerfd_对应的channel
    bool mainloop_;                                         //标识是否是主事件循环，主事件循环负责处理定时器事件，子事件循环不处理定时器事件
    std::mutex mmutex_;                                     //保护conns_的互斥锁
    std::map<int, spConnection> conns_;                     //存放运行在事件循环上的连接
    std::function<void(int)> timercallback_;                //删除TcpServer中超时的Connection对象，将被设置为TcpServer::removeconn()
    std::atomic_bool stop_;                                 //停止事件循环的标志，在析构函数中将stop_的值设置为true，事件循环将退出

public:
    EventLoop(bool mainloop, int timetvl = 30, int timeout = 80);    //在构造函数中创建Epoll对象ep_
    ~EventLoop();   //在析构函数中销毁ep_

    void run();     //运行事件循环
    void stop();    //停止事件循环

    void updatechannel(Channel *ch);    // 把channel添加/更新到红黑树上，channel中有fd，也有需要监视的事件。
    void removechannel(Channel *ch);    //从红黑树上删除channel
    void setepolltimeoutcallback(std::function<void(EventLoop*)> fn);   //设置epoll_wait()超时的回调函数

    bool isinloopthread();    //判断当前线程是否是事件循环所在的线程

    void queueinloop(std::function<void()> fn);   //把任务添加到事件循环的任务队列中
    void wakeup();            //唤醒事件循环所在的线程，让它执行任务队列中的任务
    void handlewakeup();     //处理wakeupfd_上的读事件，事件循环所在的线程被唤醒后执行此函数

    void handletimer();      //闹钟响时的执行函数

    void newconnection(spConnection conn);    //把新连接添加到事件循环的连接容器中
    void settimercallback(std::function<void(int)> fn);   //将被设置为TcpServer::removeconn()

};