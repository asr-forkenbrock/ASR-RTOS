/* 
Serial.h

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

#pragma once
#include "../../Config.h"
#include <stdarg.h>
#include <stddef.h>
#include "../kernel/alloc.h"

void os_printf(int port, const char *format, ...);
int uart_write_port(const char *buffer, uint32_t size, int port); 
void uart_putchar_port(unsigned char c, int port); 
inline int Mutex_UART;
int os_create_mutex(); 
void os_lock_mutex(int mutex_num);
void os_unlock_mutex(int mutex_num);
bool os_scheduler_started(); 
static inline bool in_isr(){ uint32_t i; asm volatile("mrs %0, ipsr" : "=r"(i)); return i != 0; }
void uart_print_float_port(double num, int precision, int port); 
void uart_print_int_port(unsigned long num, int port, int padding); 
void uart_print_binary_port(unsigned long num, int port, int padding);
void v_uart_printf_port(int port, const char *format, va_list args);
void uart_printf_port(int port, const char *format, ...);
void printf(int port, const char *format, ...);














































