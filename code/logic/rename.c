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
#include "fossil/code/rename.h"

/**
 * @brief Rename files or directories.
 *        -h / --help shows usage; -f / --force and -i / --interactive control replacement.
 *        -b / --backup preserves the existing target; -n / --dry-run previews changes only.
 */
int fossil_command_rename(int help, int force, int interactive,
                          int backup, int dry_run)
{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

    static int arg_count;
    static char **arg_values;

#ifdef _WIN32
    arg_count = __argc;
    arg_values = __argv;
#elif defined(__APPLE__)
#include <crt_externs.h>
    arg_count = *_NSGetArgc();
    arg_values = *_NSGetArgv();
#elif defined(__linux__)
    {
        static char buffer[4096];
        FILE *cmdline = fopen("/proc/self/cmdline", "rb");
        if (cmdline) {
            size_t size = fread(buffer, 1, sizeof(buffer) - 1, cmdline);
            fclose(cmdline);
            buffer[size] = '\0';

            static char *items[64];
            arg_count = 0;
            for (size_t i = 0; i < size && arg_count < 63;) {
                items[arg_count++] = buffer + i;
                while (i < size && buffer[i] != '\0') ++i;
                ++i;
            }
            arg_values = items;
        }
    }
#endif

    if (help) {
        fossil_io_puts("{bold}Usage:{reset} fossil rename [OPTIONS] SOURCE DESTINATION");
        fossil_io_puts("Rename a file or directory.");
        fossil_io_puts("  {cyan}-h, --help{reset}          Show this help");
        fossil_io_puts("  {cyan}-f, --force{reset}         Replace an existing destination");
        fossil_io_puts("  {cyan}-i, --interactive{reset}   Prompt before replacing a destination");
        fossil_io_puts("  {cyan}-b, --backup{reset}        Preserve the existing destination");
        fossil_io_puts("  {cyan}-n, --dry-run{reset}       Preview the operation without changing files");
        return 0;
    }

    if (arg_count < 2 || arg_values == NULL) {
        fossil_io_printf("{red}rename: missing SOURCE and DESTINATION{reset}\n");
        fossil_io_printf("Try '{cyan}fossil rename --help{reset}' for usage.\n");
        return 1;
    }

    char *source = NULL;
    char *destination = NULL;

    for (int i = 1; i < arg_count; ++i) {
        const char *a = arg_values[i];
        if (!a || a[0] == '\0') continue;
        if (strcmp(a, "--") == 0) continue;
        if (strcmp(a, "-h") == 0 || strcmp(a, "--help") == 0) continue;
        if (strcmp(a, "-f") == 0 || strcmp(a, "--force") == 0) continue;
        if (strcmp(a, "-i") == 0 || strcmp(a, "--interactive") == 0) continue;
        if (strcmp(a, "-b") == 0 || strcmp(a, "--backup") == 0) continue;
        if (strcmp(a, "-n") == 0 || strcmp(a, "--dry-run") == 0) continue;

        if (strcmp(a, "rename") == 0) continue;

        if (!source) source = arg_values[i];
        else if (!destination) destination = arg_values[i];
    }

    if (!source || !destination) {
        fossil_io_printf("{red}rename: SOURCE and DESTINATION are required{reset}\n");
        return 1;
    }

    int32_t source_exists = fossil_io_filesys_exists(source);
    if (source_exists <= 0) {
        fossil_io_printf("{red}rename: source does not exist:{reset} %s\n", source);
        return 1;
    }

    int32_t destination_exists = fossil_io_filesys_exists(destination);
    int exists = destination_exists > 0;

    if (exists && interactive) {
        fossil_io_printf("rename '{cyan}%s{reset}' to '{cyan}%s{reset}'? [y/N] ",
                         source, destination);
        fflush(stdout);
        char answer[16];
        if (!fgets(answer, sizeof(answer), stdin) ||
            (answer[0] != 'y' && answer[0] != 'Y')) {
            fossil_io_puts("{yellow}rename: operation cancelled{reset}");
            return 0;
        }
    }

    if (exists && !force && !interactive) {
        fossil_io_printf("{red}rename: destination already exists:{reset} %s\n", destination);
        fossil_io_puts("Use {cyan}--force{reset} or {cyan}--interactive{reset} to replace it.");
        return 1;
    }

    if (dry_run) {
        fossil_io_printf("{yellow}rename{reset} '%s' -> '%s'%s\n", source, destination,
                         backup && exists ? " {cyan}(backup){reset}" : "");
        return 0;
    }

    if (exists && backup) {
        size_t destination_len = strlen(destination);
        char *backup_path = malloc(destination_len + 2);
        if (!backup_path) {
            fossil_io_puts("{red}rename: out of memory{reset}");
            return 1;
        }

        snprintf(backup_path, destination_len + 2, "%s~", destination);

        if (fossil_io_filesys_exists(backup_path) > 0) {
            if (fossil_io_filesys_remove(backup_path, true) != 0) {
                fossil_io_printf("{red}rename: could not replace existing backup:{reset} %s\n",
                                 backup_path);
                free(backup_path);
                return 1;
            }
        }

        if (fossil_io_filesys_move(destination, backup_path) != 0) {
            fossil_io_printf("{red}rename: could not create backup:{reset} %s\n", destination);
            free(backup_path);
            return 1;
        }
        free(backup_path);
    }

    if (fossil_io_filesys_move(source, destination) != 0) {
        fossil_io_printf("{red}rename: could not rename{reset} '%s' to '%s'\n",
                         source, destination);
        return 1;
    }

    return 0;
}
