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
#ifndef FOSSIL_APP_COMMAND_INTROSPECT_H
#define FOSSIL_APP_COMMAND_INTROSPECT_H

#include "common.h"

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

#endif /* FOSSIL_APP_COMMANDS_H */
