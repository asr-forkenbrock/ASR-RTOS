/* 
RTOS.cpp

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


#include "RTOS.h"

////////////////////////////////////////////////////////////////////////////////////////
// Timing //////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////
void Check_Sleepers(){
    for(int i=0; i<task_count; i++){
        if(Tasks[i].state == SLEEPING && time_ms >= Tasks[i].wake_time){ 
            Tasks[i].state = READY; 
        }
    }
}

void Tick_Round_Robin(){
    static uint32_t slice_ticks = 0;
    slice_ticks++;
    if(slice_ticks >= TIME_SLICE_MS || current_task->state != READY){ slice_ticks = 0; PENDSV; }
}

void Tick_Fixed_Priority_Preemptive(){
    bool other_ready = false; 
    task_run_next_override = -1; 
    for(int i=0; i<task_count; i++){
        #ifdef WATCHDOG_ENABLED
            if(Tasks[i].watch_dog_kick == 1){ 
                Tasks[i].cooldown--; 
                if(Tasks[i].cooldown < 1){ Tasks[i].watch_dog_kick = 0; } 
            }
        #endif
        if(i != current_index && Tasks[i].state == READY) other_ready = true;
        if(i == current_index){
            Tasks[i].ticks_since_run = 0;
        }else if(Tasks[i].state == READY){
            Tasks[i].ticks_since_run++;
        }
        
        #ifdef WATCHDOG_ENABLED
            if(Tasks[i].state == READY && Tasks[i].ticks_since_run >= WATCHDOG_LAZY_TIME && Tasks[i].watch_dog_kick != 1){ 
                if(task_run_next_override == -1){
                    task_run_next_override = i; 
                }
                Tasks[i].ticks_since_run = 0; 
                //break; 
            }
        #endif
    }
    #ifdef WATCHDOG_ENABLED
        if(previous_index == current_index && other_ready){
            if(watchdog_counter > WATCHDOG_HOG_TIME){
                current_task->watch_dog_kick = 1;  
                current_task->cooldown = task_count*2; 
            }
            watchdog_counter++; 
        }else{
            watchdog_counter = 0; 
        }
    #endif
    previous_index = current_index; 
    PENDSV; 
}

void mySysTick(void){
    if(!started_scheduler || current_task == nullptr) return;
    #if defined(__IMXRT1062__)
        systick_millis_count++; 
    #endif 
    current_task->cpu_cycles++; time_ms++; 
    real_time_clock();
    Manage_Semaphores(); 
    Manage_EventGroups(); 
    Check_Sleepers(); 

    #if defined(FIXED_PRIORITY_PREEMPTIVE)
        Tick_Fixed_Priority_Preemptive(); 
    #elif defined(ROUND_ROBIN)
        Tick_Round_Robin(); 
    #elif defined(COOPERATIVE)
        //tasks only switch on os_yield(), os_delay(), block, or exit
    #endif
}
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
int os_create_mutex(){
    DISABLE_IRQ;
    for(int i=0; i < MAX_MUTEXES; i++){
        if(!MutexPool[i].allocated){
            MutexPool[i].allocated = true; 
            for(int j=0; j < MAX_WAITING_TASKS; j++) MutexPool[i].waiting_tasks[j] = 255; 
            ENABLE_IRQ; 
            return i; 
        }
    }
    ENABLE_IRQ;
    return -1; 
}

void os_lock_mutex(int mutex_num){
    if(mutex_num < 0 || mutex_num >= MAX_MUTEXES) return;
    DISABLE_IRQ;
    Mutex *m = &MutexPool[mutex_num];
    if(!m->allocated){ ENABLE_IRQ; return; }
    if(m->locked){
        if(m->owner != current_task->task_id){
            if(current_task->state != BLOCKED){
                current_task->state = BLOCKED; 
                if(m->waiting_count < MAX_WAITING_TASKS){
                    m->waiting_tasks[m->waiting_count++] = current_task->task_id; 
                }
            }
            ENABLE_IRQ; 
            PENDSV; return;
        }
    }else{
        m->owner = current_task->task_id; 
        m->locked = true; 
    }
    ENABLE_IRQ;
}

void os_unlock_mutex(int mutex_num){
    if(mutex_num < 0 || mutex_num >= MAX_MUTEXES) return;
    DISABLE_IRQ;
    Mutex *m = &MutexPool[mutex_num];

    if(!m->allocated){ ENABLE_IRQ; return; }
    if(m->owner == current_task->task_id){
        if(m->waiting_count > 0){ 
            int next_task = m->waiting_tasks[0]; 
            for(uint32_t i = 0; i < m->waiting_count - 1; i++) m->waiting_tasks[i] = m->waiting_tasks[i + 1];
            m->waiting_tasks[m->waiting_count - 1] = 255;
            m->waiting_count--; 
            tcb_t* task = find_task_by_pid(next_task); 
            if(task == nullptr || task->state == TERMINATED){ ENABLE_IRQ;  return; }
            task->state = READY; 
            m->owner = next_task; 
            ENABLE_IRQ; 
            #if !defined(COOPERATIVE)
                PENDSV; 
            #endif
            return;
        }else{ 
            m->locked = false; 
            m->owner = -1;       
            m->waiting_count = 0;
        }
    }
    ENABLE_IRQ; 
}

void os_free_mutex(int mutex_num){
    if (mutex_num < 0 || mutex_num >= MAX_MUTEXES) return; 
    DISABLE_IRQ;
    MutexPool[mutex_num].allocated = false;
    MutexPool[mutex_num].locked = false;
    MutexPool[mutex_num].owner = -1;
    MutexPool[mutex_num].waiting_count = 0;
    ENABLE_IRQ;
}

void os_release_mutex(uint32_t pid){ 
    DISABLE_IRQ; 
    for(int i = 0; i < MAX_MUTEXES; i++){
        if(!MutexPool[i].allocated) continue;
        for(uint32_t j = 0; j < MutexPool[i].waiting_count; j++){
            if(MutexPool[i].waiting_tasks[j] == pid){
                for(uint32_t k = j; k < MutexPool[i].waiting_count - 1; k++){
                    MutexPool[i].waiting_tasks[k] = MutexPool[i].waiting_tasks[k + 1];
                }
                MutexPool[i].waiting_tasks[MutexPool[i].waiting_count - 1] = 255;
                MutexPool[i].waiting_count--;
                break;
            }
        }
    }

    for(int i = 0; i < MAX_MUTEXES; i++){
        if(MutexPool[i].allocated && MutexPool[i].owner == pid){
            Mutex *m = &MutexPool[i];
            re_check: 
            if(m->waiting_count > 0){
                int next_pid = m->waiting_tasks[0];
                for(uint32_t k = 0; k < m->waiting_count - 1; k++){
                    m->waiting_tasks[k] = m->waiting_tasks[k + 1];
                }
                m->waiting_tasks[m->waiting_count - 1] = 255;
                m->waiting_count--;

                tcb_t* next_task = find_task_by_pid(next_pid);
                if(next_task != nullptr && next_task->state != TERMINATED){
                    next_task->state = READY; //Wake next waiter
                    m->owner = next_pid;      //Make it the new owner
                    m->locked = true;
                } else {
                    m->locked = false;
                    m->owner = -1;
                    goto re_check; 
                }
            } else {
                m->locked = false;
                m->owner = -1;
            }
        }
    }
    ENABLE_IRQ;
}
////////////////////////////////////////////////////////////////////////////////////////
// MUTEX ///////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////


////////////////////////////////////////////////////////////////////////////////////////
// SEMAPHORES //////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////
uint32_t Create_Semaphore(SemaphoreTypes type){
    DISABLE_IRQ; 
    int index = -1;
    for(int i=0; i<MAX_SEMAPHORES; i++){
        if(!Semaphores[i].allocated){ index = i; break; }
    }
    if(index == -1){ ENABLE_IRQ; return 0; }

    uint32_t ID = SemaphoreCounterID++; 
    Semaphores[index].allocated = true; 
    Semaphores[index].type = type; 
    Semaphores[index].owner = current_task->task_id; 
    Semaphores[index].waiter_count = 0;
    for(int i=0; i<MAX_WAITERS_SEMAPHORE; i++){
        Semaphores[index].waiting_tasks[i] = 0;
        Semaphores[index].waiter_timeout[i] = 0;
        Semaphores[index].waiter_elapsed[i] = 0;
    }
    Semaphores[index].id = ID; 
    Semaphores[index].BOOL_SEMAPORE = false;
    Semaphores[index].counter_target = 1; 
    Semaphores[index].counter = 0; 
    Semaphores[index].is_waiting = false;
    
    ENABLE_IRQ; 
    return ID; 
}

bool Take_Semaphore(uint32_t ID, uint32_t delay_time){
    DISABLE_IRQ; 
    Semaphore_t* semaphore = GetSemaphore(ID); 
    if(semaphore == nullptr){ ENABLE_IRQ; return false; }

    if(semaphore->type == BOOLEAN && semaphore->BOOL_SEMAPORE){
        semaphore->BOOL_SEMAPORE = false;
        ENABLE_IRQ; return true;  
    }

    if(semaphore->type == COUNTER && semaphore->counter >= semaphore->counter_target){
        semaphore->counter = 0; 
        ENABLE_IRQ; return true;
    }

    if(delay_time == 0 || semaphore->waiter_count >= MAX_WAITERS_SEMAPHORE){
        ENABLE_IRQ; return false;
    }

    uint16_t slot = semaphore->waiter_count++;
    semaphore->waiting_tasks[slot]  = current_task->task_id; 
    semaphore->waiter_timeout[slot] = delay_time; 
    semaphore->waiter_elapsed[slot] = 0;
    semaphore->is_waiting = true;
    current_task->state = BLOCKED;

    ENABLE_IRQ;
    os_yield();

    uint32_t post_irq = irq_save();
    semaphore = GetSemaphore(ID);
    bool success = false;
    if(semaphore != nullptr){
        if(semaphore->type == BOOLEAN && semaphore->BOOL_SEMAPORE){
            semaphore->BOOL_SEMAPORE = false; 
            success = true;
        } else if(semaphore->type == COUNTER && semaphore->counter >= semaphore->counter_target){
            semaphore->counter = 0; 
            success = true;
        }
    }
    irq_restore(post_irq);
    return success;
}

void Give_Semaphore(uint32_t ID){
    DISABLE_IRQ; 
    Semaphore_t* semaphore = GetSemaphore(ID); 
    if(semaphore != nullptr){
        bool wake = false; 

        if(semaphore->type == BOOLEAN){
            semaphore->BOOL_SEMAPORE = true; wake = true; 
        }else{
            semaphore->counter++; 
            if(semaphore->counter >= semaphore->counter_target){
                wake = true; 
            }
        }

        if(wake && semaphore->is_waiting){
            semaphore->is_waiting = false; 
            for(int i=0; i<semaphore->waiter_count; i++){
                if(semaphore->waiting_tasks[i] == 0) continue; 
                tcb_t* task = find_task_by_pid(semaphore->waiting_tasks[i]); 
                if(task != nullptr) task->state = READY; 
            }
            semaphore->waiter_count = 0; 
        }
    }
    ENABLE_IRQ;
}

void Manage_Semaphores(){ 
    for(int i=0; i<MAX_SEMAPHORES; i++){
        if(!Semaphores[i].allocated || !Semaphores[i].is_waiting) continue;

        int w = 0;
        while(w < Semaphores[i].waiter_count){
            Semaphores[i].waiter_elapsed[w]++;
            if(Semaphores[i].waiter_timeout[w] != UINT32_MAX &&
               Semaphores[i].waiter_elapsed[w] >= Semaphores[i].waiter_timeout[w]){
                uint32_t pid = Semaphores[i].waiting_tasks[w];
                if(pid != 0){
                    tcb_t* task = find_task_by_pid(pid);
                    if(task != nullptr) task->state = READY;
                }
                for(int k = w; k < Semaphores[i].waiter_count - 1; k++){
                    Semaphores[i].waiting_tasks[k] = Semaphores[i].waiting_tasks[k + 1];
                    Semaphores[i].waiter_timeout[k] = Semaphores[i].waiter_timeout[k + 1];
                    Semaphores[i].waiter_elapsed[k] = Semaphores[i].waiter_elapsed[k + 1];
                }
                Semaphores[i].waiter_count--;
            } else {
                w++;
            }
        }
        if(Semaphores[i].waiter_count == 0){
            Semaphores[i].is_waiting = false;
        }
    }
}

Semaphore_t* GetSemaphore(uint32_t ID){
    if(ID > 0){
        for(int i=0; i<MAX_SEMAPHORES; i++){
            if(Semaphores[i].allocated && Semaphores[i].id == ID){
                return &Semaphores[i]; 
            }
        }
    }
    return nullptr; 
}

void Release_Semaphore(uint32_t ID){
    DISABLE_IRQ; 
    Semaphore_t* semaphore = GetSemaphore(ID); 
    if(semaphore != nullptr){
        if(semaphore->is_waiting){
            for(int i=0; i<semaphore->waiter_count; i++){
                if(semaphore->waiting_tasks[i] == 0) continue; 
                tcb_t* task = find_task_by_pid(semaphore->waiting_tasks[i]); 
                if(task != nullptr) task->state = READY; 
            }
            semaphore->waiter_count = 0; 
        }
        semaphore->allocated = false; 
        semaphore->is_waiting = false;
        semaphore->id = 0; 
    }
    ENABLE_IRQ;
}
////////////////////////////////////////////////////////////////////////////////////////
// SEMAPHORES //////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////


////////////////////////////////////////////////////////////////////////////////////////
// EVENT GROUPS ////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////
uint32_t Create_EventGroup(){
    DISABLE_IRQ; 
    int index = -1; 
    for(int i=0; i<MAX_EVENT_GROUPS; i++){
        if(!EventGroups[i].allocated){ index = i; break; }
    }
    if(index == -1){ ENABLE_IRQ; return 0; }
    
    uint32_t ID = EventGroupCounterID++; 
    EventGroups[index].id = ID; 
    EventGroups[index].allocated = true; 
    EventGroups[index].owner = current_task->task_id; 
    EventGroups[index].waiter_count = 0;
    for(int i=0; i<MAX_WAITERS_EVENT_GROUPS; i++){
        EventGroups[index].waiting_tasks[i] = 0;
        EventGroups[index].waiter_reference[i] = 0;
        EventGroups[index].waiter_wait_on_all[i] = false;
        EventGroups[index].waiter_timeout[i] = 0;
        EventGroups[index].waiter_elapsed[i] = 0;
    }
    EventGroups[index].bit_group = 0;
    EventGroups[index].waiting = false;
    ENABLE_IRQ; 
    return ID; 
}

void SetBits_EventGroup(uint32_t id, uint32_t set_bit){
    DISABLE_IRQ; 
    EventGroup_t* group = GetEventGroup(id); 
    if(group != nullptr){
        group->bit_group |= set_bit;
        if(group->waiting){
            int w = 0;
            while(w < group->waiter_count){
                uint32_t ref = group->waiter_reference[w];
                uint32_t matched = group->bit_group & ref;
                bool met = group->waiter_wait_on_all[w] ? (matched == ref) : (matched != 0);

                if(met){
                    uint32_t pid = group->waiting_tasks[w];
                    if(pid != 0){
                        tcb_t* task = find_task_by_pid(pid);
                        if(task != nullptr) task->state = READY;
                    }
                    for(int k = w; k < group->waiter_count - 1; k++){
                        group->waiting_tasks[k] = group->waiting_tasks[k + 1];
                        group->waiter_reference[k] = group->waiter_reference[k + 1];
                        group->waiter_wait_on_all[k] = group->waiter_wait_on_all[k + 1];
                        group->waiter_timeout[k] = group->waiter_timeout[k + 1];
                        group->waiter_elapsed[k] = group->waiter_elapsed[k + 1];
                    }
                    group->waiter_count--;
                } else {
                    w++;
                }
            }
            if(group->waiter_count == 0){
                group->waiting = false;
            }
        }
    } 
    ENABLE_IRQ; 
}

uint32_t WaitBits_EventGroup(uint32_t id, uint32_t reference, bool clear, bool wait_on_all, uint32_t wait_time){
    DISABLE_IRQ;
    EventGroup_t* group = GetEventGroup(id); 
    if(group == nullptr || reference == 0){ ENABLE_IRQ; return 0; }

    uint32_t matched = group->bit_group & reference;
    bool condition_met = wait_on_all ? (matched == reference) : (matched != 0);

    if(condition_met){
        if(clear){ group->bit_group &= ~reference; }
        ENABLE_IRQ; return matched; 
    }

    if(wait_time == 0 || group->waiter_count >= MAX_WAITERS_EVENT_GROUPS){
        ENABLE_IRQ; return 0;
    }

    uint16_t slot = group->waiter_count++;
    group->waiting_tasks[slot] = current_task->task_id; 
    group->waiter_reference[slot] = reference;
    group->waiter_wait_on_all[slot] = wait_on_all;
    group->waiter_timeout[slot] = wait_time;
    group->waiter_elapsed[slot] = 0;
    group->waiting = true;
    current_task->state = BLOCKED; 

    ENABLE_IRQ; 
    os_yield(); 

    uint32_t post_irq = irq_save();
    group = GetEventGroup(id); 
    if(group == nullptr){ irq_restore(post_irq); return 0; }

    matched = group->bit_group & reference;
    condition_met = wait_on_all ? (matched == reference) : (matched != 0);

    if(condition_met){
        if(clear){ group->bit_group &= ~reference; }
        irq_restore(post_irq);
        return matched;
    }

    irq_restore(post_irq);
    return 0; 
}

void Manage_EventGroups(){ 
    for(int i=0; i<MAX_EVENT_GROUPS; i++){
        if(!EventGroups[i].allocated || !EventGroups[i].waiting) continue;

        int w = 0;
        while(w < EventGroups[i].waiter_count){
            EventGroups[i].waiter_elapsed[w]++;
            if(EventGroups[i].waiter_timeout[w] != UINT32_MAX &&
               EventGroups[i].waiter_elapsed[w] >= EventGroups[i].waiter_timeout[w]){
                uint32_t pid = EventGroups[i].waiting_tasks[w];
                if(pid != 0){
                    tcb_t* task = find_task_by_pid(pid);
                    if(task != nullptr) task->state = READY;
                }
                for(int k = w; k < EventGroups[i].waiter_count - 1; k++){
                    EventGroups[i].waiting_tasks[k] = EventGroups[i].waiting_tasks[k + 1];
                    EventGroups[i].waiter_reference[k] = EventGroups[i].waiter_reference[k + 1];
                    EventGroups[i].waiter_wait_on_all[k] = EventGroups[i].waiter_wait_on_all[k + 1];
                    EventGroups[i].waiter_timeout[k] = EventGroups[i].waiter_timeout[k + 1];
                    EventGroups[i].waiter_elapsed[k] = EventGroups[i].waiter_elapsed[k + 1];
                }
                EventGroups[i].waiter_count--;
            } else {
                w++;
            }
        }
        if(EventGroups[i].waiter_count == 0){
            EventGroups[i].waiting = false;
        }
    }
}

EventGroup_t* GetEventGroup(uint32_t id){ 
    if(id < 1){ return nullptr; }
    for(int i=0; i<MAX_EVENT_GROUPS; i++){
        if(EventGroups[i].allocated && EventGroups[i].id == id){
            return &EventGroups[i]; break; 
        }
    }
    return nullptr; 
}

void Release_EventGroup(uint32_t id){
    DISABLE_IRQ; 
    EventGroup_t* group = GetEventGroup(id); 
    if(group != nullptr){ 
        if(group->waiting){
            for(int i=0; i<group->waiter_count; i++){
                if(group->waiting_tasks[i] == 0) continue; 
                tcb_t* task = find_task_by_pid(group->waiting_tasks[i]); 
                if(task != nullptr) task->state = READY; 
            }
            group->waiter_count = 0; 
        }
        group->id = 0; 
        group->bit_group = 0;
        group->waiting = false;
        group->allocated = false;
    }
    ENABLE_IRQ; 
}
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
void os_start_scheduler(void){
    Mutex_UART = os_create_mutex(); 
    os_SEND_EVENT("Starting ASR RTOS scheduler...", 999); 
    current_index = 0; current_task = &Tasks[0]; 
    setup_exception_vector(); 
    __asm volatile ("svc 11"); 
}

void os_release_file_handles(uint32_t pid){
    for(int i=0; i<32; i++){
        if(fs_handles[i].allocated && fs_handles[i].owner == pid){
            fs_handles[i].file.close(); 
            fs_handles[i].allocated = 0; 
            fs_handles[i].owner = -1; 
        }
    }
}

void task_reaper(){
    if(kill_queue_counter > 0){
        DISABLE_IRQ; 
        for(int i = task_count - 1; i > 0; i--){ 
            if(Tasks[i].state != TERMINATED) continue;
            char evt[256]; 
            snprintf(evt, sizeof(evt), "Task '%s' - ID: 0x%lx (%ld) - killed!", Tasks[i].name , Tasks[i].task_id, Tasks[i].task_id); 
            if(Tasks[i].stack != nullptr){ free(Tasks[i].stack); Tasks[i].stack = nullptr; }
            if(Tasks[i].dynamic){ free_slot_dynamic(Tasks[i].task_id); }
            os_release_mutex(Tasks[i].task_id); 
            os_release_file_handles(Tasks[i].task_id); 
            os_free_task_heap(Tasks[i].task_id); 
            erase_prog(i);
            task_count--;
            os_SEND_EVENT(evt, 999); 
            if(current_index > i){ current_index--; }else if(current_index == i){ current_index = 0; }
            if(previous_index > i){ previous_index--; }else if(previous_index == i){ previous_index = 0; }
            if(task_run_next_override > i){ task_run_next_override--; }else if(task_run_next_override == i){ task_run_next_override = -1; }
            current_task = &Tasks[current_index];      
        }
        kill_queue_counter = 0; 
        ENABLE_IRQ;
    }
}

extern "C" void scheduler_select_next(void){
    task_reaper(); 
        #ifdef FIXED_PRIORITY_PREEMPTIVE
            tcb_t* selected = nullptr; int selected_index = 0;

            if(task_run_next_override != -1 && Tasks[task_run_next_override].state == READY){
                current_task = &Tasks[task_run_next_override];
                current_index = task_run_next_override;
                task_run_next_override = -1;
                return;
            }
            task_run_next_override = -1;

            for(int i = 0; i < task_count; i++){
                int idx = (current_index + 1 + i) % task_count;
                if(Tasks[idx].watch_dog_kick == 1) continue;
                if(Tasks[idx].state != READY) continue;
                if (selected == nullptr || Tasks[idx].priority < selected->priority){
                    selected = &Tasks[idx]; selected_index = idx;
                }
            }

            if(selected == nullptr){
                for(int i = 0; i < task_count; i++){
                    int idx = (current_index + 1 + i) % task_count;
                    if(Tasks[idx].state != READY) continue; 
                    if(selected == nullptr || Tasks[idx].priority < selected->priority){
                        selected = &Tasks[idx]; selected_index = idx;
                    }
                }
            }

            current_task = ((selected != nullptr) ? selected : &Tasks[0]); 
            current_index = ((selected != nullptr) ? selected_index : 0); 
        #else
            if(task_count == 0) return;
            for(int i=0; i<task_count; i++){
                int idx = (current_index + 1 + i) % task_count;
                if(idx == 0) continue;
                if(Tasks[idx].state == READY){
                    current_index = idx; current_task = &Tasks[idx];
                    return;
                }
            } 
            current_index = 0;
            current_task = &Tasks[0];
        #endif
}
////////////////////////////////////////////////////////////////////////////////////////
// Scheduler ///////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////


////////////////////////////////////////////////////////////////////////////////////////
// Generate and Kill Process ///////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////
__attribute__((noreturn)) void task_exit(void){
    os_SEND_EVENT("exit status: 0", 999); 
    os_kill_task(current_task->task_id); 
    while(1){ PENDSV; } 
}

tcb_t* find_task_by_pid(uint32_t pid){ 
    tcb_t* task; 
    for(int i=0; i<task_count; i++){
        task = &Tasks[i]; 
        if(task->task_id == pid) return task; 
    }
    printf(KERNEL_CONSOLE_PORT, "Task ID not found! pid: %d \r\n", pid);
    return nullptr; 
}

void os_create_task(void (*entry)(void), const char *name, int stack_size, int prio){
    DISABLE_IRQ;
    if(prio < MIN_PRIORITY || MAX_PRIORITY < prio){ printf(KERNEL_CONSOLE_PORT, "Task failed to init - Invalid Priority! \r\n"); ENABLE_IRQ; return; }
    if(stack_size < MIN_STACK_SIZE || MAX_STACK_SIZE < stack_size){ printf(KERNEL_CONSOLE_PORT, "Task failed to init - Invalid Stack Size! \r\n"); ENABLE_IRQ; return; }
    if(task_count + 1 > MAX_TASKS){ printf(KERNEL_CONSOLE_PORT, "Maximum number of tasks reached!\r\n  Tasks running: %d\r\n", MAX_TASKS); ENABLE_IRQ; return; }    
    char output[128]; 
    snprintf(output, sizeof(output), "init task: %s", name); 
    os_SEND_EVENT(output, 999); 
    tcb_t t;
    t.entry = entry;
    t.name  = name;
    t.task_id = task_id_counter; 
    t.stack_size = stack_size; 
    t.stack = (uint32_t*)malloc(4 * stack_size);
    if(t.stack == nullptr){ printf(KERNEL_CONSOLE_PORT, "Task failed to init - Stack returned null! \r\n", MAX_TASKS); ENABLE_IRQ; return; }
    for(int i = 0; i < stack_size; i++) t.stack[i] = STACK_FILL_PATTERN;
    t.sp = setup_stack((uint32_t)entry, (uint32_t)task_exit, &t.stack[stack_size]); 
    t.priority = (prio > 0 ? prio : DEFAULT_TASK_PRIORITY); 
    Tasks[task_count] = t; 
    task_count++;
    task_id_counter++; 
    ENABLE_IRQ; 
}

void os_task_set_priority(int new_priority){
    DISABLE_IRQ; 
    current_task->priority = new_priority; 
    ENABLE_IRQ; 
    PENDSV; 
}

void erase_prog(int index){
    if(index < 0 || index >= task_count) return;
    for(int i=index; i < task_count-1; i++) Tasks[i] = Tasks[i + 1];
}

void os_kill_task(int ProcessID){
    if (ProcessID <= 0 || ProcessID >= task_id_counter) return;
    tcb_t* task = find_task_by_pid(ProcessID); 
    if(task == nullptr || task->state == TERMINATED){ return; }
    DISABLE_IRQ;
    task->state = TERMINATED; 
    kill_queue_counter++; 
    ENABLE_IRQ; 
    #if !defined(COOPERATIVE)
        PENDSV;
    #else
        if(ProcessID == current_task->task_id) PENDSV;
    #endif
}

void os_yield(){ 
    PENDSV; 
} 
////////////////////////////////////////////////////////////////////////////////////////
// Generate and Kill Process ///////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////


