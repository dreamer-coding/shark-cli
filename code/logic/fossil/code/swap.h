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
#ifndef FOSSIL_APP_COMMAND_SWAP_H
#define FOSSIL_APP_COMMAND_SWAP_H

#include "common.h"

/**
 * @brief Atomically exchange two files or directories.
 *        -h / --help shows usage; -f / --force and -i / --interactive control replacement.
 *        -b / --backup enables backup behavior; -a / --atomic requires atomic exchange.
 *        -t / --temp specifies temporary storage; -n / --no-cross-device prevents device crossing.
 */
int fossil_command_swap(int is_test, int help, int force, int interactive,
                        int backup, int atomic, const char *temp, int no_cross_device);

#endif /* FOSSIL_APP_COMMANDS_H */
