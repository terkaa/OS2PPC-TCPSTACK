/* x-kernel 3.2 OS/2 PPC bootstrap platform services.
 * Cooperative events ONLY. Not safe for concurrent packet threads. */
#ifdef XK_OS2_NATIVE_THREADS
#define INCL_DOSPROCESS
#include <os2.h>
#endif
#include "XKERNEL.H"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef XK_OS2_NATIVE_THREADS
#include "XKCORE.H"
#endif

static struct Event *queued_head = 0, *queued_tail = 0;
static unsigned long virtual_us = 0;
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
#ifndef XK_OS2_NATIVE_THREADS
Event evSchedule(EvFunc f, void *arg, unsigned usec) {
    Event e=(Event)malloc(sizeof(*e));
    if(!e) return 0;
    memset(e,0,sizeof(*e)); e->func=f; e->arg=arg; e->deltat=(unsigned)(virtual_us+usec); e->state=E_SCHEDULED;
    if(queued_tail) queued_tail->next=e; else queued_head=e;
    e->prev=queued_tail; queued_tail=e;
    return e;
}
void evDetach(Event e) {
 if(!e)return;
 if(e->state==E_FINISHED && !e->next && !e->prev && queued_head!=e){free(e);return;}
 e->flags|=1u;
}
EvCancelReturn evCancel(Event e) { if(!e) return EVENT_FINISHED; if(e->state==E_FINISHED) return EVENT_FINISHED; if(e->state==E_RUNNING) return EVENT_RUNNING; e->state=E_FINISHED; return EVENT_CANCELLED; }
int evIsCancelled(Event e) { return e && e->state==E_FINISHED; }
/* The scheduler is deterministic and single-threaded. No device timer is used. */
void xk_event_advance(unsigned us) {virtual_us += us;}
int xk_event_run(unsigned limit) {
    unsigned n=0; struct Event *cur,*best,*prev;
    while(n<limit) {
        best=0;
        for(cur=queued_head;cur;cur=cur->next)
            if(cur->state == E_FINISHED || (cur->state==E_SCHEDULED && cur->deltat <= virtual_us)) {
                if(!best || cur->state==E_FINISHED || (best->state != E_FINISHED && cur->deltat < best->deltat)) best=cur;
            }
        if(!best)break;
        prev=best->prev;
        if(prev)prev->next=best->next; else queued_head=best->next;
        if(best->next)best->next->prev=prev;else queued_tail=prev;
        best->next=best->prev=0;
        if(best->state==E_SCHEDULED){
            best->state=E_RUNNING;
            best->func(best,best->arg);
            best->state=E_FINISHED;
        }
        if(best->flags&1u)free(best);
        n++;
    }
    return (int)n;
}
int xk_event_pending(void) {
    struct Event *e;int n=0;
    for(e=queued_head;e;e=e->next)if(e->state==E_SCHEDULED)n++;
    return n;
}

#endif /* offline event scheduler */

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
