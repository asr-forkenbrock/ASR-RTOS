/* 
alloc.h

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
#include "../../Config.h"
#include <cstdio> 
#include <cstring>

////////////////////////////////////////////////////////////////////////////////////////////////////////
// Heap Allocation /////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////
struct allocation_tracking_t {
  uintptr_t address = 0; 
  uint16_t pages = 0; 
  bool allocated = 0; 
}; 

struct HeapStats_t {
    size_t total_bytes; 
    size_t used_bytes; 
    size_t free_bytes; 
    uint16_t total_pages; 
    uint16_t used_pages; 
    uint16_t free_pages; 
    uint16_t active_allocs; 
    // Buckets
    uint16_t bucket_1_page; // Count of 1-page (128B) allocations
    uint16_t bucket_2_page; // Count of 2-page (256B) allocations
    uint16_t bucket_4_page; // Count of 3..4 page allocations
    uint16_t bucket_large;  // Count of >4 page allocations
};

constexpr int page_size = 128; 
constexpr int max_pages_def = 4096; 
constexpr int max_allocations = 4096; 

extern bool page_table[max_pages_def]; 
extern int max_pages_calc; 
extern int max_pages; 
extern allocation_tracking_t allocation_table[max_allocations]; 

int get_allocation_table_index(void* ptr);
int get_first_page(uintptr_t address);
bool check_canary(void* ptr);
void heap_audit(void);
HeapStats_t get_heap_stats(); 
void* my_malloc(size_t size); 
void my_free(void* ptr);

extern "C" {
  void* malloc(size_t size);
  void free(void* ptr);
  void* calloc(size_t num, size_t size);
  void* realloc(void* ptr, size_t new_size);

  //void* _malloc_r (struct _reent*, size_t n);
  void  _free_r   (struct _reent*, void* p);
  void* _calloc_r (struct _reent*, size_t n, size_t s);
  void* _realloc_r(struct _reent*, void* p, size_t n);
}
////////////////////////////////////////////////////////////////////////////////////////////////////////
// Heap Allocation /////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////


////////////////////////////////////////////////////////////////////////////////////////////////////////
// Memory Metrics //////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////
uint32_t get_total_sram();
uint32_t get_code_used_sram();
uint32_t get_static_used_sram();
uint32_t get_static_dma_used_sram();
uint32_t get_heap_size_sram();
uint32_t get_heap_used_sram();
uint32_t get_heap_free_sram();
uint32_t get_used_sram();
////////////////////////////////////////////////////////////////////////////////////////////////////////
// Memory Metrics //////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////