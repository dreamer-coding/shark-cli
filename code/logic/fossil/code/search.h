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
#ifndef FOSSIL_APP_COMMAND_SEARCH_H
#define FOSSIL_APP_COMMAND_SEARCH_H

#include "common.h"

/**
 * @brief Search the current directory and optionally its subdirectories.
 *
 * Executes a filesystem search using the supplied name, content, type, and size
 * filters. Name and content filters are interpreted as regular expressions;
 * content filtering applies only to regular files and symbolic links.
 *
 * @param is_test       Silences output during testing for test purposes.
 * @param help          When non-zero, print the command usage text and do not
 *                      perform a search.
 * @param recursive     When non-zero, descend into subdirectories.
 * @param name          Optional regular expression used to filter entry names.
 * @param content       Optional regular expression used to filter file contents.
 * @param ignore_case   Non-zero to match name and content filters
 *                      case-insensitively.
 * @param type          Optional comma-, pipe-, plus-, colon-, or whitespace-
 *                      separated file type filter. Supported values include
 *                      file/f/regular, dir/d/directory, link/l/symlink, and
 *                      hidden/h/hidden.
 * @param size          Optional size filter. Supports exact values and the
 *                      relations +, -, >, >=, <, and <=, with K, M, G, or T
 *                      suffixes.
 * @param max_depth     Maximum recursive depth; values less than or equal to
 *                      zero indicate unlimited depth.
 *
 * Flags:
 * - -h, --help         Show command usage.
 * - -r, --recursive    Search subdirectories.
 * - -n, --name NAME    Filter names using a regular expression.
 * - -c, --content TEXT Filter file content using a regular expression.
 * - -i, --ignore-case  Match names and content case-insensitively.
 * - -T, --type TYPE    Filter by file, directory, hidden, or link type.
 * - -s, --size SIZE    Filter entries by size.
 * - -d, --max-depth DEPTH Limit recursive search depth.
 *
 * @note Hidden entries are excluded unless the type filter explicitly requests
 *       hidden entries.
 *
 * @return Zero after the help text is printed or the search completes.
 */
int fossil_command_search(int is_test, int help, int recursive,
                          const char *name, const char *content, int ignore_case,
                          const char *type, const char *size, int max_depth);

#endif /* FOSSIL_APP_COMMANDS_H */
