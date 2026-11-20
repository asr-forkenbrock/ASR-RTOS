/*
 * 1_gpio_digital.ino
 *
 * Example: Digital GPIO Output & Input (Polling)
 * Demonstrates configuring digital pins for push-pull output and internal
 * pull-down input, toggling an external indicator, and mirroring a button
 * state onto the onboard LED inside an ASR RTOS task.
 *
 * Hardware Setup:
 *   - Pin 3:           External LED (with current-limiting resistor to GND)
 *   - Pin 17:          Momentary push-button connected to 3.3V (uses internal pull-down)
 *   - LED_BUILTIN:     Onboard status LED (Pin 13 on Teensy 4.x)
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

// ============================================================================
// Pin Definitions & Constants
// ============================================================================
constexpr uint32_t EXT_LED_PIN      = 3;
constexpr uint32_t BUTTON_PIN       = 17;
constexpr uint32_t STATUS_LED_PIN   = LED_BUILTIN;
constexpr uint32_t LOOP_INTERVAL_MS = 50;

// ============================================================================
// RTOS Tasks
// ============================================================================

/**
 * @brief Toggles an external LED at 10 Hz and mirrors the button input state
 *        onto the onboard LED.
 */
void GPIO_Demo_Task(void) {
    // Configure digital pin directions and internal pull resistors
    GPIO_Init(EXT_LED_PIN,    GPIO_OUTPUT);
    GPIO_Init(STATUS_LED_PIN, GPIO_OUTPUT);
    GPIO_Init(BUTTON_PIN,     GPIO_INPUT_PULL_DOWN);

    bool ext_led_state = false;

    while (1) {
        // Toggle external LED
        ext_led_state = !ext_led_state;
        GPIO_Write(EXT_LED_PIN, ext_led_state ? GPIO_HIGH : GPIO_LOW);

        // Mirror active-high button state to the onboard LED
        uint32_t button_state = GPIO_ReadDigital(BUTTON_PIN);
        GPIO_Write(STATUS_LED_PIN, (button_state == 1) ? GPIO_HIGH : GPIO_LOW);

        // Yield CPU to other tasks for 50 ms
        os_delay(LOOP_INTERVAL_MS);
    }
}

// ============================================================================
// Kernel Initialization & Entry Point
// ============================================================================

/**
 * @brief Registers user tasks with the ASR RTOS scheduler prior to kickoff.
 */
void Start_tasks(void) {
    os_create_task(GPIO_Demo_Task, "GPIO_Demo", 1024);
}

void setup(void) {
    os_start(); // Transfers control to the ASR RTOS scheduler (does not return)
}

void loop(void) {
    // Execution never reaches loop() once the RTOS scheduler starts
}
