# Stage 4 — Semantic Analysis (symbol tables & type checking)

Part of the [P-language → RISC-V compiler](../README.md). These are my implementation notes for this stage; the course-provided specification is in [`SPEC.md`](SPEC.md).

## What I implemented

- I added a symbol table system.
  - `SymbolEntry`
    - Stores one symbol.
    - Stores name, kind, level, type, attribute, parameter types, and error state.
  - `SymbolTable`
    - Stores all symbols in one scope.
    - Keeps symbols in insertion order.
  - `SymbolManager`
    - Manages symbol tables as a stack.
    - Pushes a symbol table when entering a new scope.
    - Pops a symbol table when leaving a scope.

- I handled scope management.
  - `ProgramNode` creates the global scope.
  - `FunctionNode` creates a function scope.
  - `CompoundStatementNode` creates a local scope.
  - `ForNode` creates a loop variable scope.
  - Function parameters share the same scope with the function body.
  - I used a flag to avoid pushing an extra scope for the function body.

- I implemented symbol table construction.
  - Program names are inserted as `program`.
  - Function names are inserted as `function`.
  - Function parameters are inserted as `parameter`.
  - Normal variables are inserted as `variable`.
  - Loop variables are inserted as `loop_var`.
  - Constant variables are inserted as `constant`.

- I implemented redeclaration checking.
  - A symbol cannot be declared twice in the same scope.
  - A loop variable cannot be redeclared in the same or inner scope.
  - If a variable declaration has a redeclaration error, the rest of its checks are skipped.
  - If a function declaration has a redeclaration error, its parameters and body are still checked.

- I implemented type propagation.
  - Each expression node stores an inferred type.
  - `ConstantValueNode` sets its own type.
  - `VariableReferenceNode` gets its type from the symbol table.
  - `BinaryOperatorNode` decides its result type from its operands.
  - `UnaryOperatorNode` decides its result type from its operand.
  - `FunctionInvocationNode` gets the return type from the function symbol.

- I implemented semantic checks.
  - Variable declaration
    - Checks invalid array dimensions.
  - Variable reference
    - Checks undeclared symbols.
    - Checks non-variable symbols.
    - Checks index type.
    - Checks over array subscript.
  - Binary and unary operators
    - Checks invalid operand types.
    - Handles integer to real coercion.
    - Handles string concatenation.
  - Function invocation
    - Checks undeclared function.
    - Checks non-function symbol.
    - Checks argument count.
    - Checks argument type.
  - Print statement
    - Checks whether the target is scalar.
  - Read statement
    - Checks whether the target is scalar.
    - Checks whether the target is constant or loop variable.
  - Assignment
    - Checks assignment to array.
    - Checks assignment to constant.
    - Checks assignment to loop variable.
    - Checks assignment by array.
    - Checks assignment type compatibility.
  - If and while
    - Checks whether the condition is boolean.
  - For loop
    - Checks loop variable declaration.
    - Checks lower bound and upper bound order.
    - Handles loop variable initialization.
  - Return statement
    - Checks return in program or procedure.
    - Checks return type compatibility.

- I also implemented symbol table dump control.
  - `//&D+` turns on symbol table dumping.
  - `//&D-` turns off symbol table dumping.
  - The default setting is on.

- I tested the project with:
  - Public tests.
  - Extra private tests.
  - Corner cases for redeclaration.
  - Corner cases for arrays.
  - Corner cases for function calls.
  - Corner cases for loop variables.
  - Corner cases for return statements.

## Challenges and lessons learned

- The hardest part was checking errors in the correct order.

- Some nodes have many rules.
  - If one rule fails, the remaining rules of that node should be skipped.
  - But some other checks should still continue if they are not related to the failed child node.

- Redeclaration was also tricky.
  - Variable redeclaration should stop the rest of that variable declaration check.
  - Function redeclaration should not stop checking its parameters and body.

- Type propagation was difficult.
  - Parent nodes need type information from child nodes.
  - If a child node has an error, its type may be `nullptr`.
  - I had to check `nullptr` carefully to avoid crashes and extra errors.

- Array type checking was also difficult.
  - I needed to check index type.
  - I needed to check over array subscript.
  - I needed to calculate the remaining array dimensions after indexing.

- For loop handling was hard.
  - Loop variables have special redeclaration rules.
  - Loop variables cannot be assigned in the loop body.
  - But loop variables can be assigned during for-loop initialization.
  - I used a flag to handle this special case.

- Return statement checking was also confusing.
  - Returning from a program or procedure is not allowed.
  - Returning from a function needs type compatibility checking.
  - I needed to track the current function return type.

- I learned that passing public tests is not enough.
  - I wrote extra private tests.
  - These tests helped me find hidden corner cases.
  - They also helped me understand the README rules better.
