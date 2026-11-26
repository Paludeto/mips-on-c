#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "encoder.h"
#include "executors.h"
#include "label.h"
#include "memory.h"
#include "menu.h"
#include "parser.h"
#include "register.h"

#define ANSI_RED     "\x1b[31m"
#define ANSI_GREEN   "\x1b[32m"
#define ANSI_YELLOW  "\x1b[33m"
#define ANSI_BLUE    "\x1b[34m"
#define ANSI_MAGENTA "\x1b[35m"
#define ANSI_CYAN    "\x1b[36m"
#define ANSI_BOLD    "\x1b[1m"
#define ANSI_RESET   "\x1b[0m"

static bool read_line(char *buf, size_t size) {
    if (fgets(buf, (int)size, stdin) == NULL) {
        return false;
    }
    size_t len = strlen(buf);
    while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) {
        buf[--len] = '\0';
    }
    return true;
}

static void wait_for_enter(UiLanguage lang) {
    char dummy[16];
    if (lang == LANG_PT) {
        printf("\n%sPressione Enter para continuar...%s", ANSI_YELLOW, ANSI_RESET);
    } else {
        printf("\n%sPress Enter to continue...%s", ANSI_YELLOW, ANSI_RESET);
    }
    fflush(stdout);
    (void)read_line(dummy, sizeof(dummy));
}

void run_step_debugger(UiLanguage lang) {
    char cmd[32];
    char disasm[64];

    if (lang == LANG_PT) {
        printf("%sModo passo a passo: [Enter]=próxima | r=registradores | m=memória | c=continuar | q=sair%s\n",
               ANSI_CYAN, ANSI_RESET);
    } else {
        printf("%sStep debugger: [Enter]=next | r=registers | m=memory | c=continue | q=quit%s\n",
               ANSI_CYAN, ANSI_RESET);
    }

    while (!sim_state.halted && !sim_state.runtime_error) {
        uint32_t text_end = TEXT_BASE + instruction_count * 4u;
        if (pc >= TEXT_BASE && pc < text_end && (pc & 3u) == 0u) {
            uint32_t idx = (pc - TEXT_BASE) / 4u;
            uint32_t word = encode_instruction(inst_memory[idx]);
            format_instruction(inst_memory[idx], pc, disasm, sizeof(disasm));
            printf("\n%s[0x%08X]%s 0x%08X  %s%s%s\n",
                   ANSI_YELLOW, pc, ANSI_RESET, word, ANSI_BOLD, disasm, ANSI_RESET);
        } else {
            break;
        }

        printf("%s(step)> %s", ANSI_MAGENTA, ANSI_RESET);
        fflush(stdout);
        if (!read_line(cmd, sizeof(cmd))) {
            break;
        }

        if (cmd[0] == 'q' || cmd[0] == 'Q') {
            break;
        }
        if (cmd[0] == 'r' || cmd[0] == 'R') {
            print_reg_table();
            continue;
        }
        if (cmd[0] == 'm' || cmd[0] == 'M') {
            print_data_memory(DATA_BASE, 0);
            continue;
        }
        if (cmd[0] == 'c' || cmd[0] == 'C') {
            execute_instructions();
            break;
        }

        step_instruction();
    }

    if (sim_state.runtime_error) {
        printf("\n%s%s%s\n", ANSI_RED,
               (lang == LANG_PT) ? "Execução interrompida por erro em tempo de execução."
                                 : "Execution stopped due to a runtime error.",
               ANSI_RESET);
    } else if (sim_state.halted || pc == TEXT_BASE + instruction_count * 4u) {
        printf("\n%s%s (%llu %s, exit=%d)%s\n",
               ANSI_GREEN,
               (lang == LANG_PT) ? "Programa finalizado" : "Program finished",
               (unsigned long long)sim_state.instructions_executed,
               (lang == LANG_PT) ? "instruções" : "instructions",
               sim_state.exit_code,
               ANSI_RESET);
    }
}

int menu(UiLanguage initial_lang) {
    UiLanguage lang = initial_lang;
    bool file_loaded = false;
    bool has_executed = false;
    char filepath[512] = "";
    char input[64];

    for (;;) {
        printf("\n%s============================================%s\n", ANSI_CYAN, ANSI_RESET);
        if (lang == LANG_PT) {
            printf("%s         MIPS32 SIMULATOR (mips-on-c)%s\n", ANSI_BOLD, ANSI_RESET);
            printf("%s============================================%s\n", ANSI_CYAN, ANSI_RESET);
            if (file_loaded) {
                printf(" Arquivo: %s%s%s (%u instruções)\n",
                       ANSI_YELLOW, filepath, ANSI_RESET, instruction_count);
            } else {
                printf(" Arquivo: %s(nenhum carregado)%s\n", ANSI_YELLOW, ANSI_RESET);
            }
            printf("%s--------------------------------------------%s\n", ANSI_CYAN, ANSI_RESET);
            printf(" %s1.%s Carregar arquivo (.s / .asm)\n", ANSI_GREEN, ANSI_RESET);
            printf(" %s2.%s Executar programa\n", ANSI_GREEN, ANSI_RESET);
            printf(" %s3.%s Executar passo a passo (debugger)\n", ANSI_GREEN, ANSI_RESET);
            printf(" %s4.%s Imprimir tabela de registradores\n", ANSI_GREEN, ANSI_RESET);
            printf(" %s5.%s Imprimir código de máquina (hex/bin)\n", ANSI_GREEN, ANSI_RESET);
            printf(" %s6.%s Imprimir tabela de labels\n", ANSI_GREEN, ANSI_RESET);
            printf(" %s7.%s Inspecionar memória de dados\n", ANSI_GREEN, ANSI_RESET);
            printf(" %s8.%s Mudar idioma (PT-BR -> EN)\n", ANSI_GREEN, ANSI_RESET);
            printf(" %s9.%s Sair\n", ANSI_GREEN, ANSI_RESET);
            printf("%s============================================%s\n", ANSI_CYAN, ANSI_RESET);
            printf("Escolha uma opção: %s", ANSI_MAGENTA);
        } else {
            printf("%s         MIPS32 SIMULATOR (mips-on-c)%s\n", ANSI_BOLD, ANSI_RESET);
            printf("%s============================================%s\n", ANSI_CYAN, ANSI_RESET);
            if (file_loaded) {
                printf(" File: %s%s%s (%u instructions)\n",
                       ANSI_YELLOW, filepath, ANSI_RESET, instruction_count);
            } else {
                printf(" File: %s(none loaded)%s\n", ANSI_YELLOW, ANSI_RESET);
            }
            printf("%s--------------------------------------------%s\n", ANSI_CYAN, ANSI_RESET);
            printf(" %s1.%s Load assembly file (.s / .asm)\n", ANSI_GREEN, ANSI_RESET);
            printf(" %s2.%s Run program\n", ANSI_GREEN, ANSI_RESET);
            printf(" %s3.%s Step-by-step debugger\n", ANSI_GREEN, ANSI_RESET);
            printf(" %s4.%s Print register table\n", ANSI_GREEN, ANSI_RESET);
            printf(" %s5.%s Print machine code (hex/bin)\n", ANSI_GREEN, ANSI_RESET);
            printf(" %s6.%s Print label table\n", ANSI_GREEN, ANSI_RESET);
            printf(" %s7.%s Inspect data memory\n", ANSI_GREEN, ANSI_RESET);
            printf(" %s8.%s Switch language (EN -> PT-BR)\n", ANSI_GREEN, ANSI_RESET);
            printf(" %s9.%s Exit\n", ANSI_GREEN, ANSI_RESET);
            printf("%s============================================%s\n", ANSI_CYAN, ANSI_RESET);
            printf("Select an option: %s", ANSI_MAGENTA);
        }
        fflush(stdout);

        if (!read_line(input, sizeof(input))) {
            printf("%s\n", ANSI_RESET);
            return EXIT_SUCCESS;
        }
        printf("%s", ANSI_RESET);

        char *p = input;
        if ((unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF) {
            p += 3;
        }
        while (isspace((unsigned char)*p)) {
            p++;
        }
        char *endptr = NULL;
        long op = strtol(p, &endptr, 10);
        while (endptr != NULL && isspace((unsigned char)*endptr)) {
            endptr++;
        }
        if (endptr == p || *endptr != '\0') {
            op = -1;
        }

        switch (op) {
            case 1: {
                printf("%s%s%s", ANSI_BLUE,
                       (lang == LANG_PT) ? "Digite o caminho do arquivo: " : "Enter file path: ",
                       ANSI_RESET);
                fflush(stdout);

                if (!read_line(filepath, sizeof(filepath))) {
                    return EXIT_SUCCESS;
                }

                /* Strip optional surrounding quotes from pasted Windows paths */
                size_t len = strlen(filepath);
                if (len >= 2 && filepath[0] == '"' && filepath[len - 1] == '"') {
                    memmove(filepath, filepath + 1, len - 2);
                    filepath[len - 2] = '\0';
                }

                if (parse_file(filepath) == 0) {
                    file_loaded = true;
                    has_executed = false;
                    printf("%s%s (%u %s, %u labels)%s\n",
                           ANSI_GREEN,
                           (lang == LANG_PT) ? "Arquivo carregado com sucesso" : "File loaded successfully",
                           instruction_count,
                           (lang == LANG_PT) ? "instruções" : "instructions",
                           curr_label,
                           ANSI_RESET);
                } else {
                    file_loaded = false;
                    has_executed = false;
                    printf("%s%s%s\n", ANSI_RED,
                           (lang == LANG_PT) ? "Falha ao carregar o arquivo." : "Failed to load file.",
                           ANSI_RESET);
                }
                wait_for_enter(lang);
                break;
            }

            case 2: {
                if (!file_loaded) {
                    printf("%s%s%s\n", ANSI_RED,
                           (lang == LANG_PT) ? "Erro: carregue um arquivo primeiro."
                                             : "Error: load a file first.",
                           ANSI_RESET);
                    wait_for_enter(lang);
                    break;
                }

                /* Re-parse before re-running so .data memory starts fresh */
                if (has_executed) {
                    if (parse_file(filepath) != 0) {
                        printf("%s%s%s\n", ANSI_RED,
                               (lang == LANG_PT) ? "Erro ao recarregar o arquivo."
                                                 : "Error reloading file.",
                               ANSI_RESET);
                        wait_for_enter(lang);
                        break;
                    }
                }

                printf("%s%s%s\n", ANSI_YELLOW,
                       (lang == LANG_PT) ? "--- Saída do programa ---" : "--- Program Output ---",
                       ANSI_RESET);

                bool ok = execute_instructions();
                has_executed = true;

                printf("\n%s-------------------------%s\n", ANSI_YELLOW, ANSI_RESET);
                if (ok) {
                    printf("%s%s (%llu %s, exit=%d)%s\n",
                           ANSI_GREEN,
                           (lang == LANG_PT) ? "Execução concluída" : "Execution completed",
                           (unsigned long long)sim_state.instructions_executed,
                           (lang == LANG_PT) ? "instruções" : "instructions",
                           sim_state.exit_code,
                           ANSI_RESET);
                } else {
                    printf("%s%s%s\n", ANSI_RED,
                           (lang == LANG_PT) ? "Execução falhou com erro em tempo de execução."
                                             : "Execution failed with a runtime error.",
                           ANSI_RESET);
                }
                wait_for_enter(lang);
                break;
            }

            case 3: {
                if (!file_loaded) {
                    printf("%s%s%s\n", ANSI_RED,
                           (lang == LANG_PT) ? "Erro: carregue um arquivo primeiro."
                                             : "Error: load a file first.",
                           ANSI_RESET);
                    wait_for_enter(lang);
                    break;
                }
                if (has_executed) {
                    if (parse_file(filepath) != 0) {
                        wait_for_enter(lang);
                        break;
                    }
                }
                run_step_debugger(lang);
                has_executed = true;
                wait_for_enter(lang);
                break;
            }

            case 4:
                if (!file_loaded) {
                    printf("%s%s%s\n", ANSI_RED,
                           (lang == LANG_PT) ? "Erro: carregue um arquivo primeiro."
                                             : "Error: load a file first.",
                           ANSI_RESET);
                } else {
                    print_reg_table();
                }
                wait_for_enter(lang);
                break;

            case 5:
                if (!file_loaded) {
                    printf("%s%s%s\n", ANSI_RED,
                           (lang == LANG_PT) ? "Erro: carregue um arquivo primeiro."
                                             : "Error: load a file first.",
                           ANSI_RESET);
                } else {
                    encode_inst_arr(inst_memory, instruction_count);
                }
                wait_for_enter(lang);
                break;

            case 6:
                if (!file_loaded) {
                    printf("%s%s%s\n", ANSI_RED,
                           (lang == LANG_PT) ? "Erro: carregue um arquivo primeiro."
                                             : "Error: load a file first.",
                           ANSI_RESET);
                } else {
                    print_label_list();
                }
                wait_for_enter(lang);
                break;

            case 7:
                if (!file_loaded) {
                    printf("%s%s%s\n", ANSI_RED,
                           (lang == LANG_PT) ? "Erro: carregue um arquivo primeiro."
                                             : "Error: load a file first.",
                           ANSI_RESET);
                } else {
                    print_data_memory(DATA_BASE, 0);
                }
                wait_for_enter(lang);
                break;

            case 8:
                lang = (lang == LANG_PT) ? LANG_EN : LANG_PT;
                break;

            case 9:
                printf("%s%s%s\n", ANSI_MAGENTA,
                       (lang == LANG_PT) ? "Saindo do simulador..." : "Exiting simulator...",
                       ANSI_RESET);
                return EXIT_SUCCESS;

            default:
                printf("%s%s%s\n", ANSI_RED,
                       (lang == LANG_PT) ? "Opção inválida. Tente novamente."
                                         : "Invalid option. Please try again.",
                       ANSI_RESET);
                break;
        }
    }
}
