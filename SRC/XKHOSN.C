/* XKHOST native-only fallback for OS/2 PowerPC (XKHOST38).
 * The original XKHOST.C also contains the host-only event scheduler.
 * This translation unit exports the exact same native runtime functions
 * and excludes the offline scheduler and its global state.
 * No source modifications to x-kernel protocol units required. */
#ifndef XK_OS2_NATIVE_THREADS
#error Native XKHOST fallback requires XK_OS2_NATIVE_THREADS
#endif
#define INCL_DOSPROCESS
#include <os2.h>
#include "XKERNEL.H"
#include "XKCORE.H"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void Kabort(char *s) { fprintf(stderr,"x-kernel abort: %s\n",s); abort(); }
void Delay(int t) {
#ifdef XK_OS2_NATIVE_THREADS
 int dropped=xk_core_drop_for_wait();
 if(t>0)DosSleep((ULONG)t);
 xk_core_retake_after_wait(dropped);
#else
 (void)t; /* no blocking in host offline tests */
#endif
}
int protTblGetId(char *s) {
    if(!strcmp(s,"null")) return 1;
    if(!strcmp(s,"driver")) return 2;
    if(!strcmp(s,"eth")) return 3;
    if(!strcmp(s,"ipv4")) return 4;
    if(!strcmp(s,"arp")) return 5;
    if(!strcmp(s,"udp")) return 6;
    if(!strcmp(s,"tcp")) return 7;
    if(!strcmp(s,"icmp")) return 8;
    if(!strcmp(s,"rarp")) return 9;
    if(!strcmp(s,"vnet")) return 10;
    if(!strcmp(s,"ip")) return 11;
    return -1;
}
int relProtNum(XObj upper, XObj lower) {
    if (!strcmp(lower->name,"eth")) {
      if (!strcmp(upper->name,"ip") || !strcmp(upper->name,"ipv4")) return 0x0800;
      if (!strcmp(upper->name,"arp")) return 0x0806;
      if (!strcmp(upper->name,"rarp")) return 0x8035;
    }
    if (!strcmp(lower->name,"ip")) {
      if (!strcmp(upper->name,"icmp")) return 1;
      if (!strcmp(upper->name,"tcp")) return 6;
      if (!strcmp(upper->name,"udp")) return 17;
    }
    if (!strcmp(upper->name,"ipv4")) return 0x0800;
    if (!strcmp(upper->name,"arp")) return 0x0806;
    return -1;
}

/* PPC little-endian network byte order. Export real symbols for all protocol units. */
#ifdef htonl
#undef htonl
#endif
#ifdef ntohl
#undef ntohl
#endif
unsigned long xk_htonl(unsigned long n)
{
 return ((n & 0x000000ffUL) << 24) | ((n & 0x0000ff00UL) << 8) |
        ((n & 0x00ff0000UL) >> 8) | ((n & 0xff000000UL) >> 24);
}
unsigned long htonl(unsigned long n) { return xk_htonl(n); }
unsigned long ntohl(unsigned long n) { return xk_htonl(n); }
