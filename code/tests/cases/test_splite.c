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
FOSSIL_SUITE(c_splite_suite);

// Setup function for the test suite
FOSSIL_SETUP(c_splite_suite) {
    // Setup code here
}

// Teardown function for the test suite
FOSSIL_TEARDOWN(c_splite_suite) {
    // Teardown code here
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Cases
// * * * * * * * * * * * * * * * * * * * * * * * *
// The test cases below are provided as samples, inspired
// by the Meson build system's approach of using test cases
// as samples for library usage.
// * * * * * * * * * * * * * * * * * * * * * * * *

FOSSIL_TEST(c_test_splite_help) {
    FOSSIL_SUBCASE("help takes precedence over splitting options") {
        ASSUME_ITS_EQUAL_I32(fossil_command_splite(1, 1, "10", 2, "1KB",
                                                    "part", 1), 0);
    }
}

FOSSIL_TEST(c_test_splite_default_options) {
    FOSSIL_SUBCASE("no splitting options") {
        ASSUME_ITS_EQUAL_I32(fossil_command_splite(1, 0, NULL, 0, NULL,
                                                    NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_splite_lines) {
    FOSSIL_SUBCASE("split by a line count") {
        ASSUME_ITS_EQUAL_I32(fossil_command_splite(1, 0, "10", 0, NULL,
                                                    NULL, 0), 0);
    }
    FOSSIL_SUBCASE("line splitting with an output prefix") {
        ASSUME_ITS_EQUAL_I32(fossil_command_splite(1, 0, "25", 0, NULL,
                                                    "chunk", 0), 0);
    }
}

FOSSIL_TEST(c_test_splite_number) {
    FOSSIL_SUBCASE("split into a requested number of pieces") {
        ASSUME_ITS_EQUAL_I32(fossil_command_splite(1, 0, NULL, 4, NULL,
                                                    NULL, 0), 0);
    }
    FOSSIL_SUBCASE("number-based splitting with a prefix") {
        ASSUME_ITS_EQUAL_I32(fossil_command_splite(1, 0, NULL, 3, NULL,
                                                    "section", 0), 0);
    }
}

FOSSIL_TEST(c_test_splite_bytes) {
    FOSSIL_SUBCASE("split by a byte size") {
        ASSUME_ITS_EQUAL_I32(fossil_command_splite(1, 0, NULL, 0, "1024",
                                                    NULL, 0), 0);
    }
    FOSSIL_SUBCASE("byte splitting with an output prefix") {
        ASSUME_ITS_EQUAL_I32(fossil_command_splite(1, 0, NULL, 0, "4K",
                                                    "piece", 0), 0);
    }
}

FOSSIL_TEST(c_test_splite_recursive) {
    FOSSIL_SUBCASE("recursive splitting with line count") {
        ASSUME_ITS_EQUAL_I32(fossil_command_splite(1, 0, "20", 0, NULL,
                                                    NULL, 1), 0);
    }
    FOSSIL_SUBCASE("recursive splitting with byte size and prefix") {
        ASSUME_ITS_EQUAL_I32(fossil_command_splite(1, 0, NULL, 0, "2K",
                                                    "nested", 1), 0);
    }
}

FOSSIL_TEST(c_test_splite_combined_options) {
    FOSSIL_SUBCASE("line, number, byte, prefix, and recursive options") {
        ASSUME_ITS_EQUAL_I32(fossil_command_splite(1, 0, "12", 3, "1K",
                                                    "combined", 1), 0);
    }
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Pool
// * * * * * * * * * * * * * * * * * * * * * * * *

FOSSIL_TEST_GROUP(c_splite_tests) {
    FOSSIL_ADD_TEST(c_splite_suite, c_test_splite_help);
    FOSSIL_ADD_TEST(c_splite_suite, c_test_splite_default_options);
    FOSSIL_ADD_TEST(c_splite_suite, c_test_splite_lines);
    FOSSIL_ADD_TEST(c_splite_suite, c_test_splite_number);
    FOSSIL_ADD_TEST(c_splite_suite, c_test_splite_bytes);
    FOSSIL_ADD_TEST(c_splite_suite, c_test_splite_recursive);
    FOSSIL_ADD_TEST(c_splite_suite, c_test_splite_combined_options);

    FOSSIL_ADD_SUITE(c_splite_suite);
}
