.text

# table is ordered in the order macros are invoked, so don't loose track!

# vectors where the CPU doesn't push an error code
.macro ISR num

.text
1:
    pushq $0
    pushq $\num
    jmp isr_common
.pushsection .rodata
    .quad 1b
.popsection

.endm

# vectors where the CPU does push an error code
.macro ISR_ERR num

.text
1:
    pushq $\num
    jmp isr_common
.pushsection .rodata
    .quad 1b
.popsection

.endm

.section .rodata
.global ISR_TABLE
.balign 8
ISR_TABLE:

# CPU exceptions
    ISR       0   # divide error
    ISR       1   # debug
    ISR       2   # nmi
    ISR       3   # breakpoint
    ISR       4   # overflow
    ISR       5   # bound range
    ISR       6   # invalid opcode
    ISR       7   # device not available
    ISR_ERR   8   # double fault
    ISR       9
    ISR_ERR  10   # invalid tss
    ISR_ERR  11   # segment not present
    ISR_ERR  12   # stack fault
    ISR_ERR  13   # general protection
    ISR_ERR  14   # page fault
    ISR      15
    ISR      16   # x87 error
    ISR_ERR  17   # alignment check
    ISR      18   # machine check
    ISR      19   # simd error
    ISR      20   # virtualization
    ISR_ERR  21   # control protection
    ISR      22
    ISR      23
    ISR      24
    ISR      25
    ISR      26
    ISR      27
    ISR      28
    ISR_ERR  29   # vmm communication
    ISR_ERR  30   # security
    ISR      31

# IRQs / software interrupts
.set vector, 32
.rept 224
    ISR vector
    .set vector, vector + 1
.endr

.text

isr_common:
    pushq %rax
    pushq %rbx
    pushq %rcx
    pushq %rdx
    pushq %rsi
    pushq %rdi
    pushq %rbp
    pushq %r8
    pushq %r9
    pushq %r10
    pushq %r11
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15
    cld
    movq %rsp, %rdi
    call isrHandler
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %r11
    popq %r10
    popq %r9
    popq %r8
    popq %rbp
    popq %rdi
    popq %rsi
    popq %rdx
    popq %rcx
    popq %rbx
    popq %rax
    addq $16, %rsp  # drop vector and error code
    iretq
