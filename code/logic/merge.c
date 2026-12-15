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
#include "fossil/code/merge.h"

static int fossil_merge_streq_ci(const char *left, const char *right)
{
    return left != NULL && right != NULL &&
           fossil_io_cstring_iequals(left, right);
}

/**
 * @brief Merge multiple files or directories according to a selected strategy.
 *        -h / --help shows usage; -f / --force and -i / --interactive control conflicts.
 *        -b / --backup preserves existing data; -s / --strategy selects merge behavior.
 *        -P / --progress reports progress; -x / --exclude filters excluded paths.
 */
int fossil_command_merge(int help, int force, int interactive,
                         int backup, const char *strategy, int progress, const char *exclude)
{
    static const char usage[] =
        "{blue,bold}Usage:{reset} fossil merge [options] <source>... <destination>\n"
        "  {cyan}-h, --help{reset}              Show this help\n"
        "  {cyan}-f, --force{reset}             Resolve conflicts automatically\n"
        "  {cyan}-i, --interactive{reset}       Resolve conflicts interactively\n"
        "  {cyan}-b, --backup{reset}            Preserve existing destination data\n"
        "  {cyan}-s, --strategy NAME{reset}     Merge strategy (ours, theirs, union, or skip)\n"
        "  {cyan}-P, --progress{reset}          Report merge progress\n"
        "  {cyan}-x, --exclude PATTERN{reset}   Filter excluded paths\n";

    if (help) {
        fossil_io_puts(usage);
        return 0;
    }

    if (force && interactive) {
        fossil_io_printf("{red}merge: --force and --interactive cannot be used together{reset}\n");
        return 1;
    }

    if (strategy == NULL || *strategy == '\0')
        strategy = "ours";

    if (!fossil_merge_streq_ci(strategy, "ours") &&
        !fossil_merge_streq_ci(strategy, "theirs") &&
        !fossil_merge_streq_ci(strategy, "union") &&
        !fossil_merge_streq_ci(strategy, "skip") ) {
        fossil_io_printf("{red}merge: unknown merge strategy '%s' (expected ours, theirs, union, or skip){reset}\n",
                         strategy);
        return 1;
    }

    fossil_io_printf("merge: conflict policy: %s; strategy: %s\n",
                     force ? "force" : (interactive ? "interactive" : "default"),
                     strategy);

    if (progress)
        fossil_io_printf("{cyan}merge: progress reporting enabled{reset}\n");
    if (backup)
        fossil_io_printf("{cyan}merge: backup mode enabled{reset}\n");
    if (exclude != NULL && *exclude != '\0')
        fossil_io_printf("merge: exclude filter configured: %s\n", exclude);

    /* The command parser supplies merge operands separately from this API. */
    fossil_io_printf("{red}merge: no source or destination operands are available to this command implementation{reset}\n");
    return 1;
}
