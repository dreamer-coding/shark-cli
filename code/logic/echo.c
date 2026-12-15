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
#include "fossil/code/echo.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static void echo_write_char(unsigned char ch, int tabs, size_t *column)
{
    if (tabs && ch == '\t') {
        size_t spaces = 8 - (*column % 8);
        while (spaces-- != 0)
            fossil_io_putchar(' ');
        *column = (*column + (8 - (*column % 8))) % 8;
    } else {
        fossil_io_putchar((char)ch);
        if (ch == '\n')
            *column = 0;
        else if (ch == '\r')
            *column = 0;
        else
            ++(*column);
    }
}

static int echo_read_escape(const unsigned char *data, size_t size,
                            size_t *index, unsigned char *ch)
{
    size_t i = *index;

    if (i >= size || data[i] != '\\')
        return 0;

    if (++i >= size)
        return 0;

    switch (data[i]) {
        case 'a': *ch = '\a'; break;
        case 'b': *ch = '\b'; break;
        case 'f': *ch = '\f'; break;
        case 'n': *ch = '\n'; break;
        case 'r': *ch = '\r'; break;
        case 't': *ch = '\t'; break;
        case 'v': *ch = '\v'; break;
        case '\\': *ch = '\\'; break;
        case 'e': *ch = '\x1b'; break;
        default:
            if (data[i] >= '0' && data[i] <= '7') {
                unsigned int value = 0;
                int count = 0;
                while (i < size && count < 3 &&
                       data[i] >= '0' && data[i] <= '7') {
                    value = (value * 8) + (unsigned int)(data[i] - '0');
                    ++i;
                    ++count;
                }
                --i;
                *ch = (unsigned char)value;
            } else if (data[i] == 'x') {
                unsigned int value = 0;
                int count = 0;
                ++i;
                while (i < size && count < 2 && isxdigit(data[i])) {
                    unsigned int digit;
                    if (data[i] >= '0' && data[i] <= '9')
                        digit = data[i] - '0';
                    else
                        digit = (unsigned int)(tolower(data[i]) - 'a' + 10);
                    value = (value * 16) + digit;
                    ++i;
                    ++count;
                }
                if (count == 0)
                    return 0;
                --i;
                *ch = (unsigned char)value;
            } else {
                return 0;
            }
    }

    *index = i;
    return 1;
}

/**
 * @brief Display text or file content from standard input to standard output.
 *        -h / --help shows usage; -n / --no-newline suppresses a trailing newline.
 *        -e / --escapes interprets escape sequences; -E / --no-escapes disables interpretation.
 *        -r / --raw prints content unchanged; -t / --tabs controls tab rendering.
 */
int fossil_command_echo(int help, int no_newline, int escapes,
                        int no_escapes, int raw, int tabs)
{
    unsigned char *data = NULL;
    size_t size = 0;
    size_t capacity = 0;
    int ch;

    if (help) {
        fossil_io_printf("{blue,bold}Usage:{reset} fossil echo [options]\n");
        fossil_io_printf("  {cyan}-n, --no-newline{reset}       Suppress the trailing newline\n");
        fossil_io_printf("  {cyan}-e, --escapes{reset}          Interpret escape sequences\n");
        fossil_io_printf("  {cyan}-E, --no-escapes{reset}       Do not interpret escape sequences\n");
        fossil_io_printf("  {cyan}-r, --raw{reset}              Print input unchanged\n");
        fossil_io_printf("  {cyan}-t, --tabs{reset}             Render tabs as spaces\n");
        fossil_io_printf("  {cyan}-h, --help{reset}             Show this help message\n");
        return 0;
    }

    while ((ch = fgetc(stdin)) != EOF) {
        if (size == capacity) {
            size_t next = capacity ? capacity * 2 : 4096;
            unsigned char *grown = (unsigned char *)fossil_sys_memory_realloc(data, next);
            if (!grown) {
                fossil_sys_memory_free(data);
                fputs("echo: out of memory\n", stderr);
                return 1;
            }
            data = grown;
            capacity = next;
        }
        data[size++] = (unsigned char)ch;
    }

    if (no_newline && size > 0) {
        while (size > 0 && (data[size - 1] == '\n' || data[size - 1] == '\r'))
            --size;
    }

    if (raw) {
        for (size_t i = 0; i < size; ++i)
            fossil_io_putchar((char)data[i]);
        fossil_sys_memory_free(data);
        return 0;
    }

    {
        size_t i = 0;
        size_t column = 0;
        int interpret = escapes && !no_escapes;

        while (i < size) {
            unsigned char out;

            if (interpret && echo_read_escape(data, size, &i, &out)) {
                echo_write_char(out, tabs, &column);
                ++i;
            } else {
                echo_write_char(data[i], tabs, &column);
                ++i;
            }
        }
    }

    fossil_sys_memory_free(data);
    return 0;
}
