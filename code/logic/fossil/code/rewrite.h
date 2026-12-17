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
#ifndef FOSSIL_APP_COMMAND_REWRITE_H
#define FOSSIL_APP_COMMAND_REWRITE_H

#include "common.h"

/**
 * @brief Rewrite file content with optional formatting or access changes.
 *        -h / --help shows usage; -a / --append adds content instead of replacing it.
 *        -b / --backup preserves the original; -f / --force allows protected rewrites.
 *        -e / --encoding specifies text encoding; -p / --permissions sets file permissions.
 */
int fossil_command_rewrite(int is_test, int help, int append, int backup,
                           int force, const char *encoding, int permissions);

#endif /* FOSSIL_APP_COMMANDS_H */
