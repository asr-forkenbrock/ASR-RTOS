/*
 * 02_gpio_digital.ino
 *
 * Example: Dynamic ELF Digital GPIO Output & Input
 * Demonstrates loading and executing a compiled ELF payload from RAM (or SD
 * card) that configures digital GPIO pins, toggles an external indicator, and
 * mirrors a button state onto the onboard LED.
 *
 * Hardware Setup:
 *   - Pin 3:        External LED (with current-limiting resistor to GND)
 *   - Pin 17:       Momentary push-button connected to 3.3V (uses internal pull-down)
 *   - LED_BUILTIN:  Onboard status LED (Pin 13 on Teensy 4.x, Pin 25 on Pico)
 *   - SD Card:      Optional microSD card with /2_gpio_task.elf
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

#define LOAD_FROM_SD //Uncomment to load ELF binary from SD card instead of RAM


void GPIO_TASK(void) { //Task that loads and executes the dynamic digital GPIO ELF binary
    static int ptrs[1] = {LED_BUILTIN};
    #ifdef LOAD_FROM_SD
        LoadDiskProgram("/2_gpio_task.elf", ptrs);
    #else
        exec_elf(ucDataBlock, ptrs);
    #endif
}


void Start_tasks(void) { //function that you create all start-up tasks at
    os_create_task(GPIO_TASK, "GPIO_TASK", 1024); //create task before scheduler starts with a stack size of 1024
}


void setup(void) {
    os_start(); //Transfers control to the ASR RTOS scheduler (does not return)
}


void loop(void) {
    //Execution never reaches loop() once the RTOS scheduler starts
}
