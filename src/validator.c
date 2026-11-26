#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "label.h"
#include "memory.h"
#include "register.h"
#include "validator.h"

static bool str_iequals(const char *a, const char *b) {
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

static bool emit_instruction(Instruction inst, int line_num) {
    if (!store_instruction_to_memory(instruction_count, inst)) {
        fprintf(stderr, "Error (line %d): Failed to store instruction in memory\n", line_num);
        return false;
    }
    instruction_count++;
    return true;
}

static Instruction make_r(uint8_t opcode, uint8_t rs, uint8_t rt, uint8_t rd, uint8_t shamt, uint8_t funct) {
    Instruction inst;
    memset(&inst, 0, sizeof(inst));
    inst.opcode = opcode;
    inst.type = R;
    inst.value.RType.rs = rs;
    inst.value.RType.rt = rt;
    inst.value.RType.rd = rd;
    inst.value.RType.shamt = shamt;
    inst.value.RType.funct = funct;
    return inst;
}

static Instruction make_i(uint8_t opcode, uint8_t rs, uint8_t rt, uint16_t imm) {
    Instruction inst;
    memset(&inst, 0, sizeof(inst));
    inst.opcode = opcode;
    inst.type = I;
    inst.value.IType.rs = rs;
    inst.value.IType.rt = rt;
    inst.value.IType.imm = imm;
    return inst;
}

static Instruction make_j(uint8_t opcode, uint32_t word_addr) {
    Instruction inst;
    memset(&inst, 0, sizeof(inst));
    inst.opcode = opcode;
    inst.type = J;
    inst.value.JType.address = word_addr & 0x03FFFFFFu;
    return inst;
}

/* ==================== Parsing Helpers ==================== */

static bool decode_escape_char(char c, char *out) {
    switch (c) {
        case 'n':  *out = '\n'; return true;
        case 't':  *out = '\t'; return true;
        case 'r':  *out = '\r'; return true;
        case '0':  *out = '\0'; return true;
        case '\\': *out = '\\'; return true;
        case '"':  *out = '"';  return true;
        case '\'': *out = '\''; return true;
        default:   return false;
    }
}

bool parse_immediate(const char *token, int64_t *out_val) {
    if (token == NULL || token[0] == '\0') {
        return false;
    }

    /* Character literal: 'A' or '\n' */
    if (token[0] == '\'') {
        size_t len = strlen(token);
        if (len == 3 && token[2] == '\'') {
            if (out_val != NULL) {
                *out_val = (unsigned char)token[1];
            }
            return true;
        }
        if (len == 4 && token[1] == '\\' && token[3] == '\'') {
            char ch = 0;
            if (!decode_escape_char(token[2], &ch)) {
                return false;
            }
            if (out_val != NULL) {
                *out_val = (unsigned char)ch;
            }
            return true;
        }
        return false;
    }

    const char *p = token;
    bool negative = false;
    if (*p == '-') {
        negative = true;
        p++;
    } else if (*p == '+') {
        p++;
    }

    if (*p == '\0') {
        return false;
    }

    int base = 10;
    if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) {
        base = 16;
        p += 2;
        if (*p == '\0') {
            return false;
        }
    } else if (p[0] == '0' && (p[1] == 'b' || p[1] == 'B')) {
        base = 2;
        p += 2;
        if (*p == '\0') {
            return false;
        }
    }

    errno = 0;
    char *endptr = NULL;
    unsigned long long mag = strtoull(p, &endptr, base);
    if (errno == ERANGE || endptr == p || *endptr != '\0') {
        return false;
    }

    int64_t val = 0;
    if (negative) {
        if (mag > (unsigned long long)INT64_MAX + 1ULL) {
            return false;
        }
        val = (mag == (unsigned long long)INT64_MAX + 1ULL) ? INT64_MIN : -(int64_t)mag;
    } else {
        if (mag > (unsigned long long)INT64_MAX) {
            return false;
        }
        val = (int64_t)mag;
    }

    if (out_val != NULL) {
        *out_val = val;
    }
    return true;
}

bool parse_mem_operand(const char *operand, int *out_reg, int16_t *out_offset) {
    if (operand == NULL) {
        return false;
    }

    const char *open_paren = strchr(operand, '(');
    const char *close_paren = strchr(operand, ')');
    if (open_paren == NULL || close_paren == NULL) {
        return false;
    }
    if (close_paren <= open_paren + 1 || close_paren[1] != '\0') {
        return false;
    }

    /* Extract register inside parentheses */
    size_t reg_len = (size_t)(close_paren - open_paren - 1);
    if (reg_len >= 16) {
        return false;
    }
    char reg_buf[16];
    memcpy(reg_buf, open_paren + 1, reg_len);
    reg_buf[reg_len] = '\0';

    int reg_idx = get_register_index(reg_buf);
    if (reg_idx < 0) {
        return false;
    }

    /* Extract optional offset before '(' */
    size_t offset_len = (size_t)(open_paren - operand);
    int64_t offset_val = 0;
    if (offset_len > 0) {
        if (offset_len >= 32) {
            return false;
        }
        char offset_buf[32];
        memcpy(offset_buf, operand, offset_len);
        offset_buf[offset_len] = '\0';

        if (!parse_immediate(offset_buf, &offset_val)) {
            return false;
        }
        if (offset_val < -32768 || offset_val > 32767) {
            return false;
        }
    }

    if (out_reg != NULL) {
        *out_reg = reg_idx;
    }
    if (out_offset != NULL) {
        *out_offset = (int16_t)offset_val;
    }
    return true;
}

bool is_register(const char *token) {
    return get_register_index(token) >= 0;
}

bool is_immediate(const char *token) {
    return parse_immediate(token, NULL);
}

bool is_address(const char *token) {
    return parse_mem_operand(token, NULL, NULL);
}

bool is_label(const char *token) {
    if (token == NULL || token[0] == '\0') {
        return false;
    }
    if (!isalpha((unsigned char)token[0]) && token[0] != '_') {
        return false;
    }
    for (const char *p = token + 1; *p != '\0'; p++) {
        if (!isalnum((unsigned char)*p) && *p != '_' && *p != '.') {
            return false;
        }
    }
    return true;
}

bool is_data_field(const char *token) {
    return str_iequals(token, ".data") || str_iequals(token, ".data:");
}

bool is_text_field(const char *token) {
    return str_iequals(token, ".text") || str_iequals(token, ".text:");
}

bool is_ignored_directive(const char *token) {
    return str_iequals(token, ".globl") ||
           str_iequals(token, ".global") ||
           str_iequals(token, ".extern");
}

bool is_directive(const char *token) {
    static const char *const directives[] = {
        ".word", ".half", ".byte", ".space", ".ascii", ".asciiz", ".align", NULL
    };
    for (size_t i = 0; directives[i] != NULL; i++) {
        if (str_iequals(token, directives[i])) {
            return true;
        }
    }
    return false;
}

/* ==================== Expansion Size Calculation ==================== */

uint32_t get_expanded_instruction_count(const char *instruction, char **operands, int operand_count) {
    const InstructionInfo *info = find_instruction(instruction);
    if (info == NULL) {
        return 0;
    }

    if (info->type != P) {
        return 1;
    }

    if (str_iequals(info->name, "li")) {
        int64_t imm = 0;
        if (operand_count >= 2 && parse_immediate(operands[1], &imm)) {
            if (imm >= -32768 && imm <= 65535) {
                return 1;
            }
        }
        return 2;
    }

    if (str_iequals(info->name, "la") ||
        str_iequals(info->name, "blt") || str_iequals(info->name, "bgt") ||
        str_iequals(info->name, "ble") || str_iequals(info->name, "bge") ||
        str_iequals(info->name, "bltu") || str_iequals(info->name, "bgtu") ||
        str_iequals(info->name, "bleu") || str_iequals(info->name, "bgeu")) {
        return 2;
    }

    return 1;
}

/* ==================== Operand Validation ==================== */

static bool expect_reg(const char *op, int idx, const char *inst_name, int line_num) {
    if (!is_register(op)) {
        fprintf(stderr, "Error (line %d): Operand %d ('%s') is not a valid register for '%s'\n",
                line_num, idx, op ? op : "", inst_name);
        return false;
    }
    return true;
}

static bool expect_imm_range(const char *op, int idx, const char *inst_name,
                             int64_t min_val, int64_t max_val, int line_num) {
    int64_t v = 0;
    if (!parse_immediate(op, &v)) {
        fprintf(stderr, "Error (line %d): Operand %d ('%s') is not a valid immediate for '%s'\n",
                line_num, idx, op ? op : "", inst_name);
        return false;
    }
    if (v < min_val || v > max_val) {
        fprintf(stderr, "Error (line %d): Immediate %lld out of range [%lld, %lld] for '%s'\n",
                line_num, (long long)v, (long long)min_val, (long long)max_val, inst_name);
        return false;
    }
    return true;
}

bool validate_operands(const InstructionInfo *inst_def, char **operands, int operand_count, int line_num) {
    if (operand_count < inst_def->min_ops || operand_count > inst_def->max_ops) {
        if (inst_def->min_ops == inst_def->max_ops) {
            fprintf(stderr, "Error (line %d): '%s' expects %u operand(s), found %d\n",
                    line_num, inst_def->name, inst_def->min_ops, operand_count);
        } else {
            fprintf(stderr, "Error (line %d): '%s' expects %u..%u operands, found %d\n",
                    line_num, inst_def->name, inst_def->min_ops, inst_def->max_ops, operand_count);
        }
        return false;
    }

    switch (inst_def->pattern) {
        case OP_NONE:
            return true;

        case OP_RD_RS_RT:
        case OP_RD_RT_RS:
            return expect_reg(operands[0], 1, inst_def->name, line_num) &&
                   expect_reg(operands[1], 2, inst_def->name, line_num) &&
                   expect_reg(operands[2], 3, inst_def->name, line_num);

        case OP_RD_RT_SHAMT:
            return expect_reg(operands[0], 1, inst_def->name, line_num) &&
                   expect_reg(operands[1], 2, inst_def->name, line_num) &&
                   expect_imm_range(operands[2], 3, inst_def->name, 0, 31, line_num);

        case OP_RS_RT:
        case OP_RD_RS:
            return expect_reg(operands[0], 1, inst_def->name, line_num) &&
                   expect_reg(operands[1], 2, inst_def->name, line_num);

        case OP_RD:
        case OP_RS:
            return expect_reg(operands[0], 1, inst_def->name, line_num);

        case OP_JALR:
            if (operand_count == 1) {
                return expect_reg(operands[0], 1, inst_def->name, line_num);
            }
            return expect_reg(operands[0], 1, inst_def->name, line_num) &&
                   expect_reg(operands[1], 2, inst_def->name, line_num);

        case OP_RT_RS_IMM:
            return expect_reg(operands[0], 1, inst_def->name, line_num) &&
                   expect_reg(operands[1], 2, inst_def->name, line_num) &&
                   expect_imm_range(operands[2], 3, inst_def->name, -32768, 65535, line_num);

        case OP_RT_RS_UIMM:
            return expect_reg(operands[0], 1, inst_def->name, line_num) &&
                   expect_reg(operands[1], 2, inst_def->name, line_num) &&
                   expect_imm_range(operands[2], 3, inst_def->name, 0, 65535, line_num);

        case OP_RT_IMM:
            if (str_iequals(inst_def->name, "lui")) {
                return expect_reg(operands[0], 1, inst_def->name, line_num) &&
                       expect_imm_range(operands[1], 2, inst_def->name, -32768, 65535, line_num);
            }
            /* li allows any 32-bit signed or unsigned value */
            return expect_reg(operands[0], 1, inst_def->name, line_num) &&
                   expect_imm_range(operands[1], 2, inst_def->name, INT32_MIN, UINT32_MAX, line_num);

        case OP_RT_MEM:
            if (!expect_reg(operands[0], 1, inst_def->name, line_num)) {
                return false;
            }
            if (!is_address(operands[1])) {
                fprintf(stderr, "Error (line %d): Operand 2 ('%s') is not a valid memory address offset($reg) for '%s'\n",
                        line_num, operands[1], inst_def->name);
                return false;
            }
            return true;

        case OP_RS_RT_LABEL:
            if (!expect_reg(operands[0], 1, inst_def->name, line_num) ||
                !expect_reg(operands[1], 2, inst_def->name, line_num)) {
                return false;
            }
            if (!is_label(operands[2]) && !is_immediate(operands[2])) {
                fprintf(stderr, "Error (line %d): Operand 3 ('%s') is not a valid branch target for '%s'\n",
                        line_num, operands[2], inst_def->name);
                return false;
            }
            return true;

        case OP_RS_LABEL:
            if (!expect_reg(operands[0], 1, inst_def->name, line_num)) {
                return false;
            }
            if (!is_label(operands[1]) && !is_immediate(operands[1])) {
                fprintf(stderr, "Error (line %d): Operand 2 ('%s') is not a valid branch target for '%s'\n",
                        line_num, operands[1], inst_def->name);
                return false;
            }
            return true;

        case OP_LABEL_OR_ADDR:
        case OP_BRANCH_LABEL:
            if (!is_label(operands[0]) && !is_immediate(operands[0])) {
                fprintf(stderr, "Error (line %d): Operand 1 ('%s') is not a valid target label or address for '%s'\n",
                        line_num, operands[0], inst_def->name);
                return false;
            }
            return true;

        case OP_RT_LABEL:
            if (!expect_reg(operands[0], 1, inst_def->name, line_num)) {
                return false;
            }
            if (!is_label(operands[1])) {
                fprintf(stderr, "Error (line %d): Operand 2 ('%s') is not a valid label for '%s'\n",
                        line_num, operands[1], inst_def->name);
                return false;
            }
            return true;
    }

    return false;
}

/* ==================== Branch & Jump Resolution ==================== */

static bool resolve_branch_offset(const char *target, uint16_t *out_imm, int line_num) {
    if (is_immediate(target)) {
        int64_t val = 0;
        if (!parse_immediate(target, &val) || val < -32768 || val > 32767) {
            fprintf(stderr, "Error (line %d): Branch offset '%s' out of 16-bit signed range\n",
                    line_num, target);
            return false;
        }
        *out_imm = (uint16_t)(int16_t)val;
        return true;
    }

    uint32_t target_addr = 0;
    if (!find_label_address(target, &target_addr)) {
        fprintf(stderr, "Error (line %d): Undefined label '%s'\n", line_num, target);
        return false;
    }

    uint32_t branch_pc = TEXT_BASE + instruction_count * 4u;
    int64_t byte_diff = (int64_t)target_addr - (int64_t)(branch_pc + 4u);
    if ((byte_diff & 3) != 0) {
        fprintf(stderr, "Error (line %d): Branch target '%s' (0x%08X) is not word-aligned\n",
                line_num, target, target_addr);
        return false;
    }

    int64_t word_diff = byte_diff / 4;
    if (word_diff < -32768 || word_diff > 32767) {
        fprintf(stderr, "Error (line %d): Branch target '%s' is out of 16-bit relative range\n",
                line_num, target);
        return false;
    }

    *out_imm = (uint16_t)(int16_t)word_diff;
    return true;
}

static bool resolve_jump_target(const char *target, uint32_t *out_word_addr, int line_num) {
    if (is_immediate(target)) {
        int64_t val = 0;
        if (!parse_immediate(target, &val) || val < 0) {
            fprintf(stderr, "Error (line %d): Invalid jump target '%s'\n", line_num, target);
            return false;
        }
        uint32_t addr = (uint32_t)val;
        /* Accept either full text byte address (>= TEXT_BASE) or word index */
        if (addr >= TEXT_BASE) {
            *out_word_addr = (addr >> 2) & 0x03FFFFFFu;
        } else {
            *out_word_addr = ((TEXT_BASE + addr * 4u) >> 2) & 0x03FFFFFFu;
        }
        return true;
    }

    uint32_t target_addr = 0;
    if (!find_label_address(target, &target_addr)) {
        fprintf(stderr, "Error (line %d): Undefined label '%s'\n", line_num, target);
        return false;
    }

    *out_word_addr = (target_addr >> 2) & 0x03FFFFFFu;
    return true;
}

/* ==================== Instruction Assembly ==================== */

static bool assemble_pseudo(const InstructionInfo *inst_def, char **operands, int line_num) {
    const char *name = inst_def->name;

    if (str_iequals(name, "nop")) {
        return emit_instruction(make_r(0x00, 0, 0, 0, 0, 0x00), line_num);
    }

    if (str_iequals(name, "move")) {
        uint8_t rd = (uint8_t)get_register_index(operands[0]);
        uint8_t rs = (uint8_t)get_register_index(operands[1]);
        return emit_instruction(make_r(0x00, rs, REG_ZERO, rd, 0, 0x21), line_num);
    }

    if (str_iequals(name, "not")) {
        uint8_t rd = (uint8_t)get_register_index(operands[0]);
        uint8_t rs = (uint8_t)get_register_index(operands[1]);
        return emit_instruction(make_r(0x00, rs, REG_ZERO, rd, 0, 0x27), line_num);
    }

    if (str_iequals(name, "neg") || str_iequals(name, "negu")) {
        uint8_t rd = (uint8_t)get_register_index(operands[0]);
        uint8_t rs = (uint8_t)get_register_index(operands[1]);
        uint8_t funct = str_iequals(name, "negu") ? 0x23 : 0x22;
        return emit_instruction(make_r(0x00, REG_ZERO, rs, rd, 0, funct), line_num);
    }

    if (str_iequals(name, "li")) {
        uint8_t rt = (uint8_t)get_register_index(operands[0]);
        int64_t imm = 0;
        parse_immediate(operands[1], &imm);
        if (imm >= -32768 && imm <= 32767) {
            return emit_instruction(make_i(0x09, REG_ZERO, rt, (uint16_t)(int16_t)imm), line_num);
        }
        if (imm >= 0 && imm <= 65535) {
            return emit_instruction(make_i(0x0D, REG_ZERO, rt, (uint16_t)imm), line_num);
        }
        uint32_t u = (uint32_t)imm;
        uint16_t upper = (uint16_t)((u >> 16) & 0xFFFFu);
        uint16_t lower = (uint16_t)(u & 0xFFFFu);
        return emit_instruction(make_i(0x0F, 0, rt, upper), line_num) &&
               emit_instruction(make_i(0x0D, rt, rt, lower), line_num);
    }

    if (str_iequals(name, "la")) {
        uint8_t rt = (uint8_t)get_register_index(operands[0]);
        uint32_t addr = 0;
        if (!find_label_address(operands[1], &addr)) {
            fprintf(stderr, "Error (line %d): Undefined label '%s'\n", line_num, operands[1]);
            return false;
        }
        uint16_t upper = (uint16_t)((addr >> 16) & 0xFFFFu);
        uint16_t lower = (uint16_t)(addr & 0xFFFFu);
        return emit_instruction(make_i(0x0F, 0, rt, upper), line_num) &&
               emit_instruction(make_i(0x0D, rt, rt, lower), line_num);
    }

    if (str_iequals(name, "b")) {
        uint16_t offset = 0;
        if (!resolve_branch_offset(operands[0], &offset, line_num)) {
            return false;
        }
        return emit_instruction(make_i(0x04, REG_ZERO, REG_ZERO, offset), line_num);
    }

    if (str_iequals(name, "beqz") || str_iequals(name, "bnez")) {
        uint8_t rs = (uint8_t)get_register_index(operands[0]);
        uint16_t offset = 0;
        if (!resolve_branch_offset(operands[1], &offset, line_num)) {
            return false;
        }
        uint8_t opcode = str_iequals(name, "beqz") ? 0x04 : 0x05;
        return emit_instruction(make_i(opcode, rs, REG_ZERO, offset), line_num);
    }

    /* Comparison branch pseudo-instructions (2 instructions each using $at) */
    uint8_t rs = (uint8_t)get_register_index(operands[0]);
    uint8_t rt = (uint8_t)get_register_index(operands[1]);
    bool is_unsigned = (name[strlen(name) - 1] == 'u' || name[strlen(name) - 1] == 'U');
    uint8_t slt_funct = is_unsigned ? 0x2B : 0x2A;

    uint8_t cmp_a = rs;
    uint8_t cmp_b = rt;
    uint8_t br_op = 0x05; /* bne */

    if (str_iequals(name, "blt") || str_iequals(name, "bltu")) {
        cmp_a = rs; cmp_b = rt; br_op = 0x05; /* slt $at, rs, rt; bne $at, $zero, L */
    } else if (str_iequals(name, "bgt") || str_iequals(name, "bgtu")) {
        cmp_a = rt; cmp_b = rs; br_op = 0x05; /* slt $at, rt, rs; bne $at, $zero, L */
    } else if (str_iequals(name, "ble") || str_iequals(name, "bleu")) {
        cmp_a = rt; cmp_b = rs; br_op = 0x04; /* slt $at, rt, rs; beq $at, $zero, L */
    } else if (str_iequals(name, "bge") || str_iequals(name, "bgeu")) {
        cmp_a = rs; cmp_b = rt; br_op = 0x04; /* slt $at, rs, rt; beq $at, $zero, L */
    }

    if (!emit_instruction(make_r(0x00, cmp_a, cmp_b, REG_AT, 0, slt_funct), line_num)) {
        return false;
    }

    uint16_t offset = 0;
    if (!resolve_branch_offset(operands[2], &offset, line_num)) {
        return false;
    }
    return emit_instruction(make_i(br_op, REG_AT, REG_ZERO, offset), line_num);
}

bool validate_and_assemble_inst(const char *instruction, char **operands, int operand_count, int line_num) {
    const InstructionInfo *inst_def = find_instruction(instruction);
    if (inst_def == NULL) {
        fprintf(stderr, "Error (line %d): Unknown instruction '%s'\n", line_num, instruction);
        return false;
    }

    if (!validate_operands(inst_def, operands, operand_count, line_num)) {
        return false;
    }

    if (inst_def->type == P) {
        return assemble_pseudo(inst_def, operands, line_num);
    }

    if (inst_def->type == R) {
        uint8_t rs = 0, rt = 0, rd = 0, shamt = 0;
        switch (inst_def->pattern) {
            case OP_NONE:
                break;
            case OP_RD_RS_RT:
                rd = (uint8_t)get_register_index(operands[0]);
                rs = (uint8_t)get_register_index(operands[1]);
                rt = (uint8_t)get_register_index(operands[2]);
                break;
            case OP_RD_RT_SHAMT: {
                int64_t sh = 0;
                parse_immediate(operands[2], &sh);
                rd = (uint8_t)get_register_index(operands[0]);
                rt = (uint8_t)get_register_index(operands[1]);
                shamt = (uint8_t)(sh & 0x1F);
                break;
            }
            case OP_RD_RT_RS:
                rd = (uint8_t)get_register_index(operands[0]);
                rt = (uint8_t)get_register_index(operands[1]);
                rs = (uint8_t)get_register_index(operands[2]);
                break;
            case OP_RS_RT:
                rs = (uint8_t)get_register_index(operands[0]);
                rt = (uint8_t)get_register_index(operands[1]);
                break;
            case OP_RD:
                rd = (uint8_t)get_register_index(operands[0]);
                break;
            case OP_RS:
                rs = (uint8_t)get_register_index(operands[0]);
                break;
            case OP_JALR:
                if (operand_count == 1) {
                    rd = REG_RA;
                    rs = (uint8_t)get_register_index(operands[0]);
                } else {
                    rd = (uint8_t)get_register_index(operands[0]);
                    rs = (uint8_t)get_register_index(operands[1]);
                }
                break;
            default:
                return false;
        }
        return emit_instruction(make_r(inst_def->opcode, rs, rt, rd, shamt, inst_def->funct), line_num);
    }

    if (inst_def->type == I) {
        uint8_t rs = 0, rt = 0;
        uint16_t imm = 0;
        switch (inst_def->pattern) {
            case OP_RT_RS_IMM:
            case OP_RT_RS_UIMM: {
                int64_t v = 0;
                parse_immediate(operands[2], &v);
                rt = (uint8_t)get_register_index(operands[0]);
                rs = (uint8_t)get_register_index(operands[1]);
                imm = (uint16_t)(v & 0xFFFF);
                break;
            }
            case OP_RT_IMM: {
                int64_t v = 0;
                parse_immediate(operands[1], &v);
                rt = (uint8_t)get_register_index(operands[0]);
                imm = (uint16_t)(v & 0xFFFF);
                break;
            }
            case OP_RT_MEM: {
                int base_reg = 0;
                int16_t offset = 0;
                parse_mem_operand(operands[1], &base_reg, &offset);
                rt = (uint8_t)get_register_index(operands[0]);
                rs = (uint8_t)base_reg;
                imm = (uint16_t)offset;
                break;
            }
            case OP_RS_RT_LABEL:
                rs = (uint8_t)get_register_index(operands[0]);
                rt = (uint8_t)get_register_index(operands[1]);
                if (!resolve_branch_offset(operands[2], &imm, line_num)) {
                    return false;
                }
                break;
            case OP_RS_LABEL:
                rs = (uint8_t)get_register_index(operands[0]);
                rt = inst_def->funct; /* 0 for blez/bgtz/bltz, 1 for bgez */
                if (!resolve_branch_offset(operands[1], &imm, line_num)) {
                    return false;
                }
                break;
            default:
                return false;
        }
        return emit_instruction(make_i(inst_def->opcode, rs, rt, imm), line_num);
    }

    if (inst_def->type == J) {
        uint32_t word_addr = 0;
        if (!resolve_jump_target(operands[0], &word_addr, line_num)) {
            return false;
        }
        return emit_instruction(make_j(inst_def->opcode, word_addr), line_num);
    }

    return false;
}

/* ==================== Data Segment Directives ==================== */

static void align_data_address(uint32_t align) {
    if (align <= 1u) {
        return;
    }
    uint32_t rem = current_data_address % align;
    if (rem != 0u) {
        current_data_address += (align - rem);
    }
}

bool get_data_directive_alignment(const char *directive, char **args, int arg_count, uint32_t *out_align) {
    uint32_t align = 1u;
    if (str_iequals(directive, ".word")) {
        align = 4u;
    } else if (str_iequals(directive, ".half")) {
        align = 2u;
    } else if (str_iequals(directive, ".align") && arg_count >= 2) {
        int64_t pow2 = 0;
        if (parse_immediate(args[1], &pow2) && pow2 >= 0 && pow2 <= 4) {
            align = 1u << (uint32_t)pow2;
        }
    }
    if (out_align != NULL) {
        *out_align = align;
    }
    return true;
}

static bool unescape_quoted_string(const char *token, char *out_buf, size_t out_size, int line_num) {
    size_t len = strlen(token);
    if (len < 2 || token[0] != '"' || token[len - 1] != '"') {
        fprintf(stderr, "Error (line %d): Expected quoted string literal, got '%s'\n", line_num, token);
        return false;
    }

    size_t out_pos = 0;
    for (size_t i = 1; i + 1 < len; i++) {
        char c = token[i];
        if (c == '\\') {
            if (i + 2 >= len) {
                fprintf(stderr, "Error (line %d): Trailing backslash in string literal\n", line_num);
                return false;
            }
            i++;
            char esc = 0;
            if (!decode_escape_char(token[i], &esc)) {
                fprintf(stderr, "Error (line %d): Unknown escape sequence '\\%c'\n", line_num, token[i]);
                return false;
            }
            c = esc;
        }
        if (out_pos + 1 >= out_size) {
            fprintf(stderr, "Error (line %d): String literal exceeds maximum buffer length (%zu)\n",
                    line_num, out_size - 1);
            return false;
        }
        out_buf[out_pos++] = c;
    }
    out_buf[out_pos] = '\0';
    return true;
}

bool validate_data_field(char **args, int arg_count, int line_num) {
    if (arg_count < 2) {
        fprintf(stderr, "Error (line %d): Directive '%s' requires at least one argument\n",
                line_num, (arg_count > 0 && args[0]) ? args[0] : "");
        return false;
    }

    const char *dir = args[0];
    if (!is_directive(dir)) {
        fprintf(stderr, "Error (line %d): Unsupported data directive '%s'\n", line_num, dir);
        return false;
    }

    if (str_iequals(dir, ".align")) {
        int64_t pow2 = 0;
        if (arg_count != 2 || !parse_immediate(args[1], &pow2) || pow2 < 0 || pow2 > 4) {
            fprintf(stderr, "Error (line %d): .align expects an integer in [0, 4]\n", line_num);
            return false;
        }
        align_data_address(1u << (uint32_t)pow2);
        return true;
    }

    if (str_iequals(dir, ".word")) {
        align_data_address(4u);
        for (int i = 1; i < arg_count; i++) {
            int64_t v = 0;
            if (!parse_immediate(args[i], &v) || v < INT32_MIN || v > UINT32_MAX) {
                fprintf(stderr, "Error (line %d): Invalid 32-bit .word value '%s'\n", line_num, args[i]);
                return false;
            }
            if (!store_word_to_memory(current_data_address, (int32_t)(uint32_t)v)) {
                return false;
            }
            current_data_address += 4u;
        }
        return true;
    }

    if (str_iequals(dir, ".half")) {
        align_data_address(2u);
        for (int i = 1; i < arg_count; i++) {
            int64_t v = 0;
            if (!parse_immediate(args[i], &v) || v < -32768 || v > 65535) {
                fprintf(stderr, "Error (line %d): Invalid 16-bit .half value '%s'\n", line_num, args[i]);
                return false;
            }
            if (!store_half_to_memory(current_data_address, (int16_t)(uint16_t)v)) {
                return false;
            }
            current_data_address += 2u;
        }
        return true;
    }

    if (str_iequals(dir, ".byte")) {
        for (int i = 1; i < arg_count; i++) {
            int64_t v = 0;
            if (!parse_immediate(args[i], &v) || v < -128 || v > 255) {
                fprintf(stderr, "Error (line %d): Invalid 8-bit .byte value '%s'\n", line_num, args[i]);
                return false;
            }
            if (!store_byte_to_memory(current_data_address, (uint8_t)(v & 0xFF))) {
                return false;
            }
            current_data_address += 1u;
        }
        return true;
    }

    if (str_iequals(dir, ".asciiz") || str_iequals(dir, ".ascii")) {
        bool null_term = str_iequals(dir, ".asciiz");
        char decoded[1024];
        for (int i = 1; i < arg_count; i++) {
            if (!unescape_quoted_string(args[i], decoded, sizeof(decoded), line_num)) {
                return false;
            }
            size_t written = strlen(decoded) + (null_term ? 1u : 0u);
            if (!store_string_to_memory(current_data_address, decoded, null_term)) {
                return false;
            }
            current_data_address += (uint32_t)written;
        }
        return true;
    }

    if (str_iequals(dir, ".space")) {
        int64_t count = 0;
        if (arg_count != 2 || !parse_immediate(args[1], &count) || count < 0 ||
            (uint64_t)count > DATA_MEM_SIZE) {
            fprintf(stderr, "Error (line %d): Invalid .space byte count '%s'\n", line_num, args[1]);
            return false;
        }
        if ((current_data_address - DATA_BASE) + (uint32_t)count > DATA_MEM_SIZE) {
            fprintf(stderr, "Error (line %d): .space exceeds data memory size\n", line_num);
            return false;
        }
        /* Data memory is already zero-initialized */
        current_data_address += (uint32_t)count;
        return true;
    }

    fprintf(stderr, "Error (line %d): Unsupported directive '%s'\n", line_num, dir);
    return false;
}
