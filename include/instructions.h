#ifndef INSTRUCTIONS_H
#define INSTRUCTIONS_H

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief MIPS32 instruction format types.
 */
typedef enum InstructionType {
    R,
    I,
    J,
    P,       /* Pseudo-instruction (expanded to R/I/J during assembly) */
    UNKNOWN
} InstructionType;

/**
 * @brief Operand layout pattern used by the assembler and validator.
 */
typedef enum OperandPattern {
    OP_NONE,            /* syscall, nop */
    OP_RD_RS_RT,        /* add, sub, and, or, xor, nor, slt, sltu, addu, subu, mul */
    OP_RD_RT_SHAMT,     /* sll, srl, sra */
    OP_RD_RT_RS,        /* sllv, srlv, srav */
    OP_RS_RT,           /* mult, multu, div, divu */
    OP_RD,              /* mfhi, mflo */
    OP_RS,              /* jr, mthi, mtlo */
    OP_JALR,            /* jalr $rs  OR  jalr $rd, $rs */
    OP_RT_RS_IMM,       /* addi, addiu, slti, sltiu (signed imm) */
    OP_RT_RS_UIMM,      /* andi, ori, xori (unsigned 16-bit imm) */
    OP_RT_IMM,          /* lui, li */
    OP_RT_MEM,          /* lw, sw, lb, lbu, lh, lhu, sb, sh */
    OP_RS_RT_LABEL,     /* beq, bne, blt, bgt, ble, bge, bltu, bgtu, bleu, bgeu */
    OP_RS_LABEL,        /* blez, bgtz, bltz, bgez, beqz, bnez */
    OP_LABEL_OR_ADDR,   /* j, jal */
    OP_BRANCH_LABEL,    /* b */
    OP_RT_LABEL,        /* la */
    OP_RD_RS            /* move, not, neg, negu */
} OperandPattern;

/**
 * @brief Represents an assembled 32-bit MIPS32 instruction.
 */
typedef struct Instruction {
    uint8_t opcode;
    InstructionType type;

    union {
        struct {
            uint8_t rs;
            uint8_t rt;
            uint8_t rd;
            uint8_t shamt;
            uint8_t funct;
        } RType;

        struct {
            uint8_t rs;
            uint8_t rt;
            uint16_t imm;
        } IType;

        struct {
            uint32_t address; /* 26-bit word target address */
        } JType;
    } value;
} Instruction;

/**
 * @brief Metadata for a supported MIPS32 instruction or pseudo-instruction.
 */
typedef struct InstructionInfo {
    const char *name;
    InstructionType type;
    uint8_t opcode;
    uint8_t funct;       /* funct for R-type, or rt selector for REGIMM (opcode 0x01) */
    uint8_t min_ops;
    uint8_t max_ops;
    OperandPattern pattern;
} InstructionInfo;

typedef void (*InstructionHandler)(Instruction);

/* Separate jump tables avoid opcode/funct collisions (e.g., jr 0x08 vs addi 0x08) */
extern InstructionHandler r_jump_table[64];
extern InstructionHandler op_jump_table[64];

/**
 * @brief Case-insensitive lookup of an instruction or pseudo-instruction by mnemonic.
 */
const InstructionInfo *find_instruction(const char *name);

#endif /* INSTRUCTIONS_H */
