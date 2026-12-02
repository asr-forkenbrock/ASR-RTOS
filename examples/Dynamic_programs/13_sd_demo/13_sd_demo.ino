/*
 * 13_sd_demo.ino
 *
 * Example: Dynamic ELF SD Card Filesystem & Interactive Serial Shell
 * Demonstrates loading and executing an interactive USB serial filesystem
 * terminal ELF binary from RAM (or SD card) alongside a concurrent LED
 * heartbeat worker ELF task.
 *
 * Hardware Setup:
 *   - SD Card:      Insert FAT32-formatted microSD card into onboard slot (or SPI SD)
 *   - USB Cable:    Connect target board to host PC (Serial Monitor @ 115200 baud)
 *   - LED_BUILTIN:  Onboard status LED (Pin 13 on Teensy 4.x, Pin 25 on Pico)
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
#include "File_Terminal.h"
#include "Worker_Task.h"

#define LOAD_FROM_SD //Uncomment to load ELF binaries from SD card instead of RAM


void File_Terminal(void) { //Task that loads and executes the interactive SD filesystem shell ELF binary
    os_delay(100); //Allow brief window for terminal ELF to finish loading
    #ifdef LOAD_FROM_SD
        LoadDiskProgram("/13_file_term.elf", nullptr);
    #else
        exec_elf(ucDataBlock, nullptr);
    #endif
}


void Worker_Task(void) { //Background worker task that loads and executes the LED heartbeat ELF binary
    os_delay(10); //Allow brief window for terminal ELF to finish loading
    static int ptrs[1] = {LED_BUILTIN};
    #ifdef LOAD_FROM_SD
        LoadDiskProgram("/13_worker_task.elf", ptrs);
    #else
        exec_elf(ucDataBlock1, ptrs);
    #endif
}


void Start_tasks(void) { //function that you create all start-up tasks at
    os_create_task(Worker_Task,   "Worker_Task",   512);  //create task before scheduler starts with a stack size of 512
    os_create_task(File_Terminal, "File_Terminal", 2048); //create task before scheduler starts with a stack size of 2048
}


void setup(void) {
    os_start(); //Transfers control to the ASR RTOS scheduler (does not return)
}


void loop(void) {
    //Execution never reaches loop() once the RTOS scheduler starts
}
