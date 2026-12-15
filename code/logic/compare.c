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
#include "fossil/code/compare.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#ifndef _WIN32
#include <dirent.h>
#include <sys/types.h>
#endif

#ifndef FOSSIL_FILESYS_PATHSEP
#ifdef _WIN32
#define FOSSIL_FILESYS_PATHSEP '\\'
#else
#define FOSSIL_FILESYS_PATHSEP '/'
#endif
#endif

static void fossil_compare_join_path(char *out, size_t out_size,
                                     ccstring left, ccstring name)
{
    size_t len = left ? fossil_io_cstring_length(left) : 0;
    int needs_separator = len > 0 &&
                          left[len - 1] != '/' && left[len - 1] != '\\';

    if (needs_separator)
        snprintf(out, out_size, "%s%c%s", left, FOSSIL_FILESYS_PATHSEP, name);
    else
        snprintf(out, out_size, "%s%s", left, name);
}

static int fossil_compare_is_directory(ccstring path)
{
    int32_t result = fossil_io_filesys_dir_exists(path);
    return result > 0;
}

typedef struct {
    fossil_io_filesys_file_t *file;
    unsigned char buffer[4096];
    size_t position;
    size_t length;
    int eof;
} fossil_compare_reader_t;

static int fossil_compare_read_line(fossil_compare_reader_t *reader,
                                    char *line, size_t line_size)
{
    size_t used = 0;

    while (used + 1 < line_size) {
        if (reader->position == reader->length) {
            if (reader->eof)
                break;
            reader->length = fossil_io_filesys_file_read(
                reader->file, reader->buffer, 1, sizeof(reader->buffer));
            reader->position = 0;
            if (reader->length == 0) {
                reader->eof = 1;
                break;
            }
        }

        line[used] = (char)reader->buffer[reader->position++];
        if (line[used++] == '\n')
            break;
    }

    line[used] = '\0';
    return used != 0;
}

static int fossil_compare_files(ccstring left, ccstring right,
                                int ignore_case, int brief,
                                size_t *line_number)
{
    fossil_io_filesys_file_t a = {0}, b = {0};
    fossil_compare_reader_t reader_a = {0}, reader_b = {0};
    char al[4096], bl[4096];
    int opened_a = fossil_io_filesys_file_open(&a, left, "rb") == 0;
    int opened_b = opened_a &&
                   fossil_io_filesys_file_open(&b, right, "rb") == 0;

    if (!opened_a || !opened_b) {
        if (opened_a)
            fossil_io_filesys_file_close(&a);
        fossil_io_printf("{red}compare: cannot open '%s' or '%s': %s{reset}\n",
                         left, right, strerror(errno));
        return -1;
    }

    reader_a.file = &a;
    reader_b.file = &b;

    *line_number = 0;
    for (;;) {
        int ra = fossil_compare_read_line(&reader_a, al, sizeof(al));
        int rb = fossil_compare_read_line(&reader_b, bl, sizeof(bl));
        int equal = ra && rb;

        if (ra || rb)
            ++(*line_number);

        if (ra && rb) {
            ccstring line_a = al;
            ccstring line_b = bl;
            equal = ignore_case
                        ? fossil_io_cstring_case_compare(line_a, line_b) == 0
                        : fossil_io_cstring_compare(line_a, line_b) == 0;
        }

        if (!ra && !rb)
            break;

        if (!equal) {
            fossil_io_filesys_file_close(&a);
            fossil_io_filesys_file_close(&b);
            if (!brief)
                fossil_io_printf("{yellow}difference{reset}: %s | %s (line %lu)\n",
                                 left, right, (unsigned long)*line_number);
            return 1;
        }
    }

    fossil_io_filesys_file_close(&a);
    fossil_io_filesys_file_close(&b);
    return 0;
}

static int fossil_compare_directory(ccstring left, ccstring right,
                                    int recursive, int ignore_case,
                                    int summary, int brief,
                                    int *different, int *compared,
                                    int *missing)
{
    if (summary) {
        fossil_io_printf("summary: comparing %s and %s\n", left, right);
    }

#ifdef _WIN32
    char pattern[4096];
    struct _finddata_t info;
    intptr_t handle;
    fossil_compare_join_path(pattern, sizeof(pattern), left, "*");
    handle = _findfirst(pattern, &info);
    if (handle == -1) {
        fossil_io_fprintf(FOSSIL_STDERR, "compare: cannot read directory '%s': %s\n",
                left, strerror(errno));
        return -1;
    }

    do {
        char lp[4096], rp[4096];
        if (fossil_io_cstring_compare(info.name, ".") == 0 ||
            fossil_io_cstring_compare(info.name, "..") == 0)
            continue;
        fossil_compare_join_path(lp, sizeof(lp), left, info.name);
        fossil_compare_join_path(rp, sizeof(rp), right, info.name);

        if (fossil_compare_is_directory(lp) && !fossil_compare_is_directory(rp)) {
            ++(*missing);
            ++(*different);
            if (!brief)
                fossil_io_printf("only in %s: %s\n", left, info.name);
        } else if (!fossil_compare_is_directory(lp) && fossil_compare_is_directory(rp)) {
            ++(*missing);
            ++(*different);
            if (!brief)
                fossil_io_printf("only in %s: %s\n", right, info.name);
        } else if (fossil_compare_is_directory(lp)) {
            if (recursive)
                fossil_compare_directory(lp, rp, recursive, ignore_case,
                                         summary, brief, different,
                                         compared, missing);
        } else {
            ++(*compared);
            if (!fossil_io_filesys_exists(rp)) {
                ++(*missing);
                ++(*different);
                if (!brief)
                    fossil_io_printf("only in %s: %s\n", left, info.name);
            } else {
                size_t line = 0;
                int result = fossil_compare_files(lp, rp, ignore_case, brief, &line);
                if (result < 0)
                    return -1;
                if (result > 0)
                    ++(*different);
            }
        }
    } while (_findnext(handle, &info) == 0);
    _findclose(handle);

    fossil_compare_join_path(pattern, sizeof(pattern), right, "*");
    handle = _findfirst(pattern, &info);
    if (handle != -1) {
        do {
            char lp[4096];
            if (fossil_io_cstring_compare(info.name, ".") == 0 ||
                fossil_io_cstring_compare(info.name, "..") == 0)
                continue;
            fossil_compare_join_path(lp, sizeof(lp), left, info.name);
            if (!fossil_io_filesys_exists(lp)) {
                ++(*missing);
                ++(*different);
                if (!brief)
                    fossil_io_printf("only in %s: %s\n", right, info.name);
            }
        } while (_findnext(handle, &info) == 0);
        _findclose(handle);
    }
#else
    DIR *dir = opendir(left);
    struct dirent *entry;
    if (!dir) {
        fossil_io_fprintf(FOSSIL_STDERR, "compare: cannot read directory '%s': %s\n",
                left, strerror(errno));
        return -1;
    }

    while ((entry = readdir(dir)) != NULL) {
        char lp[4096], rp[4096];
        if (fossil_io_cstring_compare(entry->d_name, ".") == 0 ||
            fossil_io_cstring_compare(entry->d_name, "..") == 0)
            continue;
        fossil_compare_join_path(lp, sizeof(lp), left, entry->d_name);
        fossil_compare_join_path(rp, sizeof(rp), right, entry->d_name);

        if (fossil_compare_is_directory(lp) && !fossil_compare_is_directory(rp)) {
            ++(*missing);
            ++(*different);
            if (!brief)
                fossil_io_printf("only in %s: %s\n", left, entry->d_name);
        } else if (!fossil_compare_is_directory(lp) && fossil_compare_is_directory(rp)) {
            ++(*missing);
            ++(*different);
            if (!brief)
                fossil_io_printf("only in %s: %s\n", right, entry->d_name);
        } else if (fossil_compare_is_directory(lp)) {
            if (recursive)
                fossil_compare_directory(lp, rp, recursive, ignore_case,
                                         summary, brief, different,
                                         compared, missing);
        } else {
            ++(*compared);
            if (!fossil_io_filesys_exists(rp)) {
                ++(*missing);
                ++(*different);
                if (!brief)
                    fossil_io_printf("only in %s: %s\n", left, entry->d_name);
            } else {
                size_t line = 0;
                int result = fossil_compare_files(lp, rp, ignore_case, brief, &line);
                if (result < 0)
                    return -1;
                if (result > 0)
                    ++(*different);
            }
        }
    }
    closedir(dir);

    dir = opendir(right);
    if (!dir)
        return -1;

    while ((entry = readdir(dir)) != NULL) {
        char lp[4096];
        if (fossil_io_cstring_compare(entry->d_name, ".") == 0 ||
            fossil_io_cstring_compare(entry->d_name, "..") == 0)
            continue;
        fossil_compare_join_path(lp, sizeof(lp), left, entry->d_name);
        if (!fossil_io_filesys_exists(lp)) {
            ++(*missing);
            ++(*different);
            if (!brief)
                fossil_io_printf("only in %s: %s\n", right, entry->d_name);
        }
    }
    closedir(dir);
#endif

    (void)summary;
    return 0;
}

/**
 * @brief Compare files or directories and report their differences.
 *        -h / --help shows usage; -r / --recursive compares directory contents.
 *        -i / --ignore-case ignores letter case; -s / --summary prints an overall summary.
 *        -b / --brief limits output to essential differences.
 */
int fossil_command_compare(int help, int recursive,
                           int ignore_case, int summary, int brief)
{
    if (help) {
        fossil_io_printf("{blue,bold}Usage:{reset} fossil compare [options] <file1|dir1> <file2|dir2>\n");
        fossil_io_printf("  {cyan}-r, --recursive{reset}   Compare directory contents recursively\n");
        fossil_io_printf("  {cyan}-i, --ignore-case{reset}  Ignore letter case\n");
        fossil_io_printf("  {cyan}-s, --summary{reset}      Print a summary\n");
        fossil_io_printf("  {cyan}-b, --brief{reset}        Only report that differences exist\n");
        return 0;
    }

#if defined(__GNUC__) && !defined(_WIN32)
    extern int fossil_app_argc __attribute__((weak));
    extern char **fossil_app_argv __attribute__((weak));
#define FOSSIL_COMPARE_HAS_APP_ARGS (&fossil_app_argc != NULL && &fossil_app_argv != NULL)
#else
    extern int __argc;
    extern char **__argv;
#define FOSSIL_COMPARE_HAS_APP_ARGS (__argc >= 0 && __argv != NULL)
#endif

    int app_argc;
    char **app_argv;

#if defined(__GNUC__) && !defined(_WIN32)
    if (!FOSSIL_COMPARE_HAS_APP_ARGS) {
        fossil_io_printf("compare: usage error: file or directory operands are required\n");
        return 1;
    }
    app_argc = fossil_app_argc;
    app_argv = fossil_app_argv;
#else
    app_argc = __argc;
    app_argv = __argv;
#endif

    const char *left = NULL;
    const char *right = NULL;

    for (int i = 1; i < app_argc; ++i) {
        const char *arg = app_argv[i];
        if (!arg)
            continue;
        if (arg[0] == '-')
            continue;
        if (!left)
            left = arg;
        else if (!right)
            right = arg;
    }

    if (!left || !right) {
        fossil_io_printf("compare: usage error: file or directory operands are required\n");
        return 1;
    }

    if (summary) {
        fossil_io_printf("summary: comparing %s and %s\n", left, right);
    }

    int different = 0;
    int compared = 0;
    int missing = 0;

    if (fossil_compare_is_directory(left) || fossil_compare_is_directory(right)) {
        if (!fossil_compare_is_directory(left) || !fossil_compare_is_directory(right)) {
            if (!brief)
                fossil_io_printf("only in %s: %s\n",
                       fossil_compare_is_directory(left) ? left : right,
                       fossil_compare_is_directory(left) ? right : left);
            return 1;
        }

        int result = fossil_compare_directory(left, right, recursive, ignore_case,
                                              summary, brief, &different,
                                              &compared, &missing);
        if (result < 0)
            return result;
    } else {
        ++compared;
        size_t line = 0;
        int result = fossil_compare_files(left, right, ignore_case, brief, &line);
        if (result < 0)
            return result;
        if (result > 0)
            ++different;
    }

    if (summary) {
        fossil_io_printf("summary: %d compared, %d different, %d missing\n",
               compared, different, missing);
    }

    return different > 0 ? 1 : 0;
}
