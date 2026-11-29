/* Native OS/2 thread, mutex, event, and clock verification.
 * This is deliberately isolated from the virtual-clock x-kernel harness.
 * Compiled only with XK_OS2_NATIVE_THREADS; uses the released OS/2 API.
 */
#define INCL_DOSPROCESS
#define INCL_DOSSEMAPHORES
#define INCL_DOSSYSINFO
#include <os2.h>
#ifndef QSV_MS_COUNT
#define QSV_MS_COUNT 14UL
#endif
#include <stdio.h>
#include "XKOS2RT.H"
#include "XKERNEL.H"

#define XK_RT_STACK 32768UL
#define XK_RT_TIMEOUT 5000UL
#define XK_RT_ITERATIONS 1000UL

typedef struct {
 HMTX mutex;
 HEV event;
 ULONG count;
 ULONG worker_rc;
 ULONG done;
} XKRTState;
static XKRTState rt;

static VOID APIENTRY xk_rt_worker(ULONG arg)
{
 ULONG i,rc;
 (void)arg;
 for(i=0;i<XK_RT_ITERATIONS;i++) {
  rc=DosRequestMutexSem(rt.mutex,XK_RT_TIMEOUT);
  if(rc){rt.worker_rc=rc;break;}
  rt.count++;
  DosReleaseMutexSem(rt.mutex);
 }
 rt.done=1;
 DosPostEventSem(rt.event);
}

static void xk_rt_timer_callback(Event e,void *arg)
{
 Semaphore *sem=(Semaphore *)arg;
 (void)e;
 semSignal(sem);
}

int xk_os2_thread_test(void)
{
 ULONG rc,posts=0,now1=0,now2=0,waitrc=0;
 Semaphore ticksem;Event tickevent;
 TID tid=0;
 rt.count=0;rt.done=0;rt.worker_rc=0;
 rc=DosCreateMutexSem((PSZ)0,&rt.mutex,0,0);
 if(rc){printf("OS2RT: create mutex failed rc=%lu\n",rc);return 1;}
 rc=DosCreateEventSem((PSZ)0,&rt.event,0,0);
 if(rc){printf("OS2RT: create event failed rc=%lu\n",rc);DosCloseMutexSem(rt.mutex);return 1;}
 rc=DosQuerySysInfo(QSV_MS_COUNT,QSV_MS_COUNT,&now1,sizeof(now1));
 if(rc){printf("OS2RT: clock failed rc=%lu\n",rc);goto fail;}
 rc=DosCreateThread(&tid,xk_rt_worker,0,0,XK_RT_STACK);
 if(rc){printf("OS2RT: create thread failed rc=%lu\n",rc);goto fail;}
 waitrc=DosWaitEventSem(rt.event,XK_RT_TIMEOUT);
 if(waitrc){printf("OS2RT: event wait failed rc=%lu\n",waitrc);goto fail_thread;}
 rc=DosResetEventSem(rt.event,&posts);
 if(rc){printf("OS2RT: reset event failed rc=%lu\n",rc);goto fail_thread;}
 rc=DosQuerySysInfo(QSV_MS_COUNT,QSV_MS_COUNT,&now2,sizeof(now2));
 if(rc){printf("OS2RT: clock recheck failed rc=%lu\n",rc);goto fail_thread;}
 if(!rt.done || rt.worker_rc || rt.count!=XK_RT_ITERATIONS){
  printf("OS2RT: worker status=%lu count=%lu expected=%lu\n",rt.worker_rc,rt.count,XK_RT_ITERATIONS);
  goto fail_thread;
 }
 /* The worker has signalled completion and must be joined before closing handles. */
 rc=DosWaitThread(&tid,DCWW_WAIT);
 if(rc){printf("OS2RT: join failed rc=%lu\n",rc);goto fail;}
 printf("OS2RT: PASS threads=1 mutex increments=%lu event posts=%lu clock elapsed=%lu ms\n",
        rt.count,posts,(ULONG)(now2-now1));
 /* Exercise the real timer thread and the x-kernel blocking semaphore API. */
 semInit(&ticksem,0);
 tickevent=evSchedule(xk_rt_timer_callback,&ticksem,30000u);
 if(!tickevent){puts("OS2RT: timer allocation failed");goto fail;}
 semWait(&ticksem);
 evDetach(tickevent);
 puts("OS2RT: PASS timer callback woke native blocking semaphore");
 DosCloseEventSem(rt.event);DosCloseMutexSem(rt.mutex);return 0;
fail_thread:
 /* Avoid closing handles while the worker could still be using them. */
 if(rt.done)DosWaitThread(&tid,DCWW_WAIT);
 else { puts("OS2RT: worker may still be running; handles not closed");return 1; }
fail:
 DosCloseEventSem(rt.event);DosCloseMutexSem(rt.mutex);return 1;
}
