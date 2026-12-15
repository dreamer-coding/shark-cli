/**
 * -----------------------------------------------------------------------------
 * Project: Fossil Logic
 *
 * This file is part of the Fossil Logic project, which aims to develop
 * high-performance, cross-platform applications and libraries. The code
 * contained herein is licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License. You may obtain
 * a copy of the License at:
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See the
 * License for the specific language governing permissions and limitations
 * under the License.
 *
 * Author: Michael Gene Brockus (Dreamer)
 * Date: 04/05/2014
 *
 * Copyright (C) 2014-2025 Fossil Logic. All rights reserved.
 * -----------------------------------------------------------------------------
 */
#ifndef FOSSIL_APP_COMMANDS_H
#define FOSSIL_APP_COMMANDS_H

#include "common.h"

/* Command handlers receive their parsed flags. */

/**
 * @brief Display help for Shark CLI or for a specific command.
 *        -e / --examples requests example usage.
 *        -a / --ask enables interactive or prompted help.
 */
int fossil_command_help(int examples, int ask);

/**
 * @brief Display files and directories in the requested form.
 *        -h / --help shows command usage.
 *        -a / --all includes hidden entries; -l / --long selects detailed output.
 *        -r / --recursive traverses subdirectories; -t / --time sorts or includes time data.
 *        -m / --match filters entries by a match pattern; -s / --size controls size output.
 *        -T / --type filters by entry type; -d / --depth limits traversal depth.
 *        --human-readable is represented by the human_readable argument.
 */
int fossil_command_show(int help, int all, int long_format,
                        int human_readable, int recursive, int time, const char *match,
                        const char *size, const char *type, int depth);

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
                        const char *exclude, const char *include);

/**
 * @brief Move or rename files and directories.
 *        -h / --help shows usage; -f / --force and -i / --interactive control replacement.
 *        -b / --backup creates a backup; -a / --atomic enables atomic operation.
 *        -P / --progress reports progress; -x / --exclude excludes matching paths.
 */
int fossil_command_move(int help, int force, int interactive,
                        int backup, int atomic, int progress, const char *exclude);

/**
 * @brief Atomically exchange two files or directories.
 *        -h / --help shows usage; -f / --force and -i / --interactive control replacement.
 *        -b / --backup enables backup behavior; -a / --atomic requires atomic exchange.
 *        -t / --temp specifies temporary storage; -n / --no-cross-device prevents device crossing.
 */
int fossil_command_swap(int help, int force, int interactive,
                        int backup, int atomic, const char *temp, int no_cross_device);

/**
 * @brief Delete files or directories while keeping safety behavior enabled by default.
 *        -h / --help shows usage; -r / --recursive enables directory deletion.
 *        -f / --force, -i / --interactive, -t / --trash, -w / --wipe, and
 *        -s / --shred control confirmation and removal method.
 *        -o / --older-than and -l / --larger-than provide age and size filters;
 *        -e / --empty deletes or processes empty targets.
 */
int fossil_command_delete(int help, int recursive, int force,
                          int interactive, int trash, int wipe, int shred,
                          const char *older_than, const char *larger_than, int empty);

/**
 * @brief Create new files or directories.
 *        -h / --help shows usage; -p / --parents creates missing parent directories.
 *        -T / --type selects the object type; -m / --mode specifies its permissions or mode.
 */
int fossil_command_create(int help, int parents,
                          const char *type, const char *mode);

/**
 * @brief Merge multiple files or directories according to a selected strategy.
 *        -h / --help shows usage; -f / --force and -i / --interactive control conflicts.
 *        -b / --backup preserves existing data; -s / --strategy selects merge behavior.
 *        -P / --progress reports progress; -x / --exclude filters excluded paths.
 */
int fossil_command_merge(int help, int force, int interactive,
                         int backup, const char *strategy, int progress, const char *exclude);

/**
 * @brief Search for files or directories by name or content.
 *        -h / --help shows usage; -r / --recursive searches subdirectories.
 *        -n / --name and -c / --content specify name and content criteria.
 *        -i / --ignore-case makes matching case-insensitive; -T / --type filters object type.
 *        -s / --size filters by size; -d / --max-depth limits search depth.
 */
int fossil_command_search(int help, int recursive,
                          const char *name, const char *content, int ignore_case,
                          const char *type, const char *size, int max_depth);

/**
 * @brief Create, extract, or list archive files.
 *        -h / --help shows usage; -c / --create and -x / --extract select archive actions.
 *        -l / --list lists archive entries; -f / --file names the archive file.
 *        -p / --progress reports progress; -C / --compress selects compression settings.
 *        -X / --exclude omits matching paths.
 */
int fossil_command_archive(int help, int create, int extract,
                           int list, const char *file, int progress, const char *compress,
                           const char *exclude);

/**
 * @brief Perform deep inspection of a file or data entry.
 *        -h / --help shows usage; -H / --head and -T / --tail limit the inspected region.
 *        -c / --count and -s / --size control count and size output.
 *        -t / --time includes timing information; -y / --type identifies object type.
 *        -f / --find searches for matching content; -m / --meta includes metadata.
 */
int fossil_command_introspect(int help, int head, int tail,
                              int count, int size, int time, int type, const char *find,
                              int meta);

/**
 * @brief Detect duplicate files and optionally handle them.
 *        -h / --help shows usage; -d / --hash enables hashing for duplicate detection.
 *        -l / --link replaces duplicates with links; -i / --interactive asks before actions.
 *        -m / --min-size defines the smallest file considered.
 *        --delete is represented by the delete_files argument.
 */
int fossil_command_dedupe(int help, int hash, int delete_files,
                          int link, int interactive, const char *min_size);

/**
 * @brief Revert one or more previous file operations.
 *        -h / --help shows usage; -l / --last reverts the latest operation.
 *        -f / --file selects a specific file; -i / --interactive asks before reverting.
 *        -L / --list lists available operations that can be undone.
 */
int fossil_command_undo(int help, int last, const char *file,
                        int interactive, int list);

/**
 * @brief Compare files or directories and report their differences.
 *        -h / --help shows usage; -r / --recursive compares directory contents.
 *        -i / --ignore-case ignores letter case; -s / --summary prints an overall summary.
 *        -b / --brief limits output to essential differences.
 */
int fossil_command_compare(int help, int recursive,
                           int ignore_case, int summary, int brief);

/**
 * @brief Rename files or directories.
 *        -h / --help shows usage; -f / --force and -i / --interactive control replacement.
 *        -b / --backup preserves the existing target; -n / --dry-run previews changes only.
 */
int fossil_command_rename(int help, int force, int interactive,
                          int backup, int dry_run);

/**
 * @brief Remove files or directories from the workspace.
 *        -h / --help shows usage; -r / --recursive enables directory removal.
 *        -f / --force and -i / --interactive control confirmation behavior.
 *        -t / --trash moves targets to trash; -w / --wipe performs permanent removal.
 *        -l / --larger-than filters targets by size; -e / --empty removes empty targets.
 */
int fossil_command_remove(int help, int recursive, int force,
                          int interactive, int trash, int wipe, const char *larger_than,
                          int empty);

/**
 * @brief Rewrite file content with optional formatting or access changes.
 *        -h / --help shows usage; -a / --append adds content instead of replacing it.
 *        -b / --backup preserves the original; -f / --force allows protected rewrites.
 *        -e / --encoding specifies text encoding; -p / --permissions sets file permissions.
 */
int fossil_command_rewrite(int help, int append, int backup,
                           int force, const char *encoding, int permissions);

/**
 * @brief Split files or directories into smaller pieces.
 *        -h / --help shows usage; -l / --lines and -n / --number set line-based splitting.
 *        -b / --bytes specifies byte-based splitting; -p / --prefix sets output names.
 *        -r / --recursive applies splitting to directory contents.
 */
int fossil_command_splite(int help, const char *lines,
                          int number, const char *bytes, const char *prefix, int recursive);

/**
 * @brief Display text or file content to standard output.
 *        -h / --help shows usage; -n / --no-newline suppresses a trailing newline.
 *        -e / --escapes interprets escape sequences; -E / --no-escapes disables interpretation.
 *        -r / --raw prints content unchanged; -t / --tabs controls tab rendering.
 */
int fossil_command_echo(int help, int no_newline, int escapes,
                        int no_escapes, int raw, int tabs);

#endif /* FOSSIL_APP_COMMANDS_H */
