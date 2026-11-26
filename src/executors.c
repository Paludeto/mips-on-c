#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "executors.h"
#include "memory.h"
#include "register.h"

SimState sim_state = {
    .halted = false,
    .runtime_error = false,
    .exit_code = 0,
    .instructions_executed = 0,
    .max_instructions = DEFAULT_MAX_INSTRUCTIONS
};

void reset_simulator_state(void) {
    uint64_t limit = sim_state.max_instructions;
    sim_state.halted = false;
    sim_state.runtime_error = false;
    sim_state.exit_code = 0;
    sim_state.instructions_executed = 0;
    sim_state.max_instructions = limit;
    init_registers();
}

static int32_t arith_shift_right(int32_t value, uint32_t shift) {
    uint32_t sh = shift & 31u;
    uint32_t u = (uint32_t)value;
    if (sh == 0u) {
        return value;
    }
    if (value < 0) {
        return (int32_t)((u >> sh) | (~0u << (32u - sh)));
    }
    return (int32_t)(u >> sh);
}

/* ==================== R-Type Arithmetic & Logic ==================== */

void execute_add(Instruction inst) {
    uint32_t a = (uint32_t)get_register(inst.value.RType.rs);
    uint32_t b = (uint32_t)get_register(inst.value.RType.rt);
    set_register(inst.value.RType.rd, (int32_t)(a + b));
}

void execute_addu(Instruction inst) {
    uint32_t a = (uint32_t)get_register(inst.value.RType.rs);
    uint32_t b = (uint32_t)get_register(inst.value.RType.rt);
    set_register(inst.value.RType.rd, (int32_t)(a + b));
}

void execute_sub(Instruction inst) {
    uint32_t a = (uint32_t)get_register(inst.value.RType.rs);
    uint32_t b = (uint32_t)get_register(inst.value.RType.rt);
    set_register(inst.value.RType.rd, (int32_t)(a - b));
}

void execute_subu(Instruction inst) {
    uint32_t a = (uint32_t)get_register(inst.value.RType.rs);
    uint32_t b = (uint32_t)get_register(inst.value.RType.rt);
    set_register(inst.value.RType.rd, (int32_t)(a - b));
}

void execute_and(Instruction inst) {
    set_register(inst.value.RType.rd,
                 get_register(inst.value.RType.rs) & get_register(inst.value.RType.rt));
}

void execute_or(Instruction inst) {
    set_register(inst.value.RType.rd,
                 get_register(inst.value.RType.rs) | get_register(inst.value.RType.rt));
}

void execute_xor(Instruction inst) {
    set_register(inst.value.RType.rd,
                 get_register(inst.value.RType.rs) ^ get_register(inst.value.RType.rt));
}

void execute_nor(Instruction inst) {
    uint32_t res = ~((uint32_t)get_register(inst.value.RType.rs) |
                     (uint32_t)get_register(inst.value.RType.rt));
    set_register(inst.value.RType.rd, (int32_t)res);
}

void execute_slt(Instruction inst) {
    int32_t a = get_register(inst.value.RType.rs);
    int32_t b = get_register(inst.value.RType.rt);
    set_register(inst.value.RType.rd, (a < b) ? 1 : 0);
}

void execute_sltu(Instruction inst) {
    uint32_t a = (uint32_t)get_register(inst.value.RType.rs);
    uint32_t b = (uint32_t)get_register(inst.value.RType.rt);
    set_register(inst.value.RType.rd, (a < b) ? 1 : 0);
}

/* ==================== R-Type Shifts ==================== */

void execute_sll(Instruction inst) {
    uint32_t val = (uint32_t)get_register(inst.value.RType.rt);
    uint32_t sh = (uint32_t)inst.value.RType.shamt & 31u;
    set_register(inst.value.RType.rd, (int32_t)(val << sh));
}

void execute_srl(Instruction inst) {
    uint32_t val = (uint32_t)get_register(inst.value.RType.rt);
    uint32_t sh = (uint32_t)inst.value.RType.shamt & 31u;
    set_register(inst.value.RType.rd, (int32_t)(val >> sh));
}

void execute_sra(Instruction inst) {
    int32_t val = get_register(inst.value.RType.rt);
    set_register(inst.value.RType.rd, arith_shift_right(val, inst.value.RType.shamt));
}

void execute_sllv(Instruction inst) {
    uint32_t val = (uint32_t)get_register(inst.value.RType.rt);
    uint32_t sh = (uint32_t)get_register(inst.value.RType.rs) & 31u;
    set_register(inst.value.RType.rd, (int32_t)(val << sh));
}

void execute_srlv(Instruction inst) {
    uint32_t val = (uint32_t)get_register(inst.value.RType.rt);
    uint32_t sh = (uint32_t)get_register(inst.value.RType.rs) & 31u;
    set_register(inst.value.RType.rd, (int32_t)(val >> sh));
}

void execute_srav(Instruction inst) {
    int32_t val = get_register(inst.value.RType.rt);
    uint32_t sh = (uint32_t)get_register(inst.value.RType.rs) & 31u;
    set_register(inst.value.RType.rd, arith_shift_right(val, sh));
}

/* ==================== Multiply / Divide / HI / LO ==================== */

void execute_mult(Instruction inst) {
    int64_t a = (int64_t)get_register(inst.value.RType.rs);
    int64_t b = (int64_t)get_register(inst.value.RType.rt);
    uint64_t prod = (uint64_t)(a * b);
    reg_lo = (int32_t)(prod & 0xFFFFFFFFULL);
    reg_hi = (int32_t)((prod >> 32) & 0xFFFFFFFFULL);
}

void execute_multu(Instruction inst) {
    uint64_t a = (uint64_t)(uint32_t)get_register(inst.value.RType.rs);
    uint64_t b = (uint64_t)(uint32_t)get_register(inst.value.RType.rt);
    uint64_t prod = a * b;
    reg_lo = (int32_t)(prod & 0xFFFFFFFFULL);
    reg_hi = (int32_t)((prod >> 32) & 0xFFFFFFFFULL);
}

void execute_div(Instruction inst) {
    int32_t a = get_register(inst.value.RType.rs);
    int32_t b = get_register(inst.value.RType.rt);
    if (b == 0) {
        fprintf(stderr, "Runtime Error: Division by zero\n");
        sim_state.runtime_error = true;
        return;
    }
    if (a == INT32_MIN && b == -1) {
        reg_lo = INT32_MIN;
        reg_hi = 0;
        return;
    }
    reg_lo = a / b;
    reg_hi = a % b;
}

void execute_divu(Instruction inst) {
    uint32_t a = (uint32_t)get_register(inst.value.RType.rs);
    uint32_t b = (uint32_t)get_register(inst.value.RType.rt);
    if (b == 0u) {
        fprintf(stderr, "Runtime Error: Unsigned division by zero\n");
        sim_state.runtime_error = true;
        return;
    }
    reg_lo = (int32_t)(a / b);
    reg_hi = (int32_t)(a % b);
}

void execute_mul(Instruction inst) {
    int64_t a = (int64_t)get_register(inst.value.RType.rs);
    int64_t b = (int64_t)get_register(inst.value.RType.rt);
    uint64_t prod = (uint64_t)(a * b);
    set_register(inst.value.RType.rd, (int32_t)(prod & 0xFFFFFFFFULL));
}

void execute_mfhi(Instruction inst) {
    set_register(inst.value.RType.rd, reg_hi);
}

void execute_mthi(Instruction inst) {
    reg_hi = get_register(inst.value.RType.rs);
}

void execute_mflo(Instruction inst) {
    set_register(inst.value.RType.rd, reg_lo);
}

void execute_mtlo(Instruction inst) {
    reg_lo = get_register(inst.value.RType.rs);
}

/* ==================== Jumps & Syscall ==================== */

void execute_jr(Instruction inst) {
    uint32_t target = (uint32_t)get_register(inst.value.RType.rs);
    if ((target & 3u) != 0u) {
        fprintf(stderr, "Runtime Error: Unaligned jump target 0x%08X in jr\n", target);
        sim_state.runtime_error = true;
        return;
    }
    pc = target;
}

void execute_jalr(Instruction inst) {
    uint32_t target = (uint32_t)get_register(inst.value.RType.rs);
    if ((target & 3u) != 0u) {
        fprintf(stderr, "Runtime Error: Unaligned jump target 0x%08X in jalr\n", target);
        sim_state.runtime_error = true;
        return;
    }
    /* pc already points to next sequential instruction (old_pc + 4) */
    set_register(inst.value.RType.rd, (int32_t)pc);
    pc = target;
}

void execute_j(Instruction inst) {
    pc = (pc & 0xF0000000u) | ((inst.value.JType.address & 0x03FFFFFFu) << 2);
}

void execute_jal(Instruction inst) {
    set_register(REG_RA, (int32_t)pc);
    pc = (pc & 0xF0000000u) | ((inst.value.JType.address & 0x03FFFFFFu) << 2);
}

void execute_syscall(Instruction inst) {
    (void)inst;
    int32_t code = get_register(REG_V0);

    switch (code) {
        case 1: /* Print integer */
            printf("%d", get_register(REG_A0));
            fflush(stdout);
            break;

        case 4: { /* Print null-terminated string */
            uint32_t addr = (uint32_t)get_register(REG_A0);
            size_t max_len = 0;
            const char *ptr = get_memory_pointer(addr, &max_len);
            if (ptr == NULL) {
                fprintf(stderr, "Runtime Error: syscall 4 invalid string address 0x%08X\n", addr);
                sim_state.runtime_error = true;
                return;
            }
            size_t len = 0;
            while (len < max_len && ptr[len] != '\0') {
                len++;
            }
            fwrite(ptr, 1, len, stdout);
            fflush(stdout);
            break;
        }

        case 5: { /* Read integer */
            char buf[64];
            if (fgets(buf, sizeof(buf), stdin) == NULL) {
                set_register(REG_V0, 0);
            } else {
                set_register(REG_V0, (int32_t)strtol(buf, NULL, 0));
            }
            break;
        }

        case 8: { /* Read string: $a0 = buffer, $a1 = max length */
            uint32_t addr = (uint32_t)get_register(REG_A0);
            int32_t req_len = get_register(REG_A1);
            if (req_len <= 0) {
                break;
            }
            size_t avail = 0;
            char *dst = get_memory_mut_pointer(addr, &avail);
            if (dst == NULL || (size_t)req_len > avail) {
                fprintf(stderr, "Runtime Error: syscall 8 buffer out of bounds at 0x%08X\n", addr);
                sim_state.runtime_error = true;
                return;
            }
            if (req_len == 1) {
                dst[0] = '\0';
                break;
            }
            if (fgets(dst, req_len, stdin) == NULL) {
                dst[0] = '\0';
            }
            break;
        }

        case 10: /* Exit */
            sim_state.exit_code = 0;
            sim_state.halted = true;
            break;

        case 11: /* Print character */
            putchar((unsigned char)(get_register(REG_A0) & 0xFF));
            fflush(stdout);
            break;

        case 12: { /* Read character */
            int ch = getchar();
            set_register(REG_V0, (ch == EOF) ? 0 : ch);
            break;
        }

        case 17: /* Exit with status code in $a0 */
            sim_state.exit_code = (int)get_register(REG_A0);
            sim_state.halted = true;
            break;

        case 34: /* Print integer in hex (MARS extension) */
            printf("0x%08x", (uint32_t)get_register(REG_A0));
            fflush(stdout);
            break;

        case 36: /* Print unsigned integer (MARS extension) */
            printf("%u", (uint32_t)get_register(REG_A0));
            fflush(stdout);
            break;

        default:
            fprintf(stderr, "Runtime Error: Unsupported syscall code %d\n", code);
            sim_state.runtime_error = true;
            break;
    }
}

/* ==================== I-Type Arithmetic & Logic ==================== */

void execute_addi(Instruction inst) {
    uint32_t a = (uint32_t)get_register(inst.value.IType.rs);
    uint32_t imm = (uint32_t)(int32_t)(int16_t)inst.value.IType.imm;
    set_register(inst.value.IType.rt, (int32_t)(a + imm));
}

void execute_addiu(Instruction inst) {
    uint32_t a = (uint32_t)get_register(inst.value.IType.rs);
    uint32_t imm = (uint32_t)(int32_t)(int16_t)inst.value.IType.imm;
    set_register(inst.value.IType.rt, (int32_t)(a + imm));
}

void execute_slti(Instruction inst) {
    int32_t a = get_register(inst.value.IType.rs);
    int32_t imm = (int32_t)(int16_t)inst.value.IType.imm;
    set_register(inst.value.IType.rt, (a < imm) ? 1 : 0);
}

void execute_sltiu(Instruction inst) {
    uint32_t a = (uint32_t)get_register(inst.value.IType.rs);
    uint32_t imm = (uint32_t)(int32_t)(int16_t)inst.value.IType.imm;
    set_register(inst.value.IType.rt, (a < imm) ? 1 : 0);
}

void execute_andi(Instruction inst) {
    uint32_t a = (uint32_t)get_register(inst.value.IType.rs);
    uint32_t imm = (uint32_t)inst.value.IType.imm; /* Zero-extended */
    set_register(inst.value.IType.rt, (int32_t)(a & imm));
}

void execute_ori(Instruction inst) {
    uint32_t a = (uint32_t)get_register(inst.value.IType.rs);
    uint32_t imm = (uint32_t)inst.value.IType.imm; /* Zero-extended */
    set_register(inst.value.IType.rt, (int32_t)(a | imm));
}

void execute_xori(Instruction inst) {
    uint32_t a = (uint32_t)get_register(inst.value.IType.rs);
    uint32_t imm = (uint32_t)inst.value.IType.imm; /* Zero-extended */
    set_register(inst.value.IType.rt, (int32_t)(a ^ imm));
}

void execute_lui(Instruction inst) {
    uint32_t imm = (uint32_t)inst.value.IType.imm;
    set_register(inst.value.IType.rt, (int32_t)(imm << 16));
}

/* ==================== I-Type Branches ==================== */

static void apply_branch(uint16_t imm) {
    int32_t offset = (int32_t)(int16_t)imm * 4;
    pc = (uint32_t)((int32_t)pc + offset);
}

void execute_beq(Instruction inst) {
    if (get_register(inst.value.IType.rs) == get_register(inst.value.IType.rt)) {
        apply_branch(inst.value.IType.imm);
    }
}

void execute_bne(Instruction inst) {
    if (get_register(inst.value.IType.rs) != get_register(inst.value.IType.rt)) {
        apply_branch(inst.value.IType.imm);
    }
}

void execute_blez(Instruction inst) {
    if (get_register(inst.value.IType.rs) <= 0) {
        apply_branch(inst.value.IType.imm);
    }
}

void execute_bgtz(Instruction inst) {
    if (get_register(inst.value.IType.rs) > 0) {
        apply_branch(inst.value.IType.imm);
    }
}

void execute_regimm(Instruction inst) {
    int32_t val = get_register(inst.value.IType.rs);
    if (inst.value.IType.rt == 0) { /* bltz */
        if (val < 0) {
            apply_branch(inst.value.IType.imm);
        }
    } else if (inst.value.IType.rt == 1) { /* bgez */
        if (val >= 0) {
            apply_branch(inst.value.IType.imm);
        }
    } else {
        fprintf(stderr, "Runtime Error: Unsupported REGIMM rt=%u\n", inst.value.IType.rt);
        sim_state.runtime_error = true;
    }
}

/* ==================== I-Type Memory Loads & Stores ==================== */

static uint32_t effective_address(Instruction inst) {
    uint32_t base = (uint32_t)get_register(inst.value.IType.rs);
    uint32_t disp = (uint32_t)(int32_t)(int16_t)inst.value.IType.imm;
    return base + disp;
}

void execute_lb(Instruction inst) {
    uint8_t byte_val = 0;
    if (!load_byte_from_memory(effective_address(inst), &byte_val)) {
        sim_state.runtime_error = true;
        return;
    }
    set_register(inst.value.IType.rt, (int32_t)(int8_t)byte_val);
}

void execute_lbu(Instruction inst) {
    uint8_t byte_val = 0;
    if (!load_byte_from_memory(effective_address(inst), &byte_val)) {
        sim_state.runtime_error = true;
        return;
    }
    set_register(inst.value.IType.rt, (int32_t)(uint32_t)byte_val);
}

void execute_lh(Instruction inst) {
    int16_t half_val = 0;
    if (!load_half_from_memory(effective_address(inst), &half_val)) {
        sim_state.runtime_error = true;
        return;
    }
    set_register(inst.value.IType.rt, (int32_t)half_val);
}

void execute_lhu(Instruction inst) {
    int16_t half_val = 0;
    if (!load_half_from_memory(effective_address(inst), &half_val)) {
        sim_state.runtime_error = true;
        return;
    }
    set_register(inst.value.IType.rt, (int32_t)(uint32_t)(uint16_t)half_val);
}

void execute_lw(Instruction inst) {
    int32_t word_val = 0;
    if (!load_word_from_memory(effective_address(inst), &word_val)) {
        sim_state.runtime_error = true;
        return;
    }
    set_register(inst.value.IType.rt, word_val);
}

void execute_sb(Instruction inst) {
    uint8_t byte_val = (uint8_t)(get_register(inst.value.IType.rt) & 0xFF);
    if (!store_byte_to_memory(effective_address(inst), byte_val)) {
        sim_state.runtime_error = true;
    }
}

void execute_sh(Instruction inst) {
    int16_t half_val = (int16_t)(get_register(inst.value.IType.rt) & 0xFFFF);
    if (!store_half_to_memory(effective_address(inst), half_val)) {
        sim_state.runtime_error = true;
    }
}

void execute_sw(Instruction inst) {
    int32_t word_val = get_register(inst.value.IType.rt);
    if (!store_word_to_memory(effective_address(inst), word_val)) {
        sim_state.runtime_error = true;
    }
}

/* ==================== Execution Loop ==================== */

bool step_instruction(void) {
    if (sim_state.halted || sim_state.runtime_error) {
        return false;
    }

    uint32_t text_end = TEXT_BASE + instruction_count * 4u;
    if (pc == text_end) {
        sim_state.halted = true;
        return false;
    }

    if (pc < TEXT_BASE || pc > text_end || (pc & 3u) != 0u) {
        fprintf(stderr, "Runtime Error: PC out of bounds or unaligned (0x%08X)\n", pc);
        sim_state.runtime_error = true;
        return false;
    }

    if (sim_state.max_instructions > 0 &&
        sim_state.instructions_executed >= sim_state.max_instructions) {
        fprintf(stderr,
                "Runtime Error: Execution step limit (%llu) exceeded (possible infinite loop)\n",
                (unsigned long long)sim_state.max_instructions);
        sim_state.runtime_error = true;
        return false;
    }

    uint32_t current_pc = pc;
    uint32_t idx = (current_pc - TEXT_BASE) / 4u;
    Instruction inst = inst_memory[idx];

    /* Advance PC to next sequential instruction before handler executes */
    pc = current_pc + 4u;

    InstructionHandler handler = NULL;
    if (inst.type == R && inst.opcode == 0x00) {
        handler = r_jump_table[inst.value.RType.funct & 0x3Fu];
    } else if (inst.type == R || inst.type == I || inst.type == J) {
        handler = op_jump_table[inst.opcode & 0x3Fu];
    }

    if (handler == NULL) {
        fprintf(stderr,
                "Runtime Error: Unhandled instruction at 0x%08X (opcode=0x%02X, funct=0x%02X)\n",
                current_pc, inst.opcode, inst.value.RType.funct);
        pc = current_pc;
        sim_state.runtime_error = true;
        return false;
    }

    handler(inst);
    sim_state.instructions_executed++;

    if (sim_state.runtime_error) {
        pc = current_pc;
        return false;
    }

    return !sim_state.halted;
}

bool execute_instructions(void) {
    while (step_instruction()) {
        /* Continue until halt, end of text segment, or runtime error */
    }
    return !sim_state.runtime_error;
}
