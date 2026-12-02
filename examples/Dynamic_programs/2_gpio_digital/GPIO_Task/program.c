/*
 * 2_gpio_task.c
 *
 * Example: Dynamic ELF Digital GPIO Output & Input
 * Dynamic ELF payload for 02_gpio_digital. Receives the onboard status LED
 * pin via pSharedArray[0], toggles an external LED on Pin 3, and mirrors
 * an active-high push-button on Pin 17 to the onboard status LED.
 *
 * Hardware Setup:
 *   - Pin 3:        External LED (with current-limiting resistor to GND)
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

#define EXT_LED_PIN      3
#define BUTTON_PIN       17
#define LOOP_INTERVAL_MS 50


void program_entry(int *pSharedArray) { //Dynamic ELF entry point that toggles the external LED and mirrors button state
    int status_led_pin = pSharedArray[0];

    GPIO_set(EXT_LED_PIN,    GPIO_OUTPUT);
    GPIO_set(status_led_pin, GPIO_OUTPUT);
    GPIO_set(BUTTON_PIN,     GPIO_INPUT_PULL_DOWN);

    bool ext_led_state = false;

    while (1) {
        ext_led_state = !ext_led_state;
        GPIO_digital_write(EXT_LED_PIN, ext_led_state ? GPIO_HIGH : GPIO_LOW);

        int button_state = GPIO_digital_read(BUTTON_PIN);
        GPIO_digital_write(status_led_pin, (button_state == GPIO_HIGH) ? GPIO_HIGH : GPIO_LOW);

        sleep(LOOP_INTERVAL_MS);
    }
}
