#pragma once
#pragma pack(1)
#pragma GCC diagnostic ignored "-Wall"

#include "tests/test_macro_header.h"
#include "tests/tc_common.h"

// 1. Object-like macros (Constants, Chaining, Recursion guard)
#define BUFFER_SIZE 1024
#define CHAIN_BASE 5
#define CHAIN_EXP (CHAIN_BASE + 10)
#define x (x + 1)

// 2. Function-like macros (Basic, Nested parens, Multi-call, Nested definitions)
#define ADD(a, b) ((a) + (b))
#define DOUBLE(x) ((x) * 2)
#define QUAD(x) DOUBLE(DOUBLE(x))

// 3. Stringification (#), Token Pasting (##), Variadics (...)
#define TO_STR(s) #s
#define CONCAT(a, b) a ## b
#define MAKE_OP(op) op ## =
#define LOG(fmt, ...) printf(fmt, __VA_ARGS__)
#define VAR_TO_STR(...) #__VA_ARGS__

// 4. Helper macros for conditionals and #line
#define A 10
#define B 20
#define VER 3
#define CH 'A'
#define ZERO_VAL 0
#define EMPTY_FLAG
#define GLUE(p, q) p ## q
#define NEW_L 900
#define NEW_F "virtual_all.c"

int main() {
    // A. Header & Object Macros
    int h_val = HEADER_CONST;
    int h_mult = MULT(3, 4);
    int buf = BUFFER_SIZE;
    int chain = CHAIN_EXP;


    // B. Function Macros, Multi-call, Comma Protection, Nested Arg & Body
    int sum1 = ADD(10, 20);
    int sum2 = ADD(30, 40);
    int pair = ADD((1, 2), 7);
    int nested_arg = ADD(DOUBLE(5), 10);
    int nested_body = QUAD(5);

    // C. Stringification (#), Token Pasting (##), Variadics (...)
    char* s1 = TO_STR(hello_world);
    char* s2 = TO_STR("quoted");
    int CONCAT(my_, var) = 100;
    int pasted_num = CONCAT(12, 34);
    int op_test = 10;
    op_test MAKE_OP(+) 5;
    LOG("val: %d, %d", 1, 2);
    char* va_str = VAR_TO_STR(x, y, z);

    // D. #undef + #ifdef / #ifndef interaction
#define TEMP_VAL 42
    int t1 = TEMP_VAL;
#ifdef TEMP_VAL
    int t1_ifdef = 1;
#endif
#undef TEMP_VAL
    int TEMP_VAL = 99;
#ifndef TEMP_VAL
    int t1_ifndef = 2;
#else
    int t1_ifndef_fail = 0;
#endif

    // E. Full #if / #elif / #else / #endif expressions (unary, binary, ternary, defined, chars, hex, octal, backslash, nested)
#if (2 + 3 * 4 == 14) && (10 - 3 - 2 == 5) && (2 & 2 == 2) == 0 && (1 || 0 && 0) == 1
    int cond_bin = 101;
#else
    int cond_bin_fail = 0;
#endif

#if - -5 == 5 && ~(-1) == 0 && (!0 ? 10 : 20) == 10 && (0 ? 1 ? 2 : 3 : 4) == 4 && (0 ? 2 : 3 ? 4 : 5) == 4
    int cond_ut = 102;
#else
    int cond_ut_fail = 0;
#endif

#if defined(EMPTY_FLAG) && defined ZERO_VAL && !ZERO_VAL && defined(ADD) && \
    GLUE(1, 2) == 12 && ADD(A, B) == 30 && CH == 65 && '\n' == 10 && 0x10 == 16 && 010 == 8 && UNDEF_X == 0
    int cond_macro = 103;
#else
    int cond_macro_fail = 0;
#endif

#if VER == 1
#error Should not trigger in #if false
#elif VER == 2
#error Should not trigger in #elif false
#elif VER == 3
    #ifdef MULT
    int cond_elif_nested = 104;
    #endif
#else
    int cond_elif_fail = 0;
#endif

    // F. Nested #if + skipped #error with #if 0 text
#if 0
    #error Should never trigger inside #if 0
    #ifdef A
    int skip_fail1 = 0;
    #endif
#else
    int after_skip = 105;
#endif

    // G. Null directive (#) before variable named error
#
    int error = 106;

    // H. Built-in Predefined Macros before #line
    int bl = __LINE__;
    char* bf = __FILE__;
    char* bd = __DATE__;
    char* bt = __TIME__;
    int bs = __STDC__;
    long bsv = __STDC_VERSION__;

#ifdef __STDC__
    #if defined(__LINE__) && __STDC__ == 1 && __STDC_VERSION__ >= 201112L
    int b_cond = 107;
    #endif
#endif

    // I. #line directive + macro expansion + built-in macros + #include isolation
#line NEW_L NEW_F
    int at_900 = __LINE__;
    char* at_900_file = __FILE__;
    int at_902_macro = A;
#include "tests/tc_left.h"
    int back_at_904 = 108;

    // J. #line + __LINE__ + __FILE__ across #if, #elif, #else, macros, and #include
#define GET_LINE() __LINE__
#define GET_FILE() __FILE__
#if __LINE__ == 909
    int if_expr_line = __LINE__;
    char* if_expr_file = __FILE__;
    #line 1200 "from_if.c"
    int inside_if_1200 = __LINE__;
#else
    int if_expr_fail = 0;
#endif
#if 0
    #line 9999 "never.c"
#endif
    int after_if_line = __LINE__;
    char* after_if_file = __FILE__;
    int macro_line = GET_LINE();
    char* macro_file = GET_FILE();
#include "tests/tc_right.h"
    int back_after_right = __LINE__;
    char* file_after_right = __FILE__;

    // K. # (stringification) and ## (token pasting) edge cases
#define PASTE3(a, b, c) a ## b ## c
#define PASTE3_XYZ(x, y, z) x ## y ## z
    char* str_space = TO_STR(a + b);
    char* str_empty = TO_STR();
    char* str_esc_s = TO_STR("hello\n");
    char* str_esc_c = TO_STR('\n');
    char* str_quote_c = TO_STR('"');
    int CONCAT(, foo_1) = 1;
    int CONCAT(foo_2, ) = 2;
    int empty_paste = CONCAT(, ) 42;
    int PASTE3(my_, var_, 3) = 3;
    int PASTE3(, , empty_c) = 4;
    int PASTE3_XYZ(y, , 9) = 5;
    int multi_chain = PASTE3(v_, 1 + 2, 0);

    // L. Ternary short-circuiting in #if
#if (1 ? 5 : (1 / 0)) == 5 && (0 ? (1 / 0) : 7) == 7 && (1 ? (0 ? (1 / 0) : 9) : (1 / 0)) == 9
    int tern_sc_ok = 1;
#else
    int tern_sc_fail = 0;
#endif

    // M. && and || short-circuiting in #if
#if !(0 && (1 / 0)) && (1 || (1 / 0)) && (0 && (1 / 0) || 1) && (1 || (1 / 0) && 0) && ((5 || (1 / 0)) == 1) && ((0 && (1 / 0)) ? 10 : 20) == 20
    int logic_sc_ok = 1;
#else
    int logic_sc_fail = 0;
#endif

    // N. Backslash-newline continuation line tracking
#line 2000 "cont.c"
#define ML_ADD(a, b) \
    ((a) + \
     (b))
    int ml_val = ML_ADD(3, 4);
    int after_ml_def = __LINE__;
    // single comment continued \
       still in comment
    int after_sl_comm = __LINE__;
    /* multi comment \
       continued
       end */
    int after_ml_comm = __LINE__;
    char* cont_str = "hello \
world";
    int after_str_cont = __LINE__;

    // O. Object-like macros with built-ins, nested function-like calls, mutual recursion, and normal vars
#define OBJ_LINE __LINE__
#define OBJ_FILE __FILE__
#define OBJ_ADD ADD(10, 20)
#define OBJ_QUAD QUAD(5)
#define MUT_A MUT_B
#define MUT_B MUT_A
#define OBJ_VAR normal_var + 1
    int obj_line_val = OBJ_LINE;
    char* obj_file_val = OBJ_FILE;
    int obj_fn_1 = OBJ_ADD;
    int obj_fn_2 = OBJ_QUAD;
    int mut_val = MUT_A;
    int normal_var = 0;
    int obj_var_val = OBJ_VAR;

    // P. Self-referential / mutually recursive function-like macros + 1.1 combinations
#define SELF_FN(x) SELF_FN(x)
#define MUT_FN_A(x) MUT_FN_B(x)
#define MUT_FN_B(x) MUT_FN_A(x)
#define OBJ_SELF SELF_FN(OBJ_LINE)
#define DOUBLE_IN_OBJ DOUBLE(DOUBLE(OBJ_LINE))
    int self_1 = SELF_FN(5);
    int self_2 = SELF_FN(ADD(1, 2));
    int self_3 = SELF_FN(SELF_FN(7));
    int mut_fn = MUT_FN_A(9);
    int obj_self_val = OBJ_SELF;
    int dbl_obj = DOUBLE_IN_OBJ;
    char* str_unexp = TO_STR(OBJ_LINE);

    // Q. Circular, missing/empty, and chained #include tests
#include "tests/tc_ping.h"
#include "tests/tc_mixed.h"
#include "tests/tc_chain1.h"

    return 0;
}
#
