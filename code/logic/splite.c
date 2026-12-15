/*
 * -----------------------------------------------------------------------------
 * Project: Fossil Logic
 *
 * This file is part of the Fossil Logic project, which aims to develop high-
 * performance, cross-platform applications and libraries. The code contained
 * herein is subject to the terms and conditions defined in the project license.
 *
 * Author: Michael Gene Brockus (Dreamer)
 *
 * Copyright (C) 2024 Fossil Logic. All rights reserved.
 * -----------------------------------------------------------------------------
 */
#include "fossil/code/splite.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>

/**
 * @brief Split standard input into smaller pieces.
 *        -h / --help shows usage; -l / --lines and -n / --number set line-based splitting.
 *        -b / --bytes specifies byte-based splitting; -p / --prefix sets output names.
 *        -r / --recursive is accepted for command compatibility (stream mode has no directory args).
 */
static long splite_parse_size(const char *text)
{
    char *end = NULL;
    unsigned long long value;
    unsigned long long multiplier = 1ULL;

    if (!text || !*text)
        return 0;

    errno = 0;
    value = strtoull(text, &end, 10);
    if (errno || end == text)
        return -1;

    while (isspace((unsigned char)*end))
        ++end;

    if (*end) {
        if (end[1] == '\0' && (*end == 'k' || *end == 'K'))
            multiplier = 1024ULL;
        else if (end[1] == '\0' && (*end == 'm' || *end == 'M'))
            multiplier = 1024ULL * 1024ULL;
        else if (end[1] == '\0' && (*end == 'g' || *end == 'G'))
            multiplier = 1024ULL * 1024ULL * 1024ULL;
        else
            return -1;

        if (value > (ULLONG_MAX / multiplier))
            return -1;
        value *= multiplier;
    }

    if (value == 0 || value > (unsigned long long)LONG_MAX)
        return -1;
    return (long)value;
}

static FILE *splite_open_part(const char *prefix, unsigned long part)
{
    char name[1024];
    FILE *out;

    if (part < 26) {
        fossil_io_snprintf(name, sizeof(name), "%s%c", prefix ? prefix : "x", 'a' + (int)part);
    } else {
        unsigned long n = part + 1;
        char suffix[16];
        int i = (int)(sizeof(suffix) - 1);

        suffix[i--] = '\0';
        do {
            suffix[i--] = 'a' + (char)((n - 1) % 26);
            n = (n - 1) / 26;
        } while (n && i >= 0);

        fossil_io_snprintf(name, sizeof(name), "%s%s", prefix ? prefix : "x", &suffix[i + 1]);
    }

    out = fopen(name, "wb");
    if (!out)
        fossil_io_printf("{bold,red}splite:{reset} cannot create '%s': %s\n", name, strerror(errno));
    return out;
}

int fossil_command_splite(int help, const char *lines,
                          int number, const char *bytes, const char *prefix, int recursive)
{
    unsigned char buffer[65536];
    FILE *out = NULL;
    long limit;
    unsigned long part = 0;
    unsigned long used = 0;
    int status = 0;

    if (help) {
        fossil_io_printf("{bold}Usage:{reset} splite [OPTIONS]\n"
                         "  {cyan}-l, --lines COUNT{reset}   split after COUNT lines\n"
                         "  {cyan}-n, --number COUNT{reset}  split into COUNT chunks (line mode)\n"
                         "  {cyan}-b, --bytes SIZE{reset}    split after SIZE bytes (K, M, G)\n"
                         "  {cyan}-p, --prefix NAME{reset}   set output-name prefix (default: x)\n"
                         "  {cyan}-r, --recursive{reset}     accepted for command compatibility\n");
        return 0;
    }

    /* Recursive mode is accepted for compatibility; splite operates only on stdin. */
    if (recursive) {
        /* Intentionally no filesystem traversal. */
    }

    if (bytes && *bytes) {
        limit = splite_parse_size(bytes);
        if (limit <= 0) {
            fossil_io_printf("{bold,red}splite:{reset} invalid byte size '%s'\n", bytes);
            return 1;
        }

        out = splite_open_part(prefix, part++);
        if (!out)
            return 1;

        while (status == 0) {
            size_t got = fread(buffer, 1, sizeof(buffer), stdin);
            size_t i;

            for (i = 0; i < got && status == 0; ++i) {
                if (used >= (unsigned long)limit) {
                    if (fclose(out) != 0) {
                        out = NULL;
                        status = 1;
                    } else {
                        out = splite_open_part(prefix, part++);
                        if (!out)
                            status = 1;
                        else
                            used = 0;
                    }
                }

                if (status == 0) {
                    if (fputc(buffer[i], out) == EOF) {
                        fossil_io_printf("{bold,red}splite:{reset} error writing output: %s\n", strerror(errno));
                        status = 1;
                    } else {
                        ++used;
                    }
                }
            }

            if (got == 0) {
                if (ferror(stdin) && status == 0) {
                    fossil_io_printf("{bold,red}splite:{reset} error reading input: %s\n", strerror(errno));
                    status = 1;
                } else {
                    break;
                }
            }
        }
    } else {
        limit = splite_parse_size(lines);
        if (limit < 0) {
            fossil_io_printf("{bold,red}splite:{reset} invalid line count '%s'\n", lines ? lines : "");
            return 1;
        }

        if (number > 0) {
            unsigned char *data = NULL;
            size_t data_size = 0;
            size_t data_capacity = 0;
            size_t newline_count = 0;
            size_t logical_lines;
            size_t chunk;

            while (status == 0) {
                size_t got;

                if (data_size == data_capacity) {
                    size_t new_capacity = data_capacity ? data_capacity * 2 : 65536;
                    unsigned char *new_data = (unsigned char *)realloc(data, new_capacity);
                    if (!new_data) {
                        fossil_io_printf("{bold,red}splite:{reset} out of memory\n");
                        free(data);
                        return 1;
                    }
                    data = new_data;
                    data_capacity = new_capacity;
                }

                got = fread(data + data_size, 1, data_capacity - data_size, stdin);
                data_size += got;
                if (got == 0)
                    break;
            }

            if (ferror(stdin)) {
                fossil_io_printf("{bold,red}splite:{reset} error reading input: %s\n", strerror(errno));
                free(data);
                return 1;
            }

            for (size_t i = 0; i < data_size; ++i) {
                if (data[i] == '\n')
                    ++newline_count;
            }
            logical_lines = newline_count;
            if (data_size && data[data_size - 1] != '\n')
                ++logical_lines;

            if (number > INT_MAX) {
                fossil_io_printf("{bold,red}splite:{reset} chunk count is too large\n");
                free(data);
                return 1;
            }

            for (chunk = 0; chunk < (size_t)number; ++chunk) {
                size_t base = logical_lines / (size_t)number;
                size_t remainder = logical_lines % (size_t)number;
                size_t target_lines = base + (chunk < remainder ? 1 : 0);
                size_t start = 0;
                size_t end;

                if (chunk == 0) {
                    start = 0;
                } else {
                    size_t previous_chunks;
                    size_t previous_lines = 0;
                    for (previous_chunks = 0; previous_chunks < chunk; ++previous_chunks)
                        previous_lines += base + (previous_chunks < remainder ? 1 : 0);

                    start = 0;
                    if (previous_lines == 0) {
                        start = 0;
                    } else {
                        size_t seen = 0;
                        for (size_t i = 0; i < data_size; ++i) {
                            if (data[i] == '\n')
                                ++seen;
                            if (seen == previous_lines) {
                                start = i + 1;
                                break;
                            }
                        }
                        if (seen < previous_lines)
                            start = data_size;
                    }
                }

                end = start;
                if (target_lines == 0) {
                    end = start;
                } else {
                    size_t seen = 0;
                    for (size_t i = start; i < data_size; ++i) {
                        if (data[i] == '\n')
                            ++seen;
                        if (seen == target_lines) {
                            end = i + 1;
                            break;
                        }
                        if (i + 1 == data_size)
                            end = data_size;
                    }
                    if (seen == 0 && data_size > start)
                        end = data_size;
                }

                out = splite_open_part(prefix, chunk);
                if (!out) {
                    free(data);
                    return 1;
                }
                if (end > start && fwrite(data + start, 1, end - start, out) != end - start) {
                    fossil_io_printf("{bold,red}splite:{reset} error writing output: %s\n", strerror(errno));
                    fclose(out);
                    free(data);
                    return 1;
                }
                if (fclose(out) != 0) {
                    fossil_io_printf("{bold,red}splite:{reset} error closing output: %s\n", strerror(errno));
                    free(data);
                    return 1;
                }
            }

            free(data);
            return 0;
        }

        if (limit == 0)
            limit = 1000L;

        out = splite_open_part(prefix, part++);
        if (!out)
            return 1;

        while (status == 0) {
            int c = fgetc(stdin);
            if (c == EOF)
                break;

            if (fputc(c, out) == EOF) {
                fossil_io_printf("{bold,red}splite:{reset} error writing output: %s\n", strerror(errno));
                status = 1;
            } else if (c == '\n') {
                ++used;
                if (used >= (unsigned long)limit && !feof(stdin)) {
                    if (fclose(out) != 0) {
                        out = NULL;
                        status = 1;
                    } else {
                        out = splite_open_part(prefix, part++);
                        if (!out)
                            status = 1;
                        else
                            used = 0;
                    }
                }
            }
        }

        if (status == 0 && ferror(stdin)) {
            fossil_io_printf("{bold,red}splite:{reset} error reading input: %s\n", strerror(errno));
            status = 1;
        }
    }

    if (out) {
        if (fclose(out) != 0)
            status = 1;
    }

    return status;
}
