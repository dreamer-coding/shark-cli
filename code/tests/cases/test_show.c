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
FOSSIL_SUITE(c_show_suite);

// Setup function for the test suite
FOSSIL_SETUP(c_show_suite) {
    // Setup code here
}

// Teardown function for the test suite
FOSSIL_TEARDOWN(c_show_suite) {
    // Teardown code here
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Cases
// * * * * * * * * * * * * * * * * * * * * * * * *
// The test cases below are provided as samples, inspired
// by the Meson build system's approach of using test cases
// as samples for library usage.
// * * * * * * * * * * * * * * * * * * * * * * * *

FOSSIL_TEST(c_test_show_help) {
    FOSSIL_SUBCASE("help skips listing regardless of options") {
        ASSUME_ITS_EQUAL_I32(fossil_command_show(1, 1, 1, 1, 1, 1, 1,
                                                  NULL, NULL, NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_show_default_options) {
    FOSSIL_SUBCASE("default options list the starting directory") {
        ASSUME_ITS_EQUAL_I32(fossil_command_show(1, 0, 0, 0, 0, 0, 0,
                                                  NULL, NULL, NULL, 0), 0);
    }
    FOSSIL_SUBCASE("all entries and each output format") {
        ASSUME_ITS_EQUAL_I32(fossil_command_show(1, 0, 1, 1, 1, 0, 0,
                                                  NULL, NULL, NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_show_match_filter) {
    FOSSIL_SUBCASE("name expression with no matches") {
        ASSUME_ITS_EQUAL_I32(fossil_command_show(1, 0, 0, 0, 0, 0, 0,
                                                  "^fossil_show_test_no_match$",
                                                  NULL, NULL, 0), 0);
    }
    FOSSIL_SUBCASE("empty match expression") {
        ASSUME_ITS_EQUAL_I32(fossil_command_show(1, 0, 0, 0, 0, 0, 0,
                                                  "", NULL, NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_show_size_filter) {
    FOSSIL_SUBCASE("named size categories") {
        ASSUME_ITS_EQUAL_I32(fossil_command_show(1, 0, 0, 0, 1, 0, 0,
                                                  NULL, "medium", NULL, 0), 0);
    }
    FOSSIL_SUBCASE("maximum byte limit") {
        ASSUME_ITS_EQUAL_I32(fossil_command_show(1, 0, 0, 1, 0, 0, 0,
                                                  NULL, "1024", "file", 0), 0);
    }
    FOSSIL_SUBCASE("small and large categories") {
        ASSUME_ITS_EQUAL_I32(fossil_command_show(1, 0, 1, 0, 1, 0, 0,
                                                  NULL, "large", NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_show_type_filter) {
    FOSSIL_SUBCASE("directory aliases") {
        ASSUME_ITS_EQUAL_I32(fossil_command_show(1, 0, 0, 0, 0, 0, 0,
                                                  NULL, NULL, "directory", 0), 0);
    }
    FOSSIL_SUBCASE("regular-file alias") {
        ASSUME_ITS_EQUAL_I32(fossil_command_show(1, 0, 0, 0, 0, 0, 0,
                                                  NULL, NULL, "regular", 0), 0);
    }
    FOSSIL_SUBCASE("hidden entries by type") {
        ASSUME_ITS_EQUAL_I32(fossil_command_show(1, 0, 1, 0, 0, 0, 0,
                                                  NULL, NULL, "hidden", 0), 0);
    }
}

FOSSIL_TEST(c_test_show_recursive_depth) {
    FOSSIL_SUBCASE("recursive traversal with bounded depth") {
        ASSUME_ITS_EQUAL_I32(fossil_command_show(1, 0, 0, 1, 0, 1, 0,
                                                  NULL, NULL, NULL, 2), 0);
    }
    FOSSIL_SUBCASE("zero depth lists only the starting directory") {
        ASSUME_ITS_EQUAL_I32(fossil_command_show(1, 0, 0, 0, 0, 1, 0,
                                                  NULL, NULL, NULL, 0), 0);
    }
    FOSSIL_SUBCASE("negative depth selects the default maximum") {
        ASSUME_ITS_EQUAL_I32(fossil_command_show(1, 0, 0, 0, 0, 1, 0,
                                                  NULL, NULL, NULL, -1), 0);
    }
}

FOSSIL_TEST(c_test_show_time_sort) {
    FOSSIL_SUBCASE("sort by modification time") {
        ASSUME_ITS_EQUAL_I32(fossil_command_show(1, 0, 0, 0, 0, 0, 1,
                                                  NULL, NULL, NULL, 0), 0);
    }
    FOSSIL_SUBCASE("time sort with detailed human-readable output") {
        ASSUME_ITS_EQUAL_I32(fossil_command_show(1, 0, 1, 1, 1, 0, 1,
                                                  NULL, NULL, NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_show_combined_filters) {
    FOSSIL_SUBCASE("match, size, type, and recursive depth") {
        ASSUME_ITS_EQUAL_I32(fossil_command_show(1, 0, 1, 1, 1, 1, 0,
                                                  "^fossil_show_test_no_match$",
                                                  "small", "file", 1), 0);
    }
    FOSSIL_SUBCASE("null filters with recursion enabled") {
        ASSUME_ITS_EQUAL_I32(fossil_command_show(1, 0, 0, 0, 0, 1, 0,
                                                  NULL, NULL, NULL, 1), 0);
    }
    FOSSIL_SUBCASE("multiple types accept each supported separator") {
        ASSUME_ITS_EQUAL_I32(fossil_command_show(1, 0, 0, 0, 0, 0, 0,
                                                  NULL, NULL,
                                                  "directory,file|link+hidden:regular", 0), 0);
    }
    FOSSIL_SUBCASE("multiple type aliases are case insensitive") {
        ASSUME_ITS_EQUAL_I32(fossil_command_show(1, 0, 0, 0, 0, 0, 0,
                                                  NULL, NULL, "DIR|F|LINKS|H", 0), 0);
    }
    FOSSIL_SUBCASE("empty type tokens between separators are ignored") {
        ASSUME_ITS_EQUAL_I32(fossil_command_show(1, 0, 0, 0, 0, 0, 0,
                                                  NULL, NULL, ", | + : file,,directory", 0), 0);
    }
    FOSSIL_SUBCASE("long unknown type token does not block later type matches") {
        ASSUME_ITS_EQUAL_I32(fossil_command_show(1, 0, 0, 0, 0, 0, 0,
                                                  NULL, NULL,
                                                  "this_is_a_type_name_longer_than_thirty_one_characters,file", 0), 0);
    }
}

FOSSIL_TEST(c_test_show_invalid_match) {
    FOSSIL_SUBCASE("malformed name expression") {
        ASSUME_ITS_EQUAL_I32(fossil_command_show(1, 0, 0, 0, 0, 0, 0,
                                                  "[", NULL, NULL, 0), 0);
    }
    FOSSIL_SUBCASE("unrecognized type does not filter entries") {
        ASSUME_ITS_EQUAL_I32(fossil_command_show(1, 0, 0, 0, 0, 0, 0,
                                                  NULL, NULL, "unknown", 0), 0);
    }
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Pool
// * * * * * * * * * * * * * * * * * * * * * * * *

FOSSIL_TEST_GROUP(c_show_tests) {
    FOSSIL_ADD_TEST(c_show_suite, c_test_show_help);
    FOSSIL_ADD_TEST(c_show_suite, c_test_show_default_options);
    FOSSIL_ADD_TEST(c_show_suite, c_test_show_match_filter);
    FOSSIL_ADD_TEST(c_show_suite, c_test_show_size_filter);
    FOSSIL_ADD_TEST(c_show_suite, c_test_show_type_filter);
    FOSSIL_ADD_TEST(c_show_suite, c_test_show_recursive_depth);
    FOSSIL_ADD_TEST(c_show_suite, c_test_show_time_sort);
    FOSSIL_ADD_TEST(c_show_suite, c_test_show_combined_filters);
    FOSSIL_ADD_TEST(c_show_suite, c_test_show_invalid_match);

    FOSSIL_ADD_SUITE(c_show_suite);
}
