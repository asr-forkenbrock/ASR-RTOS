/*
 * asr_gpio.h
 *
 * SDK Module: Digital, Analog & PWM GPIO Syscalls
 * Provides user-space SVC wrappers and pin-level convenience helpers for
 * configuring GPIO pin directions, reading/writing digital logic states,
 * reading ADC channels, and generating PWM duty cycles.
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

#pragma once

#include <stdint.h>
#include <stdbool.h>

enum GPIO_MODE {
    GPIO_INPUT,
    GPIO_OUTPUT,
    GPIO_INPUT_PULL_UP,
    GPIO_INPUT_PULL_DOWN,
    GPIO_ANALOG
};

enum GPIO_SET {
    GPIO_LOW,
    GPIO_HIGH
};


static inline void GPIO_set(int pin, int mode) { //Configures a GPIO pin direction or peripheral mode (SVC #50)
    register uint32_t r0 asm("r0") = (uint32_t)pin;
    register uint32_t r1 asm("r1") = (uint32_t)mode;
    asm volatile(
        "svc #50"
        :
        : "r"(r0), "r"(r1)
        : "memory"
    );
}


static inline int GPIO_digital_read(int pin) { //Reads the logic state (GPIO_LOW / GPIO_HIGH) of a digital input pin (SVC #51)
    register uint32_t r0 asm("r0") = (uint32_t)pin;
    asm volatile(
        "svc #51"
        : "+r"(r0)
        :
        : "memory"
    );
    return (int)r0;
}


static inline void GPIO_digital_write(int pin, int val) { //Sets a digital output pin to GPIO_LOW or GPIO_HIGH (SVC #52)
    register uint32_t r0 asm("r0") = (uint32_t)pin;
    register uint32_t r1 asm("r1") = (uint32_t)val;
    asm volatile(
        "svc #52"
        :
        : "r"(r0), "r"(r1)
        : "memory"
    );
}


static inline uint16_t GPIO_analog_read(int pin) { //Samples an analog ADC input channel (SVC #53)
    register uint32_t r0 asm("r0") = (uint32_t)pin;
    asm volatile(
        "svc #53"
        : "+r"(r0)
        :
        : "memory"
    );
    return (uint16_t)r0;
}


static inline void GPIO_analog_write(int pin, uint16_t val) { //Writes a PWM duty cycle value to a PWM-capable pin (SVC #54)
    register uint32_t r0 asm("r0") = (uint32_t)pin;
    register uint32_t r1 asm("r1") = (uint32_t)val;
    asm volatile(
        "svc #54"
        :
        : "r"(r0), "r"(r1)
        : "memory"
    );
}


static inline void GPIO_toggle(int pin) { //Inverts the current logic state of a GPIO pin
    GPIO_digital_write(pin, GPIO_digital_read(pin) ? GPIO_LOW : GPIO_HIGH);
}