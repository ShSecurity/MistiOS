.section .multiboot,"a"
.align 4
.long 0x1BADB002, 0x00000003, -(0x1BADB002+3)
.section .text
.code32
.global _start
.extern kmain
_start:
 cli
 cld
 mov $stack_top,%esp
 lgdt gdt_ptr
 ljmp $0x08,$reload
reload:
 mov $0x10,%ax
 mov %ax,%ds
 mov %ax,%es
 mov %ax,%ss
 mov %ax,%fs
 mov %ax,%gs
 xor %ebp,%ebp
 call kmain
1: cli
 hlt
 jmp 1b
.align 8
gdt:
 .quad 0
 .quad 0x00cf9a000000ffff
 .quad 0x00cf92000000ffff
gdt_ptr:
 .word 23
 .long gdt
.global irq_timer, irq_yield, irq_fault
.extern schedule, fault
irq_timer:
 pusha
 push $1
 push %esp
 addl $4,(%esp)
 call schedule
 add $8,%esp
 mov %eax,%esp
 popa
 iret
irq_yield:
 pusha
 push $0
 push %esp
 addl $4,(%esp)
 call schedule
 add $8,%esp
 mov %eax,%esp
 popa
 iret
irq_fault:
 cli
 cld
 push %esp
 call fault
2: hlt
 jmp 2b
.section .bss
.align 16
stack_bottom: .skip 16384
stack_top:
.section .note.GNU-stack,"",@progbits
