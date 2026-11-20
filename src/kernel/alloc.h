#include "../../Config.h"




struct allocation_tracking_t {
  uintptr_t address = 0; 
  uint16_t pages = 0; 
  bool allocated = 0; 
}; 

struct HeapStats_t {
    size_t total_bytes;       // Total heap size in bytes
    size_t used_bytes;        // Bytes currently allocated
    size_t free_bytes;        // Bytes currently free
    uint16_t total_pages;     // Total number of 128-byte pages
    uint16_t used_pages;      // Number of pages in use
    uint16_t free_pages;      // Number of free pages
    uint16_t active_allocs;   // Current active allocation count
    
    // Buckets (allocations categorized by page count)
    uint16_t bucket_1_page;   // Count of 1-page (128B) allocations
    uint16_t bucket_2_page;   // Count of 2-page (256B) allocations
    uint16_t bucket_4_page;   // Count of 3..4 page allocations
    uint16_t bucket_large;    // Count of >4 page allocations
};



//extern "C" uint32_t _heap_start; // Linker symbol for dynamic memory start


const int page_size = 128; //bytes
const int max_pages = 4096; //(end_heap_address - start_heap_address) / page_size; 
const int max_allocations = 4096; //temporary - amoubt of heap allocations that can be tracked 

bool page_table[max_pages] = {0}; //0 = free   1 = allocated 

allocation_tracking_t allocation_table[max_allocations]; 

int get_allocation_table_index(void* ptr){
  for(int i=0; i<max_allocations; i++){
    if(allocation_table[i].allocated && allocation_table[i].address == (uintptr_t)ptr){
      return i; 
    }
  }
  return -1; 
}

int get_first_page(int address){ 
  if(address < start_heap_address || address > end_heap_address) return -1; 
  return (address - start_heap_address) / page_size;
}

bool check_canary(void* ptr){
  if(ptr == nullptr || (ptr-4) == nullptr) return false; 
  int* intptr = (int*)(ptr-4);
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

void* my_malloc(int size){
  DISABLE_IRQ;
  if(size == 0) {
    ENABLE_IRQ;
    return nullptr;
  }

  HeapStats_t s = get_heap_stats();
  if(((s.used_bytes * 100) / s.total_bytes) >= 95){ ENABLE_IRQ; return nullptr; } 

  uint32_t canary = 0xBEEFC0DE; 
  size+=4; 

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
    ENABLE_IRQ; 
    Serial.println("Out of Memory!"); 
    return nullptr; 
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

  allocation_table[tracker_slot].address = alloc_ptr+4; 
  allocation_table[tracker_slot].allocated = true; 
  allocation_table[tracker_slot].pages = pages_needed;

  ENABLE_IRQ; 
  return (void*)alloc_ptr+4; 
}

void my_free(void* ptr){
  if(ptr == nullptr) return; 
  DISABLE_IRQ;

  if(!check_canary(ptr)){
    Serial.println("HEAP PAGE CORRUPTED! - Canary overwritten!"); 
    //panic here 
    return; 
  }

  int alloc_index = get_allocation_table_index(ptr);
  if(alloc_index == -1) {
    ENABLE_IRQ;
    return;
  }
  
  int first_page = get_first_page((uintptr_t)ptr); 
  if(first_page == -1) {
    ENABLE_IRQ;
    return;
  }

  for(int i = 0; i < allocation_table[alloc_index].pages; i++){
    page_table[first_page + i] = false; 
  }

  allocation_table[alloc_index].address = 0; 
  allocation_table[alloc_index].allocated = false; 
  allocation_table[alloc_index].pages = 0; 

  ENABLE_IRQ;
}


int my_get_heap_size(){ //0-bytes, 1-kb, 2-mb
  return end_heap_address - start_heap_address;
}

int my_get_heap_used(){ //0-bytes, 1-kb, 2-mb
  int counter = 0; 
  for(int i=0; i<max_allocations; i++){
    if(allocation_table[i].allocated) counter++; 
  }
  return counter; 
}

int my_get_heap_available(){ //0-bytes, 1-kb, 2-mb
  int counter = 0; 
  for(int i=0; i<max_allocations; i++){
    if(!allocation_table[i].allocated) counter++; 
  }
  return counter; 
}

// void* operator new(size_t size){ return my_malloc(size); }

// void operator delete(void* ptr){ my_free(ptr); }

// void* operator new[](size_t size){ return my_malloc(size); }

// void operator delete[](void* ptr){ my_free(ptr); }

extern "C" void* malloc(size_t size){ return my_malloc(size); }

extern "C" void free(void* ptr){ my_free(ptr); }

extern "C" void* calloc(size_t num, size_t size){
    size_t total = num * size;
    void* ptr = my_malloc(total);
    if(ptr != nullptr){ memset(ptr, 0, total); }
    return ptr;
}

extern "C" void* realloc(void* ptr, size_t new_size) {
  if(!ptr) return my_malloc(new_size);
  if(new_size == 0){ my_free(ptr); return nullptr; }

  int alloc_index = get_allocation_table_index(ptr);
  if(alloc_index == -1) return nullptr;
  
  void* new_ptr = my_malloc(new_size);
  if(new_ptr){
    size_t old_size_bytes = allocation_table[alloc_index].pages * page_size;
    size_t copy_size = (new_size < old_size_bytes) ? new_size : old_size_bytes;
    memcpy(new_ptr, ptr, copy_size);
    my_free(ptr);
  }
  return new_ptr;
}

HeapStats_t get_heap_stats() {  //look in to before publish 
    HeapStats_t stats = {0};

    stats.total_pages = max_pages;
    stats.total_bytes = (end_heap_address - start_heap_address + 1);

    for (int i = 0; i < max_pages; i++) {
        if (page_table[i]) {
            stats.used_pages++;
        } else {
            stats.free_pages++;
        }
    }

    stats.used_bytes = stats.used_pages * page_size;
    stats.free_bytes = stats.free_pages * page_size;

    for (int i = 0; i < max_allocations; i++) {
        if (allocation_table[i].allocated) {
            stats.active_allocs++;

            uint16_t p = allocation_table[i].pages;
            if (p == 1) {
                stats.bucket_1_page++;
            } else if (p == 2) {
                stats.bucket_2_page++;
            } else if (p <= 4) {
                stats.bucket_4_page++;
            } else {
                stats.bucket_large++;
            }
        }
    }

    return stats;
}





#include <reent.h>
extern "C" {
  //void* _malloc_r (struct _reent*, size_t n)           { return malloc(n); }
  void  _free_r   (struct _reent*, void* p)            { free(p); }
  void* _calloc_r (struct _reent*, size_t n, size_t s) { return calloc(n, s); }
  void* _realloc_r(struct _reent*, void* p, size_t n)  { return realloc(p, n); }
}
























uint32_t get_total_sram(){ 
  #if defined(PICO_RP2350) || defined(ARDUINO_ARCH_RP2040)
    return (uint32_t)end_stack - 0x20000000UL;
  #elif defined(__IMXRT1062__)
    uint32_t itcm_bytes = ((uint32_t)end_text - (uint32_t)start_text + 0x7FFF) & ~0x7FFFUL;
    uint32_t dtcm_bytes = (uint32_t)end_stack - 0x20000000UL; 
    uint32_t ram2_bytes = (uint32_t)end_heap_address - 0x20200000UL; // Total RAM2 (DMAMEM + Heap)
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
    HeapStats_t s = get_heap_stats();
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










