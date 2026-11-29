/* Host mock for Stage 19 daemon socket API. Not real PowerStack execution. */
#ifndef XK_OS2_NATIVE_THREADS
#define XK_OS2_NATIVE_THREADS
#endif
#ifndef XK_FULL_PROTOCOL
#define XK_FULL_PROTOCOL
#endif
#ifndef XK_OS2PPC
#define XK_OS2PPC
#endif
#include <os2.h>
#include "XKERNEL.H"
#include "TCP.H"
#include "XKCORE.H"
#include "XKSOCK.H"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <os2.h>
static int errors=0;
static void check(int b,const char *s){printf("%s %s\n",b?"PASS":"FAIL",s);if(!b)errors++;}
static struct xobj fake_tcp,fake_sess,fake_passive,prots[40];
static int prot_idx=0;
static int dns_test_mode=0;
static VOID(APIENTRY *spawned)(ULONG)=0;
static ULONG spawn_arg=0;
static ULONG ticks=0;
/* Required native gate mocks. */
int xk_core_init(void){return 0;}
void xk_core_enter(void){}
void xk_core_leave(void){}
int xk_core_drop_for_wait(void){return 0;}
void xk_core_retake_after_wait(int v){(void)v;}
/* The ICMP graph accessor returns an independent protocol in this host mock. */
static struct xobj fake_icmp;
XObj xk_graph_get_icmp(void){fake_icmp.type=Protocol;return &fake_icmp;}
const char *xk_graph_live_ip(void){return "192.168.0.11";}
xkern_return_t xDestroy(XObj o){(void)o;return XK_SUCCESS;}
/* x-kernel protocol and session mocks. */
static xmsg_handle_t fake_push(XObj,Msg *);
XObj xCreateProtl(XObjInitFunc init,char *name,char *inst,int *tr,int n,XObj *down)
{
 XObj o=&prots[prot_idx++];(void)init;(void)name;(void)inst;(void)tr;(void)n;(void)down;
 memset(o,0,sizeof(*o));o->type=Protocol;return o;
}
XObj xOpen(XObj up,XObj type,XObj low,Part *p)
{(void)type;(void)low;(void)p;memset(&fake_sess,0,sizeof(fake_sess));
 fake_sess.type=Session;fake_sess.up=up;fake_sess.push=fake_push;fake_sess.rcnt=1;return &fake_sess;}
xkern_return_t xClose(XObj o)
{if(o==&fake_passive)o->rcnt--;return XK_SUCCESS;}
xkern_return_t xDuplicate(XObj o)
{o->rcnt++;return XK_SUCCESS;}
xkern_return_t xOpenEnable(XObj a,XObj b,XObj c,Part *p)
{(void)a;(void)b;(void)c;(void)p;return XK_SUCCESS;}
xkern_return_t xOpenDisable(XObj a,XObj b,XObj c,Part *p)
{(void)a;(void)b;(void)c;(void)p;return XK_SUCCESS;}
int xControl(XObj s,int op,char *p,int n)
{
 long v=1234;unsigned int addr=0x0100000aU;unsigned short avail=1024;
 (void)s;
 if(op==GETMYPROTO||op==GETPEERPROTO){if(n!=sizeof(v))return -1;
  if(op==GETPEERPROTO)v=21;memcpy(p,&v,sizeof(v));return sizeof(v);}
 if(op==GETMYHOST||op==GETPEERHOST){if(n!=sizeof(addr))return -1;
  memcpy(p,&addr,sizeof(addr));return sizeof(addr);}
 if(op==TCP_GETSNDBUFSPACE){if(n!=sizeof(avail))return -1;
  memcpy(p,&avail,sizeof(avail));return sizeof(avail);}
 return 0;
}
void partInit(Part *p,int n){(void)p;(void)n;}
void partStackPush(PartStack *p,void *data,int len)
{(void)p;(void)data;(void)len;}
void msgConstructBuffer(Msg *m,char *data,long len)
{memset(m,0,sizeof(*m));m->stackHeadPtr=data;m->tailPtr=data+len;}
void msgDestroy(Msg *m){(void)m;}
void msg2buf(Msg *m,char *data){memcpy(data,m->stackHeadPtr,(size_t)msgLen(m));}
static xmsg_handle_t fake_push(XObj o,Msg *m)
{
 if(dns_test_mode){
  unsigned char r[350];int qlen,anslen,len,i;Msg frag;
  const unsigned char *q=(const unsigned char *)m->stackHeadPtr;
  XObj up=o->up;
  if(dns_test_mode==2)return XMSG_NULL_HANDLE; /* test timeout */
  qlen=((int)q[0]<<8)|q[1];
  if(qlen<18 || qlen>300)return XMSG_ERR_HANDLE;
  r[2]=q[2];r[3]=q[3]; /* ID */
  r[4]=0x81;r[5]=0x80; /* flags QR,RD,RA */
  r[6]=0;r[7]=1;r[8]=0;r[9]=2;
  r[10]=0;r[11]=0;r[12]=0;r[13]=0;
  memcpy(r+14,q+14,(size_t)(qlen-12));
  i=qlen+2;
  r[i++]=0xc0;r[i++]=12;
  r[i++]=0;r[i++]=1;r[i++]=0;r[i++]=1;
  r[i++]=0;r[i++]=0;r[i++]=0;r[i++]=30;r[i++]=0;r[i++]=4;
  r[i++]=10;r[i++]=10;r[i++]=20;r[i++]=30;
  r[i++]=0xc0;r[i++]=12;
  r[i++]=0;r[i++]=1;r[i++]=0;r[i++]=1;
  r[i++]=0;r[i++]=0;r[i++]=0;r[i++]=30;r[i++]=0;r[i++]=4;
  r[i++]=10;r[i++]=10;r[i++]=20;r[i++]=31;
  anslen=i-2;r[0]=(unsigned char)(anslen>>8);r[1]=(unsigned char)anslen;
  len=11;msgConstructBuffer(&frag,(char *)r,len);
  up->demux(up,o,&frag);
  msgConstructBuffer(&frag,(char *)r+len,(long)(i-len));
  up->demux(up,o,&frag);
  /* FIN immediately after response: buffered answer still succeeds. */
  up->closedone(o);
  return XMSG_NULL_HANDLE;
 }
 (void)m;return o->rcnt<1?XMSG_ERR_HANDLE:XMSG_NULL_HANDLE;
}

/* Native OS/2 worker/event mocks. */
ULONG DosCreateEventSem(PSZ name,HEV *h,ULONG fl,ULONG init)
{static HEV next=1;(void)name;(void)fl;(void)init;*h=next++;return 0;}
ULONG DosPostEventSem(HEV e){(void)e;return 0;}
ULONG DosResetEventSem(HEV e,ULONG *n){(void)e;*n=0;return 0;}
ULONG DosWaitEventSem(HEV e,ULONG ms){(void)e;(void)ms;ticks+=ms;return 640UL;}
ULONG DosQuerySysInfo(ULONG a,ULONG b,PVOID p,ULONG n)
{(void)a;(void)b;if(n<sizeof(ticks))return 5;memcpy(p,&ticks,sizeof(ticks));return 0;}
ULONG DosCreateThread(TID *t,VOID(APIENTRY *fun)(ULONG),ULONG arg,ULONG f,ULONG stack)
{(void)f;(void)stack;*t=5;spawned=fun;spawn_arg=arg;return 0;}
/* The unused named-pipe service still links, so provide inert mocks. */
ULONG DosCreateNPipe(PSZ path,HPIPE *h,ULONG mode,ULONG t,ULONG out,ULONG in,ULONG timeout)
{(void)path;(void)h;(void)mode;(void)t;(void)out;(void)in;(void)timeout;return 5;}
ULONG DosConnectNPipe(HPIPE h){(void)h;return 5;}
ULONG DosDisConnectNPipe(HPIPE h){(void)h;return 0;}
ULONG DosRead(HFILE h,PVOID p,ULONG l,ULONG *n){(void)h;(void)p;(void)l;*n=0;return 5;}
ULONG DosWrite(HFILE h,PVOID p,ULONG l,ULONG *n){(void)h;(void)p;(void)l;*n=0;return 5;}
ULONG DosSleep(ULONG ms){ticks+=ms;return 0;}
ULONG DosClose(HFILE h){(void)h;return 0;}
XObj xks_dns_get_tcp(void){return &fake_tcp;}
ULONG DosCloseEventSem(HEV e){(void)e;return 0;}
#include "../SRC/XKSRV.C"
#include "../SRC/XKDNS.C"
static int request(unsigned int cmd,int fd,unsigned int port,unsigned int len,
 const void *data,XksRep *rep)
{
 XksReq q;memset(&q,0,sizeof(q));memset(rep,0,sizeof(*rep));
 q.magic=XKS_MAGIC;q.cmd=cmd;q.fd=(unsigned int)fd;q.port=port;q.len=len;
 if(data){
  unsigned int n=(cmd==XKS_OP_POLL)?len*sizeof(XksPollFd):len;
  memcpy(q.data,data,n>1024?1024:n);
 }
 handle(&q,rep);return rep->status;
}
int main(void)
{
 XksRep r;int fd,rc,v=1;XksPollFd pd;XksName name;
 memset(&fake_tcp,0,sizeof(fake_tcp));fake_tcp.type=Protocol;
 check(xksrv_attach(&fake_tcp)==0,"TCP service attaches");
 {XksReq ping;memset(&ping,0,sizeof(ping));ping.magic=XKS_MAGIC;ping.cmd=XKS_OP_PING;
  ping.addr=0x0c00a8c0U;handle(&ping,&r);
  check(r.status==0 && r.len==sizeof(unsigned int),"ICMP echo request uses native session and returns RTT");
 }
 fd=request(XKS_OP_SOCKET,0,0,0,0,&r);
 check(fd>=20,"new socket created");
 check(request(XKS_OP_SETNB,fd,1,1,0,&r)==0,"O_NONBLOCK set");
 check(request(XKS_OP_SETNB,fd,0,0,0,&r)==1,"O_NONBLOCK readable");
 check(request(XKS_OP_CONNECT,fd,21,0,0,&r)==-XKS_EINPROGRESS && spawned,
  "nonblocking TCP connection starts OS/2 worker");
 pd.fd=fd;pd.events=XKS_POLLOUT|XKS_POLLERR;pd.revents=0;
 check(request(XKS_OP_POLL,0,0,1,&pd,&r)==0,"in-progress connection not writable");
 spawned(spawn_arg);
 check(request(XKS_OP_POLL,0,0,1,&pd,&r)==1 &&
  (((XksPollFd*)r.data)->revents&XKS_POLLOUT),"established connection becomes writable");
 check(request(XKS_OP_GETOPT,fd,XKS_SOL_SOCKET,0,0,&r)==-XKS_ENOPROTOOPT,
  "invalid socket option rejected");
 {XksReq q;memset(&q,0,sizeof(q));q.magic=XKS_MAGIC;q.cmd=XKS_OP_GETOPT;
  q.fd=fd;q.port=XKS_SOL_SOCKET;q.addr=XKS_SO_ERROR;
  handle(&q,&r);memcpy(&v,r.data,sizeof(v));
  check(r.status==0 && v==0,"SO_ERROR reports successful handshake");}
 check(request(XKS_OP_RECV,fd,0,1,0,&r)==-XKS_EWOULDBLOCK,
  "nonblocking receive returns EWOULDBLOCK");
 check(request(XKS_OP_PEER,fd,0,0,0,&r)==0,"getpeername supported");
 memcpy(&name,r.data,sizeof(name));
 check(name.port==21,"getpeername port preserved");
 check(request(XKS_OP_NAME,fd,0,0,0,&r)==0,"getsockname supported");
 check(request(XKS_OP_SHUTDOWN,fd,0,XKS_SHUT_WR,0,&r)==-XKS_ENOTSUP,
  "unsupported TCP write half-close reported honestly");
 check(request(XKS_OP_CLOSE,fd,0,0,0,&r)==0,"socket closes");
 rc=request(XKS_OP_SEND,fd,0,0,0,&r);
 check(rc==-XKS_EBADF,"closed descriptor rejected");
 /* Port zero must reserve a unique nonzero port before listen(). */
 {int lf,lf2;XksName sn;unsigned int ep;XksReq q;unsigned char *p;
  lf=request(XKS_OP_SOCKET,0,0,0,0,&r);
  check(lf>=20,"listener socket created");
  check(request(XKS_OP_BIND,lf,0,0,0,&r)==0,"bind port zero succeeds");
  check(request(XKS_OP_NAME,lf,0,0,0,&r)==0,"getsockname after bind zero");
  memcpy(&sn,r.data,sizeof(sn));ep=sn.port;
  check(ep>=49152U && ep<=65535U,"getsockname gives ephemeral port");
  check(request(XKS_OP_LISTEN,lf,5,0,0,&r)==0,"listen on ephemeral port");
  lf2=request(XKS_OP_SOCKET,0,0,0,0,&r);
  check(lf2>=20,"second listener socket created");
  check(request(XKS_OP_BIND,lf2,0,0,0,&r)==0,"second ephemeral bind");
  check(request(XKS_OP_NAME,lf2,0,0,0,&r)==0,"second getsockname");
  memcpy(&sn,r.data,sizeof(sn));
  check(sn.port!=ep,"ephemeral ports are unique");
  check(request(XKS_OP_BIND,lf2,0,0,0,&r)==-XKS_EINVAL,
    "rebind of already bound socket rejected");
  check(request(XKS_OP_CLOSE,lf,0,0,0,&r)==0,"ephemeral listener close");
  check(request(XKS_OP_CLOSE,lf2,0,0,0,&r)==0,"second socket close");
  /* Passive TCP's initial refcount is zero, unlike an active xOpen.
   * First reply must succeed after the accept callback takes ownership. */
  lf=request(XKS_OP_SOCKET,0,0,0,0,&r);
  check(lf>=20,"passive test listener created");
  check(request(XKS_OP_BIND,lf,0,0,0,&r)==0,"passive listener bind");
  check(request(XKS_OP_LISTEN,lf,5,0,0,&r)==0,"passive listener listen");
  memset(&fake_passive,0,sizeof(fake_passive));
  fake_passive.type=Session;fake_passive.push=fake_push;fake_passive.rcnt=0;
  check(sk_opened(by_fd(lf)->upper,&fake_passive,0,0)==XK_SUCCESS,
    "passive xOpenDone callback creates accepted socket");
  {int af=request(XKS_OP_ACCEPT,lf,0,0,0,&r);
   check(af>=20,"passive accept yields socket");
   check(fake_passive.rcnt==1,"passive TCP session reference acquired");
   check(request(XKS_OP_SEND,af,0,5,"REPLY",&r)==5,
     "accepted socket can send first reply (no EPIPE)");
   check(request(XKS_OP_CLOSE,af,0,0,0,&r)==0,
     "accepted socket close succeeds");
   check(fake_passive.rcnt==0,"passive TCP session reference released");
  }
  check(request(XKS_OP_CLOSE,lf,0,0,0,&r)==0,"passive listener close");
  lf=request(XKS_OP_SOCKET,0,0,0,0,&r);
  memset(&q,0,sizeof(q));q.magic=XKS_MAGIC;q.cmd=XKS_OP_CONNECT;
  q.fd=(unsigned int)lf;q.port=54000U;
  p=(unsigned char *)&q.addr;p[0]=127;p[1]=0;p[2]=0;p[3]=1;
  /* Force async mode to inspect translated address before worker runs. */
  check(request(XKS_OP_SETNB,lf,1,1,0,&r)==0,"async loopback socket");
  handle(&q,&r);
  check(r.status==-XKS_EINPROGRESS,"loopback TCP connect scheduled");
  p=(unsigned char *)&by_fd(lf)->peer_addr;
  check(p[0]==192 && p[1]==168 && p[2]==0 && p[3]==11,
    "loopback mapped to configured local IP");
  spawned(spawn_arg);
  check(request(XKS_OP_PEER,lf,0,0,0,&r)==0,"getpeername for mapped loopback");
  memcpy(&sn,r.data,sizeof(sn));p=(unsigned char *)&sn.addr;
  check(sn.port==54000U && p[0]==127 && p[1]==0 && p[2]==0 && p[3]==1,
    "getpeername preserves 127.0.0.1");
  check(request(XKS_OP_CLOSE,lf,0,0,0,&r)==0,"loopback socket close");
 }
 dns_test_mode=1;xks_dns_config("192.168.0.1");
 check(request(XKS_OP_RESOLVE,0,0,8,"xk.test",&r)==2 &&
    r.len==8 && r.data[0]==10 && r.data[3]==30 && r.data[7]==31,
    "stateless DNS resolution through XKSOCK dispatch");
 check(request(XKS_OP_RESOLVE,0,0,7,"xk.test",&r)==-XKS_EINVAL,
    "reject hostname without terminating NUL");
 dns_test_mode=2;
 check(request(XKS_OP_RESOLVE,0,0,8,"xk.test",&r)==-XKS_ETIMEDOUT,
    "DNS reply timeout is bounded");
 dns_test_mode=0;
 check(request(XKS_OP_SOCKET,0,0,0,0,&r)>=20,"socket open before Ctrl+C");
 xksrv_stop();
 check(request(XKS_OP_SOCKET,0,0,0,0,&r)==-XKS_EPIPE,
  "shutdown rejects new socket requests");
 xksrv_stop();
 check(1,"shutdown is safe when called twice");
 printf("SERVER SOCKET UNIT: %s (%d errors)\n",errors?"FAIL":"PASS",errors);
 return errors?1:0;
}
