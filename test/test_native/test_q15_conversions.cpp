/**
 * @file test_q15_conversions.cpp
 * @brief Tests for Q15 type and conversions
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 Mat McGowan
 */

#include <doctest.h>
#include <cmath>
#include <cstdint>
#include "cordic/cordic.h"

TEST_CASE("Q15 constants") {
    CHECK(Q15_ONE == 0x7FFF);
    CHECK(Q15_MINUS_ONE == (int16_t)0x8000);
    CHECK(Q15_HALF == 0x4000);
    CHECK(Q15_ZERO == 0);
}

TEST_CASE("Q15 to float conversion") {
    CHECK(q15_to_float(Q15_ONE) == doctest::Approx(0.999969f).epsilon(0.0001));
    CHECK(q15_to_float(Q15_MINUS_ONE) == doctest::Approx(-1.0f).epsilon(0.0001));
    CHECK(q15_to_float(Q15_HALF) == doctest::Approx(0.5f).epsilon(0.0001));
    CHECK(q15_to_float(Q15_ZERO) == doctest::Approx(0.0f).epsilon(0.0001));
}

TEST_CASE("float to Q15 conversion") {
    CHECK(float_to_q15(0.5f) == Q15_HALF);
    CHECK(float_to_q15(0.0f) == Q15_ZERO);
    CHECK(float_to_q15(-1.0f) == Q15_MINUS_ONE);

    SUBCASE("saturation at +1.0") {
        CHECK(float_to_q15(1.0f) == Q15_ONE);
        CHECK(float_to_q15(1.5f) == Q15_ONE);
    }

    SUBCASE("saturation at -1.0") {
        CHECK(float_to_q15(-1.5f) == Q15_MINUS_ONE);
    }
}

TEST_CASE("Q15 to fix16 conversion") {
    SUBCASE("basic values") {
        fix16_t half_fix16 = q15_to_fix16(Q15_HALF);
        CHECK(fix16_to_float(half_fix16) == doctest::Approx(0.5f).epsilon(0.0001));

        fix16_t zero_fix16 = q15_to_fix16(Q15_ZERO);
        CHECK(fix16_to_float(zero_fix16) == doctest::Approx(0.0f).epsilon(0.0001));
    }

    SUBCASE("negative values") {
        q15_t neg_half = float_to_q15(-0.5f);
        fix16_t neg_half_fix16 = q15_to_fix16(neg_half);
        CHECK(fix16_to_float(neg_half_fix16) == doctest::Approx(-0.5f).epsilon(0.0001));
    }

    SUBCASE("round-trip Q15 -> fix16 -> Q15") {
        q15_t original = float_to_q15(0.707f);
        fix16_t intermediate = q15_to_fix16(original);
        q15_t result = fix16_to_q15(intermediate);
        CHECK(result == original);
    }
}

TEST_CASE("fix16 to Q15 saturation") {
    SUBCASE("values within range pass through") {
        fix16_t half = fix16_from_float(0.5f);
        CHECK(fix16_to_q15(half) == float_to_q15(0.5f));
    }

    SUBCASE("values > 1.0 saturate to Q15_ONE") {
        fix16_t two = fix16_from_float(2.0f);
        CHECK(fix16_to_q15(two) == Q15_ONE);
    }

    SUBCASE("values < -1.0 saturate to Q15_MINUS_ONE") {
        fix16_t neg_two = fix16_from_float(-2.0f);
        CHECK(fix16_to_q15(neg_two) == Q15_MINUS_ONE);
    }
}

TEST_CASE("Q15 multiplication") {
    SUBCASE("basic multiplication") {
        q15_t half = Q15_HALF;
        q15_t result = q15_mul(half, half);
        // 0.5 * 0.5 = 0.25
        CHECK(q15_to_float(result) == doctest::Approx(0.25f).epsilon(0.001));
    }

    SUBCASE("multiplication with negative") {
        q15_t half = Q15_HALF;
        q15_t neg_half = float_to_q15(-0.5f);
        q15_t result = q15_mul(half, neg_half);
        CHECK(q15_to_float(result) == doctest::Approx(-0.25f).epsilon(0.001));
    }

    SUBCASE("saturation on overflow") {
        // Q15_ONE * Q15_ONE would overflow without saturation
        q15_t result = q15_mul(Q15_ONE, Q15_ONE);
        // Result should be saturated, not wrapped
        CHECK(result > 0);
    }
}

TEST_CASE("Q15 addition with saturation") {
    SUBCASE("normal addition") {
        q15_t a = float_to_q15(0.25f);
        q15_t b = float_to_q15(0.25f);
        q15_t result = q15_add_sat(a, b);
        CHECK(q15_to_float(result) == doctest::Approx(0.5f).epsilon(0.001));
    }

    SUBCASE("positive saturation") {
        q15_t a = Q15_ONE;
        q15_t b = Q15_HALF;
        q15_t result = q15_add_sat(a, b);
        CHECK(result == Q15_ONE);
    }

    SUBCASE("negative saturation") {
        q15_t a = Q15_MINUS_ONE;
        q15_t b = float_to_q15(-0.5f);
        q15_t result = q15_add_sat(a, b);
        CHECK(result == Q15_MINUS_ONE);
    }
}

TEST_CASE("Q15 absolute value") {
    CHECK(q15_abs(Q15_HALF) == Q15_HALF);
    CHECK(q15_abs(float_to_q15(-0.5f)) == Q15_HALF);
    CHECK(q15_abs(Q15_ZERO) == Q15_ZERO);
    // Edge case: abs(-1.0) should be clamped to ~1.0
    CHECK(q15_abs(Q15_MINUS_ONE) == Q15_ONE);
}

TEST_CASE("libfixmath integration") {
    SUBCASE("fix16_atan2 basic test") {
        // atan2(1, 1) should be 45 degrees = pi/4 radians
        fix16_t y = fix16_from_float(1.0f);
        fix16_t x = fix16_from_float(1.0f);
        fix16_t result_rad = fix16_atan2(y, x);
        fix16_t result_deg = fix16_rad_to_deg(result_rad);
        CHECK(fix16_to_float(result_deg) == doctest::Approx(45.0f).epsilon(0.5));
    }

    SUBCASE("fix16_sqrt basic test") {
        fix16_t half = fix16_from_float(0.5f);
        fix16_t result = fix16_sqrt(half);
        CHECK(fix16_to_float(result) == doctest::Approx(0.707f).epsilon(0.01));
    }

    SUBCASE("fix16_sin/cos basic test") {
        // sin(30°) = 0.5, cos(30°) = 0.866
        fix16_t angle_deg = fix16_from_float(30.0f);
        fix16_t angle_rad = fix16_deg_to_rad(angle_deg);

        fix16_t sin_result = fix16_sin(angle_rad);
        fix16_t cos_result = fix16_cos(angle_rad);

        CHECK(fix16_to_float(sin_result) == doctest::Approx(0.5f).epsilon(0.05));
        CHECK(fix16_to_float(cos_result) == doctest::Approx(0.866f).epsilon(0.05));
    }
}
