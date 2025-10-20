#include <errno.h>
#include <fcntl.h>
#include "apue.h"

// SIGINT信号处理函数（空函数，用于中断pause()调用）
void sigint(int signo) {}

/*
 * 习题14.1：锁饥饿测试程序
 * 功能：测试当一个进程试图对文件的某个范围加读写锁时阻塞，之后其他进程又提出相关加锁请求时，
 *       试图加锁的进程会不会因此而饿死
 * 测试场景：多个读锁 + 一个写锁阻塞 + 新的读锁请求
 */
int main(void) {
  pid_t pid1, pid2, pid3;  // 三个子进程的PID
  int fd;                   // 文件描述符

  setbuf(stdout, NULL);     // 禁用标准输出缓冲
  signal_intr(SIGINT, sigint);  // 设置SIGINT信号处理

  // 创建或打开锁文件
  if ((fd = open("lockfile", O_RDWR | O_CREAT, 0666)) < 0) {
    err_sys("can't open/create lockfile");
  }

  // 创建第一个子进程（持有读锁）
  if ((pid1 = fork()) < 0) {
    err_sys("fork failed");
  } else if (pid1 == 0) {  // 子进程1
    if (lock_reg(fd, F_SETLK, F_RDLCK, 0, SEEK_SET, 0) < 0) {
      err_sys("child 1: can't read-lock file");
    }
    printf("child 1: obtained read lock on file\n");
    pause();  // 等待信号
    printf("child 1: exit after pause\n");
    exit(0);
  } else {  // 父进程
    sleep(2);  // 等待子进程1完成加锁
  }

  // 创建第二个子进程（持有读锁）
  if ((pid2 = fork()) < 0) {
    err_sys("fork failed");
  } else if (pid2 == 0) {  // 子进程2
    if (lock_reg(fd, F_SETLK, F_RDLCK, 0, SEEK_SET, 0) < 0) {
      err_sys("child 2: can't read-lock file");
    }
    printf("child 2: obtained read lock on file\n");
    pause();  // 等待信号
    printf("child 2: exit after pause\n");
    exit(0);
  } else {  // 父进程
    sleep(2);  // 等待子进程2完成加锁
  }

  // 创建第三个子进程（尝试获取写锁，会阻塞）
  if ((pid3 = fork()) < 0) {
    err_sys("fork failed");
  } else if (pid3 == 0) {  // 子进程3
    // 尝试非阻塞写锁（应该失败）
    if (lock_reg(fd, F_SETLK, F_RDLCK, 0, SEEK_SET, 0) < 0) {
      printf("child about to block in write-lock%s\n", strerror(errno));
    }
    printf("child 3 about to block in write-lock...\n");
    // 尝试阻塞写锁（会阻塞等待）
    if (lock_reg(fd, F_SETLKW, F_WRLCK, 0, SEEK_SET, 0) < 0) {
      err_sys("child 3: can't write-lock file");
    }
    printf("child 3 returned and got write lock????\n");
    pause();
    printf("child 3: exit after pause\n");
    exit(0);
  } else {  // 父进程
    sleep(2);  // 等待子进程3开始阻塞
  }
  
  // 父进程尝试获取新的读锁（测试是否会被写锁阻塞）
  if (lock_reg(fd, F_SETLK, F_RDLCK, 0, SEEK_SET, 0) < 0) {
    printf("parent: can't set read lock: %s\n", strerror(errno));
  } else {
    printf("parent: obtained additional read lock while write lock is pending\n");
  }
  
  // 终止所有子进程
  printf("killing child 1...\n");
  kill(pid1, SIGINT);
  printf("killing child 2...\n");
  kill(pid2, SIGINT);
  printf("killing child 3...\n");
  kill(pid3, SIGINT);
  exit(0);
}