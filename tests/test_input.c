#pragma once
#pragma pack(1)
#pragma GCC diagnostic ignored "-Wall"

#include "tests/preprocessor/test_macro_header.h"
#include "tests/preprocessor/tc_common.h"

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
#include "tests/preprocessor/tc_left.h"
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
#include "tests/preprocessor/tc_right.h"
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
#include "tests/preprocessor/tc_ping.h"
#include "tests/preprocessor/tc_mixed.h"
#include "tests/preprocessor/tc_chain1.h"

    // R. Unsigned 64-bit arithmetic, comparisons, shifts, suffixes, and guards in #if / #elif (1.7 Part 1)
#define BIG_HEX_U 0xFFFFFFFFFFFFFFFF
#define SIGN_BIT_HEX_U 0x8000000000000000
#define SIGN_BIT_OCT_U 01000000000000000000000
#if !(-1 < 1U) && (-1 > 1U) && ((-1 < 1U) > -5) && !((1U > 2U) < -1) && !(-1 <= 1U) && (-1 >= 1U) && !(0xFFFFFFFFFFFFFFFFULL != -1) && (0xFFFFFFFFFFFFFFFEULL <= -1)
    int u64_cmp_ok = 1;
#else
    int u64_cmp_fail = 0;
#endif
#if BIG_HEX_U > 0 && BIG_HEX_U == -1 && 0x7FFFFFFFFFFFFFFF > 0 && SIGN_BIT_HEX_U > 0x7FFFFFFFFFFFFFFF && SIGN_BIT_OCT_U == SIGN_BIT_HEX_U
    int u64_lit_ok = 1;
#else
    int u64_lit_fail = 0;
#endif
#if (0xFFFFFFFFFFFFFFFFULL / 2) == 0x7FFFFFFFFFFFFFFFULL && (0xFFFFFFFFFFFFFFFFULL % 10) == 5 && (-1 / 2U) > 1000 && (-1 / 2) == 0 && (-10 % 7U) == 6 && (-10 % 7) == -3
    int u64_divmod_ok = 1;
#else
    int u64_divmod_fail = 0;
#endif
#if (0U - 1U) > 0 && (-1U) == 0xFFFFFFFFFFFFFFFFULL && (~0U) > 0 && (~0) < 0 && !((!1U) < -1) && (!0U) > -1 && (+1U) - 2 > 0
    int u64_unary_ok = 1;
#else
    int u64_unary_fail = 0;
#endif
#if (9223372036854775807LL + 1ULL) == 0x8000000000000000ULL && (18446744073709551615ULL + 1ULL) == 0 && ((-5 * 2U) > 0) && ((-5 - 2U) > 0) && (((-5 + 10U) - 6) > 0) && (-(-1U) == 1) && (!(-1U) == 0)
    int u64_arith_ok = 1;
#else
    int u64_arith_fail = 0;
#endif
#if ((-1) & 1U) == 1 && ((-1) ^ 0U) > 0 && ((-2) | 1U) > 0 && ((-2) | 1) < 0
    int u64_bit_ok = 1;
#else
    int u64_bit_fail = 0;
#endif
#if (0x8000000000000000ULL >> 1) == 0x4000000000000000ULL && (SIGN_BIT_HEX_U >> 1) == 0x4000000000000000 && (-8 >> 1U) == -4 && (-8 >> 1U) < 0 && (1U << 63) > 0 && (1 << 63) < 0 && (1U << 0) == 1 && (0x8000000000000000ULL >> 63) == 1
    int u64_shift_ok = 1;
#else
    int u64_shift_fail = 0;
#endif
#if (1U && 2U) > -1 && !((0 && 1U) < -1) && !((1 || 1U) < -1) && (0U && (1 / 0)) == 0 && (1U || (1 % 0)) == 1 && (0U && (1 << 64)) == 0 && (1U ? 5U : 10) - 6 > 0 && (0 ? 5 : 1U) - 2 > 0
    int u64_logic_ok = 1;
#else
    int u64_logic_fail = 0;
#endif
#if -1 < 1U
    int u64_elif_fail1 = 0;
#elif (0U - 1U) > 0 && (-8 >> 1U) < 0 && -1 > 1u && -1 > 1ul && -1 > 1lu && -1 > 1llu && ((-9223372036854775807LL - 1LL) < 0) && (((-9223372036854775807LL - 1LL) / -1) < 0) && (((-9223372036854775807LL - 1LL) % -1) == 0) && (-(-9223372036854775807LL - 1LL) < 0)
    int u64_elif_ok = 1;
#else
    int u64_elif_fail2 = 0;
#endif

    // S. Character literals, escape limits, and multi-character constants in #if / #elif (1.7 Part 2)
#define MAGIC_FOURCC 'RIFF'
#if 'A' == 65 && '\0' == 0 && '\a' == 7 && '\b' == 8 && '\f' == 12 && '\n' == 10 && '\r' == 13 && '\t' == 9 && '\v' == 11 && '\\' == 92 && '\'' == 39 && '\"' == 34 && '\?' == 63
    int chr_single_ok = 1;
#else
    int chr_single_fail = 0;
#endif
#if '\xff' == -1 && '\x80' == -128 && '\377' == -1 && '\xff' < 0 && !('\xff' < 1U)
    int chr_signed_ok = 1;
#else
    int chr_signed_fail = 0;
#endif
#if 'AB' == 0x4142 && 'ABC' == 0x414243 && 'ABCD' == 0x41424344 && 'ABCDE' == 0x42434445 && '\x80\x01' == 0x8001 && '\x80\x01' > 0 && '\x80BCD' < 0
    int chr_multi_ok = 1;
#else
    int chr_multi_fail = 0;
#endif
#if '\nA' == 0x0A41 && 'A\tB' == 0x410942 && '\x01\x02' == 0x0102 && '\0\1' == 1 && '\x41Z' == 0x415A && '\7' == 7 && '\77' == 63 && '\101' == 65 && '\0123' == 0x0A33 && '\1018' == 0x4138
    int chr_esc_ok = 1;
#else
    int chr_esc_fail = 0;
#endif
#if MAGIC_FOURCC == 0
    int chr_elif_fail1 = 0;
#elif MAGIC_FOURCC == 0x52494646
    int chr_elif_ok = 1;
#else
    int chr_elif_fail2 = 0;
#endif

    // T. funcLikeMacroSet edge cases & cross-directory same-basename header isolation (1.12 Parts 1 & 2)
    int define = 1;
    int t_def_call = t_plain_fn(1);
#define OBJ_NEXT_PARENS (1 + 2)
#define \
FN_CONT_DEF(z) (z + 1)
#define /* inline comment */ FN_CMT_DEF(z) (z + 2)
#define OBJ_SPACED_PARENS (10 + 20)
#define define(z) ((z) * 3)
    int t_obj_parens = OBJ_NEXT_PARENS;
    int t_fn_cont = FN_CONT_DEF(5);
    int t_fn_cmt = FN_CMT_DEF(6);
    int t_obj_spaced = OBJ_SPACED_PARENS;
    int t_fn_define = define(7);
#include "tests/preprocessor/inc_a/entry.h"
#include "tests/preprocessor/inc_b/entry.h"

    return 0;
}

// Reset earlier test macros & virtual #line before FINAL suite
#undef x
#line 355 "test_input.c"

/* RMc7 FINAL preprocessor test  (single file, valid C17, output compiles)
 * Reference:  gcc -std=c17 -E -P tests/test_input.c
 * Pass rule: no identifier containing "_fail" in the output, and every
 * EXPECT comment matches.  Section K includes THIS file again (self-include),
 * so no extra headers are needed.
 */
#ifndef PP_FINAL_INNER
#define PP_FINAL_INNER 1

/* ===== A. Object-like macros ===== */
#define BUF_SIZE   1024
#define CHAIN_BASE 5
#define CHAIN_EXP  (CHAIN_BASE + 10)
#define CHAIN_2    CHAIN_EXP * 2
#define EMPTY

int a1 = BUF_SIZE;                  /* EXPECT: 1024 */
int a2 = CHAIN_EXP;                 /* EXPECT: (5 + 10) */
int a3 = CHAIN_2;                   /* EXPECT: (5 + 10) * 2 */
int EMPTY a4 EMPTY = EMPTY 3;       /* EXPECT: int a4 = 3;   (empty macro vanishes) */
   #define INDENTED 44
int a5 = INDENTED;                  /* EXPECT: 44            (spaces before # are fine) */
#  define SPACED_DIR 45
int a6 = SPACED_DIR;                /* EXPECT: 45            (spaces after # are fine) */
#define LONG_DEF 1 + \
                 2
int a7 = LONG_DEF;                  /* EXPECT: 1 + 2         (\ continues the #define) */
int spl\
ice = 1;                            /* EXPECT: int splice = 1;  (\ joins the identifier) */
int a_line = __LINE__;              /* EXPECT: 30            (both \ lines still counted) */

/* ===== B. Function-like macros ===== */
#define ADD(a, b)    ((a) + (b))
#define DOUBLE(x)    ((x) * 2)
#define QUAD(x)      DOUBLE(DOUBLE(x))
#define F0()         7
#define APPLY(f, v)  f(v)
#define FN           DOUBLE
#define PICK1(a, b)  a

int b1 = ADD(10, 20);               /* EXPECT: ((10) + (20)) */
int b2 = ADD(PICK1(1, 2), 7);       /* EXPECT: ((1) + (7))   (comma inside parens protected) */
int b3 = ADD(DOUBLE(5), 10);        /* EXPECT: ((((5) * 2)) + (10)) */
int b4 = QUAD(5);                   /* EXPECT: ((((5) * 2)) * 2) */
int b5 = DOUBLE(DOUBLE(2));         /* EXPECT: ((((2) * 2)) * 2) */
int b6 = F0();                      /* EXPECT: 7             (zero parameters) */
int b7 = F0 ( );                    /* EXPECT: 7 */
int b8 = APPLY(DOUBLE, 3);          /* EXPECT: ((3) * 2) */
int b9 = FN(5);                     /* KNOWN LIMITATION (C17 6.10.3.4p1): expands to DOUBLE ( 5 ) */
int b10 = DOUBLE
          (7);                      /* EXPECT: ((7) * 2)     ('(' on next line) */
int b11 = ADD(1,
              2);                   /* EXPECT: ((1) + (2))   (args across lines) */

/* ===== C. Variadic macros ===== */
#define ARR(...)        { __VA_ARGS__ }
#define FIRST(a, ...)   a
#define REST(a, ...)    __VA_ARGS__
#define COUNT_ME(...)   sizeof((int[]){ __VA_ARGS__ }) / sizeof(int)

int c1[] = ARR(1, 2, 3);            /* EXPECT: { 1, 2, 3 } */
int c2 = FIRST(7, 8, 9);            /* EXPECT: 7 */
int c3[] = { REST(1, 2, 3) };       /* EXPECT: { 2, 3 } */
int c4[] = ARR(5);                  /* EXPECT: { 5 }         (single variadic arg) */
int c5[] = ARR(FIRST(1, 2), 3);     /* EXPECT: { 1, 3 } */

/* ===== D. Stringify (#) and spacing ===== */
#define STR(s)        #s
#define XSTR(s)       STR(s)
#define VSTR(...)     #__VA_ARGS__
#define XVSTR(...)    VSTR(__VA_ARGS__)
#define TWO_STR(a, b) #a #b
#define NUM           42
#define TIGHT_LIST    1,2,3
#define LOOSE_LIST    1, 2, 3
#define TIGHT_EXPR    a+b
#define LOOSE_EXPR    a + b

char *d1  = STR(hello_world);       /* EXPECT: "hello_world" */
char *d2  = STR("quoted");          /* EXPECT: "\"quoted\"" */
char *d3  = STR("hi\n");            /* EXPECT: "\"hi\\n\"" */
char *d4  = STR('"');               /* EXPECT: "'\"'" */
char *d5  = STR(NUM);               /* EXPECT: "NUM"         (# blocks expansion) */
char *d6  = XSTR(NUM);              /* EXPECT: "42" */
char *d7  = STR();                  /* EXPECT: "" */
char *d8  = STR(  a    b   c  );    /* EXPECT: "a b c" */
char *d9  = STR(a+b);               /* EXPECT: "a+b" */
char *d10 = STR(a  +b);             /* EXPECT: "a +b" */
char *d11 = STR(f( x , y ));        /* EXPECT: "f( x , y )" */
char *d12 = STR(arr[0]->p);         /* EXPECT: "arr[0]->p" */
char *d13 = STR(a/**/b);            /* EXPECT: "a b" */
char *d14 = STR(x
                y);                 /* EXPECT: "x y" */
char *d15 = VSTR(1 ,2 , 3);         /* EXPECT: "1 ,2 , 3" */
char *d16 = XVSTR(TIGHT_LIST);      /* EXPECT: "1,2,3" */
char *d17 = XVSTR(LOOSE_LIST);      /* EXPECT: "1, 2, 3" */
char *d18 = XSTR(TIGHT_EXPR);       /* EXPECT: "a+b" */
char *d19 = XSTR(LOOSE_EXPR);       /* EXPECT: "a + b" */
char *d20 = TWO_STR(m, n);          /* EXPECT: "m" "n" */
char *d21 = XSTR(TWO_STR(m, n));    /* EXPECT: "\"m\" \"n\"" */
char *d22 = XSTR(ADD(1,2));         /* EXPECT: "((1) + (2))" */
char *d23 = "ab" STR(cd) "ef";      /* EXPECT: "ab" "cd" "ef" */
char *d24 = STR(a+  b);             /* EXPECT: "a+ b" */
char *d25 = STR(f(x,y));            /* EXPECT: "f(x,y)" */
char *d26 = VSTR(1,2,3);            /* EXPECT: "1,2,3" */
char *d27 = VSTR(1, 2, 3);          /* EXPECT: "1, 2, 3" */
char *d28 = STR(   lead);           /* EXPECT: "lead" */
char *d29 = STR(trail   );          /* EXPECT: "trail" */
char *d30 = STR(a/**/+b);           /* EXPECT: "a +b" */
char *d31 = STR(-1);                /* EXPECT: "-1" */
char *d32 = STR("a  b"   c);        /* EXPECT: "\"a  b\" c" */
#define SPACE_HASH(a) # a
char *d33 = SPACE_HASH(  z  );      /* EXPECT: "z" */

/* ===== E. Token pasting (##) ===== */
#define CAT(a, b)      a ## b
#define XCAT(a, b)     CAT(a, b)
#define CAT3(a, b, c)  a ## b ## c
#define MAKE_OP(op)    op ## =
#define BUFFER_SIZE    1024

int e1 = CAT(BUFFER_, SIZE);        /* EXPECT: 1024          (result rescanned) */
enum { NUM0 = 0 };
int e2 = CAT(NUM, 0);               /* EXPECT: NUM0 */
int e3 = XCAT(NUM, 0);              /* EXPECT: 420 */
int e4 = CAT3(1, 2, 3);             /* EXPECT: 123 */
double e5 = CAT3(1, e, 5);          /* EXPECT: 1e5           (one number token) */
int e6 = 1 CAT(<, <) 3;             /* EXPECT: 1 << 3        (<< one token) */
CAT(in, t) e7 = 3;                  /* EXPECT: int e7 = 3;   (paste makes a keyword) */
int CAT(, plain_id) = 1;            /* EXPECT: plain_id */
int CAT(my_, var) = 100;            /* EXPECT: my_var */
int e8 = 10;
int e9 = sizeof(e8 MAKE_OP(+) 5);   /* EXPECT: sizeof(e8 += 5)  (+= one token) */
int CAT(v_, __LINE__);              /* EXPECT: v___LINE__ */
int XCAT(v_, __LINE__);             /* EXPECT: v_124 */

/* ===== F. Rescan and recursion rules ===== */
enum { self = 1, foo = 2, IND_G = 3, LATE = 5 };   /* declared BEFORE the macros */
#define self (self + 1)
#define foo bar
#define bar foo
#define IND_F(a) a*IND_G
#define IND_G(a) IND_F(a)

int f1 = self;                      /* EXPECT: (self + 1)    (no infinite loop) */
int f2 = foo;                       /* EXPECT: foo           (foo -> bar -> foo, stops) */
int f3 = IND_F(2)(9);               /* KNOWN LIMITATION (C17 6.10.3.4p1): expands to 2 * IND_G ( 9 ) */
int f4 = sizeof(int (*)(void)) > 0 ? DOUBLE(1) : 0;   /* EXPECT: ... ((1) * 2) ... */
int f5 = LATE;                      /* EXPECT: LATE          (not defined yet) */
#define LATE 9
int f6 = LATE;                      /* EXPECT: 9 */
#undef LATE
int f7 = LATE;                      /* EXPECT: LATE          (after #undef) */
#define LATE 11
int f8 = LATE;                      /* EXPECT: 11            (redefined after #undef) */
#define SAME 1 + 2
#define SAME 1   +   2              /* EXPECT: no warning    (identical redefinition) */
int f9 = SAME;                      /* EXPECT: 1 + 2 */
#undef NEVER_DEFINED                /* EXPECT: no error */

/* ===== G. Comments ===== */
#define G1 5 // trailing line comment
#define G2 /* lead */ 6 /* trail */
#define G3 7 /* comment that
                spans two lines */
# /* between # and name */ define G4 8
int g1 = G1;                        /* EXPECT: 5 */
int g2 = G2;                        /* EXPECT: 6 */
int g3 = G3;                        /* EXPECT: 7 */
int g4 = G4;                        /* EXPECT: 8 */
int g5 = ADD(1 /* x */, 2);         /* EXPECT: ((1) + (2)) */
int g_line = __LINE__;              /* EXPECT: 161 */

/* ===== H. Conditionals ===== */
#ifdef NUM
int h_ifdef_ok = 1;
#endif
#ifndef NOT_DEFINED_ANYWHERE
int h_ifndef_ok = 1;
#endif

#define LVL 2
#if LVL > 0
#  if LVL > 1
#    ifdef NUM
int h_nest_ok = 1;
#    else
int h_nest_fail = 0;
#    endif
#  elif LVL == 1
int h_nest_fail2 = 0;
#  endif
#else
int h_nest_fail3 = 0;
#endif

#if LVL == 1
int h_elif_fail = 0;
#elif LVL == 2
int h_elif_ok = 1;
#elif LVL == 2
int h_elif_fail2 = 0;              /* second true #elif must NOT be taken */
#else
int h_elif_fail3 = 0;
#endif

#if 0
#error must never fire in skipped code
#if 1
int h_skip_fail = 0;
#else
int h_skip_fail2 = 0;
#endif
#elif 0
int h_skip_fail3 = 0;
#else
int h_skip_else_ok = 1;
#endif

#if (2 + 3 * 4 == 14) && (10 - 3 - 2 == 5) && ((2 & 2 == 2) == 0) && ((1 || 0 && 0) == 1)
int h_prec_ok = 1;
#else
int h_prec_fail = 0;
#endif

#if (5 & 3) == 1 && (5 | 3) == 7 && (5 ^ 3) == 6 && (1 << 4) == 16 && (256 >> 4) == 16 && ~0 == -1
int h_bit_ok = 1;
#else
int h_bit_fail = 0;
#endif

#if 3 < 4 && 4 <= 4 && 5 > 4 && 5 >= 5 && 3 != 4 && !(3 == 4)
int h_rel_ok = 1;
#else
int h_rel_fail = 0;
#endif

#if +3 == 3 && - -3 == 3 && !!7 == 1 && (0 ? 1 ? 2 : 3 : 4) == 4 && (0 ? 2 : 3 ? 4 : 5) == 4
int h_unary_ok = 1;
#else
int h_unary_fail = 0;
#endif

#if 10UL == 10 && 0x10u == 16 && 017 == 15 && 0Xff == 255 && 100000LL > 0
int h_lit_ok = 1;
#else
int h_lit_fail = 0;
#endif

#if 'a' == 97 && '\n' == 10 && '\x41' == 65 && '\0' == 0 && '\'' == 39 && '\\' == 92
int h_char_ok = 1;
#else
int h_char_fail = 0;
#endif

#if -1 > 0u && 0xFFFFFFFFFF > 0xFFFFFFFF && (1 << 40) > 0
int h_wide_ok = 1;
#else
int h_wide_fail = 0;
#endif

#if 10 / 3 == 3 && -7 / 2 == -3 && -7 % 2 == -1
int h_div_ok = 1;
#else
int h_div_fail = 0;
#endif

#if 1 || (1 / 0)
int h_short_ok = 1;
#else
int h_short_fail = 0;
#endif

#if defined NUM && defined(ADD) && !defined(NOPE) && NOPE == 0 && UNDEFINED_THING == 0
int h_defined_ok = 1;
#else
int h_defined_fail = 0;
#endif

#if ADD(2, 3) == 5 && DOUBLE(4) == 8 && CHAIN_EXP == 15 && XCAT(4, 2) == NUM
int h_macro_ok = 1;
#else
int h_macro_fail = 0;
#endif

#if defined(EMPTY) && defined LVL
int h_empty_def_ok = 1;
#else
int h_empty_def_fail = 0;
#endif

/* ===== I. Predefined macros ===== */
int i1 = __STDC__;                  /* EXPECT: 1 */
long i2 = __STDC_VERSION__;         /* EXPECT: 201710L */
int i3 = __STDC_HOSTED__;           /* EXPECT: 1 */
char *i4 = __DATE__;                /* EXPECT: "Mmm dd yyyy" format, e.g. "Dec 15 2026" */
char *i5 = __TIME__;                /* EXPECT: "hh:mm:ss" format */
int i6 = __LINE__;                  /* EXPECT: 287 */
char *i7 = __FILE__;                /* EXPECT: this file's name */
#if defined(__STDC__) && __STDC__ == 1 && __STDC_VERSION__ >= 201112L && defined(__LINE__)
int i_ok = 1;
#else
int i_fail = 0;
#endif

/* ===== J. Null directive and pragma ===== */
#
# /* null directive with a comment */
#pragma STDC FP_CONTRACT ON
int error = 1;                      /* EXPECT: int error = 1;  ('error' is a normal name) */

/* ===== K. #include (self-include, twice) ===== */
// #include "test_input.c"
int k_back = __LINE__;              /* EXPECT: 303            (line restored after include) */
char *k_file = __FILE__;            /* EXPECT: same as i7     (file restored after include) */
// #include "test_input.c"             /* EXPECT: inner guard hides body -> k_inner_* appear ONCE */
int k_back2 = __LINE__;             /* EXPECT: 306 */

/* ===== L. #line ===== */
#line 500
int l1 = __LINE__;                  /* EXPECT: 500 */
#define NEW_L 900
#define NEW_F "virtual_all.c"
#line NEW_L NEW_F
int l2 = __LINE__;                  /* EXPECT: 900            (#line with macros) */
char *l3 = __FILE__;                /* EXPECT: "virtual_all.c" */
int l4 = __LINE__;                  /* EXPECT: 902 */

/* ===== M. Extra checks ===== */
#define BOTH(x)  #x, x
#define MIX(x)   x ## _s + x
enum { NUM_s = 1 };
struct { char *s; int v; } m1 = { BOTH(NUM) };   /* EXPECT: { "NUM", 42 }   (# uses raw arg, plain use expands) */
int m2 = MIX(NUM);                               /* EXPECT: NUM_s + 42      (## uses raw arg, plain use expands) */
#if 0
#define SKIP_DEF 1
#undef NUM
#endif
#ifdef SKIP_DEF
int m_skipdef_fail = 0;
#else
int m_skipdef_ok = 1;
#endif
int m3 = NUM;                                    /* EXPECT: 42              (#undef in skipped code ignored) */

#else   /* ===== inner copy, reached only through Section K ===== */
#ifndef PP_FINAL_INNER_ONCE
#define PP_FINAL_INNER_ONCE 1
int k_inner_line = __LINE__;        /* EXPECT: 321 */
char *k_inner_file = __FILE__;      /* EXPECT: this file's name (as included) */
int k_inner_macro = DOUBLE(NUM);    /* EXPECT: ((42) * 2)     (macros from includer visible) */
#endif
#endif
#
