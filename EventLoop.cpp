#include "EventLoop.h"

int createtimefd(int sec = 30)
{
    int tfd = timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC);  //创建timefd
    struct itimerspec timeout;
    memset(&timeout, 0, sizeof(timeout));
    timeout.it_value.tv_sec = sec;    //设置定时器的初始到期时间为5秒
    timeout.it_value.tv_nsec = 0;
    timerfd_settime(tfd, 0, &timeout, 0);   //启动定时器
    return tfd;
}

EventLoop::EventLoop(bool mainloop, int timetvl, int timeout):ep_(new Epoll), mainloop_(mainloop), 
           timetvl_(timetvl), timeout_(timeout),stop_(false),
           wakeupfd_(eventfd(0, EFD_NONBLOCK)), wakeupchannel_(new Channel(this, wakeupfd_)), 
           timerfd_(createtimefd(timeout_)), timerchannel_(new Channel(this, timerfd_))
{
    wakeupchannel_->setreadcallback(std::bind(&EventLoop::handlewakeup, this)); 
    wakeupchannel_->enablereading();

    timerchannel_->setreadcallback(std::bind(&EventLoop::handletimer, this));
    timerchannel_->enablereading();
}

EventLoop::~EventLoop()
{
    // delete ep_;
}


void EventLoop::run()
{   
    threadid_ = syscall(SYS_gettid);    //获取事件循环所在的线程ID
    
    while (stop_ == false)        // 事件循环。
    {
        std::vector<Channel *> channels = ep_->loop(10 * 1000); //等待监视的fd有事件发生

        //如果channels为空，表示超时，回调TcpServer::epolltimeout()
        if(channels.size() == 0)
        {
            epolltimeoutcallback_(this);
        }
        else
        {
            for(auto &ch:channels)
            {
                ch->handeevnt();      
            }
        }  
    }
}

void EventLoop::stop()
{
    stop_ = true;
    wakeup();   //唤醒事件循环所在的线程，让它退出事件循环
}

// 把channel添加/更新到红黑树上，channel中有fd，也有需要监视的事件。
void EventLoop::updatechannel(Channel *ch)                        
{
    ep_->updatechannel(ch);
}

void EventLoop::removechannel(Channel* ch)
{
    ep_->removechannel(ch);
}

void EventLoop::setepolltimeoutcallback(std::function<void(EventLoop*)> fn)   //设置epoll_wait()超时的回调函数
{
    epolltimeoutcallback_ = fn;
}

bool EventLoop::isinloopthread()    //判断当前线程是否是事件循环所在的线程
{
    return threadid_ == syscall(SYS_gettid);
}

void EventLoop::queueinloop(std::function<void()> fn)
{
    {   // 锁作用域的开始。 ///////////////////////////////////
        std::lock_guard<std::mutex> gd(mutex_);     //给任务队列加锁
        taskqueue_.push(fn);                        //把任务入队
    }   // 锁作用域的结束。 ///////////////////////////////////
    wakeup();   //唤醒事件循环所在的线程
}

void EventLoop::wakeup()    //唤醒事件循环所在的线程，让它执行任务队列中的任务
{
    uint64_t val = 1;
    ssize_t n = write(wakeupfd_, &val, sizeof(val));   //向wakeupfd_中写入一个字节，唤醒事件循环所在的线程
    if (n != sizeof(val))
    {
        printf("EventLoop::wakeup() error.\n");
    }
}

void EventLoop::handlewakeup()
{
    uint64_t val;
    read(wakeupfd_, &val, sizeof(val)); //从wakeupfd_中读取出数据，如果不读会导致读事件一直触发

    std::function<void()> fn;

    std::lock_guard<std::mutex> gd(mutex_);     //给任务队列加锁

    while (!taskqueue_.empty())                //把任务队列中的任务出队并执行
    {
        fn = std::move(taskqueue_.front());
        taskqueue_.pop();
        fn();
    }
}

void EventLoop::handletimer()
{
    struct itimerspec timeout;
    memset(&timeout, 0, sizeof(timeout));
    timeout.it_value.tv_sec = timetvl_;    //设置定时器的初始到期时间为5秒
    timeout.it_value.tv_nsec = 0;
    timerfd_settime(timerfd_, 0, &timeout, 0);   //启动定时器

    if(mainloop_)
    {

    }
    else
    {   
        time_t now = time(0);
        for(auto aa:conns_)
        {
            if(aa.second->timeout(now, timeout_))
            {   
                {
                std::lock_guard<std::mutex> gd(mmutex_);     //给conns_加锁
                conns_.erase(aa.first);   //从EventLoop的连接容器中删除超时的连接
                }
                timercallback_(aa.first); //回调TcpServer::removeconn()，从TcpServer的连接容器中删除超时的连接
            }
        }
    }
}

void EventLoop::newconnection(spConnection conn)    //把新连接添加到事件循环的连接容器中
{
    std::lock_guard<std::mutex> gd(mmutex_);     //给conns_加锁
    conns_[conn->fd()] = conn;
}

void EventLoop::settimercallback(std::function<void(int)> fn)
{
    timercallback_ = fn;
}