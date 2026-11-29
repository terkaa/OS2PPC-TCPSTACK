#ifndef XKSIG_H
#define XKSIG_H
/* Include before any other header which could include <os2.h>. */
#ifndef INCL_DOSPROCESS
#define INCL_DOSPROCESS
#endif
#ifndef INCL_DOSEXCEPTIONS
#define INCL_DOSEXCEPTIONS
#endif
#include <os2.h>
#include "XKSTOP.H"
struct XkStopCtx {
 EXCEPTIONREGISTRATIONRECORD reg;
 ULONG focus_count;
 int installed;
 int focused;
};
#endif
