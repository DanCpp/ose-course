#include "vga_driver.h"
#include "assert.h"
#include "undead.h"
#include "types.h"
#include "interrupts.h"
#include "pic.h"
#include "userspace.h"
#include "pool.h"

#define TIMER_IRQ 0
#define KEYBOARD_IRQ 1


extern void endless_loop();

extern void go_cli();
extern void go_sti();
extern void write_to_port(u16 port, u8 value);
extern void print_int_syscall(u32 number);
extern u8 read_from_port(u16 port);

pool memory_pool;

void kernel_entry() {
    vga_clear_screen();
    init_printer();
    setup_interrupts(INTERRUPT_GATE, 0x80, 0xff);
    pic8259_setup(true);
    init_pool(&memory_pool, 4 * MEMORY_START - MEMORY_START);
    char* prev = NULL;
    while (1) {
        char* page = allocate_page(&memory_pool);
        if (prev) {

            printf("%x %x\n", (u32)prev, (u32)page);
            assert(page > prev, "Memory pool allocation failed");
            assert(page - prev == BLOCK_SIZE, "Memory pool allocation failed");
            assert((size_t)page % BLOCK_SIZE == 0, "Memory pool allocation failed");
        }

        prev = page;
    }


    /*

    void (*user_program)() = user_programs[experiment];
    void (*timer_handler)(context*) = timer_handlers[experiment];

    if (timer_handler) {
        pic8259_enable_device(TIMER_IRQ);
        override_interrupt_handler(0x20, timer_8, INTERRUPT_GATE);
    }
    override_interrupt_handler(0x80, printInt, INTERRUPT_GATE);

    go_sti(); // Enable interrupts

    u8* stack = malloc_undead(4096, 16);
    start(userspace_8, stack);
    assert(false, "start() should not return");

    */
}