/* Synthetic-peer serialization regression, NOT an x-kernel TCP handshake. */
#include "XKERNEL.H"
#include "ETH.H"
#include "ETH_I.H"
#include <string.h>
#include <stdio.h>
extern void xk_peer_attach(XObj,XObj);
extern void xk_peer_transmit(Msg *);
extern int xk_peer_result(void);
extern void xk_event_advance(unsigned);
extern int xk_event_run(unsigned);
static int received;
static void semaphore_release(Event e,void *arg){(void)e;semSignal((Semaphore *)arg);}
static int schedule_test(void){
 Semaphore sem;Event ev;
 extern int xk_sem_wait_failed(void);
 extern void xk_sem_clear_error(void);
 semInit(&sem,0);xk_sem_clear_error();
 ev=evSchedule(semaphore_release,&sem,3000);evDetach(ev);
 semWait(&sem);
 if(xk_sem_wait_failed()){puts("FAIL scheduled semaphore release");return 1;}
 puts("PASS event-driven semaphore resumes after scheduled callback");
 return 0;
}

static unsigned long r32(const unsigned char *p){return ((unsigned long)p[0]<<24)|((unsigned long)p[1]<<16)|((unsigned long)p[2]<<8)|p[3];}
static void w16(unsigned char *p,unsigned n){p[0]=(unsigned char)(n>>8);p[1]=(unsigned char)n;}
static void w32(unsigned char *p,unsigned long n){p[0]=(unsigned char)(n>>24);p[1]=(unsigned char)(n>>16);p[2]=(unsigned char)(n>>8);p[3]=(unsigned char)n;}
static xkern_return_t received_reply(XObj a,XObj b,Msg *m){
 unsigned char p[48];(void)a;(void)b;
 if(msgLen(m)!=40)return XK_FAILURE;
 msg2buf(m,(char *)p);
 if(p[0]==0x45 && p[9]==6 && p[33]==0x12 && r32(p+24)==0x12345678UL && r32(p+28)==0xabcdef02UL && p[12]==10 && p[15]==3)received++;
 return XK_SUCCESS;
}
int xk_peer_unit(void){
 XObj eth,drv;Msg m;ETHhdr h;
 unsigned char p[40];ETHhost src={0x1100,0x3322,0x5544},dst={0x7766,0x9988,0xbbaa};
 if(!msgInit())return 1;upiInit();
 eth=xCreateProtl(0,"eth","",0,0,0);drv=xCreateProtl(0,"driver","",0,0,0);
 if(!xIsProtocol(eth)||!xIsProtocol(drv))return 2;
 eth->demux=received_reply;xk_peer_attach(eth,drv);
 memset(p,0,sizeof(p));p[0]=0x45;p[9]=6;w16(p+2,40);
 p[12]=10;p[15]=2;p[16]=10;p[19]=3;
 w16(p+20,40000);w16(p+22,8080);w32(p+24,0xabcdef01UL);
 p[32]=0x05;p[33]=0x02;
 memset(&h,0,sizeof(h));h.src=src;h.dst=dst;h.type=htons(0x0800);
 msgConstructBuffer(&m,(char *)p,40);msgSetAttr(&m,0,&h,sizeof(h));
 xk_peer_transmit(&m);msgDestroy(&m);
 xk_event_advance(1000);xk_event_run(4);
 if(received!=1){puts("FAIL synthetic peer SYN-ACK serializer");return 3;}
 /* Simulate a packet produced by a TCP client; no state-machine claim. */
 p[33]=0x10;w32(p+28,0x12345679UL);
 msgConstructBuffer(&m,(char *)p,40);msgSetAttr(&m,0,&h,sizeof(h));
 xk_peer_transmit(&m);msgDestroy(&m);
 if(!xk_peer_result()){puts("FAIL synthetic peer ACK recognizer");return 4;}
 puts("PASS synthetic peer packet serializer and ACK recognizer (not TCP state-machine validation)");
 return schedule_test();
}
