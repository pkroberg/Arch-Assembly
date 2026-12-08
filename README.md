# AssemblerVM: an assembler and virtual machine in C

AssemblerVM is a two-stage toolchain written in C. The **assembler** reads a small x86-style assembly language, translates each line into 16-bit machine code and loads it into simulated memory. The **virtual machine** then fetches, decodes and runs that machine code on a simulated CPU with general-purpose registers, a comparison flag and a stack that supports function calls.

## Features

- **Bit-packed instruction encoding.** Opcode, destination register and source operand type fit in a single 16-bit word.
- **Simulated CPU state.** Four general-purpose registers (`AX`, `BX`, `CX`, `DX`), a comparison flag and a stack pointer.
- **400 words of memory.** Code, data and the stack share it. The stack grows down from the top.
- **Five addressing modes:** register, immediate, direct memory, register-indirect and base + offset.
- **Control flow:** an unconditional jump and six conditional jumps that branch on the result of `CMP`.
- **Function calls.** `FUN` and `RET` save and restore registers on the stack, pass parameters and return a value.
- **Debugging aids.** A full memory dump with register state, plus an infinite-loop guard that pauses execution once the program counter leaves the expected range.

## Instruction set

| Instruction | Form | Description |
|---|---|---|
| `MOV` | `mov reg src` / `mov [addr] reg` | Copy a value into a register, or store a register into memory |
| `ADD` | `add reg src` | `reg = reg + src` |
| `CMP` | `cmp reg src` | Set the flag to -1, 0 or 1 (less, equal or greater) |
| `GET` | `get` | Read an integer from stdin into `AX` |
| `PUT` | `put` | Print the value of `AX` |
| `JMP` | `jmp [addr]` | Unconditional jump |
| `JE` / `JNE` | `je [addr]` | Jump if equal / not equal |
| `JA` / `JAE` | `ja [addr]` | Jump if above / above or equal |
| `JB` / `JBE` | `jb [addr]` | Jump if below / below or equal |
| `FUN` | `fun [addr] n p1 … pn` | Call the function at `addr` with `n` parameters |
| `RET` | `ret` | Return from a function, passing `AX` back to the caller |
| `HALT` | `halt` | Stop execution |

Other source rules:
- Lines that start with `;` are comments, and so is anything after `;` on a line.
- A line that starts with a number stores that raw value in memory as data.
- A blank line leaves one memory word empty, which lets code and data sit at fixed addresses.
- The assembler is case-insensitive.

### Addressing modes

| Mode | Example | Meaning |
|---|---|---|
| Register | `ax` | Value in a register |
| Immediate | `5`, `-3` | Constant, stored in the word after the instruction |
| Direct | `[50]` | Value at memory address 50 |
| Register-indirect | `[bx]` | Value at the address held in `BX` |
| Base + offset | `[bx+2]` | Value at address `BX + 2` |

### Encoding

Instructions that take operands (`MOV`, `ADD`, `CMP`) pack three fields into one word:

```
 bits:  7 6 5 | 4 3 | 2 1 0
        opcode | reg | operand type
```

| Opcode | Value | | Operand type | Value |
|---|---|---|---|---|
| `CMP` | `011` (96) | | AX / BX / CX / DX | 0–3 |
| `ADD` | `101` (160) | | `[bx]` | 4 |
| `MOV` reg ← src | `110` (192) | | `[bx+n]` | 5 |
| `MOV` mem ← reg | `111` (224) | | `[addr]` | 6 |
| | | | constant | 7 |

When an instruction uses an immediate, a direct address or a `[bx+n]` offset, that value goes in the next memory word. Single-word commands use small fixed codes: `RET`=3, `FUN`=4, `HALT`=5, `GET`=6, `PUT`=7, `JE`…`JMP`=8–14. A jump's target address goes in the word that follows it.

At run time the VM splits each word with the masks `0b11100000`, `0b00011000` and `0b00000111`, then dispatches on the result.

### Function calls

`fun [35] 2 30 50` calls the function at address 35 with two parameters (30 and 50) and reserves one extra word after them for the return value. The VM:
1. Pushes the return address, `AX`–`DX` and the flag onto the stack.
2. Writes the address of the parameter count into the word just before the function (`[34]` here). The function can then load it with `mov bx [34]` and read its parameters as `[bx+1]`, `[bx+2]` and so on.
3. Jumps to the function.

On `ret`, the VM pops the saved state, writes `AX` into the reserved return-value slot and resumes after the call.

## Example

`programs/07_sum_loop.asm` reads 10 integers and prints their sum:

```asm
mov bx 0          ; running sum        (addresses 0-1)
mov cx 0          ; loop counter       (addresses 2-3)
                  ; blank line pads address 4
get               ; loop start, address 5: read value into AX
add bx ax
mov dx 1
add cx dx         ; counter++
cmp cx 10
jne [5]           ; repeat until counter == 10

mov [50] bx       ; store the sum at address 50
mov ax bx
put               ; print the sum
halt
```

`mov` with an immediate takes two words (instruction and constant), so the blank line puts `get` at address 5, which is the address `jne` jumps back to.

## Building and running

Requirements: Windows with Visual Studio 2022 (MSVC). The code uses `fopen_s`, `scanf_s` and `system("pause")`.

1. Open `AssemblerVM/AssemblerVM.sln` in Visual Studio.
2. Choose the program to run by editing `ASM_FILE_NAME` near the top of `assembler_vm.c`:
   ```c
   char ASM_FILE_NAME[] = "programs/07_sum_loop.asm";
   ```
3. Build and run (F5). The program prints each parsed command, a memory dump after every step, `PUT` output, and the final memory and register state.

From a Developer Command Prompt:
```
cd AssemblerVM\AssemblerVM
cl assembler_vm.c
assembler_vm.exe
```

## Test programs

Each test program in `programs/` exercises one feature:

| File | Demonstrates |
|---|---|
| `01_split_command.asm` | Parsing a line into command and operands |
| `02_mov.asm` | Register-to-register and immediate `MOV` |
| `03_add.asm` | `ADD` with registers and constants |
| `04_store_to_memory.asm` | Storing registers to memory with `mov [addr] reg` |
| `05_data_values.asm` | Raw data words and direct-memory loads |
| `06_jump_*.asm` | Each conditional jump, with a `_false` variant where the branch is not taken |
| `07_sum_loop.asm` | A counted loop that sums 10 user inputs |
| `08_function_call.asm` | `FUN`/`RET` with parameters: counts how many inputs fall in the range 30–50 |
| `08_function_call_alt.asm` | The same function test with the range 0–100 |
| `input_sum_loop.asm` | Sums three user inputs and stores the result |

## Known issues

- In `08_function_call.asm` the final sum is inaccurate.
- `SUB` has an opcode (`100`) but is not implemented yet.
