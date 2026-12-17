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
FOSSIL_SUITE(c_swap_suite);

// Setup function for the test suite
FOSSIL_SETUP(c_swap_suite) {
    // Setup code here
}

// Teardown function for the test suite
FOSSIL_TEARDOWN(c_swap_suite) {
    // Teardown code here
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Cases
// * * * * * * * * * * * * * * * * * * * * * * * *
// The test cases below are provided as samples, inspired
// by the Meson build system's approach of using test cases
// as samples for library usage.
// * * * * * * * * * * * * * * * * * * * * * * * *

FOSSIL_TEST(c_test_swap_help) {
    FOSSIL_SUBCASE("help skips swap regardless of options") {
        ASSUME_ITS_EQUAL_I32(fossil_command_swap(1, 1, 1, 1, 1, 1,
                                                  "/tmp/fossil-swap", 1), 0);
    }
}

FOSSIL_TEST(c_test_swap_default_options) {
    FOSSIL_SUBCASE("default swap request") {
        ASSUME_ITS_EQUAL_I32(fossil_command_swap(1, 0, 0, 0, 0, 0,
                                                  NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_swap_replacement_options) {
    FOSSIL_SUBCASE("force replacement") {
        ASSUME_ITS_EQUAL_I32(fossil_command_swap(1, 0, 1, 0, 0, 0,
                                                  NULL, 0), 0);
    }
    FOSSIL_SUBCASE("interactive replacement") {
        ASSUME_ITS_EQUAL_I32(fossil_command_swap(1, 0, 0, 1, 0, 0,
                                                  NULL, 0), 0);
    }
    FOSSIL_SUBCASE("force and interactive replacement") {
        ASSUME_ITS_EQUAL_I32(fossil_command_swap(1, 0, 1, 1, 0, 0,
                                                  NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_swap_backup) {
    FOSSIL_SUBCASE("backup enabled") {
        ASSUME_ITS_EQUAL_I32(fossil_command_swap(1, 0, 0, 0, 1, 0,
                                                  NULL, 0), 0);
    }
    FOSSIL_SUBCASE("backup with force replacement") {
        ASSUME_ITS_EQUAL_I32(fossil_command_swap(1, 0, 1, 0, 1, 0,
                                                  NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_swap_atomic) {
    FOSSIL_SUBCASE("atomic exchange enabled") {
        ASSUME_ITS_EQUAL_I32(fossil_command_swap(1, 0, 0, 0, 0, 1,
                                                  NULL, 0), 0);
    }
    FOSSIL_SUBCASE("atomic exchange with backup") {
        ASSUME_ITS_EQUAL_I32(fossil_command_swap(1, 0, 0, 0, 1, 1,
                                                  NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_swap_temp_storage) {
    FOSSIL_SUBCASE("named temporary storage") {
        ASSUME_ITS_EQUAL_I32(fossil_command_swap(1, 0, 0, 0, 0, 0,
                                                  "/tmp/fossil-swap", 0), 0);
    }
    FOSSIL_SUBCASE("empty temporary storage") {
        ASSUME_ITS_EQUAL_I32(fossil_command_swap(1, 0, 0, 0, 0, 0,
                                                  "", 0), 0);
    }
    FOSSIL_SUBCASE("null temporary storage") {
        ASSUME_ITS_EQUAL_I32(fossil_command_swap(1, 0, 0, 0, 0, 0,
                                                  NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_swap_cross_device) {
    FOSSIL_SUBCASE("cross-device transfer enabled") {
        ASSUME_ITS_EQUAL_I32(fossil_command_swap(1, 0, 0, 0, 0, 0,
                                                  NULL, 0), 0);
    }
    FOSSIL_SUBCASE("cross-device transfer disabled") {
        ASSUME_ITS_EQUAL_I32(fossil_command_swap(1, 0, 0, 0, 0, 0,
                                                  NULL, 1), 0);
    }
}

FOSSIL_TEST(c_test_swap_combined_options) {
    FOSSIL_SUBCASE("all swap options enabled") {
        ASSUME_ITS_EQUAL_I32(fossil_command_swap(1, 0, 1, 1, 1, 1,
                                                  "/var/tmp/fossil-swap", 1), 0);
    }
    FOSSIL_SUBCASE("atomic backup with temp storage") {
        ASSUME_ITS_EQUAL_I32(fossil_command_swap(1, 0, 0, 0, 1, 1,
                                                  "/tmp", 0), 0);
    }
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Pool
// * * * * * * * * * * * * * * * * * * * * * * * *

FOSSIL_TEST_GROUP(c_swap_tests) {
    FOSSIL_ADD_TEST(c_swap_suite, c_test_swap_help);
    FOSSIL_ADD_TEST(c_swap_suite, c_test_swap_default_options);
    FOSSIL_ADD_TEST(c_swap_suite, c_test_swap_replacement_options);
    FOSSIL_ADD_TEST(c_swap_suite, c_test_swap_backup);
    FOSSIL_ADD_TEST(c_swap_suite, c_test_swap_atomic);
    FOSSIL_ADD_TEST(c_swap_suite, c_test_swap_temp_storage);
    FOSSIL_ADD_TEST(c_swap_suite, c_test_swap_cross_device);
    FOSSIL_ADD_TEST(c_swap_suite, c_test_swap_combined_options);

    FOSSIL_ADD_SUITE(c_swap_suite);
}
