/*
 * 6_Low_Priority.c
 *
 * Example: Dynamic ELF Preemptive Task Priorities & Scheduling (Low-Priority Worker)
 * Dynamic ELF payload for 06_task_priorities. Sets its task priority from
 * pSharedArray[0] (defaulting to 1) and runs a continuous background compute
 * loop, periodically reporting completed cycles whenever higher-priority tasks
 * are blocked.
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

#define CONSOLE_PORT             1
#define DEFAULT_LOW_PRIORITY     1
#define LOW_TASK_LOG_INTERVAL_MS 250U


void program_entry(int *pSharedArray) { //Dynamic ELF entry point that runs continuous background work at low priority
    int prio = DEFAULT_LOW_PRIORITY;
    if (pSharedArray != NULL && pSharedArray[0] > 0) {
        prio = pSharedArray[0];
    }

    set_task_priority(prio);

    uint32_t work_cycles = 0;
    uint32_t last_report = 0;

    while (1) {
        work_cycles++;

        uint32_t elapsed_ms = get_uptime_ms();

        if ((elapsed_ms - last_report) >= LOW_TASK_LOG_INTERVAL_MS) {
            uart_print_string("[Low_Prio  | Prio ", CONSOLE_PORT);
            uart_print_number(prio, CONSOLE_PORT);
            uart_print_string("] Background cycles: ", CONSOLE_PORT);
            uart_print_number((int)work_cycles, CONSOLE_PORT);
            uart_print_string("\r\n", CONSOLE_PORT);

            last_report = elapsed_ms;
        }
    }
}
