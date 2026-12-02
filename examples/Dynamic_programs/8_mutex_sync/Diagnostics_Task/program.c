/*
 * 8_Diagnostics_Task.c
 *
 * Example: Dynamic ELF Mutex Synchronization (Diagnostics Task)
 * Dynamic ELF payload for 08_mutex_sync. Receives the shared mutex-protected
 * print callback via pSharedArray[0] and transmission interval via
 * pSharedArray[1], transmitting periodic diagnostic heartbeats over USB
 * UART without interleaving with concurrent tasks.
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

typedef void (*print_protected_fn_t)(const char *, uint32_t);


void program_entry(int *pSharedArray) { //Dynamic ELF entry point that transmits periodic diagnostic heartbeats via the mutex-protected print callback
    print_protected_fn_t print_protected_message = (print_protected_fn_t)pSharedArray[0];
    int                  slow_interval_ms        = pSharedArray[1];
    uint32_t             heartbeat_count         = 0;

    while (1) {
        heartbeat_count++;
        print_protected_message("Diagnostics", heartbeat_count);
        sleep(slow_interval_ms);
    }
}
