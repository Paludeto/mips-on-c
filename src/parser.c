#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "executors.h"
#include "label.h"
#include "memory.h"
#include "parser.h"
#include "register.h"
#include "validator.h"

#define MAX_LINE_LEN      1024
#define MAX_TOKENS        128
#define MAX_PENDING_LABEL 16

typedef enum SectionMode {
    SEC_TEXT,
    SEC_DATA
} SectionMode;

typedef struct ParseContext {
    SectionMode mode;
    bool is_first_pass;
    uint32_t pass1_text_pc;
    char pending_labels[MAX_PENDING_LABEL][MAX_LABEL_LEN];
    int pending_count;
} ParseContext;

void clean_line(char *line) {
    if (line == NULL) {
        return;
    }

    bool in_double = false;
    bool in_single = false;
    bool escaped = false;

    /* Strip '#' comments outside quotes */
    for (char *p = line; *p != '\0'; p++) {
        if (escaped) {
            escaped = false;
            continue;
        }
        if (*p == '\\' && (in_double || in_single)) {
            escaped = true;
            continue;
        }
        if (*p == '"' && !in_single) {
            in_double = !in_double;
        } else if (*p == '\'' && !in_double) {
            in_single = !in_single;
        } else if (*p == '#' && !in_double && !in_single) {
            *p = '\0';
            break;
        }
    }

    /* Trim trailing whitespace */
    size_t len = strlen(line);
    while (len > 0 && isspace((unsigned char)line[len - 1])) {
        line[--len] = '\0';
    }

    /* Trim leading whitespace in-place */
    char *start = line;
    while (*start != '\0' && isspace((unsigned char)*start)) {
        start++;
    }
    if (start != line) {
        memmove(line, start, strlen(start) + 1);
    }
}

/**
 * @brief Tokenizes a cleaned line while preserving quoted strings, char literals,
 *        and splitting "label:rest" into "label:" and "rest".
 */
static bool split_tokens(char *line, char **tokens, int max_tokens, int *out_count, int line_num) {
    int count = 0;
    char *p = line;

    while (*p != '\0') {
        while (*p != '\0' && (isspace((unsigned char)*p) || *p == ',')) {
            p++;
        }
        if (*p == '\0') {
            break;
        }

        if (count >= max_tokens) {
            fprintf(stderr, "Error (line %d): Too many tokens on a single line (max %d)\n",
                    line_num, max_tokens);
            return false;
        }

        /* Double-quoted string literal */
        if (*p == '"') {
            char *start = p;
            p++;
            bool escaped = false;
            bool closed = false;
            while (*p != '\0') {
                if (escaped) {
                    escaped = false;
                } else if (*p == '\\') {
                    escaped = true;
                } else if (*p == '"') {
                    p++;
                    closed = true;
                    break;
                }
                p++;
            }
            if (!closed) {
                fprintf(stderr, "Error (line %d): Unterminated string literal\n", line_num);
                return false;
            }
            if (*p != '\0') {
                /* Ensure null termination if followed directly by comma/space */
                if (isspace((unsigned char)*p) || *p == ',') {
                    *p = '\0';
                    p++;
                } else {
                    fprintf(stderr, "Error (line %d): Unexpected character '%c' after string literal\n",
                            line_num, *p);
                    return false;
                }
            }
            tokens[count++] = start;
            continue;
        }

        /* Single-quoted character literal */
        if (*p == '\'') {
            char *start = p;
            p++;
            bool escaped = false;
            bool closed = false;
            while (*p != '\0') {
                if (escaped) {
                    escaped = false;
                } else if (*p == '\\') {
                    escaped = true;
                } else if (*p == '\'') {
                    p++;
                    closed = true;
                    break;
                }
                p++;
            }
            if (!closed) {
                fprintf(stderr, "Error (line %d): Unterminated character literal\n", line_num);
                return false;
            }
            if (*p != '\0') {
                if (isspace((unsigned char)*p) || *p == ',') {
                    *p = '\0';
                    p++;
                } else {
                    fprintf(stderr, "Error (line %d): Unexpected character '%c' after char literal\n",
                            line_num, *p);
                    return false;
                }
            }
            tokens[count++] = start;
            continue;
        }

        /* Normal token (stop on whitespace, comma, or immediately after ':' for labels) */
        char *start = p;
        while (*p != '\0' && !isspace((unsigned char)*p) && *p != ',' && *p != ':') {
            p++;
        }

        if (*p == ':') {
            /* Include ':' in the label token; if immediately followed by text, shift right by 1?
               Easier: replace ':' with '\0' only after checking, OR copy into scratch buffer!
               Wait: if we have `foo:addi`, we can't insert '\0' without overwriting 'a'.
               So handle inline label by keeping a separate label buffer or checking caller! */
            if (p[1] != '\0' && !isspace((unsigned char)p[1])) {
                /* Shift remainder right by 1 is unsafe for fixed buffer; instead return split via
                   caller? Wait: `line` has room because we allocate MAX_LINE_LEN + 2 in caller! */
                size_t rem_len = strlen(p + 1);
                memmove(p + 2, p + 1, rem_len + 1);
                p[1] = '\0';
                tokens[count++] = start;
                p += 2;
                continue;
            }
            p++;
            if (*p != '\0') {
                *p = '\0';
                p++;
            }
            tokens[count++] = start;
            continue;
        }

        if (*p != '\0') {
            *p = '\0';
            p++;
        }
        tokens[count++] = start;
    }

    *out_count = count;
    return true;
}

static bool flush_pending_data_labels(ParseContext *ctx, uint32_t align) {
    if (ctx->pending_count == 0) {
        return true;
    }
    uint32_t addr = current_data_address;
    if (align > 1u) {
        uint32_t rem = addr % align;
        if (rem != 0u) {
            addr += (align - rem);
        }
    }
    for (int i = 0; i < ctx->pending_count; i++) {
        if (!add_label(ctx->pending_labels[i], addr)) {
            return false;
        }
    }
    ctx->pending_count = 0;
    return true;
}

static bool process_line(char *line, ParseContext *ctx, int line_num) {
    clean_line(line);
    if (line[0] == '\0') {
        return true;
    }

    char *tokens[MAX_TOKENS];
    int token_count = 0;
    if (!split_tokens(line, tokens, MAX_TOKENS, &token_count, line_num)) {
        return false;
    }
    if (token_count == 0) {
        return true;
    }

    int idx = 0;

    /* Handle one or more leading labels on the line (e.g., "main:" or "L1: L2: addi ...") */
    while (idx < token_count) {
        char *tok = tokens[idx];
        size_t len = strlen(tok);
        if (len > 0 && tok[len - 1] == ':' && !is_data_field(tok) && !is_text_field(tok)) {
            tok[len - 1] = '\0';
            if (!is_label(tok)) {
                fprintf(stderr, "Error (line %d): Invalid label name '%s'\n", line_num, tok);
                return false;
            }
            if (ctx->is_first_pass) {
                if (ctx->mode == SEC_TEXT) {
                    if (!add_label(tok, ctx->pass1_text_pc)) {
                        return false;
                    }
                } else {
                    if (ctx->pending_count >= MAX_PENDING_LABEL) {
                        fprintf(stderr, "Error (line %d): Too many consecutive pending data labels\n", line_num);
                        return false;
                    }
                    strncpy(ctx->pending_labels[ctx->pending_count], tok, MAX_LABEL_LEN - 1);
                    ctx->pending_labels[ctx->pending_count][MAX_LABEL_LEN - 1] = '\0';
                    ctx->pending_count++;
                }
            }
            idx++;
        } else {
            break;
        }
    }

    if (idx >= token_count) {
        return true; /* Line contained only label(s) */
    }

    char *head = tokens[idx];

    /* Section markers */
    if (is_data_field(head)) {
        ctx->mode = SEC_DATA;
        return true;
    }
    if (is_text_field(head)) {
        if (ctx->is_first_pass) {
            if (!flush_pending_data_labels(ctx, 1u)) {
                return false;
            }
        }
        ctx->mode = SEC_TEXT;
        return true;
    }

    /* Informational directives (.globl, .global, .extern) */
    if (is_ignored_directive(head)) {
        return true;
    }

    int rem_count = token_count - idx;
    char **rem_tokens = &tokens[idx];

    if (ctx->mode == SEC_DATA) {
        if (ctx->is_first_pass) {
            uint32_t align = 1u;
            get_data_directive_alignment(head, rem_tokens, rem_count, &align);
            if (!flush_pending_data_labels(ctx, align)) {
                return false;
            }
            if (!validate_data_field(rem_tokens, rem_count, line_num)) {
                return false;
            }
        }
        return true;
    }

    /* SEC_TEXT */
    char **operands = (rem_count > 1) ? &rem_tokens[1] : NULL;
    int operand_count = rem_count - 1;

    if (ctx->is_first_pass) {
        uint32_t slots = get_expanded_instruction_count(head, operands, operand_count);
        if (slots == 0) {
            fprintf(stderr, "Error (line %d): Unknown instruction '%s'\n", line_num, head);
            return false;
        }
        ctx->pass1_text_pc += slots * 4u;
        return true;
    }

    return validate_and_assemble_inst(head, operands, operand_count, line_num);
}

static int parse_buffer(const char *source) {
    initialize_memory();
    reset_labels();
    reset_simulator_state();

    /* Skip optional UTF-8 BOM */
    if ((unsigned char)source[0] == 0xEF &&
        (unsigned char)source[1] == 0xBB &&
        (unsigned char)source[2] == 0xBF) {
        source += 3;
    }

    /* Two passes over the source buffer */
    for (int pass = 0; pass < 2; pass++) {
        ParseContext ctx;
        memset(&ctx, 0, sizeof(ctx));
        ctx.mode = SEC_TEXT;
        ctx.is_first_pass = (pass == 0);
        ctx.pass1_text_pc = TEXT_BASE;

        const char *cursor = source;
        int line_num = 1;
        char line_buf[MAX_LINE_LEN * 2]; /* Extra room for inline label splitting */

        while (*cursor != '\0') {
            const char *nl = strchr(cursor, '\n');
            size_t len = (nl != NULL) ? (size_t)(nl - cursor) : strlen(cursor);
            if (len >= MAX_LINE_LEN) {
                fprintf(stderr, "Error (line %d): Line exceeds maximum length (%d)\n",
                        line_num, MAX_LINE_LEN);
                initialize_memory();
                reset_labels();
                return 1;
            }

            memcpy(line_buf, cursor, len);
            line_buf[len] = '\0';

            if (!process_line(line_buf, &ctx, line_num)) {
                initialize_memory();
                reset_labels();
                return 1;
            }

            cursor = (nl != NULL) ? (nl + 1) : (cursor + len);
            line_num++;
        }

        if (ctx.is_first_pass) {
            if (!flush_pending_data_labels(&ctx, 1u)) {
                initialize_memory();
                reset_labels();
                return 1;
            }
        }
    }

    return 0;
}

int parse_string(const char *source) {
    if (source == NULL) {
        fprintf(stderr, "Error: NULL source buffer\n");
        return 1;
    }
    return parse_buffer(source);
}

int parse_file(const char *file_name) {
    if (file_name == NULL || file_name[0] == '\0') {
        fprintf(stderr, "Error: Empty file path\n");
        return 1;
    }

    FILE *fp = fopen(file_name, "rb");
    if (fp == NULL) {
        fprintf(stderr, "Error: Could not open file '%s'\n", file_name);
        return 1;
    }

    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        fprintf(stderr, "Error: Failed to seek file '%s'\n", file_name);
        return 1;
    }

    long file_size = ftell(fp);
    if (file_size < 0) {
        fclose(fp);
        fprintf(stderr, "Error: Failed to determine size of '%s'\n", file_name);
        return 1;
    }
    rewind(fp);

    char *buffer = (char *)malloc((size_t)file_size + 1u);
    if (buffer == NULL) {
        fclose(fp);
        fprintf(stderr, "Error: Out of memory reading '%s'\n", file_name);
        return 1;
    }

    size_t read_bytes = fread(buffer, 1, (size_t)file_size, fp);
    fclose(fp);
    buffer[read_bytes] = '\0';

    int status = parse_buffer(buffer);
    free(buffer);
    return status;
}
