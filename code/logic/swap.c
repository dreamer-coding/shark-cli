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

#include <errno.h>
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
#include <fcntl.h>
#endif

#ifdef __linux__
#include <linux/unistd.h>
#endif

#define FOSSIL_SWAP_BACKUP_SUFFIX ".fossil-swap-backup"

static int fossil_swap_exists(const char *path)
{
#ifdef _WIN32
    DWORD attrs = GetFileAttributesA(path);
    return attrs != INVALID_FILE_ATTRIBUTES;
#else
    struct stat st;
    return stat(path, &st) == 0;
#endif
}

static int fossil_swap_is_dir(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0 && (st.st_mode & S_IFDIR) != 0;
}

static char *fossil_swap_join(const char *left, const char *right)
{
    size_t a = strlen(left), b = strlen(right);
    int slash = a && left[a - 1] != '/' && left[a - 1] != '\\';
    char *out = (char *)malloc(a + (slash ? 1 : 0) + b + 1);
    if (!out)
        return NULL;
    sprintf(out, "%s%s%s", left, slash ? "/" : "", right);
    return out;
}

static int fossil_swap_mkdir_p(const char *path)
{
#ifdef _WIN32
    return _mkdir(path) == 0 || errno == EEXIST;
#else
    return mkdir(path, 0700) == 0 || errno == EEXIST;
#endif
}

static int fossil_swap_remove_tree(const char *path)
{
    if (!fossil_swap_exists(path))
        return 0;
    if (!fossil_swap_is_dir(path))
        return remove(path) == 0;

#ifdef _WIN32
    return RemoveDirectoryA(path) != 0;
#else
    DIR *dir = opendir(path);
    if (!dir)
        return 0;
    int ok = 1;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, ".."))
            continue;
        char *child = fossil_swap_join(path, entry->d_name);
        if (!child) {
            ok = 0;
            break;
        }
        if (!fossil_swap_remove_tree(child))
            ok = 0;
        free(child);
    }
    closedir(dir);
    return ok && rmdir(path) == 0;
#endif
}

static int fossil_swap_copy_file(const char *from, const char *to)
{
    FILE *in = fopen(from, "rb");
    if (!in)
        return 0;
    FILE *out = fopen(to, "wb");
    if (!out) {
        fclose(in);
        return 0;
    }

    char buffer[32768];
    size_t count;
    int ok = 1;
    while ((count = fread(buffer, 1, sizeof(buffer), in)) != 0) {
        if (fwrite(buffer, 1, count, out) != count) {
            ok = 0;
            break;
        }
    }
    if (ferror(in))
        ok = 0;
    fclose(in);
    if (fclose(out) != 0)
        ok = 0;
    return ok;
}

static int fossil_swap_copy_tree(const char *from, const char *to);

static int fossil_swap_copy_tree(const char *from, const char *to)
{
    if (!fossil_swap_is_dir(from))
        return fossil_swap_copy_file(from, to);
#ifdef _WIN32
    if (_mkdir(to) != 0 && errno != EEXIST)
        return 0;
#else
    if (mkdir(to, 0700) != 0 && errno != EEXIST)
        return 0;
#endif

#ifndef _WIN32
    DIR *dir = opendir(from);
    if (!dir)
        return 0;
    struct dirent *entry;
    int ok = 1;
    while ((entry = readdir(dir)) != NULL) {
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, ".."))
            continue;
        char *src = fossil_swap_join(from, entry->d_name);
        char *dst = fossil_swap_join(to, entry->d_name);
        if (!src || !dst || !fossil_swap_copy_tree(src, dst))
            ok = 0;
        free(src);
        free(dst);
        if (!ok)
            break;
    }
    closedir(dir);
    return ok;
#else
    WIN32_FIND_DATAA info;
    char *pattern = fossil_swap_join(from, "*");
    HANDLE handle;
    if (!pattern)
        return 0;
    handle = FindFirstFileA(pattern, &info);
    free(pattern);
    if (handle == INVALID_HANDLE_VALUE)
        return GetLastError() == ERROR_FILE_NOT_FOUND;
    int ok = 1;
    do {
        if (!strcmp(info.cFileName, ".") || !strcmp(info.cFileName, ".."))
            continue;
        char *src = fossil_swap_join(from, info.cFileName);
        char *dst = fossil_swap_join(to, info.cFileName);
        if (!src || !dst || !fossil_swap_copy_tree(src, dst))
            ok = 0;
        free(src);
        free(dst);
    } while (ok && FindNextFileA(handle, &info));
    FindClose(handle);
    return ok;
#endif
}

static int fossil_swap_move(const char *from, const char *to)
{
#ifdef _WIN32
    if (MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        return 1;
#else
    if (rename(from, to) == 0)
        return 1;
#endif
    if (!fossil_swap_copy_tree(from, to))
        return 0;
    return fossil_swap_remove_tree(from);
}

static char *fossil_swap_temp_path(const char *temp, const char *name)
{
    const char *base = temp && *temp ? temp : ".";
    return fossil_swap_join(base, name);
}

/**
 * @brief Atomically exchange two files or directories.
 *        Positional operands: FOSSIL_SWAP_SOURCE and FOSSIL_SWAP_DEST.
 */
int fossil_command_swap(int help, int force, int interactive,
                        int backup, int atomic, const char *temp, int no_cross_device)
{
    if (help) {
        fossil_io_printf("{bold}Usage:{reset} fossil swap [options]\n");
        fossil_io_printf("  Set {cyan}FOSSIL_SWAP_SOURCE{reset} and {cyan}FOSSIL_SWAP_DEST{reset} to the two operands.\n");
        fossil_io_printf("  {bold}-f{reset}  replace destinations without prompting\n");
        fossil_io_printf("  {bold}-i{reset}  prompt before replacing\n");
        fossil_io_printf("  {bold}-b{reset}  create backup copies\n");
        fossil_io_printf("  {bold}-a{reset}  prefer an atomic exchange where supported\n");
        fossil_io_printf("  {bold}-t{reset}  temporary directory\n");
        fossil_io_printf("  {bold}-n{reset}  reject temporary storage on another device\n");
        return 0;
    }

    const char *a = getenv("FOSSIL_SWAP_SOURCE");
    const char *b = getenv("FOSSIL_SWAP_DEST");
    if (!a || !*a || !b || !*b) {
        fossil_io_printf("{red}swap:{reset} source and destination operands are required\n");
        return 2;
    }
    if (!strcmp(a, b))
        return 0;
    if (!fossil_swap_exists(a) || !fossil_swap_exists(b)) {
        fossil_io_printf("{red}swap:{reset} both operands must exist\n");
        return 1;
    }

    if (interactive && !force) {
        fossil_io_printf("Exchange {yellow}%s{reset} with {yellow}%s{reset}? [y/N] ", a, b);
        char answer[8];
        if (!fgets(answer, sizeof(answer), stdin) ||
            (answer[0] != 'y' && answer[0] != 'Y')) {
            fossil_io_printf("{yellow}swap:{reset} cancelled\n");
            return 0;
        }
    }

    const char *base = temp && *temp ? temp : ".";
    if (fossil_swap_mkdir_p(base) == 0) {
        fprintf(stderr, "swap: cannot create temporary directory '%s'\n", base);
        return 1;
    }

#ifdef __linux__
    if (atomic) {
        extern int renameat2(int, const char *, int, const char *, unsigned int);
        unsigned int RENAME_EXCHANGE = 2;
        if (renameat2(AT_FDCWD, a, AT_FDCWD, b, RENAME_EXCHANGE) == 0)
            return 0;
    }
#endif

    char stamp[32];
    snprintf(stamp, sizeof(stamp), "swap-%ld-%ld", (long)time(NULL), (long)getpid());
    char *work = fossil_swap_join(base, stamp);
    if (!work || fossil_swap_mkdir_p(work) == 0) {
        free(work);
        fprintf(stderr, "swap: cannot create temporary workspace\n");
        return 1;
    }

    char *tmp_a = fossil_swap_join(work, "operand-a");
    char *tmp_b = fossil_swap_join(work, "operand-b");
    if (!tmp_a || !tmp_b) {
        free(work);
        free(tmp_a);
        free(tmp_b);
        fprintf(stderr, "swap: out of memory\n");
        return 1;
    }

    if (no_cross_device) {
        struct stat sa, sb, st;
        if (stat(a, &sa) == 0 && stat(b, &sb) == 0 && stat(base, &st) == 0 &&
            (sa.st_dev != sb.st_dev || sa.st_dev != st.st_dev || sb.st_dev != st.st_dev)) {
            fprintf(stderr, "swap: operands and temporary storage must be on the same device\n");
            fossil_swap_remove_tree(work);
            free(tmp_a);
            free(tmp_b);
            free(work);
            return 1;
        }
    }

    if (!fossil_swap_move(a, tmp_a)) {
        fprintf(stderr, "swap: failed to stage '%s'\n", a);
        fossil_swap_remove_tree(work);
        free(tmp_a);
        free(tmp_b);
        free(work);
        return 1;
    }

    if (!fossil_swap_move(b, tmp_b)) {
        fossil_swap_move(tmp_a, a);
        fprintf(stderr, "swap: failed to stage '%s'\n", b);
        fossil_swap_remove_tree(work);
        free(tmp_a);
        free(tmp_b);
        free(work);
        return 1;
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
        free(backup_a);
        free(backup_b);
    }

    int complete = fossil_swap_move(tmp_b, a);
    if (complete)
        complete = fossil_swap_move(tmp_a, b);

    if (!complete) {
        fossil_swap_move(tmp_b, b);
        fossil_swap_move(tmp_a, a);
        fprintf(stderr, "swap: failed to complete exchange\n");
        fossil_swap_remove_tree(work);
        free(tmp_a);
        free(tmp_b);
        free(work);
        return 1;
    }

    fossil_swap_remove_tree(work);
    free(tmp_a);
    free(tmp_b);
    free(work);
    return 0;
}
