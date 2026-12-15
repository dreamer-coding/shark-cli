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
 * @brief Search for files or directories by name or content.
 *        -h / --help shows usage; -r / --recursive searches subdirectories.
 *        -n / --name and -c / --content specify name and content criteria.
 *        -i / --ignore-case makes matching case-insensitive; -T / --type filters object type.
 *        -s / --size filters by size; -d / --max-depth limits search depth.
 */
int fossil_command_search(int help, int recursive,
                          const char *name, const char *content, int ignore_case,
                          const char *type, const char *size, int max_depth);

#endif /* FOSSIL_APP_COMMANDS_H */
