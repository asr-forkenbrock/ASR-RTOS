/*
 * 3_gpio_task.c
 *
 * Example: Dynamic ELF PWM Output & Button-Triggered Ramp
 * Dynamic ELF payload for 03_gpio_analog_pwm[cite: 48]. Receives the onboard status LED
 * pin via pSharedArray[0] and board architecture flag via pSharedArray[1],
 * continuously fades an external LED on Pin 3 using PWM, and triggers a
 * duty-cycle ramp on the onboard status LED when Pin 17 is pressed[cite: 48].
 *
 * Hardware Setup:
 *   - Pin 3:        External LED (with current-limiting resistor to GND)
 *   - Pin 17:       Momentary push-button connected to 3.3V (uses internal pull-down)[cite: 48]
 *   - LED_BUILTIN:  Onboard status LED (Pin 13 on Teensy 4.x, Pin 25 on Pico)
 *
 * ASR RTOS - Custom RTOS with dynamic execution, task management,
 * mutexes, semaphores, and event groups[cite: 48].
 * Copyright (C) 2026 Noah Forkenbrock (@asr-forkenbrock) | ASR Computing[cite: 48]
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version[cite: 48].
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details[cite: 48].
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>[cite: 48].
 */

#include <asr_std.h>

#define EXT_LED_PIN      3
#define BUTTON_PIN       17
#define LOOP_INTERVAL_MS 2


void program_entry(int *pSharedArray) { //Dynamic ELF entry point that fades an external PWM LED and ramps the onboard LED on button press
    int status_led_pin = pSharedArray[0];
    int imxrt1062      = pSharedArray[1];

    GPIO_set(EXT_LED_PIN,    GPIO_OUTPUT);
    GPIO_set(status_led_pin, GPIO_OUTPUT);
    GPIO_set(BUTTON_PIN,     GPIO_INPUT_PULL_DOWN);

    uint8_t ext_led_duty        = 0;
    bool    ext_led_dir         = false;
    uint8_t stat_led_duty       = 0;
    bool    button_state_action = false;

    while (1) {
        //Fade external LED duty cycle up and down (0 -> 255 -> 0)
        if (ext_led_duty > 254) ext_led_dir = true;
        if (ext_led_duty < 1)   ext_led_dir = false;
        ext_led_duty = ext_led_dir ? (ext_led_duty - 1) : (ext_led_duty + 1);
        GPIO_analog_write(EXT_LED_PIN, ext_led_duty);

        //Trigger onboard LED PWM ramp on active-high button press
        if (!button_state_action) {
            if (GPIO_digital_read(BUTTON_PIN) == GPIO_HIGH) {
                stat_led_duty       = (imxrt1062 == 1) ? 0 : 255;
                button_state_action = true;
            }
        }

        if (button_state_action) {
            if (imxrt1062 == 1) {
                stat_led_duty++;
                if (stat_led_duty >= 254) {
                    stat_led_duty       = 255;
                    button_state_action = false;
                }
            } else {
                stat_led_duty--;
                if (stat_led_duty == 0) {
                    button_state_action = false;
                }
            }
            GPIO_analog_write(status_led_pin, stat_led_duty);
        }

        sleep(LOOP_INTERVAL_MS);
    }
}
