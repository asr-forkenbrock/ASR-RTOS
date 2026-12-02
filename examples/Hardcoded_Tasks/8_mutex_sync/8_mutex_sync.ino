/*
 * 08_mutex_sync.ino
 *
 * Example: Mutex Synchronization (Shared USB UART Protection)
 * Demonstrates protecting a shared peripheral resource (USB serial port)
 * across multiple concurrent ASR RTOS tasks using a mutex. Two worker tasks
 * transmit multi-part status messages at different intervals; acquiring the
 * mutex ensures their lines never interleave or corrupt each other.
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

constexpr int      CONSOLE_PORT     = KERNEL_CONSOLE_PORT;
constexpr uint32_t FAST_INTERVAL_MS = 250;
constexpr uint32_t SLOW_INTERVAL_MS = 600;

uint32_t uart_mutex = 0;


void print_protected_message(const char* task_tag, uint32_t count) { //Atomically writes a multi-segment message while holding uart_mutex
    os_lock_mutex(uart_mutex);
    printf(CONSOLE_PORT, "[%s] ", task_tag);
    os_delay(10); //Simulate multi-packet work that would otherwise interleave
    printf(CONSOLE_PORT, "Message #%lu -> ", count);
    printf(CONSOLE_PORT, "Transmission complete.\r\n");
    os_unlock_mutex(uart_mutex);
}


void Telemetry_Task(void) { //High-frequency worker task transmitting telemetry frames over USB UART
    uint32_t packet_count = 0;

    while (1) {
        packet_count++;
        print_protected_message("Telemetry", packet_count);
        os_delay(FAST_INTERVAL_MS);
    }
}


void Diagnostics_Task(void) { //Lower-frequency worker task transmitting diagnostic heartbeats over USB UART
    uint32_t heartbeat_count = 0;

    while (1) {
        heartbeat_count++;
        print_protected_message("Diagnostics", heartbeat_count);
        os_delay(SLOW_INTERVAL_MS);
    }
}


void Start_tasks(void) { //function that you create all start-up tasks at
    uart_mutex = os_create_mutex();

    os_create_task(Telemetry_Task,   "Telemetry",   1024); //create task before scheduler starts with a stack size of 1024
    os_create_task(Diagnostics_Task, "Diagnostics", 1024); //create task before scheduler starts with a stack size of 1024
}


void setup(void) {
    os_start(); //Transfers control to the ASR RTOS scheduler (does not return)
}


void loop(void) {
    //Execution never reaches loop() once the RTOS scheduler starts
}
