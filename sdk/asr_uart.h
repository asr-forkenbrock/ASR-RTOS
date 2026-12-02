/*
 * asr_uart.h
 *
 * SDK Module: USB CDC & Hardware UART Serial I/O
 * Provides user-space SVC wrappers for non-blocking serial polling, byte reads,
 * formatted console printing (uart_printf / uart_println), and interactive
 * line input buffering (uart_read_line).
 *
 * ASR RTOS - Custom RTOS with dynamic execution, task management,
 * mutexes, semaphores, and event groups.
 * Copyright (C) 2026 Noah Forkenbrock (@asr-forkenbrock) | ASR Computing
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdarg.h>
#include "asr_string.h"
#include "asr_os.h"


static inline int uart_available(int port) { //Returns the number of unread bytes available in port's RX buffer (SVC #12)
    register int r0 asm("r0") = port;
    asm volatile(
        "svc #12"
        : "+r"(r0)
        :
        : "memory"
    );
    return r0;
}


static inline int uart_read(int port) { //Reads and removes the next byte from port's RX buffer (SVC #13)
    register uint32_t r0 asm("r0") = (uint32_t)port;
    asm volatile(
        "svc #13"
        : "+r"(r0)
        :
        : "memory"
    );
    return (int)r0;
}


static inline void uart_print_string(const char *str, int port) { //Transmits a null-terminated string over port (SVC #14)
    register uint32_t r0 asm("r0") = (uint32_t)str;
    register uint32_t r1 asm("r1") = (uint32_t)port;
    asm volatile(
        "svc #14"
        :
        : "r"(r0), "r"(r1)
        : "memory"
    );
}


static inline void uart_print_number(int num, int port) { //Transmits a signed base-10 integer over port (SVC #15)
    register uint32_t r0 asm("r0") = (uint32_t)num;
    register uint32_t r1 asm("r1") = (uint32_t)port;
    asm volatile(
        "svc #15"
        :
        : "r"(r0), "r"(r1)
        : "memory"
    );
}


static inline void uart_print_char(char chr, int port) { //Transmits a single character over port (SVC #16)
    register uint32_t r0 asm("r0") = (uint32_t)chr;
    register uint32_t r1 asm("r1") = (uint32_t)port;
    asm volatile(
        "svc #16"
        :
        : "r"(r0), "r"(r1)
        : "memory"
    );
}


static inline void uart_print_hex(int num, int port) { //Transmits an integer formatted in hexadecimal over port (SVC #17)
    register uint32_t r0 asm("r0") = (uint32_t)num;
    register uint32_t r1 asm("r1") = (uint32_t)port;
    asm volatile(
        "svc #17"
        :
        : "r"(r0), "r"(r1)
        : "memory"
    );
}


static inline void uart_print_bin(int num, int port) { //Transmits an integer formatted in binary over port (SVC #18)
    register uint32_t r0 asm("r0") = (uint32_t)num;
    register uint32_t r1 asm("r1") = (uint32_t)port;
    asm volatile(
        "svc #18"
        :
        : "r"(r0), "r"(r1)
        : "memory"
    );
}


static inline void uart_println(const char *str, int port) { //Transmits a null-terminated string followed by CRLF
    uart_print_string(str, port);
    uart_print_string("\r\n", port);
}


static inline void uart_printf(int port, const char *fmt, ...) { //Formats and transmits a printf-style string over port
    char    buf[160];
    va_list args;
    va_start(args, fmt);
    mini_vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    uart_print_string(buf, port);
}


static inline size_t uart_read_line(int port, char *buf, size_t max_len, bool echo) { //Blocks until CR/LF, reading a line with optional echo and backspace support
    size_t len = 0;
    if (!buf || max_len == 0) return 0;
    buf[0] = '\0';

    while (1) {
        if (uart_available(port) > 0) {
            int ch = uart_read(port);
            if (ch < 0) continue;

            if (ch == '\n') {
                continue;
            } else if (ch == '\r') {
                if (echo) uart_print_string("\r\n", port);
                break;
            } else if (ch == '\b' || ch == 0x7F) {
                if (len > 0) {
                    len--;
                    buf[len] = '\0';
                    if (echo) uart_print_string("\b \b", port);
                }
            } else if (len + 1 < max_len) {
                buf[len++] = (char)ch;
                buf[len]   = '\0';
                if (echo) uart_print_char((char)ch, port);
            }
        } else {
            sleep(5);
        }
    }

    return len;
}