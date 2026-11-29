#ifndef XK_OS2_NATIVE_THREADS
/* Deterministic event-driven semaphore for isolated offline protocol tests.
 * Not suitable for asynchronous LANIO receive or preemptive OS/2 threads. */
#include "PLATFORM.H"
#include <stdio.h>
#include "XKLOG.H"
#include <stdlib.h>
typedef struct { unsigned count; } TestSem;
extern void xk_event_advance(unsigned);
extern int xk_event_run(unsigned);
static int wait_failed;
int xk_sem_wait_failed(void) { return wait_failed; }
void xk_sem_clear_error(void) { wait_failed=0; }
void semInit(Semaphore *sp,unsigned n) {
 TestSem *s=(TestSem*)malloc(sizeof(*s));
 if (!s) abort(); s->count=n; *sp=(Semaphore)s;
}
void semSignal(Semaphore *sp){TestSem *s=(TestSem*)*sp;if(!s)abort();s->count++;}
void semWait(Semaphore *sp){
 TestSem *s=(TestSem*)*sp; unsigned ticks;
 if(!s)abort();
 /* 10 simulated seconds; pump queued callouts while the caller waits.
  * Original TCP retransmission timers and the synthetic peer use this queue. */
 for(ticks=0;!s->count && ticks<10000;ticks++) {
    xk_event_run(2048); if (s->count)break;
    xk_event_advance(1000);
 }
 if(!s->count) {wait_failed=1;fputs("x-kernel: semaphore wait timed out (virtual 10s)\n",stderr);return;}
 s->count--;
}

#endif /* offline semaphores */
