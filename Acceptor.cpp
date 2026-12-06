#include "Acceptor.h"

Acceptor::Acceptor(EventLoop* loop, const std::string &ip, const uint16_t port)
                    :loop_(loop), servsock_(createnoblocking()), acceptchannel_(loop_, servsock_.fd())
{
    // servsock_ = new Socket(createnoblocking());
    InetAddress servaddr(ip, port);     //服务端地址和协议
    servsock_.setreuseaddr(true);
    servsock_.settcpnodelay(true);
    servsock_.setreuseport(true);
    servsock_.setkeepalive(true);
    servsock_.bind(servaddr);
    servsock_.listen();

    // acceptchannel_ = new Channel(loop_, servsock_.fd());
    acceptchannel_.setreadcallback(std::bind(&Acceptor::newconnetction, this));
    acceptchannel_.enablereading();     //让epoll_wait()监视servchannel的读事件
}

Acceptor::~Acceptor()
{
    // delete servsock_;
    // delete acceptchannel_;
}

#include "Connection.h"
void Acceptor::newconnetction()
{
    InetAddress clientaddr;
    std::unique_ptr<Socket> clientsock(new Socket(servsock_.accept(clientaddr)));
    clientsock->setipport(clientaddr.ip(), clientaddr.port());

    /* // 为新客户端连接准备读事件，并添加到epoll中。
    Channel *clientchannel = new Channel(loop_, clientsock->fd());
    clientchannel->setreadcallback(std::bind(&Channel::onmessage, clientchannel));
    clientchannel->useet();
    clientchannel->enablereading(); */
    //Connection *conn = new Connection(loop_, clientsock); //new出来对象未释放
    newconnectioncb_(std::move(clientsock));
}

void Acceptor::setnewconnectioncb(std::function<void(std::unique_ptr<Socket>)> fn)  //设置处理新客户端请求的回调函数
{
    newconnectioncb_ = fn;
}

