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
#ifndef FOSSIL_APP_COMMAND_SHOW_H
#define FOSSIL_APP_COMMAND_SHOW_H

#include "common.h"

/**
 * @brief Display files and directories in the requested form.
 *
 * Executes a filesystem listing using the supplied hidden-entry, formatting,
 * traversal, filtering, size, type, and depth options.
 *
 * @param is_test         Silences output during testing for test purposes.
 * @param help            When non-zero, print the command usage text and do not
 *                        perform a listing.
 * @param all             When non-zero, include hidden entries.
 * @param long_format     When non-zero, select detailed listing output.
 * @param human_readable  When non-zero, format sizes in human-readable units.
 * @param recursive       When non-zero, traverse subdirectories.
 * @param time            When non-zero, sort by modification time, newest
 *                        first; names break ties. Detailed output includes
 *                        the modification timestamp.
 * @param match           Optional regular expression matched against entry
 *                        names (not paths).
 * @param size            Optional size filter: "small" (<1 KiB), "medium"
 *                        (1 KiB to <1 MiB), "large" (>=1 MiB), or a
 *                        non-negative byte limit (include entries at or
 *                        below the limit).
 * @param type            Optional type filter: "dir", "directory", or
 *                        "folder"; "file" or "regular" (non-directories,
 *                        including links); or "hidden" (dot-prefixed names).
 *                        Unrecognized values do not filter entries.
 * @param depth           Maximum recursive traversal depth. Negative values
 *                        select the default maximum; zero lists the starting
 *                        directory without traversing into subdirectories.
 *
 * Flags:
 * - -h, --help               Show command usage.
 * - -a, --all                Include hidden entries.
 * - -l, --long               Select detailed output.
 * - -r, --recursive          Traverse subdirectories.
 * - -t, --time               Sort newest modification time first; long output
 *                            also shows the timestamp.
 * - -m, --match REGEX        Match entry names using a regular expression.
 * - -s, --size SIZE          Filter by small, medium, large, or maximum bytes.
 * - -T, --type TYPE          Filter by dir/directory/folder, file/regular,
 *                            or hidden.
 * - -d, --depth DEPTH        Limit recursive depth; negative uses the default.
 * - --human-readable         Display sizes as B, KB, MB, GB, or TB when sizes
 *                            are shown.
 *
 * @return Zero after the help text is printed or the listing completes.
 */
int fossil_command_show(int is_test, int help, int all, int long_format,
                        int human_readable, int recursive, int time, const char *match,
                        const char *size, const char *type, int depth);

#endif /* FOSSIL_APP_COMMANDS_H */
