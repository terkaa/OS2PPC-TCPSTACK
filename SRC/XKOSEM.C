/* OS/2 Personality native blocking semaphore for the original x-kernel.
 * Manual-reset event is signaled exactly when count > 0.
 * Mutex protects count and event state together. */
#define INCL_DOSSEMAPHORES
#include <os2.h>
#include <stdlib.h>
#include <stdio.h>
#include "PLATFORM.H"
#include "XKCORE.H"
#ifdef XK_OS2_NATIVE_THREADS
typedef struct { HMTX lock; HEV ready; ULONG count; } OS2XSem;
static void sem_error(char *where,ULONG rc) {
 printf("OS2 semaphore %s failed rc=%lu\n",where,rc);
 abort();
}
void semInit(Semaphore *sp,unsigned n)
{
 OS2XSem *s=(OS2XSem*)malloc(sizeof(*s));ULONG rc;
 if(!s)abort();s->count=(ULONG)n;
 rc=DosCreateMutexSem((PSZ)0,&s->lock,0,0);if(rc)sem_error("mutex create",rc);
 rc=DosCreateEventSem((PSZ)0,&s->ready,0,n?1:0);
 if(rc)sem_error("event create",rc);
 *sp=(Semaphore)s;
}
void semSignal(Semaphore *sp)
{
 OS2XSem *s=(OS2XSem*)*sp;ULONG rc;
 if(!s)abort();
 rc=DosRequestMutexSem(s->lock,SEM_INDEFINITE_WAIT);if(rc)sem_error("lock",rc);
 s->count++;
 rc=DosPostEventSem(s->ready);
 if(rc && rc!=299UL)sem_error("post",rc); /* already posted is harmless */
 DosReleaseMutexSem(s->lock);
}
void semWait(Semaphore *sp)
{
 OS2XSem *s=(OS2XSem*)*sp;ULONG rc,posts;int dropped=0;
 if(!s)abort();
 for(;;){
  rc=DosRequestMutexSem(s->lock,SEM_INDEFINITE_WAIT);if(rc)sem_error("lock",rc);
  if(s->count){
   s->count--;
   if(!s->count){rc=DosResetEventSem(s->ready,&posts);if(rc && rc!=300UL)sem_error("reset",rc);}
   DosReleaseMutexSem(s->lock);xk_core_retake_after_wait(dropped);return;
  }
  DosReleaseMutexSem(s->lock);
  if(!dropped)dropped=xk_core_drop_for_wait();
  rc=DosWaitEventSem(s->ready,SEM_INDEFINITE_WAIT);
  if(rc)sem_error("wait",rc);
 }
}
int xk_sem_wait_failed(void){return 0;}
void xk_sem_clear_error(void){}
#endif
