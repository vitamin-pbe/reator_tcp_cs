#include "Buffer.h"


Buffer::Buffer(uint16_t sep):sep_(sep)
{

}

Buffer::~Buffer()
{

}

void Buffer::append(const char *data, size_t size)     //把数据追加到buf_中
{
    buf_.append(data, size);
}

void Buffer::appendwithsep(const char *data, size_t size)//把数据追加到buf_中并附加报文头部
{   
    if(sep_ == 0)    //无分隔符，固定长度
    {
        buf_.append(data, size);
        return;
    }
    else if(sep_ == 1)
    {
    buf_.append((char*)&size, 4);
    buf_.append(data, size);
    }
}

void Buffer::erase(size_t pos, size_t nn)
{
    buf_.erase(pos, nn);
}

size_t Buffer::size()                                  //返回buf_的大小
{
    return buf_.size();
}

const char *Buffer::data()                             //返回buf_的首地址
{
    return buf_.data();
}

void Buffer::clear()                                   //清空buf_
{
    buf_.clear();
}

bool Buffer::pickmessage(std::string &ss)
{
    if(buf_.size() == 0)
    {
        return false;
    }
    if(sep_ == 0)
    {
        ss = buf_;
        buf_.clear();
    }
    else if(sep_ == 1)
    {
        int len;
        memcpy(&len, buf_.data(), 4);
        if(buf_.size() < len + 4) return false;

        ss = buf_.substr(4, len);  //从iputbuffer中获取一个报文
        buf_.erase(0, len + 4);
    }

    return true;

}