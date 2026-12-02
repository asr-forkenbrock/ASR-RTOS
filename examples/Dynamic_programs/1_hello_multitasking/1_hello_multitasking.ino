/*
 * 01_hello_multitasking.ino
 *
 * Example: Dynamic ELF Multitasking & Preemptive Scheduling
 * Demonstrates spawning two concurrent dynamic ELF tasks from RAM (or SD card)
 * running at independent intervals—one toggling the onboard status LED and
 * another printing periodic heartbeats over the USB serial console.
 *
 * Hardware Setup:
 *   - USB Cable:    Connect target board to host PC (Serial Monitor @ 115200 baud)
 *   - LED_BUILTIN:  Onboard status LED (Pin 13 on Teensy 4.x, Pin 25 on Pico)
 *   - SD Card:      Optional microSD card with /1_LED_Heartbeat.elf & /1_Console_Heartbeat.elf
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
#include "Console_Heartbeat.h"
#include "LED_Heartbeat.h"

//#define LOAD_FROM_SD //Uncomment to load ELF binaries from SD card instead of RAM


void LED_Heartbeat_Task(void) { //Task that loads and executes the dynamic LED heartbeat ELF binary
    static int ptrs[1] = {LED_BUILTIN};
    #ifdef LOAD_FROM_SD
        LoadDiskProgram("/1_LED_Heartbeat.elf", ptrs);
    #else
        exec_elf(ucDataBlock, ptrs);
    #endif
}


void Console_Heartbeat_Task(void) { //Task that loads and executes the dynamic console heartbeat ELF binary
    os_delay(100); 
    #ifdef LOAD_FROM_SD
        LoadDiskProgram("/1_Console_Heartbeat.elf", nullptr);
    #else
        exec_elf(ucDataBlock1, nullptr);
    #endif
}


void Start_tasks(void) { //function that you create all start-up tasks at
    os_create_task(LED_Heartbeat_Task,     "LED_Heartbeat",     1024); //create task before scheduler starts with a stack size of 1024
    os_create_task(Console_Heartbeat_Task, "Console_Heartbeat", 1024); //create task before scheduler starts with a stack size of 1024
}


void setup(void) {
    os_start(); //Transfers control to the ASR RTOS scheduler (does not return)
}


void loop(void) {
    //Execution never reaches loop() once the RTOS scheduler starts
}

