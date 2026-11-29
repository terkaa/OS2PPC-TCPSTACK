/* Native OS/2 thread-synchronization regression test.
 * Run on real PPC or compile with a pthread-backed OS/2 API mock.
 * This is NOT a LANIO hardware test. */
#define INCL_DOSPROCESS
#define INCL_DOSSEMAPHORES
#include <os2.h>
#include <stdio.h>
#include "XKCORE.H"
#include "PLATFORM.H"
#define NTHREAD 4
#define ITER 2500
static volatile ULONG shared;
static Semaphore signal_sem;
static VOID APIENTRY increment_worker(ULONG n)
{
 ULONG i;(void)n;
 for(i=0;i<ITER;i++){
  xk_core_enter();
  shared++;
  xk_core_leave();
 }
 semSignal(&signal_sem);
}
int main(void)
{
 ULONG i,rc;
 TID tids[NTHREAD];
 if(xk_core_init())return 1;
 semInit(&signal_sem,0);
 for(i=0;i<NTHREAD;i++){
  rc=DosCreateThread(&tids[i],increment_worker,i,0,32768UL);
  if(rc){printf("GATE: create thread rc=%lu\n",rc);return 2;}
 }
 /* Explicitly exercise releasing the protocol gate before blocking. */
 xk_core_enter();
 for(i=0;i<NTHREAD;i++)semWait(&signal_sem);
 xk_core_leave();
 for(i=0;i<NTHREAD;i++)DosWaitThread(&tids[i],DCWW_WAIT);
 printf("GATE: %lu of %d increments\n",shared,NTHREAD*ITER);
 return shared==NTHREAD*ITER?0:3;
}
