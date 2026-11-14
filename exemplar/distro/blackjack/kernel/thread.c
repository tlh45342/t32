/* Blackjack/T32 thread infrastructure.
 *
 * A process currently has one execution context. Thread scheduling and
 * independent thread stacks are NOT implemented. Keep this file separate
 * from process.c so future threads can share a process address space and
 * descriptors without pretending that a PCB slot is a thread.
 */
#include "../include/process.h"

#define THREAD_MAX_PER_PROCESS 1

int thread_max_per_process(void)
{
    return THREAD_MAX_PER_PROCESS;
}
int thread_supported(void)
{
    return 0;
}
