#include "apue.h"
#include <fcntl.h>

/*
 * 习题14.7：管道容量测试程序
 * 功能：测试管道的容量（能够容纳的最大字节数）
 * 原理：通过不断向管道写入数据直到阻塞，来测量管道的容量
 * 使用场景：了解管道缓冲区的实际大小限制
 */
int main() {
    int i, n;        // 循环变量和计数器
    int fd[2];        // 管道文件描述符数组

    // 创建管道
    if (pipe(fd) < 0) {
        err_sys("pipe error");  // 管道创建失败
    }
    
    // 设置管道写端为非阻塞模式
    // 这样当管道满时，write操作会立即返回而不是阻塞
    set_fl(fd[1], O_NONBLOCK);

    // 不断向管道写入数据，直到管道满（write返回错误）
    for (n = 0; ; n++) {
        // 尝试写入一个字节
        if ((i = write(fd[1], "a", 1)) != 1) {
            printf("write ret %d, ", i);  // 输出最后一次write的返回值
            break;  // 管道已满，退出循环
        }
    }
    
    // 输出管道的容量（成功写入的字节数）
    printf("pipe capacity = %d\n", n);
    exit(0);
}