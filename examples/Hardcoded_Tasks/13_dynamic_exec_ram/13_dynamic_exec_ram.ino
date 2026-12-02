/*
 * 13_dynamic_exec_ram.ino
 *
 * Example: Dynamic ELF Binary Execution from RAM
 * Demonstrates loading and executing a compiled ELF payload directly from
 * memory inside an ASR RTOS task using exec_elf(). Allows standalone,
 * position-independent binaries embedded in firmware (via ELF_FILE.h) to be
 * spawned dynamically without requiring an external SD card.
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
#include "ELF_FILE.h"

constexpr uint32_t STARTUP_DELAY_MS = 1000;


void Exec_ELF_Task(void) { //Loader task that waits for host serial enumeration, executes the embedded ELF binary image, and exits
    os_delay(STARTUP_DELAY_MS);

    printf(KERNEL_CONSOLE_PORT, "[Exec_ELF] Loading and executing embedded ELF binary...\r\n");
    exec_elf(ucDataBlock, nullptr);
    printf(KERNEL_CONSOLE_PORT, "[Exec_ELF] ELF execution call completed. Exiting loader task.\r\n");
}


void Start_tasks(void) { //function that you create all start-up tasks at
    os_create_task(Exec_ELF_Task, "Exec_ELF", 1024); //create task before scheduler starts with a stack size of 1024
}


void setup(void) {
    os_start(); //Transfers control to the ASR RTOS scheduler (does not return)
}


void loop(void) {
    //Execution never reaches loop() once the RTOS scheduler starts
}
