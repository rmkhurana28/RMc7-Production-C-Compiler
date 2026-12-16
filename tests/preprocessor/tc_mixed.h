#include "tests/preprocessor/tc_empty.h"
// Disabled after missing-#include was promoted to fatal error:
// #include <non_existent_sys_123.h>
// #include "non_existent_loc_123.h"
int after_missing = 42;
