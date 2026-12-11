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
extern void turn_off_paging();
extern u32 get_cr2();

pool memory_pool;

page_directory* pd_main;
page_table* pt_kernel;
page_table* pt_stack;

void setup_pd_large_kernel_page(page_directory* pd) {
    pd->entries[0].present = 1;
    pd->entries[0].rw = 1;
    pd->entries[0].us = 0;
    pd->entries[0].ps = 1;
    pd->entries[0].frame_low = 0;
    pd->entries[0].frame_high = 0;
}

void setup_pt_kernel_id(page_table* pt) {
    for (u32 i = 0; i < 1024; i++) {
        u32 physical_address = i * 4096;
        pt->entries[i].present = 1;
        pt->entries[i].rw = 1;
        pt->entries[i].us = 1;
        if (physical_address >= 0x0 && physical_address < 0x7000) {
            pt->entries[i].us = 0;
        }
        if (physical_address >= 0x80000 && physical_address < 0x400000) {
            pt->entries[i].us = 0;
        }
        pt->entries[i].frame_low = (i & 0xF);
        pt->entries[i].frame_high = (i >> 4) & 0xFFFF;
    }
}

void* add_pt_table_to_pd_by_index(page_directory* pd, page_table* pt, size_t index) {
    pd->entries[index].present = 1;
    pd->entries[index].rw = 1;
    pd->entries[index].us = 1;
    pd->entries[index].ps = 0;
    pd->entries[index].frame_low = ((u32)pt >> 12) & 0xF;
    pd->entries[index].frame_high = ((u32)pt >> 16) & 0xFFFF;

    u32 lower_virtual_address = index * 0x400000;
    return (void*)lower_virtual_address;
}

void add_stack_frame(size_t index, u32 physical_address) {
    pt_stack->entries[index].present = 1;
    pt_stack->entries[index].rw = 1;
    pt_stack->entries[index].us = 1;
    pt_stack->entries[index].frame_low = (physical_address >> 12) & 0xF;
    pt_stack->entries[index].frame_high = (physical_address >> 16) & 0xFFFF;
}

// Now we will allocate stack with 4 MB
void allocate_user_stack(size_t frames) {
    pt_stack = (page_table*)callocate_page(&memory_pool);
    size_t index = 1024;
    while (frames-- > 0 && index-- > 0) {
        void* page = callocate_page(&memory_pool);
        u32 physical_address = (u32)page;
        add_stack_frame(index, physical_address);
    }
}

void cleanup_user_stack() {
    for (u32 i = 0; i < 1024; i++) {
        if (pt_stack->entries[i].present) {
            u32 physical_address = (pt_stack->entries[i].frame_high << 16) | (pt_stack->entries[i].frame_low << 12);
            free_page(&memory_pool, (void*)physical_address);
        }
    }
    free_page(&memory_pool, pt_stack);
}

void exit(int status);
int param;
size_t n_frames = 1;


extern void n_rec(int n);
void user() {
    n_rec(param);
    exit(param);
}

void restart_user() {
    allocate_user_stack(n_frames);
    void* stack = add_pt_table_to_pd_by_index(pd_main, pt_stack, 1) + 0x400000;
    turn_on_paging();
    start(user, stack);
    assert(false, "start() should not return");
}

void* find_min_present_address() {
    for (size_t i = 0; i < 1024; i++) {
        if (pt_stack->entries[i].present == 1) {
            u32 physical_address = i * 0x1000 + 0x400000;
            return (void*)physical_address;
        }
    }
    return NULL;
}


void exit_impl(context* ctx) {
    turn_off_paging();
    printf("min present address: %p\n", find_min_present_address());
    cleanup_user_stack();
    printf("exit code: %d\n", ctx->eax);
    param+=100;

    restart_user();
}

void add_pages_until(size_t index) {
    for (size_t i = index; i < 1024; i++) {
        if (pt_stack->entries[i].present == 1) {
            continue;
        }

        pt_stack->entries[i].present = 1;
        pt_stack->entries[i].rw = 1;
        pt_stack->entries[i].us = 1;
        void* page = callocate_page(&memory_pool);
        u32 physical_address = (u32)page;
        pt_stack->entries[i].frame_low = (physical_address >> 12) & 0xF;
        pt_stack->entries[i].frame_high = (physical_address >> 16) & 0xFFFF;
    }
}


void page_fault_impl(context* ctx) {
    turn_off_paging();

    u32 cr2 = get_cr2();
    u8 us = ctx->error_code & 0b100;
    if (us == 0) {
        kernel_panic("Page fault in kernel mode");
    }

    if (cr2 >= 0x0 && cr2 < 0x7000) {
        printf("NPE\n");
        param++;
    } else if (cr2 >= 0x80000 && cr2 < 0x400000) {
        printf("SOE\n");
        param++;
    } else if (cr2 >= 0x400000 && cr2 < 0x800000) {
        u32 page_index = (cr2 - 0x400000) / 0x1000;
        add_pages_until(page_index);
        turn_on_paging();
        return;
    } else {
        printf("UB!\n");
        param++;
    }
    cleanup_user_stack();
    restart_user();
}

void kernel_entry() {
    vga_clear_screen();
    init_printer();
    setup_interrupts(INTERRUPT_GATE, 0x80, 0xff);
    pic8259_setup(true);

    init_pool(&memory_pool, GIGS - MEMORY_START + 1);
    pd_main = (page_directory*)callocate_page(&memory_pool);
    pt_kernel = (page_table*)callocate_page(&memory_pool);

    override_interrupt_handler(0x81, exit_impl, INTERRUPT_GATE);
    override_interrupt_handler(0xE, page_fault_impl, INTERRUPT_GATE);

    //setup_pd_large_kernel_page(pd);
    setup_pt_kernel_id(pt_kernel);
    allocate_user_stack(n_frames);
    (void)add_pt_table_to_pd_by_index(pd_main, pt_kernel, 0);
    void* stack = add_pt_table_to_pd_by_index(pd_main, pt_stack, 1) + 0x400000;
    set_cr4_pse();
    set_cr3(pd_main);
    turn_on_paging();

    go_sti(); // Enable interrupts

    param = 0;
    start(user, stack);
    assert(false, "start() should not return");
}