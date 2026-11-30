#include "vga_driver.h"
#include "assert.h"
#include "undead.h"
#include "types.h"
#include "interrupts.h"
#include "pic.h"
#include "userspace.h"

#define TIMER_IRQ 0
#define KEYBOARD_IRQ 1


extern void endless_loop();

extern void go_cli();
extern void go_sti();
extern void write_to_port(u16 port, u8 value);
extern void print_int_syscall(u32 number);
extern u8 read_from_port(u16 port);

void timer_handler(context* ctx) {
    printf("dummy");
}

void user_program() {
    print_int_syscall(42);
    endless_loop();
}

void printInt(context* ctx) {
    printf("users number is %d\n", ctx->eax);
}

void kernel_entry() {
    vga_clear_screen();
    init_printer();
    setup_interrupts(INTERRUPT_GATE, 0x80, 0xff);
    pic8259_setup(true);

    pic8259_enable_device(TIMER_IRQ);
    override_interrupt_handler(0x20, timer_handler, INTERRUPT_GATE);
    override_interrupt_handler(0x80, printInt, INTERRUPT_GATE);

    go_sti(); // Enable interrupts

    u8* stack = malloc_undead(4096, 16);
    start(user_program, stack);
    assert(false, "start() should not return");
}