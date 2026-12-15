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
#include "fossil/code/delete.h"

/**
 * @brief Delete files or directories while keeping safety behavior enabled by default.
 *        -h / --help shows usage; -r / --recursive enables directory deletion.
 *        -f / --force, -i / --interactive, -t / --trash, -w / --wipe, and
 *        -s / --shred control confirmation and removal method.
 *        -o / --older-than and -l / --larger-than provide age and size filters;
 *        -e / --empty deletes or processes empty targets.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <time.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#include <io.h>
#include <windows.h>
#include <shellapi.h>
#else
#include <dirent.h>
#include <unistd.h>
#include <fcntl.h>
#endif

static void delete_usage(void)
{
    fossil_io_puts("{bold}Usage:{reset} {cyan}delete{reset} [options] <path> [...]\n"
                   "  {green}-h{reset}, {green}--help{reset}                 Show this help\n"
                   "  {green}-r{reset}, {green}--recursive{reset}            Delete directories recursively\n"
                   "  {green}-f{reset}, {green}--force{reset}                Do not ask for confirmation\n"
                   "  {green}-i{reset}, {green}--interactive{reset}          Ask before each removal\n"
                   "  {green}-t{reset}, {green}--trash{reset}                Move items to the platform trash when possible\n"
                   "  {green}-w{reset}, {green}--wipe{reset}                 Wipe file contents before removal\n"
                   "  {green}-s{reset}, {green}--shred{reset}                Securely overwrite then remove files\n"
                   "  {green}-o{reset}, {green}--older-than <time>{reset}    e.g. 30d, 12h, 1y\n"
                   "  {green}-l{reset}, {green}--larger-than <size>{reset}   e.g. 10K, 5M, 1G\n"
                   "  {green}-e{reset}, {green}--empty{reset}                Act only on empty files/directories");
}

static double delete_parse_number(const char *text)
{
    char *end;
    double value;
    if (!text || !*text)
        return -1.0;
    value = strtod(text, &end);
    if (value < 0.0 || end == text)
        return -1.0;
    while (*end && isspace((unsigned char)*end))
        ++end;
    if (!*end)
        return value;
    switch (tolower((unsigned char)*end)) {
        case 'k': value *= 1024.0; break;
        case 'm': value *= 1024.0 * 1024.0; break;
        case 'g': value *= 1024.0 * 1024.0 * 1024.0; break;
        default: return -1.0;
    }
    return value;
}

static double delete_parse_seconds(const char *text)
{
    char *end;
    double value;
    if (!text || !*text)
        return -1.0;
    value = strtod(text, &end);
    if (value < 0.0 || end == text)
        return -1.0;
    while (*end && isspace((unsigned char)*end))
        ++end;
    if (!*end)
        return value;
    switch (tolower((unsigned char)*end)) {
        case 'h': value *= 3600.0; break;
        case 'd': value *= 86400.0; break;
        case 'w': value *= 604800.0; break;
        case 'm': value *= 30.0 * 86400.0; break;
        case 'y': value *= 365.0 * 86400.0; break;
        default: return -1.0;
    }
    return value;
}

static int delete_passes_filters(const char *path, const char *older_than,
                                 const char *larger_than, int empty)
{
    struct stat st;
    if (stat(path, &st) != 0)
        return 0;

    if (older_than) {
        double seconds = delete_parse_seconds(older_than);
        if (seconds >= 0.0 && difftime(time(NULL), st.st_mtime) < seconds)
            return 0;
    }
    if (larger_than) {
        double bytes = delete_parse_number(larger_than);
        if (bytes >= 0.0 && (double)st.st_size <= bytes)
            return 0;
    }
    if (empty) {
        if (S_ISDIR(st.st_mode)) {
            if (!delete_dir_is_empty(path))
                return 0;
        } else if (st.st_size != 0) {
            return 0;
        }
    }
    return 1;
}

static int delete_dir_is_empty(const char *path)
{
#ifdef _WIN32
    char pattern[MAX_PATH];
    WIN32_FIND_DATAA fd;
    HANDLE h;
    if (snprintf(pattern, sizeof(pattern), "%s\\*", path) >= (int)sizeof(pattern))
        return 0;
    h = FindFirstFileA(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE)
        return 1;
    do {
        if (strcmp(fd.cFileName, ".") && strcmp(fd.cFileName, "..")) {
            FindClose(h);
            return 0;
        }
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    return 1;
#else
    DIR *dir = opendir(path);
    struct dirent *entry;
    if (!dir)
        return 0;
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") && strcmp(entry->d_name, "..")) {
            closedir(dir);
            return 0;
        }
    }
    closedir(dir);
    return 1;
#endif
}

static int delete_confirm(const char *path, int force, int interactive)
{
    char answer[8];
    if (force)
        return 1;
    if (!interactive)
        return 1;
    fossil_io_printf("{yellow}Delete '{reset}{cyan}%s{reset}{yellow}'? [y/N]{reset} ", path);
    if (!fgets(answer, sizeof(answer), stdin))
        return 0;
    return answer[0] == 'y' || answer[0] == 'Y';
}

static int delete_shred_file(const char *path)
{
    FILE *fp;
    struct stat st;
    unsigned char buffer[4096];
    size_t i;
    if (stat(path, &st) != 0)
        return -1;
    fp = fopen(path, "r+b");
    if (!fp)
        return -1;
    memset(buffer, 0x00, sizeof(buffer));
    if (st.st_size > 0) {
        size_t remaining = (size_t)((st.st_size < 0) ? 0 : st.st_size);
        while (remaining) {
            size_t count = remaining < sizeof(buffer) ? remaining : sizeof(buffer);
            if (fwrite(buffer, 1, count, fp) != count) {
                fclose(fp);
                return -1;
            }
            remaining -= count;
        }
    }
    for (i = 0; i < sizeof(buffer); ++i)
        buffer[i] = (unsigned char)i;
    fflush(fp);
#ifdef _WIN32
    _commit(_fileno(fp));
#else
    fsync(fileno(fp));
#endif
    fclose(fp);
    return 0;
}

static int delete_trash_path(const char *path)
{
#ifdef _WIN32
    char mutable_path[MAX_PATH];
    SHFILEOPSTRUCTA op;
    size_t len;
    strncpy(mutable_path, path, sizeof(mutable_path) - 2);
    mutable_path[sizeof(mutable_path) - 1] = '\0';
    len = strlen(mutable_path);
    mutable_path[len + 1] = '\0';
    memset(&op, 0, sizeof(op));
    op.wFunc = FO_DELETE;
    op.pFrom = mutable_path;
    op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT;
    return SHFileOperationA(&op) == 0 && !op.fAnyOperationsAborted ? 0 : -1;
#else
    const char *home = getenv("HOME");
    char dir[4096], destination[8192];
    const char *name;
    FILE *info;
    if (!home)
        return -1;
    name = strrchr(path, '/');
    name = name ? name + 1 : path;
    if (snprintf(dir, sizeof(dir), "%s/.local/share/Trash/files", home) >= (int)sizeof(dir))
        return -1;
#ifdef _WIN32
#else
    {
        char command[8192];
        if (snprintf(command, sizeof(command), "mkdir -p \"%s\"", dir) >= (int)sizeof(command))
            return -1;
        if (system(command) != 0)
            return -1;
    }
#endif
    if (snprintf(destination, sizeof(destination), "%s/%s", dir, name) >= (int)sizeof(destination))
        return -1;
    if (rename(path, destination) != 0)
        return -1;
    if (snprintf(dir, sizeof(dir), "%s/.local/share/Trash/info", home) >= (int)sizeof(dir))
        return -1;
#ifdef _WIN32
#else
    {
        char command[8192];
        if (snprintf(command, sizeof(command), "mkdir -p \"%s\"", dir) >= (int)sizeof(command))
            return -1;
        system(command);
    }
#endif
    if (snprintf(destination, sizeof(destination), "%s/.local/share/Trash/info/%s.trashinfo", home, name) >= (int)sizeof(destination))
        return -1;
    info = fopen(destination, "w");
    if (info) {
        fprintf(info, "[Trash Info]\nDeletionDate=%ld\n", (long)time(NULL));
        fprintf(info, "Path=%s\n", path);
        fclose(info);
    }
    return 0;
#endif
}

static int delete_path(const char *path, int recursive, int force, int interactive,
                       int trash, int wipe, int shred,
                       const char *older_than, const char *larger_than, int empty)
{
    struct stat st;
    if (stat(path, &st) != 0)
        return errno == ENOENT ? 0 : -1;

    if (!delete_passes_filters(path, older_than, larger_than, empty))
        return 0;
    if (S_ISDIR(st.st_mode) && empty && !delete_dir_is_empty(path))
        return 0;

    if (trash) {
        if (!delete_confirm(path, force, interactive))
            return 0;
        return delete_trash_path(path) == 0 ? 0 : -1;
    }

    if (S_ISDIR(st.st_mode)) {
        DIR *dir;
        struct dirent *entry;
        char child[4096];
        if (!recursive)
            return delete_dir_is_empty(path) ? rmdir(path) : -1;
        if (!delete_confirm(path, force, interactive))
            return 0;
        dir = opendir(path);
        if (!dir)
            return -1;
        while ((entry = readdir(dir)) != NULL) {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
                continue;
            if (snprintf(child, sizeof(child), "%s%c%s", path,
                         FOSSIL_FILESYS_PATHSEP, entry->d_name) >= (int)sizeof(child))
                continue;
            delete_path(child, 1, force, interactive, 0, wipe, shred,
                        older_than, larger_than, 0);
        }
        closedir(dir);
        return rmdir(path);
    }

    if (!delete_confirm(path, force, interactive))
        return 0;
    if (wipe || shred) {
        if (delete_shred_file(path) != 0)
            return -1;
    }
    (void)wipe;
    (void)shred;
#ifdef _WIN32
    return _unlink(path);
#else
    return unlink(path);
#endif
}

int fossil_command_delete(int help, int recursive, int force,
                          int interactive, int trash, int wipe, int shred,
                          const char *older_than, const char *larger_than, int empty)
{
    char **targets = NULL;
    int target_count = 0;
    int status = 0;
    int i;

    if (help) {
        delete_usage();
        return 0;
    }

#ifdef _WIN32
    {
        int argc = 0;
        wchar_t **wargv = CommandLineToArgvW(GetCommandLineW(), &argc);
        if (wargv) {
            targets = calloc((size_t)argc, sizeof(*targets));
            for (i = 0; i < argc; ++i) {
                int len = WideCharToMultiByte(CP_UTF8, 0, wargv[i], -1, NULL, 0, NULL, NULL);
                targets[i] = calloc((size_t)len + 1, 1);
                WideCharToMultiByte(CP_UTF8, 0, wargv[i], -1, targets[i], len, NULL, NULL);
            }
            target_count = argc;
            LocalFree(wargv);
        }
    }
#else
    {
        FILE *fp = fopen("/proc/self/cmdline", "rb");
        if (fp) {
            char *buffer = NULL;
            long length;
            size_t used;
            fseek(fp, 0, SEEK_END);
            length = ftell(fp);
            rewind(fp);
            if (length > 0) {
                buffer = calloc((size_t)length + 1, 1);
                used = fread(buffer, 1, (size_t)length, fp);
                if (used) {
                    targets = calloc((size_t)length, sizeof(*targets));
                    targets[target_count++] = buffer;
                    for (i = 0; i < (int)used - 1; ++i) {
                        if (buffer[i] == '\0')
                            targets[target_count++] = &buffer[i + 1];
                    }
                }
            }
            fclose(fp);
            (void)length;
        }
    }
#endif

    if (!targets || target_count < 2) {
        fossil_io_printf("{red,bold}delete:{reset} no target paths specified\n");
        return 1;
    }

    for (i = 1; i < target_count; ++i) {
        const char *arg = targets[i];
        if (!arg || !*arg)
            continue;
        if (strcmp(arg, "-h") == 0 || strcmp(arg, "--help") == 0) {
            delete_usage();
            continue;
        }
        if (strcmp(arg, "-r") == 0 || strcmp(arg, "--recursive") == 0 ||
            strcmp(arg, "-f") == 0 || strcmp(arg, "--force") == 0 ||
            strcmp(arg, "-i") == 0 || strcmp(arg, "--interactive") == 0 ||
            strcmp(arg, "-t") == 0 || strcmp(arg, "--trash") == 0 ||
            strcmp(arg, "-w") == 0 || strcmp(arg, "--wipe") == 0 ||
            strcmp(arg, "-s") == 0 || strcmp(arg, "--shred") == 0 ||
            strcmp(arg, "-e") == 0 || strcmp(arg, "--empty") == 0)
            continue;
        if (strcmp(arg, "-o") == 0 || strcmp(arg, "--older-than") == 0 ||
            strcmp(arg, "-l") == 0 || strcmp(arg, "--larger-than") == 0) {
            ++i;
            continue;
        }
        if (strncmp(arg, "--older-than=", 13) == 0 ||
            strncmp(arg, "--larger-than=", 13) == 0)
            continue;
        if (arg[0] == '-')
            continue;
        if (delete_path(arg, recursive, force, interactive, trash, wipe, shred,
                        older_than, larger_than, empty) != 0)
            status = 1;
    }

#ifdef _WIN32
    if (targets) {
        for (i = 0; i < target_count; ++i)
            free(targets[i]);
        free(targets);
    }
#else
    if (targets) {
        if (target_count > 0)
            free(targets[0]);
        free(targets);
    }
#endif
    return status;
}
