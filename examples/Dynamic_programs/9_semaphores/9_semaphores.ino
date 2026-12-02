/*
 * 09_semaphores.ino
 *
 * Example: Dynamic ELF Binary Semaphore Synchronization (Producer / Consumer)
 * Demonstrates signaling between two dynamic ELF tasks loaded from RAM (or SD
 * card) using a binary semaphore. A producer ELF task polls a push-button and
 * gives a semaphore on each rising edge, waking a blocked consumer ELF task
 * that toggles the onboard status LED.
 *
 * Hardware Setup:
 *   - Pin 17:       Momentary push-button connected to 3.3V (uses internal pull-down)
 *   - LED_BUILTIN:  Onboard status LED (Pin 13 on Teensy 4.x, Pin 25 on Pico)
 *   - SD Card:      Optional microSD card with /9_semaphores_Receiver.elf & /9_semaphores_Transmitter.elf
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
#include "RECEIVER_ELF.h"
#include "TRANSMITTER_ELF.h"

#define LOAD_FROM_SD //Uncomment to load ELF binaries from SD card instead of RAM

constexpr uint32_t BUTTON_PIN     = 17;
constexpr uint32_t STATUS_LED_PIN = LED_BUILTIN;

uint32_t button_semaphore = 0;


void Receiver_task(void) { //Consumer task that loads and executes the semaphore receiver ELF binary
    static int ptrs[2] = {(int)button_semaphore, (int)STATUS_LED_PIN};
    #ifdef LOAD_FROM_SD
        LoadDiskProgram("/9_semaphores_Receiver.elf", ptrs);
    #else
        exec_elf(ucDataBlock1, ptrs);
    #endif
}


void Transfer_task(void) { //Producer task that loads and executes the button transmitter ELF binary
    os_delay(10); //Allow brief window for receiver ELF to finish loading
    static int ptrs[2] = {(int)button_semaphore, (int)BUTTON_PIN};
    #ifdef LOAD_FROM_SD
        LoadDiskProgram("/9_semaphores_Transmitter.elf", ptrs);
    #else
        exec_elf(ucDataBlock, ptrs);
    #endif
}


void Start_tasks(void) { //function that you create all start-up tasks at
    button_semaphore = Create_Semaphore(BOOLEAN);

    os_create_task(Receiver_task, "Receiver_task", 1024); //create task before scheduler starts with a stack size of 1024
    os_create_task(Transfer_task, "Transfer_task", 1024); //create task before scheduler starts with a stack size of 1024
}


void setup(void) {
    os_start(); //Transfers control to the ASR RTOS scheduler (does not return)
}


void loop(void) {
    //Execution never reaches loop() once the RTOS scheduler starts
}
