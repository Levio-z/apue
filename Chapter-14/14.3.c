#include "apue.h"
#include <fcntl.h>

/*
 * 锁定文件指定字节的函数
 * 功能：在文件的指定偏移位置获取写锁
 * 
 * 参数：
 *   name   - 进程标识名称（用于输出）
 *   fd     - 文件描述符
 *   offset - 要锁定的字节偏移量
 */
static void lockabyte(const char *name, int fd, off_t offset) {
  // 在指定偏移位置获取写锁（阻塞等待）
  // writew_lock是apue库函数，使用F_SETLKW命令（阻塞式加锁）
  if (writew_lock(fd, offset, SEEK_SET, 1) < 0) {
    err_sys("%s: writew_lock error", name);  // 加锁失败，输出错误信息
  }
  printf("%s: got the lock, byte %lld\n", name, (long long) offset);
}

/*
 * 记录锁示例程序 - 演示死锁情况
 * 功能：创建父子进程，演示文件记录锁的死锁场景
 * 使用场景：展示当两个进程以不同顺序请求锁时可能发生的死锁
 */
int main(void) {
  int fd;      // 文件描述符
  pid_t pid;   // 进程ID

  // 创建临时文件用于锁测试
  if ((fd = creat("templock", FILE_MODE)) < 0) {
    err_sys("creat error");  // 文件创建失败
  }
  // 向文件写入两个字节 "ab"
  if (write(fd, "ab", 2) != 2) {
    err_sys("write error");  // 写入失败
  }

  // 初始化进程间同步机制
  TELL_WAIT();

  // 创建子进程
  if ((pid = fork()) < 0) {
    err_sys("fork error");  // 进程创建失败
  } else if (pid == 0) {    // 子进程
    // 子进程先锁定字节0
    lockabyte("child", fd, 0);
    // 通知父进程子进程已完成第一步
    TELL_PARENT(getppid());
    // 等待父进程完成
    WAIT_PARENT();
    // 子进程尝试锁定字节1（可能发生死锁）
    lockabyte("child", fd, 1);
  } else {                  // 父进程
    // 父进程先锁定字节1
    lockabyte("parent", fd, 1);
    // 通知子进程父进程已完成第一步
    TELL_CHILD(pid);
    // 等待子进程完成
    WAIT_CHILD();
    // 父进程尝试锁定字节0（可能发生死锁）
    lockabyte("parent", fd, 0);
  }
  exit(0);
}