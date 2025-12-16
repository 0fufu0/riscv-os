/**
 * sysfile.c - 文件和I/O相关系统调用实现
 * 
 * 实现以下系统调用：
 * - open: 打开文件
 * - close: 关闭文件
 * - read: 从文件描述符读取数据
 * - write: 向文件描述符写入数据
 * - mkdir: 创建目录
 * - unlink: 删除文件
 */

#include "types.h"
#include "param.h"
#include "proc.h"
#include "syscall.h"
#include "defs.h"
#include "lib/printf.h"
#include "driver/console.h"
#include "driver/uart.h"
#include "fs/fs.h"
#include "fs/file.h"
#include "fs/log.h"

// 前向声明
static struct inode* create(char *path, short type, short major, short minor);
static int argfd(int n, int *pfd, struct file **pf);
static int namecmp(const char *s, const char *t);
static int strncmp(const char *p, const char *q, uint32 n);

/**
 * 为进程分配一个文件描述符
 */
static int fdalloc(struct file *f) {
    int fd;
    struct proc *p = myproc();
    
    for (fd = 0; fd < NOFILE; fd++) {
        if (p->ofile[fd] == 0) {
            p->ofile[fd] = f;
            return fd;
        }
    }
    return -1;
}

/**
 * sys_open - open系统调用
 * 打开文件
 * 参数：a0 = path, a1 = omode
 * 返回：文件描述符，失败返回-1
 */
int sys_open(void) {
    char path[200];
    int fd, omode;
    struct file *f;
    struct inode *ip;
    
    if (argstr(0, path, 200) < 0 || argint(1, &omode) < 0)
        return -1;
    
    begin_op();
    
    if (omode & O_CREATE) {
        ip = create(path, T_FILE, 0, 0);
        if (ip == 0) {
            end_op();
            return -1;
        }
    } else {
        if ((ip = namei(path)) == 0) {
            end_op();
            return -1;
        }
        ilock(ip);
        if (ip->type == T_DIR && omode != O_RDONLY) {
            iunlockput(ip);
            end_op();
            return -1;
        }
    }
    
    if ((f = filealloc()) == 0 || (fd = fdalloc(f)) < 0) {
        if (f)
            fileclose(f);
        iunlockput(ip);
        end_op();
        return -1;
    }
    
    f->type = FD_INODE;
    f->ip = ip;
    f->off = 0;
    f->readable = !(omode & O_WRONLY);
    f->writable = (omode & O_WRONLY) || (omode & O_RDWR);
    
    if (omode & O_TRUNC) {
        itrunc(ip);
    }
    
    iunlock(ip);
    end_op();
    
    return fd;
}

/**
 * 创建文件或目录
 * 路径不存在时创建
 */
static struct inode* create(char *path, short type, short major, short minor) {
    struct inode *ip, *dp;
    char name[DIRSIZ];
    
    if ((dp = nameiparent(path, name)) == 0)
        return 0;
    
    ilock(dp);
    
    if ((ip = dirlookup(dp, name, 0)) != 0) {
        iunlockput(dp);
        ilock(ip);
        if (type == T_FILE && ip->type == T_FILE)
            return ip;
        iunlockput(ip);
        return 0;
    }
    
    if ((ip = ialloc(dp->dev, type)) == 0)
        panic("create: ialloc");
    
    ilock(ip);
    ip->major = major;
    ip->minor = minor;
    ip->nlink = 1;
    iupdate(ip);
    
    if (type == T_DIR) {
        dp->nlink++;  // for ".."
        iupdate(dp);
        // No ip->nlink++ for ".": avoid cyclic ref count.
        if (dirlink(ip, ".", ip->inum) < 0 || dirlink(ip, "..", dp->inum) < 0)
            panic("create dots");
    }
    
    if (dirlink(dp, name, ip->inum) < 0)
        panic("create: dirlink");
    
    iunlockput(dp);
    
    return ip;
}

/**
 * sys_read - read系统调用
 * 从文件描述符读取数据
 * 参数：a0 = fd, a1 = buf, a2 = count
 * 返回：读取的字节数，失败返回-1
 */
int sys_read(void) {
    struct file *f;
    int n;
    uint64 p;
    int fd;
    struct proc *proc = myproc();
    
    if (argint(0, &fd) < 0 || argfd(0, &fd, &f) < 0 || argaddr(1, &p) < 0 || argint(2, &n) < 0)
        return -1;
    
    return fileread(f, p, n);
}

/**
 * argfd - 从系统调用参数获取文件描述符
 */
static int argfd(int argno, int *pfd, struct file **pf) {
    int fd;
    struct file *f;
    struct proc *p = myproc();
    
    if (argint(argno, &fd) < 0)
        return -1;
    if (fd < 0 || fd >= NOFILE || (f = p->ofile[fd]) == 0)
        return -1;
    if (pfd)
        *pfd = fd;
    if (pf)
        *pf = f;
    return 0;
}

/**
 * sys_write - write系统调用
 * 向文件描述符写入数据
 * 参数：a0 = fd, a1 = buf, a2 = count
 * 返回：写入的字节数，失败返回-1
 */
int sys_write(void) {
    struct file *f;
    int n;
    uint64 p;
    
    if (argfd(0, 0, &f) < 0 || argaddr(1, &p) < 0 || argint(2, &n) < 0)
        return -1;
    
    return filewrite(f, p, n);
}

/**
 * sys_close - close系统调用
 * 关闭文件描述符
 * 参数：a0 = fd
 * 返回：0成功，-1失败
 */
int sys_close(void) {
    int fd;
    struct file *f;
    struct proc *p = myproc();
    
    if (argfd(0, &fd, &f) < 0)
        return -1;
    p->ofile[fd] = 0;
    fileclose(f);
    return 0;
}

/**
 * sys_mkdir - mkdir系统调用
 * 创建目录
 * 参数：a0 = path
 * 返回：0成功，-1失败
 */
int sys_mkdir(void) {
    char path[200];
    struct inode *ip;
    
    begin_op();
    if (argstr(0, path, 200) < 0 || (ip = create(path, T_DIR, 0, 0)) == 0) {
        end_op();
        return -1;
    }
    iunlockput(ip);
    end_op();
    return 0;
}

/**
 * 目录是否为空
 */
static int isdirempty(struct inode *dp) {
    int off;
    struct dirent de;
    
    for (off = 2 * sizeof(de); off < dp->size; off += sizeof(de)) {
        if (readi(dp, (uint64)&de, off, sizeof(de)) != sizeof(de))
            panic("isdirempty: readi");
        if (de.inum != 0)
            return 0;
    }
    return 1;
}

/**
 * sys_unlink - unlink系统调用
 * 删除文件或目录
 * 参数：a0 = path
 * 返回：0成功，-1失败
 */
int sys_unlink(void) {
    struct inode *ip, *dp;
    struct dirent de;
    char name[DIRSIZ], path[200];
    uint32 off;
    
    if (argstr(0, path, 200) < 0)
        return -1;
    
    begin_op();
    if ((dp = nameiparent(path, name)) == 0) {
        end_op();
        return -1;
    }
    
    ilock(dp);
    
    // 不能删除"." 或 ".."
    if (namecmp(name, ".") == 0 || namecmp(name, "..") == 0) {
        iunlockput(dp);
        end_op();
        return -1;
    }
    
    if ((ip = dirlookup(dp, name, &off)) == 0) {
        iunlockput(dp);
        end_op();
        return -1;
    }
    ilock(ip);
    
    if (ip->nlink < 1)
        panic("unlink: nlink < 1");
    if (ip->type == T_DIR && !isdirempty(ip)) {
        iunlockput(ip);
        iunlockput(dp);
        end_op();
        return -1;
    }
    
    memset(&de, 0, sizeof(de));
    if (writei(dp, (uint64)&de, off, sizeof(de)) != sizeof(de))
        panic("unlink: writei");
    if (ip->type == T_DIR) {
        dp->nlink--;
        iupdate(dp);
    }
    iunlockput(dp);
    
    ip->nlink--;
    iupdate(ip);
    iunlockput(ip);
    
    end_op();
    
    return 0;
}

/**
 * 比较两个名称
 */
static int namecmp(const char *s, const char *t) {
    return strncmp(s, t, DIRSIZ);
}

/**
 * 字符串比较
 */
static int strncmp(const char *p, const char *q, uint32 n) {
    while (n > 0 && *p && *p == *q)
        n--, p++, q++;
    if (n == 0)
        return 0;
    return (unsigned char)*p - (unsigned char)*q;
}
