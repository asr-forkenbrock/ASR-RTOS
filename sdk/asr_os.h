/*
 * asr_os.h
 *
 * SDK Module: Task Management, Memory, Filesystem & System Syscalls
 * Provides user-space SVC wrappers for dynamic task spawning/control,
 * task-tracked heap allocation, SD card file/directory operations, and
 * kernel hardware/time diagnostics.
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
#include "asr_types.h"
#include "asr_string.h"


static inline void execute_disk_program(const char *str, int stackSize) { //Spawns a new task from an ELF binary on SD card (SVC #1)
    register uint32_t r0 asm("r0") = (uint32_t)str;
    register uint32_t r1 asm("r1") = (uint32_t)stackSize;
    asm volatile(
        "svc #1"
        :
        : "r"(r0), "r"(r1)
        : "memory"
    );
}


static inline void kill_task(int ID) { //Terminates an active task by PID and triggers kernel cleanup (SVC #2)
    register uint32_t r0 asm("r0") = (uint32_t)ID;
    asm volatile(
        "svc #2"
        :
        : "r"(r0)
        : "memory"
    );
}


static inline void sleep(int num) { //Blocks the calling task for num milliseconds (SVC #3)
    register uint32_t r0 asm("r0") = (uint32_t)num;
    asm volatile(
        "svc #3"
        :
        : "r"(r0)
        : "memory"
    );
}


static inline int get_task_state(int ID) { //Returns the current scheduler state code of task ID (SVC #4)
    register uint32_t r0 asm("r0") = (uint32_t)ID;
    asm volatile(
        "svc #4"
        : "+r"(r0)
        :
        : "memory"
    );
    return (int)r0;
}


static inline const char *get_task_name(int ID) { //Returns the registered name string of task ID (SVC #5)
    register uint32_t r0 asm("r0") = (uint32_t)ID;
    asm volatile(
        "svc #5"
        : "+r"(r0)
        :
        : "memory"
    );
    return (const char *)r0;
}


static inline int get_task_ID(void) { //Returns the PID of the currently executing task (SVC #6)
    register uint32_t r0 asm("r0");
    asm volatile(
        "svc #6"
        : "=r"(r0)
        :
        : "memory"
    );
    return (int)r0;
}


static inline void task_yield(void) { //Voluntarily yields remaining CPU time slice to the scheduler (SVC #7)
    asm volatile("svc #7" : : : "memory");
}


static inline void task_suspend(int ID) { //Suspends execution of task ID until resumed (SVC #8)
    register uint32_t r0 asm("r0") = (uint32_t)ID;
    asm volatile(
        "svc #8"
        :
        : "r"(r0)
        : "memory"
    );
}


static inline void task_resume(int ID) { //Resumes a previously suspended task by ID (SVC #9)
    register uint32_t r0 asm("r0") = (uint32_t)ID;
    asm volatile(
        "svc #9"
        :
        : "r"(r0)
        : "memory"
    );
}


static inline void set_task_priority(int prio) { //Updates the scheduling priority of the calling task (SVC #10)
    register uint32_t r0 asm("r0") = (uint32_t)prio;
    asm volatile(
        "svc #10"
        :
        : "r"(r0)
        : "memory"
    );
}


static inline void create_task(void (*entry)(void), const char *name, int stack_size, int prio) { //Creates a new RTOS task (SVC #73)
    register uint32_t r0 asm("r0") = (uint32_t)entry;
    register uint32_t r1 asm("r1") = (uint32_t)name;
    register uint32_t r2 asm("r2") = (uint32_t)stack_size;
    register uint32_t r3 asm("r3") = (uint32_t)prio;
    asm volatile(
        "svc #73"
        :
        : "r"(r0), "r"(r1), "r"(r2), "r"(r3)
        : "memory"
    );
}


static inline void *malloc(int size) { //Allocates size bytes from the task-tracked page-table heap (SVC #20)
    register uint32_t r0 asm("r0") = (uint32_t)size;
    asm volatile(
        "svc #20"
        : "+r"(r0)
        :
        : "memory"
    );
    return (void *)r0;
}


static inline void *calloc(size_t count, size_t size) { //Allocates zero-initialized memory for an array of count elements
    size_t total = count * size;
    void  *ptr   = malloc((int)total);
    if (ptr != NULL) {
        my_memset(ptr, 0, total);
    }
    return ptr;
}


static inline void free(void *ptr) { //Frees a previously allocated heap block (SVC #21)
    register uint32_t r0 asm("r0") = (uint32_t)ptr;
    asm volatile(
        "svc #21"
        :
        : "r"(r0)
        : "memory"
    );
}


static inline HEAP get_heap_info(void) { //Queries total and used kernel heap bytes (SVC #22)
    HEAP heap;
    register uint32_t r0 asm("r0") = (uint32_t)&heap;
    asm volatile(
        "svc #22"
        :
        : "r"(r0)
        : "memory"
    );
    return heap;
}


static inline STACK get_stack_info(void) { //Queries current task stack size, usage, and stack pointer (SVC #23)
    STACK stack;
    register uint32_t r0 asm("r0") = (uint32_t)&stack;
    asm volatile(
        "svc #23"
        :
        : "r"(r0)
        : "memory"
    );
    return stack;
}


static inline TASK_INFO get_task_info(void) { //Queries base load address and binary size of the calling task (SVC #24)
    TASK_INFO info;
    register uint32_t r0 asm("r0") = (uint32_t)&info;
    asm volatile(
        "svc #24"
        :
        : "r"(r0)
        : "memory"
    );
    return info;
}


static inline MEM_STAT get_memory_stats(void) { //Queries physical SRAM and region breakdown telemetry (SVC #25)
    MEM_STAT stats;
    register uint32_t r0 asm("r0") = (uint32_t)&stats;
    asm volatile(
        "svc #25"
        :
        : "r"(r0)
        : "memory"
    );
    return stats;
}


static inline void create_dir(const char *dir) { //Creates a directory on the SD filesystem (SVC #30)
    register uint32_t r0 asm("r0") = (uint32_t)dir;
    asm volatile(
        "svc #30"
        :
        : "r"(r0)
        : "memory"
    );
}


static inline void create_file(const char *filename) { //Creates an empty file on the SD filesystem (SVC #31)
    register uint32_t r0 asm("r0") = (uint32_t)filename;
    asm volatile(
        "svc #31"
        :
        : "r"(r0)
        : "memory"
    );
}


static inline int open_file(const char *filename, int mode) { //Opens a file or directory and returns a descriptor ID (SVC #32)
    register uint32_t r0 asm("r0") = (uint32_t)filename;
    register uint32_t r1 asm("r1") = (uint32_t)mode;
    asm volatile(
        "svc #32"
        : "+r"(r0)
        : "r"(r1)
        : "memory"
    );
    return (int)r0;
}


static inline int read_file(int id) { //Reads the next byte from open file descriptor id (SVC #33)
    register uint32_t r0 asm("r0") = (uint32_t)id;
    asm volatile(
        "svc #33"
        : "+r"(r0)
        :
        : "memory"
    );
    return (int)r0;
}


static inline void write_file(const char *data, int size, int id) { //Writes size bytes to open file descriptor id (SVC #34)
    register uint32_t r0 asm("r0") = (uint32_t)data;
    register uint32_t r1 asm("r1") = (uint32_t)size;
    register uint32_t r2 asm("r2") = (uint32_t)id;
    asm volatile(
        "svc #34"
        :
        : "r"(r0), "r"(r1), "r"(r2)
        : "memory"
    );
}


static inline void close_file(int id) { //Closes an open file or directory descriptor (SVC #35)
    register uint32_t r0 asm("r0") = (uint32_t)id;
    asm volatile(
        "svc #35"
        :
        : "r"(r0)
        : "memory"
    );
}


static inline void remove_dir(const char *dir) { //Removes a directory from the SD filesystem (SVC #36)
    register uint32_t r0 asm("r0") = (uint32_t)dir;
    asm volatile(
        "svc #36"
        :
        : "r"(r0)
        : "memory"
    );
}


static inline void remove_file(const char *filename) { //Deletes a file from the SD filesystem (SVC #37)
    register uint32_t r0 asm("r0") = (uint32_t)filename;
    asm volatile(
        "svc #37"
        :
        : "r"(r0)
        : "memory"
    );
}


static inline int is_dir(int id) { //Returns non-zero if descriptor id refers to a directory (SVC #38)
    register uint32_t r0 asm("r0") = (uint32_t)id;
    asm volatile(
        "svc #38"
        : "+r"(r0)
        :
        : "memory"
    );
    return (int)r0;
}


static inline int file_size(int id) { //Returns the size in bytes of open file descriptor id (SVC #39)
    register uint32_t r0 asm("r0") = (uint32_t)id;
    asm volatile(
        "svc #39"
        : "+r"(r0)
        :
        : "memory"
    );
    return (int)r0;
}


static inline void file_seek(int id, int pos) { //Moves the read/write cursor of file descriptor id to pos (SVC #40)
    register uint32_t r0 asm("r0") = (uint32_t)id;
    register uint32_t r1 asm("r1") = (uint32_t)pos;
    asm volatile(
        "svc #40"
        :
        : "r"(r0), "r"(r1)
        : "memory"
    );
}


static inline int open_next_file(int id) { //Opens the next entry inside directory descriptor id (SVC #41)
    register uint32_t r0 asm("r0") = (uint32_t)id;
    asm volatile(
        "svc #41"
        : "+r"(r0)
        :
        : "memory"
    );
    return (int)r0;
}


static inline const char *file_name(int id) { //Returns the entry name string for descriptor id (SVC #42)
    register uint32_t r0 asm("r0") = (uint32_t)id;
    asm volatile(
        "svc #42"
        : "+r"(r0)
        :
        : "memory"
    );
    return (const char *)r0;
}


static inline void rewind_dir(int id) { //Resets directory iteration cursor back to the first entry (SVC #43)
    register uint32_t r0 asm("r0") = (uint32_t)id;
    asm volatile(
        "svc #43"
        :
        : "r"(r0)
        : "memory"
    );
}


static inline bool file_exists(const char *filename) { //Checks whether a file or directory exists at filename
    int id = open_file(filename, FILE_READ);
    if (id < 0) return false;
    close_file(id);
    return true;
}


static inline void CPU_Reset(void) { //Triggers a hardware system reset (SVC #55)
    asm volatile("svc #55" : : : "memory");
}


static inline HARDWARE get_hardware_info(void) { //Queries target board, SoC, and CPU clock telemetry (SVC #56)
    HARDWARE hardware_info;
    register uint32_t r0 asm("r0") = (uint32_t)&hardware_info;
    asm volatile(
        "svc #56"
        :
        : "r"(r0)
        : "memory"
    );
    return hardware_info;
}


static inline long get_sys_ticks(void) { //Returns the monotonically increasing kernel tick counter (SVC #57)
    register uint32_t r0 asm("r0");
    asm volatile(
        "svc #57"
        : "=r"(r0)
        :
        : "memory"
    );
    return (long)r0;
}


static inline TIME get_sys_time(void) { //Returns formatted system uptime (hours, minutes, seconds, ms) (SVC #58)
    TIME time;
    register uint32_t r0 asm("r0") = (uint32_t)&time;
    asm volatile(
        "svc #58"
        :
        : "r"(r0)
        : "memory"
    );
    return time;
}


static inline uint32_t get_uptime_ms(void) { //Returns total system uptime in milliseconds
    TIME now = get_sys_time();
    return ((uint32_t)now.hour * 3600000UL)
         + ((uint32_t)now.minute * 60000UL)
         + ((uint32_t)now.second * 1000UL)
         + (uint32_t)now.msecond;
}