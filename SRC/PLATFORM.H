#ifndef XK_OS2PPC_NATIVE_PLATFORM_H
#define XK_OS2PPC_NATIVE_PLATFORM_H
/* Minimal compile-time platform contract. Not the final OS/2 Mach runtime. */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#ifndef XK_OS2PPC
#include <sys/types.h>
#endif
#include "XTYPE.H"
/* Explicit C89 prototypes for original x-kernel checksum and byte conversion. */
u_short ocsum(u_short *hdr, int count);
unsigned long ntohl(unsigned long n);
#ifdef XK_OS2PPC
#ifndef LITTLE
#define LITTLE 1234
#endif
#ifndef BIG
#define BIG 4321
#endif
#ifndef ENDIAN
#define ENDIAN LITTLE
#endif
#endif
#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif
typedef void *Semaphore;
/* Original ARP/TCP synchronization entry points. */
void semInit(Semaphore *sp, unsigned n);
void semWait(Semaphore *sp);
void semSignal(Semaphore *sp);
typedef int xk_int32;
typedef unsigned short xk_u_int16;
#define xAssert(x) assert(x)
#define LONG_ALIGNED(p) ((((unsigned long)(p))&3UL)==0)
#define xMalloc(n) malloc((size_t)(n))
#define xFree(p) free((p))
#define bzero(p,n) memset((p),0,(n))
#define bcopy(a,b,n) memcpy((b),(a),(n))
#define bcmp(a,b,n) memcmp((a),(b),(n))
#define xError(s) fprintf(stderr,"%s\n",(s))
#ifndef TR_ERRORS
#define TR_ERRORS 0
#endif
#define xIfTrace(a,b) if(0)
#define TR_SOFT_ERROR 0
#define xTrace0(a,b,c) ((void)0)
#define xTrace1(a,b,c,d) ((void)0)
#define xTrace2(a,b,c,d,e) ((void)0)
#define xTrace3(a,b,c,d,e,f) ((void)0)
#define xTrace4(a,b,c,d,e,f,g) ((void)0)
#define xTrace5(a,b,c,d,e,f,g,h) ((void)0)
#define xTrace6(a,b,c,d,e,f,g,h,i) ((void)0)
#endif
/* OS/2 PPC port: traces are disabled until runtime logging is available. */
#define TR_EVENTS 0
#define TR_MAJOR_EVENTS 0
#define TR_GROSS_EVENTS 0
#define TR_ALWAYS 0
#define TR_FUNCTIONAL_TRACE 0
#define TR_SOFT_ERRORS 0
#define TR_FULL_TRACE 0
#define TR_MORE_EVENTS 0
#define TR_DETAILED 0
#define TR_MAJOR_DEBUG 0
#define TR_ERRORS 0
#define xTraceP0(a,b,c) ((void)0)
#define xTraceP1(a,b,c,d) ((void)0)
#define xTraceP2(a,b,c,d,e) ((void)0)
#define xTraceP3(a,b,c,d,e,f) ((void)0)
#define xTraceP4(a,b,c,d,e,f,g) ((void)0)
#define xTraceP5(a,b,c,d,e,f,g,h) ((void)0)

#ifdef XK_OS2PPC
/* OS/2 PPC runs little-endian. No BSD sockets header required. */
#define htons(n) (unsigned short)((((unsigned short)(n)&255u)<<8)|(((unsigned short)(n)>>8)&255u))
#define ntohs(n) htons(n)
#endif
