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
#include "fossil/code/introspect.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#ifndef _WIN32
#include <dirent.h>
#endif

#ifdef _WIN32
#define FOSSIL_FILESYS_PATHSEP '\\'
#else
#define FOSSIL_FILESYS_PATHSEP '/'
#endif

/**
 * @brief Print usage information for the introspect command.
 */
static void fossil_introspect_help(void)
{
    fossil_io_printf("{bold}Usage:{reset} fossil introspect [options] <path>\n\n");
    fossil_io_printf("{bold}Options:{reset}\n");
    fossil_io_printf("  {cyan}-h, --help{reset}       Show this help message\n");
    fossil_io_printf("  {cyan}-H, --head{reset}       Show the first region of a file\n");
    fossil_io_printf("  {cyan}-T, --tail{reset}       Show the last region of a file\n");
    fossil_io_printf("  {cyan}-c, --count{reset}      Count lines, words, and bytes\n");
    fossil_io_printf("  {cyan}-s, --size{reset}       Show file size\n");
    fossil_io_printf("  {cyan}-t, --time{reset}       Show timestamp information\n");
    fossil_io_printf("  {cyan}-y, --type{reset}       Identify the object type\n");
    fossil_io_printf("  {cyan}-f, --find TEXT{reset}  Search for matching content\n");
    fossil_io_printf("  {cyan}-m, --meta{reset}       Show metadata\n");
}

static int fossil_introspect_is_directory(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0 && (st.st_mode & S_IFDIR) != 0;
}

static int fossil_introspect_is_regular(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0 && (st.st_mode & S_IFREG) != 0;
}

static void fossil_introspect_print_time(time_t value)
{
    char buffer[64];
#if defined(_WIN32)
    struct tm tm_value;
    if (localtime_s(&tm_value, &value) == 0) {
        strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &tm_value);
    } else {
        fossil_io_snprintf(buffer, sizeof(buffer), "unknown");
    }
#else
    struct tm *tm_value = localtime(&value);
    if (tm_value) {
        strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", tm_value);
    } else {
        fossil_io_snprintf(buffer, sizeof(buffer), "unknown");
    }
#endif
    fossil_io_printf("{green}%s{reset}", buffer);
}

static void fossil_introspect_type(const char *path)
{
    struct stat st;
    if (stat(path, &st) != 0) {
        fossil_io_printf("{yellow}type:{reset} unknown\n");
        return;
    }

    if (st.st_mode & S_IFDIR)
        fossil_io_printf("{yellow}type:{reset} directory\n");
    else if (st.st_mode & S_IFREG) {
        FILE *fp = fopen(path, "rb");
        unsigned char buffer[256];
        size_t n;
        int binary = 0;

        if (fp) {
            n = fread(buffer, 1, sizeof(buffer), fp);
            fclose(fp);
            for (size_t i = 0; i < n; ++i) {
                if (buffer[i] == 0 || (buffer[i] < 32 && !isspace(buffer[i]))) {
                    binary = 1;
                    break;
                }
            }
        }
        fossil_io_printf("{yellow}type:{reset} %s file\n", binary ? "binary" : "text");
    } else {
        fossil_io_printf("{yellow}type:{reset} special/unknown\n");
    }
}

static void fossil_introspect_meta(const char *path)
{
    struct stat st;
    if (stat(path, &st) != 0) {
        fossil_io_printf("{yellow}metadata:{reset} unavailable\n");
        return;
    }

    fossil_io_printf("{bold}{yellow}metadata:{reset}\n");
    fossil_io_printf("  {cyan}mode:{reset} %o\n", (unsigned int)(st.st_mode & 0777));
    fossil_io_printf("  {cyan}links:{reset} %llu\n", (unsigned long long)st.st_nlink);
    fossil_io_printf("  {cyan}modified:{reset} ");
    fossil_introspect_print_time(st.st_mtime);
    fossil_io_putchar('\n');
}

static void fossil_introspect_list_directory(const char *path)
{
#ifdef _WIN32
    char pattern[4096];
    WIN32_FIND_DATAA data;
    HANDLE handle;

    fossil_io_snprintf(pattern, sizeof(pattern), "%s\\*", path);
    handle = FindFirstFileA(pattern, &data);
    if (handle == INVALID_HANDLE_VALUE) {
        fossil_io_printf("{red}unable to read directory:{reset} %s\n", path);
        return;
    }

    do {
        if (strcmp(data.cFileName, ".") != 0 && strcmp(data.cFileName, "..") != 0)
            fossil_io_printf("{blue}%s{reset}\n", data.cFileName);
    } while (FindNextFileA(handle, &data));
    FindClose(handle);
#else
    DIR *dir = opendir(path);
    struct dirent *entry;

    if (!dir) {
        fossil_io_printf("{red}unable to read directory:{reset} %s\n", path);
        return;
    }
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0)
            fossil_io_printf("{blue}%s{reset}\n", entry->d_name);
    }
    closedir(dir);
#endif
}

static void fossil_introspect_region(const char *path, int tail)
{
    FILE *fp = fopen(path, "rb");
    char line[4096];
    long position;

    if (!fp) {
        fossil_io_printf("{red}unable to open file:{reset} %s\n", path);
        return;
    }

    if (!tail) {
        for (int i = 0; i < 20 && fgets(line, sizeof(line), fp) != NULL; ++i)
            fossil_io_printf("%s", line);
    } else {
        fseek(fp, 0, SEEK_END);
        position = ftell(fp);
        position = position > 4096 ? position - 4096 : 0;
        fseek(fp, position, SEEK_SET);
        if (position > 0) {
            while (fgetc(fp) != '\n' && !feof(fp)) {}
        }
        while (fgets(line, sizeof(line), fp) != NULL)
            fossil_io_printf("%s", line);
    }
    fclose(fp);
}

static void fossil_introspect_find(const char *path, const char *needle)
{
    FILE *fp = fopen(path, "rb");
    char line[4096];
    unsigned long line_number = 1;

    if (!fp) {
        fossil_io_printf("{red}unable to open file:{reset} %s\n", path);
        return;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        if (strstr(line, needle) != NULL)
            fossil_io_printf("{magenta}%lu:{reset}%s", line_number, line);
        ++line_number;
    }
    fclose(fp);
}

static void fossil_introspect_counts(const char *path)
{
    FILE *fp = fopen(path, "rb");
    unsigned char buffer[4096];
    unsigned long long lines = 0, words = 0, bytes = 0;
    int in_word = 0;
    size_t n;

    if (!fp) {
        fossil_io_printf("{red}unable to open file:{reset} %s\n", path);
        return;
    }

    while ((n = fread(buffer, 1, sizeof(buffer), fp)) != 0) {
        bytes += (unsigned long long)n;
        for (size_t i = 0; i < n; ++i) {
            unsigned char c = buffer[i];
            if (c == '\n') ++lines;
            if (isspace(c)) in_word = 0;
            else if (!in_word) {
                ++words;
                in_word = 1;
            }
        }
    }
    fclose(fp);

    fossil_io_printf("{cyan}lines:{reset} %llu\n", lines);
    fossil_io_printf("{cyan}words:{reset} %llu\n", words);
    fossil_io_printf("{cyan}bytes:{reset} %llu\n", bytes);
}

/**
 * @brief Perform deep inspection of a file or data entry.
 */
int fossil_command_introspect(int help, int head, int tail,
                              int count, int size, int time, int type, const char *find,
                              int meta)
{
    const char *path;
    struct stat st;

    if (help) {
        fossil_introspect_help();
        return 0;
    }

    path = fossil_app_get_arg(1);
    if (!path || path[0] == '\0') {
        fossil_io_printf("{red,bold}Error:{reset} missing path argument\n");
        fossil_introspect_help();
        return 1;
    }

    if (stat(path, &st) != 0) {
        fossil_io_printf("{red,bold}Error:{reset} cannot inspect '{cyan}%s{reset}'\n", path);
        return 1;
    }

    fossil_io_printf("{bold}path:{reset} {cyan}%s{reset}\n", path);

    if (size)
        fossil_io_printf("{cyan}size:{reset} %llu bytes\n", (unsigned long long)st.st_size);
    if (time) {
        fossil_io_printf("{cyan}created/changed:{reset} ");
        fossil_introspect_print_time(st.st_ctime);
        fossil_io_printf("\n{cyan}modified:{reset} ");
        fossil_introspect_print_time(st.st_mtime);
        fossil_io_printf("\n{cyan}accessed:{reset} ");
        fossil_introspect_print_time(st.st_atime);
        fossil_io_putchar('\n');
    }
    if (type) fossil_introspect_type(path);
    if (meta) fossil_introspect_meta(path);

    if (fossil_introspect_is_directory(path)) {
        fossil_introspect_list_directory(path);
    } else if (fossil_introspect_is_regular(path)) {
        if (count) fossil_introspect_counts(path);
        if (find && find[0] != '\0') fossil_introspect_find(path, find);
        if (head)
            fossil_introspect_region(path, 0);
        else if (tail)
            fossil_introspect_region(path, 1);
    }

    (void)head;
    (void)tail;
    (void)count;
    (void)size;
    (void)time;
    (void)type;
    (void)find;
    (void)meta;
    return 0;
}
