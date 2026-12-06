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

void userspace_1() {
    endless_loop();
}

void userspace_2() {
    printf("Hello world from exp-2!\n");
    endless_loop();
}


int global = 0;
void userspace_3() { 
    for (global = 0; ; global++) {
        printf("%d ", global);
    }
}

extern u32 get_esp();
void userspace_4() {
    printf("esp is %x\n", get_esp());
    endless_loop();
}

extern void go_cli();
void userspace_5() {
    go_cli();
    endless_loop();
}

void userspace_6() {
    for (global = 0; ; global++) {
        printf("%d ", global);
    }
}

void userspace_7() {
    for (global = 0 ; ; global++) {
        printf("%d ", global);
    }
}

void timer_6(context* ctx) {
    printf("esp is %x\n", get_esp());
    endless_loop();
}

void timer_7(context* ctx) {
    global = 0;
}

int ticks = 0;
void printf_catch(const char* fmt, volatile int arg) {
    if (arg == 0) {
        printf("GOTCHA\nafter %d ticks\n", ticks);
        endless_loop();
    }

    printf(fmt, arg);
}

volatile int to_catch = 0;
void userspace_8() {
    for (to_catch = 1 ; ; to_catch++) {
        printf_catch("%d ", to_catch);
    }
}

void timer_8(context* ctx) {
    to_catch = 0;
    ticks++;
}

extern void kill_kernel();
void userspace_9() {
    kill_kernel();
    endless_loop();
}

void timer_9(context* ctx) {
    ctx->cs = ctx->cs;
}

void printInt(context* ctx) {
    printf("users number is %d\n", ctx->eax);
}

void userspace_10() {
    for (global = 0; ; global++) {
        print_int_syscall(global);
    }
}

void timer_10(context* ctx) {
    global = 0;
}


void (*user_programs[])() = {
    NULL, // dummy for 0
    userspace_1,
    userspace_2,
    userspace_3,
    userspace_4,
    userspace_5,
    userspace_6,
    userspace_7,
    userspace_8,
    userspace_9,
    userspace_10
};

void (*timer_handlers[])(context*) = {
    NULL, // dummy for 0
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    timer_6,
    timer_7,
    timer_8,
    timer_9,
    timer_10
};

int experiment = 8;

void kernel_entry() {
    vga_clear_screen();
    init_printer();
    setup_interrupts(INTERRUPT_GATE, 0x80, 0xff);
    pic8259_setup(true);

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
}