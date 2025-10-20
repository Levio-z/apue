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
 * ROT13字符转换函数（与14.5.3.c相同）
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
 * 异步I/O版本的ROT13文件加密程序
 * 功能：使用异步I/O（AIO）实现高效的ROT13文件转换
 * 特点：同时处理多个I/O操作，提高I/O密集型任务的性能
 * 
 * 参数：
 *   infile  - 输入文件名
 *   outfile - 输出文件名
 */
int main(int argc, char *argv[]) {
    int ifd, ofd, i, j, n, err, numop;        // 文件描述符和各种计数器
    struct stat sbuf;                          // 文件状态信息
    const struct aiocb *aiolist[NBUF];         // 异步I/O操作列表
    off_t off = 0;                            // 文件偏移量

    // 检查命令行参数
    if (argc != 3) {
        err_quit("usage: rot13 infile outfile");
    }
    
    /* 打开输入文件和输出文件 */
    if ((ifd = open(argv[1], O_RDONLY)) < 0) {
        err_sys("can't open %s", argv[1]);
    }
    if ((ofd = open(argv[2], O_RDWR | O_CREAT | O_TRUNC, FILE_MODE)) < 0) {
        err_sys("can't open %s", argv[2]);
    }
    
    /* 获取输入文件信息（主要是文件大小） */
    if (fstat(ifd, &sbuf) < 0) {
        err_sys("fstat failed");
    }

    // 初始化异步I/O缓冲区
    for (i = 0; i < NBUF; i++) {
        bufs[i].op = UNUSED;                          // 标记为未使用
        bufs[i].aiocb.aio_buf = bufs[i].data;         // 设置数据缓冲区指针
        /**
         * 设置异步I/O完成通知方式：
         * - SIGEV_NONE: 异步I/O完成后不通知进程（需要主动查询）
         * - SIGEV_SIGNAL: 异步I/O完成后产生指定信号
         * - SIGEV_THREAD: 异步I/O完成后调用指定函数（在新线程中）
         */
        bufs[i].aiocb.aio_sigevent.sigev_notify = SIGEV_NONE;
        aiolist[i] = NULL;                            // 初始化操作列表
    }

    numop = 0;  // 当前活跃的异步操作数量
    for (;;) {  // 主循环：处理所有异步I/O操作
        /* 循环处理所有NBUF个缓冲区 */
        for (i = 0; i < NBUF; i++) {
            switch (bufs[i].op) {
                /* 若当前状态为UNUSED（缓冲区可用） */
                case UNUSED:
                    /* 如果还有数据需要读取 */
                    if (off < sbuf.st_size) {
                        /* 修改状态为读操作进行中 */
                        bufs[i].op = READ_PENDING;
                        /* 设置文件描述符和偏移量 */
                        bufs[i].aiocb.aio_fildes = ifd;
                        bufs[i].aiocb.aio_offset = off;
                        off += BSZ;  // 更新下一个读取位置
                        /* 判断是否为最后一组数据 */
                        if (off >= sbuf.st_size) {
                            bufs[i].last = 1;  // 标记为最后一个缓冲区
                        }
                        bufs[i].aiocb.aio_nbytes = BSZ;  // 设置读取字节数
                        
                        // 发起异步读操作
                        if (aio_read(&bufs[i].aiocb) < 0) {
                            err_sys("aio_read failed");
                        }
                        aiolist[i] = &bufs[i].aiocb;  // 添加到操作列表
                        numop++;  // 增加活跃操作计数
                    }
                    break;
                    
                case READ_PENDING:  // 读操作进行中
                    /* 检查异步读操作是否完成 */
                    if ((err = aio_error(&bufs[i].aiocb)) == EINPROGRESS) {
                        continue;  // 仍在进行中，继续处理其他缓冲区
                    }
                    /* 调用失败处理 */
                    if (err != 0) {
                        if (err == -1) {
                            err_sys("aio_error failed");
                        } else {
                            err_exit(err, "read failed");
                        }
                    }

                    /* 获取异步读操作的结果（实际读取的字节数） */
                    if ((n = aio_return(&bufs[i].aiocb)) < 0) {
                        err_sys("aio_return failed");
                    }
                    /* 检查读取是否完整（非最后一组应该读取完整的BSZ字节） */
                    if (n != BSZ && !bufs[i].last) {
                        err_quit("short read (%d/%d)", n, BSZ);
                    }
                    
                    /* 对读取的数据进行ROT13转换 */
                    for (j = 0; j < n; j++) {
                        bufs[i].data[j] = translate(bufs[i].data[j]);
                    }
                    
                    /* 设置异步写操作 */
                    bufs[i].op = WRITE_PENDING;
                    bufs[i].aiocb.aio_fildes = ofd;  // 切换到输出文件
                    bufs[i].aiocb.aio_nbytes = n;    // 设置写入字节数
                    
                    // 发起异步写操作
                    if (aio_write(&bufs[i].aiocb) < 0) {
                        err_sys("aio_write failed");
                    }
                    break;

                case WRITE_PENDING:  // 写操作进行中
                    /* 检查异步写操作是否完成（逻辑与读操作类似） */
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
                    
                    /* 获取异步写操作的结果 */
                    if ((n = aio_return(&bufs[i].aiocb)) < 0) {
                        err_sys("aio_return failed");
                    }
                    /* 检查写入是否完整 */
                    if (n != bufs[i].aiocb.aio_nbytes) {
                        err_quit("short write (%d/%d)", n, BSZ);
                    }
                    
                    // 写操作完成，重置缓冲区状态
                    aiolist[i] = NULL;
                    bufs[i].op = UNUSED;
                    numop--;  // 减少活跃操作计数
                    break;
            }
        }
        
        /* 检查是否所有操作都已完成 */
        if (numop == 0) {
            if (off >= sbuf.st_size) {
                break;  // 所有数据处理完成，退出循环
            }
        } else {
            /**
             * 如果还有未完成的异步事件，阻塞进程等待
             * aio_suspend会阻塞直到列表中的任一操作完成
             */
            if (aio_suspend(aiolist, NBUF, NULL) < 0) {
                err_sys("aio_suspend failed");
            }
        }
    }
    
    /* 确保所有数据都写入持久化存储 */
    bufs[0].aiocb.aio_fildes = ofd;
    if (aio_fsync(O_SYNC, &bufs[0].aiocb) < 0) {
        err_sys("aio_fsync failed");
    }
    exit(0);
}