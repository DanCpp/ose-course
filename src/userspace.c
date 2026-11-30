#include "types.h"
#include "interrupts.h"
#include "assert.h"

#include <stdbool.h>

typedef struct {
  context ctx;
  u32 esp;
  u32 ss;
} user_context;

extern u32 get_eflags();
extern void restore(user_context* ctx);

static u32 IOPL_0 = ~(0b11 << 12); // Clear IOPL bits
static u32 SET_IF = (1 << 9); // Set IF bit

void start(void (*eip)(void), void* stack) {
  user_context res = {
    .ctx = {
      .cs = 0x18 | 0b11, // User code segment
      .ds = 0x20 | 0b11, // User data segment
      .es = 0x20 | 0b11,
      .fs = 0x20 | 0b11,
      .gs = 0x20 | 0b11,
      .eflags = (get_eflags() & IOPL_0) | SET_IF, // Set IOPL to 0 and enable interrupts
      .eip = (u32)eip,
    },
    .esp = (u32)stack,
    .ss = 0x20 | 0b11, // User data segment
  };

  restore(&res);
  assert(false, "restore() should not return");
}