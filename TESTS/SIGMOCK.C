#include <os2.h>
#include <string.h>
static PEXCEPTIONREGISTRATIONRECORD reg;
static int depth,ack;
APIRET DosSetExceptionHandler(PEXCEPTIONREGISTRATIONRECORD r)
{if(!r || reg)return 87;reg=r;return 0;}
APIRET DosUnsetExceptionHandler(PEXCEPTIONREGISTRATIONRECORD r)
{if(!r || r!=reg)return 87;reg=0;return 0;}
APIRET DosSetSignalExceptionFocus(ULONG on,ULONG *n)
{if(on)depth++;else depth--;if(depth<0)return 300;*n=(ULONG)depth;return 0;}
APIRET DosAcknowledgeSignalException(ULONG sig)
{if(sig!=XCPT_SIGNAL_INTR && sig!=XCPT_SIGNAL_BREAK)return 209;ack++;return 0;}
ULONG test_signal(ULONG type)
{EXCEPTIONREPORTRECORD r;memset(&r,0,sizeof(r));r.ExceptionNum=XCPT_SIGNAL;
 r.cParameters=1;r.ExceptionInfo[0]=type;
 if(!reg || !reg->ExceptionHandler)return XCPT_CONTINUE_SEARCH;
 return reg->ExceptionHandler(&r,reg,0,0);}
int test_focus_count(void){return depth;}
int test_ack_count(void){return ack;}
