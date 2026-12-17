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
FOSSIL_SUITE(c_search_suite);

// Setup function for the test suite
FOSSIL_SETUP(c_search_suite) {
    // Setup code here
}

// Teardown function for the test suite
FOSSIL_TEARDOWN(c_search_suite) {
    // Teardown code here
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Cases
// * * * * * * * * * * * * * * * * * * * * * * * *
// The test cases below are provided as samples, inspired
// by the Meson build system's approach of using test cases
// as samples for library usage.
// * * * * * * * * * * * * * * * * * * * * * * * *

FOSSIL_TEST(c_test_search_help) {
    FOSSIL_SUBCASE("help skips search regardless of recursion") {
        ASSUME_ITS_EQUAL_I32(fossil_command_search(1, 1, 1, NULL, NULL, 0,
                                                    NULL, NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_search_default_options) {
    FOSSIL_SUBCASE("null filters with recursion disabled") {
        ASSUME_ITS_EQUAL_I32(fossil_command_search(1, 0, 0, NULL, NULL, 0,
                                                    NULL, NULL, 0), 0);
    }
    FOSSIL_SUBCASE("null filters with recursion enabled") {
        ASSUME_ITS_EQUAL_I32(fossil_command_search(1, 0, 1, NULL, NULL, 0,
                                                    NULL, NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_search_name_filter) {
    FOSSIL_SUBCASE("name expression with no matches") {
        ASSUME_ITS_EQUAL_I32(fossil_command_search(1, 0, 0,
                                                    "^fossil_search_test_no_match$",
                                                    NULL, 0, "file", NULL, 0), 0);
    }
    FOSSIL_SUBCASE("empty name expression") {
        ASSUME_ITS_EQUAL_I32(fossil_command_search(1, 0, 0, "", NULL, 0,
                                                    NULL, NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_search_recursive_content_and_size_filters) {
    FOSSIL_SUBCASE("content and size filters at a bounded depth") {
        ASSUME_ITS_EQUAL_I32(fossil_command_search(1, 0, 1,
                                                    "^fossil_search_test_no_match$",
                                                    "search", 1, "file", ">=1K", 2), 0);
    }
    FOSSIL_SUBCASE("content filter with recursion disabled") {
        ASSUME_ITS_EQUAL_I32(fossil_command_search(1, 0, 0, NULL, "search", 0,
                                                    "file", NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_search_empty_filters) {
    FOSSIL_SUBCASE("all optional filters are empty") {
        ASSUME_ITS_EQUAL_I32(fossil_command_search(1, 0, 0, "", "", 0,
                                                    "", "", 0), 0);
    }
    FOSSIL_SUBCASE("empty content expression") {
        ASSUME_ITS_EQUAL_I32(fossil_command_search(1, 0, 0, NULL, "", 0,
                                                    NULL, NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_search_ignore_case_filters) {
    FOSSIL_SUBCASE("case-insensitive name and content filters") {
        ASSUME_ITS_EQUAL_I32(fossil_command_search(1, 0, 0,
                                                    "FOSSIL_SEARCH_TEST_NO_MATCH",
                                                    "SEARCH", 1, "f", "+1", -1), 0);
    }
    FOSSIL_SUBCASE("ignore-case flag without expressions") {
        ASSUME_ITS_EQUAL_I32(fossil_command_search(1, 0, 0, NULL, NULL, 1,
                                                    NULL, NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_search_directory_type) {
    FOSSIL_SUBCASE("directory aliases and upper size relation") {
        ASSUME_ITS_EQUAL_I32(fossil_command_search(1, 0, 0, NULL, NULL, 0,
                                                    "dir", "<=1M", 1), 0);
    }
    FOSSIL_SUBCASE("directory long name") {
        ASSUME_ITS_EQUAL_I32(fossil_command_search(1, 0, 0, NULL, NULL, 0,
                                                    "directory", NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_search_hidden_and_link_types) {
    FOSSIL_SUBCASE("hidden and symbolic-link types") {
        ASSUME_ITS_EQUAL_I32(fossil_command_search(1, 0, 0, NULL, NULL, 0,
                                                    "hidden|symlink", ">=0", 0), 0);
    }
    FOSSIL_SUBCASE("hidden entries explicitly requested by alias") {
        ASSUME_ITS_EQUAL_I32(fossil_command_search(1, 0, 0, NULL, NULL, 0,
                                                    "h", NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_search_multiple_type_separators) {
    FOSSIL_SUBCASE("mixed supported type separators") {
        ASSUME_ITS_EQUAL_I32(fossil_command_search(1, 0, 0, NULL, NULL, 0,
                                                    "file,directory + link:regular", "10K", 3), 0);
    }
    FOSSIL_SUBCASE("whitespace-separated type aliases") {
        ASSUME_ITS_EQUAL_I32(fossil_command_search(1, 0, 0, NULL, NULL, 0,
                                                    "f d l", NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_search_size_relations) {
    FOSSIL_SUBCASE("inclusive lower bound and large suffix") {
        ASSUME_ITS_EQUAL_I32(fossil_command_search(1, 0, 0, NULL, NULL, 0,
                                                    "regular", ">=1G", 0), 0);
    }
    FOSSIL_SUBCASE("exclusive upper bound and terabyte suffix") {
        ASSUME_ITS_EQUAL_I32(fossil_command_search(1, 0, 0, NULL, NULL, 0,
                                                    "file", "<1T", 0), 0);
    }
    FOSSIL_SUBCASE("exact zero-byte size") {
        ASSUME_ITS_EQUAL_I32(fossil_command_search(1, 0, 0, NULL, NULL, 0,
                                                    NULL, "0", 0), 0);
    }
}

FOSSIL_TEST(c_test_search_invalid_regex) {
    FOSSIL_SUBCASE("malformed name expression") {
        ASSUME_ITS_EQUAL_I32(fossil_command_search(1, 0, 0, "[", NULL, 0,
                                                    NULL, NULL, 0), 0);
    }
    FOSSIL_SUBCASE("malformed content expression") {
        ASSUME_ITS_EQUAL_I32(fossil_command_search(1, 0, 0, NULL, "(", 1,
                                                    NULL, NULL, 0), 0);
    }
}

FOSSIL_TEST(c_test_search_zero_and_negative_depth) {
    FOSSIL_SUBCASE("zero depth means unlimited") {
        ASSUME_ITS_EQUAL_I32(fossil_command_search(1, 0, 1, NULL, NULL, 0,
                                                    NULL, NULL, 0), 0);
    }
    FOSSIL_SUBCASE("negative depth means unlimited") {
        ASSUME_ITS_EQUAL_I32(fossil_command_search(1, 0, 1, NULL, NULL, 0,
                                                    NULL, NULL, -5), 0);
    }
    FOSSIL_SUBCASE("depth is ignored when recursion is disabled") {
        ASSUME_ITS_EQUAL_I32(fossil_command_search(1, 0, 0, NULL, NULL, 0,
                                                    NULL, NULL, 1), 0);
    }
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Pool
// * * * * * * * * * * * * * * * * * * * * * * * *

FOSSIL_TEST_GROUP(c_search_tests) {
    FOSSIL_ADD_TEST(c_search_suite, c_test_search_help);
    FOSSIL_ADD_TEST(c_search_suite, c_test_search_default_options);
    FOSSIL_ADD_TEST(c_search_suite, c_test_search_name_filter);
    FOSSIL_ADD_TEST(c_search_suite, c_test_search_recursive_content_and_size_filters);
    FOSSIL_ADD_TEST(c_search_suite, c_test_search_empty_filters);
    FOSSIL_ADD_TEST(c_search_suite, c_test_search_ignore_case_filters);
    FOSSIL_ADD_TEST(c_search_suite, c_test_search_directory_type);
    FOSSIL_ADD_TEST(c_search_suite, c_test_search_hidden_and_link_types);
    FOSSIL_ADD_TEST(c_search_suite, c_test_search_multiple_type_separators);
    FOSSIL_ADD_TEST(c_search_suite, c_test_search_size_relations);
    FOSSIL_ADD_TEST(c_search_suite, c_test_search_invalid_regex);
    FOSSIL_ADD_TEST(c_search_suite, c_test_search_zero_and_negative_depth);

    FOSSIL_ADD_SUITE(c_search_suite);
}
