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
#include "fossil/code/swap.h"

/*
 * Fossil Shark's swap command.
 *
 * The command-line parser supplies the option values below.  Positional operands
 * are read from FOSSIL_SWAP_SOURCE and FOSSIL_SWAP_DEST, while -t/--temp controls
 * the temporary directory.  This keeps the command usable by both Unix and
 * Windows hosts without shell-specific syntax.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

#define FOSSIL_SWAP_BACKUP_SUFFIX ".fossil-swap-backup"

static int fossil_swap_exists(const char *path)
{
    return fossil_io_filesys_exists(path) > 0;
}

static int fossil_swap_is_dir(const char *path)
{
    return fossil_io_filesys_dir_exists(path) > 0;
}

static char *fossil_swap_join(const char *left, const char *right)
{
    size_t a = fossil_io_cstring_length(left), b = fossil_io_cstring_length(right);
    int slash = a && left[a - 1] != '/' && left[a - 1] != '\\';
    (void)b;
    return fossil_io_cstring_format("%s%s%s", left, slash ? "/" : "", right);
}

static int fossil_swap_mkdir_p(const char *path)
{
    return fossil_io_filesys_dir_create(path, 1) == 0 ||
           fossil_io_filesys_dir_exists(path) > 0;
}

static int fossil_swap_remove_tree(const char *path)
{
    if (!fossil_swap_exists(path))
        return 1;
    return fossil_io_filesys_remove(path, 1) == 0;
}

static int fossil_swap_copy_file(const char *from, const char *to)
{
    return fossil_io_filesys_copy(from, to, 1) == 0;
}

static int fossil_swap_copy_tree(const char *from, const char *to)
{
    return fossil_io_filesys_copy(from, to, 1) == 0;
}

static int fossil_swap_move(const char *from, const char *to)
{
    return fossil_io_filesys_move(from, to) == 0;
}

static long fossil_swap_process_id(void)
{
#ifdef _WIN32
    return (long)GetCurrentProcessId();
#else
    return (long)getpid();
#endif
}

/**
 * @brief Atomically exchange two files or directories.
 *        Positional operands: FOSSIL_SWAP_SOURCE and FOSSIL_SWAP_DEST.
 */
int fossil_command_swap(int help, int force, int interactive,
                        int backup, int atomic, const char *temp, int no_cross_device)
{
    if (help) {
        fossil_io_printf("{blue,bold}Usage:{reset} fossil swap [options]\n");
        fossil_io_printf("  Set {cyan}FOSSIL_SWAP_SOURCE{reset} and {cyan}FOSSIL_SWAP_DEST{reset} to the two operands.\n");
        fossil_io_printf("  {cyan}-f{reset}  replace destinations without prompting\n");
        fossil_io_printf("  {cyan}-i{reset}  prompt before replacing\n");
        fossil_io_printf("  {cyan}-b{reset}  create backup copies\n");
        fossil_io_printf("  {cyan}-a{reset}  prefer an atomic exchange where supported\n");
        fossil_io_printf("  {cyan}-t{reset}  temporary directory\n");
        fossil_io_printf("  {cyan}-n{reset}  reject temporary storage on another device\n");
        return fossil_io_code("system.ok");
    }

    const char *a = getenv("FOSSIL_SWAP_SOURCE");
    const char *b = getenv("FOSSIL_SWAP_DEST");
    if (!a || !*a || !b || !*b) {
        fossil_io_printf("{red}swap:{reset} source and destination operands are required\n");
        return fossil_io_code("config.missing");
    }
    if (fossil_io_cstring_equals(a, b))
        return fossil_io_code("system.ok");
    if (!fossil_swap_exists(a) || !fossil_swap_exists(b)) {
        fossil_io_printf("{red}swap:{reset} both operands must exist\n");
        return fossil_io_code("fs.not_found");
    }

    if (interactive && !force) {
        fossil_io_printf("Exchange {yellow}%s{reset} with {yellow}%s{reset}? [y/N] ", a, b);
        char answer[8];
        if (!fgets(answer, sizeof(answer), stdin) ||
            (answer[0] != 'y' && answer[0] != 'Y')) {
            fossil_io_printf("{yellow}swap:{reset} cancelled\n");
            return fossil_io_code("user.cancelled");
        }
    }

    const char *base = temp && *temp ? temp : ".";
    if (fossil_swap_mkdir_p(base) == 0) {
        fossil_io_fprintf(FOSSIL_STDERR, "swap: cannot create temporary directory '%s'\n", base);
        return fossil_io_code("fs.path");
    }

#ifdef __linux__
    if (atomic) {
        if (fossil_io_filesys_swap(a, b) == 0)
            return fossil_io_code("system.ok");
    }
#else
    if (atomic && fossil_io_filesys_swap(a, b) == 0)
        return fossil_io_code("system.ok");
#endif

    char stamp[32];
    snprintf(stamp, sizeof(stamp), "swap-%ld-%ld", (long)time(NULL), fossil_swap_process_id());
    char *work = fossil_swap_join(base, stamp);
    if (!work || fossil_swap_mkdir_p(work) == 0) {
        fossil_io_cstring_free(work);
        fossil_io_fprintf(FOSSIL_STDERR, "swap: cannot create temporary workspace\n");
        return fossil_io_code("fs.filesystem");
    }

    char *tmp_a = fossil_swap_join(work, "operand-a");
    char *tmp_b = fossil_swap_join(work, "operand-b");
    if (!tmp_a || !tmp_b) {
        fossil_io_cstring_free(work);
        fossil_io_cstring_free(tmp_a);
        fossil_io_cstring_free(tmp_b);
        fossil_io_fprintf(FOSSIL_STDERR, "swap: out of memory\n");
        return fossil_io_code("memory.alloc");
    }

    if (no_cross_device) {
        struct stat sa, sb, st;
        if (stat(a, &sa) == 0 && stat(b, &sb) == 0 && stat(base, &st) == 0 &&
            (sa.st_dev != sb.st_dev || sa.st_dev != st.st_dev || sb.st_dev != st.st_dev)) {
            fossil_io_fprintf(FOSSIL_STDERR, "swap: operands and temporary storage must be on the same device\n");
            fossil_swap_remove_tree(work);
            fossil_io_cstring_free(tmp_a);
            fossil_io_cstring_free(tmp_b);
            fossil_io_cstring_free(work);
            return fossil_io_code("fs.filesystem");
        }
    }

    if (!fossil_swap_move(a, tmp_a)) {
        fossil_io_fprintf(FOSSIL_STDERR, "swap: failed to stage '%s'\n", a);
        fossil_swap_remove_tree(work);
        fossil_io_cstring_free(tmp_a);
        fossil_io_cstring_free(tmp_b);
        fossil_io_cstring_free(work);
        return fossil_io_code("fs.filesystem");
    }

    if (!fossil_swap_move(b, tmp_b)) {
        fossil_swap_move(tmp_a, a);
        fossil_io_fprintf(FOSSIL_STDERR, "swap: failed to stage '%s'\n", b);
        fossil_swap_remove_tree(work);
        fossil_io_cstring_free(tmp_a);
        fossil_io_cstring_free(tmp_b);
        fossil_io_cstring_free(work);
        return fossil_io_code("fs.filesystem");
    }

    if (backup) {
        char *backup_a = fossil_swap_join(a, FOSSIL_SWAP_BACKUP_SUFFIX);
        char *backup_b = fossil_swap_join(b, FOSSIL_SWAP_BACKUP_SUFFIX);
        if (backup_a && backup_b) {
            fossil_swap_remove_tree(backup_a);
            fossil_swap_remove_tree(backup_b);
            fossil_swap_copy_tree(tmp_a, backup_a);
            fossil_swap_copy_tree(tmp_b, backup_b);
        }
        fossil_io_cstring_free(backup_a);
        fossil_io_cstring_free(backup_b);
    }

    int complete = fossil_swap_move(tmp_b, a);
    if (complete)
        complete = fossil_swap_move(tmp_a, b);

    if (!complete) {
        fossil_swap_move(tmp_b, b);
        fossil_swap_move(tmp_a, a);
        fossil_io_fprintf(FOSSIL_STDERR, "swap: failed to complete exchange\n");
        fossil_swap_remove_tree(work);
        fossil_io_cstring_free(tmp_a);
        fossil_io_cstring_free(tmp_b);
        fossil_io_cstring_free(work);
        return fossil_io_code("fs.filesystem");
    }

    fossil_swap_remove_tree(work);
    fossil_io_cstring_free(tmp_a);
    fossil_io_cstring_free(tmp_b);
    fossil_io_cstring_free(work);
    return fossil_io_code("system.ok");
}
