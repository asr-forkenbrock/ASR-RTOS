/*
 * 13_worker_task.c
 *
 * Example: Dynamic ELF SD Card Filesystem & Interactive Serial Shell (Worker Task)
 * Dynamic ELF payload for 13_sd_demo. Receives the onboard status LED pin via
 * pSharedArray[0] and toggles it at 100 ms intervals as a concurrent background
 * indicator while the interactive SD filesystem shell runs in the foreground.
 *
 * Hardware Setup:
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

#define BLINK_INTERVAL_MS 100


void program_entry(int *pSharedArray) { //Dynamic ELF entry point that toggles the onboard status LED at BLINK_INTERVAL_MS
    int status_led_pin = pSharedArray[0];

    GPIO_set(status_led_pin, GPIO_OUTPUT);
    bool led_state = false;

    while (1) {
        led_state = !led_state;
        GPIO_digital_write(status_led_pin, led_state ? GPIO_HIGH : GPIO_LOW);
        sleep(BLINK_INTERVAL_MS);
    }
}
