#include "Connection.h"

Connection::Connection(EventLoop* loop, std::unique_ptr<Socket> clientsock)
            :loop_(loop), clientsock_(std::move(clientsock)), disconnect_(false), clientchannel_(new Channel(loop_, clientsock_->fd()))
{
    //为新客户端连接准备读事件，并添加到epoll中。
    // clientchannel_ = new Channel(loop_, clientsock_->fd());
    clientchannel_->setreadcallback(std::bind(&Connection::onmessage, this));
    clientchannel_->setclosecallback(std::bind(&Connection::closecallback, this));
    clientchannel_->seterrocallback(std::bind(&Connection::errocallback, this));
    clientchannel_->setwritecallback(std::bind(&Connection::writcallback, this));
    clientchannel_->useet();
    clientchannel_->enablereading();
}

Connection::~Connection()
{
    // delete clientchannel_;
    // delete clientsock_;
    // printf("conn已析构");
}

int Connection::fd() const                         //返回fd_成员
{
    return clientsock_->fd();
}

std::string Connection::ip() const                 //返回ip_成员
{
    return clientsock_->ip();
}

uint16_t Connection::port() const                  //返回port_成员
{
    return clientsock_->port();
}

void Connection::closecallback()                   //TCP连接关闭(断开)的回调函数，供Channel回调
{
    disconnect_ = true;
    clientchannel_->remove();
    closecallback_(shared_from_this());
}

void Connection::errocallback()                    //TCP链接错误的回调函数，供Channel回调
{
    disconnect_ = true;
    clientchannel_->remove();
    errocallback_(shared_from_this());
}


void Connection::setclosecallback(std::function<void(spConnection)>  fn)
{
    closecallback_ = fn;
}

void Connection::seterrocallback(std::function<void(spConnection)>  fn)
{
    errocallback_ = fn;
}

void Connection::setonmessagecallback(std::function<void(spConnection, std::string&)> fn)
{
    onmessagecallback_ = fn;
}

void Connection::setsendcompletecallback(std::function<void(spConnection)> fn)                       //设置发送数据完毕后的回调函数，将回调TcpServer::sendcomplete()
{
    sendcompletecallback_ = fn;
}

void Connection::onmessage()
{
    char buffer[1024];
    while (true) //使用非阻塞IO，一次读取buffer大小数据，直到全部
    {
        bzero(&buffer, sizeof(buffer));
        ssize_t nread = read(fd(), buffer, sizeof(buffer));
        if (nread > 0)  //成功读取到了数据
        {
            //把接收到的报文原封不动返回
            // printf("recv(eventfd = %d):%s\n", fd(), buffer);
            // send(fd(), buffer, strlen(buffer), 0);
            inputbuffer_.append(buffer, nread);   //把读取到的数据追加到接收缓冲区中
        }
        else if (nread == -1 && errno == EINTR) //读取数据的时候被信号中断，继续读取（非必须代码但这样是标准的
        {
            continue;
        }
         else if (nread == -1 && ((errno == EAGAIN) || (errno == EWOULDBLOCK))) //全部数据已读取完毕
        {
            std::string message; 
            while(true)
            {   
                if(inputbuffer_.pickmessage(message) == false)  //从接收缓冲区中提取一个完整的报文，存放在message中，并从接收缓冲区中删除这个报文；如果没有完整的报文，返回false
                {
                    break;
                }
                // printf("message(eventfd=%d):%s\n", fd(), message.c_str());
                lasttime_ = Timestamp();   //更新时间戳为当前时间
                
                onmessagecallback_(shared_from_this(), message);
            }
            break;
        }
        else if (nread == 0) //客户端连接已断开
        {   
            closecallback();
            break;
            } 
    }
}

void Connection::send(const char *data, size_t size)
{   
    if(disconnect_ == true)
    {
        printf("客户端连接已断开,send()直接返回\n");
        return;
    }

    if(loop_->isinloopthread() == true)
    {
        //如果当前线程是IO线程，直接调用sendinloop()函数发送数据
        // printf("send()在事件循环的线程中\n");
        sendinloop(data, size);
    }
    else
    {
        //如果当前线程不是IO线程，把发送数据的任务添加到IO线程的事件循环中，让IO线程调用sendinloop()函数发送数据
        // printf("send()不在事件循环的线程中\n");
        loop_->queueinloop(std::bind(&Connection::sendinloop, this, data, size));
    }
}

void Connection::sendinloop(const char *data, size_t size)
{
    outputbuffer_.appendwithsep(data, size);   //把待发送的数据追加到发送缓冲区中
    clientchannel_->enablewriting();            //注册写事件
}

void Connection::writcallback()             //处理写事件的回调函数，供Channel回调
{
    int writen = ::send(fd(), outputbuffer_.data(), outputbuffer_.size(), 0);   //尝试把outpputbuffer_中的数据全部发送出去
    if(writen > 0)
    {
        outputbuffer_.erase(0, writen);     //从outputbuffer_中删除已成功发送的字节数
    }

    if(outputbuffer_.size() == 0)           //如果缓冲区无数据说明已经完成，不再关注写事件
    {
        clientchannel_->disablewriting();
        sendcompletecallback_(shared_from_this());
    }
}

bool Connection::timeout(time_t now, int val)    //判断是否超时，若当前时间与上次接收报文的时间戳的差值大于30秒，则返回true，否则返回false
{
    return now - lasttime_.toint() > val;
}