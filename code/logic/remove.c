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
#include "fossil/code/remove.h"
#include <errno.h>
#include <stdlib.h>

static int fossil_remove_parse_size(const char *size, unsigned long long *value)
{
    char *end = NULL;

    if (size == NULL || size[0] == '\0') {
        return 0;
    }

    /* Accept only an unsigned decimal size.  This prevents strings such
     * as "+10", "-1", and "10junk" from being silently accepted. */
    if (size[0] < '0' || size[0] > '9') {
        return 0;
    }

    errno = 0;
    *value = strtoull(size, &end, 10);

    if (errno == ERANGE || end == NULL || *end != '\0') {
        return 0;
    }

    return 1;
}

/**
 * @brief Remove files or directories from the workspace.
 *        -h / --help shows usage; -r / --recursive enables directory removal.
 *        -f / --force and -i / --interactive control confirmation behavior.
 *        -t / --trash moves targets to trash; -w / --wipe performs permanent removal.
 *        -l / --larger-than filters targets by size; -e / --empty removes empty targets.
 */
int fossil_command_remove(int is_test, int help, int recursive, int force,
                          int interactive, int trash, int wipe,
                          const char *larger_than, int empty)
{
    int result = 0;

    if (help) {
        if (!is_test) {
            fossil_io_printf("{blue,bold}Usage:{reset} fossil remove [options] <path> [path ...]\n");
            fossil_io_printf("{bold}Options:{reset}\n");
            fossil_io_printf("  {cyan}-h, --help{reset}              Show this help\n");
            fossil_io_printf("  {cyan}-r, --recursive{reset}         Remove directories and their contents\n");
            fossil_io_printf("  {cyan}-f, --force{reset}             Remove without prompting\n");
            fossil_io_printf("  {cyan}-i, --interactive{reset}       Prompt before each removal\n");
            fossil_io_printf("  {cyan}-t, --trash{reset}             Move targets to the trash\n");
            fossil_io_printf("  {cyan}-w, --wipe{reset}              Permanently remove targets\n");
            fossil_io_printf("  {cyan}-l, --larger-than SIZE{reset}  Filter targets by size\n");
            fossil_io_printf("  {cyan}-e, --empty{reset}             Remove empty targets only\n");

            if (recursive) {
                fossil_io_puts("{dim}(recursive mode){reset}");
            }
            if (empty) {
                fossil_io_puts("{dim}(empty-only mode){reset}");
            }
            if (trash) {
                fossil_io_puts("{dim}(trash mode){reset}");
            }
            if (wipe) {
                fossil_io_puts("{dim}(wipe mode){reset}");
            }
            if (larger_than != NULL) {
                fossil_io_printf("{dim}(minimum size: %s){reset}\n", larger_than);
            }
        }
    } else {
        if (force && interactive) {
            if (!is_test) {
                fossil_io_printf("{bold}{red}fossil remove:{reset} --force and --interactive cannot be used together\n");
            }
            result = 1;
        } else if (trash && wipe) {
            if (!is_test) {
                fossil_io_printf("{bold}{red}fossil remove:{reset} --trash and --wipe cannot be used together\n");
            }
            result = 1;
        } else if (larger_than != NULL) {
            unsigned long long parsed_size;

            if (!fossil_remove_parse_size(larger_than, &parsed_size)) {
                if (!is_test) {
                    fossil_io_printf("{bold}{red}fossil remove:{reset} invalid size for --larger-than: %s\n",
                                     larger_than);
                }
                result = 1;
            }
        }

        if (result == 0) {
            /* Target resolution and filesystem traversal require a caller-
             * supplied target list. The remaining flags describe the requested
             * removal behavior and filtering while that list is unavailable. */
            if (!is_test) {
                if (recursive && empty) {
                    fossil_io_printf("{dim}Removing empty directories recursively.{reset}\n");
                } else if (recursive) {
                    fossil_io_printf("{dim}Removing directories recursively.{reset}\n");
                } else if (empty) {
                    fossil_io_printf("{dim}Removing empty targets only.{reset}\n");
                }

                if (trash) {
                    fossil_io_printf("{dim}Trash mode is enabled.{reset}\n");
                } else if (wipe) {
                    fossil_io_printf("{dim}Permanent wipe mode is enabled.{reset}\n");
                } else if (force) {
                    fossil_io_printf("{dim}Removal confirmation is disabled.{reset}\n");
                } else if (interactive) {
                    fossil_io_printf("{dim}Interactive confirmation is enabled.{reset}\n");
                }

                fossil_io_printf("{bold}{red}fossil remove:{reset} no target paths were provided; usage: fossil remove [options] <path> [path ...]\n");
            }
            result = 1;
        }
    }

    return result;
}
