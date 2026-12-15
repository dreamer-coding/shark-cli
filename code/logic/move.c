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
#include "fossil/code/move.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifdef _WIN32
#define FOSSIL_FILESYS_PATHSEP '\\'
#else
#define FOSSIL_FILESYS_PATHSEP '/'
#endif

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#include <dirent.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#endif

static int fossil_move_match(const char *pattern, const char *text)
{
    if (!pattern || !*pattern) return 0;
    if (strstr(pattern, text) || strstr(text, pattern)) return 1;

    while (*pattern) {
        if (*pattern == '*') {
            while (pattern[1] == '*') ++pattern;
            if (!pattern[1]) return 1;
            for (; *text; ++text)
                if (fossil_move_match(pattern + 1, text)) return 1;
            return fossil_move_match(pattern + 1, text);
        }
        if (*pattern != '?' && tolower((unsigned char)*pattern) !=
                               tolower((unsigned char)*text)) return 0;
        ++pattern;
        if (!*text) return 0;
        ++text;
    }
    return *text == '\0';
}

#ifndef _WIN32
static int fossil_move_exists(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0;
}

static int fossil_move_is_dir(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

static char *fossil_move_join(const char *left, const char *right)
{
    size_t a = strlen(left), b = strlen(right);
    int slash = a > 0 && left[a - 1] != '/';
    char *out = (char *)malloc(a + (size_t)slash + b + 1);
    if (!out) return NULL;
    sprintf(out, "%s%s%s", left, slash ? "/" : "", right);
    return out;
}

static int fossil_move_copy_file(const char *src, const char *dst)
{
    FILE *in = fopen(src, "rb");
    FILE *out;
    char buf[8192];
    size_t n;

    if (!in) return -1;
    out = fopen(dst, "wb");
    if (!out) { fclose(in); return -1; }

    while ((n = fread(buf, 1, sizeof(buf), in)) != 0) {
        if (fwrite(buf, 1, n, out) != n) {
            fclose(in); fclose(out); return -1;
        }
    }
    fclose(in); fclose(out);
    return ferror(in) ? -1 : 0;
}

static int fossil_move_copy_dir(const char *src, const char *dst,
                                const char *exclude, int progress)
{
    DIR *dir;
    struct dirent *entry;

    if (mkdir(dst, 0777) != 0 && errno != EEXIST) return -1;
    dir = opendir(src);
    if (!dir) return -1;

    while ((entry = readdir(dir)) != NULL) {
        char *a, *b;
        struct stat st;
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..")) continue;
        a = fossil_move_join(src, entry->d_name);
        b = fossil_move_join(dst, entry->d_name);
        if (!a || !b) { free(a); free(b); closedir(dir); return -1; }
        if (exclude && fossil_move_match(exclude, entry->d_name)) {
            free(a); free(b); continue;
        }
        if (lstat(a, &st) == 0 && S_ISDIR(st.st_mode)) {
            if (fossil_move_copy_dir(a, b, exclude, progress) != 0) {
                free(a); free(b); closedir(dir); return -1;
            }
        } else {
            if (fossil_move_copy_file(a, b) != 0) {
                free(a); free(b); closedir(dir); return -1;
            }
        }
        if (progress) fprintf(stderr, "moving: %s -> %s\n", a, b);
        free(a); free(b);
    }
    closedir(dir);
    return 0;
}

static int fossil_move_remove_dir(const char *path)
{
    DIR *dir = opendir(path);
    struct dirent *entry;
    if (!dir) return -1;
    while ((entry = readdir(dir)) != NULL) {
        char *p;
        struct stat st;
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..")) continue;
        p = fossil_move_join(path, entry->d_name);
        if (!p) { closedir(dir); return -1; }
        if (lstat(p, &st) == 0 && S_ISDIR(st.st_mode)) fossil_move_remove_dir(p);
        else remove(p);
        free(p);
    }
    closedir(dir);
    return rmdir(path);
}

static int fossil_move_remove(const char *path)
{
    if (fossil_move_is_dir(path)) return fossil_move_remove_dir(path);
    return remove(path);
}
#endif

#ifdef _WIN32
static int fossil_move_exists(const wchar_t *path)
{
    DWORD attrs = GetFileAttributesW(path);
    return attrs != INVALID_FILE_ATTRIBUTES;
}

static void fossil_move_free_argv(wchar_t **argv, int argc)
{
    (void)argc;
    if (argv) LocalFree(argv);
}
#else
static char **fossil_move_argv(int *count)
{
    char **result = NULL;
    FILE *file;
    char *data = NULL;
    long length;
    int i, n = 0;

    file = fopen("/proc/self/cmdline", "rb");
    if (!file) { *count = 0; return NULL; }
    fseek(file, 0, SEEK_END);
    length = ftell(file);
    rewind(file);
    data = (char *)malloc((size_t)length + 1);
    if (!data) { fclose(file); *count = 0; return NULL; }
    if (length > 0) fread(data, 1, (size_t)length, file);
    fclose(file);
    data[length] = '\0';

    for (i = 0; i < length; ++i) if (data[i] == '\0') ++n;
    result = (char **)calloc((size_t)(n + 1), sizeof(char *));
    if (!result) { free(data); *count = 0; return NULL; }
    n = 0;
    result[n++] = data;
    for (i = 0; i < length; ++i) {
        if (data[i] == '\0') {
            if (i + 1 < length) result[n++] = data + i + 1;
        }
    }
    *count = n;
    return result;
}
#endif

/**
 * @brief Move or rename files and directories.
 *        -h / --help shows usage; -f / --force and -i / --interactive control replacement.
 *        -b / --backup creates a backup; -a / --atomic enables atomic operation.
 *        -P / --progress reports progress; -x / --exclude excludes matching paths.
 */
int fossil_command_move(int help, int force, int interactive,
                        int backup, int atomic, int progress, const char *exclude)
{
    if (help) {
        fossil_io_printf("Usage: move [OPTIONS] SOURCE DESTINATION\n");
        fossil_io_printf("  {bold}-f, --force{reset}       replace existing destinations without prompting\n");
        fossil_io_printf("  {bold}-i, --interactive{reset} prompt before replacing\n");
        fossil_io_printf("  {bold}-b, --backup{reset}      create a backup of an existing destination\n");
        fossil_io_printf("  {bold}-a, --atomic{reset}      perform the move with rename semantics\n");
        fossil_io_printf("  {bold}-P, --progress{reset}    report moved paths\n");
        fossil_io_printf("  {bold}-x, --exclude{reset}     exclude matching paths\n");
        return 0;
    }

#ifdef _WIN32
    {
        wchar_t **argv;
        wchar_t *src = NULL, *dst = NULL;
        int argc, operands = 0, i;
        int rc;

        argv = CommandLineToArgvW(GetCommandLineW(), &argc);
        if (!argv) return 1;
        for (i = 1; i < argc; ++i) {
            if (argv[i][0] == L'-') continue;
            if (!src) src = argv[i];
            else if (!dst) dst = argv[i];
            else ++operands;
        }
        if (!src || !dst) {
            fossil_io_printf("{red}move: SOURCE and DESTINATION are required{reset}\n");
            fossil_move_free_argv(argv, argc);
            return 1;
        }
        if (operands > 0) {
            fossil_io_printf("{red}move: too many operands{reset}\n");
            fossil_move_free_argv(argv, argc);
            return 1;
        }

        if (exclude) {
            int len = WideCharToMultiByte(CP_UTF8, 0, src, -1, NULL, 0, NULL, NULL);
            char *wide_src = len > 0 ? (char *)malloc((size_t)len) : NULL;
            if (wide_src) {
                WideCharToMultiByte(CP_UTF8, 0, src, -1, wide_src, len, NULL, NULL);
                if (fossil_move_match(exclude, wide_src)) {
                    free(wide_src);
                    fossil_move_free_argv(argv, argc);
                    return 0;
                }
                free(wide_src);
            }
        }

        if (fossil_move_exists(dst) && interactive && !force) {
            wchar_t answer[8];
            fossil_io_printf("replace '%ls'? [y/N] ", dst);
            if (!fgetws(answer, (int)(sizeof(answer) / sizeof(answer[0])), stdin) ||
                (answer[0] != L'y' && answer[0] != L'Y')) {
                fossil_move_free_argv(argv, argc);
                return 0;
            }
        }
        if (backup && fossil_move_exists(dst)) {
            wchar_t bak[MAX_PATH];
            wcsncpy(bak, dst, MAX_PATH - 1); bak[MAX_PATH - 1] = L'\0';
            wcsncat(bak, L"~", MAX_PATH - wcslen(bak) - 1);
            if (!MoveFileExW(dst, bak, MOVEFILE_REPLACE_EXISTING)) {
                fossil_io_printf("{red}move: could not create backup{reset}\n");
                fossil_move_free_argv(argv, argc); return 1;
            }
        }
        rc = MoveFileExW(src, dst, MOVEFILE_REPLACE_EXISTING |
                         (atomic ? MOVEFILE_WRITE_THROUGH : 0));
        if (!rc) rc = CopyFileW(src, dst, FALSE); /* second pass for compatible fallback */
        if (rc && progress) fossil_io_printf("{cyan}moving:{reset} %ls -> %ls\n", src, dst);
        fossil_move_free_argv(argv, argc);
        return rc ? 0 : 1;
    }
#else
    {
        char **argv;
        char *src = NULL, *dst = NULL;
        int argc, i, operands = 0;

        argv = fossil_move_argv(&argc);
        if (!argv) return 1;
        for (i = 1; i < argc; ++i) {
            const char *arg = argv[i];
            if (!strcmp(arg, "--") && i + 1 < argc) {
                ++i;
                if (!src) src = argv[i];
                else if (!dst) dst = argv[i];
                else ++operands;
                continue;
            }
            if (arg[0] == '-' && arg[1]) continue;
            if (!src) src = argv[i];
            else if (!dst) dst = argv[i];
            else ++operands;
        }

        if (!src || !dst) {
            fossil_io_printf("{red}move: SOURCE and DESTINATION are required{reset}\n");
            free(argv[0]); free(argv);
            return 1;
        }
        if (operands > 0) {
            fossil_io_printf("{red}move: too many operands{reset}\n");
            free(argv[0]); free(argv);
            return 1;
        }
        if (!fossil_move_exists(src)) {
            fossil_io_printf("{red}move: '%s': No such file or directory{reset}\n", src);
            free(argv[0]); free(argv); return 1;
        }
        if (exclude && fossil_move_match(exclude, src)) {
            free(argv[0]); free(argv); return 0;
        }

        if (fossil_move_exists(dst) && interactive && !force) {
            char answer[8];
            fossil_io_printf("replace '%s'? [y/N] ", dst);
            if (!fgets(answer, sizeof(answer), stdin) ||
                (answer[0] != 'y' && answer[0] != 'Y')) {
                free(argv[0]); free(argv); return 0;
            }
        }

        if (backup && fossil_move_exists(dst)) {
            size_t n = strlen(dst) + 2;
            char *bak = (char *)malloc(n);
            if (bak) {
                snprintf(bak, n, "%s~", dst);
                fossil_move_remove(bak);
                if (rename(dst, bak) != 0) {
                    fossil_io_printf("{red}move: could not create backup{reset}\n");
                    free(bak); free(argv[0]); free(argv); return 1;
                }
                free(bak);
            } else {
                fossil_io_printf("{red}move: out of memory{reset}\n");
                free(argv[0]); free(argv); return 1;
            }
        }

        if (atomic || fossil_move_is_dir(src) == 0) {
            if (rename(src, dst) == 0) {
                if (progress) fossil_io_printf("{cyan}moving:{reset} %s -> %s\n", src, dst);
            } else if (!atomic && fossil_move_is_dir(src)) {
                if (fossil_move_copy_dir(src, dst, exclude, progress) != 0) {
                    fossil_io_printf("{red}move: failed to copy directory{reset}\n");
                    free(argv[0]); free(argv); return 1;
                }
                fossil_move_remove(src);
            } else {
                if (fossil_move_copy_file(src, dst) != 0) {
                    fossil_io_printf("{red}move: failed to copy file{reset}\n");
                    free(argv[0]); free(argv); return 1;
                }
                fossil_move_remove(src);
                if (progress) fossil_io_printf("{cyan}moving:{reset} %s -> %s\n", src, dst);
            }
        } else {
            if (fossil_move_copy_dir(src, dst, exclude, progress) != 0) {
                fossil_io_printf("{red}move: failed to copy directory{reset}\n");
                free(argv[0]); free(argv); return 1;
            }
            fossil_move_remove(src);
        }

        free(argv[0]); free(argv);
        return 0;
    }
#endif
}
