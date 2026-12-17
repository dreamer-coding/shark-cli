/*
 * -----------------------------------------------------------------------------
 * Project: Fossil Logic
 *
 * This file is part of the Fossil Logic project, which aims to develop high-
 * performance, cross-platform applications and libraries. The code contained
 * herein is subject to the terms and conditions defined in the project license.
 *
 * Author: Michael Gene Brockus (Dreamer)
 *
 * Copyright (C) 2024 Fossil Logic. All rights reserved.
 * -----------------------------------------------------------------------------
 */
#include <fossil/maip/framework.h>

#include "fossil/code/commands.h"


// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Utilites
// * * * * * * * * * * * * * * * * * * * * * * * *
// Setup steps for things like test fixtures and
// mock objects are set here.
// * * * * * * * * * * * * * * * * * * * * * * * *

// Define the test suite and add test cases
FOSSIL_SUITE(c_rewrite_suite);

// Setup function for the test suite
FOSSIL_SETUP(c_rewrite_suite) {
    // Setup code here
}

// Teardown function for the test suite
FOSSIL_TEARDOWN(c_rewrite_suite) {
    // Teardown code here
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Cases
// * * * * * * * * * * * * * * * * * * * * * * * *
// The test cases below are provided as samples, inspired
// by the Meson build system's approach of using test cases
// as samples for library usage.
// * * * * * * * * * * * * * * * * * * * * * * * *

FOSSIL_TEST(c_test_rewrite_help) {
    FOSSIL_SUBCASE("help skips rewrite") {
        ASSUME_ITS_EQUAL_I32(fossil_command_rewrite(1, 1, 0, 0, 0, NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_rewrite_default_options) {
    FOSSIL_SUBCASE("rewrite with no optional options") {
        ASSUME_ITS_EQUAL_I32(fossil_command_rewrite(1, 0, 0, 0, 0, NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_rewrite_append) {
    FOSSIL_SUBCASE("append enabled") {
        ASSUME_ITS_EQUAL_I32(fossil_command_rewrite(1, 0, 1, 0, 0, NULL, 0), 0);
    }
    FOSSIL_SUBCASE("append disabled") {
        ASSUME_ITS_EQUAL_I32(fossil_command_rewrite(1, 0, 0, 0, 0, NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_rewrite_backup) {
    FOSSIL_SUBCASE("backup enabled") {
        ASSUME_ITS_EQUAL_I32(fossil_command_rewrite(1, 0, 0, 1, 0, NULL, 0), 0);
    }
    FOSSIL_SUBCASE("backup disabled") {
        ASSUME_ITS_EQUAL_I32(fossil_command_rewrite(1, 0, 0, 0, 0, NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_rewrite_force) {
    FOSSIL_SUBCASE("force enabled") {
        ASSUME_ITS_EQUAL_I32(fossil_command_rewrite(1, 0, 0, 0, 1, NULL, 0), 0);
    }
    FOSSIL_SUBCASE("force disabled") {
        ASSUME_ITS_EQUAL_I32(fossil_command_rewrite(1, 0, 0, 0, 0, NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_rewrite_encoding) {
    FOSSIL_SUBCASE("utf-8 encoding") {
        ASSUME_ITS_EQUAL_I32(fossil_command_rewrite(1, 0, 0, 0, 0, "utf-8", 0), 0);
    }
    FOSSIL_SUBCASE("encoding omitted") {
        ASSUME_ITS_EQUAL_I32(fossil_command_rewrite(1, 0, 0, 0, 0, NULL, 0), 0);
    }
    FOSSIL_SUBCASE("empty encoding") {
        ASSUME_ITS_EQUAL_I32(fossil_command_rewrite(1, 0, 0, 0, 0, "", 0), 0);
    }
}

FOSSIL_TEST(c_test_rewrite_permissions) {
    FOSSIL_SUBCASE("common file permissions") {
        ASSUME_ITS_EQUAL_I32(fossil_command_rewrite(1, 0, 0, 0, 0, NULL, 0644), 0);
    }
    FOSSIL_SUBCASE("permissions omitted") {
        ASSUME_ITS_EQUAL_I32(fossil_command_rewrite(1, 0, 0, 0, 0, NULL, 0), 0);
    }
    FOSSIL_SUBCASE("no permissions change") {
        ASSUME_ITS_EQUAL_I32(fossil_command_rewrite(1, 0, 0, 0, 0, NULL, -1), 0);
    }
}

FOSSIL_TEST(c_test_rewrite_combined_options) {
    FOSSIL_SUBCASE("append backup force and encoding") {
        ASSUME_ITS_EQUAL_I32(fossil_command_rewrite(1, 0, 1, 1, 1, "utf-8", 0600), 0);
    }
    FOSSIL_SUBCASE("help overrides rewrite options") {
        ASSUME_ITS_EQUAL_I32(fossil_command_rewrite(1, 1, 1, 1, 1, "utf-16", 0755), 0);
    }
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Pool
// * * * * * * * * * * * * * * * * * * * * * * * *

FOSSIL_TEST_GROUP(c_rewrite_tests) {
    FOSSIL_ADD_TEST(c_rewrite_suite, c_test_rewrite_help);
    FOSSIL_ADD_TEST(c_rewrite_suite, c_test_rewrite_default_options);
    FOSSIL_ADD_TEST(c_rewrite_suite, c_test_rewrite_append);
    FOSSIL_ADD_TEST(c_rewrite_suite, c_test_rewrite_backup);
    FOSSIL_ADD_TEST(c_rewrite_suite, c_test_rewrite_force);
    FOSSIL_ADD_TEST(c_rewrite_suite, c_test_rewrite_encoding);
    FOSSIL_ADD_TEST(c_rewrite_suite, c_test_rewrite_permissions);
    FOSSIL_ADD_TEST(c_rewrite_suite, c_test_rewrite_combined_options);

    FOSSIL_ADD_SUITE(c_rewrite_suite);
}
