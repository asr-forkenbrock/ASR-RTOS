/* 
OS_Functions.cpp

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

#include "OS_Functions.h"


void os_create_dynamic_task(const char* filename, int stack_size, int priority){
    #ifndef EXECUTE_BINARY_ENABLE
    printf(KERNEL_CONSOLE_PORT, "Binary Execution not enabled!\r\n"); return; 
    #endif
    os_create_task(LauncherTask, filename, stack_size, priority); return; 
}


TIME os_get_time(){ return sys_time; }

void os_load_time_struct(TIME* user_time_ptr){
      if(user_time_ptr != NULL){ *user_time_ptr = os_get_time(); }
} 

void os_load_hardware_struct(HARDWARE* user_hdwr_ptr){
    if(user_hdwr_ptr != NULL){ 
        *user_hdwr_ptr = hardware_info; 
    }
} 

void real_time_clock(){
    static long long clock_tmp_ticker = 0;
    clock_tmp_ticker++; 
    if(clock_tmp_ticker >= 1){ clock_tmp_ticker = 0; sys_time.msecond++; }
    if(sys_time.msecond >= 1000){ sys_time.msecond = 0; sys_time.second++; }
    if(sys_time.second >= 60){ sys_time.second = 0; sys_time.minute++; }
    if(sys_time.minute >= 60){ sys_time.minute = 0; sys_time.hour++; }
    if(sys_time.hour >= 24){ sys_time.hour = 0; }
}

void os_delay(long long ms){
    DISABLE_IRQ; 
    current_task->state = SLEEPING;
    current_task->wake_time = time_ms + ms;
    ENABLE_IRQ; 
    PENDSV; 
}

int os_get_task_id(){
    return Tasks[current_index].task_id; 
}

int os_get_task_id(const tcb_t& task){
    return task.task_id; 
}

long long os_get_sys_tick(){ return time_ms; }

void os_SEND_EVENT(const char* str, int id){

    #ifdef LOGGER_ENABLED
    int dest_index = INT_MAX; 


    for(int i=0; i<task_count; i++){
        if(Tasks[i].task_id == id){
            dest_index = i; 
            break; 
        }
    }

    const char* name = ((dest_index < task_count) ? Tasks[dest_index].name : "sys");  
    uart_printf_port(KERNEL_CONSOLE_PORT ,"%02d:%02d:%02d.%03d :  %s : %s\r\n", sys_time.hour, sys_time.minute, sys_time.second, sys_time.msecond, name, str); 
    #endif
}

void DEBUG_BREAKPOINT(uint32_t *stack){  
    ;; //used by debug probes
}

void os_change_task_priority(int new_priority){
    DISABLE_IRQ; 
    int old_priority = current_task->priority; 
    current_task->priority = new_priority; 
    char output[128]; 
    snprintf(output, sizeof(output), "New Priority Set: %d - Old Prio: %d", new_priority, old_priority); 
    os_SEND_EVENT(output, current_task->task_id); 
    ENABLE_IRQ; 
}


int os_get_task_state(int pid){ 
    tcb_t* task = find_task_by_pid(pid);
    return task != nullptr ? task->state : EMPTY; 
}

void os_suspend_task(int pid){ 
    DISABLE_IRQ; 
    tcb_t* task = find_task_by_pid(pid);
    if(task != nullptr && task->state != TERMINATED){ 
        task->state = SUSPENDED; 
    } 
    ENABLE_IRQ; 
}

void os_ready_task(int pid){ 
    DISABLE_IRQ; 
    tcb_t* task = find_task_by_pid(pid);
    if(task != nullptr && task->state != TERMINATED){ 
        task->state = READY; 
    } 
    ENABLE_IRQ; 
}

int os_get_task_priority(int pid){
    tcb_t* task = find_task_by_pid(pid);
    return task != nullptr ? task->priority : -1;
}


void* os_malloc(long mall_size){
    void* ptr = (void*)malloc(mall_size); 
    DISABLE_IRQ; 
    #ifdef DEBUG_HEAP_CALLS
        char evt[256]; 
        sprintf(evt, "New allocation: %d at 0x%08x", mall_size, ptr); 
        os_SEND_EVENT(evt, 999); 
    #endif
    int index = -1; 
    if(ptr != nullptr){
        for(int i=0; i<MAX_TASK_ALLOCATIONS; i++){
            if(!current_task->heap_tracker[i].allocated){
                index = i; 
                break; 
            }
        }

        if(index != -1){
            current_task->heap_tracker[index].allocated = 1; 
            current_task->heap_tracker[index].pointer = (void*)ptr; 
            current_task->heap_tracker[index].size = mall_size; 
            current_task->tasks_allocations++; 
        }


    }
    ENABLE_IRQ; 
    return (void*)ptr; 
}

void os_free(void* ptr_to_free){ 
    DISABLE_IRQ; 
    if(ptr_to_free != nullptr){ 

        bool heap_trace_found = false; 

        for(int i=0; i<MAX_TASK_ALLOCATIONS; i++){
            if(current_task->heap_tracker[i].allocated && current_task->heap_tracker[i].pointer == ptr_to_free){
                current_task->heap_tracker[i].allocated = 0; 
                current_task->heap_tracker[i].pointer = nullptr; 
                current_task->heap_tracker[i].size = 0; 
                current_task->tasks_allocations--; 
                heap_trace_found = true; 
                break; 
            }
        }

        if(!heap_trace_found){
            os_SEND_EVENT("Memory does not belong to task! - Memory not freed!", 999); 
            ENABLE_IRQ; 
            return; 
        }

        #ifdef DEBUG_HEAP_CALLS
            char evt[256]; 
            sprintf(evt, "Freed memory at 0x%08x", ptr_to_free); 
            os_SEND_EVENT(evt, 999); 
        #endif

        free(ptr_to_free); ptr_to_free = nullptr; 
        ENABLE_IRQ; 
    } 
}

void os_free_task_heap(int pid){
    tcb_t* task = find_task_by_pid(pid); 
    if(task == nullptr) return;

    for(int i=0; i<MAX_TASK_ALLOCATIONS; i++){
        if(task->heap_tracker[i].allocated){
            free(task->heap_tracker[i].pointer); 
            task->heap_tracker[i].pointer = nullptr; 
            task->heap_tracker[i].allocated = false;
            task->tasks_allocations--; 
        }
    }
}

bool os_scheduler_started(){
    return started_scheduler != 0; 
}

void init_fs(){
    if(!SD.begin(CHIP_SELECT_PIN)){ os_SEND_EVENT("SD card initialization failed!",999); }else{ os_SEND_EVENT("SD card initialized",999); } 
}

void fs_create_directory(const char* path){
    SD.mkdir(path); 
}

void fs_create_file(const char* path){
    File file; file = SD.open(path, FILE_WRITE); 
    file.close(); 
}

int fs_get_valid_index(uint32_t ID){
    if(ID < 0 || ID >= file_handler_counter){
        return -1;
    }
    for(int i=0; i<32; i++){
        if(fs_handles[i].allocated && fs_handles[i].handle == ID){
            if(fs_handles[i].file){
                return i;
            }
        }
    }
    return -1;
}

int fs_open_file(const char* path, uint8_t mode){
    File file = SD.open(path, mode); 
    if(!file){
        os_SEND_EVENT("File not found!", 999); 
        Serial.println(path); 
        return -1; 
    }

    int slot = -1;
    for(int i=0; i<32; i++){
        if(fs_handles[i].allocated == 0){
            slot = i;
            break; 
        }
    }

    if(slot == -1){
        file.close();
        os_SEND_EVENT("No free file handles available!", 999);
        return -1;
    }

    fs_handles[slot] = {file, current_task->task_id, file_handler_counter, 1}; 
    int pos = file_handler_counter; 
    char evt[128]; 
    sprintf(evt, "New File Handle: 0x%x", pos); 
    os_SEND_EVENT(evt, 999); 
    file_handler_counter++; 
    return pos; 
}

int fs_read_file(int ID){
    int index = fs_get_valid_index(ID);
    if(index == -1) return -1; 
    return fs_handles[index].file.read();
}

void fs_read_buf_file(int ID, char* buf, int size){
    int index = fs_get_valid_index(ID);
    if(index == -1) return;
    fs_handles[index].file.readBytes(buf, size); 
}

void fs_write_file(const char *buffer, int size, int ID){
    int index = fs_get_valid_index(ID);
    if(index == -1) return;
    fs_handles[index].file.write(buffer, size); 
}

void fs_close_file(int ID){ 
    int index = fs_get_valid_index(ID);
    if(index == -1) return;
    fs_handles[index].file.close(); 
    fs_handles[index].allocated = 0; 
    char evt[128]; 
    sprintf(evt, "Closing File Handle: 0x%x", ID); 
    os_SEND_EVENT(evt, 999); 
}

void fs_remove_directory(const char* path){
    SD.remove(path); 
}

void fs_remove_file(const char* path){
    SD.remove(path); 
}

int fs_available(int ID){
    int index = fs_get_valid_index(ID);
    if(index == -1) return -1; 
    return fs_handles[index].file.available(); 
}

int fs_is_directory(int ID){
    int index = fs_get_valid_index(ID);
    if(index == -1) return -1; 
    return fs_handles[index].file.isDirectory(); 
}

int fs_file_size(int ID){
    int index = fs_get_valid_index(ID);
    if(index == -1) return -1; 
    return fs_handles[index].file.size(); 
}

int fs_open_next_file(int ID){
    int index = fs_get_valid_index(ID);
    if(index == -1) return -1; 
    File file = fs_handles[index].file.openNextFile(); 
    if(!file) return -1; 
    int pos = file_handler_counter; 
    for(int i=0; i<32; i++){
        if(fs_handles[i].allocated == 0){
            fs_handles[i] = {file, current_task->task_id, file_handler_counter, 1}; 
            break; 
        }
    }
    file_handler_counter++; 
    return pos; 
}

const char* fs_file_name(int ID){
    int index = fs_get_valid_index(ID);
    if(index == -1) return ""; 
    return fs_handles[index].file.name(); 
} 

void fs_rewind_directory(int ID){
    int index = fs_get_valid_index(ID);
    if(index == -1) return; 
    fs_handles[index].file.rewindDirectory(); 
}

void fs_file_seek(int ID, int pos){
    int index = fs_get_valid_index(ID);
    if(index == -1) return; 
    fs_handles[index].file.seek(pos); 
}









