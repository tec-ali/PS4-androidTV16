/*
 * start.S — entry point of the flat boot payload.
 *
 * The homebrew enabler's payload loader jumps to offset 0 of the binary,
 * so _start must be the very first byte (see link.ld). The loader gives us
 * a normal thread with a valid stack; we only realign it for the C ABI.
 *
 * Part of PS4 Android TV — (c) 2026 Ali, MIT licence.
 */
	.intel_syntax noprefix
	.section .text.entry, "ax"
	.globl _start
_start:
	push rbp
	mov rbp, rsp
	and rsp, -16
	call payload_main
	mov rsp, rbp
	pop rbp
	ret

	.section .note.GNU-stack,"",@progbits
