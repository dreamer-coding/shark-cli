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
        "| dedupe | Detect and handle duplicate files | -h, -d, -l, -i, -m | --help, --hash, --delete, --link, --interactive, --min-size |",
        "| undo | Revert previous file operations | -h, -l, -f, -i, -L | --help, --last, --file, --interactive, --list |",
        "| rename | Rename files or directories | -h, -f, -i, -b, -n | --help, --force, --interactive, --backup, --dry-run |",
        "| remove | Remove files or directories | -h, -r, -f, -i, -t, -w, -l, -e | --help, --recursive, --force, --interactive, --trash, --wipe, --larger-than, --empty |",
        "| rewrite | Rewrite file content | -h, -a, -b, -f, -e, -p | --help, --append, --backup, --force, --encoding, --permissions |",
        "| splite | Split files or directories | -h, -l, -n, -b, -p, -r | --help, --lines, --number, --bytes, --prefix, --recursive |",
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
        "  shark dedupe project/ --hash --min-size 1K\n  shark dedupe project/ --link --interactive",
        "  shark undo --last\n  shark undo --file notes.txt --interactive\n  shark undo --list",
        "  shark rename old.txt new.txt\n  shark rename project/ projects/ --backup --dry-run",
        "  shark remove temp/ --recursive --interactive\n  shark remove *.tmp --older-than 7d --trash",
        "  shark rewrite config.txt --append '\\noption=true'\n  shark rewrite data.txt --backup --encoding utf-8",
        "  shark splite large.txt --lines 1000 --prefix part_\n  shark splite data.bin --bytes 10M --recursive",
    };

    fossil_io_printf("{blue,bold}Shark CLI Commands{reset}\n");
    fossil_io_printf("{cyan}| Command | Description | Short Key Flags | Long Key Flags |{reset}\n");
    fossil_io_puts("{dim}|---------|-------------|-----------------|----------------|{reset}");

    for (size_t i = 0; i < sizeof(command_help) / sizeof(command_help[0]); ++i)
        fossil_io_printf("{cyan}%s{reset}\n", command_help[i]);

    if (examples) {
        fossil_io_printf("\n{blue,bold}Command Examples:{reset}\n");

        static const char *const command_names[] = {
            "help", "show", "copy", "move", "swap", "delete", "create", "merge",
            "search", "archive", "dedupe", "undo",
            "rename", "remove", "rewrite", "splite"
        };

        for (size_t i = 0; i < sizeof(command_names) / sizeof(command_names[0]); ++i) {
            fossil_io_printf("\n{yellow,bold}%s:{reset}\n{white}%s{reset}\n",
                             command_names[i], command_examples[i]);
        }
    }

    if (ask) {
        fossil_io_printf("\n{cyan,bold}Ask for Help:{reset}\n");
        fossil_io_puts("  Shark can guide you to a command or a specific option. Start with the intent,");
        fossil_io_puts("  then add the path or pattern you want to work with.");

        fossil_io_printf("\n  {blue,bold}1. Choose an intent:{reset}\n");
        fossil_io_puts("     {yellow}Inspect:{reset}    show, search");
        fossil_io_puts("     {yellow}Change:{reset}     copy, move, swap, create, merge, rename, rewrite");
        fossil_io_puts("     {yellow}Remove:{reset}     delete, remove");
        fossil_io_puts("     {yellow}Organize:{reset}   archive, dedupe, splite");
        fossil_io_puts("     {yellow}Recover:{reset}    undo");

        fossil_io_printf("\n  {blue,bold}2. Get exact command details:{reset}\n");
        fossil_io_puts("     {white}shark <command> --help{reset}");
        fossil_io_puts("     {white}shark help --examples{reset}  {dim}Show examples for every command{reset}");

        fossil_io_printf("\n  {blue,bold}3. Ask in a natural workflow:{reset}\n");
        fossil_io_puts("     \"Show large files in src, sorted by size.\"");
        fossil_io_puts("       -> shark show src --long --recursive --size --type file --human-readable");
        fossil_io_puts("     \"Copy a directory recursively and show progress.\"");
        fossil_io_puts("       -> shark copy project/ backup/ --recursive --progress");
        fossil_io_puts("     \"Find TODO comments without case sensitivity.\"");
        fossil_io_puts("       -> shark search --content 'TODO' src/ --recursive --ignore-case");
        fossil_io_puts("     \"Split a large file into 1000-line parts.\"");
        fossil_io_puts("       -> shark splite large.txt --lines 1000 --prefix part_");

        fossil_io_printf("\n  {blue,bold}Safety guidance:{reset}\n");
        fossil_io_puts("     Use {bold}--dry-run{reset} or {bold}-n{reset} before irreversible renames or replacements.");
        fossil_io_puts("     Use {bold}--interactive{reset} or {bold}-i{reset} for confirmation before changing files.");
        fossil_io_puts("     Prefer {bold}--trash{reset} over permanent deletion; use {bold}--wipe{reset} or {bold}--shred{reset} only when appropriate.");
        fossil_io_puts("     Prefer restrictive filters such as {bold}--older-than{reset}, {bold}--larger-than{reset}, or {bold}--exclude{reset}.");

        fossil_io_printf("\n  {cyan,bold}Prompt examples:{reset}\n");
        fossil_io_puts("     How do I copy a directory recursively?");
        fossil_io_puts("     How do I find duplicate files larger than 1 MB?");
        fossil_io_puts("     How do I delete old log files safely?");
        fossil_io_puts("     How do I undo or preview my last file operation?");
        fossil_io_puts("     How do I split and archive a large directory?");
    }

    return 0;
}
