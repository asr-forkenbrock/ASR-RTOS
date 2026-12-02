/*
 * 07_task_lifecycle.ino
 *
 * Example: Task Lifecycle & Termination
 * Demonstrates the complete lifecycle of ASR RTOS tasks, including:
 *   1. Self-terminating one-shot tasks that cleanly exit upon returning.
 *   2. Long-running periodic worker tasks.
 *   3. Supervisory tasks terminating another active task by PID via os_kill_task().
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

constexpr uint32_t WORKER_COUNT_INTERVAL_MS = 1000;
constexpr uint32_t SUPERVISOR_WAIT_MS       = 5000;
uint32_t WORKER_TASK_PID = 0; //PID assigned to Worker_Task



void OneShot_Task(void) { //One-shot task that runs once and triggers kernel cleanup upon returning
    printf(KERNEL_CONSOLE_PORT, "[OneShot_Task] Running once and exiting cleanly.\r\n");
}


void Worker_Task(void) { //Periodic worker task that increments a counter until terminated by Supervisor_Task
    WORKER_TASK_PID = os_get_task_id(); 
    int counter = 0;

    while (1) {
        printf(KERNEL_CONSOLE_PORT, "[Worker_Task] Counter: %d\r\n", counter);
        counter++;
        os_delay(WORKER_COUNT_INTERVAL_MS);
    }
}


void Supervisor_Task(void) { //Supervisory task that waits SUPERVISOR_WAIT_MS, kills Worker_Task by PID, and exits
    printf(KERNEL_CONSOLE_PORT, "[Supervisor_Task] Monitoring Worker_Task (PID %lu)...\r\n", WORKER_TASK_PID);
    os_delay(SUPERVISOR_WAIT_MS);

    printf(KERNEL_CONSOLE_PORT, "[Supervisor_Task] Terminating Worker_Task (PID %lu).\r\n", WORKER_TASK_PID);
    os_kill_task(WORKER_TASK_PID);

    printf(KERNEL_CONSOLE_PORT, "[Supervisor_Task] Worker terminated; exiting now.\r\n");
}


void Start_tasks(void) { //function that you create all start-up tasks at
    os_create_task(OneShot_Task,    "OneShot_Task",    1024); //create task before scheduler starts with a stack size of 1024
    os_create_task(Worker_Task,     "Worker_Task",     1024); //create task before scheduler starts with a stack size of 1024
    os_create_task(Supervisor_Task, "Supervisor_Task", 1024); //create task before scheduler starts with a stack size of 1024
}


void setup(void) {
    os_start(); //Transfers control to the ASR RTOS scheduler (does not return)
}


void loop(void) {
    //Execution never reaches loop() once the RTOS scheduler starts
}

