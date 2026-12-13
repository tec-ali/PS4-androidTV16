/*
 * sys.S — raw Orbis system call stubs for the boot payload.
 *
 * Orbis follows the FreeBSD amd64 convention: number in rax, 4th argument
 * in r10. On failure the kernel sets CF and returns errno in rax; the stubs
 * below turn that into -errno so C code only tests for "< 0".
 *
 * Part of PS4 Android TV — (c) 2026 Ali, MIT licence.
 */
	.intel_syntax noprefix
	.text

	.globl sys_read
sys_read:
	mov rax, 3
	mov r10, rcx
	syscall
	jnc 1f
	neg rax
1:
	ret

	.globl sys_write
sys_write:
	mov rax, 4
	mov r10, rcx
	syscall
	jnc 1f
	neg rax
1:
	ret

	.globl sys_open
sys_open:
	mov rax, 5
	mov r10, rcx
	syscall
	jnc 1f
	neg rax
1:
	ret

	.globl sys_close
sys_close:
	mov rax, 6
	mov r10, rcx
	syscall
	jnc 1f
	neg rax
1:
	ret

	.globl sys_unlink
sys_unlink:
	mov rax, 10
	mov r10, rcx
	syscall
	jnc 1f
	neg rax
1:
	ret

	.globl sys_hen_kexec
sys_hen_kexec:
	mov rax, 11
	mov r10, rcx
	syscall
	jnc 1f
	neg rax
1:
	ret

	.globl sys_getpid
sys_getpid:
	mov rax, 20
	mov r10, rcx
	syscall
	jnc 1f
	neg rax
1:
	ret

	.globl sys_kill
sys_kill:
	mov rax, 37
	mov r10, rcx
	syscall
	jnc 1f
	neg rax
1:
	ret

	.globl sys_fsync
sys_fsync:
	mov rax, 95
	mov r10, rcx
	syscall
	jnc 1f
	neg rax
1:
	ret

	.globl sys_rename
sys_rename:
	mov rax, 128
	mov r10, rcx
	syscall
	jnc 1f
	neg rax
1:
	ret

	.globl sys_linux_kexec
sys_linux_kexec:
	mov rax, 153
	mov r10, rcx
	syscall
	jnc 1f
	neg rax
1:
	ret

	.globl sys_sysctl
sys_sysctl:
	mov rax, 202
	mov r10, rcx
	syscall
	jnc 1f
	neg rax
1:
	ret

	.globl sys_clock_gettime
sys_clock_gettime:
	mov rax, 232
	mov r10, rcx
	syscall
	jnc 1f
	neg rax
1:
	ret

	.globl sys_nanosleep
sys_nanosleep:
	mov rax, 240
	mov r10, rcx
	syscall
	jnc 1f
	neg rax
1:
	ret

	.globl sys_thr_exit
sys_thr_exit:
	mov rax, 431
	mov r10, rcx
	syscall
	jnc 1f
	neg rax
1:
	ret

	.globl sys_thr_new
sys_thr_new:
	mov rax, 455
	mov r10, rcx
	syscall
	jnc 1f
	neg rax
1:
	ret

	.globl sys_mmap
sys_mmap:
	mov rax, 477
	mov r10, rcx
	syscall
	jnc 1f
	neg rax
1:
	ret

	.globl sys_lseek
sys_lseek:
	mov rax, 478
	mov r10, rcx
	syscall
	jnc 1f
	neg rax
1:
	ret

	.globl sys_evf_open
sys_evf_open:
	mov rax, 540
	mov r10, rcx
	syscall
	jnc 1f
	neg rax
1:
	ret

	.globl sys_evf_close
sys_evf_close:
	mov rax, 541
	mov r10, rcx
	syscall
	jnc 1f
	neg rax
1:
	ret

	.globl sys_evf_cancel
sys_evf_cancel:
	mov rax, 546
	mov r10, rcx
	syscall
	jnc 1f
	neg rax
1:
	ret

	.globl sys_dynlib_dlsym
sys_dynlib_dlsym:
	mov rax, 591
	mov r10, rcx
	syscall
	jnc 1f
	neg rax
1:
	ret

	.globl sys_dynlib_load
sys_dynlib_load:
	mov rax, 594
	mov r10, rcx
	syscall
	jnc 1f
	neg rax
1:
	ret

	.section .note.GNU-stack,"",@progbits
