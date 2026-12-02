/*
 * asr_string.h
 *
 * SDK Module: Freestanding Memory, String & Formatting Utilities
 * Provides lightweight, self-contained replacements for standard C library
 * memory manipulation, string parsing, and snprintf formatting functions for
 * position-independent ELF binaries compiled with -ffreestanding -nostdlib.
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


static inline void *my_memset(void *dst, int val, size_t n) { //Fills n bytes at dst with byte value val
    uint8_t *p = (uint8_t *)dst;
    for (size_t i = 0; i < n; i++) {
        p[i] = (uint8_t)val;
    }
    return dst;
}


static inline void *my_memcpy(void *dst, const void *src, size_t n) { //Copies n bytes from src to dst
    uint8_t       *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    for (size_t i = 0; i < n; i++) {
        d[i] = s[i];
    }
    return dst;
}


static inline int my_memcmp(const void *a, const void *b, size_t n) { //Compares n bytes between memory buffers a and b
    const uint8_t *pa = (const uint8_t *)a;
    const uint8_t *pb = (const uint8_t *)b;
    for (size_t i = 0; i < n; i++) {
        if (pa[i] != pb[i]) {
            return (int)pa[i] - (int)pb[i];
        }
    }
    return 0;
}


static inline size_t my_strlen(const char *s) { //Returns the length of a null-terminated string
    size_t n = 0;
    while (s && s[n] != '\0') {
        n++;
    }
    return n;
}


static inline int my_strcmp(const char *a, const char *b) { //Lexicographically compares two null-terminated strings
    if (!a || !b) return (a == b) ? 0 : (a ? 1 : -1);
    while (*a && (*a == *b)) {
        a++;
        b++;
    }
    return (unsigned char)*a - (unsigned char)*b;
}


static inline int my_strncmp(const char *a, const char *b, size_t n) { //Compares up to n characters of two strings
    if (!a || !b || n == 0) return 0;
    while (n > 0 && *a && (*a == *b)) {
        a++;
        b++;
        n--;
    }
    return (n == 0) ? 0 : ((unsigned char)*a - (unsigned char)*b);
}


static inline char *my_strncpy(char *dst, const char *src, size_t n) { //Copies up to n characters from src into dst
    size_t i = 0;
    if (!dst || n == 0) return dst;
    while (src && i < n && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    while (i < n) {
        dst[i++] = '\0';
    }
    return dst;
}


static inline char *my_strncat(char *dst, const char *src, size_t n) { //Appends up to n characters from src onto dst
    size_t dlen = my_strlen(dst);
    size_t i    = 0;
    while (src && i < n && src[i] != '\0') {
        dst[dlen + i] = src[i];
        i++;
    }
    dst[dlen + i] = '\0';
    return dst;
}


static inline int my_atoi(const char *s) { //Parses a signed base-10 integer from a string
    int  sign   = 1;
    int  result = 0;
    if (!s) return 0;

    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') s++;
    if (*s == '-') {
        sign = -1;
        s++;
    } else if (*s == '+') {
        s++;
    }

    while (*s >= '0' && *s <= '9') {
        result = (result * 10) + (*s - '0');
        s++;
    }
    return sign * result;
}


static inline void read_first_token(const char *src, char *dst, size_t dst_size) { //Extracts the first whitespace-delimited token
    size_t i = 0;
    if (!dst || dst_size == 0) return;
    while (src && (*src == ' ' || *src == '\t')) src++;
    while (src && *src != '\0' && *src != ' ' && *src != '\t') {
        if (i + 1 < dst_size) {
            dst[i++] = *src;
        }
        src++;
    }
    dst[i] = '\0';
}


static inline bool read_second_token(const char *src, char *dst, size_t dst_size) { //Extracts the second whitespace-delimited token
    size_t i = 0;
    if (!src || !dst || dst_size == 0) return false;
    dst[0] = '\0';

    while (*src == ' ' || *src == '\t') src++;
    while (*src != '\0' && *src != ' ' && *src != '\t') src++;
    while (*src == ' ' || *src == '\t') src++;

    if (*src == '\0') return false;

    while (*src != '\0' && *src != ' ' && *src != '\t') {
        if (i + 1 < dst_size) {
            dst[i++] = *src;
        }
        src++;
    }
    dst[i] = '\0';
    return true;
}


static inline void _asr_out_char(char *buf, size_t max_len, size_t *pos, char c) { //Internal helper that appends a character within buffer bounds
    if (*pos + 1 < max_len) {
        buf[*pos] = c;
    }
    (*pos)++;
}


static inline void mini_vsnprintf(char *buf, size_t max_len, const char *fmt, va_list args) { //Formats a va_list string into buf (%s, %c, %d, %u, %x, %X)
    size_t pos = 0;
    if (max_len == 0) return;

    while (*fmt) {
        if (*fmt != '%') {
            _asr_out_char(buf, max_len, &pos, *fmt++);
            continue;
        }
        fmt++; //Skip '%'

        if (*fmt == '%') {
            _asr_out_char(buf, max_len, &pos, *fmt++);
            continue;
        }

        bool left_align = false;
        char pad_char   = ' ';
        int  width      = 0;

        if (*fmt == '-') {
            left_align = true;
            fmt++;
        }
        if (*fmt == '0' && !left_align) {
            pad_char = '0';
            fmt++;
        }
        while (*fmt >= '0' && *fmt <= '9') {
            width = (width * 10) + (*fmt - '0');
            fmt++;
        }
        if (*fmt == 'l') {
            fmt++; //long on 32-bit ARM is 32-bit
        }

        char spec = *fmt ? *fmt++ : '\0';

        if (spec == 's') {
            const char *s = va_arg(args, const char *);
            if (!s) s = "(null)";
            int len = 0;
            while (s[len]) len++;

            if (!left_align) {
                for (int i = len; i < width; i++) _asr_out_char(buf, max_len, &pos, ' ');
            }
            for (int i = 0; i < len; i++) {
                _asr_out_char(buf, max_len, &pos, s[i]);
            }
            if (left_align) {
                for (int i = len; i < width; i++) _asr_out_char(buf, max_len, &pos, ' ');
            }
        } else if (spec == 'c') {
            char c = (char)va_arg(args, int);
            _asr_out_char(buf, max_len, &pos, c);
        } else if (spec == 'd' || spec == 'u' || spec == 'x' || spec == 'X') {
            char        num_buf[16];
            int         len      = 0;
            bool        negative = false;
            uint32_t    uval     = 0;
            uint32_t    base     = (spec == 'x' || spec == 'X') ? 16U : 10U;
            const char *digits   = (spec == 'X') ? "0123456789ABCDEF" : "0123456789abcdef";

            if (spec == 'd') {
                int sval = va_arg(args, int);
                if (sval < 0) {
                    negative = true;
                    uval     = (uint32_t)(-(sval + 1)) + 1U;
                } else {
                    uval = (uint32_t)sval;
                }
            } else {
                uval = va_arg(args, uint32_t);
            }

            if (uval == 0U) {
                num_buf[len++] = '0';
            } else {
                while (uval > 0U && len < 15) {
                    num_buf[len++] = digits[uval % base];
                    uval /= base;
                }
            }

            int total_len = len + (negative ? 1 : 0);
            if (!left_align && pad_char == ' ') {
                for (int i = total_len; i < width; i++) _asr_out_char(buf, max_len, &pos, ' ');
            }
            if (negative) {
                _asr_out_char(buf, max_len, &pos, '-');
            }
            if (!left_align && pad_char == '0') {
                for (int i = total_len; i < width; i++) _asr_out_char(buf, max_len, &pos, '0');
            }
            for (int i = len - 1; i >= 0; i--) {
                _asr_out_char(buf, max_len, &pos, num_buf[i]);
            }
            if (left_align) {
                for (int i = total_len; i < width; i++) _asr_out_char(buf, max_len, &pos, ' ');
            }
        }
    }

    buf[(pos < max_len) ? pos : (max_len - 1)] = '\0';
}


static inline void mini_snprintf(char *buf, size_t max_len, const char *fmt, ...) { //Formats a variadic string into buf
    va_list args;
    va_start(args, fmt);
    mini_vsnprintf(buf, max_len, fmt, args);
    va_end(args);
}