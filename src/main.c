/**
 * @file main.c
 * @author Gabriel Paludeto, Julia Romanetto Dos Santos
 * @brief Entry point for the mips-on-c MIPS32 assembler and simulator.
 */

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include "encoder.h"
#include "executors.h"
#include "label.h"
#include "memory.h"
#include "menu.h"
#include "parser.h"
#include "register.h"

#define APP_VERSION "1.0.0"

static void enable_console_utf8(void) {
#ifdef _WIN32
    SetConsoleOutputCP(65001u);
    SetConsoleCP(65001u);
#endif
}

static void print_usage(const char *prog) {
    printf("mips-on-c v%s - MIPS32 Assembler & Simulator\n\n", APP_VERSION);
    printf("Usage:\n");
    printf("  %s                          Launch interactive menu\n", prog);
    printf("  %s [options] <file.s>       Assemble and execute a MIPS assembly file\n\n", prog);
    printf("Options:\n");
    printf("  -r, --regs                  Print register table after execution\n");
    printf("  -b, --bin                   Print assembled machine code (hex, binary, disassembly)\n");
    printf("  -l, --labels                Print symbol (label) table\n");
    printf("  -m, --mem                   Print data segment memory dump\n");
    printf("  -a, --assemble-only         Assemble and validate without executing\n");
    printf("  -s, --step                  Run in interactive step-by-step debugger mode\n");
    printf("      --max-steps <N>         Set maximum instruction limit (0 = unlimited)\n");
    printf("      --lang <en|pt>          Set interactive menu language (default: en)\n");
    printf("  -v, --version               Print version information\n");
    printf("  -h, --help                  Show this help message\n");
}

int main(int argc, char **argv) {
    enable_console_utf8();

    const char *file_path = NULL;
    bool show_regs = false;
    bool show_bin = false;
    bool show_labels = false;
    bool show_mem = false;
    bool assemble_only = false;
    bool step_mode = false;
    UiLanguage lang = LANG_EN;

    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];
        if (strcmp(arg, "-h") == 0 || strcmp(arg, "--help") == 0) {
            print_usage(argv[0]);
            return EXIT_SUCCESS;
        } else if (strcmp(arg, "-v") == 0 || strcmp(arg, "--version") == 0) {
            printf("mips-on-c %s\n", APP_VERSION);
            return EXIT_SUCCESS;
        } else if (strcmp(arg, "-r") == 0 || strcmp(arg, "--regs") == 0) {
            show_regs = true;
        } else if (strcmp(arg, "-b") == 0 || strcmp(arg, "--bin") == 0) {
            show_bin = true;
        } else if (strcmp(arg, "-l") == 0 || strcmp(arg, "--labels") == 0) {
            show_labels = true;
        } else if (strcmp(arg, "-m") == 0 || strcmp(arg, "--mem") == 0) {
            show_mem = true;
        } else if (strcmp(arg, "-a") == 0 || strcmp(arg, "--assemble-only") == 0) {
            assemble_only = true;
        } else if (strcmp(arg, "-s") == 0 || strcmp(arg, "--step") == 0) {
            step_mode = true;
        } else if (strcmp(arg, "--lang") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Error: --lang requires an argument (pt or en)\n");
                return EXIT_FAILURE;
            }
            i++;
            if (strcmp(argv[i], "en") == 0 || strcmp(argv[i], "EN") == 0) {
                lang = LANG_EN;
            } else if (strcmp(argv[i], "pt") == 0 || strcmp(argv[i], "PT") == 0) {
                lang = LANG_PT;
            } else {
                fprintf(stderr, "Error: Unsupported language '%s' (use 'pt' or 'en')\n", argv[i]);
                return EXIT_FAILURE;
            }
        } else if (strcmp(arg, "--max-steps") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Error: --max-steps requires a numeric argument\n");
                return EXIT_FAILURE;
            }
            i++;
            char *endptr = NULL;
            unsigned long long limit = strtoull(argv[i], &endptr, 10);
            if (endptr == argv[i] || *endptr != '\0') {
                fprintf(stderr, "Error: Invalid --max-steps value '%s'\n", argv[i]);
                return EXIT_FAILURE;
            }
            sim_state.max_instructions = (uint64_t)limit;
        } else if (arg[0] == '-') {
            fprintf(stderr, "Error: Unknown option '%s' (use --help for usage)\n", arg);
            return EXIT_FAILURE;
        } else {
            if (file_path != NULL) {
                fprintf(stderr, "Error: Multiple input files specified ('%s' and '%s')\n",
                        file_path, arg);
                return EXIT_FAILURE;
            }
            file_path = arg;
        }
    }

    if (file_path == NULL) {
        return menu(lang);
    }

    if (parse_file(file_path) != 0) {
        return EXIT_FAILURE;
    }

    if (show_labels) {
        print_label_list();
    }
    if (show_bin) {
        encode_inst_arr(inst_memory, instruction_count);
    }

    if (!assemble_only) {
        if (step_mode) {
            run_step_debugger(lang);
        } else if (!execute_instructions()) {
            return EXIT_FAILURE;
        }
    }

    if (show_regs) {
        print_reg_table();
    }
    if (show_mem) {
        print_data_memory(DATA_BASE, 0);
    }

    return sim_state.exit_code;
}
