/* OS/2 PPC native timer worker for x-kernel's event API.
 * Monotonic within wrap-safe +/- 2^31 milliseconds; microsecond API rounds up.
 * The timer worker runs callbacks in its own thread. Protocol locking must be
 * completed before this is used with live concurrent TCP traffic. */
#define INCL_DOSPROCESS
#define INCL_DOSSEMAPHORES
#define INCL_DOSSYSINFO
#include <os2.h>
#ifndef QSV_MS_COUNT
#define QSV_MS_COUNT 14UL
#endif
#include <stdio.h>
#include "XKLOG.H"
#include <stdlib.h>
#include <string.h>
#include "XKERNEL.H"
#include "XKCORE.H"
#ifdef XK_OS2_NATIVE_THREADS
static HMTX timer_lock;
static HEV timer_wake;
static TID timer_tid;
static int timer_started=0,timer_stopping=0;
static Event timer_head=0;
static ULONG clock_ms(void){ULONG v=0;ULONG rc=DosQuerySysInfo(QSV_MS_COUNT,QSV_MS_COUNT,&v,sizeof(v));if(rc){printf("OS2 timer clock error %lu\n",rc);abort();}return v;}
static void lock_timer(void){if(DosRequestMutexSem(timer_lock,SEM_INDEFINITE_WAIT))abort();}
static void unlock_timer(void){DosReleaseMutexSem(timer_lock);}
static void unlink_event(Event e){if(e->prev)e->prev->next=e->next;else timer_head=e->next;if(e->next)e->next->prev=e->prev;e->next=e->prev=0;}
static VOID APIENTRY timer_thread(ULONG arg){
 Event e,cur,best; ULONG now,delay,posts; LONG diff;
 (void)arg;
 for(;;){
  lock_timer();
  if(timer_stopping){unlock_timer();break;}
  /* Reset inside lock so a concurrent schedule cannot lose the wakeup. */
  DosResetEventSem(timer_wake,&posts);
  now=clock_ms();best=0;delay=SEM_INDEFINITE_WAIT;
  for(cur=timer_head;cur;cur=cur->next){
   if(cur->state==E_FINISHED){best=cur;break;}
   diff=(LONG)((ULONG)cur->deltat-now);
   if(diff<=0){best=cur;break;}
   if((ULONG)diff<delay)delay=(ULONG)diff;
  }
  if(best){
   unlink_event(best);
   if(best->state==E_FINISHED){
    if(best->flags&1u)free(best);
    unlock_timer();continue;
   }
   best->state=E_RUNNING;
   unlock_timer();
   xk_core_enter();
   best->func(best,best->arg);
   xk_core_leave();
   lock_timer();
   best->state=E_FINISHED;
   e=best;
   if(e->flags&1u)free(e);
   unlock_timer();continue;
  }
  unlock_timer();
  DosWaitEventSem(timer_wake,delay);
 }
}
static void timer_init(void){ULONG rc;
 if(timer_started || timer_stopping)return;
 rc=DosCreateMutexSem((PSZ)0,&timer_lock,0,0);if(rc)abort();
 rc=DosCreateEventSem((PSZ)0,&timer_wake,0,0);if(rc)abort();
 rc=DosCreateThread(&timer_tid,timer_thread,0,0,32768UL);if(rc){printf("OS2 timer thread failed %lu\n",rc);abort();}
 timer_started=1;
}
Event evSchedule(EvFunc f,void *arg,unsigned usec){
 Event e;ULONG ms;
 if(timer_stopping)return 0;
 e=(Event)malloc(sizeof(*e));
 if(!e)return 0;
 timer_init();
 memset(e,0,sizeof(*e));
 ms=((ULONG)usec/1000UL)+(((ULONG)usec%1000UL)!=0UL);
 e->deltat=(unsigned)(clock_ms()+ms);e->func=f;e->arg=arg;e->state=E_SCHEDULED;
 lock_timer();e->next=timer_head;if(timer_head)timer_head->prev=e;timer_head=e;
 DosPostEventSem(timer_wake);unlock_timer();return e;
}
void evDetach(Event e){if(!e)return;lock_timer();if(e->state==E_FINISHED && !e->next && !e->prev && timer_head!=e){free(e);}else e->flags|=1u;unlock_timer();}
EvCancelReturn evCancel(Event e){EvCancelReturn result;
 if(!e)return EVENT_FINISHED;
 lock_timer();
 if(e->state==E_FINISHED)result=EVENT_FINISHED;
 else if(e->state==E_RUNNING)result=EVENT_RUNNING;
 else{e->state=E_FINISHED;result=EVENT_CANCELLED;DosPostEventSem(timer_wake);}
 unlock_timer();return result;
}
int evIsCancelled(Event e){int r;if(!e)return 0;lock_timer();r=e->state==E_FINISHED;unlock_timer();return r;}
void xk_timer_stop(void)
{
 ULONG rc;
 if(!timer_started)return;
 lock_timer();timer_stopping=1;
 (void)DosPostEventSem(timer_wake);unlock_timer();
 rc=DosWaitThread(&timer_tid,DCWW_WAIT);
 printf("XKSTOP: timer worker join rc=%lu\n",rc);fflush(stdout);
 if(!rc){
  (void)DosCloseEventSem(timer_wake);
  (void)DosCloseMutexSem(timer_lock);
  timer_started=0;
 }
}
/* Offline-only virtual-time functions are intentionally inert in native mode. */
void xk_event_advance(unsigned us){(void)us;}
int xk_event_run(unsigned n){(void)n;return 0;}
int xk_event_pending(void){Event e;int n=0;if(!timer_started)return 0;lock_timer();for(e=timer_head;e;e=e->next)if(e->state==E_SCHEDULED)n++;unlock_timer();return n;}
#endif
