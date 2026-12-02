/*
 * 12_Compute_Worker.c
 *
 * Example: Dynamic ELF Live System Diagnostics & Task Monitor (Compute Worker)
 * Dynamic ELF payload for 12_system_diagnostics. Executes periodic
 * floating-point calculations in the background to provide active task
 * activity while the diagnostics monitor inspects kernel telemetry.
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

#define COMPUTE_INTERVAL_MS 50


void program_entry(int *pSharedArray) { //Dynamic ELF entry point that performs periodic floating-point background math
    (void)pSharedArray;
    float angle = 0.0f;

    while (1) {
        for (int i = 0; i < 64; i++) {
            angle += 0.01f;
            float s = (angle * 3.1459f / 6.4739f);
            (void)s;
        }
        sleep(COMPUTE_INTERVAL_MS);
    }
}
