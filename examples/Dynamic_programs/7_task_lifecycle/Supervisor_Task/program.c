/*
 * 7_Supervisor_Task.c
 *
 * Example: Dynamic ELF Task Lifecycle & Termination (Supervisor Task)
 * Dynamic ELF payload for 07_task_lifecycle. Monitors Worker_Task (PID 4),
 * waits 5000 ms, terminates the worker externally using kill_task(), and
 * exits cleanly itself.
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

#include <asr_std.h>

#define WORKER_TASK_PID    4
#define SUPERVISOR_WAIT_MS 5000


void program_entry(int *pSharedArray) { //Dynamic ELF entry point that waits 5 seconds, terminates Worker_Task by PID, and exits
    (void)pSharedArray;

    uart_printf(USB_UART1, "[Supervisor_Task] Monitoring Worker_Task (PID %d)...\r\n", WORKER_TASK_PID);

    sleep(SUPERVISOR_WAIT_MS);

    uart_printf(USB_UART1, "[Supervisor_Task] Terminating Worker_Task (PID %d).\r\n", WORKER_TASK_PID);
    kill_task(WORKER_TASK_PID);

    uart_printf(USB_UART1, "[Supervisor_Task] Worker terminated; exiting now.\r\n");
}
