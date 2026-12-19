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
#include "fossil/code/tui.h"
#include "fossil/code/magic.h"
#include "fossil/code/commands.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <io.h>
#include <process.h>
#define shark_isatty _isatty
#define SHARK_STDOUT_FILENO 1
#else
#include <unistd.h>
#include <sys/wait.h>
#define shark_isatty isatty
#define SHARK_STDOUT_FILENO STDOUT_FILENO
#endif

/* -------------------------------------------------------------------------- */
/* Limits                                                                     */
/* -------------------------------------------------------------------------- */

#define SHARK_TUI_MAX_ARGS     64
#define SHARK_TUI_ARG_LEN     512
#define SHARK_TUI_LINE_LEN   1024

/* -------------------------------------------------------------------------- */
/* TTY + progress + confirm (shared API)                                      */
/* -------------------------------------------------------------------------- */

int shark_tui_available(void)
{
    return shark_isatty(SHARK_STDOUT_FILENO) ? 1 : 0;
}

static int shark_tui_progress_active = 0;

void shark_tui_progress(int percent)
{
    if (!shark_tui_available())
        return;
    if (percent < 0)
        percent = 0;
    if (percent > 100)
        percent = 100;
    fossil_fi_widget_show_progress(percent);
    shark_tui_progress_active = 1;
}

void shark_tui_progress_done(void)
{
    if (!shark_tui_progress_active)
        return;
    fossil_fi_widget_show_progress(100);
    fossil_io_puts("");
    shark_tui_progress_active = 0;
}

static int shark_tui_confirm_fgets(const char *prompt)
{
    char answer[16];

    fossil_io_printf("{yellow}%s [y/N]{reset} ", prompt ? prompt : "Continue?");
    if (!fgets(answer, sizeof(answer), stdin))
        return 0;
    return answer[0] == 'y' || answer[0] == 'Y';
}

int shark_tui_confirm(const char *prompt, int force)
{
    if (force)
        return 1;

    if (shark_tui_available()) {
        const char *choices[] = { "No", "Yes" };
        int idx = fossil_fi_widget_display_menu(
            prompt && *prompt ? prompt : "Confirm action?",
            choices, 2);
        return idx == 1;
    }
    return shark_tui_confirm_fgets(prompt);
}

int shark_tui_confirm_path(const char *path, int force, const char *danger)
{
    char prompt[SHARK_TUI_ARG_LEN];

    if (force)
        return 1;
    if (danger && *danger)
        fossil_io_printf("{red,bold}Danger:{reset} %s\n", danger);
    if (path && *path)
        snprintf(prompt, sizeof(prompt), "Proceed with '%s'?", path);
    else
        snprintf(prompt, sizeof(prompt), "Proceed?");
    return shark_tui_confirm(prompt, 0);
}

void shark_tui_show_danger(const char *path)
{
    fossil_ti_danger_item_t item;

    if (!path || !*path)
        return;

    memset(&item, 0, sizeof(item));
    fossil_it_magic_danger_analyze(path, &item);

    if (item.level <= FOSSIL_TI_DANGER_NONE &&
        !item.contains_secrets && !item.world_writable && !item.is_symlink &&
        !item.contains_code && !item.contains_vcs && !item.suspicious_extension)
        return;

    fossil_io_printf("{yellow,bold}Safety:{reset} %s\n", path);
    if (item.contains_secrets)
        fossil_io_printf("  {red}may contain secrets{reset}\n");
    if (item.contains_code)
        fossil_io_printf("  {yellow}appears to be source/code{reset}\n");
    if (item.contains_vcs)
        fossil_io_printf("  {yellow}version control metadata{reset}\n");
    if (item.world_writable)
        fossil_io_printf("  {yellow}world-writable{reset}\n");
    if (item.is_symlink)
        fossil_io_printf("  {yellow}symlink{reset}\n");
    if (item.suspicious_extension)
        fossil_io_printf("  {yellow}suspicious extension{reset}\n");
    if (item.large_size)
        fossil_io_printf("  {dim}large target{reset}\n");
    if (item.level >= FOSSIL_TI_DANGER_HIGH)
        fossil_io_printf("  {red,bold}danger level: high/critical{reset}\n");
}

/* -------------------------------------------------------------------------- */
/* Input helpers                                                              */
/* -------------------------------------------------------------------------- */

static void shark_tui_trim(char *s)
{
    char *end;
    if (!s)
        return;
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r')
        memmove(s, s + 1, strlen(s));
    end = s + strlen(s);
    while (end > s && (end[-1] == ' ' || end[-1] == '\t' ||
                       end[-1] == '\n' || end[-1] == '\r'))
        *--end = '\0';
}

/** Read a line from stdin. Returns 0 on success, -1 on EOF/empty cancel. */
static int shark_tui_read_line(const char *prompt, char *out, size_t out_sz)
{
    if (!out || out_sz == 0)
        return -1;
    out[0] = '\0';
    fossil_io_printf("{cyan}%s{reset} ", prompt ? prompt : ">");
    if (!fgets(out, (int)out_sz, stdin))
        return -1;
    shark_tui_trim(out);
    return out[0] ? 0 : -1;
}

/**
 * Fi menu picker. Returns selected index, or -1 on cancel/error.
 * labels must remain valid for the call.
 */
static int shark_tui_pick(const char *prompt, const char **labels, int count)
{
    int idx;
    if (count <= 0)
        return -1;
    if (!shark_tui_available()) {
        int i;
        fossil_io_printf("{blue,bold}%s{reset}\n", prompt ? prompt : "Choose:");
        for (i = 0; i < count; ++i)
            fossil_io_printf("  {white}%d{reset}) %s\n", i + 1, labels[i]);
        {
            char line[32];
            fossil_io_printf("{cyan}Number (blank=cancel):{reset} ");
            if (!fgets(line, sizeof(line), stdin))
                return -1;
            i = atoi(line);
            if (i < 1 || i > count)
                return -1;
            return i - 1;
        }
    }
    idx = fossil_fi_widget_display_menu(prompt ? prompt : "Choose:", labels, count);
    if (idx < 0 || idx >= count)
        return -1;
    return idx;
}

/** Toggle boolean flag via Fi menu. Returns new value. */
static int shark_tui_toggle(const char *name, int current)
{
    char prompt[256];
    const char *labels[] = { "Off", "On", "Leave as-is" };
    int idx;

    snprintf(prompt, sizeof(prompt), "%s (currently %s)",
             name, current ? "On" : "Off");
    idx = shark_tui_pick(prompt, labels, 3);
    if (idx == 0)
        return 0;
    if (idx == 1)
        return 1;
    return current;
}

/* -------------------------------------------------------------------------- */
/* Argv builder + exec                                                        */
/* -------------------------------------------------------------------------- */

typedef struct {
    char storage[SHARK_TUI_MAX_ARGS][SHARK_TUI_ARG_LEN];
    char *argv[SHARK_TUI_MAX_ARGS + 1];
    int argc;
} shark_tui_argv_t;

static void shark_tui_argv_init(shark_tui_argv_t *a, const char *argv0)
{
    memset(a, 0, sizeof(*a));
    snprintf(a->storage[0], SHARK_TUI_ARG_LEN, "%s",
             argv0 && *argv0 ? argv0 : "shark");
    a->argv[0] = a->storage[0];
    a->argc = 1;
}

static int shark_tui_argv_push(shark_tui_argv_t *a, const char *token)
{
    if (!token || !*token)
        return 0;
    if (a->argc >= SHARK_TUI_MAX_ARGS)
        return -1;
    snprintf(a->storage[a->argc], SHARK_TUI_ARG_LEN, "%s", token);
    a->argv[a->argc] = a->storage[a->argc];
    a->argc++;
    a->argv[a->argc] = NULL;
    return 0;
}

static int shark_tui_argv_push_flag(shark_tui_argv_t *a, int enabled, const char *flag)
{
    return enabled ? shark_tui_argv_push(a, flag) : 0;
}

static void shark_tui_argv_print(const shark_tui_argv_t *a)
{
    int i;
    fossil_io_printf("{blue,bold}Command:{reset}");
    for (i = 0; i < a->argc; ++i)
        fossil_io_printf(" {white}%s{reset}", a->argv[i]);
    fossil_io_puts("");
}

/**
 * Preview, confirm, optionally show danger on path args, then exec.
 * Does not return on successful exec. Returns status if user cancels or exec fails.
 */
static int shark_tui_run_argv(shark_tui_argv_t *a, int show_danger_on_paths)
{
    int i;

    if (a->argc < 2) {
        fossil_io_puts("{red}tui: nothing to run{reset}");
        return 1;
    }

    if (show_danger_on_paths) {
        for (i = 2; i < a->argc; ++i) {
            if (a->argv[i][0] == '-')
                continue;
            shark_tui_show_danger(a->argv[i]);
        }
    }

    shark_tui_argv_print(a);
    if (!shark_tui_confirm("Run this command?", 0)) {
        fossil_io_puts("{dim}cancelled{reset}");
        return 0;
    }

#ifdef _WIN32
    {
        intptr_t rc = _spawnvp(_P_WAIT, a->argv[0], (const char *const *)a->argv);
        if (rc < 0) {
            fossil_io_printf("{red}tui: failed to spawn %s{reset}\n", a->argv[0]);
            return 1;
        }
        return (int)rc;
    }
#else
    {
        pid_t pid = fork();
        if (pid < 0) {
            fossil_io_puts("{red}tui: fork failed{reset}");
            return 1;
        }
        if (pid == 0) {
            execvp(a->argv[0], a->argv);
            _exit(127);
        }
        {
            int status = 0;
            if (waitpid(pid, &status, 0) < 0)
                return 1;
            if (WIFEXITED(status))
                return WEXITSTATUS(status);
            return 1;
        }
    }
#endif
}

/* -------------------------------------------------------------------------- */
/* Path collectors                                                            */
/* -------------------------------------------------------------------------- */

/** Push one required path; returns -1 if user cancels. */
static int shark_tui_need_path(shark_tui_argv_t *a, const char *prompt)
{
    char line[SHARK_TUI_LINE_LEN];
    if (shark_tui_read_line(prompt, line, sizeof(line)) != 0) {
        fossil_io_puts("{dim}cancelled{reset}");
        return -1;
    }
    return shark_tui_argv_push(a, line);
}

/** Push zero or more paths until empty line. */
static int shark_tui_need_paths(shark_tui_argv_t *a, const char *prompt, int min_count)
{
    int got = 0;
    fossil_io_printf("{dim}%s (empty line when done){reset}\n", prompt);
    for (;;) {
        char line[SHARK_TUI_LINE_LEN];
        fossil_io_printf("{cyan}path>{reset} ");
        if (!fgets(line, sizeof(line), stdin))
            break;
        shark_tui_trim(line);
        if (!line[0])
            break;
        if (shark_tui_argv_push(a, line) != 0)
            return -1;
        got++;
    }
    if (got < min_count) {
        fossil_io_printf("{red}tui: need at least %d path(s){reset}\n", min_count);
        return -1;
    }
    return 0;
}

/* -------------------------------------------------------------------------- */
/* Per-command wizards                                                        */
/* -------------------------------------------------------------------------- */

static int wizard_help(const char *argv0)
{
    shark_tui_argv_t a;
    const char *modes[] = {
        "General help",
        "Examples for a command",
        "Ask-mode for a command",
        "Cancel"
    };
    int mode = shark_tui_pick("Help mode", modes, 4);
    char cmd[SHARK_TUI_ARG_LEN];

    if (mode < 0 || mode == 3)
        return 0;

    shark_tui_argv_init(&a, argv0);
    shark_tui_argv_push(&a, "help");

    if (mode == 0)
        return shark_tui_run_argv(&a, 0);

    if (shark_tui_read_line("Command name:", cmd, sizeof(cmd)) != 0)
        return 0;
    shark_tui_argv_push(&a, cmd);
    if (mode == 1)
        shark_tui_argv_push(&a, "--examples");
    else
        shark_tui_argv_push(&a, "--ask");
    return shark_tui_run_argv(&a, 0);
}

static int wizard_show(const char *argv0)
{
    shark_tui_argv_t a;
    int all = 0, long_fmt = 0, human = 0, recursive = 0, by_time = 0;
    char match[SHARK_TUI_ARG_LEN] = {0};
    char size[SHARK_TUI_ARG_LEN] = {0};
    char type[SHARK_TUI_ARG_LEN] = {0};
    char depth[SHARK_TUI_ARG_LEN] = {0};
    int editing = 1;

    shark_tui_argv_init(&a, argv0);
    shark_tui_argv_push(&a, "show");

    while (editing) {
        const char *items[] = {
            "Toggle --all",
            "Toggle --long",
            "Toggle --human-readable",
            "Toggle --recursive",
            "Toggle --time",
            "Set --match REGEX",
            "Set --size FILTER",
            "Set --type FILTER",
            "Set --depth N",
            "Add path(s) and run",
            "Cancel"
        };
        int c = shark_tui_pick("show — options", items, 11);
        if (c < 0 || c == 10)
            return 0;
        switch (c) {
        case 0: all = shark_tui_toggle("--all", all); break;
        case 1: long_fmt = shark_tui_toggle("--long", long_fmt); break;
        case 2: human = shark_tui_toggle("--human-readable", human); break;
        case 3: recursive = shark_tui_toggle("--recursive", recursive); break;
        case 4: by_time = shark_tui_toggle("--time", by_time); break;
        case 5:
            if (shark_tui_read_line("--match:", match, sizeof(match)) != 0)
                match[0] = '\0';
            break;
        case 6:
            if (shark_tui_read_line("--size (small|medium|large|bytes):", size, sizeof(size)) != 0)
                size[0] = '\0';
            break;
        case 7:
            if (shark_tui_read_line("--type (file|dir|...):", type, sizeof(type)) != 0)
                type[0] = '\0';
            break;
        case 8:
            if (shark_tui_read_line("--depth:", depth, sizeof(depth)) != 0)
                depth[0] = '\0';
            break;
        case 9:
            editing = 0;
            break;
        }
    }

    shark_tui_argv_push_flag(&a, all, "--all");
    shark_tui_argv_push_flag(&a, long_fmt, "--long");
    shark_tui_argv_push_flag(&a, human, "--human-readable");
    shark_tui_argv_push_flag(&a, recursive, "--recursive");
    shark_tui_argv_push_flag(&a, by_time, "--time");
    if (match[0]) {
        shark_tui_argv_push(&a, "--match");
        shark_tui_argv_push(&a, match);
    }
    if (size[0]) {
        shark_tui_argv_push(&a, "--size");
        shark_tui_argv_push(&a, size);
    }
    if (type[0]) {
        shark_tui_argv_push(&a, "--type");
        shark_tui_argv_push(&a, type);
    }
    if (depth[0]) {
        shark_tui_argv_push(&a, "--depth");
        shark_tui_argv_push(&a, depth);
    }
    if (shark_tui_need_paths(&a, "Paths to list", 0) != 0)
        return 0;
    return shark_tui_run_argv(&a, 0);
}

static int wizard_search(const char *argv0)
{
    shark_tui_argv_t a;
    int recursive = 1, ignore_case = 0;
    char name[SHARK_TUI_ARG_LEN] = {0};
    char content[SHARK_TUI_ARG_LEN] = {0};
    char type[SHARK_TUI_ARG_LEN] = {0};
    char size[SHARK_TUI_ARG_LEN] = {0};
    char depth[SHARK_TUI_ARG_LEN] = {0};
    int editing = 1;

    shark_tui_argv_init(&a, argv0);
    shark_tui_argv_push(&a, "search");

    while (editing) {
        const char *items[] = {
            "Toggle --recursive",
            "Toggle --ignore-case",
            "Set --name PATTERN",
            "Set --content TEXT",
            "Set --type FILTER",
            "Set --size FILTER",
            "Set --max-depth N",
            "Add start path(s) and run",
            "Cancel"
        };
        int c = shark_tui_pick("search — options", items, 9);
        if (c < 0 || c == 8)
            return 0;
        switch (c) {
        case 0: recursive = shark_tui_toggle("--recursive", recursive); break;
        case 1: ignore_case = shark_tui_toggle("--ignore-case", ignore_case); break;
        case 2:
            if (shark_tui_read_line("--name:", name, sizeof(name)) != 0)
                name[0] = '\0';
            break;
        case 3:
            if (shark_tui_read_line("--content:", content, sizeof(content)) != 0)
                content[0] = '\0';
            break;
        case 4:
            if (shark_tui_read_line("--type:", type, sizeof(type)) != 0)
                type[0] = '\0';
            break;
        case 5:
            if (shark_tui_read_line("--size:", size, sizeof(size)) != 0)
                size[0] = '\0';
            break;
        case 6:
            if (shark_tui_read_line("--max-depth:", depth, sizeof(depth)) != 0)
                depth[0] = '\0';
            break;
        case 7:
            editing = 0;
            break;
        }
    }

    if (!name[0] && !content[0]) {
        fossil_io_puts("{red}search: set --name and/or --content first{reset}");
        return 0;
    }

    shark_tui_argv_push_flag(&a, recursive, "--recursive");
    shark_tui_argv_push_flag(&a, ignore_case, "--ignore-case");
    if (name[0]) {
        shark_tui_argv_push(&a, "--name");
        shark_tui_argv_push(&a, name);
    }
    if (content[0]) {
        shark_tui_argv_push(&a, "--content");
        shark_tui_argv_push(&a, content);
    }
    if (type[0]) {
        shark_tui_argv_push(&a, "--type");
        shark_tui_argv_push(&a, type);
    }
    if (size[0]) {
        shark_tui_argv_push(&a, "--size");
        shark_tui_argv_push(&a, size);
    }
    if (depth[0]) {
        shark_tui_argv_push(&a, "--max-depth");
        shark_tui_argv_push(&a, depth);
    }
    if (shark_tui_need_paths(&a, "Start directories (optional)", 0) != 0)
        return 0;
    return shark_tui_run_argv(&a, 0);
}

static int wizard_copy(const char *argv0)
{
    shark_tui_argv_t a;
    int recursive = 0, update = 0, parents = 0, checksum = 0;
    int progress = 1, interactive = 0, force = 0;
    char exclude[SHARK_TUI_ARG_LEN] = {0};
    char include[SHARK_TUI_ARG_LEN] = {0};
    int editing = 1;

    shark_tui_argv_init(&a, argv0);
    shark_tui_argv_push(&a, "copy");

    while (editing) {
        const char *items[] = {
            "Toggle --recursive",
            "Toggle --update",
            "Toggle --parents",
            "Toggle --checksum",
            "Toggle --progress",
            "Toggle --interactive",
            "Toggle --force",
            "Set --exclude PATTERN",
            "Set --include PATTERN",
            "Add SOURCE... DEST and run",
            "Cancel"
        };
        int c = shark_tui_pick("copy — options", items, 11);
        if (c < 0 || c == 10)
            return 0;
        switch (c) {
        case 0: recursive = shark_tui_toggle("--recursive", recursive); break;
        case 1: update = shark_tui_toggle("--update", update); break;
        case 2: parents = shark_tui_toggle("--parents", parents); break;
        case 3: checksum = shark_tui_toggle("--checksum", checksum); break;
        case 4: progress = shark_tui_toggle("--progress", progress); break;
        case 5: interactive = shark_tui_toggle("--interactive", interactive); break;
        case 6: force = shark_tui_toggle("--force", force); break;
        case 7:
            if (shark_tui_read_line("--exclude:", exclude, sizeof(exclude)) != 0)
                exclude[0] = '\0';
            break;
        case 8:
            if (shark_tui_read_line("--include:", include, sizeof(include)) != 0)
                include[0] = '\0';
            break;
        case 9:
            editing = 0;
            break;
        }
    }

    shark_tui_argv_push_flag(&a, recursive, "--recursive");
    shark_tui_argv_push_flag(&a, update, "--update");
    shark_tui_argv_push_flag(&a, parents, "--parents");
    shark_tui_argv_push_flag(&a, checksum, "--checksum");
    shark_tui_argv_push_flag(&a, progress, "--progress");
    shark_tui_argv_push_flag(&a, interactive, "--interactive");
    shark_tui_argv_push_flag(&a, force, "--force");
    if (exclude[0]) {
        shark_tui_argv_push(&a, "--exclude");
        shark_tui_argv_push(&a, exclude);
    }
    if (include[0]) {
        shark_tui_argv_push(&a, "--include");
        shark_tui_argv_push(&a, include);
    }
    if (shark_tui_need_paths(&a, "Sources then DESTINATION (last path is dest)", 2) != 0)
        return 0;
    return shark_tui_run_argv(&a, 1);
}

static int wizard_move(const char *argv0)
{
    shark_tui_argv_t a;
    int force = 0, interactive = 1, backup = 0, atomic = 0, progress = 0;
    char exclude[SHARK_TUI_ARG_LEN] = {0};
    int editing = 1;

    shark_tui_argv_init(&a, argv0);
    shark_tui_argv_push(&a, "move");

    while (editing) {
        const char *items[] = {
            "Toggle --force",
            "Toggle --interactive",
            "Toggle --backup",
            "Toggle --atomic",
            "Toggle --progress",
            "Set --exclude PATTERN",
            "Add SOURCE... DEST and run",
            "Cancel"
        };
        int c = shark_tui_pick("move — options", items, 8);
        if (c < 0 || c == 7)
            return 0;
        switch (c) {
        case 0: force = shark_tui_toggle("--force", force); break;
        case 1: interactive = shark_tui_toggle("--interactive", interactive); break;
        case 2: backup = shark_tui_toggle("--backup", backup); break;
        case 3: atomic = shark_tui_toggle("--atomic", atomic); break;
        case 4: progress = shark_tui_toggle("--progress", progress); break;
        case 5:
            if (shark_tui_read_line("--exclude:", exclude, sizeof(exclude)) != 0)
                exclude[0] = '\0';
            break;
        case 6:
            editing = 0;
            break;
        }
    }

    shark_tui_argv_push_flag(&a, force, "--force");
    shark_tui_argv_push_flag(&a, interactive, "--interactive");
    shark_tui_argv_push_flag(&a, backup, "--backup");
    shark_tui_argv_push_flag(&a, atomic, "--atomic");
    shark_tui_argv_push_flag(&a, progress, "--progress");
    if (exclude[0]) {
        shark_tui_argv_push(&a, "--exclude");
        shark_tui_argv_push(&a, exclude);
    }
    if (shark_tui_need_paths(&a, "Sources then DESTINATION", 2) != 0)
        return 0;
    return shark_tui_run_argv(&a, 1);
}

static int wizard_delete(const char *argv0)
{
    shark_tui_argv_t a;
    int recursive = 0, force = 0, interactive = 1;
    int trash = 0, wipe = 0, shred = 0, empty = 0;
    char older[SHARK_TUI_ARG_LEN] = {0};
    char larger[SHARK_TUI_ARG_LEN] = {0};
    int editing = 1;

    shark_tui_argv_init(&a, argv0);
    shark_tui_argv_push(&a, "delete");

    while (editing) {
        const char *items[] = {
            "Toggle --recursive",
            "Toggle --force",
            "Toggle --interactive",
            "Toggle --trash",
            "Toggle --wipe",
            "Toggle --shred",
            "Toggle --empty",
            "Set --older-than SPEC",
            "Set --larger-than SPEC",
            "Add path(s) and run",
            "Cancel"
        };
        int c = shark_tui_pick("delete — options", items, 11);
        if (c < 0 || c == 10)
            return 0;
        switch (c) {
        case 0: recursive = shark_tui_toggle("--recursive", recursive); break;
        case 1: force = shark_tui_toggle("--force", force); break;
        case 2: interactive = shark_tui_toggle("--interactive", interactive); break;
        case 3: trash = shark_tui_toggle("--trash", trash); break;
        case 4: wipe = shark_tui_toggle("--wipe", wipe); break;
        case 5: shred = shark_tui_toggle("--shred", shred); break;
        case 6: empty = shark_tui_toggle("--empty", empty); break;
        case 7:
            if (shark_tui_read_line("--older-than:", older, sizeof(older)) != 0)
                older[0] = '\0';
            break;
        case 8:
            if (shark_tui_read_line("--larger-than:", larger, sizeof(larger)) != 0)
                larger[0] = '\0';
            break;
        case 9:
            editing = 0;
            break;
        }
    }

    if (force && interactive) {
        fossil_io_puts("{yellow}note:{reset} --force disables prompts; turning --interactive off.");
        interactive = 0;
    }

    shark_tui_argv_push_flag(&a, recursive, "--recursive");
    shark_tui_argv_push_flag(&a, force, "--force");
    shark_tui_argv_push_flag(&a, interactive, "--interactive");
    shark_tui_argv_push_flag(&a, trash, "--trash");
    shark_tui_argv_push_flag(&a, wipe, "--wipe");
    shark_tui_argv_push_flag(&a, shred, "--shred");
    shark_tui_argv_push_flag(&a, empty, "--empty");
    if (older[0]) {
        shark_tui_argv_push(&a, "--older-than");
        shark_tui_argv_push(&a, older);
    }
    if (larger[0]) {
        shark_tui_argv_push(&a, "--larger-than");
        shark_tui_argv_push(&a, larger);
    }
    if (shark_tui_need_paths(&a, "Paths to delete", 1) != 0)
        return 0;
    return shark_tui_run_argv(&a, 1);
}

static int wizard_merge(const char *argv0)
{
    shark_tui_argv_t a;
    int force = 0, interactive = 0, backup = 0, progress = 1;
    const char *strategy = "ours";
    char exclude[SHARK_TUI_ARG_LEN] = {0};
    int editing = 1;

    shark_tui_argv_init(&a, argv0);
    shark_tui_argv_push(&a, "merge");

    while (editing) {
        const char *items[] = {
            "Choose --strategy",
            "Toggle --force",
            "Toggle --interactive",
            "Toggle --backup",
            "Toggle --progress",
            "Set --exclude PATTERN",
            "Add SOURCE... DEST and run",
            "Cancel"
        };
        int c = shark_tui_pick("merge — options", items, 8);
        if (c < 0 || c == 7)
            return 0;
        switch (c) {
        case 0: {
            const char *strats[] = { "ours", "theirs", "union", "skip", "recursive" };
            int s = shark_tui_pick("Merge strategy", strats, 5);
            if (s >= 0)
                strategy = strats[s];
            break;
        }
        case 1: force = shark_tui_toggle("--force", force); break;
        case 2: interactive = shark_tui_toggle("--interactive", interactive); break;
        case 3: backup = shark_tui_toggle("--backup", backup); break;
        case 4: progress = shark_tui_toggle("--progress", progress); break;
        case 5:
            if (shark_tui_read_line("--exclude:", exclude, sizeof(exclude)) != 0)
                exclude[0] = '\0';
            break;
        case 6:
            editing = 0;
            break;
        }
    }

    shark_tui_argv_push(&a, "--strategy");
    shark_tui_argv_push(&a, strategy);
    shark_tui_argv_push_flag(&a, force, "--force");
    shark_tui_argv_push_flag(&a, interactive, "--interactive");
    shark_tui_argv_push_flag(&a, backup, "--backup");
    shark_tui_argv_push_flag(&a, progress, "--progress");
    if (exclude[0]) {
        shark_tui_argv_push(&a, "--exclude");
        shark_tui_argv_push(&a, exclude);
    }
    if (shark_tui_need_paths(&a, "Sources then DESTINATION", 2) != 0)
        return 0;
    return shark_tui_run_argv(&a, 1);
}

static int wizard_archive(const char *argv0)
{
    shark_tui_argv_t a;
    int create = 0, extract = 0, list = 0, progress = 1;
    char file[SHARK_TUI_ARG_LEN] = {0};
    char compress[SHARK_TUI_ARG_LEN] = {0};
    char exclude[SHARK_TUI_ARG_LEN] = {0};
    int editing = 1;

    shark_tui_argv_init(&a, argv0);
    shark_tui_argv_push(&a, "archive");

    {
        const char *actions[] = { "create", "extract", "list", "Cancel" };
        int act = shark_tui_pick("archive action", actions, 4);
        if (act < 0 || act == 3)
            return 0;
        create = (act == 0);
        extract = (act == 1);
        list = (act == 2);
    }

    while (editing) {
        const char *items[] = {
            "Set --file NAME",
            "Toggle --progress",
            "Set --compress LEVEL",
            "Set --exclude PATH",
            "Add member path(s) and run",
            "Cancel"
        };
        int c = shark_tui_pick("archive — options", items, 6);
        if (c < 0 || c == 5)
            return 0;
        switch (c) {
        case 0:
            if (shark_tui_read_line("--file:", file, sizeof(file)) != 0)
                file[0] = '\0';
            break;
        case 1: progress = shark_tui_toggle("--progress", progress); break;
        case 2:
            if (shark_tui_read_line("--compress (1-9 or gzip):", compress, sizeof(compress)) != 0)
                compress[0] = '\0';
            break;
        case 3:
            if (shark_tui_read_line("--exclude:", exclude, sizeof(exclude)) != 0)
                exclude[0] = '\0';
            break;
        case 4:
            editing = 0;
            break;
        }
    }

    if (!file[0]) {
        fossil_io_puts("{red}archive: --file is required{reset}");
        return 0;
    }

    shark_tui_argv_push_flag(&a, create, "--create");
    shark_tui_argv_push_flag(&a, extract, "--extract");
    shark_tui_argv_push_flag(&a, list, "--list");
    shark_tui_argv_push(&a, "--file");
    shark_tui_argv_push(&a, file);
    shark_tui_argv_push_flag(&a, progress, "--progress");
    if (compress[0]) {
        shark_tui_argv_push(&a, "--compress");
        shark_tui_argv_push(&a, compress);
    }
    if (exclude[0]) {
        shark_tui_argv_push(&a, "--exclude");
        shark_tui_argv_push(&a, exclude);
    }
    if (create) {
        if (shark_tui_need_paths(&a, "Paths to include in archive", 1) != 0)
            return 0;
    }
    return shark_tui_run_argv(&a, create ? 1 : 0);
}

static int wizard_undo(const char *argv0)
{
    shark_tui_argv_t a;
    const char *modes[] = {
        "List history (--list)",
        "Undo last (--last)",
        "Undo specific file (--file)",
        "Cancel"
    };
    int mode = shark_tui_pick("undo", modes, 4);
    int interactive = 1;

    if (mode < 0 || mode == 3)
        return 0;

    shark_tui_argv_init(&a, argv0);
    shark_tui_argv_push(&a, "undo");

    if (mode == 0) {
        shark_tui_argv_push(&a, "--list");
        return shark_tui_run_argv(&a, 0);
    }

    interactive = shark_tui_toggle("--interactive", interactive);
    shark_tui_argv_push_flag(&a, interactive, "--interactive");

    if (mode == 1) {
        shark_tui_argv_push(&a, "--last");
        return shark_tui_run_argv(&a, 0);
    }

    {
        char file[SHARK_TUI_ARG_LEN];
        if (shark_tui_read_line("--file path:", file, sizeof(file)) != 0)
            return 0;
        shark_tui_argv_push(&a, "--file");
        shark_tui_argv_push(&a, file);
        return shark_tui_run_argv(&a, 1);
    }
}

static int wizard_rename(const char *argv0)
{
    shark_tui_argv_t a;
    int force = 0, interactive = 1, backup = 0, dry_run = 0;
    int editing = 1;

    shark_tui_argv_init(&a, argv0);
    shark_tui_argv_push(&a, "rename");

    while (editing) {
        const char *items[] = {
            "Toggle --force",
            "Toggle --interactive",
            "Toggle --backup",
            "Toggle --dry-run",
            "Set SOURCE and DEST and run",
            "Cancel"
        };
        int c = shark_tui_pick("rename — options", items, 6);
        if (c < 0 || c == 5)
            return 0;
        switch (c) {
        case 0: force = shark_tui_toggle("--force", force); break;
        case 1: interactive = shark_tui_toggle("--interactive", interactive); break;
        case 2: backup = shark_tui_toggle("--backup", backup); break;
        case 3: dry_run = shark_tui_toggle("--dry-run", dry_run); break;
        case 4:
            editing = 0;
            break;
        }
    }

    shark_tui_argv_push_flag(&a, force, "--force");
    shark_tui_argv_push_flag(&a, interactive, "--interactive");
    shark_tui_argv_push_flag(&a, backup, "--backup");
    shark_tui_argv_push_flag(&a, dry_run, "--dry-run");
    if (shark_tui_need_path(&a, "SOURCE:") != 0)
        return 0;
    if (shark_tui_need_path(&a, "DESTINATION:") != 0)
        return 0;
    return shark_tui_run_argv(&a, 1);
}

/* -------------------------------------------------------------------------- */
/* Palette                                                                    */
/* -------------------------------------------------------------------------- */

static void shark_tui_banner(void)
{
    fossil_io_printf("{blue,bold}%s{reset} {cyan}%s{reset} — Fossil Fi TUI\n",
                     FOSSIL_APP_NAME, FOSSIL_APP_VERSION);
    fossil_io_puts("Wizards collect flags and paths, preview the CLI, then run shark.");
    fossil_io_puts("{dim}Blank path line / Cancel aborts. Non-TTY sessions are rejected.{reset}");
    fossil_io_puts("");
}

static int shark_tui_palette(const char *argv0)
{
    static const char *labels[] = {
        "Help",
        "Show",
        "Search",
        "Copy",
        "Move",
        "Delete",
        "Merge",
        "Archive",
        "Undo",
        "Rename",
        "Quit"
    };
    static const int n = (int)(sizeof(labels) / sizeof(labels[0]));

    for (;;) {
        int choice;

        shark_tui_banner();
        choice = shark_tui_pick("Shark command palette", labels, n);
        if (choice < 0 || choice == n - 1) {
            fossil_io_puts("{dim}tui: exit{reset}");
            return 0;
        }

        switch (choice) {
        case 0: wizard_help(argv0); break;
        case 1: wizard_show(argv0); break;
        case 2: wizard_search(argv0); break;
        case 3: wizard_copy(argv0); break;
        case 4: wizard_move(argv0); break;
        case 5: wizard_delete(argv0); break;
        case 6: wizard_merge(argv0); break;
        case 7: wizard_archive(argv0); break;
        case 8: wizard_undo(argv0); break;
        case 9: wizard_rename(argv0); break;
        default: break;
        }
        fossil_io_puts("");
    }
}

int fossil_command_tui(int help, const char *argv0)
{
    static const char usage[] =
        "{blue,bold}Usage:{reset} shark tui [options]\n"
        "  {cyan}-h, --help{reset}   Show this help\n"
        "\n"
        "{blue,bold}What works:{reset}\n"
        "  Interactive wizards for help, show, search, copy, move, delete,\n"
        "  merge, archive, undo, rename — with flag toggles, path entry,\n"
        "  Safety Magic path checks, command preview, and confirm-to-run.\n"
        "  Run uses the real shark binary so argv-based engines get operands.\n"
        "\n"
        "{blue,bold}Shared helpers (other commands):{reset}\n"
        "  shark_tui_progress / shark_tui_confirm / shark_tui_show_danger\n"
        "  (delete --interactive already uses Fi confirms on a TTY)\n"
        "\n"
        "{blue,bold}Gaps (not ready to document as done):{reset}\n"
        "  - No full-screen file browser / multi-select pane yet\n"
        "  - create, swap, remove, rewrite, split, dedupe wizards not wired\n"
        "  - Text fields use line input (Fi has no text-entry widget yet)\n"
        "  - Requires a TTY; scripts must use the normal CLI\n";

    if (help) {
        fossil_io_puts(usage);
        return 0;
    }

    if (!shark_tui_available()) {
        fossil_io_printf("{red}tui: stdout is not a terminal{reset}\n");
        fossil_io_puts("Use standard shark commands in scripts and pipes.");
        return 1;
    }

    return shark_tui_palette(argv0 && *argv0 ? argv0 : "shark");
}
