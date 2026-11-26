<div align="center">

# mips-on-c

**A lightweight, zero-dependency MIPS32 assembler, disassembler, and simulator written in standard C11.**

[![Language](https://img.shields.io/badge/C-11-00599C?style=flat-square&logo=c&logoColor=white)](#)
[![Architecture](https://img.shields.io/badge/ISA-MIPS32-4E9A06?style=flat-square)](#supported-instruction-set)
[![Build](https://img.shields.io/badge/Build-CMake%20%7C%20Make%20%7C%20GCC-blue?style=flat-square)](#building)
[![License](https://img.shields.io/badge/License-MIT-yellow?style=flat-square)](LICENSE)

**English** | [Português (BR)](README.pt-BR.md)

</div>

---

## Overview

`mips-on-c` parses MIPS32 assembly files (`.s` / `.asm`), validates syntax and operand ranges with line-numbered diagnostics, expands pseudo-instructions into standard 32-bit MIPS32 machine words, and executes them on a simulated big-endian MIPS32 processor with full register (`$zero`–`$ra`, `PC`, `HI`, `LO`) and memory inspection.

It supports both a **bilingual interactive terminal menu** (with a built-in step-by-step debugger) and a **scriptable CLI mode** for direct execution, disassembly, and debugging.

---

## Features

- **Two-Pass MIPS32 Assembler**: Forward and backward label resolution across `.text` and `.data`, automatic data alignment, string escape sequences (`\n`, `\t`, `\r`, `\\`, `\"`, `\0`), decimal/hex/binary/character immediates, and UTF-8 BOM handling.
- **Authentic MIPS32 Binary Encoding & Disassembly**: Encodes instructions into exact 32-bit MIPS32 machine words (compatible with MARS/SPIM) and prints side-by-side address, hex, 32-bit binary, and disassembly tables.
- **Complete Core ISA**: Arithmetic, bitwise, shifts, 64-bit multiply/divide (`HI`/`LO`), `mul`, signed/unsigned comparisons, branches, jumps & function calls (`jal`, `jr`, `jalr`), byte/halfword/word memory loads & stores, and 18 common pseudo-instructions.
- **MARS/SPIM-Compatible Memory Model**:
  - `.text` segment starting at `0x00400000`
  - `.data` segment starting at `0x10010000` (big-endian, 2 MB data + stack)
  - `$sp` initialized at `0x10210000` (top of stack) and `$gp` at `0x10010000`
  - `$zero` hardwired to `0`, alignment checks, bounds checks, and infinite-loop step limit protection
- **Interactive Debugger & CLI**: Step through instructions one by one (`Enter`, `r`, `m`, `c`, `q`), inspect registers in decimal/hex, dump data memory in hex+ASCII, or pass CLI flags (`-r`, `-b`, `-l`, `-m`, `-s`, `-a`).
- **Zero External Dependencies**: Pure portable C11 that compiles cleanly with `-Wall -Wextra -Wpedantic` on Linux, macOS, and Windows.

---

## Project Structure

```text
mips-on-c/
├── include/                # Public C headers
│   ├── encoder.h           # 32-bit MIPS32 encoder & disassembler
│   ├── executors.h         # Instruction execution engine & syscalls
│   ├── instructions.h      # ISA metadata & R-type/opcode jump tables
│   ├── label.h             # Symbol table
│   ├── memory.h            # Simulated text/data/stack memory (big-endian)
│   ├── menu.h              # Interactive menu & step debugger
│   ├── parser.h            # Two-pass assembly parser
│   ├── register.h          # 32 GPRs + PC, HI, LO
│   └── validator.h         # Operand validation & pseudo-instruction expansion
├── src/                    # C11 implementation files
├── examples/               # Sample MIPS32 programs
│   ├── hello.s             # Hello World (syscall 4 & 10)
│   ├── factorial.s         # Recursive factorial using $sp and $ra
│   ├── fibonacci.s         # Iterative Fibonacci sequence
│   └── array_sum.s         # Summing a .word array in .data
├── tests/
│   └── test_simulator.c    # Automated unit & integration test suite
├── CMakeLists.txt          # CMake + CTest configuration
├── Makefile                # Direct Make build
├── README.md               # Documentation (English)
├── README.pt-BR.md         # Documentation (Portuguese)
└── LICENSE                 # MIT License
```

---

## Building

### Prerequisites

- Any C11 compiler (`gcc`, `clang`, or `MSVC`)
- Optionally `cmake` (3.10+) or `make`

### Option 1: CMake (Recommended)

```bash
cmake -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

### Option 2: Make

```bash
make
make test
```

### Option 3: Direct GCC (Linux / macOS / Windows MSYS2)

```bash
mkdir -p build
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude src/*.c -o build/mips_simulator
```

---

## Usage

### Interactive Mode

Run without arguments to open the interactive menu (English by default; switch between English and Portuguese anytime via option `8`, or pass `--lang pt`):

```bash
./build/mips_simulator
```

Menu options:
1. Load assembly file (`.s` / `.asm`) from any relative or absolute path
2. Run loaded program
3. Step-by-step debugger (`[Enter]` step, `r` registers, `m` memory, `c` continue, `q` quit)
4. Print register table (`$zero`–`$ra`, `PC`, `HI`, `LO` in decimal and hex)
5. Print machine code (address, hex, 32-bit binary, and disassembly)
6. Print label (symbol) table
7. Inspect data memory (hex + ASCII dump)
8. Switch language (`PT-BR` / `EN`)
9. Exit

### Command-Line (CLI) Mode

```bash
./build/mips_simulator [options] <file.s>
```

| Option | Description |
| :--- | :--- |
| `-r`, `--regs` | Print register table after execution |
| `-b`, `--bin` | Print assembled machine code (hex, 32-bit binary, disassembly) |
| `-l`, `--labels` | Print symbol (label) table |
| `-m`, `--mem` | Print data segment hex + ASCII dump |
| `-a`, `--assemble-only` | Validate and assemble without executing |
| `-s`, `--step` | Run in interactive step-by-step debugger mode |
| `--max-steps <N>` | Set max instruction limit (`0` = unlimited, default `10,000,000`) |
| `--lang <en\|pt>` | Set interactive menu language (`en` or `pt`, default `en`) |
| `-v`, `--version` | Show version information |
| `-h`, `--help` | Show help message |

#### Quick Examples

```bash
# Run recursive factorial (7! = 5040)
./build/mips_simulator examples/factorial.s

# Assemble, print labels, binary/disassembly, run, and dump registers & memory
./build/mips_simulator -l -b -r -m examples/hello.s

# Step-by-step debugging on Fibonacci
./build/mips_simulator -s examples/fibonacci.s
```

#### Sample Output (`./build/mips_simulator -b examples/hello.s`)

```text
+------------+------------+----------------------------------+---------------------------+
| Address    | Hex        | Binary (32-bit)                  | Disassembly               |
+------------+------------+----------------------------------+---------------------------+
| 0x00400000 | 0x24020004 | 00100100000000100000000000000100 | addiu $v0, $zero, 4       |
| 0x00400004 | 0x3C041001 | 00111100000001000001000000000001 | lui $a0, 0x1001           |
| 0x00400008 | 0x34840000 | 00110100100001000000000000000000 | ori $a0, $a0, 0x0000      |
| 0x0040000C | 0x0000000C | 00000000000000000000000000001100 | syscall                   |
| 0x00400010 | 0x2402000A | 00100100000000100000000000001010 | addiu $v0, $zero, 10      |
| 0x00400014 | 0x0000000C | 00000000000000000000000000001100 | syscall                   |
+------------+------------+----------------------------------+---------------------------+
Hello from mips-on-c!
```

---

## Supported Instruction Set

### R-Type & SPECIAL2 Instructions

| Category | Instructions | Syntax |
| :--- | :--- | :--- |
| **Arithmetic** | `add`, `addu`, `sub`, `subu`, `mul` | `op $rd, $rs, $rt` |
| **Bitwise Logic** | `and`, `or`, `xor`, `nor` | `op $rd, $rs, $rt` |
| **Comparisons** | `slt`, `sltu` | `op $rd, $rs, $rt` |
| **Shifts (imm)** | `sll`, `srl`, `sra` | `op $rd, $rt, shamt` |
| **Shifts (reg)** | `sllv`, `srlv`, `srav` | `op $rd, $rt, $rs` |
| **Multiply / Divide** | `mult`, `multu`, `div`, `divu` | `op $rs, $rt` |
| **HI / LO Access** | `mfhi`, `mflo`, `mthi`, `mtlo` | `mfhi $rd` / `mthi $rs` |
| **Jumps & System** | `jr`, `jalr`, `syscall` | `jr $rs` / `jalr [$rd,] $rs` / `syscall` |

### I-Type Instructions

| Category | Instructions | Syntax |
| :--- | :--- | :--- |
| **Arithmetic / Compare** | `addi`, `addiu`, `slti`, `sltiu` | `op $rt, $rs, imm` (sign-extended) |
| **Bitwise Logic** | `andi`, `ori`, `xori` | `op $rt, $rs, uimm` (zero-extended) |
| **Load Upper** | `lui` | `lui $rt, imm` |
| **Branches** | `beq`, `bne` | `op $rs, $rt, label` |
| **Zero Branches** | `blez`, `bgtz`, `bltz`, `bgez` | `op $rs, label` |
| **Memory Loads** | `lb`, `lbu`, `lh`, `lhu`, `lw` | `op $rt, offset($rs)` |
| **Memory Stores** | `sb`, `sh`, `sw` | `op $rt, offset($rs)` |

### J-Type Instructions

| Instruction | Syntax | Behavior |
| :--- | :--- | :--- |
| `j` | `j label` | Unconditional jump |
| `jal` | `jal label` | Jump and link (`$ra = PC + 4`) |

### Pseudo-Instructions (Expanded Automatically)

| Pseudo-Instruction | Expansion |
| :--- | :--- |
| `nop` | `sll $zero, $zero, 0` |
| `move $rd, $rs` | `addu $rd, $rs, $zero` |
| `not $rd, $rs` | `nor $rd, $rs, $zero` |
| `neg $rd, $rs` / `negu $rd, $rs` | `sub` / `subu $rd, $zero, $rs` |
| `li $rt, imm` | `addiu` (16-bit signed), `ori` (16-bit unsigned), or `lui` + `ori` (32-bit) |
| `la $rt, label` | `lui $rt, upper16` + `ori $rt, $rt, lower16` |
| `b label` | `beq $zero, $zero, label` |
| `beqz $rs, label` / `bnez $rs, label` | `beq` / `bne $rs, $zero, label` |
| `blt`, `bgt`, `ble`, `bge` (+ `u` variants) | `slt`/`sltu $at, ...` + `bne`/`beq $at, $zero, label` |

---

## Supported Directives

| Directive | Segment | Description |
| :--- | :--- | :--- |
| `.text` | — | Switch to code segment (`0x00400000`) |
| `.data` | — | Switch to data segment (`0x10010000`) |
| `.globl` / `.global` / `.extern` | Any | Accepted assembler symbol directives |
| `.word v1, v2, ...` | `.data` | Store 32-bit big-endian words (4-byte aligned) |
| `.half v1, v2, ...` | `.data` | Store 16-bit big-endian halfwords (2-byte aligned) |
| `.byte v1, v2, ...` | `.data` | Store 8-bit bytes or char literals (`'A'`) |
| `.asciiz "str"` | `.data` | Store null-terminated string (supports `\n`, `\t`, `\r`, `\\`, `\"`, `\0`) |
| `.ascii "str"` | `.data` | Store string without null terminator |
| `.space N` | `.data` | Reserve `N` zero-initialized bytes |
| `.align N` | `.data` | Align current data address to $2^N$ bytes ($N \in [0, 4]$) |

---

## Supported Syscalls

Load the service code into `$v0` and arguments into `$a0` / `$a1`, then execute `syscall`:

| Code (`$v0`) | Service | Arguments | Result |
| :---: | :--- | :--- | :--- |
| `1` | Print integer | `$a0` = integer | Prints decimal to stdout |
| `4` | Print string | `$a0` = address of null-terminated string | Prints string to stdout |
| `5` | Read integer | — | `$v0` = integer read from stdin |
| `8` | Read string | `$a0` = buffer address, `$a1` = max length | Writes string into memory |
| `10` | Exit | — | Halts execution with status `0` |
| `11` | Print character | `$a0` = ASCII character | Prints char to stdout |
| `12` | Read character | — | `$v0` = character read from stdin |
| `17` | Exit with code | `$a0` = exit status | Halts execution with status `$a0` |
| `34` | Print hex | `$a0` = integer | Prints `0x%08x` to stdout |
| `36` | Print unsigned | `$a0` = integer | Prints unsigned decimal to stdout |

---

## Running Tests

The test suite in [`tests/test_simulator.c`](tests/test_simulator.c) covers arithmetic, `$zero` write protection, shifts, `HI`/`LO` multiply/divide, memory alignment and endianness, data directives, recursion with `$sp`/`$ra`, exact 32-bit MIPS32 encodings, error detection, and all example programs.

```bash
# With CMake / CTest
cmake -B build && cmake --build build && ctest --test-dir build --output-on-failure

# Or with Make
make test
```

---

## Authors & License

Originally created by **Gabriel Paludeto** and **Julia Romanetto Dos Santos**.

Licensed under the [MIT License](LICENSE).
