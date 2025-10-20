#include "apue.h"

// 全局变量定义
static volatile sig_atomic_t sigflag;  // 信号标志，用于指示信号是否到达（volatile确保内存可见性）
static sig_atomic_t newmask, oldmask, zeromask;  // 信号掩码变量

/*
 * 信号处理函数
 * 功能：当接收到SIGUSR1或SIGUSR2信号时，设置信号标志
 * 参数：signo - 接收到的信号编号
 */
static void sig_usr(int signo) {
    sigflag = 1;  // 设置信号到达标志
}

/*
 * TELL_WAIT函数 - 进程间同步初始化函数
 * 功能：初始化信号处理机制，为父子进程间的同步做准备
 * 使用场景：在fork()调用之前调用此函数，用于建立进程间的通信机制
 * 
 * 工作流程：
 * 1. 设置SIGUSR1和SIGUSR2的信号处理程序
 * 2. 创建信号掩码，阻塞这两个信号
 * 3. 确保在信号处理程序设置完成前不会接收到这些信号
 */
void TELL_WAIT() {
    // 设置SIGUSR1信号的处理程序为sig_usr函数
    // SIGUSR1通常用于子进程通知父进程
    if (signal(SIGUSR1, sig_usr) == SIG_ERR) {
        err_sys("signal (SIGUSR1) error");  // 信号处理程序设置失败
    }
    
    // 设置SIGUSR2信号的处理程序为sig_usr函数
    // SIGUSR2通常用于父进程通知子进程
    if (signal(SIGUSR2, sig_usr) == SIG_ERR) {
        err_sys("signal (SIGUSR2) error");  // 信号处理程序设置失败
    }

    // 初始化信号集
    sigemptyset(&zeromask);   // 清空zeromask信号集（用于sigsuspend）
    sigemptyset(&newmask);     // 清空newmask信号集
    
    // 将SIGUSR1和SIGUSR2信号添加到newmask信号集中
    sigaddset(&newmask, SIGUSR1);  // 添加SIGUSR1到阻塞信号集
    sigaddset(&newmask, SIGUSR2);  // 添加SIGUSR2到阻塞信号集

    /*
     * 阻塞SIGUSR1和SIGUSR2信号
     * SIG_BLOCK: 将newmask中的信号添加到当前阻塞信号集中
     * oldmask: 保存原来的信号掩码，用于后续恢复
     * 
     * 为什么要阻塞这些信号？
     * 1. 防止在信号处理程序完全设置好之前接收到信号
     * 2. 确保进程在等待信号时不会被意外中断
     * 3. 为后续的sigsuspend调用做准备
     */
    if (sigprocmask(SIG_BLOCK, &newmask, &oldmask) < 0) {
        err_sys("SIG_BLOCK error");  // 信号阻塞操作失败
    }
}

/*
 * TELL_PARENT函数 - 子进程通知父进程
 * 功能：子进程向父进程发送SIGUSR2信号，表示已完成某个操作
 * 参数：pid - 父进程的进程ID
 */
void TELL_PARENT(pid_t pid) {
    kill(pid, SIGUSR2);  // 向父进程发送SIGUSR2信号
}

/*
 * WAIT_PARENT函数 - 子进程等待父进程通知
 * 功能：子进程等待父进程发送信号，然后继续执行
 * 使用场景：子进程在完成某些初始化后，等待父进程的指示
 */
void WAIT_PARENT() {
    // 循环等待，直到收到父进程的信号（sigflag被设置为1）
    while (sigflag == 0) {
        // 临时解除信号阻塞，等待信号到达
        // zeromask是空信号集，表示不阻塞任何信号
        sigsuspend(&zeromask);
    }
    sigflag = 0;  // 重置信号标志

    // 恢复原来的信号掩码（解除对SIGUSR1和SIGUSR2的阻塞）
    if (sigprocmask(SIG_SETMASK, &oldmask, NULL) < 0) {
        err_sys("SIG_SETMASK error");
    }
}

/*
 * TELL_CHILD函数 - 父进程通知子进程
 * 功能：父进程向子进程发送SIGUSR1信号，表示已完成某个操作
 * 参数：pid - 子进程的进程ID
 */
void TELL_CHILD(pid_t pid) {
    kill(pid, SIGUSR1);  // 向子进程发送SIGUSR1信号
}

/*
 * WAIT_CHILD函数 - 父进程等待子进程通知
 * 功能：父进程等待子进程发送信号，然后继续执行
 * 使用场景：父进程在完成某些初始化后，等待子进程的指示
 */
void WAIT_CHILD() {
    // 循环等待，直到收到子进程的信号（sigflag被设置为1）
    while (sigflag == 0) {
        // 临时解除信号阻塞，等待信号到达
        sigsuspend(&zeromask);
    }
    sigflag = 0;  // 重置信号标志

    // 恢复原来的信号掩码（解除对SIGUSR1和SIGUSR2的阻塞）
    if (sigprocmask(SIG_SETMASK, &oldmask, NULL) < 0) {
        err_sys("SIG_SETMASK error");
    }
}