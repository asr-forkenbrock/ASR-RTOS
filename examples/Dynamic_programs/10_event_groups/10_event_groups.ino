/*
 * 10_event_groups.ino
 *
 * Example: Dynamic ELF Event Group Synchronization (Multi-Producer / Single-Consumer)
 * Demonstrates synchronizing multiple dynamic ELF tasks loaded from RAM (or SD
 * card) using an event group. Two independent producer ELF tasks monitor separate
 * push-buttons and set distinct event bits on each rising edge, waking a
 * consumer ELF task that clears the flags and toggles the onboard status LED.
 *
 * Hardware Setup:
 *   - Pin 17:       Momentary push-button 1 connected to 3.3V (internal pull-down)
 *   - Pin 23:       Momentary push-button 2 connected to 3.3V (internal pull-down)
 *   - LED_BUILTIN:  Onboard status LED (Pin 13 on Teensy 4.x, Pin 25 on Pico)
 *   - SD Card:      Optional microSD card with /10_event_group_Receiver.elf & /10_event_group_Transmitter.elf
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

//#define LOAD_FROM_SD //Uncomment to load ELF binaries from SD card instead of RAM

constexpr uint32_t BUTTON_PIN_1   = 17;
constexpr uint32_t BUTTON_PIN_2   = 23;
constexpr uint32_t STATUS_LED_PIN = LED_BUILTIN;

constexpr uint32_t EVT_B1_READY      = (1U << 0);
constexpr uint32_t EVT_B2_READY      = (1U << 1);
constexpr uint32_t EVT_BUTTONS_READY = (EVT_B1_READY | EVT_B2_READY);

uint32_t buttons_event_group = 0;


void Receiver_task(void) { //Consumer task that loads and executes the event group receiver ELF binary
    static int ptrs[3] = {(int)buttons_event_group, (int)STATUS_LED_PIN, (int)EVT_BUTTONS_READY};
    #ifdef LOAD_FROM_SD
        LoadDiskProgram("/10_event_group_Receiver.elf", ptrs);
    #else
        exec_elf((uint8_t*)ucDataBlock1, ptrs);
    #endif
}


void Transfer_task1(void) { //Producer task 1 that loads and executes the Button 1 transmitter ELF binary
    os_delay(100);
    static int ptrs[3] = {(int)buttons_event_group, (int)BUTTON_PIN_1, (int)EVT_B1_READY};
    #ifdef LOAD_FROM_SD
        LoadDiskProgram("/10_event_group_Transmitter.elf", ptrs);
    #else
        exec_elf((uint8_t*)ucDataBlock, ptrs);
    #endif
}


void Transfer_task2(void) { //Producer task 2 that loads and executes the Button 2 transmitter ELF binary
    os_delay(100);
    static int ptrs[3] = {(int)buttons_event_group, (int)BUTTON_PIN_2, (int)EVT_B2_READY};
    #ifdef LOAD_FROM_SD
        LoadDiskProgram("/10_event_group_Transmitter.elf", ptrs);
    #else
        exec_elf((uint8_t*)ucDataBlock, ptrs);
    #endif
}


void Start_tasks(void) { //function that you create all start-up tasks at
    buttons_event_group = Create_EventGroup();

    os_create_task(Receiver_task,  "Receiver_task",  1024); //create task before scheduler starts with a stack size of 1024
    os_create_task(Transfer_task1, "Transfer_task1", 1024); //create task before scheduler starts with a stack size of 1024
    os_create_task(Transfer_task2, "Transfer_task2", 1024); //create task before scheduler starts with a stack size of 1024
}


void setup(void) {
    os_start(); //Transfers control to the ASR RTOS scheduler (does not return)
}


void loop(void) {
    //Execution never reaches loop() once the RTOS scheduler starts
}
