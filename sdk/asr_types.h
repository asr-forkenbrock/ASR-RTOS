/*
 * asr_types.h
 *
 * SDK Module: Shared Kernel Data Structures & Constants
 * Defines ABI-compatible structures exchanged between user-space ELF payloads
 * and the ASR RTOS kernel across SVC syscalls, along with standard port IDs,
 * task priority defaults, and timeout constants.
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

#define WAIT_FOREVER          0xFFFFFFFFU
#define NO_WAIT               0U
#define DEFAULT_TASK_PRIORITY 5

#define USB_UART1             1
#define KERNEL_CONSOLE_PORT   USB_UART1

typedef struct {
    int hour;
    int minute;
    int second;
    int msecond;
} TIME;

typedef struct {
    int total;
    int used;
} HEAP;

typedef struct {
    int size;
    int used;
    int stack_pointer;
} STACK;

typedef struct {
    int base_address;
    int program_size;
} TASK_INFO;

typedef struct {
    int         cpu_variant;
    int         cpu_revision;
    const char *cpu_name;
    const char *cpu_arch;
    int         cpu_speed;
    const char *SoC_name;
    const char *board_name;
} HARDWARE;

typedef struct {
    uint32_t total_sram; 
    uint32_t used_sram;
    uint32_t total_heap; 
    uint32_t used_heap; 
    uint32_t used_code; 
    uint32_t used_static; 
    uint32_t used_dma_static; 
} MEM_STAT;

enum DISK_ACTION {
    FILE_READ,
    FILE_WRITE
};