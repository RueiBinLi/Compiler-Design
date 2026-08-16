# P Language Compiler | P 語言編譯器

An end-to-end compiler project by **Ruei-Bin Li (李睿彬)**, developed across five incremental assignments. It translates a Pascal-like teaching language, **P**, from source text through lexical, syntactic, and semantic analysis into executable **RISC-V assembly**.

這是由 **李睿彬（Ruei-Bin Li）**透過五個階段逐步完成的端到端編譯器專案。此編譯器能將類 Pascal 的教學語言 **P**，依序經過詞法分析、語法分析與語意分析，最終產生可執行的 **RISC-V 組合語言**。

[English](#english) · [繁體中文](#繁體中文)

## Languages, knowledge, and skills | 使用語言、知識與技能

| Area / 類別 | Technologies and competencies / 技術與能力 |
| --- | --- |
| Programming languages / 程式語言 | C, C++14, RISC-V Assembly, Python, Makefile |
| Compiler construction / 編譯器技術 | Lexical analysis, regular expressions, LALR(1) parsing, context-free grammars, operator precedence, AST construction, semantic analysis, type checking, code generation |
| Architecture and data structures / 架構與資料結構 | Object-oriented design, Visitor pattern, scoped symbol tables, syntax trees, type propagation, stack-based evaluation |
| Systems knowledge / 系統知識 | RISC-V calling convention, registers, stack frames, memory layout, function prologue/epilogue, argument passing, control-flow labels |
| Tools / 工具 | Flex, Bison, GNU Make, Docker, AddressSanitizer, RISC-V GNU toolchain, Spike simulator, Git |
| Engineering practices / 工程實務 | Incremental development, modular design, automated regression testing, edge-case testing, error diagnostics, debugging generated assembly |

---

## English

### Project overview

This repository documents the progressive construction of a compiler for the P language. Each homework is a working milestone that extends the previous compiler stage:

```mermaid
flowchart LR
    A["P source program"] --> B["HW1: Flex scanner"]
    B --> C["Token stream"]
    C --> D["HW2: Bison LALR(1) parser"]
    D --> E["HW3: Abstract syntax tree"]
    E --> F["HW4: Semantic analyzer"]
    F --> G["Typed and validated AST"]
    G --> H["HW5: RISC-V code generator"]
    H --> I["RISC-V assembly"]
    I --> J["ELF executable on Spike"]
```

The project demonstrates both the **front end** and **back end** of a compiler. The front end recognizes source code, constructs a structured representation, manages scopes, and rejects invalid programs. The back end traverses the validated AST and emits RISC-V instructions for variables, expressions, functions, branches, and loops.

### Key outcomes

- Built a scanner that recognizes the complete P-language token set, including identifiers, reserved words, numeric formats, strings, operators, comments, and compiler-control pseudocomments.
- Defined an LALR(1) grammar with correct associativity and precedence for declarations, functions, statements, arrays, and expressions.
- Designed a typed C++ AST hierarchy and decoupled tree operations with the Visitor pattern.
- Implemented nested scope management, symbol lookup, type propagation, coercion rules, and detailed semantic diagnostics.
- Generated RISC-V assembly using stack-based expression evaluation and explicit stack-frame management.
- Implemented function calls with register and stack arguments, early returns, recursion, and caller cleanup.
- Extended the required code generator with boolean and one-/two-dimensional array support.
- Used automated test runners, private edge cases, AddressSanitizer, and the Spike simulator to validate behavior across compiler stages.

### Repository structure

| Directory | Compiler milestone | Main deliverable | Detailed report |
| --- | --- | --- | --- |
| [`hw1/`](./hw1/) | Lexical analysis | Flex scanner | [`hw1/report/README.md`](./hw1/report/README.md) |
| [`hw2/`](./hw2/) | Syntax analysis | Bison LALR(1) parser | [`hw2/report/README.md`](./hw2/report/README.md) |
| [`hw3/`](./hw3/) | Intermediate representation | C++ AST and AST dumper | [`hw3/report/README.md`](./hw3/report/README.md) |
| [`hw4/`](./hw4/) | Semantic analysis | Symbol tables, type checking, diagnostics | [`hw4/report/README.md`](./hw4/report/README.md) |
| [`hw5/`](./hw5/) | Code generation | RISC-V compiler back end | [`hw5/report/README.md`](./hw5/report/README.md) |

Each folder is a historical snapshot of the compiler at that milestone, including its own specification, source code, Makefiles, tests, and implementation report.

### HW1 — Lexical analyzer

**Goal:** Convert raw P source text into a stream of tokens using Flex.

The scanner defines lexical rules for delimiters, arithmetic/relational/logical operators, reserved words, identifiers, integers, floating-point values, scientific notation, and strings. It discards whitespace and supports both C-style and C++-style comments.

Notable implementation details:

- Used exclusive scanner states to handle strings, comments, and pseudocomments without mixing their rules with normal tokenization.
- Implemented compiler-control pseudocomments that toggle source and token output.
- Added buffered string construction and converted doubled quotation marks inside strings into a single literal quotation mark.
- Carefully ordered overlapping rules so that scientific notation, numeric edge cases, and longer token patterns are recognized correctly.
- Produced readable token output containing the token category and value where appropriate.

This phase strengthened practical understanding of regular-expression rule design, lexical states, longest-match behavior, input buffering, and malformed-token handling.

### HW2 — LALR(1) syntax analyzer

**Goal:** Validate whether a token stream follows the context-free grammar of P using Bison/Yacc.

The parser covers program units, variable and constant declarations, scalar and array types, function declarations/definitions, compound statements, assignments, I/O, conditionals, loops, returns, function calls, and expressions.

Notable implementation details:

- Connected the Flex scanner to Bison by returning grammar tokens from `yylex()` to `yyparse()`.
- Translated optional and repeated grammar notation into nullable and recursive productions.
- Defined precedence and associativity for unary and binary operators to eliminate ambiguity and produce the intended parse.
- Supported nested expressions, array indexing, function arguments, and all major control-flow constructs.
- Reported syntax failures with the relevant source context.

The most important learning outcome was turning a language specification into a maintainable LALR(1) grammar while reasoning about ambiguity, recursion, precedence, and parser-generator behavior.

### HW3 — Abstract syntax tree construction

**Goal:** Transform a successful parse into a structured intermediate representation that later compiler passes can reuse.

This milestone moved the project from C-oriented parsing actions to a modular C++14 design. The AST models programs, declarations, variables, constants, functions, compound statements, assignments, I/O statements, branches, loops, returns, function invocations, variable references, and unary/binary expressions.

Notable implementation details:

- Created a class hierarchy with a common `AstNode` interface and node-specific attributes.
- Stored source locations and semantic values while constructing nodes inside Bison actions.
- Represented child relationships explicitly and implemented `visitChildNodes()` for consistent traversal.
- Applied the Visitor pattern so AST dumping—and later semantic analysis and code generation—could be added without embedding each operation in every node class.
- Used STL containers and ownership-aware node structures for lists of declarations, statements, parameters, arguments, and array indices.
- Implemented an AST dumper to verify tree shape, node attributes, and traversal order.

This phase demonstrates object-oriented decomposition, recursive tree structures, separation of concerns, and the design of an intermediate representation that supports multiple compiler passes.

### HW4 — Semantic analysis

**Goal:** Determine whether a syntactically valid program is meaningful under P-language scope and type rules.

The semantic analyzer traverses the AST, builds symbol tables, propagates types, and reports violations in a controlled order. Its symbol-table architecture contains:

- `SymbolEntry`: a symbol's name, kind, scope level, type, attributes, parameters, and error state.
- `SymbolTable`: one scope's entries, retained in declaration order.
- `SymbolManager`: a stack of symbol tables used to enter, leave, and search nested scopes.

Implemented checks include:

- Same-scope redeclaration and the stricter non-redeclaration rule for loop variables.
- Undeclared identifiers and misuse of non-variable/non-function symbols.
- Invalid array dimensions, non-integer indices, and excessive subscripting.
- Unary and binary operand validation, integer-to-real coercion, comparison rules, and string concatenation.
- Function argument count/type matching and return-type compatibility.
- Scalar requirements for `print` and `read`, plus protection of constants and loop variables.
- Assignment compatibility, array/scalar mismatches, and illegal assignment targets.
- Boolean conditions for `if` and `while`, valid `for` bounds, and invalid returns from programs or procedures.

A key engineering challenge was **diagnostic ordering**: one invalid child node should not cause a crash or a cascade of misleading errors, while independent parts of the program should still be analyzed. The implementation therefore tracks error states, handles unavailable inferred types defensively, and selectively short-circuits dependent checks.

### HW5 — RISC-V code generation

**Goal:** Translate the validated AST into RISC-V assembly and run the result on the Spike simulator.

The code generator is implemented as another AST visitor. It emits data and text sections, allocates storage, evaluates expressions with a stack-machine strategy, and creates labels for structured control flow.

Implemented back-end features:

- Global variables in `.bss`/`.comm` and global constants in `.rodata`.
- Local variables and constants addressed relative to the frame pointer.
- Integer and boolean literals, unary negation, arithmetic, modulo, and relational operators.
- Address-versus-value handling for assignment targets and expression operands.
- `print` and `read` integration through runtime helper functions.
- `if`/`else`, nested conditionals, `while`, and inclusive `for` loops using unique branch labels.
- Function prologues/epilogues that preserve `ra` and `s0` and maintain stack frames.
- Function arguments in `a0`–`a7`, with additional arguments passed on the stack.
- Caller-side argument cleanup, return values in `a0`, shared function-end labels for early return, nested calls, and recursion.
- Bonus support for booleans and one-/two-dimensional arrays, including contiguous allocation, indexed address calculation, and array parameters passed by base address.

The hardest back-end problem was maintaining stack invariants across nested expressions and calls. Every generated push, pop, argument slot, local offset, and cleanup operation must agree with the calling convention. Generated `.S` files are assembled with the RISC-V GNU toolchain and executed through Spike to validate observable program output.

### Engineering and testing approach

- **Incremental architecture:** each milestone reuses and extends the previous stage, making compiler behavior easier to isolate and debug.
- **Pass separation:** scanning, parsing, AST construction, semantic analysis, and code generation have distinct responsibilities and interfaces.
- **Generated-output inspection:** token streams, AST dumps, symbol-table dumps, semantic messages, and RISC-V assembly provide checkpoints throughout the pipeline.
- **Automated regression tests:** every homework includes a Python-based test harness invoked by `make test`, with output compared against reference results.
- **Edge-case testing:** additional tests target numeric and string boundaries, grammar corner cases, redeclaration, arrays, function calls, loop variables, returns, stack cleanup, label validity, recursion, and calls with more than eight arguments.
- **Memory debugging:** development builds enable warnings and AddressSanitizer to expose memory errors early.
- **Reproducible environment:** Docker definitions and Make targets provide the expected Flex, Bison, compiler, and RISC-V toolchain versions.

### Build and run

Each homework is self-contained. To inspect the complete compiler, start with `hw5`:

```bash
cd hw5
make docker-pull
./activate_docker.sh
make
make test
```

Compile a P program to RISC-V assembly:

```bash
./compiler path/to/program.p --save-path path/to/output
```

The generated `.S` file can be linked and executed in the provided environment:

```bash
riscv32-unknown-elf-gcc -o program.elf path/to/output/program.S
spike --isa=rv32gc /risc-v/riscv32-unknown-elf/bin/pk program.elf
```

See each homework's README for its exact environment and commands.

---

## 繁體中文

### 專案概述

本 repository 記錄了 P 語言編譯器的完整開發歷程。五個作業並非彼此獨立，而是逐步擴充同一套編譯器：從讀取原始碼、辨識 token、檢查語法、建立 AST、執行語意與型別檢查，到最後產生 RISC-V 組合語言並在 Spike 模擬器上執行。

這個專案涵蓋編譯器的**前端（front end）**與**後端（back end）**。前端負責理解程式結構、管理作用域並拒絕不合法的程式；後端則走訪已驗證的 AST，為變數、運算式、函式、條件分支與迴圈產生 RISC-V 指令。

### 主要成果

- 使用 Flex 建立完整的 P 語言 scanner，處理識別字、保留字、多種數值格式、字串、運算子、註解及控制編譯器輸出的 pseudocomment。
- 使用 Bison 定義 LALR(1) grammar，正確處理宣告、函式、敘述、陣列、運算式以及運算子的優先順序與結合方向。
- 使用 C++14 設計具型別資訊的 AST 類別階層，並透過 Visitor pattern 分離不同 compiler pass。
- 實作巢狀作用域、symbol lookup、型別傳遞、型別轉換規則與詳細的語意錯誤診斷。
- 以 stack-based expression evaluation 產生 RISC-V 組合語言，並自行管理 stack frame。
- 支援 register／stack 參數傳遞、early return、遞迴呼叫、巢狀函式呼叫及 caller cleanup。
- 除必要功能外，另完成 boolean 與一維／二維陣列的 code generation。
- 使用自動化測試、額外 edge cases、AddressSanitizer 與 Spike 模擬器驗證各階段成果。

### Repository 結構

| 目錄 | 編譯器階段 | 主要成果 | 實作報告 |
| --- | --- | --- | --- |
| [`hw1/`](./hw1/) | 詞法分析 | Flex scanner | [`hw1/report/README.md`](./hw1/report/README.md) |
| [`hw2/`](./hw2/) | 語法分析 | Bison LALR(1) parser | [`hw2/report/README.md`](./hw2/report/README.md) |
| [`hw3/`](./hw3/) | 中間表示法 | C++ AST 與 AST dumper | [`hw3/report/README.md`](./hw3/report/README.md) |
| [`hw4/`](./hw4/) | 語意分析 | Symbol table、型別檢查與錯誤診斷 | [`hw4/report/README.md`](./hw4/report/README.md) |
| [`hw5/`](./hw5/) | 程式碼生成 | RISC-V compiler back end | [`hw5/report/README.md`](./hw5/report/README.md) |

每個資料夾都是該開發階段的完整歷史版本，包含規格、原始碼、Makefile、測試及個人實作報告。

### HW1 — 詞法分析器

**目標：**使用 Flex 將 P 語言原始碼轉換成 token stream。

Scanner 定義了分隔符號、算術／關係／邏輯運算子、保留字、識別字、整數、浮點數、科學記號與字串的詞法規則，也能忽略空白並處理 C 與 C++ 形式的註解。

主要實作內容：

- 使用獨立 scanner state 處理字串、註解及 pseudocomment，避免與一般 token 規則互相干擾。
- 實作可切換原始碼及 token 輸出的 compiler-control pseudocomment。
- 以 buffer 組合字串，並將字串中的連續雙引號轉換為單一字面雙引號。
- 謹慎安排重疊規則的順序，正確辨識科學記號、數值邊界與較長的 token pattern。
- 對具有內容的 token 輸出其種類與實際值，方便除錯與驗證。

此階段累積了 regular expression、scanner state、longest-match、input buffering 及錯誤 token 處理的實作經驗。

### HW2 — LALR(1) 語法分析器

**目標：**使用 Bison/Yacc 判斷 token stream 是否符合 P 語言的 context-free grammar。

Parser 涵蓋 program unit、變數與常數宣告、scalar／array type、函式宣告與定義、compound statement、assignment、I/O、條件判斷、迴圈、return、函式呼叫及運算式。

主要實作內容：

- 讓 Flex 的 `yylex()` 回傳 grammar token 給 Bison 的 `yyparse()`，完成 scanner 與 parser 的串接。
- 將規格中的 optional 與 repetition 寫成 nullable production 與 recursive production。
- 定義 unary／binary operator 的 precedence 與 associativity，排除 grammar ambiguity。
- 支援巢狀運算式、陣列索引、函式參數及主要控制流程結構。
- 在語法錯誤發生時提供對應的原始碼位置與內容。

此階段的核心收穫，是將語言規格轉換為可維護的 LALR(1) grammar，並實際處理 ambiguity、recursion、precedence 與 parser generator 的行為。

### HW3 — 抽象語法樹

**目標：**將成功 parse 的程式轉換為後續 compiler pass 可以重複使用的結構化中間表示法。

此階段將專案從以 C 為主的 parsing action 擴充為模組化的 C++14 架構。AST 可表示 program、declaration、variable、constant、function、compound statement、assignment、I/O、branch、loop、return、function invocation、variable reference 以及 unary／binary expression。

主要實作內容：

- 建立以 `AstNode` 為共同介面的 class hierarchy，並讓各 node 保存自己的屬性。
- 在 Bison semantic action 建立 node，同時保留 source location 與 semantic value。
- 明確表示 parent-child 關係，並透過 `visitChildNodes()` 統一遞迴走訪方式。
- 使用 Visitor pattern，讓 AST dump、語意分析與 code generation 可以獨立擴充，不必將所有操作塞進每個 node class。
- 使用 STL container 管理宣告、敘述、參數、argument 與陣列 index 等不定長度資料。
- 實作 AST dumper，確認 tree shape、node attribute 與 traversal order 是否正確。

此階段展示了物件導向拆分、遞迴 tree structure、separation of concerns，以及可支援多個 compiler pass 的 intermediate representation 設計能力。

### HW4 — 語意分析

**目標：**確認一個語法正確的程式，是否也符合 P 語言的作用域與型別規則。

Semantic analyzer 走訪 AST、建立 symbol table、傳遞 expression type，並依照正確順序回報錯誤。Symbol table 架構包含：

- `SymbolEntry`：保存名稱、種類、scope level、type、attribute、parameter 與 error state。
- `SymbolTable`：保存單一 scope 中的 symbol，並維持宣告順序。
- `SymbolManager`：以 stack 管理 symbol table，負責進入、離開與查詢巢狀 scope。

完成的檢查包含：

- 同一 scope 的重複宣告，以及 loop variable 不可在內層 scope 重新宣告的特殊規則。
- 未宣告識別字，以及將非變數／非函式 symbol 當成變數／函式使用。
- 非法陣列維度、非整數 index 及過多 array subscript。
- Unary／binary operand 型別、integer-to-real coercion、比較規則及字串串接。
- 函式 argument 數量／型別與 return type compatibility。
- `print`／`read` 的 scalar 限制，以及 constant 與 loop variable 的寫入保護。
- Assignment 的型別相容性、array/scalar mismatch 與不合法的 assignment target。
- `if`／`while` 的 boolean condition、合法的 `for` bound，以及 program／procedure 中不合法的 return。

本階段最具挑戰性的部分是**錯誤診斷順序**：某個 child node 發生錯誤時，不能造成 crash 或產生大量誤導性的連鎖錯誤；但不相依的其他區塊仍應繼續分析。因此實作中會記錄 error state、保守處理無法推論的型別，並只中止真正依賴失敗結果的檢查。

### HW5 — RISC-V 程式碼生成

**目標：**將通過驗證的 AST 轉換為 RISC-V 組合語言，並在 Spike 模擬器上執行結果。

Code generator 是另一個 AST visitor。它負責產生 data／text section、配置儲存空間、以 stack-machine 策略計算 expression，並為結構化控制流程建立 label。

完成的 back-end 功能：

- 使用 `.bss`／`.comm` 配置 global variable，使用 `.rodata` 保存 global constant。
- 透過 frame pointer relative offset 存取 local variable 與 local constant。
- 支援 integer／boolean literal、unary minus、算術、modulo 與 relational operator。
- 根據 assignment 的 LHS／RHS 正確區分變數的 address 與 value。
- 透過 runtime helper function 支援 `print` 與 `read`。
- 使用唯一 branch label 實作 `if`／`else`、巢狀條件、`while` 及 inclusive `for` loop。
- 產生 function prologue／epilogue，保存 `ra` 與 `s0` 並管理 stack frame。
- 前八個函式參數使用 `a0`–`a7`，其餘參數放置於 stack。
- 實作 caller-side argument cleanup、以 `a0` 回傳結果、共用 function-end label 的 early return、巢狀呼叫與 recursion。
- 額外支援 boolean 及一維／二維陣列，包括連續記憶體配置、索引位址計算，以及以 base address 傳遞 array parameter。

後端最困難的問題，是在巢狀運算式與函式呼叫之間維持 stack invariant。每一次 push、pop、argument slot、local offset 與 cleanup 都必須符合 calling convention。產生的 `.S` 檔會透過 RISC-V GNU toolchain 組譯及連結，並在 Spike 上執行，以實際輸出驗證 compiler 行為。

### 工程與測試方式

- **增量式架構：**每個階段重用並擴充前一階段，讓問題能依 compiler phase 隔離與除錯。
- **Pass 分離：**scanner、parser、AST construction、semantic analysis 與 code generation 各自具有清楚的責任與介面。
- **中間輸出檢查：**透過 token stream、AST dump、symbol-table dump、semantic message 與 RISC-V assembly 逐階段驗證結果。
- **自動化 regression test：**每個 homework 都提供可由 `make test` 執行的 Python test harness，並將輸出與 reference result 比較。
- **Edge-case 測試：**額外測試數值／字串邊界、grammar corner case、redeclaration、array、function call、loop variable、return、stack cleanup、label correctness、recursion 及超過八個參數的呼叫。
- **記憶體除錯：**開發設定啟用 compiler warning 與 AddressSanitizer，以提早發現記憶體錯誤。
- **可重現環境：**Docker 與 Make target 提供一致的 Flex、Bison、C/C++ compiler 及 RISC-V toolchain 環境。

### 建置與執行

每個 homework 都可以獨立建置。若要查看最完整的 compiler，請從 `hw5` 開始：

```bash
cd hw5
make docker-pull
./activate_docker.sh
make
make test
```

將 P 程式編譯為 RISC-V assembly：

```bash
./compiler path/to/program.p --save-path path/to/output
```

在提供的環境中，可以將產生的 `.S` 檔連結並透過 Spike 執行：

```bash
riscv32-unknown-elf-gcc -o program.elf path/to/output/program.S
spike --isa=rv32gc /risc-v/riscv32-unknown-elf/bin/pk program.elf
```

各階段的完整規格、環境需求與操作方式，請參考對應 homework 資料夾內的 README。
