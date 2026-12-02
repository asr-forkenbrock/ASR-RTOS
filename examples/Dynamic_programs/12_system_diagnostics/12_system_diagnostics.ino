/*
 * 12_system_diagnostics.ino
 *
 * Example: Dynamic ELF Live System Diagnostics & Task Monitor
 * Demonstrates spawning multiple dynamic ELF tasks from SD card (or RAM)
 * while a monitor ELF task queries kernel telemetry across hardware info,
 * page-table heap/SRAM utilization, and active Task Control Blocks (TCBs).
 *
 * Hardware Setup:
 *   - USB Cable:    Connect target board to host PC (Serial Monitor @ 115200 baud)
 *   - LED_BUILTIN:  Onboard status LED (Pin 13 on Teensy 4.x, Pin 25 on Pico)
 *   - SD Card:      microSD card with /12_Heartbeat.elf, /12_Compute_Worker.elf, & /12_Sys_Diagnostics.elf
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

#define LOAD_FROM_SD //Comment out to embed and execute ELF binaries from RAM instead of SD card

#ifndef LOAD_FROM_SD
    #include "Compute_Worker.h"
    #include "Heartbeat.h"
    #include "Sys_Diagnostics.h"
#endif


void Heartbeat_Worker_Task(void) { //Background worker task that loads and executes the LED heartbeat ELF binary
    static int ptrs[1] = {LED_BUILTIN};
    #ifdef LOAD_FROM_SD
        LoadDiskProgram("/12_Heartbeat.elf", ptrs);
    #else
        exec_elf((uint8_t*)ucDataBlock1, ptrs, 0);
    #endif
}


void Compute_Worker_Task(void) { //Background compute task that loads and executes the floating-point workload ELF binary
    os_delay(500);
    #ifdef LOAD_FROM_SD
        LoadDiskProgram("/12_Compute_Worker.elf", nullptr);
    #else
        exec_elf((uint8_t*)ucDataBlock, nullptr, 0);
    #endif
}


void Diagnostics_Monitor_Task(void) { //System monitor task that loads and executes the live diagnostics dashboard ELF binary
    os_delay(1000);
    #ifdef LOAD_FROM_SD
        LoadDiskProgram("/12_Sys_Diagnostics.elf", nullptr);
    #else
        exec_elf((uint8_t*)ucDataBlock2, nullptr, 0);
    #endif
}


void Start_tasks(void) { //function that you create all start-up tasks at
    os_create_task(Heartbeat_Worker_Task,    "Heartbeat",       1024, DEFAULT_TASK_PRIORITY); //create task before scheduler starts
    os_create_task(Compute_Worker_Task,      "Compute_Worker",  1024, DEFAULT_TASK_PRIORITY); //create task before scheduler starts
    os_create_task(Diagnostics_Monitor_Task, "Sys_Diagnostics", 2048, DEFAULT_TASK_PRIORITY); //create task before scheduler starts
}


void setup(void) {
    os_start(); //Transfers control to the ASR RTOS scheduler (does not return)
}


void loop(void) {
    //Execution never reaches loop() once the RTOS scheduler starts
}
