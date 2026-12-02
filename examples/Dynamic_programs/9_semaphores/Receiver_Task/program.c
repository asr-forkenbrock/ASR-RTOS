/*
 * 9_semaphores_Receiver.c
 *
 * Example: Dynamic ELF Binary Semaphore Synchronization (Consumer Task)
 * Dynamic ELF payload for 09_semaphores. Receives the semaphore handle via
 * pSharedArray[0] and status LED pin via pSharedArray[1], blocks on the
 * binary semaphore, and toggles the onboard status LED whenever signaled.
 *
 * Hardware Setup:
 *   - Pin 17:       Momentary push-button connected to 3.3V (uses internal pull-down)
 *   - LED_BUILTIN:  Onboard status LED (Pin 13 on Teensy 4.x, Pin 25 on Pico)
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


void program_entry(int *pSharedArray) { //Dynamic ELF entry point that blocks on button_semaphore and toggles the status LED
    uint32_t button_semaphore = (uint32_t)pSharedArray[0];
    int      led_pin          = pSharedArray[1];

    GPIO_set(led_pin, GPIO_OUTPUT);

    bool led_status = false;

    while (1) {
        if (take_semaphore(button_semaphore, UINT32_MAX)) {
            led_status = !led_status;
            GPIO_digital_write(led_pin, led_status ? GPIO_HIGH : GPIO_LOW);
        }
    }
}
