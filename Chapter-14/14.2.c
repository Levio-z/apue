#include "apue.h"
#include <errno.h>
#include <fcntl.h>

char buf[5000];  // 缓冲区，用于存储从标准输入读取的数据

/*
 * 非阻塞I/O示例程序
 * 功能：演示非阻塞I/O操作，从标准输入读取数据并写入标准输出
 * 使用场景：展示当标准输出无法立即接受数据时的非阻塞写入行为
 */
int main(void) {
  int ntowrite, nwrite;  // ntowrite: 剩余要写入的字节数, nwrite: 单次写入的字节数
  char *ptr;             // 指向当前写入位置的指针

  // 从标准输入读取数据到缓冲区
  ntowrite = read(STDIN_FILENO, buf, sizeof(buf));
  fprintf(stderr, "read %d bytes\n", ntowrite);  // 输出读取的字节数

  // 设置标准输出为非阻塞模式
  // O_NONBLOCK标志使得write操作在无法立即完成时不会阻塞
  set_fl(STDOUT_FILENO, O_NONBLOCK);

  ptr = buf;  // 指针指向缓冲区起始位置
  while (ntowrite > 0) {  // 循环直到所有数据写入完成
    errno = 0;  // 重置错误号
    // 尝试向标准输出写入数据
    nwrite = write(STDOUT_FILENO, ptr, ntowrite);
    fprintf(stderr, "nwrite = %d, errno = %d\n", nwrite, errno);

    if (nwrite > 0) {  // 如果成功写入了一些数据
      ptr += nwrite;    // 移动指针到下一个写入位置
      ntowrite -= nwrite;  // 减少剩余要写入的字节数
    }
    // 如果nwrite <= 0且errno != EAGAIN，说明发生了真正的错误
    // 但在非阻塞模式下，EAGAIN是正常情况，表示需要重试
  }
  
  // 恢复标准输出的阻塞模式
  clr_fl(STDOUT_FILENO, O_NONBLOCK);
  exit(0);
}