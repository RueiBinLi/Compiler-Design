# hw5 report

|||
|-:|:-|
|Name|李睿彬|
|ID|314552050|

## How much time did you spend on this project

> 20 hours.

## Project overview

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

## What is the hardest you think in this project

1. Stack management is the hardest part. Most expressions push values to the stack, so I need to make sure every push and pop is balanced.

2. Function invocation is difficult when there are many arguments. `a0` to `a7` can only store eight arguments, so I need to handle extra arguments on the stack.

3. Array parameter is also hard because it stores the base address of the array, not the whole array. Therefore, when using an array parameter, I need to load the base address first.

## Feedback to T.A.s

> Not required, but bonus point may be given.
