/*
    Author: R. Bettati, Joshua Capehart
            Department of Computer Science
            Texas A&M University

    a thread scheduler.
*/
#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "thread.H"

class Scheduler {

protected:
    static const int MAX_THREADS = 64;

    /* fifo ready queue */
    Thread * ready_queue[MAX_THREADS];
    int      head, tail, size;

    /* threads that terminated but can't free their own stacks yet */
    Thread * zombie_queue[MAX_THREADS];
    int      zombie_count;

    void free_zombies(); /* frees resources of zombies, called from resume() */

public:

    Scheduler();

    /* all virtual so RRScheduler can derive from this */

    virtual void yield();
    /* current thread gives up the cpu; next thread from ready queue is dispatched */

    virtual void resume(Thread * _thread);
    /* put thread back on the ready queue (e.g. after it was preempted or unblocked) */

    virtual void add(Thread * _thread);
    /* make a newly created thread runnable */

    virtual void terminate(Thread * _thread);
    /* remove thread from scheduling; handles the self-termination case */

};

#endif
