/* 
alloc.cpp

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

#include "alloc.h"

bool page_table[max_pages_def] = {0}; 
int max_pages_calc = ((end_heap_address - start_heap_address) / page_size); 
int max_pages = (max_pages_calc > max_pages_def) ? max_pages_def : max_pages_calc; 
allocation_tracking_t allocation_table[max_allocations];



int get_allocation_table_index(void* ptr){
  for(int i=0; i<max_allocations; i++){
    if(allocation_table[i].allocated && allocation_table[i].address == (uintptr_t)ptr){ return i; }
  }
  return -1; 
}

int get_first_page(uintptr_t address){ 
  if(address < start_heap_address || address > end_heap_address) return -1; 
  return (address - start_heap_address) / page_size;
}

bool check_canary(void* ptr){
  if(reinterpret_cast<uintptr_t>(ptr) <= 8) return false;
  uint32_t* intptr = reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(ptr) - 8);
  if(intptr[0] == 0xBEEFC0DE) return true; 
  return false; 
}

void heap_audit(void){
    for(int i=0; i<max_allocations; i++){
        if(allocation_table[i].allocated){
            if(!check_canary((void*)allocation_table[i].address)){
                Serial.println("HEAP AUDIT FAILED: Corrupted canary found!");
            }
        }
    }
}

HeapStats_t get_heap_stats(); 

void* my_malloc(size_t size){
  DISABLE_IRQ;
  if(size == 0){ ENABLE_IRQ; return nullptr; }

  HeapStats_t s = get_heap_stats();
  if(((s.used_bytes * 100) / s.total_bytes) >= 95){ ENABLE_IRQ; return nullptr; } 

  uint32_t canary = 0xBEEFC0DE; 
  size+=8; 

  int pages_needed = (size + page_size - 1) / page_size;
  int index_page_table = -1; 
  int pages_together = 0;
  int start_of_group = 0;

  for(int i=0; i<max_pages; i++){
    if(!page_table[i]){
      if(pages_together == 0){ start_of_group = i; }
      pages_together++; 
      if(pages_together == pages_needed){
        index_page_table = start_of_group; 
        break; 
      }
    }else{
      pages_together = 0; 
    }
  }

  if(index_page_table == -1){ 
    ENABLE_IRQ; Serial.println("Out of Memory!"); return nullptr; 
  }

  uintptr_t alloc_ptr = ((index_page_table * page_size) + start_heap_address); 

  int* ptr = (int*)alloc_ptr; 
  ptr[0] = canary; 

  int tracker_slot = -1;
  for(int i=0; i<max_allocations; i++){
    if(!allocation_table[i].allocated){
      tracker_slot = i;
      break;
    }
  }

  if(tracker_slot == -1){ 
    ENABLE_IRQ; 
    Serial.println("Out of tracking slots!"); 
    return nullptr; 
  }

  for(int i=0; i<pages_needed; i++){
    page_table[i + index_page_table] = true; 
  }

  allocation_table[tracker_slot].address = alloc_ptr+8; 
  allocation_table[tracker_slot].allocated = true; 
  allocation_table[tracker_slot].pages = pages_needed;

  ENABLE_IRQ; 
  return (void*)(alloc_ptr+8); 
}

void my_free(void* ptr){
  if(ptr == nullptr) return; 
  DISABLE_IRQ;

  if(!check_canary(ptr)){
    Serial.println("HEAP PAGE CORRUPTED! - Canary overwritten!"); 
    ENABLE_IRQ;
    #ifdef PANIC_REBOOT_ENABLE
      controller_reset(); 
    #endif
    while(1){ ;; }
  }

  int alloc_index = get_allocation_table_index(ptr);
  if(alloc_index == -1){ ENABLE_IRQ; return; }
  
  int first_page = get_first_page((uintptr_t)ptr - 8); 
  if(first_page == -1){ ENABLE_IRQ; return; }

  for(int i = 0; i < allocation_table[alloc_index].pages; i++){
    page_table[first_page + i] = false; 
  }

  allocation_table[alloc_index].address = 0; 
  allocation_table[alloc_index].allocated = false; 
  allocation_table[alloc_index].pages = 0; 

  ENABLE_IRQ;
}



extern "C" {
  void* malloc(size_t size){ return my_malloc(size); }
  void free(void* ptr){ my_free(ptr); }
  void* calloc(size_t num, size_t size){
      size_t total = num * size;
      void* ptr = my_malloc(total);
      DISABLE_IRQ;
      if(ptr != nullptr){ memset(ptr, 0, total); }
      ENABLE_IRQ;
      return ptr;
  }

void* realloc(void* ptr, size_t new_size){
    if(!ptr) return my_malloc(new_size);
    if(new_size == 0){ my_free(ptr); return nullptr; }

    DISABLE_IRQ;
    int alloc_index = get_allocation_table_index(ptr);
    if(alloc_index == -1){ ENABLE_IRQ; return nullptr; }
    size_t old_size_bytes = (allocation_table[alloc_index].pages * page_size) - 8;
    ENABLE_IRQ;

    void* new_ptr = my_malloc(new_size);
    if(new_ptr){
      size_t copy_size = (new_size < old_size_bytes) ? new_size : old_size_bytes;
      memcpy(new_ptr, ptr, copy_size);
      my_free(ptr);
    }
    return new_ptr;
  }
}

HeapStats_t get_heap_stats(){ 
    DISABLE_IRQ;
    HeapStats_t stats = {0};
    stats.total_pages = max_pages;
    stats.total_bytes = (end_heap_address - start_heap_address);

    for(int i = 0; i < max_pages; i++){
      if(page_table[i]){
        stats.used_pages++;
      }else{
        stats.free_pages++;
      }
    }

    stats.used_bytes = stats.used_pages * page_size;
    stats.free_bytes = stats.free_pages * page_size;

    for (int i = 0; i < max_allocations; i++){
        if (allocation_table[i].allocated){
            stats.active_allocs++;
            uint16_t p = allocation_table[i].pages;
            if(p == 1){ stats.bucket_1_page++;
            }else if(p == 2){ stats.bucket_2_page++;
            }else if(p <= 4){ stats.bucket_4_page++;
            }else{ stats.bucket_large++;
            }
        }
    }
    ENABLE_IRQ; 
    return stats;
}

extern "C" {
  //void* _malloc_r (struct _reent*, size_t n)           { return malloc(n); }
  void  _free_r   (struct _reent*, void* p)           { free(p); }
  void* _calloc_r (struct _reent*, size_t n, size_t s){ return calloc(n, s); }
  void* _realloc_r(struct _reent*, void* p, size_t n) { return realloc(p, n); }
}

////////////////////////////////////////////////////////////////////////////////////////////////////////
// Heap Allocation /////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////



////////////////////////////////////////////////////////////////////////////////////////////////////////
// Memory Metrics //////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////

uint32_t get_total_sram(){ 
  #if defined(PICO_RP2350) || defined(ARDUINO_ARCH_RP2040)
    return (uint32_t)end_stack - 0x20000000UL;
  #elif defined(__IMXRT1062__)
    uint32_t itcm_bytes = ((uint32_t)end_text - (uint32_t)start_text + 0x7FFF) & ~0x7FFFUL;
    uint32_t dtcm_bytes = (uint32_t)end_stack - 0x20000000UL; 
    uint32_t ram2_bytes = (uint32_t)end_heap_address - 0x20200000UL; 
    return itcm_bytes + dtcm_bytes + ram2_bytes; 
  #endif
}

uint32_t get_code_used_sram(){
  #if defined(PICO_RP2350) || defined(ARDUINO_ARCH_RP2040)
    return 0; 
  #endif
    return (uint32_t)end_text - (uint32_t)start_text; 
}

uint32_t get_static_used_sram(){
    return (uint32_t)end_bss - 0x20000000UL; 
}

uint32_t get_static_dma_used_sram(){
  #if defined(PICO_RP2350) || defined(ARDUINO_ARCH_RP2040)
    return 0; 
  #endif
    return (uint32_t)start_heap_address - 0x20200000UL; 
}

uint32_t get_heap_size_sram(){
    HeapStats_t s = get_heap_stats();
    return s.total_bytes; 
}

uint32_t get_heap_used_sram(){
    HeapStats_t s = get_heap_stats();
    return s.used_bytes; 
}

uint32_t get_heap_free_sram(){
    HeapStats_t s = get_heap_stats();
    return s.free_bytes;  
}

uint32_t get_used_sram(){  
    return get_code_used_sram() + get_static_used_sram() + get_static_dma_used_sram() + get_heap_used_sram();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////
// Memory Metrics //////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////









