<div align="center">

# mips-on-c

**Um montador, desmontador e simulador MIPS32 leve e sem dependências externas, escrito em C11 padrão.**

[![Linguagem](https://img.shields.io/badge/C-11-00599C?style=flat-square&logo=c&logoColor=white)](#)
[![Arquitetura](https://img.shields.io/badge/ISA-MIPS32-4E9A06?style=flat-square)](#conjunto-de-instruções-suportado)
[![Build](https://img.shields.io/badge/Build-CMake%20%7C%20Make%20%7C%20GCC-blue?style=flat-square)](#como-compilar)
[![Licença](https://img.shields.io/badge/Licen%C3%A7a-MIT-yellow?style=flat-square)](LICENSE)

[English](README.md) | **Português (BR)**

</div>

---

## Visão Geral

O `mips-on-c` lê arquivos em assembly MIPS32 (`.s` / `.asm`), valida a sintaxe e os intervalos de operandos com mensagens de erro indicando a linha exata, expande pseudoinstruções em palavras de máquina MIPS32 reais de 32 bits e executa o programa em um processador MIPS32 simulado (*big-endian*) com inspeção completa de registradores (`$zero`–`$ra`, `PC`, `HI`, `LO`) e memória.

Ele oferece tanto um **menu interativo bilíngue no terminal** (com debugger passo a passo integrado) quanto um **modo de linha de comando (CLI)** para execução direta, desmontagem e depuração.

---

## Funcionalidades

- **Montador MIPS32 em Duas Passagens**: Resolução de *labels* para frente e para trás em `.text` e `.data`, alinhamento automático de dados, sequências de escape em strings (`\n`, `\t`, `\r`, `\\`, `\"`, `\0`), imediatos em decimal, hexadecimal, binário e caracteres (`'A'`), além de suporte a arquivos com BOM UTF-8.
- **Codificação Binária MIPS32 Autêntica e Desmontador**: Codifica instruções exatamente no padrão MIPS32 de 32 bits (compatível com MARS/SPIM) e exibe tabelas com endereço, hexadecimal, binário de 32 bits e desmontagem lado a lado.
- **Conjunto de Instruções Completo**: Aritmética, operações bit a bit, deslocamentos (*shifts*), multiplicação/divisão de 64 bits (`HI`/`LO`), `mul`, comparações com e sem sinal, desvios condicionais (*branches*), saltos e chamadas de função (`jal`, `jr`, `jalr`), leitura/escrita de bytes, *halfwords* e *words*, além de 18 pseudoinstruções comuns.
- **Modelo de Memória Compatível com MARS/SPIM**:
  - Segmento `.text` a partir de `0x00400000`
  - Segmento `.data` a partir de `0x10010000` (*big-endian*, 2 MB para dados + pilha)
  - `$sp` inicializado em `0x10210000` (topo da pilha) e `$gp` em `0x10010000`
  - `$zero` protegido contra escrita (sempre `0`), verificação de alinhamento e limites de memória, e limite de passos contra loops infinitos
- **Debugger Interativo e CLI**: Execute instrução por instrução (`Enter`, `r`, `m`, `c`, `q`), inspecione registradores em decimal/hex, visualize a memória de dados em hex + ASCII ou use flags de CLI (`-r`, `-b`, `-l`, `-m`, `-s`, `-a`).
- **Zero Dependências Externas**: Código C11 portátil, compilando sem avisos com `-Wall -Wextra -Wpedantic` em Linux, macOS e Windows.

---

## Estrutura do Projeto

```text
mips-on-c/
├── include/                # Cabeçalhos C públicos
│   ├── encoder.h           # Codificador MIPS32 (32 bits) e desmontador
│   ├── executors.h         # Motor de execução de instruções e syscalls
│   ├── instructions.h      # Tabela da ISA e jump tables (R-type e opcode)
│   ├── label.h             # Tabela de símbolos (labels)
│   ├── memory.h            # Memória simulada de texto, dados e pilha (big-endian)
│   ├── menu.h              # Menu interativo e debugger passo a passo
│   ├── parser.h            # Parser/montador em duas passagens
│   ├── register.h          # 32 registradores gerais + PC, HI e LO
│   └── validator.h         # Validação de operandos e expansão de pseudoinstruções
├── src/                    # Implementações em C11
├── examples/               # Programas MIPS32 de exemplo
│   ├── hello.s             # Hello World (syscalls 4 e 10)
│   ├── factorial.s         # Fatorial recursivo usando pilha ($sp) e $ra
│   ├── fibonacci.s         # Sequência de Fibonacci iterativa
│   └── array_sum.s         # Soma de um vetor .word em .data
├── tests/
│   └── test_simulator.c    # Suíte automatizada de testes unitários e de integração
├── CMakeLists.txt          # Configuração CMake + CTest
├── Makefile                # Build direto com Make
├── README.md               # Documentação em inglês
├── README.pt-BR.md         # Documentação em português
└── LICENSE                 # Licença MIT
```

---

## Como Compilar

### Pré-requisitos

- Qualquer compilador C11 (`gcc`, `clang` ou `MSVC`)
- Opcionalmente `cmake` (3.10+) ou `make`

### Opção 1: CMake (Recomendado)

```bash
cmake -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

### Opção 2: Make

```bash
make
make test
```

### Opção 3: GCC Direto (Linux / macOS / Windows MSYS2)

```bash
mkdir -p build
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude src/*.c -o build/mips_simulator
```

---

## Como Usar

### Modo Interativo

Execute o simulador sem argumentos para abrir o menu interativo (inglês por padrão; alterne para Português a qualquer momento pela opção `8`, ou passe `--lang pt`):

```bash
./build/mips_simulator --lang pt
```

Opções do menu:
1. Carregar arquivo assembly (`.s` / `.asm`) de qualquer caminho relativo ou absoluto
2. Executar o programa carregado
3. Debugger passo a passo (`[Enter]` próxima instrução, `r` registradores, `m` memória, `c` continuar, `q` sair)
4. Imprimir tabela de registradores (`$zero`–`$ra`, `PC`, `HI`, `LO` em decimal e hexadecimal)
5. Imprimir código de máquina (endereço, hexadecimal, binário de 32 bits e desmontagem)
6. Imprimir tabela de labels (símbolos)
7. Inspecionar memória de dados (dump hex + ASCII)
8. Mudar idioma (`PT-BR` / `EN`)
9. Sair

### Modo Linha de Comando (CLI)

```bash
./build/mips_simulator [opções] <arquivo.s>
```

| Opção | Descrição |
| :--- | :--- |
| `-r`, `--regs` | Imprime a tabela de registradores após a execução |
| `-b`, `--bin` | Imprime o código de máquina (hex, binário 32 bits e desmontagem) |
| `-l`, `--labels` | Imprime a tabela de labels (símbolos) |
| `-m`, `--mem` | Imprime o dump hex + ASCII do segmento `.data` |
| `-a`, `--assemble-only` | Apenas monta e valida o arquivo, sem executar |
| `-s`, `--step` | Executa em modo debugger passo a passo |
| `--max-steps <N>` | Define o limite máximo de instruções (`0` = ilimitado, padrão `10.000.000`) |
| `--lang <en\|pt>` | Define o idioma do menu interativo (`en` ou `pt`, padrão `en`) |
| `-v`, `--version` | Exibe a versão do simulador |
| `-h`, `--help` | Exibe a mensagem de ajuda |

#### Exemplos Rápidos

```bash
# Executar o fatorial recursivo (7! = 5040)
./build/mips_simulator examples/factorial.s

# Montar, exibir labels, binário/desmontagem, executar e mostrar registradores e memória
./build/mips_simulator -l -b -r -m examples/hello.s

# Depurar passo a passo a sequência de Fibonacci
./build/mips_simulator -s examples/fibonacci.s
```

#### Exemplo de Saída (`./build/mips_simulator -b examples/hello.s`)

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

## Conjunto de Instruções Suportado

### Instruções Tipo R e SPECIAL2

| Categoria | Instruções | Sintaxe |
| :--- | :--- | :--- |
| **Aritmética** | `add`, `addu`, `sub`, `subu`, `mul` | `op $rd, $rs, $rt` |
| **Lógica Bit a Bit** | `and`, `or`, `xor`, `nor` | `op $rd, $rs, $rt` |
| **Comparação** | `slt`, `sltu` | `op $rd, $rs, $rt` |
| **Shifts (imediato)** | `sll`, `srl`, `sra` | `op $rd, $rt, shamt` |
| **Shifts (registrador)** | `sllv`, `srlv`, `srav` | `op $rd, $rt, $rs` |
| **Multiplicação / Divisão** | `mult`, `multu`, `div`, `divu` | `op $rs, $rt` |
| **Acesso a HI / LO** | `mfhi`, `mflo`, `mthi`, `mtlo` | `mfhi $rd` / `mthi $rs` |
| **Saltos e Sistema** | `jr`, `jalr`, `syscall` | `jr $rs` / `jalr [$rd,] $rs` / `syscall` |

### Instruções Tipo I

| Categoria | Instruções | Sintaxe |
| :--- | :--- | :--- |
| **Aritmética / Comparação** | `addi`, `addiu`, `slti`, `sltiu` | `op $rt, $rs, imm` (extensão de sinal) |
| **Lógica Bit a Bit** | `andi`, `ori`, `xori` | `op $rt, $rs, uimm` (extensão com zero) |
| **Carga Superior** | `lui` | `lui $rt, imm` |
| **Desvios Condicionais** | `beq`, `bne` | `op $rs, $rt, label` |
| **Desvios com Zero** | `blez`, `bgtz`, `bltz`, `bgez` | `op $rs, label` |
| **Leitura de Memória** | `lb`, `lbu`, `lh`, `lhu`, `lw` | `op $rt, offset($rs)` |
| **Escrita em Memória** | `sb`, `sh`, `sw` | `op $rt, offset($rs)` |

### Instruções Tipo J

| Instrução | Sintaxe | Comportamento |
| :--- | :--- | :--- |
| `j` | `j label` | Salto incondicional |
| `jal` | `jal label` | Salto com link para função (`$ra = PC + 4`) |

### Pseudoinstruções (Expandidas Automaticamente)

| Pseudoinstrução | Expansão |
| :--- | :--- |
| `nop` | `sll $zero, $zero, 0` |
| `move $rd, $rs` | `addu $rd, $rs, $zero` |
| `not $rd, $rs` | `nor $rd, $rs, $zero` |
| `neg $rd, $rs` / `negu $rd, $rs` | `sub` / `subu $rd, $zero, $rs` |
| `li $rt, imm` | `addiu` (16 bits c/ sinal), `ori` (16 bits s/ sinal) ou `lui` + `ori` (32 bits) |
| `la $rt, label` | `lui $rt, upper16` + `ori $rt, $rt, lower16` |
| `b label` | `beq $zero, $zero, label` |
| `beqz $rs, label` / `bnez $rs, label` | `beq` / `bne $rs, $zero, label` |
| `blt`, `bgt`, `ble`, `bge` (+ variantes `u`) | `slt`/`sltu $at, ...` + `bne`/`beq $at, $zero, label` |

---

## Diretivas Suportadas

| Diretiva | Segmento | Descrição |
| :--- | :--- | :--- |
| `.text` | — | Muda para o segmento de código (`0x00400000`) |
| `.data` | — | Muda para o segmento de dados (`0x10010000`) |
| `.globl` / `.global` / `.extern` | Qualquer | Diretivas de visibilidade de símbolos aceitas |
| `.word v1, v2, ...` | `.data` | Armazena palavras de 32 bits *big-endian* (alinhamento em 4 bytes) |
| `.half v1, v2, ...` | `.data` | Armazena *halfwords* de 16 bits *big-endian* (alinhamento em 2 bytes) |
| `.byte v1, v2, ...` | `.data` | Armazena bytes de 8 bits ou literais de caractere (`'A'`) |
| `.asciiz "str"` | `.data` | Armazena string terminada em `\0` (suporta `\n`, `\t`, `\r`, `\\`, `\"`, `\0`) |
| `.ascii "str"` | `.data` | Armazena string sem terminador nulo |
| `.space N` | `.data` | Reserva `N` bytes inicializados com zero |
| `.align N` | `.data` | Alinha o endereço atual de dados para $2^N$ bytes ($N \in [0, 4]$) |

---

## Syscalls Suportadas

Carregue o código do serviço em `$v0` e os argumentos em `$a0` / `$a1`, depois execute `syscall`:

| Código (`$v0`) | Serviço | Argumentos | Resultado |
| :---: | :--- | :--- | :--- |
| `1` | Imprimir inteiro | `$a0` = inteiro | Imprime em decimal no stdout |
| `4` | Imprimir string | `$a0` = endereço da string terminada em `\0` | Imprime a string no stdout |
| `5` | Ler inteiro | — | `$v0` = inteiro lido do stdin |
| `8` | Ler string | `$a0` = endereço do buffer, `$a1` = tamanho máximo | Grava a string na memória |
| `10` | Encerrar programa | — | Finaliza a execução com código `0` |
| `11` | Imprimir caractere | `$a0` = caractere ASCII | Imprime o caractere no stdout |
| `12` | Ler caractere | — | `$v0` = caractere lido do stdin |
| `17` | Encerrar com código | `$a0` = código de saída | Finaliza a execução com status `$a0` |
| `34` | Imprimir hexadecimal | `$a0` = inteiro | Imprime `0x%08x` no stdout |
| `36` | Imprimir sem sinal | `$a0` = inteiro | Imprime inteiro *unsigned* no stdout |

---

## Executando os Testes

A suíte em [`tests/test_simulator.c`](tests/test_simulator.c) valida aritmética, proteção do `$zero`, deslocamentos, multiplicação/divisão em `HI`/`LO`, alinhamento e *endianness* da memória, diretivas de `.data`, recursão usando `$sp`/`$ra`, codificação binária MIPS32 exata, tratamento de erros e todos os programas de exemplo.

```bash
# Com CMake / CTest
cmake -B build && cmake --build build && ctest --test-dir build --output-on-failure

# Ou com Make
make test
```

---

## Autores e Licença

Criado originalmente por **Gabriel Paludeto** e **Julia Romanetto Dos Santos**.

Distribuído sob a [Licença MIT](LICENSE).
