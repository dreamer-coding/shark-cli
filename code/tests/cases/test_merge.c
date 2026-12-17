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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fossil/code/commands.h"


// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Utilites
// * * * * * * * * * * * * * * * * * * * * * * * *
// Setup steps for things like test fixtures and
// mock objects are set here.
// * * * * * * * * * * * * * * * * * * * * * * * *

// Define the test suite and add test cases
FOSSIL_SUITE(c_merge_suite);

// Setup function for the test suite
FOSSIL_SETUP(c_merge_suite) {
    // Setup code here
}

// Teardown function for the test suite
FOSSIL_TEARDOWN(c_merge_suite) {
    // Teardown code here
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Cases
// * * * * * * * * * * * * * * * * * * * * * * * *
// The test cases below are provided as samples, inspired
// by the Meson build system's approach of using test cases
// as samples for library usage.
// * * * * * * * * * * * * * * * * * * * * * * * *

FOSSIL_TEST(c_test_merge_help) {
    FOSSIL_SUBCASE("help skips merge regardless of other options") {
        ASSUME_ITS_EQUAL_I32(fossil_command_merge(1, 1, 1, 1, 1,
                                                   "recursive", 1, "ignored"), 0);
    }
}

FOSSIL_TEST(c_test_merge_default_options) {
    FOSSIL_SUBCASE("merge with default options") {
        ASSUME_ITS_EQUAL_I32(fossil_command_merge(1, 0, 0, 0, 0,
                                                   NULL, 0, NULL), 0);
    }
}

FOSSIL_TEST(c_test_merge_conflict_options) {
    FOSSIL_SUBCASE("force conflict resolution") {
        ASSUME_ITS_EQUAL_I32(fossil_command_merge(1, 0, 1, 0, 0,
                                                   NULL, 0, NULL), 0);
    }
    FOSSIL_SUBCASE("interactive conflict resolution") {
        ASSUME_ITS_EQUAL_I32(fossil_command_merge(1, 0, 0, 1, 0,
                                                   NULL, 0, NULL), 0);
    }
    FOSSIL_SUBCASE("force and interactive options together") {
        ASSUME_ITS_EQUAL_I32(fossil_command_merge(1, 0, 1, 1, 0,
                                                   NULL, 0, NULL), 0);
    }
}

FOSSIL_TEST(c_test_merge_backup) {
    FOSSIL_SUBCASE("backup enabled") {
        ASSUME_ITS_EQUAL_I32(fossil_command_merge(1, 0, 0, 0, 1,
                                                   NULL, 0, NULL), 0);
    }
    FOSSIL_SUBCASE("backup disabled") {
        ASSUME_ITS_EQUAL_I32(fossil_command_merge(1, 0, 0, 0, 0,
                                                   NULL, 0, NULL), 0);
    }
}

FOSSIL_TEST(c_test_merge_strategy) {
    FOSSIL_SUBCASE("default strategy") {
        ASSUME_ITS_EQUAL_I32(fossil_command_merge(1, 0, 0, 0, 0,
                                                   NULL, 0, NULL), 0);
    }
    FOSSIL_SUBCASE("named merge strategy") {
        ASSUME_ITS_EQUAL_I32(fossil_command_merge(1, 0, 0, 0, 0,
                                                   "recursive", 0, NULL), 0);
    }
    FOSSIL_SUBCASE("empty strategy") {
        ASSUME_ITS_EQUAL_I32(fossil_command_merge(1, 0, 0, 0, 0,
                                                   "", 0, NULL), 0);
    }
}

FOSSIL_TEST(c_test_merge_progress) {
    FOSSIL_SUBCASE("progress reporting enabled") {
        ASSUME_ITS_EQUAL_I32(fossil_command_merge(1, 0, 0, 0, 0,
                                                   NULL, 1, NULL), 0);
    }
    FOSSIL_SUBCASE("progress reporting disabled") {
        ASSUME_ITS_EQUAL_I32(fossil_command_merge(1, 0, 0, 0, 0,
                                                   NULL, 0, NULL), 0);
    }
}

FOSSIL_TEST(c_test_merge_exclude) {
    FOSSIL_SUBCASE("exclude matching paths") {
        ASSUME_ITS_EQUAL_I32(fossil_command_merge(1, 0, 0, 0, 0,
                                                   NULL, 0, "build/*"), 0);
    }
    FOSSIL_SUBCASE("empty exclude expression") {
        ASSUME_ITS_EQUAL_I32(fossil_command_merge(1, 0, 0, 0, 0,
                                                   NULL, 0, ""), 0);
    }
    FOSSIL_SUBCASE("no exclude expression") {
        ASSUME_ITS_EQUAL_I32(fossil_command_merge(1, 0, 0, 0, 0,
                                                   NULL, 0, NULL), 0);
    }
}

FOSSIL_TEST(c_test_merge_combined_options) {
    FOSSIL_SUBCASE("backup, strategy, progress, and exclusions") {
        ASSUME_ITS_EQUAL_I32(fossil_command_merge(1, 0, 0, 0, 1,
                                                   "recursive", 1, "*.tmp"), 0);
    }
}

FOSSIL_TEST(c_test_merge_sanity_system_helpers) {
    FOSSIL_SUBCASE("sanity file helpers create, read, and remove a test file") {
        char filename[64];
        char *contents;

        snprintf(filename, sizeof(filename), "test_merge_sanity_%d.tmp",
                 FOSSIL_SANITY_SYS_GETPID());

        ASSUME_ITS_EQUAL_I32(FOSSIL_SANITY_SYS_WRITE_FILE(filename, "merge sanity"), 0);
        ASSUME_ITS_EQUAL_I32(FOSSIL_SANITY_SYS_FILE_EXISTS(filename), 1);

        contents = FOSSIL_SANITY_SYS_READ_FILE(filename);
        if (contents != NULL) {
            ASSUME_ITS_EQUAL_CSTR(contents, "merge sanity");
            free(contents);
        }

        ASSUME_ITS_EQUAL_I32(FOSSIL_SANITY_SYS_DELETE_FILE(filename), 0);
        ASSUME_ITS_EQUAL_I32(FOSSIL_SANITY_SYS_FILE_EXISTS(filename), 0);
    }

    FOSSIL_SUBCASE("sanity process helpers report the current process") {
        int pid = FOSSIL_SANITY_SYS_GETPID();

        ASSUME_ITS_EQUAL_I32(FOSSIL_SANITY_SYS_IS_RUNNING(pid), 1);
        ASSUME_ITS_EQUAL_I32(FOSSIL_SANITY_SYS_UPTIME_MS() >= 0, 1);
    }

    FOSSIL_SUBCASE("sanity helpers create files and report environment metadata") {
        char filename[64];
        char *timestamp;
        const char *env_name = "FOSSIL_MERGE_SANITY_TEST";

        snprintf(filename, sizeof(filename), "test_merge_empty_%d.tmp",
                 FOSSIL_SANITY_SYS_GETPID());

        ASSUME_ITS_EQUAL_I32(FOSSIL_SANITY_SYS_CREATE_FILE(filename), 0);
        ASSUME_ITS_EQUAL_I32(FOSSIL_SANITY_SYS_FILE_EXISTS(filename), 1);
        ASSUME_ITS_EQUAL_I32(FOSSIL_SANITY_SYS_DELETE_FILE(filename), 0);
        ASSUME_ITS_EQUAL_I32(FOSSIL_SANITY_SYS_FILE_EXISTS(filename), 0);

        ASSUME_ITS_EQUAL_I32(FOSSIL_SANITY_SYS_SETENV(env_name, "merge-test"), 0);
        ASSUME_ITS_EQUAL_CSTR(FOSSIL_SANITY_SYS_GETENV(env_name), "merge-test");

        timestamp = FOSSIL_SANITY_SYS_TIMESTAMP();
        ASSUME_ITS_EQUAL_I32(timestamp != NULL, 1);
        free(timestamp);
    }
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Pool
// * * * * * * * * * * * * * * * * * * * * * * * *

FOSSIL_TEST_GROUP(c_merge_tests) {
    FOSSIL_ADD_TEST(c_merge_suite, c_test_merge_help);
    FOSSIL_ADD_TEST(c_merge_suite, c_test_merge_default_options);
    FOSSIL_ADD_TEST(c_merge_suite, c_test_merge_conflict_options);
    FOSSIL_ADD_TEST(c_merge_suite, c_test_merge_backup);
    FOSSIL_ADD_TEST(c_merge_suite, c_test_merge_strategy);
    FOSSIL_ADD_TEST(c_merge_suite, c_test_merge_progress);
    FOSSIL_ADD_TEST(c_merge_suite, c_test_merge_exclude);
    FOSSIL_ADD_TEST(c_merge_suite, c_test_merge_combined_options);
    FOSSIL_ADD_TEST(c_merge_suite, c_test_merge_sanity_system_helpers);

    FOSSIL_ADD_SUITE(c_merge_suite);
}
