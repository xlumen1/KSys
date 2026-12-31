.section .text

.global gdtFlush
.type gdtFlush, @function
gdtFlush:
    lgdt (%rdi)
    movw $0x10, %ax
    movw %ax, %ds
    movw %ax, %es
    movw %ax, %fs
    movw %ax, %gs
    movw %ax, %ss

    popq %rax
    pushq $0x08
    pushq %rax
    lretq
