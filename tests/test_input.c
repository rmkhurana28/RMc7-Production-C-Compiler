// =============================================================================
// End-to-End Working Examples for Preprocessor + Parser (10 Test Cases)
// =============================================================================

// 1. Header inclusion via #include
#include "tests/preprocessor/tc_common.h"

// 2. Object-like macros, #undef, and array declaration
#define TEMP_VAL 99
#undef TEMP_VAL
#define MAX_ITEMS 4
int global_counts[MAX_ITEMS] = {1, 2, 3, 4};

// 3. Conditional compilation (#ifdef / #if / #elif / #else / #endif)
#define ENABLE_BONUS 1
#if defined(ENABLE_BONUS) && (ENABLE_BONUS == 1)
static const int bonus_score = 50;
#elif defined(ENABLE_BONUS)
static const int bonus_score = 25;
#else
static const int bonus_score = 0;
#endif

// 4. Enum, Struct, Union, and Typedef declarations
enum Status {
    STATUS_OK = 0,
    STATUS_ERR = 1,
    STATUS_BUSY
};

struct Point {
    int x;
    int y;
};

union RegisterValue {
    int as_int;
    char as_byte;
};

typedef unsigned long u64;
typedef struct Point Point;

// 5. Forward declaration and function prototype with pointer & variadic args
struct Node;
int combine_values(int a, const int *ptr, ...);

// 6. Function-like macros with argument expansion & token pasting (##)
#define DOUBLE(v) ((v) * 2)
#define MAKE_VAR(prefix, num) prefix ## num

// 7. Stringification (#) & built-in __LINE__ macro inside function body
#define AS_TEXT(x) #x

int compute_sum(struct Point pt, int limit) {
    int MAKE_VAR(acc_, 0) = 0;
    const char *tag = AS_TEXT(point_calc);
    int line_mark = __LINE__;

    // 8. Control flow (for, if/else, while, switch/case/default) + expressions
    for (int i = 0; i < limit; i++) {
        if (i % 2 == 0) {
            acc_0 += DOUBLE(i);
        } else {
            acc_0 += pt.x + pt.y;
        }
    }

    while (acc_0 > 100) {
        acc_0 -= 10;
    }

    switch (limit) {
        case 1:
            acc_0 += 1;
            break;
        default:
            acc_0 += bonus_score;
            break;
    }

    return acc_0 + line_mark + (int)sizeof(u64);
}

// 9. Standalone helper function with do-while and ternary expression
int clamp_positive(int val) {
    do {
        val += 1;
    } while (val < 0);
    return (val > 10) ? 10 : val;
}

// 10. Program entry point tying pointer, cast, typedef, and function calls together
int main(void) {
    Point origin = {3, 4};
    enum Status state = STATUS_OK;
    int *ptr = &origin.x;
    int x_val = *ptr;
    int result = (x_val > 0) ? compute_sum(origin, MAX_ITEMS) : clamp_positive(x_val);
    return result + (int)state;
}

int e2e_marker = 1;
