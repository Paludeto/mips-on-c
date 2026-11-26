# Recursive factorial (7! = 5040) using the stack ($sp) and $ra
.data
label_msg: .asciiz "7! = "
newline:   .asciiz "\n"

.text
.globl main
main:
    li $a0, 7
    jal factorial
    move $s0, $v0       # save result in $s0

    li $v0, 4
    la $a0, label_msg
    syscall

    li $v0, 1
    move $a0, $s0
    syscall

    li $v0, 4
    la $a0, newline
    syscall

    li $v0, 10
    syscall

factorial:
    addi $sp, $sp, -8
    sw $ra, 4($sp)
    sw $a0, 0($sp)

    li $t0, 1
    ble $a0, $t0, base_case

    addi $a0, $a0, -1
    jal factorial
    lw $a0, 0($sp)
    mul $v0, $a0, $v0
    j fact_done

base_case:
    li $v0, 1

fact_done:
    lw $ra, 4($sp)
    addi $sp, $sp, 8
    jr $ra
