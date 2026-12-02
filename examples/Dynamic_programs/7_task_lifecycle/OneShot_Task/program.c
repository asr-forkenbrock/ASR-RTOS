/*
 * 7_OneShot_Task.c
 *
 * Example: Dynamic ELF Task Lifecycle & Termination (One-Shot Task)
 * Dynamic ELF payload for 07_task_lifecycle. Executes a single console
 * print action and automatically triggers kernel task cleanup upon returning
 * from program_entry().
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


void program_entry(int *pSharedArray) { //Dynamic ELF entry point that runs a single action and exits cleanly
    (void)pSharedArray;

    uart_printf(USB_UART1, "[OneShot_Task] Running once and exiting cleanly.\r\n");
}
