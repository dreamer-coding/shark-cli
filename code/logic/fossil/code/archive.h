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
#ifndef FOSSIL_APP_COMMAND_ARCHIVE_H
#define FOSSIL_APP_COMMAND_ARCHIVE_H

#include "common.h"

/**
 * @brief Create, extract, or list archive files.
 *        -h / --help shows usage; -c / --create and -x / --extract select archive actions.
 *        -l / --list lists archive entries; -f / --file names the archive file.
 *        -p / --progress reports progress; -C / --compress selects compression settings.
 *        -X / --exclude omits matching paths.
 */
int fossil_command_archive(int is_test, int help, int create, int extract,
                           int list, const char *file, int progress, const char *compress,
                           const char *exclude);

#endif /* FOSSIL_APP_COMMANDS_H */
