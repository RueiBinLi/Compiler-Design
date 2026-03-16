# hw1 report

|Field|Value|
|-:|:-|
|Name|李睿彬|
|ID|314552050|

## How much time did you spend on this project

9 hours

## Project overview

1. Build all of the definitions list on the spec.
2. Display only token if it is Delimiters, Arithmetics, Relational and Logical.
3. Build a function called listKWToken to print Reserved Words as <KWbegin> format.
4. Display identifier, oct_integer, integer, string and scientific notations with their type name.
5. Scan pseudocomment and set the opt_src and opt_tok.
6. Use QUOTE state to scan string and treat two double quote to one double quote inside a string. I build APPEND_CHAR function to store the string easier.
```c
#define APPEND_CHAR(c) if (buffer_index < MAX_LINE_LEN) buffer[buffer_index++] = (c)
```
7. C and C++ style comment state.

## What is the hardest you think in this project

1. The scientific: I didn't know the specific scientific is valid or not. (Ex. 1e-01)
2. I can't come up with the how to build the definition of pseudocomment and how to print out the characters after the first valid pseudocomment.
3. I tried to store string in current_line first which is wrong. Then I initialize buffer to store it.
4. I put the order of some transition rules wrong, so the result isn't correct.

## Feedback to T.A.s

> Please help us improve our assignment, thanks.
