/*
 * main.c — PS4 Android TV boot payload.
 *
 * Runs inside the homebrew enabler's payload loader (sent by the launcher
 * app to 127.0.0.1:9090). It:
 *
 *   1. identifies the firmware and southbridge,
 *   2. reads the Linux kernel, the initramfs and the launcher's boot request
 *      from /data/androidtv/boot,
 *   3. installs the ps4-kexec system call (community loader, BSD licence)
 *      through the enabler's kernel-execution call,
 *   4. hands the kernel to ps4-kexec and checks that it was accepted,
 *   5. waits for the launcher to release the display, then
 *   6. asks Orbis to reboot, which ps4-kexec turns into a jump to Linux.
 *
 * Unlike a classic Linux payload it never reboots the console unless the
 * kernel was accepted, and every step is written to logs/payload.txt so the
 * launcher can tell the user exactly what happened.
 *
 * Part of PS4 Android TV — (c) 2026 Ali, MIT licence.
 */
#include "types.h"
#include "offsets.h"

#define BASE_DIR    "/data/androidtv"
#define BOOT_DIR    BASE_DIR "/boot"
#define LOG_FILE    BASE_DIR "/logs/payload.txt"
#define GO_FILE     BOOT_DIR "/go"

#define KERNEL_MAX  (64ULL << 20)
#define INITRD_MAX  (96ULL << 20)
#define REQUEST_MAX 4096

/* ------------------------------------------------------------------ */
/* Tiny string helpers (the payload has no C library).                 */
/* ------------------------------------------------------------------ */

static size_t slen(const char *s) { size_t n = 0; while (s && s[n]) n++; return n; }

static char *scat(char *dst, char *end, const char *src)
{
	while (*src && dst < end - 1)
		*dst++ = *src++;
	*dst = 0;
	return dst;
}

static char *sdec(char *dst, char *end, u64 v)
{
	char tmp[24];
	int n = 0;
	do { tmp[n++] = (char)('0' + v % 10); v /= 10; } while (v);
	while (n && dst < end - 1)
		*dst++ = tmp[--n];
	*dst = 0;
	return dst;
}

static char *shex(char *dst, char *end, u64 v)
{
	static const char digits[] = "0123456789abcdef";
	char tmp[17];
	int n = 0;
	do { tmp[n++] = digits[v & 15]; v >>= 4; } while (v);
	dst = scat(dst, end, "0x");
	while (n && dst < end - 1)
		*dst++ = tmp[--n];
	*dst = 0;
	return dst;
}

static int sprefix(const char *s, const char *p)
{
	while (*p)
		if (*s++ != *p++)
			return 0;
	return 1;
}

static u64 sparse_u(const char *s)
{
	u64 v = 0;
	while (*s >= '0' && *s <= '9')
		v = v * 10 + (u64)(*s++ - '0');
	return v;
}

static void sleep_ms(long ms)
{
	struct timespec ts = { ms / 1000, (ms % 1000) * 1000000L };
	sys_nanosleep(&ts, NULL);
}

/* ------------------------------------------------------------------ */
/* Log: one line per step, flushed immediately.                        */
/* ------------------------------------------------------------------ */

static int g_log = -1;

static void log_line(const char *kind, int code, const char *text)
{
	char line[512], *p = line, *end = line + sizeof(line);
	p = scat(p, end, kind);
	p = scat(p, end, " ");
	p = sdec(p, end, (u64)code);
	p = scat(p, end, " ");
	p = scat(p, end, text);
	p = scat(p, end, "\n");
	if (g_log >= 0) {
		sys_write(g_log, line, (size_t)(p - line));
		sys_fsync(g_log);
	}
}

#define STAGE(n, text) log_line("STAGE", n, text)
#define INFO(text)     log_line("INFO", 0, text)

static int fail(int code, const char *text)
{
	log_line("ERROR", code, text);
	if (g_log >= 0)
		sys_close(g_log);
	g_log = -1;
	return code;
}

/* ------------------------------------------------------------------ */
/* Files                                                               */
/* ------------------------------------------------------------------ */

static long load_file(const char *path, u64 max, char **out, u64 *size)
{
	int fd = sys_open(path, O_RDONLY, 0);
	if (fd < 0)
		return fd;
	s64 len = sys_lseek(fd, 0, SEEK_END);
	if (len <= 0 || (u64)len > max) {
		sys_close(fd);
		return -27; /* EFBIG */
	}
	sys_lseek(fd, 0, SEEK_SET);
	char *buf = sys_mmap(NULL, (size_t)len + 1, PROT_READ | PROT_WRITE,
	                     MAP_PRIVATE | MAP_ANON, -1, 0);
	if (MMAP_FAILED(buf)) {
		sys_close(fd);
		return -12; /* ENOMEM */
	}
	u64 done = 0;
	while (done < (u64)len) {
		long r = sys_read(fd, buf + done, (size_t)((u64)len - done));
		if (r <= 0) {
			sys_close(fd);
			return r < 0 ? r : -5; /* EIO */
		}
		done += (u64)r;
	}
	buf[len] = 0;
	sys_close(fd);
	*out = buf;
	*size = (u64)len;
	return 0;
}

static int file_exists(const char *path)
{
	int fd = sys_open(path, O_RDONLY, 0);
	if (fd < 0)
		return 0;
	sys_close(fd);
	return 1;
}

/* ------------------------------------------------------------------ */
/* Console identification                                              */
/* ------------------------------------------------------------------ */

struct self_header {
	u32 magic;
	u8  version, mode, endian, attr;
	u8  content_type, program_type;
	u16 pad;
	u16 header_size, signature_size;
	u64 self_size;
	u16 segment_count, flags;
	u32 reserved;
};

struct elf_header {
	u8  ident[16];
	u16 type, machine;
	u32 version;
	u64 entry, phoff, shoff;
	u32 flags;
	u16 ehsize, phentsize, phnum, shentsize, shnum, shstrndx;
};

static int bcd(u8 v) { return (v >> 4) * 10 + (v & 15); }

/*
 * The running firmware is recorded in the SCE extended header of every
 * system module. libc.sprx is always present, so read it from there:
 * SELF header, segment table, ELF header, program headers, then the
 * 16-byte-aligned SCE header whose 4th quad holds the version.
 */
static u16 detect_firmware(void)
{
	int fd = sys_open("/system/common/lib/libc.sprx", O_RDONLY, 0);
	if (fd < 0)
		return 0;
	struct self_header sh;
	struct elf_header eh;
	u64 sce[4];
	u16 fw = 0;
	if (sys_read(fd, &sh, sizeof(sh)) != sizeof(sh))
		goto out;
	u64 off = sizeof(sh) + (u64)sh.segment_count * 32;
	sys_lseek(fd, (s64)off, SEEK_SET);
	if (sys_read(fd, &eh, sizeof(eh)) != sizeof(eh))
		goto out;
	off += eh.ehsize + (u64)eh.phnum * eh.phentsize;
	off = (off + 15) & ~15ULL;
	sys_lseek(fd, (s64)off, SEEK_SET);
	if (sys_read(fd, sce, sizeof(sce)) != sizeof(sce))
		goto out;
	fw = (u16)(bcd((u8)(sce[3] >> 40)) * 100 + bcd((u8)(sce[3] >> 32)));
out:
	sys_close(fd);
	return fw;
}

/* sysctlbyname() built from the raw sysctl call: resolve name -> OID first. */
static int sysctl_u32(const char *name, u32 *value)
{
	int name2oid[2] = { 0, 3 };
	int oid[24];
	size_t oidlen = sizeof(oid);
	if (sys_sysctl(name2oid, 2, oid, &oidlen, name, slen(name)) < 0)
		return -1;
	size_t len = sizeof(*value);
	return sys_sysctl(oid, (u32)(oidlen / sizeof(int)), value, &len, NULL, 0);
}

/* ------------------------------------------------------------------ */
/* Embedded ps4-kexec blobs (one per firmware, see blobs.S)            */
/* ------------------------------------------------------------------ */

#define BLOB(fw) extern char kexec_##fw##_start[], kexec_##fw##_end[];
BLOB(505) BLOB(672) BLOB(700) BLOB(750) BLOB(800) BLOB(850) BLOB(900)
BLOB(903) BLOB(960) BLOB(1000) BLOB(1050) BLOB(1100) BLOB(1102) BLOB(1150)
BLOB(1200) BLOB(1250) BLOB(1300) BLOB(1302) BLOB(1350) BLOB(1352)
#undef BLOB

static int select_blob(u16 fw, char **start, char **end)
{
#define PICK(v) case v: *start = kexec_##v##_start; *end = kexec_##v##_end; return 1;
	switch (fw) {
	PICK(505) PICK(672) PICK(700) PICK(750) PICK(800) PICK(850) PICK(900)
	PICK(903) PICK(960) PICK(1000) PICK(1050) PICK(1100) PICK(1102) PICK(1150)
	PICK(1200) PICK(1250) PICK(1300) PICK(1302) PICK(1350) PICK(1352)
	default: return 0;
	}
#undef PICK
}

/* ------------------------------------------------------------------ */
/* Kernel-mode bootstrap                                               */
/* ------------------------------------------------------------------ */

static struct fw_offsets g_off;
static char *g_blob, *g_blob_end;
static volatile int g_kexec_init_rc = -1000;

static u64 read_msr(u32 msr)
{
	u32 lo, hi;
	__asm__ volatile("rdmsr" : "=a"(lo), "=d"(hi) : "c"(msr));
	return ((u64)hi << 32) | lo;
}

/*
 * Executed in kernel mode by the enabler's syscall 11. The kernel base is
 * recovered from the syscall entry MSR (LSTAR). kmem_alloc is briefly
 * patched so that it hands out executable memory, the ps4-kexec blob is
 * copied there and its kexec_init(early_printf, NULL) entry at offset 0
 * installs system call 153.
 */
static void kernel_entry(void *td, void *args)
{
	(void)td; (void)args;
	u64 base = read_msr(0xC0000082) - XFAST_SYSCALL_OFFSET;

	__asm__ volatile("cli\n mov rax, cr0\n and rax, ~0x10000\n mov cr0, rax"
	                 ::: "rax", "memory");
	*(volatile u8 *)(base + g_off.prot_patch_a) = 0x07;
	*(volatile u8 *)(base + g_off.prot_patch_b) = 0x07;
	*(volatile u8 *)(base + g_off.pstate) = 0x03;
	__asm__ volatile("mov rax, cr0\n or rax, 0x10000\n mov cr0, rax\n sti"
	                 ::: "rax", "memory");

	typedef char *(*kmem_alloc_t)(u64 map, u64 size);
	typedef int (*kexec_init_t)(void *early_printf, void *out);

	u64 size = (u64)(g_blob_end - g_blob);
	char *mem = ((kmem_alloc_t)(base + g_off.kmem_alloc))(
		*(u64 *)(base + g_off.kernel_map), size);
	if (!mem) {
		g_kexec_init_rc = -1001;
		return;
	}
	for (u64 i = 0; i < size; i++)
		mem[i] = g_blob[i];
	g_kexec_init_rc = ((kexec_init_t)mem)((void *)(base + g_off.printf), NULL);
}

/* ------------------------------------------------------------------ */
/* Boot request written by the launcher                                */
/* ------------------------------------------------------------------ */

struct request {
	char token[40];
	char mode[16];        /* normal | safe | recovery | shell */
	char video[48];       /* e.g. 1920x1080@60                */
	u32  vram_mb;
	int  wait_for_go;     /* launcher releases the display first */
	char extra[256];      /* extra kernel arguments (advanced)    */
};

static void copy_value(char *dst, size_t cap, const char *src)
{
	size_t i = 0;
	while (src[i] && src[i] != '\n' && src[i] != '\r' && i < cap - 1) {
		char c = src[i];
		/* Never let a request inject quotes or control characters. */
		dst[i] = (c < 0x20 || c == '"' || c == '\'') ? '_' : c;
		i++;
	}
	dst[i] = 0;
}

static void parse_request(char *text, struct request *r)
{
	char *line = text;
	while (line && *line) {
		if (sprefix(line, "token="))
			copy_value(r->token, sizeof(r->token), line + 6);
		else if (sprefix(line, "mode="))
			copy_value(r->mode, sizeof(r->mode), line + 5);
		else if (sprefix(line, "video="))
			copy_value(r->video, sizeof(r->video), line + 6);
		else if (sprefix(line, "vram="))
			r->vram_mb = (u32)sparse_u(line + 5);
		else if (sprefix(line, "wait_for_go="))
			r->wait_for_go = line[12] == '1';
		else if (sprefix(line, "extra="))
			copy_value(r->extra, sizeof(r->extra), line + 6);
		while (*line && *line != '\n')
			line++;
		if (*line == '\n')
			line++;
	}
}

/* ------------------------------------------------------------------ */
/* Main                                                                */
/* ------------------------------------------------------------------ */

int payload_main(void)
{
	g_log = sys_open(LOG_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0666);
	STAGE(1, "payload started");

	/* --- Boot request (optional: defaults work for a manual send) --- */
	struct request req;
	char *p = (char *)&req;
	for (size_t i = 0; i < sizeof(req); i++)
		p[i] = 0;
	scat(req.mode, req.mode + sizeof(req.mode), "normal");
	scat(req.video, req.video + sizeof(req.video), "1920x1080@60");
	req.vram_mb = 1024;

	char *reqtext;
	u64 reqlen;
	if (load_file(BOOT_DIR "/request.txt", REQUEST_MAX, &reqtext, &reqlen) == 0) {
		parse_request(reqtext, &req);
		/* A request is used once; a stale one must never steer a later boot. */
		sys_unlink(BOOT_DIR "/request.txt");
	}
	if (req.vram_mb < 256 || req.vram_mb > 4096)
		req.vram_mb = 1024;
	if (req.token[0])
		log_line("TOKEN", 0, req.token);

	/* --- Console identification --- */
	u16 fw_raw = detect_firmware();
	u16 fw = fw_canonical(fw_raw);
	u32 sb = 0;
	sysctl_u32("hw.sce_subsys_subid", &sb);
	{
		char msg[96], *q = msg, *e = msg + sizeof(msg);
		q = scat(q, e, "firmware ");
		q = sdec(q, e, fw_raw / 100);
		q = scat(q, e, fw_raw % 100 < 10 ? ".0" : ".");
		q = sdec(q, e, fw_raw % 100);
		q = scat(q, e, " southbridge ");
		shex(q, e, sb);
		INFO(msg);
	}
	if (!fw_lookup(fw, &g_off) || !select_blob(fw, &g_blob, &g_blob_end))
		return fail(10, "this firmware is not supported by the Linux loader");

	/* --- Boot files --- */
	STAGE(2, "reading Linux kernel and startup files");
	char *kernel, *initrd;
	u64 kernel_size, initrd_size;
	if (load_file(BOOT_DIR "/bzImage", KERNEL_MAX, &kernel, &kernel_size) < 0)
		return fail(20, "kernel missing: reinstall from the launcher menu");
	if (kernel_size < 0x1000 || kernel[0x202] != 'H' || kernel[0x203] != 'd' ||
	    kernel[0x204] != 'r' || kernel[0x205] != 'S')
		return fail(21, "kernel file is damaged: reinstall from the launcher menu");
	if (load_file(BOOT_DIR "/initramfs.img", INITRD_MAX, &initrd, &initrd_size) < 0)
		return fail(22, "startup files missing: reinstall from the launcher menu");

	/* --- Kernel command line --- */
	static char cmdline[1024];
	char *c = cmdline, *e = cmdline + sizeof(cmdline);
	c = scat(c, e, "panic=15 clocksource=tsc consoleblank=0 net.ifnames=0 "
	               "amdgpu.dpm=0 quiet loglevel=3 console=tty0 ");
	c = scat(c, e, "video=HDMI-A-1:");
	c = scat(c, e, req.video);
	c = scat(c, e, " androidtv.mode=");
	c = scat(c, e, req.mode);
	c = scat(c, e, " androidtv.fw=");
	c = sdec(c, e, fw_raw);
	c = scat(c, e, " androidtv.sb=");
	c = shex(c, e, sb);
	struct timespec now;
	if (sys_clock_gettime(0, &now) == 0) {
		c = scat(c, e, " androidtv.time=");
		c = sdec(c, e, (u64)now.tv_sec);
	}
	if (req.token[0]) {
		c = scat(c, e, " androidtv.token=");
		c = scat(c, e, req.token);
	}
	if (req.extra[0]) {
		c = scat(c, e, " ");
		c = scat(c, e, req.extra);
	}
	INFO(cmdline);

	/* --- Install sys_kexec and load Linux --- */
	STAGE(3, "preparing the Linux loader");
	sys_hen_kexec(kernel_entry, NULL);
	if (g_kexec_init_rc != 0) {
		char msg[64];
		char *q = scat(msg, msg + sizeof(msg), "kexec_init returned ");
		shex(q, msg + sizeof(msg), (u64)(s64)g_kexec_init_rc);
		INFO(msg);
		return fail(30, "the Linux loader could not be installed (is the homebrew enabler loaded?)");
	}

	STAGE(4, "loading Linux into memory");
	int packed = (int)((((sb >> 16) & 0xF) << 28) |
	                   (((u32)fw_raw & 0xFFF) << 16) |
	                   (req.vram_mb & 0xFFFF));
	int rc = sys_linux_kexec(kernel, kernel_size, initrd, initrd_size,
	                         cmdline, packed);
	if (rc != 0) {
		char msg[48];
		char *q = scat(msg, msg + sizeof(msg), "kexec returned ");
		shex(q, msg + sizeof(msg), (u64)(s64)rc);
		INFO(msg);
		return fail(40, "not enough free memory to load Linux: restart the PS4 and try again");
	}

	/* --- Handshake: let the launcher release the screen first --- */
	STAGE(5, "Linux is loaded and ready");
	if (req.wait_for_go) {
		int waited = 0;
		while (!file_exists(GO_FILE) && waited < 8000) {
			sleep_ms(100);
			waited += 100;
		}
		sys_unlink(GO_FILE);
		if (waited >= 8000)
			INFO("launcher did not answer; starting anyway");
	}

	STAGE(6, "switching to Linux");
	if (g_log >= 0)
		sys_close(g_log);
	g_log = -1;
	sleep_ms(300);

	/* Ask SysCore for a reboot; ps4-kexec intercepts it and jumps to Linux. */
	int evf = sys_evf_open("SceSysCoreReboot");
	if (evf >= 0) {
		sys_evf_cancel(evf, 0x4000, NULL);
		sys_evf_close(evf);
	}
	sys_kill(1, SIGUSR1);
	for (;;)
		sleep_ms(1000);
}
