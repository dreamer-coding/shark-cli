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
#include "fossil/code/help.h"

#include <stdio.h>

/**
 * @brief Display help for Shark CLI or for a specific command.
 *        -e / --examples requests example usage.
 *        -a / --ask enables interactive or prompted help.
 */
int fossil_command_help(int examples, int ask)
{
    static const char *const command_help[] = {
        "| help | Display help for Shark CLI or a specific command | -e, -a | --examples, --ask |",
        "| show | Display files and directories | -h, -a, -l, -r, -t, -m, -s, -T, -d | --help, --all, --long, --human-readable, --recursive, --time, --match, --size, --type, --depth |",
        "| copy | Copy files or directories | -h, -r, -u, -p, -c, -P, -i, -f, -x, -I | --help, --recursive, --update, --parents, --checksum, --progress, --interactive, --force, --exclude, --include |",
        "| move | Move or rename files and directories | -h, -f, -i, -b, -a, -P, -x | --help, --force, --interactive, --backup, --atomic, --progress, --exclude |",
        "| swap | Atomically exchange two files or directories | -h, -f, -i, -b, -a, -t, -n | --help, --force, --interactive, --backup, --atomic, --temp, --no-cross-device |",
        "| delete | Delete files or directories (safe by default) | -h, -r, -f, -i, -t, -w, -s, -o, -l, -e | --help, --recursive, --force, --interactive, --trash, --wipe, --shred, --older-than, --larger-than, --empty |",
        "| create | Create new files or directories | -h, -p, -T, -m | --help, --parents, --type, --mode |",
        "| merge | Merge multiple files or directories | -h, -f, -i, -b, -s, -P, -x | --help, --force, --interactive, --backup, --strategy, --progress, --exclude |",
        "| search | Search for files by name or content | -h, -r, -n, -c, -i, -T, -s, -d | --help, --recursive, --name, --content, --ignore-case, --type, --size, --max-depth |",
        "| archive | Create, extract, or list archives | -h, -c, -x, -l, -f, -p, -C, -X | --help, --create, --extract, --list, --file, --progress, --compress, --exclude |",
        "| introspect | Deep inspection of a file | -h, -H, -T, -c, -s, -t, -y, -f, -m | --help, --head, --tail, --count, --size, --time, --type, --find, --meta |",
        "| dedupe | Detect and handle duplicate files | -h, -d, -l, -i, -m | --help, --hash, --delete, --link, --interactive, --min-size |",
        "| undo | Revert previous file operations | -h, -l, -f, -i, -L | --help, --last, --file, --interactive, --list |",
        "| compare | Compare files or directories | -h, -r, -i, -s, -b | --help, --recursive, --ignore-case, --summary, --brief |",
        "| rename | Rename files or directories | -h, -f, -i, -b, -n | --help, --force, --interactive, --backup, --dry-run |",
        "| remove | Remove files or directories | -h, -r, -f, -i, -t, -w, -l, -e | --help, --recursive, --force, --interactive, --trash, --wipe, --larger-than, --empty |",
        "| rewrite | Rewrite file content | -h, -a, -b, -f, -e, -p | --help, --append, --backup, --force, --encoding, --permissions |",
        "| splite | Split files or directories | -h, -l, -n, -b, -p, -r | --help, --lines, --number, --bytes, --prefix, --recursive |",
        "| echo | Display text or file content | -h, -n, -e, -E, -r, -t | --help, --no-newline, --escapes, --no-escapes, --raw, --tabs |"
    };

    static const char *const command_examples[] = {
        "  shark help --examples\n  shark help --ask",
        "  shark show\n  shark show --all --long --human-readable\n  shark show src --recursive --depth 2",
        "  shark copy src.txt backup.txt\n  shark copy project/ backup/ --recursive --progress\n  shark copy src destination --update --checksum",
        "  shark move old.txt new.txt\n  shark move project/ archive/ --backup --progress",
        "  shark swap first.txt second.txt\n  shark swap cache/ data/ --backup --atomic",
        "  shark delete temp.txt\n  shark delete build/ --recursive --interactive\n  shark delete *.log --older-than 30d --trash",
        "  shark create notes.txt\n  shark create project/src --parents --type dir\n  shark create script.sh --mode 755",
        "  shark merge base.txt branch.txt\n  shark merge src/ dist/ --recursive --strategy newest --progress",
        "  shark search --name '*.c' --recursive\n  shark search --content 'TODO' src/ --ignore-case",
        "  shark archive --create --file release.tar.gz project/\n  shark archive --extract --file release.tar.gz\n  shark archive --list --file release.tar.gz",
        "  shark introspect file.bin\n  shark introspect log.txt --head 20 --tail 20 --meta",
        "  shark dedupe project/ --hash --min-size 1K\n  shark dedupe project/ --link --interactive",
        "  shark undo --last\n  shark undo --file notes.txt --interactive\n  shark undo --list",
        "  shark compare a.txt b.txt\n  shark compare left/ right/ --recursive --summary",
        "  shark rename old.txt new.txt\n  shark rename project/ projects/ --backup --dry-run",
        "  shark remove temp/ --recursive --interactive\n  shark remove *.tmp --older-than 7d --trash",
        "  shark rewrite config.txt --append '\\noption=true'\n  shark rewrite data.txt --backup --encoding utf-8",
        "  shark splite large.txt --lines 1000 --prefix part_\n  shark splite data.bin --bytes 10M --recursive",
        "  shark echo 'Hello, Shark!'\n  shark echo --no-newline 'Status: '\n  shark echo --escapes 'Line 1\\nLine 2'"
    };

    fossil_io_printf("{cyan,bold}Shark CLI Commands{reset}\n");
    fossil_io_printf("{yellow}| Command | Description | Short Key Flags | Long Key Flags |{reset}\n");
    fossil_io_puts("{dim}|---------|-------------|-----------------|----------------|{reset}");

    for (size_t i = 0; i < sizeof(command_help) / sizeof(command_help[0]); ++i)
        fossil_io_printf("{green}%s{reset}\n", command_help[i]);

    if (examples) {
        fossil_io_printf("\n{cyan,bold}Command Examples:{reset}\n");

        static const char *const command_names[] = {
            "help", "show", "copy", "move", "swap", "delete", "create", "merge",
            "search", "archive", "introspect", "dedupe", "undo", "compare",
            "rename", "remove", "rewrite", "splite", "echo"
        };

        for (size_t i = 0; i < sizeof(command_names) / sizeof(command_names[0]); ++i) {
            fossil_io_printf("\n{yellow,bold}%s:{reset}\n{white}%s{reset}\n",
                             command_names[i], command_examples[i]);
        }
    }

    if (ask) {
        fossil_io_printf("\n{cyan,bold}Help Guidance:{reset}\n");
        fossil_io_puts("  {blue}Ask for command details:{reset} shark <command> --help");
        fossil_io_puts("  {blue}Ask for every command example:{reset} shark help --examples");
        fossil_io_puts("  Use {bold}--interactive{reset} or {bold}-i{reset} for commands that support confirmation.");
        fossil_io_puts("  Use {bold}--dry-run{reset} when supported to preview changes before applying them.");
        fossil_io_printf("  {cyan,bold}Example prompts:{reset}\n");
        fossil_io_puts("    How do I copy a directory recursively?");
        fossil_io_puts("    How do I delete files safely?");
        fossil_io_puts("    How do I split a large file?");
    }

    return 0;
}
