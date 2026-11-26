#include <ctype.h>
#include <stddef.h>

#include "executors.h"
#include "instructions.h"

static bool iequals(const char *a, const char *b) {
    if (a == NULL || b == NULL) {
        return false;
    }
    while (*a != '\0' && *b != '\0') {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
            return false;
        }
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

static const InstructionInfo instruction_table[] = {
    /* R-Type arithmetic & logic (opcode = 0x00) */
    {"add",     R, 0x00, 0x20, 3, 3, OP_RD_RS_RT},
    {"addu",    R, 0x00, 0x21, 3, 3, OP_RD_RS_RT},
    {"sub",     R, 0x00, 0x22, 3, 3, OP_RD_RS_RT},
    {"subu",    R, 0x00, 0x23, 3, 3, OP_RD_RS_RT},
    {"and",     R, 0x00, 0x24, 3, 3, OP_RD_RS_RT},
    {"or",      R, 0x00, 0x25, 3, 3, OP_RD_RS_RT},
    {"xor",     R, 0x00, 0x26, 3, 3, OP_RD_RS_RT},
    {"nor",     R, 0x00, 0x27, 3, 3, OP_RD_RS_RT},
    {"slt",     R, 0x00, 0x2A, 3, 3, OP_RD_RS_RT},
    {"sltu",    R, 0x00, 0x2B, 3, 3, OP_RD_RS_RT},

    /* R-Type shifts */
    {"sll",     R, 0x00, 0x00, 3, 3, OP_RD_RT_SHAMT},
    {"srl",     R, 0x00, 0x02, 3, 3, OP_RD_RT_SHAMT},
    {"sra",     R, 0x00, 0x03, 3, 3, OP_RD_RT_SHAMT},
    {"sllv",    R, 0x00, 0x04, 3, 3, OP_RD_RT_RS},
    {"srlv",    R, 0x00, 0x06, 3, 3, OP_RD_RT_RS},
    {"srav",    R, 0x00, 0x07, 3, 3, OP_RD_RT_RS},

    /* R-Type multiply/divide & HI/LO */
    {"mult",    R, 0x00, 0x18, 2, 2, OP_RS_RT},
    {"multu",   R, 0x00, 0x19, 2, 2, OP_RS_RT},
    {"div",     R, 0x00, 0x1A, 2, 2, OP_RS_RT},
    {"divu",    R, 0x00, 0x1B, 2, 2, OP_RS_RT},
    {"mfhi",    R, 0x00, 0x10, 1, 1, OP_RD},
    {"mthi",    R, 0x00, 0x11, 1, 1, OP_RS},
    {"mflo",    R, 0x00, 0x12, 1, 1, OP_RD},
    {"mtlo",    R, 0x00, 0x13, 1, 1, OP_RS},

    /* R-Type jumps & system */
    {"jr",      R, 0x00, 0x08, 1, 1, OP_RS},
    {"jalr",    R, 0x00, 0x09, 1, 2, OP_JALR},
    {"syscall", R, 0x00, 0x0C, 0, 0, OP_NONE},

    /* SPECIAL2 R-Type (MIPS32 3-operand multiply) */
    {"mul",     R, 0x1C, 0x02, 3, 3, OP_RD_RS_RT},

    /* I-Type arithmetic & logic */
    {"addi",    I, 0x08, 0x00, 3, 3, OP_RT_RS_IMM},
    {"addiu",   I, 0x09, 0x00, 3, 3, OP_RT_RS_IMM},
    {"slti",    I, 0x0A, 0x00, 3, 3, OP_RT_RS_IMM},
    {"sltiu",   I, 0x0B, 0x00, 3, 3, OP_RT_RS_IMM},
    {"andi",    I, 0x0C, 0x00, 3, 3, OP_RT_RS_UIMM},
    {"ori",     I, 0x0D, 0x00, 3, 3, OP_RT_RS_UIMM},
    {"xori",    I, 0x0E, 0x00, 3, 3, OP_RT_RS_UIMM},
    {"lui",     I, 0x0F, 0x00, 2, 2, OP_RT_IMM},

    /* I-Type branches */
    {"beq",     I, 0x04, 0x00, 3, 3, OP_RS_RT_LABEL},
    {"bne",     I, 0x05, 0x00, 3, 3, OP_RS_RT_LABEL},
    {"blez",    I, 0x06, 0x00, 2, 2, OP_RS_LABEL},
    {"bgtz",    I, 0x07, 0x00, 2, 2, OP_RS_LABEL},
    {"bltz",    I, 0x01, 0x00, 2, 2, OP_RS_LABEL},
    {"bgez",    I, 0x01, 0x01, 2, 2, OP_RS_LABEL},

    /* I-Type memory access */
    {"lb",      I, 0x20, 0x00, 2, 2, OP_RT_MEM},
    {"lh",      I, 0x21, 0x00, 2, 2, OP_RT_MEM},
    {"lw",      I, 0x23, 0x00, 2, 2, OP_RT_MEM},
    {"lbu",     I, 0x24, 0x00, 2, 2, OP_RT_MEM},
    {"lhu",     I, 0x25, 0x00, 2, 2, OP_RT_MEM},
    {"sb",      I, 0x28, 0x00, 2, 2, OP_RT_MEM},
    {"sh",      I, 0x29, 0x00, 2, 2, OP_RT_MEM},
    {"sw",      I, 0x2B, 0x00, 2, 2, OP_RT_MEM},

    /* J-Type jumps */
    {"j",       J, 0x02, 0x00, 1, 1, OP_LABEL_OR_ADDR},
    {"jal",     J, 0x03, 0x00, 1, 1, OP_LABEL_OR_ADDR},

    /* Pseudo-instructions (expanded into real MIPS32 instructions at assembly time) */
    {"nop",     P, 0x00, 0x00, 0, 0, OP_NONE},
    {"move",    P, 0x00, 0x00, 2, 2, OP_RD_RS},
    {"not",     P, 0x00, 0x00, 2, 2, OP_RD_RS},
    {"neg",     P, 0x00, 0x00, 2, 2, OP_RD_RS},
    {"negu",    P, 0x00, 0x00, 2, 2, OP_RD_RS},
    {"li",      P, 0x00, 0x00, 2, 2, OP_RT_IMM},
    {"la",      P, 0x00, 0x00, 2, 2, OP_RT_LABEL},
    {"b",       P, 0x00, 0x00, 1, 1, OP_BRANCH_LABEL},
    {"beqz",    P, 0x00, 0x00, 2, 2, OP_RS_LABEL},
    {"bnez",    P, 0x00, 0x00, 2, 2, OP_RS_LABEL},
    {"blt",     P, 0x00, 0x00, 3, 3, OP_RS_RT_LABEL},
    {"bgt",     P, 0x00, 0x00, 3, 3, OP_RS_RT_LABEL},
    {"ble",     P, 0x00, 0x00, 3, 3, OP_RS_RT_LABEL},
    {"bge",     P, 0x00, 0x00, 3, 3, OP_RS_RT_LABEL},
    {"bltu",    P, 0x00, 0x00, 3, 3, OP_RS_RT_LABEL},
    {"bgtu",    P, 0x00, 0x00, 3, 3, OP_RS_RT_LABEL},
    {"bleu",    P, 0x00, 0x00, 3, 3, OP_RS_RT_LABEL},
    {"bgeu",    P, 0x00, 0x00, 3, 3, OP_RS_RT_LABEL},

    {NULL, UNKNOWN, 0x00, 0x00, 0, 0, OP_NONE}
};

InstructionHandler r_jump_table[64] = {
    [0x00] = execute_sll,
    [0x02] = execute_srl,
    [0x03] = execute_sra,
    [0x04] = execute_sllv,
    [0x06] = execute_srlv,
    [0x07] = execute_srav,
    [0x08] = execute_jr,
    [0x09] = execute_jalr,
    [0x0C] = execute_syscall,
    [0x10] = execute_mfhi,
    [0x11] = execute_mthi,
    [0x12] = execute_mflo,
    [0x13] = execute_mtlo,
    [0x18] = execute_mult,
    [0x19] = execute_multu,
    [0x1A] = execute_div,
    [0x1B] = execute_divu,
    [0x20] = execute_add,
    [0x21] = execute_addu,
    [0x22] = execute_sub,
    [0x23] = execute_subu,
    [0x24] = execute_and,
    [0x25] = execute_or,
    [0x26] = execute_xor,
    [0x27] = execute_nor,
    [0x2A] = execute_slt,
    [0x2B] = execute_sltu
};

InstructionHandler op_jump_table[64] = {
    [0x01] = execute_regimm,
    [0x02] = execute_j,
    [0x03] = execute_jal,
    [0x04] = execute_beq,
    [0x05] = execute_bne,
    [0x06] = execute_blez,
    [0x07] = execute_bgtz,
    [0x08] = execute_addi,
    [0x09] = execute_addiu,
    [0x0A] = execute_slti,
    [0x0B] = execute_sltiu,
    [0x0C] = execute_andi,
    [0x0D] = execute_ori,
    [0x0E] = execute_xori,
    [0x0F] = execute_lui,
    [0x1C] = execute_mul,
    [0x20] = execute_lb,
    [0x21] = execute_lh,
    [0x23] = execute_lw,
    [0x24] = execute_lbu,
    [0x25] = execute_lhu,
    [0x28] = execute_sb,
    [0x29] = execute_sh,
    [0x2B] = execute_sw
};

const InstructionInfo *find_instruction(const char *name) {
    if (name == NULL) {
        return NULL;
    }
    for (size_t i = 0; instruction_table[i].name != NULL; i++) {
        if (iequals(name, instruction_table[i].name)) {
            return &instruction_table[i];
        }
    }
    return NULL;
}
