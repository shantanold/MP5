/*
 File: scheduler.C

 Author:
 Date  :
*/

#include "scheduler.H"
#include "thread.H"
#include "console.H"
#include "utils.H"
#include "assert.H"
#include "machine.H"

Scheduler::Scheduler() {
    head         = 0;
    tail         = 0;
    size         = 0;
    zombie_count = 0;

    for (int i = 0; i < MAX_THREADS; i++) {
        ready_queue[i]  = nullptr;
        zombie_queue[i] = nullptr;
    }

    Console::puts("Constructed Scheduler.\n");
}

void Scheduler::free_zombies() {
    for (int i = 0; i < zombie_count; i++) {
        delete[] zombie_queue[i]->stack;
        zombie_queue[i]->stack = nullptr;
        delete zombie_queue[i];
        zombie_queue[i] = nullptr;
    }
    zombie_count = 0;
}

void Scheduler::resume(Thread * _thread) {
    bool was_enabled = Machine::interrupts_enabled();
    if (was_enabled) Machine::disable_interrupts();

    free_zombies();
    assert(size < MAX_THREADS);
    ready_queue[tail] = _thread;
    tail = (tail + 1) % MAX_THREADS;
    size++;

    if (was_enabled) Machine::enable_interrupts();
}

void Scheduler::add(Thread * _thread) {
    resume(_thread);
}

void Scheduler::yield() {
    /* iret restores EFLAGS on context switch, so IF=0 when we return from
       dispatch_to — save state now and restore it after switching back */
    bool was_enabled = Machine::interrupts_enabled();
    if (was_enabled) Machine::disable_interrupts();

    assert(size > 0);
    Thread * next = ready_queue[head];
    head = (head + 1) % MAX_THREADS;
    size--;

    Thread::dispatch_to(next);

    if (was_enabled) Machine::enable_interrupts();
}

void Scheduler::terminate(Thread * _thread) {
    /* disable before touching the zombie queue; yield() will see
       was_enabled=false and leave re-enabling to the next thread */
    bool was_enabled = Machine::interrupts_enabled();
    if (was_enabled) Machine::disable_interrupts();

    assert(zombie_count < MAX_THREADS);
    zombie_queue[zombie_count++] = _thread;

    yield(); /* never returns */
}
