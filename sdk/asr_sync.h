/*
 * asr_sync.h
 *
 * SDK Module: Inter-Task Synchronization Primitives
 * Provides user-space SVC wrappers for creating, acquiring, signaling, and
 * releasing ASR RTOS mutexes, binary/counting semaphores, and event groups.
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

enum SemaphoreTypes {
    BOOLEAN,
    COUNTING
};


static inline uint32_t create_mutex(void) { //Allocates a new kernel mutex and returns its handle (SVC #61)
    register uint32_t r0 asm("r0");
    asm volatile(
        "svc #61"
        : "=r"(r0)
        :
        : "memory"
    );
    return r0;
}


static inline void lock_mutex(int mutex_num) { //Blocks until mutex_num is acquired by the calling task (SVC #62)
    register uint32_t r0 asm("r0") = (uint32_t)mutex_num;
    asm volatile(
        "svc #62"
        :
        : "r"(r0)
        : "memory"
    );
}


static inline void unlock_mutex(int mutex_num) { //Releases ownership of mutex_num (SVC #63)
    register uint32_t r0 asm("r0") = (uint32_t)mutex_num;
    asm volatile(
        "svc #63"
        :
        : "r"(r0)
        : "memory"
    );
}


static inline void free_mutex(int mutex_num) { //Destroys and frees a kernel mutex handle (SVC #64)
    register uint32_t r0 asm("r0") = (uint32_t)mutex_num;
    asm volatile(
        "svc #64"
        :
        : "r"(r0)
        : "memory"
    );
}


static inline uint32_t create_semaphore(enum SemaphoreTypes type) { //Creates a BOOLEAN or COUNTING semaphore (SVC #65)
    register uint32_t r0 asm("r0") = (uint32_t)type;
    asm volatile(
        "svc #65"
        : "+r"(r0)
        :
        : "memory"
    );
    return r0;
}


static inline void give_semaphore(uint32_t sem_id) { //Increments or signals sem_id, waking a waiting task (SVC #66)
    register uint32_t r0 asm("r0") = sem_id;
    asm volatile(
        "svc #66"
        :
        : "r"(r0)
        : "memory"
    );
}


static inline uint32_t take_semaphore(uint32_t sem_id, uint32_t timeout) { //Waits up to timeout ms to acquire sem_id (SVC #67)
    register uint32_t r0 asm("r0") = sem_id;
    register uint32_t r1 asm("r1") = timeout;
    asm volatile(
        "svc #67"
        : "+r"(r0)
        : "r"(r1)
        : "memory"
    );
    return r0;
}


static inline void release_semaphore(uint32_t sem_id) { //Destroys and frees a kernel semaphore handle (SVC #68)
    register uint32_t r0 asm("r0") = sem_id;
    asm volatile(
        "svc #68"
        :
        : "r"(r0)
        : "memory"
    );
}


static inline uint32_t create_event_group(void) { //Allocates a new 32-bit event flag group (SVC #69)
    register uint32_t r0 asm("r0");
    asm volatile(
        "svc #69"
        : "=r"(r0)
        :
        : "memory"
    );
    return r0;
}


static inline void set_bits_event_group(uint32_t eg_id, uint32_t bits) { //Sets one or more event bits in eg_id (SVC #70)
    register uint32_t r0 asm("r0") = eg_id;
    register uint32_t r1 asm("r1") = bits;
    asm volatile(
        "svc #70"
        :
        : "r"(r0), "r"(r1)
        : "memory"
    );
}


static inline uint32_t wait_bits_event_group(uint32_t eg_id, uint32_t bits, bool wait_all, uint32_t timeout) { //Waits for event bits in eg_id (SVC #71)
    register uint32_t r0 asm("r0") = eg_id;
    register uint32_t r1 asm("r1") = bits;
    register uint32_t r2 asm("r2") = (uint32_t)wait_all;
    register uint32_t r3 asm("r3") = timeout;
    asm volatile(
        "svc #71"
        : "+r"(r0)
        : "r"(r1), "r"(r2), "r"(r3)
        : "memory"
    );
    return r0;
}


static inline void release_event_group(uint32_t eg_id) { //Destroys and frees a kernel event group handle (SVC #72)
    register uint32_t r0 asm("r0") = eg_id;
    asm volatile(
        "svc #72"
        :
        : "r"(r0)
        : "memory"
    );
}