#ifndef XKDIAG_H
#define XKDIAG_H
/* Diagnostic-only. Each marker flushes before invoking a risky API.
 * No clock, no unverified OS/2 imports, no buffering assumptions. */
#include <stdio.h>
#define XDBG(n,s) do { printf("XDBG %s %s\n",n,s); fflush(stdout); } while(0)
#define XDBGRC(n,s,v) do { printf("XDBG %s %s rc=%ld\n",n,s,(long)(v)); fflush(stdout); } while(0)
#endif
