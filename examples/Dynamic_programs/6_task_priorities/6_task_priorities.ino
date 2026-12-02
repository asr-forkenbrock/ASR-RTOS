/*
 * 06_task_priorities.ino
 *
 * Example: Dynamic ELF Preemptive Task Priorities & Scheduling
 * Demonstrates how ASR RTOS prioritizes execution across dynamically loaded
 * ELF tasks. A low-priority background worker ELF runs continuously while a
 * high-priority real-time ELF task periodically wakes, preempts the background
 * loop, and yields back.
 *
 * Hardware Setup:
 *   - USB Cable:  Connect target board to host PC (Serial Monitor @ 115200 baud)
 *   - SD Card:    Optional microSD card with /6_Low_Priority.elf & /6_High_Priority.elf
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
#include "Low_Priority.h"
#include "High_Priority.h"

#define LOAD_FROM_SD //Uncomment to load ELF binaries from SD card instead of RAM

constexpr uint32_t LOW_TASK_PRIORITY  = 1;
constexpr uint32_t HIGH_TASK_PRIORITY = 3;


void Low_Priority_Task(void) { //Task that loads and executes the low-priority background worker ELF binary
    #ifdef LOAD_FROM_SD
        LoadDiskProgram("/6_Low_Priority.elf", nullptr);
    #else
        exec_elf(ucDataBlock1, nullptr);
    #endif
}


void High_Priority_Task(void) { //Task that loads and executes the high-priority preemptive ELF binary
    os_delay(100); 
    #ifdef LOAD_FROM_SD
        LoadDiskProgram("/6_High_Priority.elf", nullptr);
    #else
        exec_elf(ucDataBlock, nullptr);
    #endif
}


void Start_tasks(void) { //function that you create all start-up tasks at
    os_create_task(Low_Priority_Task,  "Low_Priority",  1024, LOW_TASK_PRIORITY);  //create low-priority task before scheduler starts
    os_create_task(High_Priority_Task, "High_Priority", 1024, HIGH_TASK_PRIORITY); //create high-priority task before scheduler starts
}


void setup(void) {
    os_start(); //Transfers control to the ASR RTOS scheduler (does not return)
}


void loop(void) {
    //Execution never reaches loop() once the RTOS scheduler starts
}
