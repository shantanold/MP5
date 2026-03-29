/*
    File: thread.C

    Author: R. Bettati
            Department of Computer Science
            Texas A&M University
    Date  : 11/10/25

    low-level thread management. borrows heavily from David H. Hovemeyer's kthread code.
*/

#include "assert.H"
#include "console.H"

#include "frame_pool.H"

#include "thread.H"
#include "scheduler.H"

#include "threads_low.H"

/* defined in kernel.C; used by thread_shutdown to hand off the cpu */
extern Scheduler * SYSTEM_SCHEDULER;

Thread * current_thread = 0;

int Thread::nextFreePid;

inline void Thread::push(unsigned long _val) {
    esp -= 4;
    *((unsigned long *) esp) = _val;
}

static void thread_shutdown() {
    /* can't free our own stack while on it — park in zombie queue */
    SYSTEM_SCHEDULER->terminate(Thread::CurrentThread());
    assert(false); /* unreachable */
}

static void thread_start() {
    /* eflags was pushed as 0 (IF=0), so enable interrupts now */
    Machine::enable_interrupts();
}

void Thread::setup_context(Thread_Function _tfunction) {
    /* build a fake exception frame so the thread starts via iret */

    push(0);                               /* dummy arg to thread function */
    push((unsigned long) &thread_shutdown); /* return address after thread fn */
    push((unsigned long) _tfunction);

    /* eflags with IF=0 — thread_start() will re-enable interrupts */
    push(0);                               /* eflags */
    push(Machine::KERNEL_CS);
    push((unsigned long) &thread_start);   /* eip */

    /* fake error code and interrupt number */
    push(0);
    push(0);

    /* general-purpose registers */
    push(0);  /* eax */
    push(0);  /* ecx */
    push(0);  /* edx */
    push(0);  /* ebx */
    push(0);  /* esp */
    push(0);  /* ebp */
    push(0);  /* esi */
    push(0);  /* edi */

    /* segment registers */
    push(Machine::KERNEL_DS);  /* ds */
    push(Machine::KERNEL_DS);  /* es */
    push(0);                   /* fs */
    push(0);                   /* gs */

    Console::puts("esp = "); Console::putui((unsigned int)esp); Console::puts("\n");
    Console::puts("done\n");
}

Thread::Thread(Thread_Function _tf, char * _stack, unsigned int _stack_size) {
    thread_id  = nextFreePid++;
    esp        = (char*)((unsigned int)_stack + _stack_size); /* stack grows down */
    stack      = _stack;
    stack_size = _stack_size;
    setup_context(_tf);
}

int Thread::ThreadId() {
    return thread_id;
}

void Thread::dispatch_to(Thread * _thread) {
    threads_low_switch_to(_thread);
}

Thread * Thread::CurrentThread() {
    return current_thread;
}
