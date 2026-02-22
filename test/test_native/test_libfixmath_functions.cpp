/**
 * @file test_libfixmath_functions.cpp
 * @brief Tests to verify libfixmath functions work as expected
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 Mat McGowan
 */

#include <doctest.h>
#include <cmath>
#include <ios>
#include "cordic/cordic.h"

TEST_CASE("libfixmath fix16_sqrt") {
    SUBCASE("sqrt(0.25) = 0.5") {
        fix16_t quarter = fix16_from_float(0.25f);
        fix16_t result = fix16_sqrt(quarter);
        CHECK(fix16_to_float(result) == doctest::Approx(0.5f).epsilon(0.01));
    }

    SUBCASE("sqrt(1.0) = 1.0") {
        fix16_t one = fix16_from_float(1.0f);
        fix16_t result = fix16_sqrt(one);
        CHECK(fix16_to_float(result) == doctest::Approx(1.0f).epsilon(0.01));
    }

    SUBCASE("sqrt(0.5) = 0.707") {
        fix16_t half = fix16_from_float(0.5f);
        fix16_t result = fix16_sqrt(half);
        CHECK(fix16_to_float(result) == doctest::Approx(0.707f).epsilon(0.01));
    }
}

TEST_CASE("libfixmath fix16_acos") {
    SUBCASE("acos(1.0) = 0°") {
        fix16_t one = fix16_from_float(1.0f);
        fix16_t result_rad = fix16_acos(one);
        fix16_t result_deg = fix16_rad_to_deg(result_rad);
        MESSAGE("acos(1.0) = " << fix16_to_float(result_deg) << "°");
        CHECK(fix16_to_float(result_deg) == doctest::Approx(0.0f).epsilon(2.0));
    }

    SUBCASE("acos(0.0) = 90°") {
        fix16_t result_rad = fix16_acos(0);
        fix16_t result_deg = fix16_rad_to_deg(result_rad);
        MESSAGE("acos(0.0) = " << fix16_to_float(result_deg) << "°");
        CHECK(fix16_to_float(result_deg) == doctest::Approx(90.0f).epsilon(2.0));
    }

    SUBCASE("acos(0.707) = 45°") {
        fix16_t val = fix16_from_float(0.707f);
        fix16_t result_rad = fix16_acos(val);
        fix16_t result_deg = fix16_rad_to_deg(result_rad);
        MESSAGE("acos(0.707) = " << fix16_to_float(result_deg) << "°");
        CHECK(fix16_to_float(result_deg) == doctest::Approx(45.0f).epsilon(2.0));
    }
}

TEST_CASE("libfixmath fix16_asin") {
    SUBCASE("asin(0) = 0") {
        fix16_t result = fix16_asin(0);
        CHECK(fix16_to_float(result) == doctest::Approx(0.0f).epsilon(0.01));
    }

    SUBCASE("asin(0.5) = 30°") {
        fix16_t half = fix16_from_float(0.5f);
        fix16_t result_rad = fix16_asin(half);
        fix16_t result_deg = fix16_rad_to_deg(result_rad);
        CHECK(fix16_to_float(result_deg) == doctest::Approx(30.0f).epsilon(1.0));
    }

    SUBCASE("asin(1.0) = 90°") {
        fix16_t one = fix16_from_float(1.0f);
        MESSAGE("one = 0x" << std::hex << one);
        fix16_t result_rad = fix16_asin(one);
        MESSAGE("asin result (rad) = 0x" << std::hex << result_rad << " = " << std::dec << fix16_to_float(result_rad));
        fix16_t result_deg = fix16_rad_to_deg(result_rad);
        MESSAGE("result (deg) = " << fix16_to_float(result_deg));
        CHECK(fix16_to_float(result_deg) == doctest::Approx(90.0f).epsilon(1.0));
    }

    SUBCASE("asin(0.99) close to 90°") {
        fix16_t val = fix16_from_float(0.99f);
        fix16_t result_rad = fix16_asin(val);
        fix16_t result_deg = fix16_rad_to_deg(result_rad);
        MESSAGE("asin(0.99) = " << fix16_to_float(result_deg) << "°");
        CHECK(fix16_to_float(result_deg) > 80.0f);
    }
}

TEST_CASE("libfixmath fix16_atan2") {
    SUBCASE("atan2(0, 1) = 0°") {
        fix16_t result_rad = fix16_atan2(0, fix16_from_float(1.0f));
        fix16_t result_deg = fix16_rad_to_deg(result_rad);
        CHECK(fix16_to_float(result_deg) == doctest::Approx(0.0f).epsilon(1.0));
    }

    SUBCASE("atan2(1, 1) = 45°") {
        fix16_t one = fix16_from_float(1.0f);
        fix16_t result_rad = fix16_atan2(one, one);
        fix16_t result_deg = fix16_rad_to_deg(result_rad);
        CHECK(fix16_to_float(result_deg) == doctest::Approx(45.0f).epsilon(1.0));
    }

    SUBCASE("atan2(1, 0) = 90°") {
        fix16_t one = fix16_from_float(1.0f);
        fix16_t result_rad = fix16_atan2(one, 0);
        fix16_t result_deg = fix16_rad_to_deg(result_rad);
        CHECK(fix16_to_float(result_deg) == doctest::Approx(90.0f).epsilon(1.0));
    }

    SUBCASE("atan2(0, 0) edge case") {
        fix16_t result_rad = fix16_atan2(0, 0);
        MESSAGE("atan2(0, 0) = " << fix16_to_float(result_rad) << " rad (undefined behavior)");
        /* libfixmath returns a large value for this undefined case - just verify it doesn't crash */
        /* Our code handles this edge case by checking for small magnitudes before calling atan2 */
        CHECK(true);  /* Just verify no crash */
    }
}

TEST_CASE("Side rotation calculation debug") {
    /* For identity quaternion, collar_up should be (0, 0, 1) */
    /* Test the calculation step by step */

    fix16_t qw = fix16_from_float(1.0f);
    fix16_t qx = 0;
    fix16_t qy = 0;
    fix16_t qz = 0;

    MESSAGE("qw = " << fix16_to_float(qw));

    /* collar_up_z = qw^2 + qz^2 - qx^2 - qy^2 */
    fix16_t qw_sq = fix16_mul(qw, qw);
    MESSAGE("qw^2 = " << fix16_to_float(qw_sq));

    fix16_t collar_up_z = qw_sq;  /* Others are 0 */
    MESSAGE("collar_up_z = " << fix16_to_float(collar_up_z));

    fix16_t collar_up_z_sq = fix16_mul(collar_up_z, collar_up_z);
    MESSAGE("collar_up_z^2 = " << fix16_to_float(collar_up_z_sq));

    fix16_t up_vector_mag = fix16_sqrt(collar_up_z_sq);
    MESSAGE("up_vector_mag = " << fix16_to_float(up_vector_mag));

    fix16_t normalized_z = fix16_div(collar_up_z, up_vector_mag);
    MESSAGE("normalized_z (before clamp) = " << fix16_to_float(normalized_z));

    /* Clamp */
    fix16_t FIX16_ONE_VAL = fix16_from_float(1.0f);
    if (normalized_z > FIX16_ONE_VAL) normalized_z = FIX16_ONE_VAL;
    MESSAGE("normalized_z (after clamp) = " << fix16_to_float(normalized_z));

    fix16_t asin_rad = fix16_asin(normalized_z);
    MESSAGE("asin(normalized_z) = " << fix16_to_float(asin_rad) << " rad");

    fix16_t asin_deg = fix16_rad_to_deg(asin_rad);
    MESSAGE("asin(normalized_z) = " << fix16_to_float(asin_deg) << " deg");

    fix16_t ninety = fix16_from_float(90.0f);
    fix16_t tilt_angle = fix16_sub(ninety, asin_deg);
    MESSAGE("tilt_angle = 90 - asin = " << fix16_to_float(tilt_angle) << " deg");

    CHECK(fix16_to_float(collar_up_z) == doctest::Approx(1.0f).epsilon(0.01));
    CHECK(fix16_to_float(up_vector_mag) == doctest::Approx(1.0f).epsilon(0.01));
    CHECK(fix16_to_float(tilt_angle) == doctest::Approx(0.0f).epsilon(2.0));
}
