#include <stdio.h>

#include "encoder.h"
#include "memory.h"
#include "register.h"

uint32_t encode_instruction(Instruction inst) {
    uint32_t word = 0u;

    switch (inst.type) {
        case R:
            word = (((uint32_t)inst.opcode & 0x3Fu) << 26) |
                   (((uint32_t)inst.value.RType.rs & 0x1Fu) << 21) |
                   (((uint32_t)inst.value.RType.rt & 0x1Fu) << 16) |
                   (((uint32_t)inst.value.RType.rd & 0x1Fu) << 11) |
                   (((uint32_t)inst.value.RType.shamt & 0x1Fu) << 6) |
                   ((uint32_t)inst.value.RType.funct & 0x3Fu);
            break;

        case I:
            word = (((uint32_t)inst.opcode & 0x3Fu) << 26) |
                   (((uint32_t)inst.value.IType.rs & 0x1Fu) << 21) |
                   (((uint32_t)inst.value.IType.rt & 0x1Fu) << 16) |
                   ((uint32_t)inst.value.IType.imm & 0xFFFFu);
            break;

        case J:
            word = (((uint32_t)inst.opcode & 0x3Fu) << 26) |
                   (inst.value.JType.address & 0x03FFFFFFu);
            break;

        default:
            word = 0u;
            break;
    }

    return word;
}

static const char *reg_name(uint8_t idx) {
    if (idx < REG_NUM && r_array[idx].name[0] != '\0') {
        return r_array[idx].name;
    }
    static const char *const fallback[REG_NUM] = {
        "$zero", "$at", "$v0", "$v1", "$a0", "$a1", "$a2", "$a3",
        "$t0", "$t1", "$t2", "$t3", "$t4", "$t5", "$t6", "$t7",
        "$s0", "$s1", "$s2", "$s3", "$s4", "$s5", "$s6", "$s7",
        "$t8", "$t9", "$k0", "$k1", "$gp", "$sp", "$fp", "$ra"
    };
    return (idx < REG_NUM) ? fallback[idx] : "$?";
}

void format_instruction(Instruction inst, uint32_t pc_addr, char *buf, size_t buf_size) {
    if (buf == NULL || buf_size == 0) {
        return;
    }

    if (inst.type == R) {
        uint8_t rs = inst.value.RType.rs;
        uint8_t rt = inst.value.RType.rt;
        uint8_t rd = inst.value.RType.rd;
        uint8_t sh = inst.value.RType.shamt;
        uint8_t fn = inst.value.RType.funct;

        if (inst.opcode == 0x1C && fn == 0x02) {
            snprintf(buf, buf_size, "mul %s, %s, %s", reg_name(rd), reg_name(rs), reg_name(rt));
            return;
        }

        if (fn == 0x00 && rd == 0 && rt == 0 && sh == 0) {
            snprintf(buf, buf_size, "nop");
            return;
        }

        switch (fn) {
            case 0x00: snprintf(buf, buf_size, "sll %s, %s, %u", reg_name(rd), reg_name(rt), sh); break;
            case 0x02: snprintf(buf, buf_size, "srl %s, %s, %u", reg_name(rd), reg_name(rt), sh); break;
            case 0x03: snprintf(buf, buf_size, "sra %s, %s, %u", reg_name(rd), reg_name(rt), sh); break;
            case 0x04: snprintf(buf, buf_size, "sllv %s, %s, %s", reg_name(rd), reg_name(rt), reg_name(rs)); break;
            case 0x06: snprintf(buf, buf_size, "srlv %s, %s, %s", reg_name(rd), reg_name(rt), reg_name(rs)); break;
            case 0x07: snprintf(buf, buf_size, "srav %s, %s, %s", reg_name(rd), reg_name(rt), reg_name(rs)); break;
            case 0x08: snprintf(buf, buf_size, "jr %s", reg_name(rs)); break;
            case 0x09: snprintf(buf, buf_size, "jalr %s, %s", reg_name(rd), reg_name(rs)); break;
            case 0x0C: snprintf(buf, buf_size, "syscall"); break;
            case 0x10: snprintf(buf, buf_size, "mfhi %s", reg_name(rd)); break;
            case 0x11: snprintf(buf, buf_size, "mthi %s", reg_name(rs)); break;
            case 0x12: snprintf(buf, buf_size, "mflo %s", reg_name(rd)); break;
            case 0x13: snprintf(buf, buf_size, "mtlo %s", reg_name(rs)); break;
            case 0x18: snprintf(buf, buf_size, "mult %s, %s", reg_name(rs), reg_name(rt)); break;
            case 0x19: snprintf(buf, buf_size, "multu %s, %s", reg_name(rs), reg_name(rt)); break;
            case 0x1A: snprintf(buf, buf_size, "div %s, %s", reg_name(rs), reg_name(rt)); break;
            case 0x1B: snprintf(buf, buf_size, "divu %s, %s", reg_name(rs), reg_name(rt)); break;
            case 0x20: snprintf(buf, buf_size, "add %s, %s, %s", reg_name(rd), reg_name(rs), reg_name(rt)); break;
            case 0x21: snprintf(buf, buf_size, "addu %s, %s, %s", reg_name(rd), reg_name(rs), reg_name(rt)); break;
            case 0x22: snprintf(buf, buf_size, "sub %s, %s, %s", reg_name(rd), reg_name(rs), reg_name(rt)); break;
            case 0x23: snprintf(buf, buf_size, "subu %s, %s, %s", reg_name(rd), reg_name(rs), reg_name(rt)); break;
            case 0x24: snprintf(buf, buf_size, "and %s, %s, %s", reg_name(rd), reg_name(rs), reg_name(rt)); break;
            case 0x25: snprintf(buf, buf_size, "or %s, %s, %s", reg_name(rd), reg_name(rs), reg_name(rt)); break;
            case 0x26: snprintf(buf, buf_size, "xor %s, %s, %s", reg_name(rd), reg_name(rs), reg_name(rt)); break;
            case 0x27: snprintf(buf, buf_size, "nor %s, %s, %s", reg_name(rd), reg_name(rs), reg_name(rt)); break;
            case 0x2A: snprintf(buf, buf_size, "slt %s, %s, %s", reg_name(rd), reg_name(rs), reg_name(rt)); break;
            case 0x2B: snprintf(buf, buf_size, "sltu %s, %s, %s", reg_name(rd), reg_name(rs), reg_name(rt)); break;
            default:   snprintf(buf, buf_size, "r-type(0x%02X)", fn); break;
        }
    } else if (inst.type == I) {
        uint8_t rs = inst.value.IType.rs;
        uint8_t rt = inst.value.IType.rt;
        int16_t simm = (int16_t)inst.value.IType.imm;
        uint16_t uimm = inst.value.IType.imm;
        uint32_t branch_target = pc_addr + 4u + (uint32_t)((int32_t)simm * 4);

        switch (inst.opcode) {
            case 0x01:
                snprintf(buf, buf_size, "%s %s, 0x%08X", (rt == 1) ? "bgez" : "bltz", reg_name(rs), branch_target);
                break;
            case 0x04: snprintf(buf, buf_size, "beq %s, %s, 0x%08X", reg_name(rs), reg_name(rt), branch_target); break;
            case 0x05: snprintf(buf, buf_size, "bne %s, %s, 0x%08X", reg_name(rs), reg_name(rt), branch_target); break;
            case 0x06: snprintf(buf, buf_size, "blez %s, 0x%08X", reg_name(rs), branch_target); break;
            case 0x07: snprintf(buf, buf_size, "bgtz %s, 0x%08X", reg_name(rs), branch_target); break;
            case 0x08: snprintf(buf, buf_size, "addi %s, %s, %d", reg_name(rt), reg_name(rs), simm); break;
            case 0x09: snprintf(buf, buf_size, "addiu %s, %s, %d", reg_name(rt), reg_name(rs), simm); break;
            case 0x0A: snprintf(buf, buf_size, "slti %s, %s, %d", reg_name(rt), reg_name(rs), simm); break;
            case 0x0B: snprintf(buf, buf_size, "sltiu %s, %s, %d", reg_name(rt), reg_name(rs), simm); break;
            case 0x0C: snprintf(buf, buf_size, "andi %s, %s, 0x%04X", reg_name(rt), reg_name(rs), uimm); break;
            case 0x0D: snprintf(buf, buf_size, "ori %s, %s, 0x%04X", reg_name(rt), reg_name(rs), uimm); break;
            case 0x0E: snprintf(buf, buf_size, "xori %s, %s, 0x%04X", reg_name(rt), reg_name(rs), uimm); break;
            case 0x0F: snprintf(buf, buf_size, "lui %s, 0x%04X", reg_name(rt), uimm); break;
            case 0x20: snprintf(buf, buf_size, "lb %s, %d(%s)", reg_name(rt), simm, reg_name(rs)); break;
            case 0x21: snprintf(buf, buf_size, "lh %s, %d(%s)", reg_name(rt), simm, reg_name(rs)); break;
            case 0x23: snprintf(buf, buf_size, "lw %s, %d(%s)", reg_name(rt), simm, reg_name(rs)); break;
            case 0x24: snprintf(buf, buf_size, "lbu %s, %d(%s)", reg_name(rt), simm, reg_name(rs)); break;
            case 0x25: snprintf(buf, buf_size, "lhu %s, %d(%s)", reg_name(rt), simm, reg_name(rs)); break;
            case 0x28: snprintf(buf, buf_size, "sb %s, %d(%s)", reg_name(rt), simm, reg_name(rs)); break;
            case 0x29: snprintf(buf, buf_size, "sh %s, %d(%s)", reg_name(rt), simm, reg_name(rs)); break;
            case 0x2B: snprintf(buf, buf_size, "sw %s, %d(%s)", reg_name(rt), simm, reg_name(rs)); break;
            default:   snprintf(buf, buf_size, "i-type(0x%02X)", inst.opcode); break;
        }
    } else if (inst.type == J) {
        uint32_t target = ((pc_addr + 4u) & 0xF0000000u) | (inst.value.JType.address << 2);
        const char *mnem = (inst.opcode == 0x03) ? "jal" : "j";
        snprintf(buf, buf_size, "%s 0x%08X", mnem, target);
    } else {
        snprintf(buf, buf_size, "unknown");
    }
}

void print_binary(uint32_t word) {
    for (int i = 31; i >= 0; i--) {
        putchar(((word >> i) & 1u) ? '1' : '0');
    }
}

void encode_inst_arr(const Instruction *inst_arr, uint32_t count) {
    if (inst_arr == NULL || count == 0) {
        printf("(No instructions loaded)\n");
        return;
    }

    printf("+------------+------------+----------------------------------+---------------------------+\n");
    printf("| Address    | Hex        | Binary (32-bit)                  | Disassembly               |\n");
    printf("+------------+------------+----------------------------------+---------------------------+\n");

    char disasm[64];
    for (uint32_t i = 0; i < count; i++) {
        uint32_t addr = TEXT_BASE + i * 4u;
        uint32_t word = encode_instruction(inst_arr[i]);
        format_instruction(inst_arr[i], addr, disasm, sizeof(disasm));

        printf("| 0x%08X | 0x%08X | ", addr, word);
        print_binary(word);
        printf(" | %-25s |\n", disasm);
    }

    printf("+------------+------------+----------------------------------+---------------------------+\n");
}
