#include <aio.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include "apue.h"

#define BSZ 4096    // 缓冲区大小：4KB
#define NBUF 8      // 异步I/O缓冲区数量

// 异步I/O操作状态枚举
enum rwop { 
    UNUSED = 0,        // 缓冲区未使用
    READ_PENDING = 1,  // 读操作进行中
    WRITE_PENDING = 2  // 写操作进行中
};

// 异步I/O缓冲区结构
struct buf {
    enum rwop op;           // 当前操作状态
    int last;               // 是否为最后一个缓冲区
    struct aiocb aiocb;     // 异步I/O控制块
    unsigned char data[BSZ]; // 数据缓冲区
};

struct buf bufs[NBUF];  // 异步I/O缓冲区数组

/*
 * ROT13字符转换函数
 * 功能：对字母字符进行ROT13加密/解密
 */
unsigned char translate(unsigned char c) {
    if (isalpha(c)) {
        if (c >= 'n') {
            c -= 13;
        } else if (c >= 'a') {
            c += 13;
        } else if (c >= 'N') {
            c -= 13;
        } else {
            c += 13;
        }
    }
    return (c);
}

/*
 * 习题14.8：标准输入输出的异步I/O版本
 * 功能：使用异步I/O处理标准输入和标准输出
 * 特点：从标准输入读取数据，进行ROT13转换，写入标准输出
 * 与14.5.3.2.c的区别：使用标准输入输出而非文件
 */
int main(int argc, char *argv[]) {
    int ifd, ofd, i, j, n, err, numop;        // 文件描述符和各种计数器
    struct stat sbuf;                          // 文件状态信息（用于标准输入）
    const struct aiocb *aiolist[NBUF];         // 异步I/O操作列表
    off_t off = 0;                            // 偏移量

    // 使用标准输入和标准输出
    ifd = STDIN_FILENO;   // 输入文件描述符（标准输入）
    ofd = STDOUT_FILENO;  // 输出文件描述符（标准输出）

    /* 获取标准输入的状态信息（主要是文件大小） */
    if (fstat(ifd, &sbuf) < 0) {
        err_sys("fstat failed");
    }

    // 初始化异步I/O缓冲区（与14.5.3.2.c相同）
    for (i = 0; i < NBUF; i++) {
        bufs[i].op = UNUSED;
        bufs[i].aiocb.aio_buf = bufs[i].data;
        bufs[i].aiocb.aio_sigevent.sigev_notify = SIGEV_NONE;
        aiolist[i] = NULL;
    }

    numop = 0;
    for (;;) {
        // 主循环逻辑与14.5.3.2.c相同
        for (i = 0; i < NBUF; i++) {
            switch (bufs[i].op) {
                case UNUSED:
                    bufs[i].op = READ_PENDING;
                    bufs[i].aiocb.aio_fildes = ifd;
                    bufs[i].aiocb.aio_offset = off;
                    off += BSZ;
                    bufs[i].aiocb.aio_nbytes = BSZ;
                    if (aio_read(&bufs[i].aiocb) < 0) {
                        err_sys("aio_read failed");
                    }
                    aiolist[i] = &bufs[i].aiocb;
                    numop++;
                    break;
                    
                case READ_PENDING:
                    if ((err = aio_error(&bufs[i].aiocb)) == EINPROGRESS) {
                        continue;
                    }
                    if (err != 0) {
                        if (err == -1) {
                            err_sys("aio_error failed");
                        } else {
                            err_exit(err, "read failed");
                        }
                    }
                    if ((n = aio_return(&bufs[i].aiocb)) < 0) {
                        err_sys("aio_return failed");
                    }
                    for (j = 0; j < n; j++) {
                        bufs[i].data[j] = translate(bufs[i].data[j]);
                    }
                    bufs[i].op = WRITE_PENDING;
                    bufs[i].aiocb.aio_fildes = ofd;
                    bufs[i].aiocb.aio_nbytes = n;
                    if (aio_write(&bufs[i].aiocb) < 0) {
                        err_sys("aio_write failed");
                    }
                    break;

                case WRITE_PENDING:
                    if ((err = aio_error(&bufs[i].aiocb)) == EINPROGRESS) {
                        continue;
                    }
                    if (err != 0) {
                        if (err == -1) {
                            err_sys("aio_error failed");
                        } else {
                            err_exit(err, "write failed");
                        }
                    }
                    if ((n = aio_return(&bufs[i].aiocb)) < 0) {
                        err_sys("aio_return failed");
                    }
                    if (n != bufs[i].aiocb.aio_nbytes) {
                        err_quit("short write (%d/%d)", n, BSZ);
                    }
                    aiolist[i] = NULL;
                    bufs[i].op = UNUSED;
                    numop--;
                    break;
            }
        }
        if (numop == 0) {
            if (off >= sbuf.st_size) {
                break;
            }
        } else {
            if (aio_suspend(aiolist, NBUF, NULL) < 0) {
                err_sys("aio_suspend failed");
            }
        }
    }
    
    // 确保所有数据都写入标准输出
    bufs[0].aiocb.aio_fildes = ofd;
    if (aio_fsync(O_SYNC, &bufs[0].aiocb) < 0) {
        err_sys("aio_fsync failed");
    }
    exit(0);
}