/*
 * 11_heap_allocator.ino
 *
 * Example: Page-Table Heap Allocator & Task Garbage Collection
 * Demonstrates ASR RTOS's task-tracked dynamic memory allocator (os_malloc /
 * os_free) and heap diagnostics (get_heap_stats). Showcases two core memory
 * management behaviors:
 *   1. Automatic Garbage Collection: Reclaiming orphaned heap pages when a
 *      task is terminated via os_kill_task().
 *   2. Explicit Allocation & Stress Fuzzing: Performing multi-block random-size
 *      allocations, integrity pattern verification, and deterministic frees.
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

#include <ASR_RTOS.h>

constexpr uint32_t GC_TARGET_TASK_PID   = 3;          //PID of Leaky_Worker_Task
constexpr size_t   LEAK_ALLOC_BYTES     = 64 * 1024;  //64 KB allocation test
constexpr uint32_t DEMO_STEP_DELAY_MS   = 2000;

constexpr size_t   FUZZ_SLOTS           = 16;
constexpr size_t   FUZZ_ITERATIONS      = 64;
constexpr size_t   FUZZ_MAX_BLOCK_BYTES = 4096;


void Display_Heap_Stats(void) { //Prints formatted byte and page utilization metrics from the kernel page-table heap allocator
    HeapStats_t stats = get_heap_stats();
    uint32_t used_pct = (stats.total_bytes > 0) ? ((stats.used_bytes * 100U) / stats.total_bytes) : 0U;

    printf(KERNEL_CONSOLE_PORT, "#========================================================#\r\n");
    printf(KERNEL_CONSOLE_PORT, "#  Used Memory : %u / %u bytes (%u%%)\r\n", stats.used_bytes, stats.total_bytes, used_pct);
    printf(KERNEL_CONSOLE_PORT, "#  Free Memory : %u bytes\r\n", stats.free_bytes);
    printf(KERNEL_CONSOLE_PORT, "#  Page Usage  : %u used, %u free (Total: %u)\r\n", stats.used_pages, stats.free_pages, stats.total_pages);
    printf(KERNEL_CONSOLE_PORT, "#========================================================#\r\n\r\n");
}


void Run_Heap_Fuzz_Test(void) { //Runs a randomized allocation, data-integrity verification, and deallocation stress test across multiple slots
    uint8_t* blocks[FUZZ_SLOTS] = { nullptr };
    size_t   sizes[FUZZ_SLOTS]  = { 0 };
    uint32_t failures           = 0;

    printf(KERNEL_CONSOLE_PORT, "[Heap_Fuzz] Running %u randomized alloc/free cycles...\r\n", (unsigned int)FUZZ_ITERATIONS);

    srand(12345);

    for (size_t iter = 0; iter < FUZZ_ITERATIONS; iter++) {
        size_t slot = rand() % FUZZ_SLOTS;

        //If slot already holds an allocation, verify its contents and free it
        if (blocks[slot] != nullptr) {
            uint8_t expected_tag = (uint8_t)(slot & 0xFF);
            for (size_t b = 0; b < sizes[slot]; b++) {
                if (blocks[slot][b] != expected_tag) {
                    failures++;
                    break;
                }
            }
            os_free(blocks[slot]);
            blocks[slot] = nullptr;
            sizes[slot]  = 0;
        } else {
            //Allocate a random block size (64 B .. FUZZ_MAX_BLOCK_BYTES) and fill with tag
            size_t alloc_size = 64 + (rand() % (FUZZ_MAX_BLOCK_BYTES - 63));
            uint8_t* ptr = (uint8_t*)os_malloc(alloc_size);

            if (ptr != nullptr) {
                uint8_t tag = (uint8_t)(slot & 0xFF);
                for (size_t b = 0; b < alloc_size; b++) {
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
    for (size_t slot = 0; slot < FUZZ_SLOTS; slot++) {
        if (blocks[slot] != nullptr) {
            os_free(blocks[slot]);
            blocks[slot] = nullptr;
            sizes[slot]  = 0;
        }
    }

    printf(KERNEL_CONSOLE_PORT, "[Heap_Fuzz] Complete. Integrity/allocation errors: %u\r\n", failures);
}


void Leaky_Worker_Task(void) { //Worker task that allocates 64 KB via os_malloc() and holds it without freeing to demonstrate kernel GC
    uint8_t* buffer = (uint8_t*)os_malloc(LEAK_ALLOC_BYTES);
    if (buffer != nullptr) {
        buffer[0] = 0xAA; //Touch memory to ensure page commitment
    }

    while (1) {
        os_delay(1000);
    }
}


void Heap_Demo_Task(void) { //Orchestrates the heap inspection, garbage collection test, and randomized heap fuzz test
    os_delay(DEMO_STEP_DELAY_MS);

    printf(KERNEL_CONSOLE_PORT, "\r\n=== ASR RTOS Heap Allocator & Garbage Collection Demo ===\r\n\r\n");

    //Inspect heap while Leaky_Worker_Task holds 64 KB
    printf(KERNEL_CONSOLE_PORT, "[Step 1] Heap before task termination:\r\n");
    Display_Heap_Stats();

    //Kill worker task and allow kernel GC to reclaim its heap pages
    printf(KERNEL_CONSOLE_PORT, "[Step 2] Terminating Leaky_Worker_Task (PID %u)...\r\n", GC_TARGET_TASK_PID);
    os_kill_task(GC_TARGET_TASK_PID);
    os_delay(DEMO_STEP_DELAY_MS);

    printf(KERNEL_CONSOLE_PORT, "[Step 3] Heap after garbage collection:\r\n");
    Display_Heap_Stats();

    //Execute randomized multi-slot fuzz test and confirm zero leaked pages
    printf(KERNEL_CONSOLE_PORT, "[Step 4] Starting randomized heap fuzz test:\r\n");
    Run_Heap_Fuzz_Test();
    Display_Heap_Stats();

    printf(KERNEL_CONSOLE_PORT, "[Heap_Demo] All heap checks complete. Exiting task.\r\n");
}


void Start_tasks(void) { //function that you create all start-up tasks at
    os_create_task(Leaky_Worker_Task, "Leaky_Worker", 1024); //create task before scheduler starts with a stack size of 1024
    os_create_task(Heap_Demo_Task,    "Heap_Demo",    4096); //create task before scheduler starts with a stack size of 4096
}


void setup(void) {
    os_start(); //Transfers control to the ASR RTOS scheduler (does not return)
}


void loop(void) {
    //Execution never reaches loop() once the RTOS scheduler starts
}
