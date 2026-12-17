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
FOSSIL_SUITE(c_remove_suite);

// Setup function for the test suite
FOSSIL_SETUP(c_remove_suite) {
    // Setup code here
}

// Teardown function for the test suite
FOSSIL_TEARDOWN(c_remove_suite) {
    // Teardown code here
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Cases
// * * * * * * * * * * * * * * * * * * * * * * * *
// The test cases below are provided as samples, inspired
// by the Meson build system's approach of using test cases
// as samples for library usage.
// * * * * * * * * * * * * * * * * * * * * * * * *

FOSSIL_TEST(c_test_remove_help) {
    FOSSIL_SUBCASE("help skips removal") {
        ASSUME_ITS_EQUAL_I32(fossil_command_remove(1, 1, 1, 1,
                                                    1, 1, 1, NULL, 1), 0);
    }
}

FOSSIL_TEST(c_test_remove_default_options) {
    FOSSIL_SUBCASE("default remove options") {
        ASSUME_ITS_EQUAL_I32(fossil_command_remove(1, 0, 0, 0,
                                                    0, 0, 0, NULL, 0), 0);
    }
    FOSSIL_SUBCASE("recursive removal") {
        ASSUME_ITS_EQUAL_I32(fossil_command_remove(1, 0, 1, 0,
                                                    0, 0, 0, NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_remove_confirmation_modes) {
    FOSSIL_SUBCASE("forced removal") {
        ASSUME_ITS_EQUAL_I32(fossil_command_remove(1, 0, 0, 1,
                                                    0, 0, 0, NULL, 0), 0);
    }
    FOSSIL_SUBCASE("interactive removal") {
        ASSUME_ITS_EQUAL_I32(fossil_command_remove(1, 0, 0, 0,
                                                    1, 0, 0, NULL, 0), 0);
    }
    FOSSIL_SUBCASE("force and interactive together") {
        ASSUME_ITS_EQUAL_I32(fossil_command_remove(1, 0, 1, 1,
                                                    1, 0, 0, NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_remove_destination_modes) {
    FOSSIL_SUBCASE("move target to trash") {
        ASSUME_ITS_EQUAL_I32(fossil_command_remove(1, 0, 0, 1,
                                                    0, 1, 0, NULL, 0), 0);
    }
    FOSSIL_SUBCASE("permanently wipe target") {
        ASSUME_ITS_EQUAL_I32(fossil_command_remove(1, 0, 0, 1,
                                                    0, 0, 1, NULL, 0), 0);
    }
    FOSSIL_SUBCASE("trash and wipe flags together") {
        ASSUME_ITS_EQUAL_I32(fossil_command_remove(1, 0, 1, 1,
                                                    0, 1, 1, NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_remove_size_filter) {
    FOSSIL_SUBCASE("remove targets larger than one kilobyte") {
        ASSUME_ITS_EQUAL_I32(fossil_command_remove(1, 0, 0, 1,
                                                    0, 0, 0, "1K", 0), 0);
    }
    FOSSIL_SUBCASE("remove targets larger than one megabyte") {
        ASSUME_ITS_EQUAL_I32(fossil_command_remove(1, 0, 1, 0,
                                                    1, 0, 0, "1M", 0), 0);
    }
    FOSSIL_SUBCASE("empty size filter") {
        ASSUME_ITS_EQUAL_I32(fossil_command_remove(1, 0, 0, 0,
                                                    0, 0, 0, "", 0), 0);
    }
}

FOSSIL_TEST(c_test_remove_empty_targets) {
    FOSSIL_SUBCASE("remove empty targets") {
        ASSUME_ITS_EQUAL_I32(fossil_command_remove(1, 0, 1, 1,
                                                    0, 0, 0, NULL, 1), 0);
    }
    FOSSIL_SUBCASE("empty target filter disabled") {
        ASSUME_ITS_EQUAL_I32(fossil_command_remove(1, 0, 0, 0,
                                                    0, 0, 0, NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_remove_combined_options) {
    FOSSIL_SUBCASE("recursive forced trash with size and empty filters") {
        ASSUME_ITS_EQUAL_I32(fossil_command_remove(1, 0, 1, 1,
                                                    0, 1, 0, ">=10K", 1), 0);
    }
    FOSSIL_SUBCASE("recursive interactive wipe with size filter") {
        ASSUME_ITS_EQUAL_I32(fossil_command_remove(1, 0, 1, 0,
                                                    1, 0, 1, "<1G", 0), 0);
    }
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Pool
// * * * * * * * * * * * * * * * * * * * * * * * *

FOSSIL_TEST_GROUP(c_remove_tests) {
    FOSSIL_ADD_TEST(c_remove_suite, c_test_remove_help);
    FOSSIL_ADD_TEST(c_remove_suite, c_test_remove_default_options);
    FOSSIL_ADD_TEST(c_remove_suite, c_test_remove_confirmation_modes);
    FOSSIL_ADD_TEST(c_remove_suite, c_test_remove_destination_modes);
    FOSSIL_ADD_TEST(c_remove_suite, c_test_remove_size_filter);
    FOSSIL_ADD_TEST(c_remove_suite, c_test_remove_empty_targets);
    FOSSIL_ADD_TEST(c_remove_suite, c_test_remove_combined_options);

    FOSSIL_ADD_SUITE(c_remove_suite);
}
