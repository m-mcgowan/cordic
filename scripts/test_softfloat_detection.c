/**
 * Test file to verify soft-float detection works.
 * This file deliberately uses floating-point operations.
 *
 * Run with: python3 scripts/check_riscv_no_softfloat.py --test-detection
 */

#include <stdint.h>

/* This function uses floating-point - should trigger soft-float symbols */
float deliberately_use_float(int32_t x) {
    float f = (float)x;      /* __floatsisf */
    f = f * 2.5f;            /* __mulsf3 */
    f = f + 1.0f;            /* __addsf3 */
    return f / 3.0f;         /* __divsf3 */
}

/* This function converts back to int - more soft-float */
int32_t float_to_int(float f) {
    return (int32_t)f;       /* __fixsfsi */
}
