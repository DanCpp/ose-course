#ifndef POOL_ALLOCA_H
#define POOL_ALLOCA_H

#include "types.h"

#define MEMORY_START 0x400000ul
#ifndef GIGS
#define GIGS 0x40000000ul
#endif

#define BLOCK_SIZE 4096

typedef struct free_block {
  struct free_block* next;
} fblock;

typedef struct memory_pool {
  fblock* free_list;
  size_t total_size;
  size_t used_size;
} pool;

void init_pool(pool* p, size_t size);
void* allocate_page(pool* p);
void* allocate_pages(pool* p, size_t num_pages);
void* callocate_page(pool* p);
void* callocate_pages(pool* p, size_t num_pages);
void free_page(pool* p, void* page);



#endif // POOL_ALLOCA_H
