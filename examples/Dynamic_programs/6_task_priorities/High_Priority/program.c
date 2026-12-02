/*
 * 6_High_Priority.c
 *
 * Example: Dynamic ELF Preemptive Task Priorities & Scheduling (High-Priority Worker)
 * Dynamic ELF payload for 06_task_priorities. Sets its task priority from
 * pSharedArray[0] (defaulting to 3), periodically wakes from sleep() to
 * preempt the low-priority background worker, and yields back.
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

#define CONSOLE_PORT          1
#define DEFAULT_HIGH_PRIORITY 3
#define HIGH_TASK_INTERVAL_MS 1000


void program_entry(int *pSharedArray) { //Dynamic ELF entry point that periodically preempts lower-priority tasks
    int prio = DEFAULT_HIGH_PRIORITY;
    if (pSharedArray != NULL && pSharedArray[0] > 0) {
        prio = pSharedArray[0];
    }

    set_task_priority(prio);

    uint32_t event_count = 0;

    while (1) {
        event_count++;

        uart_print_string("\r\n>>> [High_Prio | Prio ", CONSOLE_PORT);
        uart_print_number(prio, CONSOLE_PORT);
        uart_print_string("] PREEMPTED background task (Event #", CONSOLE_PORT);
        uart_print_number((int)event_count, CONSOLE_PORT);
        uart_print_string(") <<<\r\n\r\n", CONSOLE_PORT);

        sleep(HIGH_TASK_INTERVAL_MS);
    }
}
