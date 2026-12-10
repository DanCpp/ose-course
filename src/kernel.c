#include "vga_driver.h"
#include "assert.h"
#include "undead.h"
#include "types.h"
#include "interrupts.h"
#include "pic.h"
#include "userspace.h"
#include "pool.h"
#include "paging.h"

#define TIMER_IRQ 0
#define KEYBOARD_IRQ 1


extern void endless_loop();

extern void go_cli();
extern void go_sti();
extern void write_to_port(u16 port, u8 value);
extern void print_int_syscall(u32 number);
extern u8 read_from_port(u16 port);
extern void set_cr4_pse();
extern void set_cr3(page_directory* pd);
extern void turn_on_paging();

pool memory_pool;

void setup_pd_large_page(page_directory* pd) {
    pd->entries[0].present = 1;
    pd->entries[0].rw = 1;
    pd->entries[0].us = 0;
    pd->entries[0].ps = 1;
    pd->entries[0].frame_low = 0;
    pd->entries[0].frame_high = 0;
}

void setup_pd_small_page(page_directory* pd, page_table* pt) {
    pd->entries[0].present = 1;
    pd->entries[0].rw = 1;
    pd->entries[0].us = 1;
    pd->entries[0].ps = 0;
    pd->entries[0].frame_low = ((u32)pt >> 12) & 0xF;
    pd->entries[0].frame_high = ((u32)pt >> 16) & 0xFFFF;
}

void set_pt_us_or_not(page_table* pt, u32 page_index) {
    static u32 pages_with_us[] = {0};
    for (u32 i = 0; i < sizeof(pages_with_us) / sizeof(pages_with_us[0]); i++) {
        if (pages_with_us[i] == page_index) {
            pt->entries[page_index].us = 0;
            return;
        }
    }

}

void setup_pt_id(page_table* pt) {
    for (u32 i = 0; i < 1024; i++) {
        u32 physical_address = i * 4096;
        pt->entries[i].present = 1;
        pt->entries[i].rw = 1;
        //set_pt_us_or_not(pt, i);
        pt->entries[i].us = 1;
        if (physical_address >= 0x80000 && physical_address < 0x100000) {
            pt->entries[i].us = 0;
        }
        pt->entries[i].frame_low = (i & 0xF);
        pt->entries[i].frame_high = (i >> 4) & 0xFFFF;
    }
}

volatile i32 global = 0;
void user() {
    for (global = 0; ; global++) {
        print_int_syscall(global);
        //printf("Users number: %d\n", global);
    }
}

void print_int(context* ctx) {
    printf("Users number: %d\n", ctx->eax);
}

void timer(context* ctx) {
    global = 0;
}

void kernel_entry() {
    vga_clear_screen();
    init_printer();
    setup_interrupts(INTERRUPT_GATE, 0x80, 0xff);
    pic8259_setup(true);
    init_pool(&memory_pool, GIGS - MEMORY_START + 1);
    page_directory* pd = (page_directory*)callocate_page(&memory_pool);
    page_table* ptables = (page_table*)callocate_page(&memory_pool);


    void (*user_program)() = user;
    void (*timer_handler)(context*) = timer;

    pic8259_enable_device(TIMER_IRQ);
    override_interrupt_handler(0x20, timer, INTERRUPT_GATE);
    override_interrupt_handler(0x80, print_int, INTERRUPT_GATE);

    //setup_pd_large_page(pd);
    setup_pt_id(ptables);
    setup_pd_small_page(pd, ptables);
    set_cr4_pse();
    set_cr3(pd);
    turn_on_paging();

    go_sti(); // Enable interrupts

    u8* stack = malloc_undead(4096, 16);
    start(user, stack);
    assert(false, "start() should not return");
}