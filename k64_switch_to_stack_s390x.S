/*
 * k64_switch_to_stack_s390x.S
 *
 * Kernel64 temporary stack switch for Linux s390x.
 *
 * void k64_switch_to_stack(void *stack_base, size_t stack_size, void (*entry)(void *), void *arg);
 *
 * Linux s390x ABI:
 *
 *   %r2  = stack_base
 *   %r3  = stack_size
 *   %r4  = entry
 *   %r5  = arg
 *
 *   %r14 = return address
 *   %r15 = stack pointer
 *
 * Operation:
 *
 *   1. Preserve caller's return address and stack pointer.
 *   2. Calculate the top of the process stack.
 *   3. Switch to the process stack.
 *   4. Allocate the ABI-required 160-byte call frame.
 *   5. Call entry(arg).
 *   6. Restore the original stack and return address.
 *   7. Return to k64process_bootstrap().
 *
 * Only volatile registers are used for temporary values.
 * No callee-saved general-purpose registers are modified.
 */

        .text
        .align  8

        .globl  k64_switch_to_stack
        .type   k64_switch_to_stack, @function

k64_switch_to_stack:

        /*
         * Save original return address and stack pointer.
         *
         * r0 and r1 are volatile registers.
         */

        lgr     %r0, %r14
        lgr     %r1, %r15

        /*
         * Calculate the top of the new process stack.
         *
         * r2 = stack_base + stack_size
         */

        agr     %r2, %r3

        /*
         * Align the stack pointer downward to 8 bytes.
         */

        nill    %r2, 0xfff8

        /*
         * Switch to the process stack.
         */

        lgr     %r15, %r2

        /*
         * Allocate 176 bytes:
         *
         *   160 bytes: standard s390x call frame
         *    16 bytes: saved original SP and return address
         *
         * The additional saved values are kept outside the
         * standard call-frame area.
         */

        aghi    %r15, -176

        /*
         * Preserve original context on the process stack.
         */

        stg     %r1, 160(%r15)
        stg     %r0, 168(%r15)

        /*
         * Call entry(arg).
         *
         * r2 = arg
         * r4 = entry function address
         */

        lgr     %r2, %r5

        basr    %r14, %r4

        /*
         * entry(arg) has returned.
         *
         * Restore original return address and stack pointer.
         *
         * Load the return address first, then restore SP.
         */

        lg      %r14, 168(%r15)
        lg      %r1, 160(%r15)

        lgr     %r15, %r1

        /*
         * Return to k64process_bootstrap() on its original stack.
         */

        br      %r14

        .size   k64_switch_to_stack, .-k64_switch_to_stack

        .section .note.GNU-stack,"",@progbits
