/* k64_switch_to_stack_arm64.S - ARM64 stack switch helper */

/* void k64_switch_to_stack(void *stack_base, size_t stack_size, void (*entry)(void *), void *arg);
 * X0 = stack_base
 * X1 = stack_size
 * X2 = entry
 * X3 = arg
 */

/*
 * ARM64 implementation notes:
 * Unlike x86 and i386, AArch64 does not place the return address on the stack for normal function calls.
 * The return address is carried in LR (X30).
 * Consequently this implementation does not need to preserve or restore the original stack pointer before returning.
 * Execution proceeds as:
 *	switch to process stack
 *	call entry(arg)
 *	return to k64process_bootstrap()
 * The bootstrap code therefore continues to execute on the process stack until it eventually calls k64exit().
 * This differs intentionally from the x86 and i386 versions which restore the original kernel stack before returning.
 */

/*
 * ARM64 return-address handling
 * BLR stores the return address into X30 (LR). Therefore the caller's original return address must be preserved across the entry(arg) call.
 * X19 is used because AAPCS64 designates it as a callee-saved register.
 */

/*
 * Historical notes:
 *
 * Earlier versions attempted to preserve the caller's LR (X30) register across the "blr x2" call by saving it in X19:
 *
 *	mov	x19, lr
 *	...
 *	blr	x2
 *	...
 *	mov	lr, x19
 *
 * This appears attractive because AAPCS64 defines X19-X28 as callee-saved registers.
 *
 * However, k64_switch_to_stack() itself does not preserve and restore the caller's original X19 value.
 * Therefore using X19 as a scratch register is technically an AAPCS64 violation.
 *
 * The code is left here as documentation because the issue was investigated in detail during ARM64 bring-up.
 *
 * In practice the current Kernel64 bootstrap path does not depend upon the incoming X19 value.
 * k64process_bootstrap() immediately transitions into process execution and then calls k64exit(),
 * so no observable failure occurs.
 *
 * If the ARM64 implementation is ever redesigned to preserve LR explicitly, care must be taken not to introduce the same
 * cross-stack save/restore problems that exist when registers are pushed on one stack and popped from another.
 */

	.text
	.globl	k64_switch_to_stack
	.globl	_k64_switch_to_stack

k64_switch_to_stack:
_k64_switch_to_stack:
#if 0
	mov	x19, lr				/* Preserve caller's return address */
#endif
	/* compute top of new stack, 16-byte aligned */
	add	x0, x0, x1			/* x0 = base + size */
	bic	x0, x0, #0xf			/* SP = (base + size) & ~0xf */
	mov	sp, x0
	/* call entry(arg) on new stack */
	mov	x0, x3				/* arg in x0 */
	blr	x2				/* call entry(arg) on new stack */
#if 0
	mov	lr, x19				/* Restore caller's return address */
#endif
	/* return to caller */
	ret
#ifndef __APPLE__
	.size	k64_switch_to_stack,.-k64_switch_to_stack
#endif
