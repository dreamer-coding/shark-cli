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
#include "fossil/code/create.h"

/**
 * @brief Create new files or directories.
 *        -h / --help shows usage; -p / --parents creates missing parent directories.
 *        -T / --type selects the object type; -m / --mode specifies its permissions or mode.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef FOSSIL_FILESYS_PATHSEP
#ifdef _WIN32
#define FOSSIL_FILESYS_PATHSEP '\\'
#else
#define FOSSIL_FILESYS_PATHSEP '/'
#endif
#endif

#ifdef _WIN32
#include <direct.h>
#include <io.h>
#include <sys/stat.h>
#define fossil_mkdir(path) _mkdir(path)
#define fossil_chmod(path, value) _chmod((path), (value))
#else
#include <sys/stat.h>
#include <unistd.h>
#define fossil_mkdir(path) mkdir((path), 0777)
#define fossil_chmod(path, value) chmod((path), (value))
#endif

static void fossil_print_create_help(void)
{
    fossil_io_puts("Usage: fossil create [options] <path>");
    fossil_io_puts("  -h, --help       Show this help message");
    fossil_io_puts("  -p, --parents    Create missing parent directories");
    fossil_io_puts("  -T, --type TYPE  Object type: file or directory");
    fossil_io_puts("  -m, --mode MODE  Permissions (for example, 755 or 0755)");
}

static unsigned int fossil_parse_mode(const char *text)
{
    char *end = NULL;
    unsigned long value;

    if (text == NULL || *text == '\0')
        return 0;

    errno = 0;
    value = strtoul(text, &end, 8);
    if (errno != 0 || end == text || *end != '\0' || value > 07777UL)
        return 0;

    return (unsigned int)value;
}

static int fossil_is_path_separator(char character)
{
    return character == FOSSIL_FILESYS_PATHSEP ||
           character == '/' || character == '\\';
}

static int fossil_create_parent_directories(const char *path)
{
    char *copy;
    char *p;
    size_t length;

    if (path == NULL || *path == '\0')
        return -1;

    length = strlen(path);
    copy = (char *)malloc(length + 1);
    if (copy == NULL)
        return -1;

    memcpy(copy, path, length + 1);

    for (p = copy + 1; *p != '\0'; ++p) {
        if (fossil_is_path_separator(*p)) {
            char saved = *p;
            *p = '\0';
            if (copy[0] != '\0') {
#ifdef _WIN32
                if (!(copy[1] == ':' && copy[2] == '\0')) {
#endif
                    if (fossil_mkdir(copy) != 0 && errno != EEXIST) {
                        *p = saved;
                        free(copy);
                        return -1;
                    }
#ifdef _WIN32
                }
#endif
            }
            *p = saved;
        }
    }

    free(copy);
    return 0;
}

int fossil_command_create(int help, int parents,
                          const char *type, const char *mode)
{
    const char *path = type;
    const char *permissions_text = mode;
    int is_directory = 0;
    unsigned int permissions;

    (void)parents;

    if (help) {
        fossil_print_create_help();
        return 0;
    }

    if (type != NULL &&
        (strcmp(type, "dir") == 0 || strcmp(type, "directory") == 0)) {
        is_directory = 1;
    } else if (type != NULL &&
               (strcmp(type, "file") == 0 || strcmp(type, "regular") == 0)) {
        is_directory = 0;
    }

    if (mode != NULL && *mode != '\0' && fossil_parse_mode(mode) == 0)
        path = mode;

    if (path == NULL || *path == '\0') {
        fossil_io_printf("{red}fossil create: missing path{reset}\n");
        return -1;
    }

    if (parents && fossil_create_parent_directories(path) != 0) {
        fossil_io_printf("{red}fossil create: cannot create parent directories: %s{reset}\n",
                         strerror(errno));
        return -1;
    }

    if (is_directory) {
        if (fossil_mkdir(path) != 0 && errno != EEXIST) {
            fossil_io_printf("{red}fossil create: cannot create directory '%s': %s{reset}\n",
                             path, strerror(errno));
            return -1;
        }
    } else {
        FILE *file;
#ifdef _WIN32
        fopen_s(&file, path, "ab");
#else
        file = fopen(path, "ab");
#endif
        if (file == NULL) {
            fossil_io_printf("{red}fossil create: cannot create file '%s': %s{reset}\n",
                             path, strerror(errno));
            return -1;
        }
        fclose(file);
    }

    permissions = fossil_parse_mode(permissions_text);
    if (permissions != 0) {
#ifdef _WIN32
        (void)fossil_chmod(path,
                           (permissions & 0200U) ? _S_IWRITE : _S_IREAD);
#else
        (void)fossil_chmod(path, permissions);
#endif
    }

    return 0;
}
