/*
 * 07_task_lifecycle.ino
 *
 * Example: Dynamic ELF Task Lifecycle & Termination
 * Demonstrates the complete lifecycle of dynamic ELF tasks in ASR RTOS:
 *   1. Self-terminating one-shot ELF tasks that cleanly exit upon returning.
 *   2. Long-running periodic worker ELF tasks.
 *   3. Supervisory ELF tasks terminating another active task via os_kill_task().
 *
 * Hardware Setup:
 *   - USB Cable:  Connect target board to host PC (Serial Monitor @ 115200 baud)
 *   - SD Card:    Optional microSD card with /7_OneShot_Task.elf, /7_Worker_Task.elf, & /7_Supervisor_Task.elf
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
#include "OneShot_Task.h"
#include "Worker_Task.h"
#include "Supervisor_Task.h"

//#define LOAD_FROM_SD //Uncomment to load ELF binaries from SD card instead of RAM


void OneShot_Task(void) { //Task that loads and executes the one-shot ELF binary
    #ifdef LOAD_FROM_SD
        LoadDiskProgram("/7_OneShot_Task.elf", nullptr);
    #else
        exec_elf(ucDataBlock, nullptr);
    #endif
}


void Worker_Task(void) { //Task that loads and executes the periodic worker ELF binary
    os_delay(100);
    #ifdef LOAD_FROM_SD
        LoadDiskProgram("/7_Worker_Task.elf", nullptr);
    #else
        exec_elf(ucDataBlock1, nullptr);
    #endif
}


void Supervisor_Task(void) { //Task that loads and executes the supervisory ELF binary
    os_delay(100);
    #ifdef LOAD_FROM_SD
        LoadDiskProgram("/7_Supervisor_Task.elf", nullptr);
    #else
        exec_elf(ucDataBlock2, nullptr);
    #endif
}


void Start_tasks(void) { //function that you create all start-up tasks at
    os_create_task(OneShot_Task,    "OneShot_Task",    1024); //create task before scheduler starts with a stack size of 1024
    os_create_task(Worker_Task,     "Worker_Task",     1024); //create task before scheduler starts with a stack size of 1024
    os_create_task(Supervisor_Task, "Supervisor_Task", 1024); //create task before scheduler starts with a stack size of 1024
}


void setup(void) {
    os_start(); //Transfers control to the ASR RTOS scheduler (does not return)
}


void loop(void) {
    //Execution never reaches loop() once the RTOS scheduler starts
}
