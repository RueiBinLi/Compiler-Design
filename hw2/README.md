# Stage 2 — Syntax Analysis (Bison LALR(1) parser)

Part of the [P-language → RISC-V compiler](../README.md). These are my implementation notes for this stage; the course-provided specification is in [`SPEC.md`](SPEC.md).

## What I implemented

1. Add all the return values in scanner.l.
2. Finish each rule in order in parser.y.
3. With [], I created optional rules for it. It can be empty or one value.
```
optional_argument_list: /* empty */
                    | optional_argument_list ';' formal_argument
                    ;
```
4. With {}, I created list rules for it. It can be emyty or more than one values.
```
argument_list: /* empty */
            | formal_argument optional_argument_list
            ;
```
5. In the expression, I first build it without the consideration of precedence.
6. I modify unary operations and binary operations to match the precedence table.

## Challenges and lessons learned

1. To understand how to use yacc first. I have no idea how to start.
2. The {} and []. It's hard to understand the logic to build these two rules first.
