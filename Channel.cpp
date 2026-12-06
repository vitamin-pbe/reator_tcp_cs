#include "Channel.h"

/*
class Channel
{
private:
    int fd_ = -1;           //Channel拥有的fd，Channel和fd试试一对一关系
    Epoll *ep = nullptr;    //Channel对应的红黑树，Channel与Epoll是多对一的关系，一个Channel只对应一个Epoll
    bool inepoll_ = false;  //Channel是否已添加大奥epoll树上，如果未添加，调用epoll_ctl()的时候用EPOLL_CTL_ADD,否则用EPOLL_CTL_MOD
    uint32_t events = 0;    //fd_需要监视的事件，listenfd和clientfd需要监视EPOLLIN，clientfd还可能需要监视EPOLLOUT
    uint32_t revents_ = 0;  //fd_已发生的事件

public:
    Channel(Epoll* ep, int fd);
    ~Channel();

    int fd();                      //返回fd成员
    void useet();                  //采用边缘触发 
    void enablereading();          //让epoll_wait()监视fd_的读事件
    void setinepoll();             //把inepoll_成员的值设置为true
    void setrevents(uint32_t ev);  //设置revents_成员的值为参数ev 
    bool inpoll();                 //返回inepoll_成员 
    uint32_t events();             //返回events_成员 
    uint32_t revents();            //返回revents_成员

};
*/

Channel::Channel(EventLoop* loop, int fd):loop_(loop), fd_(fd)
{

}

Channel::~Channel()
{
    //在析构函数中，不要销毁ep_，也不能关闭fd_，因为这两个东西不属于Channel类，Channel类只是需要它们，使用它们
}

int Channel::fd()                       //返回fd成员
{
    return fd_;
}

void Channel::useet()                   //采用边缘触发 
{
    events_ = events_ | EPOLLET;
}

void Channel::enablereading()           //让epoll_wait()监视fd_的读事件
{
    events_ = events_ | EPOLLIN;
    loop_->updatechannel(this);
}

void Channel::disablereading()         //取消读事件
{
    events_ &= ~EPOLLIN;
    loop_->updatechannel(this);
}   

void Channel::enablewriting()          //注册写事件
{
    events_ |= EPOLLOUT;
    loop_->updatechannel(this);
}  

void Channel::disablewriting()          //取消写事件
{
    events_ &= ~EPOLLOUT;   
    loop_->updatechannel(this); 
}

void Channel::disableall()
{
    events_ = 0;   
    loop_->updatechannel(this);
}

void Channel::remove()
{
    disableall();
    loop_->removechannel(this);     //从红黑树上删除fd
}

void Channel::setinepoll()             //把inepoll_成员的值设置为true
{
    inepoll_ = true;
}

void Channel::setrevents(uint32_t ev)   //设置revents_成员的值为参数ev 
{
    revents_ = ev;
}

bool Channel::inpoll()                  //返回inepoll_成员 
{
    return inepoll_;
}

uint32_t Channel::events()                       //返回events_成员 
{
    return events_;
}

uint32_t Channel::revents()                      //返回revents_成员
{
    return revents_;
}

//事件处理函数，epoll_wait()返回的时候，执行它
void Channel::handeevnt()
{
    if (revents_ & EPOLLRDHUP)  //对方已关闭，有些系统检测不到，可以使用EPOLLIN，recv()返回0。
    {   
        // remove();
        closecallback_();
    }
    else if (revents_ & (EPOLLIN | EPOLLPRI)) //接收缓冲区由数据可读
    {                 //普通数据   带外数据（一般没有，此处为更标准的写法而带上）
        readcallback_();
    }
    else if (revents_ & EPOLLOUT)   //有数据需要写
    {
        writecallback_();   //回调Connection::writecall()
    }
    else
    {
        // remove();
        errocallback_();
    }
}

/* void Channel::onmessage()
{
    char buffer[1024];
    while (true) //使用非阻塞IO，一次读取buffer大小数据，直到全部
    {
        bzero(&buffer, sizeof(buffer));
        ssize_t nread = read(fd_, buffer, sizeof(buffer));
        if (nread > 0)  //成功读取到了数据
        {
            //把接收到的报文原封不动返回
            printf("recv(eventfd = %d):%s\n", fd_, buffer);
            send(fd_, buffer, strlen(buffer), 0);   
        }
        else if (nread == -1 && errno == EINTR) //读取数据的时候被信号中断，继续读取（非必须代码但这样是标准的
        {
            continue;
        }
         else if (nread == -1 && ((errno == EAGAIN) || (errno == EWOULDBLOCK))) //全部数据已读取完毕
        {
            break;
        }
        else if (nread == 0) //客户端连接已断开
        {
            // printf("client(eventfd = %d)disconnected.\n",fd_);
            // close(fd_);
            closecallback_();
            break;
            } 
    }
} */

void Channel::setreadcallback(std::function<void()> fn)
{
    readcallback_ = fn;
}

void Channel::setclosecallback(std::function<void()> fn)
{
    closecallback_ = fn;
}

void Channel::seterrocallback(std::function<void()> fn)
{
    errocallback_ = fn;
}

void Channel::setwritecallback(std::function<void()> fn) //设置写事件的回调函数
{
    writecallback_ = fn;
}