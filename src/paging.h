#ifndef PAGING_H
#define PAGING_H

#include "types.h"

#pragma pack(push, 1)
typedef struct {
  u8 present : 1;
  u8 rw : 1;
  u8 us : 1;
  u8 smth : 4;
  u8 nothing : 1;
  u8 smth2 : 4;
  u8 frame_low : 4;
  u16 frame_high : 16;
} page_table_entry;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct {
  u8 present : 1;
  u8 rw : 1;
  u8 us : 1;
  u8 smth : 4;
  u8 ps : 1;
  u8 smth2 : 4;
  u8 frame_low : 4;
  u16 frame_high : 16;
} page_directory_entry;
#pragma pack(pop)

typedef struct {
  page_directory_entry entries [1024];
} page_directory;

typedef struct {
  page_table_entry entries [1024];
} page_table;

#endif // PAGING_H
