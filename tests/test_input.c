#define A 10
#define B 20
#define ZERO_VAL 0
#define EMPTY_FLAG
#define NESTED_EXPR (A + B)
#define GLUE(x, y) x ## y

// 1. Every adjacent operator precedence boundary
// 1.1: / and % same level left-to-right; % and * same level left-to-right
#if 100 / 10 % 7 == 3 && 17 % 5 * 3 == 6
int e1_pass = 101;
#else
int e1_fail = 0;
#endif

// 1.2: + binds tighter than << ; << binds tighter than > and < ; << left-to-right
#if (1 << 2 + 1) == 8 && (1 << 3 > 7) && (1 < 1 << 2) && (16 >> 2 >> 1) == 2 && (1 << 2 << 1) == 8
int e2_pass = 102;
#else
int e2_fail = 0;
#endif

// 1.3: relational (<, >) binds tighter than equality (==, !=)
#if (3 > 2 == 1) && (2 < 3 != 0) && (5 <= 5 == 1) && (5 >= 6 == 0)
int e3_pass = 103;
#else
int e3_fail = 0;
#endif

// 1.4: equality (==) binds tighter than bitwise & (critical: 2 & 2 == 2 must be 2 & (2 == 2) = 0)
#if (2 & 2 == 2) == 0 && (3 & 2 == 2) == 1
int e4_pass = 104;
#else
int e4_fail = 0;
#endif

// 1.5: & binds tighter than ^, which binds tighter than |
#if (1 | 2 ^ 3 & 0) == 3
int e5_pass = 105;
#else
int e5_fail = 0;
#endif

// 1.6: && binds tighter than || (critical: 1 || 0 && 0 must be 1 || (0 && 0) = 1, not 0)
#if (1 || 0 && 0) == 1 && (0 && 0 || 1) == 1
int e6_pass = 106;
#else
int e6_fail = 0;
#endif

// 1.7: || binds tighter than ? : ; arithmetic in false branch; parenthesized ternary in arithmetic
#if (1 || 0 ? 10 : 20) == 10 && (0 ? 2 : 3 + 4) == 7 && (1 ? 2 : 3 + 4) == 2 && (10 + (1 ? 2 : 3)) == 12
int e7_pass = 107;
#else
int e7_fail = 0;
#endif

// 2. Unary edge cases: spaced double unary, unary + bitwise ~ + !, unary before ternary
#if - -5 == 5 && ~(-1) == 0 && !~(-1) == 1 && -!0 == -1 && (!0 ? 10 : 20) == 10 && (-1 ? 10 : 20) == 10
int e8_pass = 108;
#else
int e8_fail = 0;
#endif

// 3. defined edge cases: ZERO_VAL, EMPTY_FLAG, arithmetic on defined, !defined without parens
#if defined(ZERO_VAL) && !ZERO_VAL && defined(EMPTY_FLAG) && defined EMPTY_FLAG && (defined A + defined(B)) == 2 && !defined NO_SUCH_MACRO
int e9_pass = 109;
#else
int e9_fail = 0;
#endif

// 4. Chained macro, token-pasting ## in #if, and backslash multi-line #if
#if NESTED_EXPR == 30 && GLUE(1, 2) == 12 && \
    (A * 2 == B) && \
    (B - A == 10)
int e10_pass = 110;
#else
int e10_fail = 0;
#endif

// 5. Character escapes (single, hex, octal) and 64-bit integer shifts/suffixes
#if ('a' - 'A') == 32 && '\\' == 92 && '\'' == 39 && '\t' == 9 && '\x41' == 65 && '\101' == 65 && (1LL << 40) > 1000000000LL
int e11_pass = 111;
#else
int e11_fail = 0;
#endif

// 6. Nested conditionals inside SKIPPED #elif, ACTIVE #elif, and ACTIVE #else
#if 0
    #if 1
    int e12_fail1 = 0;
    #endif
#elif 0
    #if 1
    int e12_fail2 = 0;
    #else
    int e12_fail3 = 0;
    #endif
#elif 1
    #if 0
    int e12_fail4 = 0;
    #else
    int e12_a_pass = 112;
    #endif
#else
    #if 1
    int e12_fail5 = 0;
    #endif
#endif

#if 0
int e13_fail1 = 0;
#else
    #ifndef NO_SUCH_MACRO
    int e13_pass = 113;
    #else
    int e13_fail2 = 0;
    #endif
#endif

// 7. Empty #if true and empty #if false blocks
#if 1
#else
int e14_fail = 0;
#endif

#if 0
#endif

int end_ok = 777;
