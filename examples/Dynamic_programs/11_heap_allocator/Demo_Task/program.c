/*
 * 11_Demo_Task.c
 *
 * Example: Dynamic ELF Page-Table Heap Allocator & Garbage Collection (Demo Task)
 * Dynamic ELF payload for 11_heap_allocator. Inspects kernel heap metrics via
 * get_heap_info(), terminates Leaky_Worker_Task via kill_task() to demonstrate
 * automatic kernel garbage collection, and runs a randomized multi-slot
 * malloc/free integrity stress test.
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

#define GC_TARGET_TASK_PID   3          //PID of Leaky_Worker_Task
#define DEMO_STEP_DELAY_MS   2000

#define FUZZ_SLOTS           16
#define FUZZ_ITERATIONS      64
#define FUZZ_MAX_BLOCK_BYTES 4096


static uint32_t next_rand(uint32_t *state) { //Deterministic LCG pseudo-random generator for heap fuzzing
    *state = (*state * 1664525U) + 1013904223U;
    return *state;
}


static void Display_Heap_Stats(void) { //Prints formatted byte utilization metrics from the kernel heap allocator
    HEAP stats      = get_heap_info();
    int  free_bytes = stats.total - stats.used;
    int  used_pct   = (stats.total > 0) ? ((stats.used * 100) / stats.total) : 0;

    uart_printf(KERNEL_CONSOLE_PORT, "#========================================================#\r\n");
    uart_printf(KERNEL_CONSOLE_PORT, "#  Used Memory : %d / %d bytes (%d%%)\r\n", stats.used, stats.total, used_pct);
    uart_printf(KERNEL_CONSOLE_PORT, "#  Free Memory : %d bytes\r\n", free_bytes);
    uart_printf(KERNEL_CONSOLE_PORT, "#========================================================#\r\n\r\n");
}


static void Run_Heap_Fuzz_Test(void) { //Runs a randomized allocation, data-integrity verification, and deallocation stress test
    uint8_t *blocks[FUZZ_SLOTS];
    uint32_t sizes[FUZZ_SLOTS];
    uint32_t failures  = 0;
    uint32_t rng_state = 12345U;

    for (uint32_t i = 0; i < FUZZ_SLOTS; i++) {
        blocks[i] = NULL;
        sizes[i]  = 0;
    }

    uart_printf(KERNEL_CONSOLE_PORT, "[Heap_Fuzz] Running %u randomized alloc/free cycles...\r\n", (uint32_t)FUZZ_ITERATIONS);

    for (uint32_t iter = 0; iter < FUZZ_ITERATIONS; iter++) {
        uint32_t slot = next_rand(&rng_state) % FUZZ_SLOTS;

        //If slot already holds an allocation, verify its contents and free it
        if (blocks[slot] != NULL) {
            uint8_t expected_tag = (uint8_t)(slot & 0xFF);
            for (uint32_t b = 0; b < sizes[slot]; b++) {
                if (blocks[slot][b] != expected_tag) {
                    failures++;
                    break;
                }
            }
            free(blocks[slot]);
            blocks[slot] = NULL;
            sizes[slot]  = 0;
        } else {
            //Allocate a random block size (64 B .. FUZZ_MAX_BLOCK_BYTES) and fill with tag
            uint32_t alloc_size = 64U + (next_rand(&rng_state) % (FUZZ_MAX_BLOCK_BYTES - 63U));
            uint8_t *ptr        = (uint8_t *)malloc((int)alloc_size);

            if (ptr != NULL) {
                uint8_t tag = (uint8_t)(slot & 0xFF);
                for (uint32_t b = 0; b < alloc_size; b++) {
                    ptr[b] = tag;
                }
                blocks[slot] = ptr;
                sizes[slot]  = alloc_size;
            } else {
                failures++;
            }
        }
    }

    //Clean up any remaining active slots
    for (uint32_t slot = 0; slot < FUZZ_SLOTS; slot++) {
        if (blocks[slot] != NULL) {
            free(blocks[slot]);
            blocks[slot] = NULL;
            sizes[slot]  = 0;
        }
    }

    uart_printf(KERNEL_CONSOLE_PORT, "[Heap_Fuzz] Complete. Integrity/allocation errors: %u\r\n", failures);
}


void program_entry(int *pSharedArray) { //Dynamic ELF entry point that orchestrates heap inspection, GC verification, and fuzz testing
    (void)pSharedArray;

    sleep(DEMO_STEP_DELAY_MS);

    uart_printf(KERNEL_CONSOLE_PORT, "\r\n=== ASR RTOS Heap Allocator & Garbage Collection Demo ===\r\n\r\n");

    //1. Inspect heap while Leaky_Worker_Task holds 64 KB
    uart_printf(KERNEL_CONSOLE_PORT, "[Step 1] Heap before task termination:\r\n");
    Display_Heap_Stats();

    //2. Kill worker task and allow kernel GC to reclaim its heap pages
    uart_printf(KERNEL_CONSOLE_PORT, "[Step 2] Terminating Leaky_Worker_Task (PID %d)...\r\n", GC_TARGET_TASK_PID);
    kill_task(GC_TARGET_TASK_PID);
    sleep(DEMO_STEP_DELAY_MS);

    uart_printf(KERNEL_CONSOLE_PORT, "[Step 3] Heap after garbage collection:\r\n");
    Display_Heap_Stats();

    //3. Execute randomized multi-slot fuzz test and confirm zero leaked pages
    uart_printf(KERNEL_CONSOLE_PORT, "[Step 4] Starting randomized heap fuzz test:\r\n");
    Run_Heap_Fuzz_Test();
    Display_Heap_Stats();

    uart_printf(KERNEL_CONSOLE_PORT, "[Heap_Demo] All heap checks complete. Exiting task.\r\n");
}
