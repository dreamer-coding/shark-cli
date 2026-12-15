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
#include <dirent.h>
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifndef _WIN32
#include <unistd.h>
#else
#include <direct.h>
#endif

static void fossil_search_usage(void)
{
    fossil_io_puts("{bold,cyan}Usage:{reset} search "
                   "[-h|--help] [-r|--recursive] [-n|--name NAME] "
                   "[-c|--content TEXT] [-i|--ignore-case] [-T|--type TYPE] "
                   "[-s|--size SIZE] [-d|--max-depth DEPTH]");
}

static int fossil_search_tolower(int c)
{
    return tolower((unsigned char)c);
}

static int fossil_search_name_match(const char *text, const char *pattern,
                                    int ignore_case)
{
    if (!text || !pattern)
        return 0;

    while (*text && *pattern) {
        char tc = ignore_case ? (char)fossil_search_tolower(*text) : *text;
        char pc = ignore_case ? (char)fossil_search_tolower(*pattern) : *pattern;

        if (pc == '*') {
            ++pattern;
            if (!*pattern)
                return 1;
            while (*text) {
                if (fossil_search_name_match(text, pattern, ignore_case))
                    return 1;
                ++text;
            }
            return fossil_search_name_match(text, pattern, ignore_case);
        }
        if (pc == '?') {
            ++text;
            ++pattern;
        } else {
            if (tc != pc)
                return 0;
            ++text;
            ++pattern;
        }
    }

    while (*pattern == '*')
        ++pattern;
    return *text == '\0' && *pattern == '\0';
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
        return strcmp(type, "d") == 0 || strcmp(type, "dir") == 0 ||
               strcmp(type, "directory") == 0;
    return strcmp(type, "f") == 0 || strcmp(type, "file") == 0 ||
           strcmp(type, "regular") == 0;
}

static int fossil_search_content_match(const char *path,
                                       const char *needle,
                                       int ignore_case)
{
    FILE *file;
    char *data;
    char *text;
    char *found;
    long length;

    if (!needle)
        return 1;
    file = fopen(path, "rb");
    if (!file)
        return 0;
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return 0;
    }
    length = ftell(file);
    if (length < 0) {
        fclose(file);
        return 0;
    }
    rewind(file);
    data = (char *)malloc((size_t)length + 1);
    if (!data) {
        fclose(file);
        return 0;
    }
    if (length && fread(data, 1, (size_t)length, file) != (size_t)length) {
        free(data);
        fclose(file);
        return 0;
    }
    fclose(file);
    data[length] = '\0';

    if (!ignore_case)
        found = strstr(data, needle);
    else {
        size_t i;
        size_t needle_length = strlen(needle);
        text = (char *)malloc((size_t)length + 1);
        if (!text) {
            free(data);
            return 0;
        }
        for (i = 0; i < (size_t)length; ++i)
            text[i] = (char)fossil_search_tolower(data[i]);
        text[length] = '\0';
        if (needle_length) {
            char *lower = (char *)malloc(needle_length + 1);
            if (!lower) {
                free(text);
                free(data);
                return 0;
            }
            for (i = 0; i < needle_length; ++i)
                lower[i] = (char)fossil_search_tolower(needle[i]);
            lower[needle_length] = '\0';
            found = strstr(text, lower);
            free(lower);
        } else
            found = text;
        free(text);
    }
    free(data);
    return found != NULL;
}

#ifndef FOSSIL_FILESYS_PATHSEP
#ifdef _WIN32
#define FOSSIL_FILESYS_PATHSEP '\\'
#else
#define FOSSIL_FILESYS_PATHSEP '/'
#endif
#endif

static char *fossil_search_join(const char *directory, const char *name)
{
    size_t dl = strlen(directory);
    size_t nl = strlen(name);
    int slash = dl > 0 && directory[dl - 1] != '/' &&
                directory[dl - 1] != '\\';
    char *path = (char *)malloc(dl + (slash ? 1 : 0) + nl + 1);
    if (!path)
        return NULL;
    memcpy(path, directory, dl);
    if (slash)
        path[dl++] = FOSSIL_FILESYS_PATHSEP;
    memcpy(path + dl, name, nl + 1);
    return path;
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
    DIR *dir;
    struct dirent *entry;

    if (max_depth > 0 && depth > max_depth)
        return;
    dir = opendir(directory);
    if (!dir)
        return;

    while ((entry = readdir(dir)) != NULL) {
        struct stat st;
        char *path;

        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;
        path = fossil_search_join(directory, entry->d_name);
        if (!path)
            continue;
        if (stat(path, &st) != 0) {
            free(path);
            continue;
        }

        if (S_ISDIR(st.st_mode)) {
            if (fossil_search_type_match(type, 1) &&
                (!name || fossil_search_name_match(entry->d_name, name, ignore_case)) &&
                !content && fossil_search_size_match(size,
                                                     (unsigned long long)st.st_size)) {
                puts(path);
            }
            if (recursive && (max_depth <= 0 || depth < max_depth))
                fossil_search_directory(path, recursive, name, content, ignore_case,
                                        type, size, max_depth, depth + 1);
        } else if (S_ISREG(st.st_mode)) {
            if (fossil_search_type_match(type, 0) &&
                (!name || fossil_search_name_match(entry->d_name, name, ignore_case)) &&
                fossil_search_size_match(size,
                                         (unsigned long long)st.st_size) &&
                fossil_search_content_match(path, content, ignore_case)) {
                puts(path);
            }
        }
        free(path);
    }
    closedir(dir);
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
        fossil_search_usage();
        return 0;
    }

    fossil_search_directory(".", recursive, name, content, ignore_case,
                            type, size, max_depth, 0);
    return 0;
}
