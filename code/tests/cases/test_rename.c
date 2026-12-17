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
FOSSIL_SUITE(c_rename_suite);

// Setup function for the test suite
FOSSIL_SETUP(c_rename_suite) {
    // Setup code here
}

// Teardown function for the test suite
FOSSIL_TEARDOWN(c_rename_suite) {
    // Teardown code here
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Cases
// * * * * * * * * * * * * * * * * * * * * * * * *
// The test cases below are provided as samples, inspired
// by the Meson build system's approach of using test cases
// as samples for library usage.
// * * * * * * * * * * * * * * * * * * * * * * * *

FOSSIL_TEST(c_test_rename_help) {
    FOSSIL_SUBCASE("help shows usage regardless of replacement options") {
        ASSUME_ITS_EQUAL_I32(fossil_command_rename(1, 1, 1, 1, 1, 1), 0);
    }
}

FOSSIL_TEST(c_test_rename_default_options) {
    FOSSIL_SUBCASE("rename with default options") {
        ASSUME_ITS_EQUAL_I32(fossil_command_rename(1, 0, 0, 0, 0, 0), 0);
    }
}

FOSSIL_TEST(c_test_rename_force_and_interactive) {
    FOSSIL_SUBCASE("force replacement") {
        ASSUME_ITS_EQUAL_I32(fossil_command_rename(1, 0, 1, 0, 0, 0), 0);
    }
    FOSSIL_SUBCASE("interactive replacement") {
        ASSUME_ITS_EQUAL_I32(fossil_command_rename(1, 0, 0, 1, 0, 0), 0);
    }
    FOSSIL_SUBCASE("force and interactive flags together") {
        ASSUME_ITS_EQUAL_I32(fossil_command_rename(1, 0, 1, 1, 0, 0), 0);
    }
}

FOSSIL_TEST(c_test_rename_backup) {
    FOSSIL_SUBCASE("preserve an existing target with backup") {
        ASSUME_ITS_EQUAL_I32(fossil_command_rename(1, 0, 0, 0, 1, 0), 0);
    }
    FOSSIL_SUBCASE("backup combined with force") {
        ASSUME_ITS_EQUAL_I32(fossil_command_rename(1, 0, 1, 0, 1, 0), 0);
    }
}

FOSSIL_TEST(c_test_rename_dry_run) {
    FOSSIL_SUBCASE("dry run previews without applying changes") {
        ASSUME_ITS_EQUAL_I32(fossil_command_rename(1, 0, 0, 0, 0, 1), 0);
    }
    FOSSIL_SUBCASE("dry run with replacement options") {
        ASSUME_ITS_EQUAL_I32(fossil_command_rename(1, 0, 1, 1, 1, 1), 0);
    }
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Pool
// * * * * * * * * * * * * * * * * * * * * * * * *

FOSSIL_TEST_GROUP(c_rename_tests) {
    FOSSIL_ADD_TEST(c_rename_suite, c_test_rename_help);
    FOSSIL_ADD_TEST(c_rename_suite, c_test_rename_default_options);
    FOSSIL_ADD_TEST(c_rename_suite, c_test_rename_force_and_interactive);
    FOSSIL_ADD_TEST(c_rename_suite, c_test_rename_backup);
    FOSSIL_ADD_TEST(c_rename_suite, c_test_rename_dry_run);

    FOSSIL_ADD_SUITE(c_rename_suite);
}
