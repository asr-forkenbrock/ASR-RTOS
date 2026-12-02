/*
 * 03_gpio_analog_pwm.ino
 *
 * Example: PWM Output & Button-Triggered Ramp
 * Demonstrates generating hardware PWM signals alongside digital input polling
 * inside an ASR RTOS task. Continuously fades an external LED in and out while
 * triggering a brightness ramp on the onboard LED when a push-button is pressed.
 *
 * Hardware Setup:
 *   - Pin 3:           External LED (with current-limiting resistor to GND)
 *   - Pin 17:          Momentary push-button connected to 3.3V (uses internal pull-down)
 *   - LED_BUILTIN:     Onboard status LED (Pin 13 on Teensy 4.x, Pin 25 on Pico)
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

#include <ASR_RTOS.h>

constexpr uint32_t EXT_LED_PIN      = 3;
constexpr uint32_t BUTTON_PIN       = 17;
constexpr uint32_t STATUS_LED_PIN   = LED_BUILTIN;
constexpr uint32_t LOOP_INTERVAL_MS = 2;


void PWM_Demo_Task(void) { //Task that fades an external LED via PWM and triggers a brightness ramp on the onboard LED upon a button press
    GPIO_Init(EXT_LED_PIN,    GPIO_OUTPUT);
    GPIO_Init(STATUS_LED_PIN, GPIO_OUTPUT);
    GPIO_Init(BUTTON_PIN,     GPIO_INPUT_PULL_DOWN);

    uint8_t ext_led_duty = 0;
    bool    ext_led_dir  = false;

    uint8_t     stat_led_duty       = 0;
    static bool button_state_action = false;

    while (1) {
        #if defined(__IMXRT1062__)
            //Fade external LED duty cycle up and down (0 -> 255 -> 0)
            if (ext_led_duty > 254) { ext_led_dir = true; }
            if (ext_led_duty < 1)   { ext_led_dir = false; }
            ext_led_duty = ext_led_dir ? (ext_led_duty - 1) : (ext_led_duty + 1);
            GPIO_WritePWM(EXT_LED_PIN, ext_led_duty);

            //Trigger onboard LED PWM ramp on active-high button press
            if (!button_state_action) {
                uint32_t button_state = GPIO_ReadDigital(BUTTON_PIN);
                if (button_state == GPIO_HIGH) {
                    stat_led_duty       = 0;
                    button_state_action = true;
                }
            }

            if (button_state_action) {
                stat_led_duty = stat_led_duty + 1;
                if (stat_led_duty == 254) {
                    stat_led_duty       = 255;
                    button_state_action = false;
                }
                GPIO_WritePWM(STATUS_LED_PIN, stat_led_duty);
            }

            os_delay(LOOP_INTERVAL_MS);
        #else
            //Fade external LED duty cycle up and down (0 -> 255 -> 0)
            if (ext_led_duty > 254) { ext_led_dir = true; }
            if (ext_led_duty < 1)   { ext_led_dir = false; }
            ext_led_duty = ext_led_dir ? (ext_led_duty - 1) : (ext_led_duty + 1);
            GPIO_WritePWM(EXT_LED_PIN, ext_led_duty);

            //Trigger onboard LED PWM ramp on active-high button press
            if (!button_state_action) {
                uint32_t button_state = GPIO_ReadDigital(BUTTON_PIN);
                if (button_state == GPIO_HIGH) {
                    stat_led_duty       = 255;
                    button_state_action = true;
                }
            }

            if (button_state_action) {
                stat_led_duty = stat_led_duty - 1;
                if (stat_led_duty == 0) {
                    stat_led_duty       = 0;
                    button_state_action = false;
                }
                GPIO_WritePWM(STATUS_LED_PIN, stat_led_duty);
            }

            os_delay(LOOP_INTERVAL_MS);
        #endif
    }
}


void Start_tasks(void) { //function that you create all start-up tasks at
    os_create_task(PWM_Demo_Task, "PWM_Demo", 1024); //create task before scheduler starts with a stack size of 1024
}


void setup(void) {
    os_start(); //Transfers control to the ASR RTOS scheduler (does not return)
}


void loop(void) {
    //Execution never reaches loop() once the RTOS scheduler starts
}
