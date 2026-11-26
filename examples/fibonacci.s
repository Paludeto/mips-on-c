# Prints the first 10 Fibonacci numbers (0, 1, 1, 2, 3, 5, 8, 13, 21, 34)
.data
header: .asciiz "Fibonacci(0..9): "
sep:    .asciiz " "
nl:     .asciiz "\n"

.text
.globl main
main:
    li $v0, 4
    la $a0, header
    syscall

    li $s0, 0           # a = 0
    li $s1, 1           # b = 1
    li $s2, 10          # count = 10
    li $s3, 0           # i = 0

fib_loop:
    bge $s3, $s2, fib_done

    li $v0, 1
    move $a0, $s0
    syscall

    li $v0, 4
    la $a0, sep
    syscall

    add $t0, $s0, $s1   # next = a + b
    move $s0, $s1       # a = b
    move $s1, $t0       # b = next

    addi $s3, $s3, 1
    j fib_loop

fib_done:
    li $v0, 4
    la $a0, nl
    syscall

    li $v0, 10
    syscall
