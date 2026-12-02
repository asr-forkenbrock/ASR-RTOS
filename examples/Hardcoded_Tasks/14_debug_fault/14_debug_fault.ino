/*
 * 14_debug_fault.ino
 *
 * Example: Hardware Fault Handling & Crash Diagnostics
 * Demonstrates ASR RTOS's custom ARM Cortex-M exception handlers (HardFault,
 * MemManage, BusFault, and UsageFault). Intentionally executes a malformed
 * binary payload inside a user task to trigger a processor fault, allowing
 * the kernel to capture the active task stack frame, dump register diagnostics
 * over the kernel console, and recover or halt safely.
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
#include "BAD_BIN.h"

constexpr uint32_t STARTUP_DELAY_MS = 1000;


void Fault_Test_Task(void) { //Task that intentionally executes an invalid binary image to trigger a Cortex-M fault exception
    os_delay(STARTUP_DELAY_MS); //Allow brief window for host serial monitor to connect before faulting

    printf(KERNEL_CONSOLE_PORT, "[Fault_Test] Executing invalid binary payload...\r\n");

    while (1) {
        exec(program_bin, program_bin_len);
        os_delay(100);
    }
}


void Start_tasks(void) { //function that you create all start-up tasks at
    os_create_task(Fault_Test_Task, "Fault_Test", 1024); //create task before scheduler starts with a stack size of 1024
}


void setup(void) {
    os_start(); //Transfers control to the ASR RTOS scheduler (does not return)
}


void loop(void) {
    //Execution never reaches loop() once the RTOS scheduler starts
}
