/*
 * 09_semaphores.ino
 *
 * Example: Binary Semaphore Synchronization (Producer / Consumer)
 * Demonstrates signaling between two ASR RTOS tasks using a binary semaphore.
 * A producer task polls a push-button and gives a semaphore on each rising
 * edge, waking a blocked consumer task that toggles the onboard status LED.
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

#include <ASR_RTOS.h>

constexpr uint32_t BUTTON_PIN       = 17;
constexpr uint32_t STATUS_LED_PIN   = LED_BUILTIN;
constexpr uint32_t POLL_INTERVAL_MS = 50;

uint32_t button_semaphore = 0;


void Receiver_task(void) { //Consumer task that blocks on button_semaphore and toggles the onboard status LED
    GPIO_Init(STATUS_LED_PIN, GPIO_OUTPUT);

    bool led_status = false;

    while (1) {
        if (Take_Semaphore(button_semaphore, UINT32_MAX)) {
            led_status = !led_status;
            GPIO_Write(STATUS_LED_PIN, led_status ? GPIO_HIGH : GPIO_LOW);
        }
    }
}


void Transfer_task(void) { //Producer task that polls the push-button and signals button_semaphore on each rising edge
    GPIO_Init(BUTTON_PIN, GPIO_INPUT_PULL_DOWN);

    uint32_t prev_state = GPIO_LOW;

    while (1) {
        uint32_t button_state = GPIO_ReadDigital(BUTTON_PIN);

        //Trigger once per press (rising edge: 0 -> 1)
        if (button_state == GPIO_HIGH && prev_state == GPIO_LOW) {
            Give_Semaphore(button_semaphore);
        }

        prev_state = button_state;
        os_delay(POLL_INTERVAL_MS);
    }
}


void Start_tasks(void) { //function that you create all start-up tasks at
    button_semaphore = Create_Semaphore(BOOLEAN);

    os_create_task(Receiver_task, "Receiver_task", 1024); //create task before scheduler starts with a stack size of 1024
    os_create_task(Transfer_task, "Transfer_task", 1024); //create task before scheduler starts with a stack size of 1024
}


void setup(void) {
    os_start(); //Transfers control to the ASR RTOS scheduler (does not return)
}


void loop(void) {
    //Execution never reaches loop() once the RTOS scheduler starts
}
