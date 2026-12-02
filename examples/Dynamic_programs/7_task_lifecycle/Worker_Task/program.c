/*
 * 7_Worker_Task.c
 *
 * Example: Dynamic ELF Task Lifecycle & Termination (Worker Task)
 * Dynamic ELF payload for 07_task_lifecycle. Increments and prints an
 * active counter every 1000 ms until externally terminated by the supervisory
 * ELF task via kill_task().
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

#define WORKER_COUNT_INTERVAL_MS 1000


void program_entry(int *pSharedArray) { //Dynamic ELF entry point that increments and prints a counter until terminated
    (void)pSharedArray;
    int counter = 0;

    while (1) {
        uart_printf(USB_UART1, "[Worker_Task] Counter: %d\r\n", counter);
        counter++;
        sleep(WORKER_COUNT_INTERVAL_MS);
    }
}
