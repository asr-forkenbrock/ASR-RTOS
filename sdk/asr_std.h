/*
 * asr_std.h
 *
 * SDK Umbrella Header: ASR RTOS User-Space Standard Library
 * Single-entry header for dynamic ELF applications running on ASR RTOS.
 * Includes core types, freestanding string/formatting helpers, GPIO control,
 * OS/task/filesystem syscalls, synchronization primitives, and UART I/O.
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

#include "asr_types.h"
#include "asr_string.h"
#include "asr_gpio.h"
#include "asr_os.h"
#include "asr_sync.h"
#include "asr_uart.h"