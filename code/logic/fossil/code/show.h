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

#endif /* FOSSIL_APP_COMMANDS_H */
