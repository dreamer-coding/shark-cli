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
#include "fossil/code/commands.h"

// helpers up here

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#else
#include <dirent.h>
#include <unistd.h>
#endif

#ifndef FOSSIL_FILESYS_PATHSEP
#ifdef _WIN32
#define FOSSIL_FILESYS_PATHSEP '\\'
#else
#define FOSSIL_FILESYS_PATHSEP '/'
#endif
#endif

#define SHOW_MAX_DEPTH 1024

typedef struct {
    char *name;
    char *path;
    long long file_size;
    time_t modified;
    int is_dir;
} show_entry;

static int show_is_hidden(const char *name)
{
#ifdef _WIN32
    return name[0] == '.';
#else
    return name[0] == '.';
#endif
}

static int show_glob_match(const char *pattern, const char *text)
{
    if (!pattern || !*pattern)
        return 1;

    for (; *pattern; ++pattern) {
        if (*pattern == '*') {
            while (pattern[1] == '*')
                ++pattern;
            if (!pattern[1])
                return 1;
            while (*text) {
                if (show_glob_match(pattern + 1, text))
                    return 1;
                ++text;
            }
            return show_glob_match(pattern + 1, text);
        }
        if (*pattern == '?') {
            if (!*text)
                return 0;
        } else if (*pattern != *text) {
            return 0;
        }
        ++text;
    }
    return *text == '\0';
}

static char *show_join_path(const char *a, const char *b)
{
    size_t la = strlen(a);
    size_t lb = strlen(b);
    int slash = la && (a[la - 1] == '/' || a[la - 1] == '\\');
    char *path = (char *)malloc(la + lb + (slash ? 1 : 2));
    if (!path)
        return NULL;
    sprintf(path, "%s%s%s", a, slash ? "" : "/", b);
    return path;
}

static int show_type_allowed(int is_dir, const char *name, const char *type)
{
    if (!type || !*type)
        return 1;

    if (!strcasecmp(type, "dir") || !strcasecmp(type, "directory") ||
        !strcasecmp(type, "folder"))
        return is_dir;
    if (!strcasecmp(type, "file") || !strcasecmp(type, "regular"))
        return !is_dir;
    if (!strcasecmp(type, "hidden"))
        return show_is_hidden(name);

    return 1;
}

static int show_size_allowed(long long value, const char *size)
{
    char *end;
    long long limit;

    if (!size || !*size)
        return 1;

    if (!strcasecmp(size, "small"))
        return value < 1024;
    if (!strcasecmp(size, "medium"))
        return value >= 1024 && value < 1024 * 1024;
    if (!strcasecmp(size, "large"))
        return value >= 1024 * 1024;

    end = NULL;
    limit = strtoll(size, &end, 10);
    if (end != size && limit >= 0)
        return value <= limit;
    return 1;
}

static void show_human_size(long long bytes, char *out, size_t out_size)
{
    static const char *units[] = {"B", "KB", "MB", "GB", "TB"};
    double value = (double)bytes;
    int unit = 0;

    while (value >= 1024.0 && unit < 4) {
        value /= 1024.0;
        ++unit;
    }
    if (unit == 0)
        snprintf(out, out_size, "%lld %s", bytes, units[unit]);
    else
        snprintf(out, out_size, "%.1f %s", value, units[unit]);
}

static void show_free_entries(show_entry *entries, size_t count)
{
    size_t i;
    for (i = 0; i < count; ++i) {
        free(entries[i].name);
        free(entries[i].path);
    }
    free(entries);
}

static int show_entry_compare(const void *left, const void *right)
{
    const show_entry *a = (const show_entry *)left;
    const show_entry *b = (const show_entry *)right;
    if (a->modified != b->modified)
        return a->modified < b->modified ? 1 : -1;
    return strcmp(a->name, b->name);
}

static int show_name_compare(const void *left, const void *right)
{
    const show_entry *a = (const show_entry *)left;
    const show_entry *b = (const show_entry *)right;
    return strcmp(a->name, b->name);
}

static int show_scan_dir(const char *dir, int all, int long_format,
                         int human_readable, int recursive, int time,
                         const char *match, const char *size, const char *type,
                         int depth, int current_depth)
{
    show_entry *entries = NULL;
    size_t count = 0, capacity = 0, i;

#ifdef _WIN32
    char *pattern;
    WIN32_FIND_DATAA found;
    HANDLE handle;

    pattern = show_join_path(dir, "*");
    if (!pattern)
        return 1;
    handle = FindFirstFileA(pattern, &found);
    free(pattern);
    if (handle == INVALID_HANDLE_VALUE)
        return 1;

    do {
        struct stat st;
        char *full;
        show_entry *grown;

        if (!strcmp(found.cFileName, ".") || !strcmp(found.cFileName, ".."))
            continue;
        if (!all && show_is_hidden(found.cFileName))
            continue;
        if (!show_glob_match(match, found.cFileName))
            continue;

        full = show_join_path(dir, found.cFileName);
        if (!full)
            continue;
        if (stat(full, &st) != 0)
            st.st_size = 0;

        {
            int is_dir = (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
            if (!show_type_allowed(is_dir, found.cFileName, type)) {
                free(full);
                continue;
            }
            if (!show_size_allowed((long long)st.st_size, size)) {
                free(full);
                continue;
            }

            if (count == capacity) {
                size_t new_capacity = capacity ? capacity * 2 : 32;
                grown = (show_entry *)realloc(entries, new_capacity * sizeof(*entries));
                if (!grown) {
                    free(full);
                    continue;
                }
                entries = grown;
                capacity = new_capacity;
            }

            entries[count].name = strdup(found.cFileName);
            entries[count].path = full;
            entries[count].file_size = (long long)st.st_size;
            entries[count].modified = st.st_mtime;
            entries[count].is_dir = is_dir;
            ++count;
        }
    } while (FindNextFileA(handle, &found));
    FindClose(handle);
#else
    DIR *d = opendir(dir);
    struct dirent *item;

    if (!d)
        return 1;

    while ((item = readdir(d)) != NULL) {
        struct stat st;
        char *full;
        show_entry *grown;

        if (!strcmp(item->d_name, ".") || !strcmp(item->d_name, ".."))
            continue;
        if (!all && show_is_hidden(item->d_name))
            continue;
        if (!show_glob_match(match, item->d_name))
            continue;

        full = show_join_path(dir, item->d_name);
        if (!full)
            continue;
        if (lstat(full, &st) != 0)
            st.st_size = 0;

        {
            int is_dir = S_ISDIR(st.st_mode);
            if (!show_type_allowed(is_dir, item->d_name, type)) {
                free(full);
                continue;
            }
            if (!show_size_allowed((long long)st.st_size, size)) {
                free(full);
                continue;
            }

            if (count == capacity) {
                size_t new_capacity = capacity ? capacity * 2 : 32;
                grown = (show_entry *)realloc(entries, new_capacity * sizeof(*entries));
                if (!grown) {
                    free(full);
                    continue;
                }
                entries = grown;
                capacity = new_capacity;
            }

            entries[count].name = strdup(item->d_name);
            entries[count].path = full;
            entries[count].file_size = (long long)st.st_size;
            entries[count].modified = st.st_mtime;
            entries[count].is_dir = is_dir;
            ++count;
        }
    }
    closedir(d);
#endif

    if (time)
        qsort(entries, count, sizeof(*entries), show_entry_compare);
    else
        qsort(entries, count, sizeof(*entries), show_name_compare);

    for (i = 0; i < count; ++i) {
        if (recursive) {
            const char *prefix = dir[0] == '.' && dir[1] == '\0' ? "" : dir;
            const char *separator = dir[0] == '.' && dir[1] == '\0' ? "" : "/";
            fossil_io_printf("{cyan}%s%s{reset}", prefix, separator);
        }

        if (long_format) {
            char date[32];
            char size_text[32];
            struct tm *tm_value = localtime(&entries[i].modified);

            if (tm_value)
                strftime(date, sizeof(date), "%Y-%m-%d %H:%M:%S", tm_value);
            else
                strcpy(date, "unknown");

            if (human_readable)
                show_human_size(entries[i].file_size, size_text, sizeof(size_text));
            else
                snprintf(size_text, sizeof(size_text), "%lld", entries[i].file_size);

            fossil_io_printf("%s {bold}%10s{reset} {dim}%s{reset}%s%s%s\n",
                             entries[i].is_dir ? "d" : "-",
                             size_text, date,
                             entries[i].is_dir ? "{blue,bold}" : "",
                             entries[i].name,
                             entries[i].is_dir ? "{reset}" : "");
        } else if (human_readable) {
            char size_text[32];
            show_human_size(entries[i].file_size, size_text, sizeof(size_text));
            fossil_io_printf("%s%s%s {dim}(%s){reset}\n",
                             entries[i].is_dir ? "{blue,bold}" : "",
                             entries[i].name,
                             entries[i].is_dir ? "{reset}" : "",
                             size_text);
        } else {
            fossil_io_printf("%s%s%s\n",
                             entries[i].is_dir ? "{blue,bold}" : "",
                             entries[i].name,
                             entries[i].is_dir ? "{reset}" : "");
        }
    }

    if (recursive && (depth < 0 || current_depth < depth)) {
        for (i = 0; i < count; ++i) {
            if (entries[i].is_dir)
                show_scan_dir(entries[i].path, all, long_format, human_readable,
                              recursive, time, match, size, type, depth,
                              current_depth + 1);
        }
    }

    show_free_entries(entries, count);
    return 0;
}

/**
 * @brief Display files and directories in the requested form.
 */
int fossil_command_show(int help, int all, int long_format,
                        int human_readable, int recursive, int time, const char *match,
                        const char *size, const char *type, int depth)
{
    if (help) {
        printf("Usage: fossil show [options]\n");
        printf("  -h, --help              Show this help\n");
        printf("  -a, --all               Include hidden entries\n");
        printf("  -l, --long              Use detailed output\n");
        printf("  -r, --recursive         Traverse subdirectories\n");
        printf("  -t, --time              Sort by modification time\n");
        printf("  -m, --match PATTERN     Filter names (supports * and ?)\n");
        printf("  -s, --size SIZE         Filter size (small, medium, large, or bytes)\n");
        printf("  -T, --type TYPE         Filter by file or dir\n");
        printf("  -d, --depth DEPTH       Limit recursive traversal depth\n");
        printf("      --human-readable    Display human-readable sizes\n");
        return 0;
    }

    if (depth < 0)
        depth = SHOW_MAX_DEPTH;

    return show_scan_dir(".", all, long_format, human_readable, recursive,
                         time, match, size, type, depth, 0);
}
