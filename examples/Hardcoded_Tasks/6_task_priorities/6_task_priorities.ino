/*
 * 06_task_priorities.ino
 *
 * Example: Preemptive Task Priorities & Scheduling
 * Demonstrates how ASR RTOS prioritizes execution when multiple tasks compete
 * for CPU time. A low-priority background worker runs continuously while a
 * high-priority real-time task periodically wakes from os_delay(), immediately
 * preempts the background loop to execute a time-critical step, and yields back.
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

constexpr uint32_t LOW_TASK_PRIORITY        = 1;
constexpr uint32_t HIGH_TASK_PRIORITY       = 3;
constexpr uint32_t HIGH_TASK_INTERVAL_MS    = 1000;
constexpr uint32_t LOW_TASK_LOG_INTERVAL_MS = 250;


void Low_Priority_Task(void) { //Low-priority background worker that runs continuously when higher-priority tasks are blocked
    uint32_t work_cycles = 0;
    uint32_t last_report = 0;

    while (1) {
        work_cycles++;

        TIME now = os_get_time();
        uint32_t elapsed_ms = (now.hour * 3600000UL) + (now.minute * 60000UL) + (now.second * 1000UL) + now.msecond;

        if ((elapsed_ms - last_report) >= LOW_TASK_LOG_INTERVAL_MS) {
            printf(KERNEL_CONSOLE_PORT, "[Low_Prio  | Prio %lu] Background cycles: %lu\r\n", LOW_TASK_PRIORITY, work_cycles);
            last_report = elapsed_ms;
        }
    }
}


void High_Priority_Task(void) { //High-priority real-time task that wakes every HIGH_TASK_INTERVAL_MS and preempts Low_Priority_Task
    uint32_t event_count = 0;

    while (1) {
        event_count++;
        printf(KERNEL_CONSOLE_PORT, "\r\n>>> [High_Prio | Prio %lu] PREEMPTED background task (Event #%lu) <<<\r\n\r\n", HIGH_TASK_PRIORITY, event_count);
        os_delay(HIGH_TASK_INTERVAL_MS);
    }
}


void Start_tasks(void) { //function that you create all start-up tasks at
    os_create_task(Low_Priority_Task,  "Low_Priority",  1024, LOW_TASK_PRIORITY);  //create low-priority task before scheduler starts
    os_create_task(High_Priority_Task, "High_Priority", 1024, HIGH_TASK_PRIORITY); //create high-priority task before scheduler starts
}


void setup(void) {
    os_start(); //Transfers control to the ASR RTOS scheduler (does not return)
}


void loop(void) {
    //Execution never reaches loop() once the RTOS scheduler starts
}
