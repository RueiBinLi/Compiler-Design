# P-Language Compiler → RISC-V, with an Optimizing Back End

A complete compiler written in **C++14** for **P**, a small Pascal-like language. It covers every stage from source text to **RISC-V assembly** that runs on the Spike simulator: lexing (Flex), LALR(1) parsing (Bison), an AST with Visitor-based passes, semantic analysis, code generation, and an **optimizer (`-O`)** that I added beyond the course requirements.

**Results:** across the test programs, `-O` removes **50.7% of static instructions** and **57.9% of executed instructions**. Program output stays identical in every case.

## At a glance

P source:

```pascal
var SCALE: 4;

scale(x: integer): integer
begin
    return x * SCALE + 0;
end
end
```

Generated RISC-V for the body of `scale`. These are the compiler's real outputs; both programs print `40` on Spike.

<table>
<tr><th>Baseline (stack machine): 28 instructions</th><th>With <code>-O</code>: 3 instructions</th></tr>
<tr><td>

```asm
lw   t0, -12(s0)      # x
addi sp, sp, -4
sw   t0, 0(sp)
la   t0, SCALE        # load constant from memory
lw   t0, 0(t0)
addi sp, sp, -4
sw   t0, 0(sp)
lw   t0, 0(sp)
addi sp, sp, 4
lw   t1, 0(sp)
addi sp, sp, 4
mul  t0, t1, t0       # x * SCALE
addi sp, sp, -4
sw   t0, 0(sp)
li   t0, 0
addi sp, sp, -4
sw   t0, 0(sp)
lw   t0, 0(sp)
addi sp, sp, 4
lw   t1, 0(sp)
addi sp, sp, 4
add  t0, t1, t0       # ... + 0
addi sp, sp, -4
sw   t0, 0(sp)
lw   t0, 0(sp)
addi sp, sp, 4
mv   a0, t0
j    L_func_end_scale
```

</td><td>

```asm
lw   t0, -12(s0)      # x
slli t0, t0, 2        # x * 4  (propagated + strength-reduced)
mv   a0, t0           # "+ 0" removed, push/pop pairs removed
```

Optimizations applied:

1. Constant propagation: `SCALE` → `4`
2. Strength reduction: `* 4` → `slli 2`
3. Algebraic simplification: `+ 0` removed
4. Peephole: push/pop pairs → register moves
5. Peephole: jump to the next label removed

</td></tr>
</table>

## Highlights

- **Full compiler pipeline in C++:** a Flex scanner, a Bison LALR(1) grammar, a typed AST, and separate passes for semantic analysis and code generation, each written as an AST visitor.
- **Optimization passes** ([details and benchmark](hw5/README.md#optimizer--o--beyond-the-course-requirements)):
  - On the AST: constant folding, constant propagation, algebraic simplification, strength reduction, dead-branch elimination, and unreachable-code elimination.
  - On the assembly: a peephole pass, run to a fixed point, that turns stack-machine push/pop traffic into register moves.
- **Code generation for RISC-V (RV32):** stack frames, `ra`/`s0` saving, arguments in `a0`–`a7` with the rest passed on the stack, recursion, early return, and booleans plus 1-D and 2-D arrays (including array parameters).
- **Semantic analysis:** scoped symbol tables, type propagation and coercion, and over 20 kinds of diagnostics. Error ordering is controlled so that one bad node does not cascade into misleading errors.
- **Measured and verified:** a benchmark script counts static and retired instructions on Spike. A dedicated test target checks that `-O` never changes program output.

## Pipeline

```mermaid
flowchart LR
    A["P source"] --> B["Scanner<br/>(Flex)"]
    B --> C["Parser<br/>(Bison LALR(1))"]
    C --> D["AST<br/>(C++ class hierarchy)"]
    D --> E["Semantic analysis<br/>(symbol tables, types)"]
    E --> F["Code generation<br/>(Visitor)"]
    F --> G["AST-level optimizations<br/>(-O)"]
    G --> H["Peephole optimizer<br/>(-O)"]
    H --> I["RISC-V assembly<br/>→ Spike"]
```

## Repository layout

The compiler was built in five stages. Each folder is a snapshot of the compiler at that stage, and **[`hw5/`](hw5/) is the complete compiler**.

| Folder | Stage | What it adds |
| --- | --- | --- |
| [`hw1/`](hw1/) | Lexical analysis | Flex scanner: tokens, numeric/string literals, comments, pseudocomments |
| [`hw2/`](hw2/) | Syntax analysis | Bison LALR(1) grammar with precedence/associativity |
| [`hw3/`](hw3/) | Intermediate representation | C++ AST, Visitor pattern, AST dumper |
| [`hw4/`](hw4/) | Semantic analysis | Scoped symbol tables, type checking, diagnostics |
| [`hw5/`](hw5/) | Back end | RISC-V code generation **+ optimizer** |

In each folder, `README.md` holds my implementation notes and `SPEC.md` is the course-provided specification.

Key source files in the final compiler:

- [`hw5/src/scanner.l`](hw5/src/scanner.l), [`hw5/src/parser.y`](hw5/src/parser.y): front end and the driver (`main`)
- [`hw5/src/include/AST/`](hw5/src/include/AST/): AST node hierarchy
- [`hw5/src/lib/sema/SemanticAnalyzer.cpp`](hw5/src/lib/sema/SemanticAnalyzer.cpp): semantic analysis
- [`hw5/src/lib/codegen/CodeGenerator.cpp`](hw5/src/lib/codegen/CodeGenerator.cpp): code generation and optimizer
- [`hw5/bench/benchmark.py`](hw5/bench/benchmark.py): instruction-count benchmark

## Stages in brief

**Lexical analysis.** Exclusive scanner states keep strings, comments, and pseudocomments apart from normal tokenization. Rules are ordered carefully so that overlapping patterns, such as scientific notation and other numeric edge cases, match correctly. String literals are built in a buffer, and a doubled quote `""` becomes one literal quote.

**Syntax analysis.** The grammar turns P's optional and repeated constructs into nullable and recursive productions. It declares operator precedence and associativity so the parse is conflict-free and has the intended shape.

**AST.** A typed C++ node hierarchy is built inside the Bison actions. Every node records its source location and implements `visitChildNodes()`. With the Visitor pattern, new passes (dumping, semantic analysis, codegen, optimization) can be added without touching the node classes.

**Semantic analysis.** A `SymbolManager` keeps a stack of per-scope `SymbolTable`s. The analyzer checks redeclarations (including loop variables), undeclared or misused symbols, array dimensions and subscripts, operand types with integer-to-real coercion, function argument count and types, return types, assignment targets, and condition types.

**Code generation.** Global variables go in `.bss` and global constants in `.rodata`. Locals live at fixed offsets from the frame pointer. Expressions are evaluated stack-machine style, and structured control flow uses unique labels. Function calls follow the RISC-V calling convention, with spill-over arguments on the stack and cleanup by the caller.

**Optimizer (`-O`).** Constant folding follows RISC-V semantics exactly: 32-bit wrap-around for `+ - *`, truncating `/` and `mod`, and division by zero or `INT_MIN / -1` is never folded. The peephole pass checks that an instruction only writes `t0` and reads neither the target register nor `sp` before moving it past a pop. That check is what keeps the rewrites safe without a full dataflow analysis.

## Build and run

The course Docker image provides the toolchain: Flex, Bison, g++, the RISC-V GNU toolchain, and Spike.

```bash
cd hw5
make docker-pull
./activate_docker.sh            # enter the container
make                            # build ./src/compiler
make test                       # regression tests on Spike
make test-opt                   # same tests, every program compiled with -O
python3 bench/benchmark.py      # static/executed instruction counts, baseline vs -O
```

To compile and run a single program:

```bash
./src/compiler prog.p -O --save-path out/
riscv32-unknown-elf-gcc out/prog.S test/io.c -o prog
spike --isa=rv32gc /risc-v/riscv32-unknown-elf/bin/pk prog
```

## Testing

- Each stage has a Python test harness (`make test`) that diffs output against reference results.
- In the final compiler, all core and boolean/array bonus test programs pass with and without `-O`. String and real-number codegen (optional bonus) is not implemented.
- [`21_opt_showcase.p`](hw5/test/test_cases/21_opt_showcase.p) exercises every optimization, and its expected output was checked by hand.
- Development builds use `-Wall` and AddressSanitizer.

---

Built by Ruei-Bin Li as a graduate Compiler Design course project. Stages 1–5 follow the course specifications. The optimizer, its benchmark, and its tests are my own additions.
