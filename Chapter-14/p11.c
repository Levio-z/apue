#include "apue.h"
#include <fcntl.h>
#include <sys/mman.h>

#define COPYINCR (1024*1024*1024)  // 每次复制的最大块大小：1GB

/*
 * 习题14.11：有问题的内存映射文件复制程序
 * 功能：与14.8.c类似，但包含一个严重错误
 * 问题：在循环中过早关闭文件描述符，导致后续mmap操作失败
 * 使用场景：演示内存映射操作中的常见错误
 */
int main(int argc, char *argv[]) {
    int fdin, fdout;        // 输入/输出文件描述符
    void *src, *dst;        // 内存映射指针
    size_t copysz;          // 当前复制块的大小
    struct stat sbuf;       // 文件状态信息
    off_t fsz = 0;          // 已复制的文件偏移量

    // 检查命令行参数
    if (argc != 3) {
        err_quit("usage: %s <fromfile> <tofile>", argv[0]);
    }

    // 以只读方式打开源文件
    if ((fdin = open(argv[1], O_RDONLY)) < 0) {
        err_sys("can't open %s for reading", argv[1]);
    }
    // 创建或截断目标文件（读写模式）
    if ((fdout = open(argv[2], O_RDWR | O_CREAT | O_TRUNC, FILE_MODE)) < 0) {
        err_sys("can't open %s for writing", argv[2]);
    }

    // 获取源文件的状态信息（主要是文件大小）
    if (fstat(fdin, &sbuf) < 0) {
        err_sys("stat error");
    }

    // 设置目标文件大小与源文件相同
    if (ftruncate(fdout, sbuf.st_size) < 0) {
        err_sys("ftruncate error");
    }

    // 分块复制文件内容
    while (fsz < sbuf.st_size) {
        // 计算当前块的大小（最大为COPYINCR）
        if ((sbuf.st_size - fsz) > COPYINCR) {
            copysz = COPYINCR;      // 剩余数据大于1GB，复制1GB
        } else {
            copysz = sbuf.st_size - fsz;  // 复制剩余的所有数据
        }

        // 将源文件的当前块映射到内存（只读，共享映射）
        if ((src = mmap(0, copysz, PROT_READ, MAP_SHARED, fdin, fsz)) == MAP_FAILED) {
            err_sys("mmap error for input");
        }
        // 将目标文件的当前块映射到内存（读写，共享映射）
        if ((dst = mmap(0, copysz, PROT_READ | PROT_WRITE, MAP_SHARED, fdout, fsz)) == MAP_FAILED) {
            err_sys("mmap error for output");
        }

        // 严重错误：在循环中过早关闭文件描述符
        // 问题：第一次循环后，fdin和fdout已经被关闭，后续循环的mmap操作会失败
        // 因为mmap需要有效的文件描述符来建立内存映射
        close(fdin);
        close(fdout);

        // 在内存中复制数据
        memcpy(dst, src, copysz);
        
        // 解除内存映射
        munmap(src, copysz);
        munmap(dst, copysz);
        
        // 更新已复制的偏移量
        fsz += copysz;
    }
    exit(0);
}