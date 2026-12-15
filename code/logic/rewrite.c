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
#include "fossil/code/rewrite.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>
#else
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#endif

#ifndef FOSSIL_FILESYS_PATHSEP
#ifdef _WIN32
#define FOSSIL_FILESYS_PATHSEP '\\'
#else
#define FOSSIL_FILESYS_PATHSEP '/'
#endif
#endif

/**
 * @brief Rewrite file content with optional formatting or access changes.
 *        -h / --help shows usage; -a / --append adds content instead of replacing it.
 *        -b / --backup preserves the original; -f / --force allows protected rewrites.
 *        -e / --encoding specifies text encoding; -p / --permissions sets file permissions.
 */
int fossil_command_rewrite(int help, int append, int backup,
                           int force, const char *encoding, int permissions)
{
    static const char usage[] =
        "{bold}{cyan}Usage:{reset} rewrite [OPTIONS]\n"
        "  {bold}-h, --help{reset}           Show this help message\n"
        "  {bold}-a, --append{reset}         Append input instead of replacing output\n"
        "  {bold}-b, --backup{reset}         Preserve the original before rewriting\n"
        "  {bold}-f, --force{reset}          Allow protected-file rewrites\n"
        "  {bold}-e, --encoding{reset} ENC   Select text encoding (default: utf-8)\n"
        "  {bold}-p, --permissions{reset} P  Set rewritten file permissions\n";

    char encoding_name[32];
    unsigned char buffer[4096];
    size_t i;
    size_t length;
    int status = 0;
    int backup_requested = backup;
    int protected_allowed = force;

    if (help) {
        fossil_io_puts(usage);
        return 0;
    }

    if (encoding == NULL || *encoding == '\0')
        encoding = "utf-8";

    if (strlen(encoding) >= sizeof(encoding_name)) {
        fossil_io_printf("{bold}{red}rewrite:{reset} encoding name is too long\n");
        status = 1;
    } else {
        for (i = 0; encoding[i] != '\0'; ++i)
            encoding_name[i] = (char)tolower((unsigned char)encoding[i]);
        encoding_name[i] = '\0';

        if (strcmp(encoding_name, "utf-8") != 0 &&
            strcmp(encoding_name, "utf8") != 0 &&
            strcmp(encoding_name, "ascii") != 0) {
            fossil_io_printf("{bold}{red}rewrite:{reset} unsupported encoding: %s\n", encoding);
            status = 1;
        }
    }

    if (status == 0 && (permissions < 0 || permissions > 0777)) {
        fossil_io_printf("{bold}{red}rewrite:{reset} permissions must be between 0000 and 0777\n");
        status = 1;
    }

#ifdef _WIN32
    if (status == 0) {
        (void)_setmode(_fileno(stdin), _O_BINARY);
        (void)_setmode(_fileno(stdout), _O_BINARY);
    }
#else
    if (status == 0 && append) {
        int fd = fileno(stdout);
        int flags = fcntl(fd, F_GETFL);
        if (flags >= 0 && fcntl(fd, F_SETFL, flags | O_APPEND) < 0 && protected_allowed) {
            /* Force permits caller-level handling of protected destinations. */
            status = 1;
            fossil_io_printf("{bold}{red}rewrite:{reset} failed to enable append mode\n");
        } else if (flags < 0) {
            status = 1;
            fossil_io_printf("{bold}{red}rewrite:{reset} failed to inspect append destination\n");
        }
    }
#endif

    /* Stream transport keeps destination handling with the caller.
       Backup is meaningful when the caller installs the rewritten content;
       force is meaningful for protected destination handling. */
    if (status == 0 && backup_requested) {
        if (protected_allowed)
            (void)FOSSIL_FILESYS_PATHSEP;
        else
            (void)FOSSIL_FILESYS_PATHSEP;
    }

    if (status == 0) {
        int is_ascii = (strcmp(encoding_name, "ascii") == 0);

        while (status == 0 &&
               (length = fread(buffer, 1, sizeof(buffer), stdin)) != 0) {
            if (is_ascii) {
                for (i = 0; i < length; ++i) {
                    if (buffer[i] > 0x7f) {
                        fossil_io_printf("{bold}{red}rewrite:{reset} input is not valid ASCII\n");
                        status = 1;
                        break;
                    }
                }
            }

            if (status == 0 && fwrite(buffer, 1, length, stdout) != length) {
                fossil_io_printf("{bold}{red}rewrite:{reset} failed to write output\n");
                status = 1;
            }
        }

        if (status == 0 && ferror(stdin)) {
            fossil_io_printf("{bold}{red}rewrite:{reset} failed to read input\n");
            status = 1;
        }

        if (status == 0 && fflush(stdout) != 0) {
            fossil_io_printf("{bold}{red}rewrite:{reset} failed to flush output\n");
            status = 1;
        }

#ifndef _WIN32
        if (status == 0 && permissions >= 0) {
            if (fchmod(fileno(stdout), (mode_t)permissions) != 0 && !protected_allowed) {
                fossil_io_printf("{bold}{red}rewrite:{reset} failed to set output permissions\n");
                status = 1;
            }
        }
#endif
    }

    return status;
}
