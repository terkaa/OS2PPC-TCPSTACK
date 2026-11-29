/* Host-only LANIO mock: ARP request, ICMP echo, inbound TCP SYN.
   Intentionally not linked by FULL.MAK (uses real LANRPC.C). */
#include "LANRPC.H"
#include <stdio.h>
#include <string.h>
bridge_word ns_root_dir=0;
static int step,writes,arpReplies,icmpReplies,tcpSynacks;
static unsigned short rd16(const unsigned char *p){return (unsigned short)((p[0]<<8)|p[1]);}
static void wr16(unsigned char *p,unsigned n){p[0]=(unsigned char)(n>>8);p[1]=(unsigned char)n;}
static void wr32(unsigned char *p,unsigned long n){p[0]=(unsigned char)(n>>24);p[1]=(unsigned char)(n>>16);p[2]=(unsigned char)(n>>8);p[3]=(unsigned char)n;}
static unsigned long add(unsigned long s,const unsigned char *p,unsigned n){unsigned i;for(i=0;i+1<n;i+=2)s+=rd16(p+i);if(i<n)s+=(unsigned long)p[i]<<8;return s;}
static unsigned short ck(unsigned long s){while(s>>16)s=(s&0xffff)+(s>>16);return (unsigned short)~s;}
int bridge_resolve_lan(const char *d,bridge_word *p){(void)d;*p=42;return 0;}
int bridge_open_device(bridge_word d,bridge_word *p){(void)d;*p=43;return 0;}
int bridge_close_device(bridge_word d){(void)d;return 0;}
int bridge_getinfo(bridge_word p,bridge_word o[4]){(void)p;memset(o,0,4*sizeof(bridge_word));return 0;}
int lan_write(bridge_word p,const void *f,bridge_word n){const unsigned char *b=(const unsigned char*)f;(void)p;
 printf("MOCK LAN TX: #%d len=%lu ethertype=%02x%02x\n",++writes,(unsigned long)n,b[12],b[13]);
 if(n>=42 && b[12]==8 && b[13]==6 && b[20]==0 && b[21]==2)arpReplies++;
 if(n>=54 && b[12]==8 && b[13]==0){
   unsigned ihl=(b[14]&15u)*4u;
   if(b[23]==1 && b[14+ihl]==0)icmpReplies++;
   if(b[23]==6 && (b[14+ihl+13]&0x12)==0x12)tcpSynacks++;
 }
 return 0;
}
int lan_read(bridge_word p,void *v,bridge_word c,bridge_word *n){
 unsigned char *b=(unsigned char*)v,*ip=b+14,*payload=b+34;
 (void)p;(void)c;memset(b,0,4096);
 memset(b,0xff,6);b[6]=0x66;b[7]=0x77;b[8]=0x88;b[9]=0x99;b[10]=0xaa;b[11]=0xbb;
 if(step==0){
   /* ARP who-has 10.0.0.2? */
   b[12]=8;b[13]=6;b[14]=0;b[15]=1;b[16]=8;b[17]=0;b[18]=6;b[19]=4;b[20]=0;b[21]=1;
   memcpy(b+22,b+6,6);b[28]=10;b[31]=3;b[38]=10;b[41]=2;*n=60;
 }else if(step==1 || step==2){
   b[12]=8;b[13]=0;ip[0]=0x45;ip[8]=64;ip[9]=step==1?1:6;
   ip[12]=10;ip[15]=3;ip[16]=10;ip[19]=2;
   if(step==1){
     wr16(ip+2,28);payload[0]=8;payload[1]=0;wr16(payload+4,1234);wr16(payload+6,1);
     wr16(payload+2,ck(add(0,payload,8)));*n=42;
   }else{
     wr16(ip+2,40);wr16(payload,50000);wr16(payload+2,8080);wr32(payload+4,0x43210000UL);
     payload[12]=0x05;payload[13]=0x02;wr16(payload+14,8192);
     {unsigned long s=0;s=add(s,ip+12,8);s+=6;s+=20;s=add(s,payload,20);wr16(payload+16,ck(s));}
     *n=60;
   }
   wr16(ip+10,ck(add(0,ip,20)));
 }else{
   b[12]=0x88;b[13]=0xb5;*n=60;
 }
 step++;return 0;
}
int xk_live_mock_verify(void){
 printf("LIVE MOCK: ARP replies=%d, ICMP replies=%d, TCP SYNACKs=%d\n",arpReplies,icmpReplies,tcpSynacks);
 return arpReplies>=1 && icmpReplies>=1 && tcpSynacks>=1;
}
