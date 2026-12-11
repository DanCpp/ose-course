#include "pool.h"
#include "assert.h"
#include "kernel_panic.h"
#include "memory_utils.h"

void init_pool(pool* p, size_t size) {
  assert(size <= GIGS && size >= BLOCK_SIZE, "Pool size either exceeded or too small");
  assert(size % BLOCK_SIZE == 0, "Pool size must be a multiple of BLOCK_SIZE");
  p->total_size = size;
  p->used_size = 0;
  p->free_list = NULL;
  p->free_next = (char*)MEMORY_START;
  p->end = p->free_next + size;
}

void* allocate_page(pool* p) {
  if (p->used_size >= p->total_size) {
    kernel_panic("Memory pool exhausted");
  }
  p->used_size += BLOCK_SIZE;
  if (p->free_list) {
    fblock* block = p->free_list;
    p->free_list = block->next;
    return (void*)block;
  }
  char* block = p->free_next;
  p->free_next += BLOCK_SIZE;
  return (void*)block;
}

void* callocate_page(pool* p) {
  void* page = allocate_page(p);
  memzero(page, BLOCK_SIZE);
  return page;
}

void free_page(pool* p, void* page) {
  fblock* block = (fblock*)page;
  block->next = p->free_list;
  p->free_list = block;
  p->used_size -= BLOCK_SIZE;
}