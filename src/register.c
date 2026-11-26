#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "memory.h"
#include "register.h"

Register r_array[REG_NUM];
uint32_t pc = TEXT_BASE;
int32_t reg_hi = 0;
int32_t reg_lo = 0;

static const char *const valid_registers[REG_NUM] = {
    "$zero", "$at", "$v0", "$v1",
    "$a0",   "$a1", "$a2", "$a3",
    "$t0",   "$t1", "$t2", "$t3",
    "$t4",   "$t5", "$t6", "$t7",
    "$s0",   "$s1", "$s2", "$s3",
    "$s4",   "$s5", "$s6", "$s7",
    "$t8",   "$t9", "$k0", "$k1",
    "$gp",   "$sp", "$fp", "$ra"
};

void init_registers(void) {
    for (int i = 0; i < REG_NUM; i++) {
        strncpy(r_array[i].name, valid_registers[i], sizeof(r_array[i].name) - 1);
        r_array[i].name[sizeof(r_array[i].name) - 1] = '\0';
        r_array[i].number = i;
        r_array[i].value = 0;
    }

    r_array[REG_GP].value = (int32_t)DATA_BASE;
    r_array[REG_SP].value = (int32_t)STACK_INIT_ADDR;
    pc = TEXT_BASE;
    reg_hi = 0;
    reg_lo = 0;
}

int32_t get_register(int index) {
    if (index <= 0 || index >= REG_NUM) {
        return 0;
    }
    return r_array[index].value;
}

void set_register(int index, int32_t value) {
    if (index <= 0 || index >= REG_NUM) {
        return; /* $zero is hardwired to 0 */
    }
    r_array[index].value = value;
}

int get_register_index(const char *reg) {
    if (reg == NULL || reg[0] != '$') {
        return -1;
    }

    /* Standard alias $s8 -> $fp (30) */
    if (strcmp(reg, "$s8") == 0) {
        return REG_FP;
    }

    for (int i = 0; i < REG_NUM; i++) {
        if (strcmp(reg, valid_registers[i]) == 0) {
            return i;
        }
    }

    /* Numeric register syntax: $0 .. $31 */
    if (isdigit((unsigned char)reg[1])) {
        char *endptr = NULL;
        long idx = strtol(reg + 1, &endptr, 10);
        if (endptr != reg + 1 && *endptr == '\0' && idx >= 0 && idx < REG_NUM) {
            return (int)idx;
        }
    }

    return -1;
}

void print_reg_table(void) {
    printf("+--------+------+-------------+------------+   +--------+------+-------------+------------+\n");
    printf("| Reg    | Num  | Decimal     | Hex        |   | Reg    | Num  | Decimal     | Hex        |\n");
    printf("+--------+------+-------------+------------+   +--------+------+-------------+------------+\n");

    for (int i = 0; i < REG_NUM / 2; i++) {
        int j = i + (REG_NUM / 2);
        printf("| %-6s | $%-3d | %11d | 0x%08X |   | %-6s | $%-3d | %11d | 0x%08X |\n",
               r_array[i].name, r_array[i].number, r_array[i].value, (uint32_t)r_array[i].value,
               r_array[j].name, r_array[j].number, r_array[j].value, (uint32_t)r_array[j].value);
    }

    printf("+--------+------+-------------+------------+   +--------+------+-------------+------------+\n");
    printf("| PC: 0x%08X   | HI: %11d (0x%08X)   | LO: %11d (0x%08X)             |\n",
           pc, reg_hi, (uint32_t)reg_hi, reg_lo, (uint32_t)reg_lo);
    printf("+-----------------------------------------------------------------------------------------+\n");
}
