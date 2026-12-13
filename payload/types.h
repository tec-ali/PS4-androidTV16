/*
 * types.h — freestanding integer types and the system call prototypes the
 * payload uses (implemented in sys.S).
 *
 * Part of PS4 Android TV — (c) 2026 Ali, MIT licence.
 */
#ifndef ATV_TYPES_H
#define ATV_TYPES_H

typedef unsigned char      u8;
typedef unsigned short     u16;
typedef unsigned int       u32;
typedef unsigned long long u64;
typedef long long          s64;
typedef unsigned long      size_t;

#define NULL ((void *)0)

#define O_RDONLY  0x0000
#define O_WRONLY  0x0001
#define O_RDWR    0x0002
#define O_APPEND  0x0008
#define O_CREAT   0x0200
#define O_TRUNC   0x0400

#define SEEK_SET 0
#define SEEK_END 2

#define PROT_READ   1
#define PROT_WRITE  2
#define MAP_PRIVATE 0x0002
#define MAP_ANON    0x1000

#define SIGUSR1 30

struct timespec { s64 tv_sec; long tv_nsec; };

struct thr_param {
	void (*start_func)(void *);
	void  *arg;
	char  *stack_base;
	size_t stack_size;
	char  *tls_base;
	size_t tls_size;
	long  *child_tid;
	long  *parent_tid;
	int    flags;
	void  *rtp;
	void  *spare[3];
};

long sys_read(int fd, void *buf, size_t n);
long sys_write(int fd, const void *buf, size_t n);
int  sys_open(const char *path, int flags, int mode);
int  sys_close(int fd);
int  sys_unlink(const char *path);
int  sys_hen_kexec(void (*fn)(void *, void *), void *arg);
int  sys_getpid(void);
int  sys_kill(int pid, int sig);
int  sys_fsync(int fd);
int  sys_rename(const char *from, const char *to);
int  sys_linux_kexec(void *kernel, u64 kernel_size, void *initrd,
                     u64 initrd_size, const char *cmdline, int packed);
int  sys_sysctl(const int *name, u32 namelen, void *old, size_t *oldlen,
                const void *new_, size_t newlen);
int  sys_clock_gettime(int clock, struct timespec *ts);
int  sys_nanosleep(const struct timespec *req, struct timespec *rem);
void sys_thr_exit(long *state);
int  sys_thr_new(struct thr_param *param, int size);
void *sys_mmap(void *addr, size_t len, int prot, int flags, int fd, s64 off);
s64  sys_lseek(int fd, s64 off, int whence);
int  sys_evf_open(const char *name);
int  sys_evf_close(int evf);
int  sys_evf_cancel(int evf, u64 pattern, void *waiters);
int  sys_dynlib_dlsym(int handle, const char *sym, void **addr);
int  sys_dynlib_load(const char *path, int flags, int *handle, int unk);

/* mmap returns an address; failures come back as small negative values. */
#define MMAP_FAILED(p) ((s64)(p) < 0 && (s64)(p) > -4096)

#endif
