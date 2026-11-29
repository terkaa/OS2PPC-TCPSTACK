/* Offline synthetic Ethernet peer for the original x-kernel IPv4/TCP path.
 * No hardware access, no replacement implementation of TCP.
 * This module only creates a peer SYN-ACK and checks outgoing ACK. */
#include "XKERNEL.H"
#include "ETH.H"
#include "ETH_I.H"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
static XObj graph_eth,graph_driver;
static ETHhost graph_local={0x1100,0x3322,0x5544};
static ETHhost graph_remote={0x7766,0x9988,0xbbaa};
static int saw_syn,saw_ack,saw_synack,checksum_reject;
static unsigned char pending[60];
static unsigned short read16(const unsigned char *p){return (unsigned short)(((unsigned)p[0]<<8)|p[1]);}
static unsigned long read32(const unsigned char *p){return ((unsigned long)p[0]<<24)|((unsigned long)p[1]<<16)|((unsigned long)p[2]<<8)|p[3];}
static void put16(unsigned char *p,unsigned x){p[0]=(unsigned char)(x>>8);p[1]=(unsigned char)x;}
static void put32(unsigned char *p,unsigned long x){p[0]=(unsigned char)(x>>24);p[1]=(unsigned char)(x>>16);p[2]=(unsigned char)(x>>8);p[3]=(unsigned char)x;}
static unsigned long addbytes(unsigned long sum,const unsigned char *p,unsigned n){
 unsigned i;for(i=0;i+1<n;i+=2)sum+=read16(p+i);if(i<n)sum+=((unsigned long)p[i])<<8;return sum;
}
static unsigned short finishsum(unsigned long n){while(n>>16)n=(n&0xffffu)+(n>>16);return (unsigned short)(~n);}
static unsigned short checksum(const unsigned char *p,unsigned n){return finishsum(addbytes(0,p,n));}
static unsigned short tcpsum(const unsigned char *ip,const unsigned char *tcp,unsigned n){
 unsigned long s=0;s=addbytes(s,ip+12,8);s+=6;s+=n;s=addbytes(s,tcp,n);return finishsum(s);
}
static void peer_reply(Event e,void *arg){
 Msg m;ETHhdr hdr;(void)e;(void)arg;
 msgConstructBuffer(&m,(char*)pending,40);
 memset(&hdr,0,sizeof(hdr));hdr.src=graph_remote;hdr.dst=graph_local;hdr.type=htons(0x0800);
 msgSetAttr(&m,0,&hdr,sizeof(hdr));
 ++saw_synack;
 graph_eth->demux(graph_eth,graph_driver,&m);
}
void xk_peer_attach(XObj eth,XObj driver){graph_eth=eth;graph_driver=driver;saw_syn=saw_ack=saw_synack=checksum_reject=0;}
void xk_peer_transmit(Msg *m){
 unsigned char p[1600];unsigned n=(unsigned)msgLen(m),ihl;
 ETHhdr *h=(ETHhdr*)msgGetAttr(m,0);Event ev;
 if(n<40 || n>sizeof(p) || !h || ntohs(h->type)!=0x0800)return;
 msg2buf(m,(char*)p);ihl=(p[0]&15u)*4u;
 if((p[0]>>4)!=4 || ihl<20 || n<ihl+20 || p[9]!=6)return;
 if((p[ihl+13]&0x02)!=0 && (p[ihl+13]&0x10)==0){
   saw_syn++;
   printf("PEER: observed original TCP SYN, source port %u, destination %u\n",read16(p+ihl),read16(p+ihl+2));
   memset(pending,0,40);
   pending[0]=0x45;pending[8]=64;pending[9]=6;put16(pending+2,40);
   memcpy(pending+12,p+16,4);memcpy(pending+16,p+12,4);
   put16(pending+10,checksum(pending,20));
   put16(pending+20,read16(p+ihl+2));put16(pending+22,read16(p+ihl));
   put32(pending+24,0x12345678UL);put32(pending+28,read32(p+ihl+4)+1);
   pending[32]=0x05;pending[33]=0x12;put16(pending+34,8192);
   put16(pending+36,tcpsum(pending,pending+20,20));
   if(tcpsum(pending,pending+20,20)!=0)checksum_reject++;
   ev=evSchedule(peer_reply,0,1000);evDetach(ev);
 } else if((p[ihl+13]&0x10)!=0 && read32(p+ihl+8)==0x12345679UL && read16(p+ihl+2)==8080){
   saw_ack++;
   printf("PEER: observed original TCP ACK, acknowledgement=%lu\n",read32(p+ihl+8));
 }
}
int xk_peer_result(void){
 printf("PEER: SYN=%d SYN-ACK injected=%d ACK=%d checksum failures=%d\n",saw_syn,saw_synack,saw_ack,checksum_reject);
 return saw_syn>=1 && saw_synack>=1 && saw_ack>=1 && !checksum_reject;
}
