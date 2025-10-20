#include <poll.h>
#include <sys/select.h>
#include "apue.h"

/*
 * 使用select实现的微秒级睡眠函数
 * 功能：使进程睡眠指定的微秒数
 * 原理：利用select的超时机制实现精确的微秒级延迟
 * 
 * 参数：nusecs - 要睡眠的微秒数
 */
void sleep_us(unsigned int nusecs) {
    struct timeval tval;  // 时间结构体

    // 将微秒转换为秒和微秒
    tval.tv_sec = nusecs / 1000000;    // 秒部分
    tval.tv_usec = nusecs % 1000000;   // 微秒部分
    
    // 使用select实现睡眠（不监视任何文件描述符，只使用超时）
    select(0, NULL, NULL, NULL, &tval);
}

/*
 * 使用poll实现的微秒级睡眠函数
 * 功能：使进程睡眠指定的微秒数
 * 原理：利用poll的超时机制实现精确的毫秒级延迟（精度较低）
 * 
 * 参数：nusecs - 要睡眠的微秒数
 */
void sleep_us_poll(unsigned int nusecs) {
    struct pollfd dummy;  // 空的pollfd结构（不监视任何文件）
    int timeout;          // 超时时间（毫秒）

    // 将微秒转换为毫秒（poll的精度是毫秒级）
    if ((timeout = nusecs / 1000) <= 0) {
        timeout = 1;  // 最小超时时间为1毫秒
    }
    
    // 使用poll实现睡眠（不监视任何文件描述符，只使用超时）
    poll(&dummy, 0, timeout);
}