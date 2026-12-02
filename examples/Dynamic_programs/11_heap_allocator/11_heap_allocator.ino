/*
 * 11_heap_allocator.ino
 *
 * Example: Dynamic ELF Page-Table Heap Allocator & Garbage Collection
 * Demonstrates ASR RTOS's task-tracked dynamic memory allocator and automatic
 * garbage collection across dynamically loaded ELF payloads. A worker ELF
 * task allocates heap memory and holds it while a supervisory demo ELF task
 * inspects heap metrics, terminates the worker, and runs a heap stress test.
 *
 * Hardware Setup:
 *   - USB Cable:  Connect target board to host PC (Serial Monitor @ 115200 baud)
 *   - SD Card:    Optional microSD card with /11_Leak_Task.elf & /11_Demo_Task.elf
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
#include "Leak_Task.h"
#include "Demo_Task.h"

#define LOAD_FROM_SD //Uncomment to load ELF binaries from SD card instead of RAM


void Leaky_Worker_Task(void) { //Task that loads and executes the heap-allocating worker ELF binary
    #ifdef LOAD_FROM_SD
        LoadDiskProgram("/11_Leak_Task.elf", nullptr);
    #else
        exec_elf(ucDataBlock, nullptr);
    #endif
}


void Heap_Demo_Task(void) { //Task that loads and executes the heap diagnostics and garbage collection ELF binary
    os_delay(100); //Allow brief window for worker ELF to finish loading
    #ifdef LOAD_FROM_SD
        LoadDiskProgram("/11_Demo_Task.elf", nullptr);
    #else
        exec_elf(ucDataBlock2, nullptr);
    #endif
}


void Start_tasks(void) { //function that you create all start-up tasks at
    os_create_task(Leaky_Worker_Task, "Leaky_Worker_Task", 1024); //create task before scheduler starts with a stack size of 1024
    os_create_task(Heap_Demo_Task,    "Heap_Demo_Task",    1024); //create task before scheduler starts with a stack size of 1024
}


void setup(void) {
    os_start(); //Transfers control to the ASR RTOS scheduler (does not return)
}


void loop(void) {
    //Execution never reaches loop() once the RTOS scheduler starts
}
