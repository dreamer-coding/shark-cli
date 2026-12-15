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

/**
 * @brief Print usage information for the introspect command.
 */
static void fossil_introspect_help(void)
{
    fossil_io_printf("{blue,bold}Usage:{reset} fossil introspect [options] <path>\n\n");
    fossil_io_printf("{blue,bold}Options:{reset}\n");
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

static const char *fossil_introspect_resolve_path(void)
{
    int positional_only = 0;

    for (int i = 1; i < 128; ++i) {
        const char *arg = fossil_io_args_get(i);
        if (!arg || arg[0] == '\0')
            break;

        if (!positional_only && strcmp(arg, "--") == 0) {
            positional_only = 1;
            continue;
        }

        if (!positional_only && arg[0] == '-') {
            if (strcmp(arg, "-f") == 0 || strcmp(arg, "--find") == 0) {
                ++i;
            }
            continue;
        }

        return arg;
    }

    return NULL;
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
    fossil_io_filesys_obj_t obj;
    if (fossil_io_filesys_stat(path, &obj) != 0) {
        fossil_io_printf("{yellow}type:{reset} unknown\n");
        return;
    }

    if (obj.type == FOSSIL_FILESYS_TYPE_DIR)
        fossil_io_printf("{yellow}type:{reset} directory\n");
    else if (obj.type == FOSSIL_FILESYS_TYPE_FILE) {
        fossil_io_filesys_file_t file;
        unsigned char buffer[256];
        size_t n = 0;
        int binary = 0;

        if (fossil_io_filesys_file_open(&file, path, "rb") == 0) {
            n = fossil_io_filesys_file_read(&file, buffer, 1, sizeof(buffer));
            fossil_io_filesys_file_close(&file);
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
    fossil_io_filesys_obj_t obj;
    if (fossil_io_filesys_stat(path, &obj) != 0) {
        fossil_io_printf("{yellow}metadata:{reset} unavailable\n");
        return;
    }

    fossil_io_printf("{bold}{yellow}metadata:{reset}\n");
    fossil_io_printf("  {cyan}mode:{reset} %o\n", (unsigned int)obj.mode);
    fossil_io_printf("  {cyan}size:{reset} %llu bytes\n", (unsigned long long)obj.size);
    fossil_io_printf("  {cyan}modified:{reset} ");
    fossil_introspect_print_time(obj.modified_at);
    fossil_io_putchar('\n');
}

static int fossil_introspect_print_entry(const fossil_io_filesys_obj_t *entry, void *user_data)
{
    (void)user_data;
    fossil_io_printf("{blue}%s{reset}\n", entry->path);
    return 0;
}

static void fossil_introspect_list_directory(const char *path)
{
    if (fossil_io_filesys_dir_walk(path, fossil_introspect_print_entry, NULL) != 0)
        fossil_io_printf("{red}unable to read directory:{reset} %s\n", path);
}

static void fossil_introspect_region(const char *path, int tail)
{
    fossil_io_filesys_file_t file;
    unsigned char buffer[4096];
    size_t n;
    size_t lines = 0;

    if (fossil_io_filesys_file_open(&file, path, "rb") != 0) {
        fossil_io_printf("{red}unable to open file:{reset} %s\n", path);
        return;
    }

    if (tail) {
        int64_t end = fossil_io_filesys_file_tell(&file);
        if (fossil_io_filesys_file_seek(&file, 0, SEEK_END) == 0)
            end = fossil_io_filesys_file_tell(&file);
        if (end > 4096) {
            fossil_io_filesys_file_seek(&file, end - 4096, SEEK_SET);
            do {
                n = fossil_io_filesys_file_read(&file, buffer, 1, 1);
            } while (n && buffer[0] != '\n');
        }
    }

    while ((n = fossil_io_filesys_file_read(&file, buffer, 1, sizeof(buffer))) != 0) {
        for (size_t i = 0; i < n; ++i) {
            fossil_io_putchar(buffer[i]);
            if (buffer[i] == '\n' && ++lines >= 20 && !tail) {
                fossil_io_filesys_file_close(&file);
                return;
            }
        }
    }
    fossil_io_filesys_file_close(&file);
}

static void fossil_introspect_find(const char *path, const char *needle)
{
    fossil_io_filesys_file_t file;
    char line[4096];
    size_t used = 0;
    size_t n;
    unsigned char buffer[4096];
    unsigned long line_number = 1;

    if (fossil_io_filesys_file_open(&file, path, "rb") != 0) {
        fossil_io_printf("{red}unable to open file:{reset} %s\n", path);
        return;
    }

    while ((n = fossil_io_filesys_file_read(&file, buffer, 1, sizeof(buffer))) != 0) {
        for (size_t i = 0; i < n; ++i) {
            if (used == sizeof(line) - 1 || buffer[i] == '\n') {
                line[used] = '\0';
                if (fossil_io_cstring_contains(line, needle))
                    fossil_io_printf("{magenta}%lu:{reset}%s", line_number, line);
                if (used == 0 || line[used - 1] != '\n')
                    fossil_io_putchar('\n');
                ++line_number;
                used = 0;
            }
            if (buffer[i] != '\n' && used < sizeof(line) - 1)
                line[used++] = (char)buffer[i];
            else if (buffer[i] == '\n' && used < sizeof(line) - 1)
                line[used++] = '\n';
        }
    }
    if (used) {
        line[used] = '\0';
        if (fossil_io_cstring_contains(line, needle))
            fossil_io_printf("{magenta}%lu:{reset}%s\n", line_number, line);
    }
    fossil_io_filesys_file_close(&file);
}

static void fossil_introspect_counts(const char *path)
{
    fossil_io_filesys_file_t file;
    unsigned char buffer[4096];
    unsigned long long lines = 0, words = 0, bytes = 0;
    int in_word = 0;
    size_t n;

    if (fossil_io_filesys_file_open(&file, path, "rb") != 0) {
        fossil_io_printf("{red}unable to open file:{reset} %s\n", path);
        return;
    }

    while ((n = fossil_io_filesys_file_read(&file, buffer, 1, sizeof(buffer))) != 0) {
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
    fossil_io_filesys_file_close(&file);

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
    fossil_io_filesys_obj_t obj;

    if (help) {
        fossil_introspect_help();
        return 0;
    }

    path = fossil_introspect_resolve_path();
    if (!path || path[0] == '\0') {
        fossil_io_printf("{red,bold}Error:{reset} missing path argument\n");
        fossil_introspect_help();
        return 1;
    }

    if (fossil_io_filesys_stat(path, &obj) != 0) {
        fossil_io_printf("{red,bold}Error:{reset} cannot inspect '{cyan}%s{reset}'\n", path);
        return 1;
    }

    fossil_io_printf("{bold}path:{reset} {cyan}%s{reset}\n", path);

    if (size)
        fossil_io_printf("{cyan}size:{reset} %llu bytes\n", (unsigned long long)obj.size);
    if (time) {
        fossil_io_printf("{cyan}created/changed:{reset} ");
        fossil_introspect_print_time(obj.created_at);
        fossil_io_printf("\n{cyan}modified:{reset} ");
        fossil_introspect_print_time(obj.modified_at);
        fossil_io_printf("\n{cyan}accessed:{reset} ");
        fossil_introspect_print_time(obj.accessed_at);
        fossil_io_putchar('\n');
    }
    if (type) fossil_introspect_type(path);
    if (meta) fossil_introspect_meta(path);

    if (obj.type == FOSSIL_FILESYS_TYPE_DIR) {
        fossil_introspect_list_directory(path);
    } else if (obj.type == FOSSIL_FILESYS_TYPE_FILE) {
        if (count) fossil_introspect_counts(path);
        if (find && find[0] != '\0') fossil_introspect_find(path, find);
        if (head)
            fossil_introspect_region(path, 0);
        else if (tail)
            fossil_introspect_region(path, 1);
    }

    return 0;
}
