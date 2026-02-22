/**
 * @file cordic.h
 * @brief Fixed-point math library for orientation classification
 *
 * Wraps libfixmath (Q16.16) and provides:
 * - Q15 type and conversion utilities for BHI385 quaternion compatibility
 * - All libfixmath functions (fix16_atan2, fix16_sqrt, fix16_sin, etc.)
 *
 * MIT License
 */

#ifndef CORDIC_H
#define CORDIC_H

#include <stdint.h>
#include <libfixmath/fix16.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Q15 Format
 * ----------
 * 16-bit signed: 1 sign bit + 15 fractional bits
 * Range: -1.0 to +0.999969 (~1.0)
 * Resolution: 1/32768 ≈ 0.0000305
 *
 * Used for: BHI385 quaternion components (w, x, y, z)
 */
typedef int16_t q15_t;

/* Q15 constants */
#define Q15_ONE        ((q15_t)0x7FFF)    /* ~1.0 (0.999969) */
#define Q15_MINUS_ONE  ((q15_t)0x8000)    /* -1.0 */
#define Q15_HALF       ((q15_t)0x4000)    /* 0.5 */
#define Q15_ZERO       ((q15_t)0)         /* 0.0 */

/*
 * Q15 <-> fix16 (Q16.16) Conversions
 *
 * Q15:    value = raw_int16 / 32768  (2^15)
 * Q16.16: value = raw_int32 / 65536  (2^16)
 *
 * To convert Q15 to Q16.16: multiply raw by 2 (shift left 1)
 * To convert Q16.16 to Q15: divide raw by 2 (shift right 1)
 */

/**
 * Convert Q15 to fix16 (Q16.16)
 * @param q15 Input in Q15 format [-1.0, ~+1.0]
 * @return Equivalent value in fix16 format
 */
static inline fix16_t q15_to_fix16(q15_t q15) {
    return ((fix16_t)q15) << 1;
}

/**
 * Convert fix16 (Q16.16) to Q15
 * @param f Input in fix16 format (should be in range [-1.0, +1.0])
 * @return Equivalent value in Q15 format (saturated if out of range)
 */
static inline q15_t fix16_to_q15(fix16_t f) {
    /* Saturate to Q15 range before conversion */
    if (f > 0x0000FFFE) return Q15_ONE;       /* > ~1.0 */
    if (f < (fix16_t)0xFFFF0000) return Q15_MINUS_ONE;  /* < -1.0 */
    return (q15_t)(f >> 1);
}

/**
 * Convert Q15 to float (for testing/debugging only)
 * @param q15 Input in Q15 format
 * @return Equivalent floating-point value
 */
static inline float q15_to_float(q15_t q15) {
    return (float)q15 / 32768.0f;
}

/**
 * Convert float to Q15 (for testing/debugging only)
 * @param f Input floating-point value (should be in range [-1.0, +1.0])
 * @return Equivalent value in Q15 format (saturated if out of range)
 */
static inline q15_t float_to_q15(float f) {
    if (f >= 1.0f) return Q15_ONE;
    if (f <= -1.0f) return Q15_MINUS_ONE;
    return (q15_t)(f * 32768.0f);
}

/*
 * Q15 Basic Operations
 * These operate directly on Q15 values without widening to fix16.
 * Useful for simple operations where Q15 precision is sufficient.
 */

/**
 * Multiply two Q15 values
 * @return Product in Q15 format (result saturated to [-1, ~1])
 */
static inline q15_t q15_mul(q15_t a, q15_t b) {
    int32_t result = ((int32_t)a * b) >> 15;
    /* Saturate */
    if (result > 0x7FFF) return Q15_ONE;
    if (result < -0x8000) return Q15_MINUS_ONE;
    return (q15_t)result;
}

/**
 * Add two Q15 values with saturation
 */
static inline q15_t q15_add_sat(q15_t a, q15_t b) {
    int32_t result = (int32_t)a + b;
    if (result > 0x7FFF) return Q15_ONE;
    if (result < -0x8000) return Q15_MINUS_ONE;
    return (q15_t)result;
}

/**
 * Absolute value of Q15
 */
static inline q15_t q15_abs(q15_t x) {
    if (x == Q15_MINUS_ONE) return Q15_ONE;  /* Handle -1.0 edge case */
    return x < 0 ? -x : x;
}

/*
 * Angle Constants in fix16 (Q16.16 degrees)
 * For use with orientation thresholds
 */
#define FIX16_DEG_180  fix16_from_int(180)
#define FIX16_DEG_90   fix16_from_int(90)
#define FIX16_DEG_45   fix16_from_int(45)
#define FIX16_DEG_30   fix16_from_int(30)

/*
 * Convenience macro for radians to degrees conversion
 * fix16_rad_to_deg is provided by libfixmath
 */

#ifdef __cplusplus
}
#endif

#endif /* CORDIC_H */
