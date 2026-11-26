# Sums an array of integers stored in .data and stores the result back to memory
.data
arr:    .word 10, 25, -5, 40, 30
count:  .word 5
result: .word 0
msg:    .asciiz "Array sum = "
nl:     .asciiz "\n"

.text
.globl main
main:
    la $t0, arr         # pointer to array
    la $t1, count
    lw $t1, 0($t1)      # remaining elements
    li $t2, 0           # accumulator

sum_loop:
    beqz $t1, sum_done
    lw $t3, 0($t0)
    add $t2, $t2, $t3
    addi $t0, $t0, 4
    addi $t1, $t1, -1
    j sum_loop

sum_done:
    la $t4, result
    sw $t2, 0($t4)

    li $v0, 4
    la $a0, msg
    syscall

    li $v0, 1
    move $a0, $t2
    syscall

    li $v0, 4
    la $a0, nl
    syscall

    li $v0, 10
    syscall
