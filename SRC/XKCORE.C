/* OS/2 PPC serial protocol entry gate.  No access to internal x-kernel
 * maps/sessions from the raw Ethernet reader thread. */
#define INCL_DOSPROCESS
#define INCL_DOSSEMAPHORES
#include <os2.h>
#include <stdio.h>
#include "XKLOG.H"
#include <stdlib.h>
#include "XKCORE.H"
#include "XKDIAG.H"
#ifdef XK_OS2_NATIVE_THREADS
static HMTX gate;
static int gate_ready=0;
static ULONG gate_owner=0;
static ULONG this_tid(void)
{
 PTIB tib=0; PPIB pib=0;
 if(DosGetInfoBlocks(&tib,&pib) || !tib || !tib->tib_ptib2)abort();
 return tib->tib_ptib2->tib2_ultid;
}
int xk_core_init(void)
{
 ULONG rc;
 if(gate_ready){XDBG("G00","core mutex already initialized");return 0;}
 XDBG("G01","before DosCreateMutexSem core");
 rc=DosCreateMutexSem((PSZ)0,&gate,0,0);
 XDBGRC("G02","DosCreateMutexSem core returned",rc);
 if(rc){printf("XKCORE: mutex create failed %lu\n",rc);return (int)rc;}
 gate_ready=1;XDBG("G03","core mutex ready");return 0;
}
void xk_core_enter(void)
{
 if(!gate_ready && xk_core_init())abort();
 if(DosRequestMutexSem(gate,SEM_INDEFINITE_WAIT))abort();
 gate_owner=this_tid();
}
void xk_core_leave(void)
{
 if(!gate_ready || gate_owner!=this_tid())abort();
 gate_owner=0;
 if(DosReleaseMutexSem(gate))abort();
}
int xk_core_drop_for_wait(void)
{
 if(!gate_ready || gate_owner!=this_tid())return 0;
 xk_core_leave();return 1;
}
void xk_core_retake_after_wait(int dropped)
{
 if(dropped)xk_core_enter();
}
#else
int xk_core_init(void){return 0;}
void xk_core_enter(void){}
void xk_core_leave(void){}
int xk_core_drop_for_wait(void){return 0;}
void xk_core_retake_after_wait(int dropped){(void)dropped;}
#endif
