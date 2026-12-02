/*
 * 01_hello_multitasking.ino
 *
 * Example: Basic Multitasking & Preemptive Scheduling
 * Demonstrates the core foundation of ASR RTOS with zero external wiring
 * required. Spawns two concurrent tasks running at independent intervals—one
 * toggling the onboard status LED and another printing periodic heartbeats
 * over the USB serial console.
 *
 * Hardware Setup:
 *   - USB Cable:    Connect Teensy 4.x to host PC (Serial Monitor @ 115200 baud)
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

constexpr uint32_t STATUS_LED_PIN      = LED_BUILTIN;
constexpr uint32_t BLINK_INTERVAL_MS   = 250;
constexpr uint32_t CONSOLE_INTERVAL_MS = 1000;

void LED_Heartbeat_Task(void) { //Task that will flash the onboard led at a rate of BLINK_INTERVAL_MS
    GPIO_Init(STATUS_LED_PIN, GPIO_OUTPUT);
    bool led_state = false;
    while (1) {
        led_state = !led_state;
        GPIO_Write(STATUS_LED_PIN, led_state ? GPIO_HIGH : GPIO_LOW);
        os_delay(BLINK_INTERVAL_MS);
    }
}


void Console_Heartbeat_Task(void) { //Task that will print uptime and counter at the rate of CONSOLE_INTERVAL_MS
    uint32_t tick_count = 0;
    printf(KERNEL_CONSOLE_PORT, "\r\n=== ASR RTOS Multitasking Started ===\r\n");
    while (1){
        tick_count++;
        TIME now = os_get_time();
        printf(KERNEL_CONSOLE_PORT, "[Heartbeat #%lu] Uptime: %02d:%02d:%02d.%03d\r\n", tick_count, now.hour, now.minute, now.second, now.msecond);
        os_delay(CONSOLE_INTERVAL_MS);
    }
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

