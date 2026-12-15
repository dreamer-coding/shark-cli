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
#include "fossil/code/undo.h"

#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* Use the filesystem abstraction for cross-platform file operations. */
static int undo_copy_file(const char *source, const char *destination)
{
    if (!source || !destination)
        return -1;

    return fossil_io_filesys_copy(source, destination, false);
}

static int undo_move_file(const char *source, const char *destination)
{
    if (!source || !destination)
        return -1;

    return fossil_io_filesys_move(source, destination);
}

static void undo_trim(char *text)
{
    char *start;
    char *end;

    if (!text)
        return;

    start = text;
    while (*start && isspace((unsigned char)*start))
        ++start;
    if (start != text)
        memmove(text, start, strlen(start) + 1);

    end = text + strlen(text);
    while (end > text && isspace((unsigned char)end[-1]))
        --end;
    *end = '\0';
}

static const char *undo_log_path(void)
{
    static const char *const candidates[] = {
        ".shark-cli-undo.log",
        ".fossil-undo.log",
        ".fossil/undo.log",
        "undo.log"
    };
    size_t i;
    FILE *file;

    for (i = 0; i < sizeof(candidates) / sizeof(candidates[0]); ++i) {
        file = fopen(candidates[i], "rb");
        if (file) {
            fclose(file);
            return candidates[i];
        }
    }
    return candidates[0];
}

static int undo_confirm(void)
{
    char answer[16];

    fossil_io_printf("{bold}Undo this operation? [y/N]{reset} ");
    if (!fgets(answer, sizeof(answer), stdin))
        return 0;

    return answer[0] == 'y' || answer[0] == 'Y';
}

static char *undo_duplicate(const char *text)
{
    size_t length;
    char *copy;

    if (!text)
        return NULL;
    length = strlen(text);
    copy = (char *)malloc(length + 1);
    if (copy)
        memcpy(copy, text, length + 1);
    return copy;
}

static int undo_apply_line(char *line)
{
    char *separator;
    char *operation;
    char *a;
    char *b;
    char *parts[3];
    int count;

    undo_trim(line);
    if (!line[0] || line[0] == '#')
        return 0;

    separator = strpbrk(line, "|\t");
    if (separator) {
        separator[0] = '\0';
        operation = line;
        a = separator + 1;
        separator = strpbrk(a, "|\t");
        if (separator) {
            separator[0] = '\0';
            b = separator + 1;
            count = 2;
        } else {
            b = NULL;
            count = 1;
        }
    } else {
        operation = line;
        a = b = NULL;
        separator = strstr(operation, " ");
        if (separator) {
            separator[0] = '\0';
            a = separator + 1;
            while (*a == ' ') ++a;
            separator = strstr(a, " -> ");
            if (!separator)
                separator = strchr(a, ' ');
            if (separator) {
                if (strstr(a, " -> ") == separator)
                    separator += 4;
                else
                    separator[0] = '\0';
                b = separator;
                if (b)
                    while (*b == ' ') ++b;
                count = 2;
            } else {
                count = 1;
            }
        }
    }

    undo_trim(operation);
    undo_trim(a);
    undo_trim(b);

    parts[0] = operation;
    parts[1] = a;
    parts[2] = b;

    if (!strcmp(operation, "CREATE") || !strcmp(operation, "NEW") ||
        !strcmp(operation, "WRITE") && !b) {
        if (!a)
            return -1;
        return fossil_io_filesys_remove(a, false) == 0 ? 0 : -1;
    }

    if ((!strcmp(operation, "DELETE") && b) ||
        (!strcmp(operation, "RESTORE") && b))
        return undo_copy_file(a, b);

    if (!strcmp(operation, "MOVE") || !strcmp(operation, "RENAME") ||
        !strcmp(operation, "MV")) {
        if (!a || !b)
            return -1;
        /* Log format in this command is source/destination, so reverse it. */
        return undo_move_file(b, a);
    }

    if (!strcmp(operation, "COPY") || !strcmp(operation, "CP") ||
        !strcmp(operation, "WRITE") && b) {
        if (!a || !b)
            return -1;
        /* Source and destination are recorded; undo COPY removes the copy. */
        if (!strcmp(operation, "WRITE"))
            return undo_copy_file(a, b);
        return fossil_io_filesys_remove(b, false) == 0 ? 0 : -1;
    }

    (void)parts;
    (void)count;
    return -1;
}

/**
 * @brief Revert one or more previous file operations.
 *        -h / --help shows usage; -l / --last reverts the latest operation.
 *        -f / --file selects a specific file; -i / --interactive asks before reverting.
 *        -L / --list lists available operations that can be undone.
 */
int fossil_command_undo(int help, int last, const char *file,
                        int interactive, int list)
{
    const char *path;
    FILE *log;
    char line[4096];
    char *selected = NULL;

    if (help) {
        fossil_io_printf("{bold}Usage:{reset} fossil undo [options]\n");
        fossil_io_printf("  {cyan}-h, --help{reset}          Show this help message\n");
        fossil_io_printf("  {cyan}-l, --last{reset}          Undo the latest operation\n");
        fossil_io_printf("  {cyan}-f, --file FILE{reset}     Undo operations for FILE\n");
        fossil_io_printf("  {cyan}-i, --interactive{reset}   Ask before undoing each operation\n");
        fossil_io_printf("  {cyan}-L, --list{reset}          List undoable operations\n");
        return 0;
    }

    path = undo_log_path();
    log = fopen(path, "rb");
    if (!log) {
        fossil_io_printf("{yellow}No undoable operations found.{reset}\n");
        return 0;
    }

    if (list) {
        fossil_io_printf("{bold}Undoable operations:{reset}\n");
        while (fgets(line, sizeof(line), log)) {
            undo_trim(line);
            if (line[0] && line[0] != '#' &&
                (!file || strstr(line, file)))
                fossil_io_printf("  {cyan}%s{reset}\n", line);
        }
        fclose(log);
        return 0;
    }

    if (last) {
        while (fgets(line, sizeof(line), log)) {
            char *trimmed = undo_duplicate(line);
            if (trimmed) {
                undo_trim(trimmed);
                if (trimmed[0] && trimmed[0] != '#' &&
                    (!file || strstr(trimmed, file))) {
                    free(selected);
                    selected = trimmed;
                } else {
                    free(trimmed);
                }
            }
        }
    } else {
        while (fgets(line, sizeof(line), log)) {
            char *trimmed = undo_duplicate(line);
            if (!trimmed)
                continue;
            undo_trim(trimmed);
            if (!trimmed[0] || trimmed[0] == '#' ||
                (file && !strstr(trimmed, file))) {
                free(trimmed);
                continue;
            }

            if (interactive && !undo_confirm()) {
                free(trimmed);
                continue;
            }

            if (undo_apply_line(trimmed) == 0)
                printf("Undid operation: %s\n", trimmed);
            else
                fprintf(stderr, "Could not undo operation: %s\n", trimmed);
            free(trimmed);
        }
        fclose(log);
        return 0;
    }

    fclose(log);
    if (!selected) {
        printf("No matching undo operation found.\n");
        return 1;
    }

    if (interactive && !undo_confirm()) {
        free(selected);
        return 0;
    }

    if (undo_apply_line(selected) == 0)
        printf("Undid operation: %s\n", selected);
    else {
        fprintf(stderr, "Could not undo operation: %s\n", selected);
        free(selected);
        return 1;
    }

    free(selected);
    return 0;
}
