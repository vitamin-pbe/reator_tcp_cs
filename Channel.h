#pragma once
#include <sys/epoll.h>
#include <functional>
#include "EventLoop.h"
#include "InetAddress.h"
#include "Socket.h"
#include <memory>

class EventLoop;

class Channel
{
private:
    int fd_ = -1;                         //Channel拥有的fd，Channel和fd试试一对一关系
    EventLoop* loop_;           //Channel对应的红黑树，Channel与Epoll是多对一的关系，一个Channel只对应一个Epoll
    bool inepoll_ = false;                //Channel是否已添加大奥epoll树上，如果未添加，调用epoll_ctl()的时候用EPOLL_CTL_ADD,否则用EPOLL_CTL_MOD
    uint32_t events_ = 0;                 //fd_需要监视的事件，listenfd和clientfd需要监视EPOLLIN，clientfd还可能需要监视EPOLLOUT
    uint32_t revents_ = 0;                //fd_已发生的事件
    std::function<void()> readcallback_;  //fd_读事件的回调函数，入股是accpetchannel，将回调Acceptor::newconnection()，如果是
    std::function<void()> closecallback_; //关闭fd_的回调函数，将回调Connection::closecallback()
    std::function<void()> errocallback_;  //fd_发生了错误的回调函数，将回调Connection::errocallback()  
    std::function<void()> writecallback_; //fd_写事件的回调函数，将回调Connection::writecallback()

public:
    Channel(EventLoop* loop, int fd);
    ~Channel();

    int fd();                      //返回fd成员
    void useet();                  //采用边缘触发 
    void enablereading();          //让epoll_wait()监视fd_的读事件，注册读事件
    void disablereading();         //取消读事件
    void enablewriting();          //注册写事件
    void disablewriting();         //取消写事件
    void disableall();             //取消全部的事件 
    void remove();                 //从事件循环中删除channel
    void setinepoll();             //把inepoll_成员的值设置为true
    void setrevents(uint32_t ev);  //设置revents_成员的值为参数ev 
    bool inpoll();                 //返回inepoll_成员 
    uint32_t events();             //返回events_成员 
    uint32_t revents();            //返回revents_成员

    void handeevnt();              //事件处理函数，epoll_wait()返回的时候，执行它

    // void onmessage();                                //处理对端发送过来的消息
    
    void setreadcallback(std::function<void()> fn);  //设置fd_读事件的回调函数
    void setclosecallback(std::function<void()> fn); //设置关闭fd_的回调函数
    void seterrocallback(std::function<void()> fn);  //设置fd_发生了错误的回调函数
    void setwritecallback(std::function<void()> fn); //设置写事件的回调函数
};