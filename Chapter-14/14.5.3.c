#include <ctype.h>
#include <fcntl.h>
#include "apue.h"

#define BSZ 4096  // 缓冲区大小：4KB

unsigned char buf[BSZ];  // 读写缓冲区

/*
 * ROT13字符转换函数
 * 功能：对字母字符进行ROT13加密/解密（字母移动13位）
 * ROT13是一种简单的替换密码，字母移动13个位置
 * 
 * 参数：c - 要转换的字符
 * 返回值：转换后的字符
 */
unsigned char translate(unsigned char c) {
  if (isalpha(c)) {  // 只处理字母字符
    if (c >= 'n') {      // 小写字母n-z：向前移动13位
      c -= 13;
    } else if (c >= 'a') {  // 小写字母a-m：向后移动13位
      c += 13;
    } else if (c >= 'N') {  // 大写字母N-Z：向前移动13位
      c -= 13;
    } else {                // 大写字母A-M：向后移动13位
      c += 13;
    }
  }
  return (c);  // 非字母字符保持不变
}

/*
 * ROT13文件加密程序（使用传统I/O）
 * 功能：读取输入文件，对内容进行ROT13转换，写入输出文件
 * 使用场景：演示传统的read/write I/O操作
 * 
 * 参数：
 *   infile  - 输入文件名
 *   outfile - 输出文件名
 */
int main(int argc, char* argv[]) {
  int ifd, ofd, i, n, nw;  // 输入/输出文件描述符，循环变量，读取/写入字节数

  // 检查命令行参数
  if (argc != 3) {
    err_quit("usage: rot13 infile outfile");
  }
  
  // 以只读方式打开输入文件
  if ((ifd = open(argv[1], O_RDONLY)) < 0) {
    err_sys("can't open %s", argv[1]);
  }
  // 创建或截断输出文件（读写模式）
  if ((ofd = open(argv[2], O_RDWR | O_CREAT | O_TRUNC, FILE_MODE)) < 0) {
    err_sys("can't create %s", argv[2]);
  }

  // 循环读取输入文件，每次读取BSZ字节
  while ((n = read(ifd, buf, BSZ)) > 0) {
    // 对缓冲区中的每个字节进行ROT13转换
    for (i = 0; i < n; i++) {
      buf[i] = translate(buf[i]);
    }
    
    // 将转换后的数据写入输出文件
    if ((nw = write(ofd, buf, n)) != n) {
      if (nw < 0) {
        err_sys("write failed");  // 写入失败
      } else {
        err_quit("short write (%d/%d)", nw, n);  // 部分写入（不完整）
      }
    }
  }

  // 确保所有数据都写入磁盘（刷新缓冲区）
  fsync(ofd);
  exit(0);
}