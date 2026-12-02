/*
 * 11_Leak_Task.c
 *
 * Example: Dynamic ELF Page-Table Heap Allocator & Garbage Collection (Worker Task)
 * Dynamic ELF payload for 11_heap_allocator. Allocates 64 KB via malloc() and
 * holds the allocation without freeing so the kernel's automatic garbage
 * collector can reclaim its heap pages upon task termination.
 *
 * Hardware Setup:
 *   - USB Cable:  Connect target board to host PC (Serial Monitor @ 115200 baud)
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

#include <asr_std.h>

#define LEAK_ALLOC_BYTES (64 * 1024)


void program_entry(int *pSharedArray) { //Dynamic ELF entry point that allocates 64 KB and holds it until terminated
    (void)pSharedArray;

    uint8_t *buffer = (uint8_t *)malloc(LEAK_ALLOC_BYTES);
    if (buffer != NULL) {
        buffer[0] = 0xAA; //Touch memory to ensure page commitment
    }

    while (1) {
        sleep(1000);
    }
}
