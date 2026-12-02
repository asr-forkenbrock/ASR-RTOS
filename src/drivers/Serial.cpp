/* 
Serial.cpp

ASR RTOS - Custom RTOS with dynamic execution, task management,
mutexes, semaphores, and event groups.
Copyright (C) 2026 Noah Forkenbrock (@asr-forkenbrock) | ASR Computing

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/


#include "Serial.h"

void uart_print_float_port(double num, int precision, int port) {
    char buf[128]; 
    int idx = 0;

    if(precision > 100){ precision = 100; }

    if(num < 0){ buf[idx++] = '-'; num = -num; }

    double r = 0.5;
    for (int k = 0; k < precision; k++) r /= 10.0;
    num += r;

    unsigned long long int_part = (unsigned long long)num;
    double frac_part = num - (double)int_part;
    char int_buf[32];
    int int_idx = 0;
    
    if (int_part == 0) {
        int_buf[int_idx++] = '0';
    } else {
        while (int_part > 0) {
            int_buf[int_idx++] = (int_part % 10) + '0';
            int_part /= 10;
        }
    }

    while (int_idx > 0) {
        buf[idx++] = int_buf[--int_idx];
    }

    if (precision > 0) {
        buf[idx++] = '.'; 

        while (precision > 0) {
            frac_part *= 10.0;
            int digit = (int)frac_part;
            buf[idx++] = digit + '0';
            frac_part -= digit;
            precision--;
        }

        frac_part *= 10.0;
        int digit = (int)frac_part;
        if(digit >= 5){
            buf[idx-1]++; 
        }


    }

    buf[idx] = '\0';

    uart_printf_port(port, buf);
}


void uart_print_int_port(unsigned long num, int port, int padding) {
    char buf[16];
    int i = sizeof(buf) - 1; 

    buf[i--] = '\0'; 

    if (num == 0) {
        buf[i--] = '0';
    } else {
        if (num < 0) {
            num = -num; 
        }

        while (num > 0 && i >= 0) {
            buf[i--] = (num % 10) + '0';
            num /= 10;
        }
    }

    int digits_written = (sizeof(buf) - 2) - i;

    if (padding > -1) {
        while (digits_written < padding && i >= 0) {
            buf[i--] = '0'; digits_written++;
        }
    }

    uart_printf_port(port, &buf[i + 1]);
}


void uart_print_binary_port(unsigned long num, int port, int padding) {
    char buf[65]; 
    if (padding <= 0) padding = 8;
    if (padding > 32) padding = 32;

    for (int i = padding - 1; i >= 0; i--) {
        buf[i] = (num & 1) ? '1' : '0';
        num >>= 1;
    }
    buf[padding] = '\0';

    uart_write_port(buf, padding, port);
}

void v_uart_printf_port(int port, const char *format, va_list args) {
    if (!format) return;

    for (; *format != '\0'; format++) {
        if (*format != '%') {
            uart_putchar_port(*format, port);
            continue;
        }

        format++; 
        if (*format == '\0') break;
        if (*format == '%') {
            uart_putchar_port('%', port);
            continue;
        }

        bool left_align = false;
        bool has_precision = false;
        int width = -1;
        int precision = -1;

        if (*format == '-') {
            left_align = true;
            format++;
        }

        if (*format >= '0' && *format <= '9') {
            width = 0;
            while (*format >= '0' && *format <= '9') {
                width = width * 10 + (*format - '0');
                format++;
            }
        }

        if (*format == '.') {
            has_precision = true;
            precision = 0;
            format++;
            while (*format >= '0' && *format <= '9') {
                precision = precision * 10 + (*format - '0');
                format++;
            }
        }

        if (*format == '\0') break;

        while (*format == 'l') {
            format++;
        }
        if (*format == '\0') break;

        switch (*format) {
            case 'b': {
                unsigned int val = va_arg(args, unsigned int);
                int bits = (width > 0) ? width : 8;
                uart_print_binary_port(val, port, bits);
                break;
            }

            case 's': {
                const char *str = va_arg(args, const char *);
                if (!str) str = "(null)";

                int len = 0;
                while (str[len] != '\0') {
                    if (has_precision && precision >= 0 && len >= precision) break;
                    len++;
                }

                int pad = (width > len) ? (width - len) : 0;

                if (!left_align) {
                    for (int i = 0; i < pad; i++) uart_putchar_port(' ', port);
                }
                for (int i = 0; i < len; i++) {
                    uart_putchar_port(str[i], port);
                }
                if (left_align) {
                    for (int i = 0; i < pad; i++) uart_putchar_port(' ', port);
                }
                break;
            }

            case 'f': {
                double f = va_arg(args, double);
                int decimals = has_precision ? precision : ((width >= 0) ? width : 6);
                uart_print_float_port(f, decimals, port);
                break;
            }

            case 'i':
            case 'd': {
                int n = va_arg(args, int);
                unsigned int mag;
                if (n < 0) {
                    uart_putchar_port('-', port);
                    mag = (unsigned int)(-(long long)n);
                } else {
                    mag = (unsigned int)n;
                }
                uart_print_int_port((int)mag, port, (width >= 0) ? width : 0);
                break;
            }

            case 'p': {
                uintptr_t ptr = va_arg(args, uintptr_t);
                unsigned int val = (unsigned int)ptr;
                uart_write_port("0x", 2, port);
                int digits = 1;
                for (unsigned int t = val >> 4; t; t >>= 4) digits++;
                int hex_width = (width > digits) ? width : digits;
                if (hex_width > 8) hex_width = 8;
                for (int i = hex_width - 1; i >= 0; i--) {
                    unsigned int d = (val >> (4 * i)) & 0xFu;
                    uart_putchar_port((d < 10u) ? ('0' + d) : ('a' + d - 10u), port);
                }
                break;
            }

            case 'x':
            case 'X': {
                unsigned int val = va_arg(args, unsigned int);
                int digits = 1;
                for (unsigned int t = val >> 4; t; t >>= 4) digits++;
                int hex_width = (width > digits) ? width : digits;
                if (hex_width > 8) hex_width = 8;
                const char base = (*format == 'x') ? 'a' : 'A';
                for (int i = hex_width - 1; i >= 0; i--) {
                    unsigned int d = (val >> (4 * i)) & 0xFu;
                    uart_putchar_port((d < 10u) ? ('0' + d) : (base + d - 10u), port);
                }
                break;
            }

            case 'c': {
                char ch = (char)va_arg(args, int);
                uart_putchar_port(ch, port);
                break;
            }

            case 'u': {
                unsigned int u = va_arg(args, unsigned int);
                uart_print_int_port((int)u, port, (width >= 0) ? width : 0);
                break;
            }

            default:
                uart_putchar_port('%', port);
                uart_putchar_port(*format, port);
                break;
        }
    }
}

void uart_printf_port(int port, const char *format, ...) {
    va_list args;
    va_start(args, format);
    v_uart_printf_port(port, format, args);
    va_end(args);
}

void printf(int port, const char *format, ...) {
    //os_lock_mutex(Mutex_UART); 
    bool lock = !in_isr() && os_scheduler_started();
    if(lock) os_lock_mutex(Mutex_UART);
    
    
    va_list args;
    va_start(args, format);
    v_uart_printf_port(port, format, args);
    va_end(args);

    
    if(lock) os_unlock_mutex(Mutex_UART);
}














































