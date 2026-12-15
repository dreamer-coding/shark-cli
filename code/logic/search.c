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
#include "fossil/code/search.h"

#include <ctype.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static int fossil_search_tolower(int c)
{
    return tolower((unsigned char)c);
}

static int fossil_search_name_match(const char *text, const char *pattern,
                                    int ignore_case)
{
    fossil_io_regex_t *regex;
    const char *options[] = { "icase", NULL };

    if (!text || !pattern)
        return 0;
    regex = fossil_io_regex_compile(pattern,
                                    ignore_case ? options : NULL, NULL);
    if (!regex)
        return 0;
    {
        int matched = fossil_io_regex_match(regex, text, NULL) > 0;
        fossil_io_regex_free(regex);
        return matched;
    }
}

static unsigned long long fossil_search_parse_size(const char *spec,
                                                    char *relation)
{
    unsigned long long value = 0;
    char *end;

    if (!spec)
        return 0;
    *relation = '=';
    if (*spec == '+' || *spec == '-') {
        *relation = *spec++;
    } else if (*spec == '>') {
        *relation = '>';
        ++spec;
        if (*spec == '=')
            ++spec;
    } else if (*spec == '<') {
        *relation = '<';
        ++spec;
        if (*spec == '=')
            ++spec;
    }

    value = strtoull(spec, &end, 10);
    if (end && *end) {
        unsigned long long unit = 1;
        char suffix = (char)fossil_search_tolower(*end);
        if (suffix == 'k') unit = 1024ULL;
        else if (suffix == 'm') unit = 1024ULL * 1024ULL;
        else if (suffix == 'g') unit = 1024ULL * 1024ULL * 1024ULL;
        else if (suffix == 't') unit = 1024ULL * 1024ULL * 1024ULL * 1024ULL;
        value *= unit;
    }
    return value;
}

static int fossil_search_size_match(const char *spec,
                                    unsigned long long size)
{
    char relation;
    unsigned long long wanted;

    if (!spec || !*spec)
        return 1;
    wanted = fossil_search_parse_size(spec, &relation);
    if (relation == '+')
        return size >= wanted;
    if (relation == '-')
        return size <= wanted;
    if (relation == '>')
        return size > wanted;
    if (relation == '<')
        return size < wanted;
    return size == wanted;
}

static int fossil_search_type_match(const char *type, int is_directory)
{
    if (!type || !*type)
        return 1;
    if (is_directory)
        return fossil_io_cstring_iequals(type, "d") ||
               fossil_io_cstring_iequals(type, "dir") ||
               fossil_io_cstring_iequals(type, "directory");
    return fossil_io_cstring_iequals(type, "f") ||
           fossil_io_cstring_iequals(type, "file") ||
           fossil_io_cstring_iequals(type, "regular");
}

static int fossil_search_content_match(const char *path,
                                       const char *needle,
                                       int ignore_case)
{
    fossil_io_filesys_file_t file;
    fossil_io_regex_t *regex;
    char *buffer;
    size_t length = 0;
    size_t capacity = 4096;
    int result = 0;
    const char *options[] = { "icase", NULL };

    if (!needle || !*needle)
        return 1;
    regex = fossil_io_regex_compile(needle,
                                    ignore_case ? options : NULL, NULL);
    if (!regex)
        return 0;
    buffer = (char *)fossil_sys_memory_alloc(capacity + 1);
    if (!buffer) {
        fossil_io_regex_free(regex);
        return 0;
    }

    memset(&file, 0, sizeof(file));
    if (fossil_io_filesys_file_open(&file, path, "rb") != 0) {
        fossil_sys_memory_free(buffer);
        fossil_io_regex_free(regex);
        return 0;
    }
    for (;;) {
        size_t bytes;
        if (capacity - length < 4096) {
            size_t new_capacity;
            char *larger;
            if (capacity > SIZE_MAX / 2)
                break;
            new_capacity = capacity * 2;
            larger = (char *)fossil_sys_memory_realloc(buffer,
                                                        new_capacity + 1);
            if (!larger)
                break;
            buffer = larger;
            capacity = new_capacity;
        }
        bytes = fossil_io_filesys_file_read(&file, buffer + length, 1, 4096);
        length += bytes;
        if (bytes < 4096)
            break;
    }
    fossil_io_filesys_file_close(&file);
    buffer[length] = '\0';
    result = fossil_io_regex_match(regex, buffer, NULL) > 0;

    fossil_sys_memory_free(buffer);
    fossil_io_regex_free(regex);
    return result;
}

static void fossil_search_directory(const char *directory,
                                    int recursive,
                                    const char *name,
                                    const char *content,
                                    int ignore_case,
                                    const char *type,
                                    const char *size,
                                    int max_depth,
                                    int depth)
{
    fossil_io_filesys_obj_t *entries;
    size_t capacity = 64;
    size_t count = 0;
    size_t i;

    if (max_depth > 0 && depth > max_depth)
        return;
    entries = (fossil_io_filesys_obj_t *)fossil_sys_memory_alloc(capacity * sizeof(*entries));
    if (!entries)
        return;
    for (;;) {
        int32_t result;
        count = 0;
        result = fossil_io_filesys_dir_list(directory, entries, capacity, &count);
        if (result != 0)
            break;
        if (count < capacity)
            break;
        if (capacity > SIZE_MAX / (2 * sizeof(*entries)))
            break;
        capacity *= 2;
        {
            fossil_io_filesys_obj_t *larger =
                (fossil_io_filesys_obj_t *)fossil_sys_memory_realloc(entries,
                                                   capacity * sizeof(*entries));
            if (!larger)
                break;
            entries = larger;
        }
    }

    for (i = 0; i < count; ++i) {
        fossil_io_filesys_obj_t *entry = &entries[i];
        char entry_name[FOSSIL_FILESYS_MAX_PATH];
        int is_directory = entry->type == FOSSIL_FILESYS_TYPE_DIR;
        int is_file = entry->type == FOSSIL_FILESYS_TYPE_FILE;

        if (!entry->path[0] ||
            fossil_io_filesys_basename(entry->path, entry_name,
                                       sizeof(entry_name)) != 0)
            continue;

        if (is_directory) {
            if (fossil_search_type_match(type, 1) &&
                (!name || fossil_search_name_match(entry_name, name, ignore_case)) &&
                !content && fossil_search_size_match(size,
                                                     (unsigned long long)entry->size)) {
                fossil_io_puts(entry->path);
            }
            if (recursive && (max_depth <= 0 || depth < max_depth))
                fossil_search_directory(entry->path, recursive, name, content,
                                        ignore_case, type, size, max_depth,
                                        depth + 1);
        } else if (is_file && fossil_search_type_match(type, 0) &&
                   (!name || fossil_search_name_match(entry_name, name, ignore_case)) &&
                   fossil_search_size_match(size,
                                            (unsigned long long)entry->size) &&
                   fossil_search_content_match(entry->path, content, ignore_case)) {
            fossil_io_puts(entry->path);
        }
    }
    fossil_sys_memory_free(entries);
}

/**
 * @brief Search for files or directories by name or content.
 *        -h / --help shows usage; -r / --recursive searches subdirectories.
 *        -n / --name and -c / --content specify name and content criteria.
 *        -i / --ignore-case makes matching case-insensitive; -T / --type filters object type.
 *        -s / --size filters by size; -d / --max-depth limits search depth.
 */
int fossil_command_search(int help, int recursive,
                          const char *name, const char *content, int ignore_case,
                          const char *type, const char *size, int max_depth)
{
    if (help) {
        fossil_io_printf("{blue,bold}Usage:{reset} fossil search [options]\n");
        fossil_io_printf("  {cyan}-h, --help{reset}              Show this help\n");
        fossil_io_printf("  {cyan}-r, --recursive{reset}         Search subdirectories\n");
        fossil_io_printf("  {cyan}-n, --name NAME{reset}         Filter names using a regular expression\n");
        fossil_io_printf("  {cyan}-c, --content TEXT{reset}      Filter file content using a regular expression\n");
        fossil_io_printf("  {cyan}-i, --ignore-case{reset}       Match names and content case-insensitively\n");
        fossil_io_printf("  {cyan}-T, --type TYPE{reset}         Filter by file or dir\n");
        fossil_io_printf("  {cyan}-s, --size SIZE{reset}         Filter by size\n");
        fossil_io_printf("  {cyan}-d, --max-depth DEPTH{reset}   Limit recursive search depth\n");
        return 0;
    }

    fossil_search_directory(".", recursive, name, content, ignore_case,
                            type, size, max_depth, 0);
    return 0;
}
