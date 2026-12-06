#pragma once

#include <iostream>
#include <string>

class Timestamp
{
private:
    time_t secsinceepoch_;    //从1970年1月1日0点0分0秒到现在的秒数

public:
    Timestamp();                        //用当前时间初始化对象
    Timestamp(int64_t secsinceepoch);   //用一个整数表示的事件初始化对象    

    static Timestamp now();             //返回一个表示当前时间的Timestamp对象
    time_t toint() const;               //返回整数表示的时间 
    std::string tostring() const;       //返回字符串表示的时间

};