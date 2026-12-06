#include <time.h>
#include "Timestamp.h"

Timestamp::Timestamp()
{
    secsinceepoch_ = time(0);  //用当前时间初始化对象
}

Timestamp::Timestamp(int64_t secsinceepoch)
{

}

Timestamp Timestamp::now()
{
    return Timestamp();
}

time_t Timestamp::toint() const
{
    return secsinceepoch_;
}

std::string Timestamp::tostring() const
{
    char buf[128];
    tm *tm_time = localtime(&secsinceepoch_);  //把整数表示的时间转换为tm结构体表示的时间
    snprintf(buf, sizeof(buf), "%4d-%02d-%02d %02d:%02d:%02d", 
            tm_time->tm_year + 1900, 
            tm_time->tm_mon + 1, 
            tm_time->tm_mday, 
            tm_time->tm_hour, 
            tm_time->tm_min, 
            tm_time->tm_sec);   //把tm结构体表示的时间转换为字符串表示的时间
    return buf;
}