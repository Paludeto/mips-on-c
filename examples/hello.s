# Hello World example for mips-on-c
.data
msg:    .asciiz "Hello from mips-on-c!\n"

.text
.globl main
main:
    li $v0, 4           # syscall 4: print string
    la $a0, msg
    syscall

    li $v0, 10          # syscall 10: exit
    syscall
