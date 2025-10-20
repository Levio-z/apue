#include "apue.h"
#include <fcntl.h>

/*
 * 文件锁测试函数
 * 功能：测试指定文件区域是否被其他进程锁定
 * 
 * 参数：
 *   fd     - 文件描述符
 *   type   - 锁类型（F_RDLCK 读锁 或 F_WRLCK 写锁）
 *   offset - 偏移量（相对于whence的字节偏移）
 *   whence - 偏移基准（SEEK_SET, SEEK_CUR, SEEK_END）
 *   len    - 锁定的字节长度（0表示到文件末尾）
 * 
 * 返回值：
 *   0      - 区域未被锁定（可以加锁）
 *   pid_t  - 区域已被锁定，返回锁持有者的进程ID
 */
pid_t
lock_test(int fd, int type, off_t offset, int whence, off_t len)
{
	struct flock	lock;	// 文件锁结构体

	// 设置锁参数
	lock.l_type = type;		/* F_RDLCK 或 F_WRLCK - 读锁或写锁 */
	lock.l_start = offset;	/* 字节偏移量，相对于 l_whence */
	lock.l_whence = whence;	/* SEEK_SET, SEEK_CUR, SEEK_END - 偏移基准 */
	lock.l_len = len;		/* 字节数（0表示到文件末尾） */

	// 使用 F_GETLK 命令测试锁状态
	// F_GETLK 不会实际加锁，只是检查是否可以加锁
	if (fcntl(fd, F_GETLK, &lock) < 0)
		err_sys("fcntl error");	// 如果fcntl调用失败，输出错误信息

	// 检查锁状态
	if (lock.l_type == F_UNLCK)
		return(0);		/* false - 区域未被其他进程锁定，可以加锁 */
	return(lock.l_pid);	/* true - 区域已被锁定，返回锁持有者的进程ID */
}