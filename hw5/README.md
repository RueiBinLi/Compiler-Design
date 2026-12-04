# Stage 5 — RISC-V Code Generation + Optimizer

Part of the [P-language → RISC-V compiler](../README.md). These are my implementation notes for this stage; the course-provided specification is in [`SPEC.md`](SPEC.md).

## What I implemented

1. Program Node
   1. Generate the file header and `.option nopic`.
   2. Visit global declarations first.
   3. Generate `.text` section.
   4. Visit all function declarations.
   5. Generate `main` function prologue and epilogue.
   6. Reset local offsets before generating each function and main.

2. Variable Node
   1. Generate global variables with `.comm`.
   2. Generate global constants in `.rodata`.
   3. Allocate local variables by using offset from `s0`.
   4. Store local constants into local stack slots.
   5. For array bonus, allocate continuous memory for local arrays.
   6. For global arrays, use the total array size in `.comm`.

3. Constant Value Node
   1. Generate integer constants with `li`.
   2. Generate boolean constants by using `0` for false and `1` for true.
   3. Push the constant value to the expression stack.

4. Variable Reference Node
   1. For local variables, use the offset from `s0`.
   2. For global variables, use the variable label.
   3. If the variable is on the left side of assignment, push its address.
   4. If the variable is on the right side, load its value and push the value.
   5. For array elements, compute the element address by base address and index offset.
   6. For array parameters, load the base address from the parameter slot.

5. Assignment Node
   1. Generate the left side as an address.
   2. Generate the right side as a value.
   3. Pop the value and address from the stack.
   4. Store the value to the address.

6. Print Node
   1. Generate the expression first.
   2. Pop the expression result to `a0`.
   3. Call `printInt`.

7. Read Node
   1. Generate the address of the target variable.
   2. Call `readInt`.
   3. Store the input value to the target address.

8. Binary Operator Node
   1. Generate left and right operands.
   2. Pop right operand to `t0`.
   3. Pop left operand to `t1`.
   4. Generate arithmetic instructions like `add`, `sub`, `mul`, `div`, and `rem`.
   5. Generate relational operators and set the result to `0` or `1`.
   6. Push the result back to the stack.

9. Unary Operator Node
   1. Generate the operand first.
   2. For negative value, use `sub t0, zero, t0`.
   3. Push the result back to the stack.

10. Function Node
    1. Generate function header.
    2. Generate function prologue to save `ra` and `s0`.
    3. Store parameters into local stack slots.
    4. Generate the function body.
    5. Generate a function end label for return statements.
    6. Generate function epilogue.

11. Function Invocation Node
    1. Generate all arguments first.
    2. Put the first eight arguments into `a0` to `a7`.
    3. Put extra arguments on the stack when there are more than eight arguments.
    4. Call the function with `jal`.
    5. Clean the argument stack after the function call.
    6. Push the return value from `a0` back to the stack.

12. Return Node
    1. Generate the return expression.
    2. Move the return value to `a0`.
    3. Jump to the function end label.
    4. Avoid executing the statements after return.

13. If Node
    1. Generate the condition expression.
    2. Branch to else label if the condition is false.
    3. Generate then body.
    4. Generate else body if it exists.
    5. Use labels to control the flow.

14. While Node
    1. Generate a while begin label.
    2. Generate the condition every iteration.
    3. Jump to the while end label if the condition is false.
    4. Generate the loop body.
    5. Jump back to the begin label.

15. For Node
    1. Generate the initial assignment for the loop variable.
    2. Generate the loop condition.
    3. Generate the loop body.
    4. Increase the loop variable.
    5. Jump back to check the condition again.

16. Boolean Bonus
    1. Use `0` to represent false.
    2. Use `1` to represent true.
    3. Boolean values can be used in if and while conditions.
    4. Boolean values can also be returned from functions.

17. Array Bonus
    1. Allocate continuous memory for array variables.
    2. Use base address and index to compute array element address.
    3. Support local arrays and global arrays.
    4. Support one-dimensional and two-dimensional arrays.
    5. Support array parameter by passing the base address.
    6. Distinguish between array element address and array element value.

## Optimizer (`-O`) — beyond the course requirements

The required back end is a plain stack machine: every sub-expression is pushed
to and popped from memory. I added an optional optimizer, enabled with `-O`,
that works at two levels.

**AST level** (inside the code-generation visitor, [`CodeGenerator.cpp`](src/lib/codegen/CodeGenerator.cpp)):

| Pass | Example | Result |
| --- | --- | --- |
| Constant folding | `(10 + 2) * 3 mod 7` | `li t0, 1` |
| Constant propagation | `var SCALE: 8;` … `x * SCALE` | `SCALE` becomes an immediate |
| Algebraic simplification | `x + 0`, `x * 1`, `x / 1` | `x` |
| Strength reduction | `x * 8` | `slli t0, t0, 3` |
| Dead-branch elimination | `if false then …`, `while false do …` | branch/loop removed |
| Unreachable-code elimination | statements after `return` | removed |

Folding follows RISC-V semantics: 32-bit wrap-around for `+ - *`, truncating
`/` and `mod`, and division by zero or `INT_MIN / -1` is never folded.

**Assembly level** (a peephole pass over the buffered output, run to a fixed point):

| Pattern | Rewrite |
| --- | --- |
| `push t0` → `pop R` | `mv R, t0` (or nothing when `R == t0`) |
| `push t0` → *X* → `pop R`, where *X* only writes `t0` | `mv R, t0` → *X* |
| `j L` immediately followed by `L:` | jump removed |
| `mv R, R` | removed |

The second rule is the main win: it turns the push/pop pair around every binary
operator into a single register move, and needs no register allocator.

### Results

Measured with [`bench/benchmark.py`](bench/benchmark.py) on the course test
programs. **Static** is the number of instructions in the `.S` file.
**Executed** is the number of instructions retired in Spike inside the compiled
functions; the I/O runtime and proxy kernel are excluded. Both builds print
identical output for every program. The string/real bonus programs are not
supported by this back end, so they are left out.

| Program | Static (base) | Static (-O) | Reduction | Executed (base) | Executed (-O) | Reduction |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `01_variable_constant` | 58 | 31 | 46.6% | 59 | 31 | 47.5% |
| `02_expr` | 282 | 136 | 51.8% | 288 | 136 | 52.8% |
| `03_function` | 274 | 192 | 29.9% | 391 | 258 | 34.0% |
| `04_spec_example` | 265 | 143 | 46.0% | 423 | 214 | 49.4% |
| `05_condition` | 148 | 83 | 43.9% | 139 | 76 | 45.3% |
| `06_loop` | 114 | 58 | 49.1% | 288 | 144 | 50.0% |
| `07_advance_condition` | 95 | 47 | 50.5% | 72 | 35 | 51.4% |
| `08_advance_expr` | 222 | 42 | 81.1% | 222 | 42 | 81.1% |
| `09_advance_function` | 174 | 81 | 53.4% | 643 | 352 | 45.3% |
| `10_advance_loop_1` | 119 | 56 | 52.9% | 655 | 293 | 55.3% |
| `11_advance_loop_2` | 98 | 49 | 50.0% | 4611 | 2280 | 50.6% |
| `12_advance_argument` | 197 | 115 | 41.6% | 197 | 115 | 41.6% |
| `13_advance_negative` | 41 | 18 | 56.1% | 41 | 18 | 56.1% |
| `14_bonus_boolean_1` | 159 | 100 | 37.1% | 144 | 92 | 36.1% |
| `15_bonus_boolean_2` | 95 | 49 | 48.4% | 85 | 42 | 50.6% |
| `16_bonus_array_1` | 350 | 177 | 49.4% | 325 | 165 | 49.2% |
| `17_bonus_array_2` | 494 | 273 | 44.7% | 456 | 252 | 44.7% |
| `21_opt_showcase` | 328 | 81 | 75.3% | 4533 | 1163 | 74.3% |
| **Total** | **3513** | **1731** | **50.7%** | **13572** | **5708** | **57.9%** |

### Verification

- `make test` (baseline) and `make test-opt` (every program compiled with `-O`)
  give identical per-case results.
- [`test_cases/21_opt_showcase.p`](test/test_cases/21_opt_showcase.p) is a
  program I wrote to exercise every rewrite above. Its expected output was
  checked by hand.
- While writing it I found and fixed a back-end bug: boolean constants were
  emitted as `.word false` / `li t0, false`, which does not assemble.

### Reproduce

```bash
make docker-pull && ./activate_docker.sh   # course toolchain (Flex, Bison, RISC-V GCC, Spike)
make && make test && make test-opt
python3 bench/benchmark.py                 # prints the table above
./src/compiler prog.p -O --save-path out/  # compile one program with the optimizer
```

## Challenges and lessons learned

1. Stack management is the hardest part. Most expressions push values to the stack, so I need to make sure every push and pop is balanced.

2. Function invocation is difficult when there are many arguments. `a0` to `a7` can only store eight arguments, so I need to handle extra arguments on the stack.

3. Array parameter is also hard because it stores the base address of the array, not the whole array. Therefore, when using an array parameter, I need to load the base address first.
