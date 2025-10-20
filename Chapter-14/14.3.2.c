#include <errno.h>
#include <fcntl.h>
#include <sys/wait.h>
#include "apue.h"

/*
 * 强制性锁测试程序
 * 功能：测试系统是否支持强制性锁（mandatory locking）
 * 强制性锁：即使进程没有请求锁，如果文件设置了强制性锁属性，系统也会阻止违反锁规则的访问
 * 
 * 参数：filename - 要测试的文件名
 */
int main(int argc, char* argv[]) {
  int fd;                    // 文件描述符
  pid_t pid;                 // 进程ID
  char buf[5];               // 读取缓冲区
  struct stat statbuf;       // 文件状态结构

  // 检查命令行参数
  if (argc != 2) {
    fprintf(stderr, "usage: %s filename\n", argv[0]);
    exit(1);
  }
  
  // 打开或创建测试文件（读写模式，如果存在则截断）
  if ((fd = open(argv[1], O_RDWR | O_CREAT | O_TRUNC, FILE_MODE)) < 0) {
    err_sys("open error");
  }
  // 向文件写入测试数据
  if (write(fd, "abcdef", 6) != 6) {
    err_sys("write error");
  }

  // 获取文件状态信息
  if (fstat(fd, &statbuf) < 0) {
    err_sys("fstat error");
  }
  // 设置强制性锁属性：
  // 1. 清除组执行权限（statbuf.st_mode & ~S_IXGRP）
  // 2. 设置set-group-ID位（S_ISGID）
  // 当set-group-ID位被设置且组执行位被清除时，启用强制性锁
  if (fchmod(fd, (statbuf.st_mode & ~S_IXGRP) | S_ISGID) < 0) {
    err_sys("fchmod error");
  }

  // 初始化进程间同步机制
  TELL_WAIT();

  // 创建子进程
  if ((pid = fork()) < 0) {
    err_sys("fork error");
  } else if (pid > 0) {     // 父进程
    // 父进程获取整个文件的写锁
    if (write_lock(fd, 0, SEEK_SET, 0) < 0) {
      err_sys("write_lock error");
    }

    // 通知子进程父进程已加锁
    TELL_CHILD(pid);

    // 等待子进程结束
    if (waitpid(pid, NULL, 0) < 0) {
      err_sys("write_lock error");
    }
  } else {                  // 子进程
    // 等待父进程完成加锁
    WAIT_PARENT();

    // 设置文件为非阻塞模式
    set_fl(fd, O_NONBLOCK);

    // 尝试获取读锁（应该失败，因为父进程持有写锁）
    if (read_lock(fd, 0, SEEK_SET, 0) != -1) {
      err_sys("child: read_lock succeeded");  // 如果成功，说明强制性锁未生效
    }
    printf("read_lock of already-locked region returns %d\n", errno);

    // 重置文件指针到开头
    if (lseek(fd, 0, SEEK_SET) == -1) {
      err_sys("lseek error");
    }
    
    // 尝试读取文件内容（测试强制性锁是否阻止读取操作）
    if (read(fd, buf, 2) < 0) {
      err_ret("read failed (mandatory locking works)");  // 读取失败，说明强制性锁生效
    } else {
      printf("read OK (no mandatory locking), buf = %2.2s\n", buf);  // 读取成功，说明不支持强制性锁
    }
  }
  exit(0);
}