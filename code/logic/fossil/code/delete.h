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
#ifndef FOSSIL_APP_COMMAND_DELETE_H
#define FOSSIL_APP_COMMAND_DELETE_H

#include "common.h"

/**
 * @brief Delete files or directories while keeping safety behavior enabled by default.
 *        -h / --help shows usage; -r / --recursive enables directory deletion.
 *        -f / --force, -i / --interactive, -t / --trash, -w / --wipe, and
 *        -s / --shred control confirmation and removal method.
 *        -o / --older-than and -l / --larger-than provide age and size filters;
 *        -e / --empty deletes or processes empty targets.
 */
int fossil_command_delete(int is_test, int help, int recursive, int force,
                          int interactive, int trash, int wipe, int shred,
                          const char *older_than, const char *larger_than, int empty);

#endif /* FOSSIL_APP_COMMANDS_H */
