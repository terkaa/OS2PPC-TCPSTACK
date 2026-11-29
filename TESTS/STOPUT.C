/* Simulates the OS/2 exception callback; no POSIX SIGINT emulation. */
#include <stdio.h>
#include "XKSIG.H"
int main(void)
{
 XkStopCtx ctx;
 if(xkstop_install(&ctx))return 1;
 if(xkstop_requested() || test_focus_count()!=1)return 2;
 if(test_signal(XCPT_SIGNAL_KILLPROC)!=XCPT_CONTINUE_SEARCH)return 3;
 if(xkstop_requested() || test_ack_count()!=0)return 4;
 if(test_signal(XCPT_SIGNAL_INTR)!=XCPT_CONTINUE_EXECUTION)return 5;
 if(!xkstop_requested() || test_ack_count()!=1)return 6;
 xkstop_restore(&ctx);
 if(test_focus_count()!=0)return 7;
 if(xkstop_install(&ctx))return 8;
 if(xkstop_requested())return 9;
 if(test_signal(XCPT_SIGNAL_BREAK)!=XCPT_CONTINUE_EXECUTION)return 10;
 if(!xkstop_requested() || test_ack_count()!=2)return 11;
 xkstop_restore(&ctx);
 if(test_focus_count()!=0)return 12;
 puts("PASS: Ctrl+C/Break acknowledged; killproc ignored; focus and record cleaned");
 return 0;
}
