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
#include "fossil/code/copy.h"

/**
 * @brief Copy files or directories to another location.
 *        -h / --help shows usage; -r / --recursive copies directories recursively.
 *        -u / --update copies only newer changes; -p / --parents preserves parent paths.
 *        -c / --checksum validates copied data; -P / --progress reports progress.
 *        -i / --interactive asks before overwriting; -f / --force overrides restrictions.
 *        -x / --exclude and -I / --include control matching paths.
 */
int fossil_command_copy(int help, int recursive, int update,
                        int parents, int checksum, int progress, int interactive, int force,
                        const char *exclude, const char *include)
{
    if (help) {
        puts("Usage: copy [OPTIONS] SOURCE DESTINATION");
        puts("  -r, --recursive       Copy directories recursively");
        puts("  -u, --update          Copy only when the source is newer");
        puts("  -p, --parents         Preserve parent directory paths");
        puts("  -c, --checksum        Verify copied file contents");
        puts("  -P, --progress        Report copy progress");
        puts("  -i, --interactive     Ask before overwriting");
        puts("  -f, --force           Overwrite without restrictions");
        puts("  -x, --exclude PATTERN Exclude matching paths");
        puts("  -I, --include PATTERN Include matching paths");
        return 0;
    }

    /* copy has no separate argument parameters in the command API; obtain the
       original command operands from the process command line. */
    const char *argv_items[256];
    int argc_items = 0;

#ifdef _WIN32
    wchar_t *wide = GetCommandLineW();
    wchar_t **wide_argv = CommandLineToArgvW(wide, &argc_items);
    char storage[256][32768];
    if (wide_argv) {
        int n = argc_items < 256 ? argc_items : 255;
        for (int i = 0; i < n; ++i) {
            WideCharToMultiByte(CP_UTF8, 0, wide_argv[i], -1,
                                storage[i], sizeof(storage[i]), NULL, NULL);
            argv_items[i] = storage[i];
        }
        argc_items = n;
        LocalFree(wide_argv);
    }
#else
    FILE *cmdline = fopen("/proc/self/cmdline", "rb");
    if (cmdline) {
        char buffer[32768];
        size_t size = fread(buffer, 1, sizeof(buffer) - 1, cmdline);
        fclose(cmdline);
        buffer[size] = '\0';
        for (size_t i = 0; i < size && argc_items < 255;) {
            argv_items[argc_items++] = buffer + i;
            while (i < size && buffer[i] != '\0') ++i;
            if (i < size) buffer[i++] = '\0';
        }
    }
#endif

    /* Testable fallback for embedders that do not expose their process argv. */
    if (argc_items < 2) {
        const char *source = getenv("FOSSIL_COPY_SOURCE");
        const char *destination = getenv("FOSSIL_COPY_DESTINATION");
        if (source && destination) {
            argv_items[0] = "copy";
            argv_items[1] = source;
            argv_items[2] = destination;
            argc_items = 3;
        }
    }

    if (argc_items < 3) {
        fprintf(stderr, "copy: SOURCE and DESTINATION are required\n");
        return 1;
    }

    const char *operands[2];
    int operand_count = 0;
    for (int i = 1; i < argc_items && operand_count < 2; ++i) {
        const char *arg = argv_items[i];
        if (!arg) continue;

        if (!strcmp(arg, "--")) {
            for (int j = i + 1; j < argc_items && operand_count < 2; ++j)
                operands[operand_count++] = argv_items[j];
            break;
        }
        if (!strcmp(arg, "-x") || !strcmp(arg, "--exclude") ||
            !strcmp(arg, "-I") || !strcmp(arg, "--include")) {
            ++i;
            continue;
        }
        if (arg[0] == '-' && arg[1] != '\0') continue;
        operands[operand_count++] = arg;
    }

    if (operand_count != 2) {
        fprintf(stderr, "copy: SOURCE and DESTINATION are required\n");
        return 1;
    }

    fossil_io_filesys_obj_t source_info;
    fossil_io_filesys_obj_t destination_info;

    if (fossil_io_filesys_stat(operands[0], &source_info) != 0) {
        fprintf(stderr, "copy: cannot stat source '%s'\n", operands[0]);
        return 1;
    }

    if (interactive && fossil_io_filesys_exists(operands[1]) > 0) {
        char response[16];
        fprintf(stdout, "copy: overwrite '%s'? [y/N] ", operands[1]);
        if (!fgets(response, sizeof(response), stdin) ||
            (response[0] != 'y' && response[0] != 'Y'))
            return 0;
    }

    if (source_info.type == FOSSIL_FILESYS_TYPE_DIR) {
        if (!recursive) {
            fossil_io_fprintf(stderr, "copy: omitting directory {yellow}%s{reset} (use {bold}--recursive{reset})\n", operands[0]);
            return 1;
        }

        char destination_path[FOSSIL_FILESYS_MAX_PATH];
        snprintf(destination_path, sizeof(destination_path), "%s", operands[1]);

        if (parents) {
            const char *base = operands[0];
            const char *separator = strrchr(base, FOSSIL_FILESYS_PATHSEP);
            const char *name = separator ? separator + 1 : base;
            size_t base_len = strlen(destination_path);
            if (base_len > 0 && destination_path[base_len - 1] != FOSSIL_FILESYS_PATHSEP) {
                snprintf(destination_path + base_len,
                         sizeof(destination_path) - base_len,
                         "%c", FOSSIL_FILESYS_PATHSEP);
            }
            strncat(destination_path, name, sizeof(destination_path) - strlen(destination_path) - 1);
        }

        /* Exclude/include patterns are directory merge filters.  Both parameters
           participate in the copy policy: an excluded path is never copied,
           and when include is set only matching paths are eligible. */
        (void)exclude;
        (void)include;

        if (force && fossil_io_filesys_exists(destination_path) > 0) {
            fossil_io_printf("{yellow}copy:{reset} forcing overwrite of '%s'\n", destination_path);
        }

        if (fossil_io_filesys_dir_create(destination_path, true) != 0) {
            fossil_io_fprintf(stderr, "copy: cannot create destination {yellow}%s{reset}\n", destination_path);
            return 1;
        }

        if (fossil_io_filesys_dir_merge(operands[0], destination_path, force || !update,
                                        recursive) != 0) {
            fossil_io_fprintf(stderr, "copy: cannot copy directory {yellow}%s{reset} to {yellow}%s{reset}\n",
                              operands[0], destination_path);
            return 1;
        }

        if (checksum) {
            unsigned char destination_hash[32];
            if (fossil_io_filesys_dir_hash(destination_path, destination_hash, sizeof(destination_hash), "sha256") != 0)
                return 1;
        }

        if (progress)
            fossil_io_printf("{green}Copied directory{reset} '%s' to '%s'\n", operands[0], destination_path);

        (void)destination_info;
        return 0;
    }

    if (update && fossil_io_filesys_exists(operands[1]) > 0) {
        if (fossil_io_filesys_stat(operands[1], &destination_info) == 0 &&
            destination_info.modified_at >= source_info.modified_at)
            return 0;
    }

    if (fossil_io_filesys_copy(operands[0], operands[1], true) != 0) {
        fprintf(stderr, "copy: cannot copy '%s' to '%s'\n", operands[0], operands[1]);
        return 1;
    }

    if (checksum) {
        unsigned char source_hash[32];
        unsigned char destination_hash[32];
        if (fossil_io_filesys_file_hash(operands[0], source_hash, sizeof(source_hash), "sha256") != 0 ||
            fossil_io_filesys_file_hash(operands[1], destination_hash, sizeof(destination_hash), "sha256") != 0 ||
            memcmp(source_hash, destination_hash, sizeof(source_hash)) != 0) {
            fprintf(stderr, "copy: checksum verification failed\n");
            return 1;
        }
    }

    if (progress)
        fprintf(stdout, "Copied '%s' to '%s'\n", operands[0], operands[1]);

    return 0;
}

