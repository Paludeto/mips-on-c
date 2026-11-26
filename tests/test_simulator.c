#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "encoder.h"
#include "executors.h"
#include "label.h"
#include "memory.h"
#include "parser.h"
#include "register.h"

static int tests_run = 0;
static int tests_passed = 0;

#define RUN_TEST(fn)                                     \
    do {                                                 \
        tests_run++;                                     \
        fn();                                            \
        tests_passed++;                                  \
        printf("[PASS] %s\n", #fn);                      \
    } while (0)

#define ASSERT_TRUE(cond)                                                            \
    do {                                                                             \
        if (!(cond)) {                                                               \
            fprintf(stderr, "[FAIL] %s:%d: %s\n", __FILE__, __LINE__, #cond);        \
            assert(cond);                                                            \
        }                                                                            \
    } while (0)

static void test_arithmetic_and_zero_protection(void) {
    const char *prog =
        ".text\n"
        "addi $t0, $zero, 15\n"
        "addi $t1, $zero, -5\n"
        "add  $t2, $t0, $t1\n"       /* 10 */
        "sub  $t3, $t0, $t1\n"       /* 20 */
        "addi $zero, $t0, 99\n"      /* must remain 0 */
        "add  $zero, $t2, $t3\n"     /* must remain 0 */
        "mul  $t4, $t2, $t3\n"       /* 200 */
        "li   $t5, 0x12345678\n"     /* 32-bit li */
        "li   $t6, 40000\n"          /* unsigned 16-bit li */
        "li   $t7, -1234\n"          /* signed 16-bit li */
        "neg  $s0, $t2\n"            /* -10 */
        "move $s1, $t4\n"            /* 200 */
        "li $v0, 10\n"
        "syscall\n"
        "addi $s2, $zero, 777\n";    /* must NOT execute after syscall 10 */

    ASSERT_TRUE(parse_string(prog) == 0);
    ASSERT_TRUE(execute_instructions());
    ASSERT_TRUE(sim_state.halted);
    ASSERT_TRUE(get_register(get_register_index("$zero")) == 0);
    ASSERT_TRUE(get_register(get_register_index("$t0")) == 15);
    ASSERT_TRUE(get_register(get_register_index("$t1")) == -5);
    ASSERT_TRUE(get_register(get_register_index("$t2")) == 10);
    ASSERT_TRUE(get_register(get_register_index("$t3")) == 20);
    ASSERT_TRUE(get_register(get_register_index("$t4")) == 200);
    ASSERT_TRUE(get_register(get_register_index("$t5")) == 0x12345678);
    ASSERT_TRUE(get_register(get_register_index("$t6")) == 40000);
    ASSERT_TRUE(get_register(get_register_index("$t7")) == -1234);
    ASSERT_TRUE(get_register(get_register_index("$s0")) == -10);
    ASSERT_TRUE(get_register(get_register_index("$s1")) == 200);
    ASSERT_TRUE(get_register(get_register_index("$s2")) == 0);
}

static void test_bitwise_shifts_and_comparisons(void) {
    const char *prog =
        ".text\n"
        "li   $t0, 0x00FF\n"
        "andi $t1, $t0, 0x0F\n"      /* 0x0F */
        "ori  $t2, $t1, 0xF0\n"      /* 0xFF */
        "xori $t3, $t2, 0xAA\n"      /* 0x55 */
        "not  $t4, $zero\n"          /* -1 (0xFFFFFFFF) */
        "sll  $t5, $t1, 4\n"         /* 0xF0 */
        "srl  $t6, $t4, 24\n"        /* 0x000000FF = 255 */
        "sra  $t7, $t4, 24\n"        /* 0xFFFFFFFF = -1 */
        "li   $s0, 3\n"
        "sllv $s1, $t1, $s0\n"       /* 0x0F << 3 = 120 */
        "slt  $s2, $t4, $zero\n"     /* -1 < 0 -> 1 */
        "sltu $s3, $t4, $zero\n"     /* 0xFFFFFFFF < 0 -> 0 */
        "slti $s4, $t4, 0\n"         /* -1 < 0 -> 1 */
        "slti $s5, $t1, -1\n"        /* 15 < -1 -> 0 */
        "li   $v0, 10\n"
        "syscall\n";

    ASSERT_TRUE(parse_string(prog) == 0);
    ASSERT_TRUE(execute_instructions());
    ASSERT_TRUE(get_register(get_register_index("$t1")) == 0x0F);
    ASSERT_TRUE(get_register(get_register_index("$t2")) == 0xFF);
    ASSERT_TRUE(get_register(get_register_index("$t3")) == 0x55);
    ASSERT_TRUE(get_register(get_register_index("$t4")) == -1);
    ASSERT_TRUE(get_register(get_register_index("$t5")) == 0xF0);
    ASSERT_TRUE(get_register(get_register_index("$t6")) == 0xFF);
    ASSERT_TRUE(get_register(get_register_index("$t7")) == -1);
    ASSERT_TRUE(get_register(get_register_index("$s1")) == 120);
    ASSERT_TRUE(get_register(get_register_index("$s2")) == 1);
    ASSERT_TRUE(get_register(get_register_index("$s3")) == 0);
    ASSERT_TRUE(get_register(get_register_index("$s4")) == 1);
    ASSERT_TRUE(get_register(get_register_index("$s5")) == 0);
}

static void test_mult_div_hi_lo(void) {
    const char *prog =
        ".text\n"
        "li   $t0, 100000\n"
        "li   $t1, 100000\n"
        "mult $t0, $t1\n"            /* 10^10 = 0x00000002_540BE400 */
        "mfhi $s0\n"                 /* 2 */
        "mflo $s1\n"                 /* 0x540BE400 */
        "li   $t2, -23\n"
        "li   $t3, 5\n"
        "div  $t2, $t3\n"            /* LO = -4, HI = -3 */
        "mflo $s2\n"
        "mfhi $s3\n"
        "li   $v0, 10\n"
        "syscall\n";

    ASSERT_TRUE(parse_string(prog) == 0);
    ASSERT_TRUE(execute_instructions());
    ASSERT_TRUE(get_register(get_register_index("$s0")) == 2);
    ASSERT_TRUE((uint32_t)get_register(get_register_index("$s1")) == 0x540BE400u);
    ASSERT_TRUE(get_register(get_register_index("$s2")) == -4);
    ASSERT_TRUE(get_register(get_register_index("$s3")) == -3);
}

static void test_memory_and_data_directives(void) {
    const char *prog =
        ".data\n"
        "greeting:\n"
        "    .asciiz \"A#B\\n\"\n"   /* 5 bytes: 'A','#','B','\n','\0' */
        "num:\n"
        "    .word 0x11223344, -99\n" /* auto-aligned to 4 bytes! */
        "halfs: .half -2, 0x8001\n"
        "bytes: .byte -1, 'Z'\n"
        ".align 2\n"
        "buf:   .space 8\n"
        ".text\n"
        "la  $t0, greeting\n"
        "lbu $s0, 1($t0)\n"          /* '#' = 35 */
        "lbu $s1, 3($t0)\n"          /* '\n' = 10 */
        "la  $t1, num\n"
        "lw  $s2, 0($t1)\n"          /* 0x11223344 */
        "lw  $s3, 4($t1)\n"          /* -99 */
        "lbu $s4, ($t1)\n"           /* big-endian MSB = 0x11 */
        "la  $t2, halfs\n"
        "lh  $s5, 0($t2)\n"          /* -2 */
        "lhu $s6, 2($t2)\n"          /* 0x8001 = 32769 */
        "la  $t3, bytes\n"
        "lb  $s7, 0($t3)\n"          /* -1 */
        "lbu $t8, 1($t3)\n"          /* 'Z' = 90 */
        "la  $t4, buf\n"
        "li  $t5, 0xCAFEBABE\n"
        "sw  $t5, 0($t4)\n"
        "lw  $t9, 0($t4)\n"
        "li  $v0, 10\n"
        "syscall\n";

    ASSERT_TRUE(parse_string(prog) == 0);
    ASSERT_TRUE(execute_instructions());
    ASSERT_TRUE(get_register(get_register_index("$s0")) == '#');
    ASSERT_TRUE(get_register(get_register_index("$s1")) == '\n');
    ASSERT_TRUE(get_register(get_register_index("$s2")) == 0x11223344);
    ASSERT_TRUE(get_register(get_register_index("$s3")) == -99);
    ASSERT_TRUE(get_register(get_register_index("$s4")) == 0x11);
    ASSERT_TRUE(get_register(get_register_index("$s5")) == -2);
    ASSERT_TRUE(get_register(get_register_index("$s6")) == 0x8001);
    ASSERT_TRUE(get_register(get_register_index("$s7")) == -1);
    ASSERT_TRUE(get_register(get_register_index("$t8")) == 'Z');
    ASSERT_TRUE((uint32_t)get_register(get_register_index("$t9")) == 0xCAFEBABEu);
}

static void test_branches_loops_and_recursion(void) {
    const char *prog =
        ".text\n"
        "li  $a0, 6\n"
        "jal fact\n"
        "move $s0, $v0\n"            /* 6! = 720 */
        "li  $v0, 17\n"
        "li  $a0, 42\n"
        "syscall\n"
        "fact:\n"
        "addi $sp, $sp, -8\n"
        "sw   $ra, 4($sp)\n"
        "sw   $a0, 0($sp)\n"
        "li   $t0, 1\n"
        "ble  $a0, $t0, fact_base\n"
        "addi $a0, $a0, -1\n"
        "jal  fact\n"
        "lw   $a0, 0($sp)\n"
        "mul  $v0, $a0, $v0\n"
        "b    fact_ret\n"
        "fact_base:\n"
        "li   $v0, 1\n"
        "fact_ret:\n"
        "lw   $ra, 4($sp)\n"
        "addi $sp, $sp, 8\n"
        "jr   $ra\n";

    ASSERT_TRUE(parse_string(prog) == 0);
    ASSERT_TRUE(execute_instructions());
    ASSERT_TRUE(get_register(get_register_index("$s0")) == 720);
    ASSERT_TRUE(get_register(REG_SP) == (int32_t)STACK_INIT_ADDR);
    ASSERT_TRUE(sim_state.exit_code == 42);
}

static void test_exact_mips32_encoding(void) {
    const char *prog =
        ".text\n"
        "add  $t0, $s1, $s2\n"       /* R: op=0 rs=17 rt=18 rd=8 sh=0 fn=0x20 -> 0x02324020 */
        "addi $t0, $t1, -1\n"        /* I: op=8 rs=9 rt=8 imm=0xFFFF -> 0x2128FFFF */
        "lw   $t0, 4($sp)\n"         /* I: op=0x23 rs=29 rt=8 imm=4 -> 0x8FA80004 */
        "nop\n"                      /* R: 0x00000000 */
        "start:\n"
        "beq  $t0, $t1, start\n"     /* offset = -1 (0xFFFF): op=4 rs=8 rt=9 imm=0xFFFF -> 0x1109FFFF */
        "j    start\n";              /* start is 0x00400010 -> word addr 0x00100004 -> 0x08100004 */

    ASSERT_TRUE(parse_string(prog) == 0);
    ASSERT_TRUE(instruction_count == 6);
    ASSERT_TRUE(encode_instruction(inst_memory[0]) == 0x02324020u);
    ASSERT_TRUE(encode_instruction(inst_memory[1]) == 0x2128FFFFu);
    ASSERT_TRUE(encode_instruction(inst_memory[2]) == 0x8FA80004u);
    ASSERT_TRUE(encode_instruction(inst_memory[3]) == 0x00000000u);
    ASSERT_TRUE(encode_instruction(inst_memory[4]) == 0x1109FFFFu);
    ASSERT_TRUE(encode_instruction(inst_memory[5]) == 0x08100004u);
}

static void test_error_handling(void) {
    /* Unknown instruction */
    ASSERT_TRUE(parse_string(".text\nfoobar $t0, $t1\n") != 0);

    /* Undefined label */
    ASSERT_TRUE(parse_string(".text\nj nowhere\n") != 0);

    /* Duplicate label */
    ASSERT_TRUE(parse_string(".text\ndup:\nnop\ndup:\nnop\n") != 0);

    /* Bad immediate range for sll shamt */
    ASSERT_TRUE(parse_string(".text\nsll $t0, $t1, 32\n") != 0);

    /* Division by zero -> clean runtime_error (no crash) */
    ASSERT_TRUE(parse_string(".text\nli $t0, 10\nli $t1, 0\ndiv $t0, $t1\n") == 0);
    ASSERT_TRUE(!execute_instructions());
    ASSERT_TRUE(sim_state.runtime_error);

    /* Infinite loop caught by max_instructions */
    sim_state.max_instructions = 1000;
    ASSERT_TRUE(parse_string(".text\nloop: j loop\n") == 0);
    ASSERT_TRUE(!execute_instructions());
    ASSERT_TRUE(sim_state.runtime_error);
    ASSERT_TRUE(sim_state.instructions_executed == 1000);
    sim_state.max_instructions = DEFAULT_MAX_INSTRUCTIONS;
}

static void test_example_files(void) {
    ASSERT_TRUE(parse_file("examples/factorial.s") == 0);
    ASSERT_TRUE(execute_instructions());
    ASSERT_TRUE(get_register(get_register_index("$s0")) == 5040);

    ASSERT_TRUE(parse_file("examples/array_sum.s") == 0);
    ASSERT_TRUE(execute_instructions());
    uint32_t res_addr = 0;
    int32_t res_val = 0;
    ASSERT_TRUE(find_label_address("result", &res_addr));
    ASSERT_TRUE(load_word_from_memory(res_addr, &res_val));
    ASSERT_TRUE(res_val == 100);

    ASSERT_TRUE(parse_file("examples/fibonacci.s") == 0);
    ASSERT_TRUE(execute_instructions());
    ASSERT_TRUE(get_register(get_register_index("$s0")) == 55);

    ASSERT_TRUE(parse_file("examples/hello.s") == 0);
    ASSERT_TRUE(execute_instructions());
}

int main(void) {
    RUN_TEST(test_arithmetic_and_zero_protection);
    RUN_TEST(test_bitwise_shifts_and_comparisons);
    RUN_TEST(test_mult_div_hi_lo);
    RUN_TEST(test_memory_and_data_directives);
    RUN_TEST(test_branches_loops_and_recursion);
    RUN_TEST(test_exact_mips32_encoding);
    RUN_TEST(test_error_handling);
    RUN_TEST(test_example_files);

    printf("\nAll %d/%d tests passed!\n", tests_passed, tests_run);
    return 0;
}
