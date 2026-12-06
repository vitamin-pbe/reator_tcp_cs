#include "EchoServer.h"

EchoServer::EchoServer(const std::string &ip, const uint16_t port, int subthreadnum, int workthreadnum)
:tcpserver_(ip, port, subthreadnum), threadpool_(workthreadnum, "WORKS")
{
// 以下代码不是必须的，业务关心什么事件，就指定相应的回调函数。
    tcpserver_.setnewconnectioncb(std::bind(&EchoServer::HandleNewConnection, this, std::placeholders::_1));
    tcpserver_.setcloseconnectioncb(std::bind(&EchoServer::HandleClose, this, std::placeholders::_1));
    tcpserver_.seterrorconnectioncb(std::bind(&EchoServer::HandleError, this, std::placeholders::_1));
    tcpserver_.setonmessagecb(std::bind(&EchoServer::HandleMessage, this, std::placeholders::_1, std::placeholders::_2));
    tcpserver_.setsendcompletecb(std::bind(&EchoServer::HandleSendComplete, this, std::placeholders::_1));
    // tcpserver_.settimeoutcb(std::bind(&EchoServer::HandleTimeOut, this, std::placeholders::_1));
}
EchoServer::~EchoServer()
{

}

void EchoServer::Start()   //启动服务器
{
    tcpserver_.start();
}

void EchoServer::Stop()    //停止服务器
{
    threadpool_.stop();
    printf("工作线程已停止.\n");

    tcpserver_.stop();
}

void EchoServer::HandleNewConnection(spConnection conn)  //处理新客户端连接请求
{
    // std::cout << "New Connection Come in" << std::endl;
    printf("%s new connection(fd=%d,ip=%s,port=%d) ok.\n", Timestamp::now().tostring().c_str(), conn->fd(), conn->ip().c_str(), conn->port());
    //根据需求增加代码
}

void EchoServer::HandleClose(spConnection conn)   //关闭客户端连接，在ConnConnection类中回调此函数
{
    // std::cout << "EchoServer conn closed" << std::endl;
    printf("%s connection closed(fd=%d,ip=%s,port=%d).\n", Timestamp::now().tostring().c_str(), conn->fd(), conn->ip().c_str(), conn->port());
    //根据需求增加代码
}

void EchoServer::HandleError(spConnection conn)    //客户端的链接错误，在Connection类中回调此函数  
{
    // std::cout << "EchoServer conn erro" << std::endl;
    //根据需求增加代码 
}

void EchoServer::HandleMessage(spConnection  conn, std::string& message)     //处理客户端的请求报文，在Connection类中回调此函数
{
    if(threadpool_.size() == 0)
    {
        //如果没有工作线程，表示在IO线程中计算
        OnMessage(conn, message);
    }
    threadpool_.addtask(std::bind(&EchoServer::OnMessage, this, conn, message));
}

void EchoServer::OnMessage(spConnection conn, std::string &message)  //处理客户端的请求报文,用于添加给线程池
{

    // printf("%s message(eventfd=%d):%s\n", Timestamp::now().tostring().c_str(), conn->fd(), message.c_str());

    message = "replay:" + message;  //回显业务
    
    conn->send(message.data(), message.size());
}

void EchoServer::HandleSendComplete(spConnection conn)      //数据发送完成后，在Connection类中回调此函数
{
    // std::cout << "Message send complete" << std::endl;
    //根据需求增加代码
}

/* void EchoServer::HandleTimeOut(EventLoop *loop)       //epoll_wait()超时，在EventLoop类中回调此函数
{
    std::cout << "EchServer timeout" << std::endl;
    //根据需求增加代码
} */
