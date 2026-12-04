# Stage 1 — Lexical Analysis (Flex scanner)

Part of the [P-language → RISC-V compiler](../README.md). These are my implementation notes for this stage; the course-provided specification is in [`SPEC.md`](SPEC.md).

## What I implemented

1. Build all of the definitions listed in the spec.
2. Display only tokens if it is Delimiters, Arithmetics, Relational and Logical.
3. Build a function called listKWToken to print Reserved Words as <KWbegin> format.
```c
static void listKWToken(const char *name) {
    if (opt_tok) {
        printf("<KW%s>\n", name);
    }
}
```
4. Display identifier, oct_integer, integer, string and scientific notations with their type name.
5. Scan pseudocomment and set the opt_src and opt_tok.
6. Use QUOTE state to scan string and treat two double quote to one double quote inside a string. I build APPEND_CHAR function to store the string easier.
```c
#define APPEND_CHAR(c) if (buffer_index < MAX_LINE_LEN) buffer[buffer_index++] = (c)
```
1. C and C++ style comment state.

## Challenges and lessons learned

1. The scientific: I didn't know the specific scientific is valid or not. (Ex. 1e-01)
2. I can't come up with how to build the definition of pseudocomment and how to print out the comments after the first valid pseudocomment.
3. I tried to store string in current_line first which is wrong. Then I initialize a buffer to store it.
4. I put the order of some transition rules wrong, so the result isn't correct.
