/* 
RTOS.h

ASR RTOS - Custom RTOS with dynamic execution, task management,
mutexes, semaphores, and event groups.
Copyright (C) 2026 Noah Forkenbrock (@asr-forkenbrock) | ASR Computing

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#pragma once
#include <cstddef>
#include "../../Config.h"
#include "../drivers/Serial.h"
#include "Exceptions.h"
#include <functional>
#include <cstdint>
#include <stdint.h>

////////////////////////////////////////////////////////////////////////////////////////
// Task Structure //////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////
enum STATE {
    RUNNING, 
    READY, 
    SLEEPING, 
    BLOCKED, 
    EMPTY, 
    SUSPENDED, 
    TERMINATED
}; 

struct STACK {
    int size; 
    int used; 
    int stack_pointer; 
    int owner; //pid
}; 

struct TASK_INFO {
    int base_address; 
    int program_size; 
}; 

struct task_heap_tracking_t {
    void* pointer; 
    int size; 
    bool allocated = false; 
}; 

struct tcb_t {
    uint32_t *sp; 
    uint32_t stack_size = DEFAULT_STACK_SIZE; 
    uint32_t *stack;
    void (*entry)(void);
    const char* name;
    uint32_t priority; 
    uint32_t used_stack = 0;
    uint32_t system_heap_used = 0; 
    uint32_t highwater = 0; 
    uint64_t cpu_cycles;
    uint64_t wake_time = 0; 
    double cpu_usage_perc = 0.0; 
    STATE state = READY; 
    TASK_INFO task_info;    
    uint32_t task_id; 
    int watch_dog_kick = 0; 
    int cooldown = 0; 
    int ticks_since_run = 0;
    task_heap_tracking_t heap_tracker[MAX_TASK_ALLOCATIONS]; 
    int tasks_allocations = 0; 
    
    bool dynamic = false; 
    int dynamic_slot_number = -1; 
};

struct HEAP {
    int total; 
    int used; 
}; 

struct MEM_STAT {
    uint32_t total_sram; 
    uint32_t used_sram;
    uint32_t total_heap; 
    uint32_t used_heap; 
    uint32_t used_code; 
    uint32_t used_static; 
    uint32_t used_dma_static; 
}; 

inline int task_id_counter = 0; 
inline HEAP heap_info; 
inline HARDWARE hardware_info; 
inline uint8_t kill_queue_counter=0; 
inline tcb_t Tasks[MAX_TASKS]; 
inline uint8_t task_count    = 0;
inline uint8_t current_index = 0;
extern "C" {
    inline tcb_t *current_task = nullptr;
}
extern "C" void SVC_Handler(void); 
void os_SEND_EVENT(const char* str, int index); 

struct os_file_handle_t {
    File file; 
    uint32_t owner; 
    uint32_t handle; 
    bool allocated = 0; 
}; 

inline os_file_handle_t fs_handles[32]; 
inline uint32_t file_handler_counter = 0; 
////////////////////////////////////////////////////////////////////////////////////////
// Task Structure //////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////


////////////////////////////////////////////////////////////////////////////////////////
// Timing //////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////
struct TIME { 
    int hour;
    int minute; 
    int second;
    int msecond; 
}; 

inline TIME sys_time = {0,0,0,0};
volatile inline uint64_t time_ms = 0;
volatile inline uint64_t idle_counter = 0;
volatile inline int started_scheduler = 0; 
inline double cpu_usage = 0.0;
volatile inline long watchdog_counter = 0; 
volatile inline int previous_index = current_index; 
volatile inline int task_run_next_override = -1; 

void real_time_clock(); 
void Manage_Semaphores(); 
void Manage_EventGroups(); 
void Check_Sleepers(); 
void Tick_Round_Robin();
void Tick_Fixed_Priority_Preemptive();
void mySysTick(void); 
////////////////////////////////////////////////////////////////////////////////////////
// Timing //////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////


////////////////////////////////////////////////////////////////////////////////////////
// Multicore ///////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////

//  Coming in future versions 

////////////////////////////////////////////////////////////////////////////////////////
// Multicore ///////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////


////////////////////////////////////////////////////////////////////////////////////////
// MUTEX ///////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////

/**
 * @brief Mutex Configuration & Architectural Notes
 * 
 * 1. NON-RECURSIVE MUTEXES:
 *    Mutexes in ASR RTOS are strictly non-recursive. A task attempting to lock 
 *    a mutex it already owns will return without incrementing a lock count.
 * 
 * 2. PRIORITY INVERSION RISK:
 *    This mutex implementation DOES NOT feature Priority Inheritance. 
 *    A high-priority task blocking on a mutex held by a lower-priority task 
 *    may experience unbounded priority inversion if medium-priority tasks 
 *    preempt the low-priority owner. 
 * 
 *    Design Guidance: Keep critical sections as brief as possible and avoid 
 *    blocking calls (e.g., os_delay) while holding a mutex.
 */
 
struct Mutex {
    uint32_t owner = -1; 
    bool locked = false; 
    bool allocated = false; 
    uint32_t waiting_tasks[MAX_WAITING_TASKS]; 
    uint32_t waiting_count = 0; 
};

inline Mutex MutexPool[MAX_MUTEXES];
int os_create_mutex(); 
void os_lock_mutex(int mutex_num);
void os_unlock_mutex(int mutex_num);
void os_free_mutex(int mutex_num);
void os_release_mutex(uint32_t pid);
////////////////////////////////////////////////////////////////////////////////////////
// MUTEX ///////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////


////////////////////////////////////////////////////////////////////////////////////////
// SEMAPHORES //////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////
void os_yield(); 

enum SemaphoreTypes {
    BOOLEAN, 
    COUNTER
}; 

struct Semaphore_t {
    uint32_t id = 0; 
    uint32_t owner = 0; 
    uint16_t waiter_count = 0; 
    uint32_t waiting_tasks[MAX_WAITERS_SEMAPHORE];
    uint32_t waiter_timeout[MAX_WAITERS_SEMAPHORE];
    uint32_t waiter_elapsed[MAX_WAITERS_SEMAPHORE];
    SemaphoreTypes type; 
    bool allocated = false; 
    bool BOOL_SEMAPORE = false; 
    uint32_t counter_target = 0; 
    uint32_t counter = 0; 
    bool is_waiting = false; 
};

inline uint32_t SemaphoreCounterID = 1; 
inline Semaphore_t Semaphores[MAX_SEMAPHORES]; 

uint32_t Create_Semaphore(SemaphoreTypes type);
bool Take_Semaphore(uint32_t ID, uint32_t delay_time);
void Give_Semaphore(uint32_t ID);
void Manage_Semaphores();
Semaphore_t* GetSemaphore(uint32_t ID);
void Release_Semaphore(uint32_t ID);
////////////////////////////////////////////////////////////////////////////////////////
// SEMAPHORES //////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////


////////////////////////////////////////////////////////////////////////////////////////
// EVENT GROUPS ////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////
struct EventGroup_t {
    uint32_t id = 0; 
    uint32_t owner = 0;
    uint16_t waiter_count = 0; 
    uint32_t waiting_tasks[MAX_WAITERS_EVENT_GROUPS];
    uint32_t waiter_reference[MAX_WAITERS_EVENT_GROUPS];
    bool waiter_wait_on_all[MAX_WAITERS_EVENT_GROUPS];
    uint32_t waiter_timeout[MAX_WAITERS_EVENT_GROUPS];
    uint32_t waiter_elapsed[MAX_WAITERS_EVENT_GROUPS];
    uint32_t bit_group = 0; 
    bool allocated = false; 
    bool waiting = false; 
};

inline uint32_t EventGroupCounterID = 1;
inline EventGroup_t EventGroups[MAX_EVENT_GROUPS]; 

uint32_t Create_EventGroup();
void SetBits_EventGroup(uint32_t id, uint32_t set_bit);
uint32_t WaitBits_EventGroup(uint32_t id, uint32_t reference, bool clear, bool wait_on_all, uint32_t wait_time);
void Manage_EventGroups();
EventGroup_t* GetEventGroup(uint32_t id);
void Release_EventGroup(uint32_t id); 
////////////////////////////////////////////////////////////////////////////////////////
// EVENT GROUPS ////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////


////////////////////////////////////////////////////////////////////////////////////////
// QUEUES & MESSAGE BUFFERS ////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////

//  Coming in future versions 

////////////////////////////////////////////////////////////////////////////////////////
// QUEUES & MESSAGE BUFFERS ////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////


////////////////////////////////////////////////////////////////////////////////////////
// Scheduler ///////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////
void os_start_scheduler(void); 
void erase_prog(int index); 
void os_free_task_heap(int pid); 
void free_slot_dynamic(int pid); 
void os_release_file_handles(uint32_t pid); 
void task_reaper(); 
extern "C" void scheduler_select_next(void); 
////////////////////////////////////////////////////////////////////////////////////////
// Scheduler ///////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////


////////////////////////////////////////////////////////////////////////////////////////
// Generate and Kill Process ///////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////
void os_delay(long long ms); 
__attribute__((noreturn)) void task_exit(void); 
tcb_t* find_task_by_pid(uint32_t pid); 
void os_create_task(void (*entry)(void), const char *name, int stack_size = DEFAULT_STACK_SIZE, int prio = DEFAULT_TASK_PRIORITY); 
void os_task_set_priority(int new_priority); 
void erase_prog(int index); 
void os_kill_task(int ProcessID);
void os_yield();
////////////////////////////////////////////////////////////////////////////////////////
// Generate and Kill Process ///////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////







