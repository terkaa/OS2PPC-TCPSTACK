/* Client Ctrl+C handling through the MetaWare C runtime.
 * XCOPY.EXE routes XCPT_SIGNAL through __Exception/_raise; installing
 * a second raw OS/2 exception handler in a client proved unstable.
 * Keep TCPSTACK's original native handler unchanged in the #else arm.
 * No stdio, file I/O or named-pipe activity in the signal callback.
 */
#ifdef XK_LOG_CLIENT
#include "XKSIG.H"
#include <signal.h>
#include <stdio.h>
#include <string.h>

static volatile sig_atomic_t quit_req = 0;
static void (*old_int)(int) = SIG_DFL;
#ifdef SIGBREAK
static void (*old_break)(int) = SIG_DFL;
static int break_installed = 0;
#endif
static void xk_client_sig(int sig)
{
 (void)sig;
 quit_req = 1;
}
int xkstop_install(XkStopCtx *ctx)
{
 if(!ctx)return -1;
 memset(ctx,0,sizeof(*ctx));
 quit_req=0;
 /* MetaWare signal() requests OS/2 signal focus itself. */
 old_int=signal(SIGINT,xk_client_sig);
 if(old_int==SIG_ERR){
  puts("XKSTOP: runtime SIGINT handler install failed");
  return -1;
 }
 ctx->installed=1;
#ifdef SIGBREAK
 old_break=signal(SIGBREAK,xk_client_sig);
 if(old_break!=SIG_ERR)break_installed=1;
#endif
 puts("XKSTOP: runtime Ctrl+C handler installed");
 return 0;
}
int xkstop_requested(void){return quit_req?1:0;}
void xkstop_restore(XkStopCtx *ctx)
{
 if(!ctx)return;
 if(ctx->installed){
  (void)signal(SIGINT,old_int);
#ifdef SIGBREAK
  if(break_installed)(void)signal(SIGBREAK,old_break);
  break_installed=0;
#endif
  ctx->installed=0;
 }
}
#else /* native TCPSTACK: preserve existing exception handler */
/* Native OS/2 PPC Ctrl+C / Ctrl+Break shutdown, no keyboard watcher.
 * Matches the registered XCPT_SIGNAL pattern observed in DISKCOPY.EXE.
 * The registration record lives in a caller MAIN THREAD stack frame.
 * Handler NEVER exits, closes descriptors, logs, allocates or locks.
 */
#include "XKSIG.H"
#include <string.h>
#include <stdio.h>
static volatile ULONG quit_req=0;
static ULONG APIENTRY xk_signal_handler(PEXCEPTIONREPORTRECORD ex,
 PEXCEPTIONREGISTRATIONRECORD reg, PCONTEXTRECORD cpu, PVOID disp)
{
 ULONG which;
 (void)reg;(void)cpu;(void)disp;
 if(!ex || ex->ExceptionNum!=XCPT_SIGNAL)return XCPT_CONTINUE_SEARCH;
 if(ex->cParameters<1)return XCPT_CONTINUE_SEARCH;
 which=ex->ExceptionInfo[0];
 if(which!=XCPT_SIGNAL_INTR && which!=XCPT_SIGNAL_BREAK)
  return XCPT_CONTINUE_SEARCH;
 quit_req=1UL;
 /* Acknowledge to OS/2; do not swallow KILLPROC or unrelated faults. */
 (void)DosAcknowledgeSignalException(which);
 return XCPT_CONTINUE_EXECUTION;
}
int xkstop_install(XkStopCtx *ctx)
{
 APIRET rc;
 if(!ctx)return -1;
 memset(ctx,0,sizeof(*ctx));
 quit_req=0UL;
 ctx->reg.ExceptionHandler=(ERR)xk_signal_handler;
 rc=DosSetExceptionHandler(&ctx->reg);
 if(rc){printf("XKSTOP: DosSetExceptionHandler rc=%lu\n",(unsigned long)rc);
  return -1;}
 ctx->installed=1;
 rc=DosSetSignalExceptionFocus(SIG_SETFOCUS,&ctx->focus_count);
 if(rc){printf("XKSTOP: DosSetSignalExceptionFocus rc=%lu\n",(unsigned long)rc);
  (void)DosUnsetExceptionHandler(&ctx->reg);ctx->installed=0;return -1;}
 ctx->focused=1;
 puts("XKSTOP: Ctrl+C or Ctrl+Break requests graceful shutdown");
 return 0;
}
int xkstop_requested(void){return quit_req?1:0;}
void xkstop_restore(XkStopCtx *ctx)
{
 if(!ctx)return;
 if(ctx->focused){
  (void)DosSetSignalExceptionFocus(SIG_UNSETFOCUS,&ctx->focus_count);
  ctx->focused=0;
 }
 if(ctx->installed){
  (void)DosUnsetExceptionHandler(&ctx->reg);
  ctx->installed=0;
 }
}

#endif /* XK_LOG_CLIENT */
