#define MAX 100
#define INNER_DEF 1
#define FN_MACRO(x) ((x) + 1)

// Test 1: #ifdef true with #else
#ifdef MAX
int t1_pass = 1;
#else
int t1_fail = 0;
#endif

// Test 2: #ifdef false with #else
#ifdef UNDEF_MACRO
int t2_fail = 0;
#else
int t2_pass = 2;
#endif

// Test 3: #ifdef false without #else
#ifdef UNDEF_MACRO
int t3_fail = 0;
#endif

// Test 4: #ifndef true (undefined) with #else
#ifndef UNDEF_MACRO
int t4_pass = 4;
#else
int t4_fail = 0;
#endif

// Test 5: #ifndef false (defined) with #else
#ifndef MAX
int t5_fail = 0;
#else
int t5_pass = 5;
#endif

// Test 6: #ifdef false -> #elif (hardcoded true) -> #else
#ifdef UNDEF_MACRO
int t6_fail1 = 0;
#elif 1
int t6_pass = 6;
#else
int t6_fail2 = 0;
#endif

// Test 7: #if (hardcoded true) -> #elif -> #else
#if 1
int t7_pass = 7;
#elif 1
int t7_fail1 = 0;
#else
int t7_fail2 = 0;
#endif

// Test 8: Nested conditionals inside ACTIVE branch
#ifdef MAX
    #ifdef INNER_DEF
    int t8_a_pass = 81;
    #else
    int t8_a_fail = 0;
    #endif

    #ifndef UNDEF_MACRO
    int t8_b_pass = 82;
    #endif
#else
    #ifdef MAX
    int t8_outer_fail = 0;
    #endif
#endif

// Test 9: Nested conditionals inside SKIPPED branch
#ifdef UNDEF_MACRO
    #ifdef MAX
    int t9_fail1 = 0;
    #else
    int t9_fail2 = 0;
    #endif
    int t9_fail3 = 0;
#else
int t9_pass = 9;
#endif

// Test 10: #define -> #ifdef -> #undef -> #ifdef
#define DYN_FLAG 1
#ifdef DYN_FLAG
int t10_a_pass = 10;
#endif
#undef DYN_FLAG
#ifdef DYN_FLAG
int t10_b_fail = 0;
#else
int t10_b_pass = 11;
#endif

// Test 11: Function-like macro in #ifdef + 2-level nesting in skipped branch
#ifdef FN_MACRO
    #ifdef UNDEF_MACRO
        #ifdef MAX
        int t11_fail = 0;
        #endif
    #else
    int t11_pass = 12;
    #endif
#endif

int final_marker = 999;
