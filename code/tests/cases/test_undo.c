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
FOSSIL_SUITE(c_undo_suite);

// Setup function for the test suite
FOSSIL_SETUP(c_undo_suite) {
    // Setup code here
}

// Teardown function for the test suite
FOSSIL_TEARDOWN(c_undo_suite) {
    // Teardown code here
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Cases
// * * * * * * * * * * * * * * * * * * * * * * * *
// The test cases below are provided as samples, inspired
// by the Meson build system's approach of using test cases
// as samples for library usage.
// * * * * * * * * * * * * * * * * * * * * * * * *

FOSSIL_TEST(c_test_undo_help) {
    FOSSIL_SUBCASE("help shows usage regardless of other options") {
        ASSUME_ITS_EQUAL_I32(fossil_command_undo(1, 1, 1, "test.txt", 1, 1), 0);
    }
}

FOSSIL_TEST(c_test_undo_last) {
    FOSSIL_SUBCASE("last reverts the latest operation") {
        ASSUME_ITS_EQUAL_I32(fossil_command_undo(1, 0, 1, NULL, 0, 0), 0);
    }
    FOSSIL_SUBCASE("default undo invocation") {
        ASSUME_ITS_EQUAL_I32(fossil_command_undo(1, 0, 0, NULL, 0, 0), 0);
    }
}

FOSSIL_TEST(c_test_undo_file) {
    FOSSIL_SUBCASE("select a specific file") {
        ASSUME_ITS_EQUAL_I32(fossil_command_undo(1, 0, 0, "test.txt", 0, 0), 0);
    }
    FOSSIL_SUBCASE("null file selects no specific file") {
        ASSUME_ITS_EQUAL_I32(fossil_command_undo(1, 0, 0, NULL, 0, 0), 0);
    }
}

FOSSIL_TEST(c_test_undo_interactive) {
    FOSSIL_SUBCASE("interactive mode asks before reverting") {
        ASSUME_ITS_EQUAL_I32(fossil_command_undo(1, 0, 0, NULL, 1, 0), 0);
    }
    FOSSIL_SUBCASE("non-interactive mode does not prompt") {
        ASSUME_ITS_EQUAL_I32(fossil_command_undo(1, 0, 0, NULL, 0, 0), 0);
    }
}

FOSSIL_TEST(c_test_undo_list) {
    FOSSIL_SUBCASE("list available undo operations") {
        ASSUME_ITS_EQUAL_I32(fossil_command_undo(1, 0, 0, NULL, 0, 1), 0);
    }
}

FOSSIL_TEST(c_test_undo_combined_options) {
    FOSSIL_SUBCASE("last operation with interactive confirmation") {
        ASSUME_ITS_EQUAL_I32(fossil_command_undo(1, 0, 1, NULL, 1, 0), 0);
    }
    FOSSIL_SUBCASE("file selection with operation listing") {
        ASSUME_ITS_EQUAL_I32(fossil_command_undo(1, 0, 0, "test.txt", 0, 1), 0);
    }
    FOSSIL_SUBCASE("all options are accepted together") {
        ASSUME_ITS_EQUAL_I32(fossil_command_undo(1, 0, 1, "test.txt", 1, 1), 0);
    }
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Pool
// * * * * * * * * * * * * * * * * * * * * * * * *

FOSSIL_TEST_GROUP(c_undo_tests) {
    FOSSIL_ADD_TEST(c_undo_suite, c_test_undo_help);
    FOSSIL_ADD_TEST(c_undo_suite, c_test_undo_last);
    FOSSIL_ADD_TEST(c_undo_suite, c_test_undo_file);
    FOSSIL_ADD_TEST(c_undo_suite, c_test_undo_interactive);
    FOSSIL_ADD_TEST(c_undo_suite, c_test_undo_list);
    FOSSIL_ADD_TEST(c_undo_suite, c_test_undo_combined_options);

    FOSSIL_ADD_SUITE(c_undo_suite);
}
