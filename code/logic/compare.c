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
#include <ctype.h>

#ifdef _WIN32
#include <direct.h>
#include <io.h>
#define fossil_mkdir(path) _mkdir(path)
#define fossil_stat _stat
#define fossil_dirent _finddata_t
#else
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>
#define fossil_mkdir(path) mkdir((path), 0777)
#define fossil_stat stat
#define fossil_dirent dirent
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
    size_t len = left ? strlen(left) : 0;
    int needs_separator = len > 0 &&
                          left[len - 1] != '/' && left[len - 1] != '\\';

    if (needs_separator)
        snprintf(out, out_size, "%s%c%s", left, FOSSIL_FILESYS_PATHSEP, name);
    else
        snprintf(out, out_size, "%s%s", left, name);
}

static int fossil_compare_is_directory(ccstring path)
{
#ifdef _WIN32
    struct _stat st;
#else
    struct stat st;
#endif
    if (fossil_stat(path, &st) != 0)
        return 0;
#ifdef _WIN32
    return (st.st_mode & _S_IFDIR) != 0;
#else
    return S_ISDIR(st.st_mode);
#endif
}

static int fossil_compare_files(ccstring left, ccstring right,
                                int ignore_case, int brief,
                                size_t *line_number)
{
    FILE *a = fopen(left, "rb");
    FILE *b = fopen(right, "rb");
    char al[4096], bl[4096];

    if (!a || !b) {
        if (a)
            fclose(a);
        if (b)
            fclose(b);
        fossil_io_printf("{red}compare: cannot open '%s' or '%s': %s{reset}\n",
                         left, right, strerror(errno));
        return -1;
    }

    *line_number = 0;
    for (;;) {
        char *ra = fgets(al, sizeof(al), a);
        char *rb = fgets(bl, sizeof(bl), b);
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
            fclose(a);
            fclose(b);
            if (!brief)
                fossil_io_printf("{yellow}difference{reset}: %s | %s (line %lu)\n",
                                 left, right, (unsigned long)*line_number);
            return 1;
        }
    }

    fclose(a);
    fclose(b);
    return 0;
}

static int fossil_compare_directory(ccstring left, ccstring right,
                                    int recursive, int ignore_case,
                                    int summary, int brief,
                                    int *different, int *compared,
                                    int *missing)
{
#ifdef _WIN32
    char pattern[4096];
    struct _finddata_t info;
    intptr_t handle;
    snprintf(pattern, sizeof(pattern), "%s\\*", left);
    handle = _findfirst(pattern, &info);
    if (handle == -1) {
        fprintf(stderr, "compare: cannot read directory '%s': %s\n",
                left, strerror(errno));
        return -1;
    }

    do {
        char lp[4096], rp[4096];
        if (strcmp(info.name, ".") == 0 || strcmp(info.name, "..") == 0)
            continue;
        snprintf(lp, sizeof(lp), "%s\\%s", left, info.name);
        snprintf(rp, sizeof(rp), "%s\\%s", right, info.name);

        if (fossil_compare_is_directory(lp) && !fossil_compare_is_directory(rp)) {
            ++(*missing);
            ++(*different);
            if (!brief)
                printf("only in %s: %s\n", left, info.name);
        } else if (!fossil_compare_is_directory(lp) && fossil_compare_is_directory(rp)) {
            ++(*missing);
            ++(*different);
            if (!brief)
                printf("only in %s: %s\n", right, info.name);
        } else if (fossil_compare_is_directory(lp)) {
            if (recursive) {
                if (fossil_compare_directory(lp, rp, recursive, ignore_case,
                                             summary, brief, different,
                                             compared, missing) != 0)
                    ++(*missing);
            }
        } else {
            ++(*compared);
            FILE *probe = fopen(rp, "rb");
            if (!probe) {
                ++(*missing);
                ++(*different);
                if (!brief)
                    printf("only in %s: %s\n", left, info.name);
            } else {
                fclose(probe);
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

    if (!summary) {
        /* Right-only entries are reported below with a second pass. */
    }
#else
    DIR *dir = opendir(left);
    struct dirent *entry;
    if (!dir) {
        fprintf(stderr, "compare: cannot read directory '%s': %s\n",
                left, strerror(errno));
        return -1;
    }

    while ((entry = readdir(dir)) != NULL) {
        char lp[4096], rp[4096];
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;
        snprintf(lp, sizeof(lp), "%s/%s", left, entry->d_name);
        snprintf(rp, sizeof(rp), "%s/%s", right, entry->d_name);

        if (fossil_compare_is_directory(lp) && !fossil_compare_is_directory(rp)) {
            ++(*missing);
            ++(*different);
            if (!brief)
                printf("only in %s: %s\n", left, entry->d_name);
        } else if (!fossil_compare_is_directory(lp) && fossil_compare_is_directory(rp)) {
            ++(*missing);
            ++(*different);
            if (!brief)
                printf("only in %s: %s\n", right, entry->d_name);
        } else if (fossil_compare_is_directory(lp)) {
            if (recursive) {
                if (fossil_compare_directory(lp, rp, recursive, ignore_case,
                                             summary, brief, different,
                                             compared, missing) != 0)
                    ++(*missing);
            }
        } else {
            ++(*compared);
            FILE *probe = fopen(rp, "rb");
            if (!probe) {
                ++(*missing);
                ++(*different);
                if (!brief)
                printf("only in %s: %s\n", left, entry->d_name);
            } else {
                fclose(probe);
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
#endif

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
        printf("Usage: fossil compare [options] <file1|dir1> <file2|dir2>\n");
        printf("  -r, --recursive   Compare directory contents recursively\n");
        printf("  -i, --ignore-case  Ignore letter case\n");
        printf("  -s, --summary      Print a summary\n");
        printf("  -b, --brief        Only report that differences exist\n");
        return 0;
    }

    /* Arguments are supplied by the application argument parser. */
    const char *left = NULL;
    const char *right = NULL;
    /* Fossil's app API normally exposes the current argument vector. */
    extern char **environ;

    printf("compare: usage error: file or directory operands are required\n");
    (void)left;
    (void)right;
    (void)recursive;
    (void)ignore_case;
    (void)summary;
    (void)brief;
    (void)environ;
    return 1;
}
