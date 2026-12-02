/*
 * 9_semaphores_Transmitter.c
 *
 * Example: Dynamic ELF Binary Semaphore Synchronization (Producer Task)
 * Dynamic ELF payload for 09_semaphores. Receives the semaphore handle via
 * pSharedArray[0] and push-button pin via pSharedArray[1], polls the button
 * for rising edges, and signals the semaphore to wake the consumer task.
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

#define POLL_INTERVAL_MS 10


void program_entry(int *pSharedArray) { //Dynamic ELF entry point that polls the push-button and signals button_semaphore on rising edges
    uint32_t button_semaphore = (uint32_t)pSharedArray[0];
    int      button_pin       = pSharedArray[1];

    GPIO_set(button_pin, GPIO_INPUT_PULL_DOWN);

    int prev_state = GPIO_LOW;

    while (1) {
        int button_state = GPIO_digital_read(button_pin);

        //Trigger once per press (rising edge: 0 -> 1)
        if (button_state == GPIO_HIGH && prev_state == GPIO_LOW) {
            give_semaphore(button_semaphore);
        }

        prev_state = button_state;
        sleep(POLL_INTERVAL_MS);
    }
}
