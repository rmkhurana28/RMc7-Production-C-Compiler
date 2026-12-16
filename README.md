# RMc7 - Level-7 Production C Compiler

A complete C compiler implementation in C++ targeting 90-95% ISO C coverage.

---

## 🎯 Project Overview

**RMc7** is a full-specification C compiler designed to handle production-level C code with advanced optimization capabilities.

**Developer:** Ridham Khurana  
**Language:** C++ (C++17)  
**Target:** x86-64 Assembly  
**Level:** 7 (Full-Spec Production Compiler)

---

## 📑 Syntax Reference

A complete reference for all supported syntax, declarators, types, operators, and parser rules:

👉 **[RMc7 Syntax Reference](./RMc7_Syntax_Reference.md)**

---

## 📋 Supported Features

### **Data Types**
- [x] `int`
- [x] `double`
- [x] `float`
- [x] `char`
- [x] `bool`
- [x] `void`
- [x] `short`
- [x] `long`
- [x] `unsigned`
- [x] `signed`

### **Control Flow**
- [x] `if` / `else`
- [x] `while`
- [x] `do-while`
- [x] `for`
- [x] `switch` / `case` / `default`
- [x] `break`
- [x] `continue`
- [x] `return`
- [x] `goto`

### **Data Structures**
- [x] `struct`
- [x] `union`
- [x] `enum`
- [x] Arrays
- [x] Pointers (single and multi-level)
- [x] `typedef`

### **Storage Classes & Qualifiers**
- [x] `static`
- [x] `extern`
- [x] `const`
- [x] `auto`
- [x] `register`
- [x] `volatile`

### **Operators**

**Arithmetic:**
- [x] `+` `-` `*` `/` `%`
- [x] `++` `--`

**Relational:**
- [x] `<` `<=` `>` `>=` `==` `!=`

**Logical:**
- [x] `&&` `||` `!`

**Bitwise:**
- [x] `&` `|` `^` `~` `<<` `>>`

**Assignment:**
- [x] `=` `+=` `-=` `*=` `/=` `%=` `&=` `|=` `^=` `<<=` `>>=`

**Other:**
- [x] `?:` (ternary)
- [x] `.` (member access)
- [x] `->` (pointer member access)
- [x] `sizeof`

### **Preprocessor Directives**
- [x] `#include`
- [x] `#define`
- [x] `#ifdef` / `#ifndef`
- [x] `#if` / `#elif` / `#else` / `#endif`
- [x] `#undef`
- [x] `#pragma`
- [x] `#line`
- [x] `#error`

### **Advanced Features**
- [x] Functions (declaration, definition, calls, recursion)
- [x] Dynamic memory allocation (`malloc`, `calloc`, `realloc`, `free`)
- [x] Multi-file compilation and linking
- [x] String literals
- [x] Character literals
- [x] Escape sequences (`\n`, `\t`, `\\`, etc.)
- [x] Comments (`//` and `/* */`)

---

## 🏗️ Compiler Architecture

### **Pipeline Phases:**
0. **Preprocessing** - Directive handling & file inclusion (~97% Complete)
1. **Lexical Analysis** - Tokenization 
2. **Syntax Analysis** - Parsing & AST generation (Frozen)
3. **Semantic Analysis** - Type checking & symbol tables
4. **Intermediate Code Generation** - Three-Address Code
5. **Optimization** - Multiple optimization passes
6. **Code Generation** - x86-64 Assembly output
7. **Assembly & Linking** - Executable generation

---

## 🚀 Current Status

**Phase 0 - Preprocessing:** ✅ ~97% COMPLETE
- ✅ `#include <file.h>` and `#include "file.h"` (relative directory + include-path search, nested includes, unguarded re-includes, and circular include protection)
- ✅ `#define` object-like and function-like macros (empty args, nested expansions, argument pre-expansion, self-recursion inhibition, whitespace-preserving stringification `#`, chained token pasting `##`, and variadic `...` / `__VA_ARGS__`)
- ✅ `#undef` directive (object-like and function-like macros)
- ✅ Conditional compilation (`#if`, `#ifdef`, `#ifndef`, `#elif`, `#else`, `#endif`, `defined`, 64-bit signed/unsigned arithmetic & comparisons, short-circuiting `&&`/`||`/`?:`, and multi-character literals)
- ✅ `#pragma` (including `#pragma once`), `#line` (with backslash-continuation line tracking), `#error`, and null directive (`#`)
- ✅ Built-in predefined macros (`__LINE__`, `__FILE__`, `__DATE__`, `__TIME__`, `__STDC__`, `__STDC_VERSION__`, `__STDC_HOSTED__`)
- ✅ Preprocessor verification suite across multi-file headers and conditional edge cases (300+ test cases, 100% pass rate)

**Phase 1 - Lexical Analysis:** ✅ COMPLETE
- Full tokenization for all C syntax (~140 token types)
- All operators (single & multi-character)
- String/char literals with escape sequences
- Number literals (int, float, double)
- Comments (single & multi-line)
- Line/column tracking

**Phase 2 - Syntax Analysis (Parser):** 🧊 FROZEN (~98%)
> 🧊 Parser is stable and currently frozen while Phase 0 (Preprocessing) finalizes (~97% complete).

- ✅ Type collection algorithm (storage classes, qualifiers, sign/size modifiers)
- ✅ Type validation system with compatibility rules (87 test cases, 100% pass rate)
- ✅ Typedef expansion (recursive resolution)
- ✅ Declarator parsing (variables, arrays, pointers, function pointers)
- ✅ Complex declarator patterns (multi-level nesting, deferred star application)
- ✅ Function parameter evaluation (named/unnamed, variadic functions)
- ✅ Syntax validation (variable vs function classification, invalid pattern detection)
- ✅ Expression parsing with operator precedence (55 test cases, 100% pass rate)
- ✅ All operators: arithmetic, bitwise, logical, comparison, assignment, ternary, comma
- ✅ Precedence climbing algorithm (15 precedence levels, correct associativity)
- ✅ Expression statements (standalone expressions outside declarations)
- ✅ Added sizeof operator and type cast expressions
- ✅ Expression parsing testing (~370 test cases, 100% pass rate)
- ✅ Statement parsing (if/else, while, do-while, for, switch/case/default, break, continue, return, goto/labels) — ~100 test cases, 100% pass rate
- ✅ Function definitions with body parsing and block expressions
- ✅ Struct parsing (named, anonymous, self-referencing, nested) — 50+ test cases, 100% pass rate
- ✅ Union parsing (named, anonymous, forward declarations, nested) — 100+ test cases, 100% pass rate
- ✅ Enum parsing (named, anonymous, explicit values, implicit values) — 100+ test cases, 100% pass rate
- ✅ Typedef parsing (primitive types, pointers, arrays, function pointers, structs, unions, enums) — 250 test cases, 100% pass rate

---

## 📊 Language Coverage Target

**Target:** 90-95% of ISO C core features

---

## 🛠️ Build Instructions

```bash
# Compile the project
make

# Run the compiler
./build/rmc7

# Clean build artifacts
make clean
```

---

## 📁 Project Structure

```
RMc7/
├── src/
│   ├── lexer/
│   │   ├── Token.h          # Token definitions (~140 types)
│   │   ├── Lexer.h          # Lexer interface
│   │   ├── Lexer.cc         # Lexer implementation (complete)
│   │   └── Preprocessor.cc  # Preprocessor (directives, macros, conditionals, built-ins; ~97% complete)
│   ├── parser/
│   │   ├── Parser.h         # Parser interface
│   │   ├── Parser.cc        # Parser implementation (in progress)
│   │   ├── Helper.h         # Type system utilities
│   │   ├── Helper.cc        # Type validation & typedef expansion
│   │   ├── ASTNode.h/cc     # Base AST node class
│   │   ├── DeclarationNode.h/cc    # Declaration AST nodes
│   │   ├── ExpressionNode.h/cc     # Expression AST nodes
│   │   └── StatementNode.h/cc      # Statement AST nodes
│   ├── OutputWriter.h/cc    # Token output formatting
│   └── Main.cc              # Entry point
├── build/                   # Compiled binary, object files, and run output
├── tests/
│   ├── test_input.c         # Main active test C file
│   ├── preprocessor/        # Preprocessor header & include test fixtures
│   └── parser/              # Parser unit & legacy tests
├── Makefile                 # Build automation
└── README.md                # This file
```

---

## 📝 License

**Educational Portfolio License**

Copyright © 2026 Ridham Khurana (RM)

This software is provided as a portfolio demonstration and educational resource.

**Permitted Uses:**
- View, clone, and run this code for evaluation and review purposes
- Study the implementation to learn compiler design concepts and techniques
- Test functionality and modify test cases locally for assessment
- Use for recruitment, hiring, interview evaluation, and skills assessment
- Reference specific implementations in technical discussions with proper attribution

**Prohibited Uses:**
- Incorporating this code into your own projects, products, or portfolio
- Submitting this code (modified or unmodified) as part of academic coursework
- Redistributing or publishing this code or derivative works
- Using this code for commercial purposes without explicit permission
- Presenting this work as your own or without proper attribution to the author

**Note:** This code is shared to demonstrate the author's technical capabilities 
and to serve as an educational resource for those learning compiler design. 
For any use case beyond evaluation and learning, please contact the author.

**Contact:** khurana.ridham222@gmail.com

---

**Status:** 🚧 Active Development
