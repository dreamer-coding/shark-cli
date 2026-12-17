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
FOSSIL_SUITE(c_move_suite);

// Setup function for the test suite
FOSSIL_SETUP(c_move_suite) {
    // Setup code here
}

// Teardown function for the test suite
FOSSIL_TEARDOWN(c_move_suite) {
    // Teardown code here
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Cases
// * * * * * * * * * * * * * * * * * * * * * * * *
// The test cases below are provided as samples, inspired
// by the Meson build system's approach of using test cases
// as samples for library usage.
// * * * * * * * * * * * * * * * * * * * * * * * *

FOSSIL_TEST(c_test_move_help) {
    FOSSIL_SUBCASE("-h / --help shows usage and skips move") {
        ASSUME_ITS_EQUAL_I32(fossil_command_move(1, 1, 0, 0,
                                                 0, 0, 0, NULL), 0);
    }

    FOSSIL_SUBCASE("help takes precedence over move options") {
        ASSUME_ITS_EQUAL_I32(fossil_command_move(1, 1, 1, 1,
                                                 1, 1, 1, "*.tmp"), 0);
    }
}

FOSSIL_TEST(c_test_move_default_options) {
    FOSSIL_SUBCASE("default move options") {
        ASSUME_ITS_EQUAL_I32(fossil_command_move(1, 0, 0, 0,
                                                 0, 0, 0, NULL), 0);
    }
}

FOSSIL_TEST(c_test_move_force) {
    FOSSIL_SUBCASE("-f / --force replaces without prompting") {
        ASSUME_ITS_EQUAL_I32(fossil_command_move(1, 0, 1, 0,
                                                 0, 0, 0, NULL), 0);
    }
}

FOSSIL_TEST(c_test_move_interactive) {
    FOSSIL_SUBCASE("-i / --interactive asks before replacement") {
        ASSUME_ITS_EQUAL_I32(fossil_command_move(1, 0, 0, 1,
                                                 0, 0, 0, NULL), 0);
    }

    FOSSIL_SUBCASE("force and interactive can be selected together") {
        ASSUME_ITS_EQUAL_I32(fossil_command_move(1, 0, 1, 1,
                                                 0, 0, 0, NULL), 0);
    }
}

FOSSIL_TEST(c_test_move_backup) {
    FOSSIL_SUBCASE("-b / --backup creates a backup") {
        ASSUME_ITS_EQUAL_I32(fossil_command_move(1, 0, 0, 0,
                                                 1, 0, 0, NULL), 0);
    }
}

FOSSIL_TEST(c_test_move_atomic) {
    FOSSIL_SUBCASE("-a / --atomic enables atomic move") {
        ASSUME_ITS_EQUAL_I32(fossil_command_move(1, 0, 0, 0,
                                                 0, 1, 0, NULL), 0);
    }
}

FOSSIL_TEST(c_test_move_progress) {
    FOSSIL_SUBCASE("-P / --progress reports progress") {
        ASSUME_ITS_EQUAL_I32(fossil_command_move(1, 0, 0, 0,
                                                 0, 0, 1, NULL), 0);
    }
}

FOSSIL_TEST(c_test_move_exclude) {
    FOSSIL_SUBCASE("-x / --exclude matches one path pattern") {
        ASSUME_ITS_EQUAL_I32(fossil_command_move(1, 0, 0, 0,
                                                 0, 0, 0, "*.tmp"), 0);
    }

    FOSSIL_SUBCASE("exclude accepts multiple patterns") {
        ASSUME_ITS_EQUAL_I32(fossil_command_move(1, 0, 0, 0,
                                                 0, 0, 0, "*.tmp|*.bak"), 0);
    }

    FOSSIL_SUBCASE("empty exclude pattern is accepted") {
        ASSUME_ITS_EQUAL_I32(fossil_command_move(1, 0, 0, 0,
                                                 0, 0, 0, ""), 0);
    }
}

FOSSIL_TEST(c_test_move_combined_options) {
    FOSSIL_SUBCASE("all move options can be combined") {
        ASSUME_ITS_EQUAL_I32(fossil_command_move(1, 0, 1, 1,
                                                 1, 1, 1, "*.tmp|*.bak"), 0);
    }
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Pool
// * * * * * * * * * * * * * * * * * * * * * * * *

FOSSIL_TEST_GROUP(c_move_tests) {
    FOSSIL_ADD_TEST(c_move_suite, c_test_move_help);
    FOSSIL_ADD_TEST(c_move_suite, c_test_move_default_options);
    FOSSIL_ADD_TEST(c_move_suite, c_test_move_force);
    FOSSIL_ADD_TEST(c_move_suite, c_test_move_interactive);
    FOSSIL_ADD_TEST(c_move_suite, c_test_move_backup);
    FOSSIL_ADD_TEST(c_move_suite, c_test_move_atomic);
    FOSSIL_ADD_TEST(c_move_suite, c_test_move_progress);
    FOSSIL_ADD_TEST(c_move_suite, c_test_move_exclude);
    FOSSIL_ADD_TEST(c_move_suite, c_test_move_combined_options);

    FOSSIL_ADD_SUITE(c_move_suite);
}
