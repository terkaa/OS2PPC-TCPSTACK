/* Host-only wire peer: two independently established TCP sessions.  The
 * production Arizona TCP/IP graph handles every segment.  No fake xOpen(). */
#include "LANRPC.H"
#include <stdio.h>
#include <string.h>
bridge_word ns_root_dir=0;
#define PEERS 2
#define BASEPORT 50000
static int step=0, txcount=0, synacks[PEERS], dataacks[PEERS], fins[PEERS];
static unsigned long isn[PEERS], ourseq[PEERS]={0x43210000UL,0x43220000UL};
static int saw_echo[PEERS], bad_wire[PEERS], ack_data[PEERS], ack_fin[PEERS];
static unsigned short rd16(const unsigned char *p){return (unsigned short)((p[0]<<8)|p[1]);}
static unsigned long rd32(const unsigned char *p){return ((unsigned long)p[0]<<24)|((unsigned long)p[1]<<16)|((unsigned long)p[2]<<8)|p[3];}
static void wr16(unsigned char *p,unsigned n){p[0]=(unsigned char)(n>>8);p[1]=(unsigned char)n;}
static void wr32(unsigned char *p,unsigned long n){p[0]=(unsigned char)(n>>24);p[1]=(unsigned char)(n>>16);p[2]=(unsigned char)(n>>8);p[3]=(unsigned char)n;}
static unsigned long add(unsigned long s,const unsigned char *p,unsigned n){unsigned i;for(i=0;i+1<n;i+=2)s+=rd16(p+i);if(i<n)s+=(unsigned long)p[i]<<8;return s;}
static unsigned short ck(unsigned long s){while(s>>16)s=(s&0xffff)+(s>>16);return (unsigned short)~s;}
int bridge_resolve_lan(const char *d,bridge_word *p){(void)d;*p=42;return 0;}
int bridge_open_device(bridge_word d,bridge_word *p){(void)d;*p=43;return 0;}
int bridge_close_device(bridge_word d){(void)d;return 0;}
int bridge_getinfo(bridge_word p,bridge_word o[4]){(void)p;memset(o,0,4*sizeof(bridge_word));return 0;}
int lan_write(bridge_word p,const void *f,bridge_word n){
 const unsigned char *b=(const unsigned char*)f;const unsigned char *ip=b+14;const unsigned char *t;unsigned ihl,port,idx,flags,size;
 (void)p;txcount++;
 if(n<54 || b[12]!=8 || b[13]!=0 || ip[9]!=6)return 0;
 ihl=(ip[0]&15u)*4;t=ip+ihl;port=rd16(t+2);flags=t[13];
 if(port<BASEPORT || port>=BASEPORT+PEERS)return 0;
 idx=port-BASEPORT;
 size=(unsigned)rd16(ip+2)-ihl-(unsigned)((t[12]>>4)*4);
 printf("WIRE TX peer=%u flags=%02x len=%u seq=%08lx ack=%08lx\n",idx,flags,size,rd32(t+4),rd32(t+8));
 if((flags&0x12)==0x12){synacks[idx]++;isn[idx]=rd32(t+4);}
 if((flags&0x10) && !(flags&0x02))dataacks[idx]++;
 if(flags&0x01)fins[idx]++;
 if(size>0){
  saw_echo[idx]++;
  if(size!=5 || memcmp(t+(t[12]>>4)*4,"HELLO",5))bad_wire[idx]++;
 }
 if(rd32(t+8)==ourseq[idx]+6)ack_data[idx]++;
 if(rd32(t+8)==ourseq[idx]+7)ack_fin[idx]++;
 return 0;
}
static void fill_packet(unsigned char *b,unsigned *n,int peer,int kind){
 unsigned char *ip=b+14,*t=ip+20;unsigned datalen=kind==2?5:0;unsigned flags=kind==0?0x02:kind==3?0x11:kind==2?0x18:0x10;
 unsigned long seq=ourseq[peer]+(kind>=2?1:0)+(kind==3?5:0);
 unsigned long ack=(kind==0)?0:(isn[peer]+1);
 unsigned long s=0;
 memset(b,0,256);
 b[0]=0x00;b[1]=0x11;b[2]=0x22;b[3]=0x33;b[4]=0x44;b[5]=0x55;
 b[6]=0x66;b[7]=0x77;b[8]=0x88;b[9]=0x99;b[10]=0xaa;b[11]=0xbb;
 b[12]=8;b[13]=0;
 ip[0]=0x45;ip[8]=64;ip[9]=6;wr16(ip+2,40+datalen);
 ip[12]=10;ip[15]=3;ip[16]=10;ip[19]=2;
 wr16(t,BASEPORT+peer);wr16(t+2,8080);wr32(t+4,seq);wr32(t+8,ack);
 t[12]=0x50;t[13]=(unsigned char)flags;wr16(t+14,8192);
 if(datalen)memcpy(t+20,"HELLO",5);
 s=add(s,ip+12,8);s+=6;s+=20+datalen;s=add(s,t,20+datalen);wr16(t+16,ck(s));
 wr16(ip+10,ck(add(0,ip,20)));
 *n=54+datalen;
 if(*n<60)*n=60;
}
int lan_read(bridge_word p,void *v,bridge_word c,bridge_word *n){
 unsigned char *b=(unsigned char*)v;unsigned sz=60;
 int peer,kind;
 (void)p;(void)c;
 if(step==0){
  memset(b,0,256);memset(b,0xff,6);b[6]=0x66;b[7]=0x77;b[8]=0x88;b[9]=0x99;b[10]=0xaa;b[11]=0xbb;
  b[12]=8;b[13]=6;b[14]=0;b[15]=1;b[16]=8;b[17]=0;b[18]=6;b[19]=4;b[20]=0;b[21]=1;
  memcpy(b+22,b+6,6);b[28]=10;b[31]=3;b[38]=10;b[41]=2;
  *n=60;step++;puts("WIRE RX ARP priming");return 0;
 }
 peer=(step-1)%2;kind=(step-1)/2;
 if(peer>=PEERS)return -1;
 fill_packet(b,&sz,peer,kind);
 *n=sz;
 printf("WIRE RX peer=%d step=%d flags=%02x, server_isn=%08lx\n",peer,kind,b[47],isn[peer]);
 step++;return 0;
}
int xk_live_mock_verify(void){
 int i,ok=1;
 for(i=0;i<PEERS;i++){
  printf("WIRE peer=%d synack=%d ack=%d echo=%d fin=%d\n",i,synacks[i],dataacks[i],saw_echo[i],fins[i]);
  if(!synacks[i] || !dataacks[i] || !saw_echo[i] || !ack_data[i] || !ack_fin[i] || bad_wire[i])ok=0;
 }
 printf("WIRE complete: steps=%d tx=%d %s\n",step,txcount,ok?"PASS":"FAIL");
 return ok;
}
