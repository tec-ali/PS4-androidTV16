/*
 * sys.S — raw Orbis system call stubs for the boot payload.
 *
 * Orbis follows the FreeBSD amd64 convention: number in rax, 4th argument
 * in r10, carry flag set on failure with the errno in rax. Every stub here
 * returns -errno on failure so C code can simply test for "< 0".
 *
 * Part of PS4 Android TV — (c) 2026 Ali, MIT licence.
 */
	.intel_syntax noprefix
	.text

.macro SYSCALL name, num
	.globl \name
	.type \name, @function
\name:
	mov rax, \num
	mov r10, rcx
	syscall
	jnc 1f
	neg rax
1:
	ret
.endm

SYSCALL sys_read,         3
SYSCALL sys_write,        4
SYSCALL sys_open,         5
SYSCALL sys_close,        6
SYSCALL sys_unlink,       10
SYSCALL sys_hen_kexec,    11    /* installed by the homebrew enabler */
SYSCALL sys_getpid,       20
SYSCALL sys_kill,         37
SYSCALL sys_fsync,        95
SYSCALL sys_rename,       128
SYSCALL sys_linux_kexec,  153   /* installed by the ps4-kexec blob */
SYSCALL sys_sysctl,       202
SYSCALL sys_clock_gettime, 232
SYSCALL sys_nanosleep,    240
SYSCALL sys_thr_exit,     431
SYSCALL sys_thr_new,      455
SYSCALL sys_mmap,         477
SYSCALL sys_lseek,        478
SYSCALL sys_evf_open,     540
SYSCALL sys_evf_close,    541
SYSCALL sys_evf_cancel,   546
SYSCALL sys_dynlib_dlsym, 591
SYSCALL sys_dynlib_load,  594

	.section .note.GNU-stack,"",@progbits
