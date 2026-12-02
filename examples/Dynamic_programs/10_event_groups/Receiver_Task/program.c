/*
 * 10_event_group_Receiver.c
 *
 * Example: Dynamic ELF Event Group Synchronization (Consumer Task)
 * Dynamic ELF payload for 10_event_groups. Receives the event group handle via
 * pSharedArray[0], status LED pin via pSharedArray[1], and combined event
 * bitmask via pSharedArray[2]. Blocks until all required button event bits are
 * set (logical AND), clears the flags, and toggles the onboard status LED.
 *
 * Hardware Setup:
 *   - Pin 17:       Momentary push-button 1 connected to 3.3V (uses internal pull-down)
 *   - Pin 23:       Momentary push-button 2 connected to 3.3V (uses internal pull-down)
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


void program_entry(int *pSharedArray) { //Dynamic ELF entry point that waits for all button event bits and toggles the status LED
    uint32_t buttons_event_group = (uint32_t)pSharedArray[0];
    int      status_led_pin      = pSharedArray[1];
    uint32_t evt_buttons_ready   = (uint32_t)pSharedArray[2];

    GPIO_set(status_led_pin, GPIO_OUTPUT);

    bool led_status = false;

    while (1) {
        if (wait_bits_event_group(buttons_event_group, evt_buttons_ready, true, WAIT_FOREVER)) {
            led_status = !led_status;
            GPIO_digital_write(status_led_pin, led_status ? GPIO_HIGH : GPIO_LOW);
        }
    }
}
