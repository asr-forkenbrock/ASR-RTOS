/*
 * 10_event_groups.ino
 *
 * Example: Event Group Synchronization (Multi-Producer / Single-Consumer)
 * Demonstrates synchronizing multiple ASR RTOS tasks using an event group.
 * Two independent producer tasks monitor separate push-buttons and set
 * distinct event bits on each rising edge. A consumer task blocks until
 * both event bits are set (logical AND), clears the flags, and toggles the
 * onboard status LED.
 *
 * Hardware Setup:
 *   - Pin 17:       Momentary push-button 1 connected to 3.3V (internal pull-down)
 *   - Pin 23:       Momentary push-button 2 connected to 3.3V (internal pull-down)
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

#include <ASR_RTOS.h>

constexpr uint32_t BUTTON_PIN_1     = 17;
constexpr uint32_t BUTTON_PIN_2     = 23;
constexpr uint32_t STATUS_LED_PIN   = LED_BUILTIN;
constexpr uint32_t POLL_INTERVAL_MS = 50;

uint32_t buttons_event_group = 0;

constexpr uint32_t EVT_B1_READY      = (1U << 0);
constexpr uint32_t EVT_B2_READY      = (1U << 1);
constexpr uint32_t EVT_BUTTONS_READY = (EVT_B1_READY | EVT_B2_READY);


void Receiver_task(void) { //Consumer task that blocks until both button event bits are set, clears them, and toggles the onboard status LED
    GPIO_Init(STATUS_LED_PIN, GPIO_OUTPUT);

    bool led_status = false;

    while (1) {
        //Wait for both EVT_B1_READY and EVT_B2_READY (wait_all = true, clear_on_exit = true)
        if (WaitBits_EventGroup(buttons_event_group, EVT_BUTTONS_READY, true, true, UINT32_MAX)) {
            led_status = !led_status;
            GPIO_Write(STATUS_LED_PIN, led_status ? GPIO_HIGH : GPIO_LOW);
        }
    }
}


void Transfer_task1(void) { //Producer task 1 that polls Button 1 and sets EVT_B1_READY on each rising edge
    GPIO_Init(BUTTON_PIN_1, GPIO_INPUT_PULL_DOWN);

    uint32_t prev_state = GPIO_LOW;

    while (1) {
        uint32_t button_state = GPIO_ReadDigital(BUTTON_PIN_1);

        if (button_state == GPIO_HIGH && prev_state == GPIO_LOW) {
            SetBits_EventGroup(buttons_event_group, EVT_B1_READY);
        }

        prev_state = button_state;
        os_delay(POLL_INTERVAL_MS);
    }
}


void Transfer_task2(void) { //Producer task 2 that polls Button 2 and sets EVT_B2_READY on each rising edge
    GPIO_Init(BUTTON_PIN_2, GPIO_INPUT_PULL_DOWN);

    uint32_t prev_state = GPIO_LOW;

    while (1) {
        uint32_t button_state = GPIO_ReadDigital(BUTTON_PIN_2);

        if (button_state == GPIO_HIGH && prev_state == GPIO_LOW) {
            SetBits_EventGroup(buttons_event_group, EVT_B2_READY);
        }

        prev_state = button_state;
        os_delay(POLL_INTERVAL_MS);
    }
}


void Start_tasks(void) { //function that you create all start-up tasks at
    buttons_event_group = Create_EventGroup();

    os_create_task(Receiver_task,  "Receiver_task",  1024); //create task before scheduler starts with a stack size of 1024
    os_create_task(Transfer_task1, "Transfer_task1", 1024); //create task before scheduler starts with a stack size of 1024
    os_create_task(Transfer_task2, "Transfer_task2", 1024); //create task before scheduler starts with a stack size of 1024
}


void setup(void) {
    os_start(); //Transfers control to the ASR RTOS scheduler (does not return)
}


void loop(void) {
    //Execution never reaches loop() once the RTOS scheduler starts
}
