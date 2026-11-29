/* Experimental Stage 18 TCP socket service. Serialized by xk_core gate. */
#define INCL_DOSPROCESS
#define INCL_DOSSYSINFO
#define INCL_DOSSEMAPHORES
#define INCL_DOSFILEMGR
#define INCL_DOSNMPIPES
#include <os2.h>
#ifndef QSV_MS_COUNT
#define QSV_MS_COUNT 14UL
#endif
#include <stdio.h>
#include "XKLOG.H"
#include <string.h>
#include "XKERNEL.H"
#include "IP.H"
#include "ICMP.H"
#include "TCP.H"
#include "XKCORE.H"
#include "XKSOCK.H"
#include "XKSRV.H"
#ifdef XK_OS2_NATIVE_THREADS
#define SK_RX 8192
#define SK_PIPES 4
#define SK_LIST 8
#define SK_CREATED 1
#define SK_LISTEN 2
#define SK_CONN 3
#define SK_CLOSING 4
#define SK_CONNECTING 5
typedef struct {
 int used,fd,mode,eof,waiters,head,size,backlog,qn;
 int nonblock,so_error,tcp_nodelay,rx_timeout,local_known,peer_known,shut_rd,loopback_peer;
 unsigned int local_addr,peer_addr;
 long port,peer_port;
 XObj upper,session;
 HEV event;
 int pending[SK_LIST];
 unsigned char data[SK_RX];
} Sk;
static Sk slots[XKS_SLOTS];
static XObj tcp_proto=0;
static TID pipe_tids[SK_PIPES];
static int next_fd=20,started=0,stopping=0;
static unsigned int next_ephemeral=49152U;
static HEV poll_event=0;
static int ping_busy=0;
static void poll_wake(void){if(poll_event)(void)DosPostEventSem(poll_event);}
static void poll_reset(void){ULONG n=0;if(poll_event)(void)DosResetEventSem(poll_event,&n);}
/* OS/2 monotonic tick, unsigned subtraction handles 32-bit wrap. */
static ULONG tick_ms(void)
{
 ULONG t=0;
 if(DosQuerySysInfo(QSV_MS_COUNT,QSV_MS_COUNT,&t,sizeof(t)))return 0;
 return t;
}
static void wake(Sk *s){ULONG rc;
 if(s->event){rc=DosPostEventSem(s->event);
  if(rc && rc!=299UL)printf("XKS event post %lu\n",rc);}
 poll_wake();
}
static void reset(Sk *s){ULONG n=0;if(s->event)DosResetEventSem(s->event,&n);}
static Sk *by_fd(int fd){int i;for(i=0;i<XKS_SLOTS;i++)if(slots[i].used && slots[i].fd==fd)return &slots[i];return 0;}
static Sk *by_upper(XObj upper){int i;for(i=0;i<XKS_SLOTS;i++)if(slots[i].used && slots[i].upper==upper)return &slots[i];return 0;}
static Sk *by_session(XObj sess){int i;for(i=0;i<XKS_SLOTS;i++)if(slots[i].used && slots[i].session==sess)return &slots[i];return 0;}
static xkern_return_t sk_demux(XObj up,XObj sess,Msg *m)
{
 Sk *s=by_session(sess);long n=msgLen(m),first,tail;
 char buf[SK_RX];
 if(!s){
  s=by_upper(up);
  if(s && s->mode==SK_CONNECTING)s->session=sess;
  else s=0;
 }
 if(!s||n<=0)return XK_SUCCESS;
 if(s->shut_rd)return XK_SUCCESS;
 if(n>(long)sizeof(buf) || n>(long)(SK_RX-s->size)){
  printf("XKS RX overflow fd=%d bytes=%ld\n",s->fd,n);
  s->eof=1;wake(s);return XK_FAILURE;
 }
 msg2buf(m,buf);
 tail=(s->head+s->size)%SK_RX;first=SK_RX-tail;if(first>n)first=n;
 memcpy(s->data+tail,buf,(size_t)first);
 if(n>first)memcpy(s->data,buf+first,(size_t)(n-first));
 s->size+=(int)n;wake(s);return XK_SUCCESS;
}
static xkern_return_t sk_closed(XObj sess)
{Sk *s=by_session(sess);if(s){s->eof=1;wake(s);printf("XKS EOF fd=%d mode=%d buffered=%d\n",s->fd,s->mode,s->size);}return XK_SUCCESS;}
static Sk *alloc_sk(void)
{
 int i;Sk *s;ULONG rc;
 for(i=0;i<XKS_SLOTS;i++)if(!slots[i].used && !slots[i].waiters){
  s=&slots[i];
  if(!s->event){rc=DosCreateEventSem((PSZ)0,&s->event,0,0);
   if(rc){printf("XKS DosCreateEventSem rc=%lu\n",rc);return 0;}}
  {
   int tries=0,number=0;
   while(tries++<XKS_FD_SETSIZE-20){
    number=next_fd++;if(next_fd>=XKS_FD_SETSIZE)next_fd=20;
    if(!by_fd(number))break;
   }
   if(tries>XKS_FD_SETSIZE-20 && by_fd(number))return 0;
   s->fd=number;
  }
  s->used=1;
  s->mode=SK_CREATED;s->eof=0;s->nonblock=0;s->so_error=0;
  s->tcp_nodelay=0;s->rx_timeout=0;s->shut_rd=0;s->loopback_peer=0;
  s->local_addr=0;s->peer_addr=0;s->local_known=0;s->peer_known=0;s->peer_port=0;
  s->port=0;s->session=0;s->size=0;s->head=0;s->qn=0;s->backlog=0;reset(s);
  s->upper=xCreateProtl(0,"ipv4","socket",0,0,0);
  if(!xIsProtocol(s->upper)){s->used=0;return 0;}
  s->upper->demux=sk_demux;s->upper->closedone=sk_closed;
  return s;
 }
 return 0;
}
static xkern_return_t sk_opened(XObj upper,XObj sess,XObj lower,XObj type)
{
 Sk *listen_sk=by_upper(upper),*child;(void)lower;(void)type;
 if(!listen_sk||listen_sk->mode!=SK_LISTEN||listen_sk->qn>=listen_sk->backlog)return XK_FAILURE;
 child=alloc_sk();if(!child)return XK_FAILURE;
 /* Passive xCreateSessn() starts with rcnt=0 and xOpenDone() does
  * not raise it.  An accepted socket owns a reference, just as xOpen
  * gives the active side one.  Without it tcpPush() rejects the
  * accepted side's first reply with XMSG_ERR_HANDLE (EPIPE). */
 if(xDuplicate(sess)!=XK_SUCCESS){child->used=0;return XK_FAILURE;}
 child->mode=SK_CONN;child->session=sess;child->port=listen_sk->port;
 child->local_addr=listen_sk->local_addr;child->local_known=listen_sk->local_known;
 sess->up=child->upper;
 listen_sk->pending[listen_sk->qn++]=child->fd;wake(listen_sk);
 printf("XKS incoming TCP fd=%d\n",child->fd);return XK_SUCCESS;
}
int xksrv_attach(XObj tcp)
{
 if(!xIsProtocol(tcp))return -1;
 memset(slots,0,sizeof(slots));tcp_proto=tcp;stopping=0;
 if(!poll_event){ULONG rc=DosCreateEventSem((PSZ)0,&poll_event,0,0);
  if(rc){printf("XKS poll semaphore rc=%lu\n",rc);return -2;}}
 puts("XKS: TCP sockets attached");fflush(stdout);return 0;
}
/* BSD bind(port=0) requests an automatically chosen ephemeral port.
 * Reserve a distinct high port in our socket table before returning, so
 * getsockname() and listen() see the same nonzero value.  The actual TCP
 * reservation is completed by xOpenEnable in op_listen.
 */
static int port_in_use(unsigned int port,const Sk *skip)
{
 int i;
 for(i=0;i<XKS_SLOTS;i++)
  if(slots[i].used && &slots[i]!=skip && slots[i].port==(long)port)return 1;
 return 0;
}
static int op_bind(Sk *s,const XksReq *q)
{
 unsigned int port=q->port;int tries;
 if(s->mode!=SK_CREATED || s->port || port>65535U)return -XKS_EINVAL;
 if(port==0U){
  for(tries=0;tries<16384;tries++){
   port=next_ephemeral++;
   if(next_ephemeral>65535U)next_ephemeral=49152U;
   if(!port_in_use(port,s))break;
  }
  if(tries==16384)return -XKS_EADDRINUSE;
 }else if(port_in_use(port,s))return -XKS_EADDRINUSE;
 s->port=(long)port;s->local_addr=q->addr;s->local_known=1;return 0;
}
static int op_listen(Sk *s,const XksReq *q)
{
 Part p[1];long port;
 if(s->mode!=SK_CREATED||!s->port)return -XKS_EINVAL;
 port=s->port;s->upper->opendone=sk_opened;
 partInit(p,1);partPush(p[0],&port,sizeof(port));
 if(xOpenEnable(s->upper,s->upper,tcp_proto,p)!=XK_SUCCESS)return -XKS_EADDRINUSE;
 s->mode=SK_LISTEN;s->backlog=(int)q->len;
 if(s->backlog<1)s->backlog=1;
 if(s->backlog>SK_LIST)s->backlog=SK_LIST;
 printf("XKS listening on %ld\n",port);return 0;
}
/* xOpen waits for SYN-ACK; for O_NONBLOCK run it in a native OS/2 thread.
 * It temporarily drops xk_core's gate in tcpSemWait(). One waiter reference
 * pins the socket slot so a concurrent close cannot free/reuse it.
 */
static int finish_connect(Sk *s)
{
 Part p[2];IPhost remote;XObj sess;long port=s->peer_port,local=s->port;
 memcpy(&remote,&s->peer_addr,sizeof(remote));
 if(!s->used || s->mode!=SK_CONNECTING){s->waiters--;return -XKS_EBADF;}
 if(local){
  partInit(p,2);partPush(p[0],&remote,sizeof(remote));partPush(p[0],&port,sizeof(port));
  partPush(p[1],ANY_HOST,0);partPush(p[1],&local,sizeof(local));
 }else{
  partInit(p,1);partPush(p[0],&remote,sizeof(remote));partPush(p[0],&port,sizeof(port));
 }
 printf("XKS connect fd=%d to %u.%u.%u.%u:%ld\n",s->fd,
  remote.a,remote.b,remote.c,remote.d,port);fflush(stdout);
 printf("SDIAG C10 before xOpen fd=%d\n",s->fd);fflush(stdout);
 sess=xOpen(s->upper,s->upper,tcp_proto,p);
 printf("SDIAG C11 xOpen returned fd=%d valid=%d\n",s->fd,xIsSession(sess)?1:0);fflush(stdout);
 s->waiters--;
 if(!s->used){if(xIsSession(sess))xClose(sess);return -XKS_EBADF;}
 if(!xIsSession(sess)){
  s->mode=SK_CREATED;s->session=0;s->so_error=XKS_ECONNREFUSED;
  wake(s);return -XKS_ECONNREFUSED;
 }
 s->session=sess;s->mode=SK_CONN;s->so_error=0;s->peer_known=1;
 if(s->nonblock){int enabled=1;
  (void)xControl(s->session,SETNONBLOCKINGIO,(char *)&enabled,sizeof(enabled));}
 if(s->tcp_nodelay){int enabled=1;
  (void)xControl(s->session,TCP_SETNODELAY,(char *)&enabled,sizeof(enabled));}
 wake(s);printf("XKS connected fd=%d\n",s->fd);fflush(stdout);return 0;
}
static VOID APIENTRY connect_worker(ULONG idx)
{
 Sk *s;
 if(idx>=XKS_SLOTS)return;
 s=&slots[idx];
 xk_core_enter();
 if(s->waiters && s->used && s->mode==SK_CONNECTING)
  (void)finish_connect(s);
 else if(s->waiters)s->waiters--;
 xk_core_leave();
}
/* Address rewriting lives in a small object to reduce the code
 * seen by HCOPPC when compiling the large socket server translation unit. */
extern const char *xk_graph_live_ip(void);
extern int xk_loop_alias(unsigned int *addr);
static int op_connect(Sk *s,const XksReq *q)
{
 ULONG rc;TID tid=0;int alias;
 if(s->mode==SK_CONN)return -XKS_EISCONN;
 if(s->mode==SK_CONNECTING)return -XKS_EALREADY;
 if(s->mode!=SK_CREATED||!q->port||q->port>65535U)return -XKS_EINVAL;
 s->peer_addr=q->addr;
 alias=xk_loop_alias(&s->peer_addr);
 if(alias<0)return -XKS_EINVAL;
 s->loopback_peer=(alias>0);
 if(alias>0)printf("XKS loopback 127.0.0.1 mapped to %s\n",xk_graph_live_ip());
 s->peer_port=(long)q->port;s->peer_known=0;
 s->so_error=0;s->mode=SK_CONNECTING;s->waiters++;
 if(s->nonblock){
  printf("SDIAG C02 spawning async connect worker fd=%d\n",s->fd);fflush(stdout);
  rc=DosCreateThread(&tid,connect_worker,(ULONG)(s-slots),0,49152UL);
  if(rc){s->waiters--;s->mode=SK_CREATED;s->so_error=XKS_EIO;
   printf("XKS connect thread rc=%lu\n",rc);return -XKS_EIO;}
  return -XKS_EINPROGRESS;
 }
 puts("SDIAG C03 synchronous finish_connect");fflush(stdout);
 return finish_connect(s);
}
static int op_send(Sk *s,const XksReq *q)
{
 Msg m;xmsg_handle_t h;
 if(s->mode!=SK_CONN || !s->session)return -XKS_ENOTCONN;
 if(q->len>XKS_CHUNK)return -XKS_EINVAL;
 if(!q->len)return 0;
 msgConstructBuffer(&m,(char *)q->data,(long)q->len);
 h=xPush(s->session,&m);msgDestroy(&m);
 if(h==XMSG_ERR_HANDLE)return -XKS_EPIPE;
 if(h==XMSG_ERR_WOULDBLOCK)return -XKS_EWOULDBLOCK;
 return (int)q->len;
}
static int op_recv(Sk *s,const XksReq *q,XksRep *r)
{
 int n,a;ULONG rc;unsigned short freespace;
 if(s->mode==SK_CONNECTING)return -XKS_EWOULDBLOCK;
 if(s->mode!=SK_CONN)return -XKS_ENOTCONN;
 if(s->shut_rd)return 0;
 if(q->len>XKS_CHUNK)return -XKS_EINVAL;
 if(!q->len)return 0;
 s->waiters++;
 for(;;){
  if(stopping || !s->used || s->mode!=SK_CONN){s->waiters--;return -XKS_EBADF;}
  if(s->size){
   n=s->size;if(n>(int)q->len)n=(int)q->len;
   a=SK_RX-s->head;if(a>n)a=n;
   memcpy(r->data,s->data+s->head,(size_t)a);
   if(n>a)memcpy(r->data+a,s->data,(size_t)(n-a));
   s->head=(s->head+n)%SK_RX;s->size-=n;r->len=(unsigned int)n;
   if(!s->size)reset(s);
   /* TCP reports new advertised receive space as client consumes bytes. */
   if(s->session){freespace=(unsigned short)(s->size>=4096?0:4096-s->size);
    xControl(s->session,TCP_SETRCVBUFSPACE,(char *)&freespace,sizeof(freespace));}
   s->waiters--;return n;
  }
  if(s->eof){s->waiters--;return 0;}
  if(s->nonblock){s->waiters--;return -XKS_EWOULDBLOCK;}
  reset(s);xk_core_leave();
  rc=DosWaitEventSem(s->event,s->rx_timeout?(ULONG)s->rx_timeout:SEM_INDEFINITE_WAIT);
  xk_core_enter();
  if(rc==640UL){s->waiters--;return -XKS_EWOULDBLOCK;}
  if(rc){s->waiters--;return -XKS_EIO;}
 }
}
static int op_accept(Sk *s)
{
 int fd,i;ULONG rc;
 if(s->mode!=SK_LISTEN)return -XKS_EINVAL;
 s->waiters++;
 for(;;){
  if(stopping||!s->used||s->mode!=SK_LISTEN){s->waiters--;return -XKS_EBADF;}
  if(s->qn){fd=s->pending[0];for(i=1;i<s->qn;i++)s->pending[i-1]=s->pending[i];
   s->qn--;if(!s->qn)reset(s);s->waiters--;return fd;}
  if(s->nonblock){s->waiters--;return -XKS_EWOULDBLOCK;}
  reset(s);xk_core_leave();rc=DosWaitEventSem(s->event,SEM_INDEFINITE_WAIT);
  xk_core_enter();if(rc){s->waiters--;return -XKS_EIO;}
 }
}
static int op_close(Sk *s)
{
 Part p[1];long port;XObj sess;int was_connecting;
 if(s->mode==SK_LISTEN){
  port=s->port;partInit(p,1);partPush(p[0],&port,sizeof(port));
  xOpenDisable(s->upper,s->upper,tcp_proto,p);
 }
 was_connecting=(s->mode==SK_CONNECTING);
 sess=s->session;s->mode=SK_CLOSING;s->used=0;s->eof=1;wake(s);
 /* The outstanding xOpen worker owns the connecting session. Do not
  * close it here and then close it again when the worker returns. */
 if(!was_connecting && sess && xClose(sess)!=XK_SUCCESS)
  puts("XKS close: xClose failed");
 s->session=0;return 0;
}
/* All poll state tests run under xk_core gate. The client transport is
 * distinct from TCP: a blocked pipe worker releases that gate while waiting.
 */
static int poll_check(const XksReq *q,XksRep *r)
{
 XksPollFd p[XKS_MAXPOLL];int i,n=(int)q->len,ready=0;
 unsigned int bytes;
 if(n<0||n>XKS_MAXPOLL)return -XKS_EINVAL;
 bytes=(unsigned int)n*sizeof(XksPollFd);
 if(bytes>XKS_CHUNK)return -XKS_EINVAL;
 memcpy(p,q->data,bytes);
 for(i=0;i<n;i++){
  Sk *s;unsigned short ev=0,freebuf=0;
  p[i].revents=0;
  if(p[i].fd<0)continue;
  s=by_fd(p[i].fd);
  if(!s){p[i].revents=XKS_POLLNVAL;ready++;continue;}
  if(s->so_error){ev|=XKS_POLLERR;
   if(s->mode==SK_CREATED)ev|=XKS_POLLOUT;}
  if(s->mode==SK_CONNECTING){/* No readiness before SYN-ACK/failure. */}
  else if(s->mode==SK_LISTEN){if(s->qn)ev|=XKS_POLLIN;}
  else if(s->mode==SK_CONN){
   if(s->size || s->eof)ev|=XKS_POLLIN;
   if(s->eof)ev|=XKS_POLLHUP;
   if(s->session && !s->eof &&
      xControl(s->session,TCP_GETSNDBUFSPACE,(char *)&freebuf,sizeof(freebuf))==(int)sizeof(freebuf)
      && freebuf>0)ev|=XKS_POLLOUT;
  }
  p[i].revents=(unsigned short)(ev & (p[i].events|XKS_POLLERR|XKS_POLLHUP));
  if(p[i].revents)ready++;
 }
 memcpy(r->data,p,bytes);r->len=bytes;return ready;
}
static int op_poll(const XksReq *q,XksRep *r)
{
 int ready;ULONG start=tick_ms(),elapsed,limit=(ULONG)q->port,remain,rc;
 for(;;){
  if(stopping)return -XKS_EPIPE;
  ready=poll_check(q,r);if(ready<0||ready)return ready;
  if(!limit)return 0;
  if(limit!=0xffffffffUL){
   elapsed=tick_ms()-start;
   if(elapsed>=limit)return 0;
   remain=limit-elapsed;
   if(remain>100UL)remain=100UL;
  }else remain=100UL;
  poll_reset();xk_core_leave();
  rc=DosWaitEventSem(poll_event,remain);
  xk_core_enter();
  if(rc && rc!=640UL)return -XKS_EIO;
 }
}
static int op_setnb(Sk *s,const XksReq *q)
{
 int v;
 if(!q->port)return s->nonblock;
 if(q->port!=1||q->len>1U)return -XKS_EINVAL;
 v=(int)q->len;s->nonblock=v;
 if(s->session)
  (void)xControl(s->session,SETNONBLOCKINGIO,(char *)&v,sizeof(v));
 return 0;
}
static int op_ioctl(Sk *s,const XksReq *q,XksRep *r)
{
 int v;
 if(q->len!=sizeof(v))return -XKS_EINVAL;
 memcpy(&v,q->data,sizeof(v));
 if(q->port==XKS_FIONBIO){
  s->nonblock=v?1:0;v=s->nonblock;
  if(s->session)
   (void)xControl(s->session,SETNONBLOCKINGIO,(char *)&v,sizeof(v));
 }else if(q->port==XKS_FIONREAD)v=s->size;
 else return -XKS_ENOTSUP;
 memcpy(r->data,&v,sizeof(v));r->len=sizeof(v);return 0;
}
static int op_getopt(Sk *s,const XksReq *q,XksRep *r)
{
 int v;
 if(q->port==XKS_SOL_SOCKET){
  switch(q->addr){
   case XKS_SO_ERROR:v=s->so_error;s->so_error=0;break;
   case XKS_SO_TYPE:v=XKS_SOCK_STREAM;break;
   case XKS_SO_RCVBUF:v=SK_RX;break;
   case XKS_SO_SNDBUF:v=4096;break;
   case XKS_SO_RCVTIMEO:v=s->rx_timeout;break;
   default:return -XKS_ENOPROTOOPT;
  }
 }else if(q->port==XKS_IPPROTO_TCP_LVL && q->addr==XKS_TCP_NODELAY)
  v=s->tcp_nodelay;
 else return -XKS_ENOPROTOOPT;
 memcpy(r->data,&v,sizeof(v));r->len=sizeof(v);return 0;
}
static int op_setopt(Sk *s,const XksReq *q)
{
 int v;
 if(q->len!=sizeof(v))return -XKS_EINVAL;
 memcpy(&v,q->data,sizeof(v));
 if(q->port==XKS_SOL_SOCKET && q->addr==XKS_SO_RCVTIMEO){
  if(v<0)return -XKS_EINVAL;
  s->rx_timeout=v;return 0;
 }
 if(q->port==XKS_IPPROTO_TCP_LVL && q->addr==XKS_TCP_NODELAY){
  s->tcp_nodelay=v?1:0;v=s->tcp_nodelay;
  if(s->session && xControl(s->session,TCP_SETNODELAY,(char *)&v,sizeof(v))<0)
   return -XKS_ENOTSUP;
  return 0;
 }
 return -XKS_ENOPROTOOPT;
}
static int op_name(Sk *s,int peer,XksRep *r)
{
 XksName v;long port=0;unsigned int addr=0;
 v.addr=0;v.port=0;
 if(s->mode==SK_CONN && s->session){
  if(peer && s->loopback_peer){
   unsigned char *b=(unsigned char *)&v.addr;
   b[0]=127U;b[1]=0U;b[2]=0U;b[3]=1U;
   v.port=(unsigned int)s->peer_port;
   memcpy(r->data,&v,sizeof(v));r->len=sizeof(v);return 0;
  }
  if(xControl(s->session,peer?GETPEERHOST:GETMYHOST,(char *)&addr,sizeof(addr))
      !=(int)sizeof(addr)){
   if(peer && s->peer_known)addr=s->peer_addr;
   else return -XKS_ENOTSUP;
  }
  if(xControl(s->session,peer?GETPEERPROTO:GETMYPROTO,(char *)&port,sizeof(port))
      !=(int)sizeof(port)){
   if(peer && s->peer_known)port=s->peer_port;
   else return -XKS_ENOTSUP;
  }
  v.addr=addr;v.port=(unsigned int)port;
 }else if(peer)return -XKS_ENOTCONN;
 else {v.addr=s->local_known?s->local_addr:0;v.port=(unsigned int)s->port;}
 memcpy(r->data,&v,sizeof(v));r->len=sizeof(v);return 0;
}
static int op_shutdown(Sk *s,const XksReq *q)
{
 if(s->mode!=SK_CONN)return -XKS_ENOTCONN;
 /* TCP does not expose PRU_SHUTDOWN as xControl; do not fake a FIN. */
 if(q->len!=XKS_SHUT_RD)return -XKS_ENOTSUP;
 s->shut_rd=1;s->size=0;s->head=0;s->eof=1;wake(s);
 return 0;
}
/* Ping uses the original ICMP session echo control, not a raw socket.
 * semWait() releases and reacquires the x-kernel core gate while waiting.
 * Original ICMP timeout is 15 seconds; the result is 0 on success. */
extern XObj xk_graph_get_icmp(void);
extern int xks_dns_resolve(const char *,unsigned char *,int);
static int op_ping(const XksReq *q,XksRep *r)
{
 XObj icmp=xk_graph_get_icmp(),upper,sess;
 IPhost remote;Part p[1];int payload=32,rc;ULONG start,elapsed;unsigned int wire_ms;
 if(!xIsProtocol(icmp))return -XKS_ENOTSUP;
 /* Only one outstanding echo: ICMP keeps a session per remote host. */
 if(ping_busy)return -XKS_EAGAIN;
 ping_busy=1;
 memcpy(&remote,&q->addr,sizeof(remote));
 printf("PDBG P01 before PING upper create\n");fflush(stdout);
 upper=xCreateProtl(0,"ipv4","ping",0,0,0);
 if(!xIsProtocol(upper)){ping_busy=0;return -XKS_EIO;}
 partInit(p,1);partPush(p[0],&remote,sizeof(remote));
 printf("PDBG P02 before ICMP xOpen\n");fflush(stdout);
 sess=xOpen(upper,upper,icmp,p);
 printf("PDBG P03 ICMP xOpen returned valid=%d\n",xIsSession(sess)?1:0);fflush(stdout);
 if(!xIsSession(sess)){xDestroy(upper);ping_busy=0;return -XKS_EIO;}
 start=tick_ms();
 printf("PDBG P04 before ICMP echo control\n");fflush(stdout);
 rc=xControl(sess,ICMP_ECHO_CTL,(char *)&payload,sizeof(payload));
 printf("PDBG P05 ICMP echo control returned rc=%d\n",rc);fflush(stdout);
 elapsed=tick_ms()-start;
 printf("PDBG P06 before ICMP xClose\n");fflush(stdout);
 (void)xClose(sess);
 printf("PDBG P07 before PING upper destroy\n");fflush(stdout);
 xDestroy(upper);
 printf("PDBG P08 PING cleanup finished\n");fflush(stdout);
 ping_busy=0;
 if(rc!=0)return -XKS_ETIMEDOUT;
 wire_ms=(unsigned int)elapsed;
 memcpy(r->data,&wire_ms,sizeof(wire_ms));r->len=sizeof(wire_ms);
 return 0;
}
static int op_resolve(const XksReq *q,XksRep *r)
{
 char name[254];int n;
 if(q->len<2U || q->len>253U || q->len>XKS_CHUNK)return -XKS_EINVAL;
 if(q->data[q->len-1]!=0 || memchr(q->data,0,q->len-1)!=0)return -XKS_EINVAL;
 memcpy(name,q->data,q->len);name[q->len-1]=0;
 n=xks_dns_resolve(name,r->data,4);
 if(n>0)r->len=(unsigned int)(n*4);
 return n;
}
static void handle(const XksReq *q,XksRep *r)
{
 Sk *s=0;int ret=-XKS_EINVAL;
 r->magic=XKS_MAGIC;r->len=0;r->status=ret;
 if(q->magic!=XKS_MAGIC)return;
 if(q->cmd!=XKS_OP_RECV){printf("SDIAG D00 request cmd=%u fd=%u\n",q->cmd,q->fd);fflush(stdout);}
 xk_core_enter();
 if(stopping){r->status=-XKS_EPIPE;xk_core_leave();return;}
 if(q->cmd!=XKS_OP_SOCKET && q->cmd!=XKS_OP_POLL && q->cmd!=XKS_OP_PING && q->cmd!=XKS_OP_RESOLVE){s=by_fd((int)q->fd);
  if(!s){r->status=-XKS_EBADF;xk_core_leave();return;}}
 switch(q->cmd){
 case XKS_OP_SOCKET:{Sk *n=alloc_sk();ret=n?n->fd:-XKS_EMFILE;break;}
 case XKS_OP_PING:ret=op_ping(q,r);break;
 case XKS_OP_RESOLVE:ret=op_resolve(q,r);break;
 case XKS_OP_BIND:ret=op_bind(s,q);break;
 case XKS_OP_LISTEN:ret=op_listen(s,q);break;
 case XKS_OP_ACCEPT:ret=op_accept(s);break;
 case XKS_OP_CONNECT:ret=op_connect(s,q);break;
 case XKS_OP_SEND:ret=op_send(s,q);break;
 case XKS_OP_RECV:ret=op_recv(s,q,r);break;
 case XKS_OP_CLOSE:ret=op_close(s);break;
 case XKS_OP_SETNB:ret=op_setnb(s,q);break;
 case XKS_OP_POLL:ret=op_poll(q,r);break;
 case XKS_OP_GETOPT:ret=op_getopt(s,q,r);break;
 case XKS_OP_SETOPT:ret=op_setopt(s,q);break;
 case XKS_OP_IOCTL:ret=op_ioctl(s,q,r);break;
 case XKS_OP_NAME:ret=op_name(s,0,r);break;
 case XKS_OP_PEER:ret=op_name(s,1,r);break;
 case XKS_OP_SHUTDOWN:ret=op_shutdown(s,q);break;
 default:ret=-XKS_ENOTSUP;break;
 }
 r->status=ret;xk_core_leave();
 if(q->cmd!=XKS_OP_RECV || ret<0){printf("SDIAG D01 request complete cmd=%u fd=%u status=%d\n",q->cmd,q->fd,ret);fflush(stdout);}
}
static int readall(HPIPE h,void *p,ULONG len)
{ULONG n,rc;char *b=(char *)p;while(len){n=0;rc=DosRead(h,b,len,&n);if(rc||!n)return -1;b+=n;len-=n;}return 0;}
static int writeall(HPIPE h,const void *p,ULONG len)
{ULONG n,rc;const char *b=(const char *)p;while(len){n=0;rc=DosWrite(h,(PVOID)b,len,&n);if(rc||!n)return -1;b+=n;len-=n;}return 0;}
static VOID APIENTRY pipe_worker(ULONG arg)
{
 HPIPE h=0;ULONG rc,n;unsigned char ack;XksReq req;XksRep rep;
 rc=DosCreateNPipe((PSZ)XKS_PIPE,&h,NP_ACCESS_DUPLEX,
   NP_TYPE_BYTE|NP_READMODE_BYTE|NP_WAIT|SK_PIPES,
   (ULONG)sizeof(rep),(ULONG)sizeof(req),10000UL);
 if(rc){printf("XKS pipe %lu create rc=%lu\n",arg,rc);fflush(stdout);return;}
 printf("XKS pipe %lu ready %s\n",arg,XKS_PIPE);fflush(stdout);
 for(;;){
  if(stopping)break;
  rc=DosConnectNPipe(h);
  if(rc && rc!=535UL){printf("XKS pipe %lu connect rc=%lu\n",arg,rc);fflush(stdout);
   DosDisConnectNPipe(h);DosSleep(200UL);continue;}
  if(!readall(h,&req,sizeof(req))){
   if(req.cmd!=XKS_OP_RECV){printf("SDIAG D10 pipe %lu request cmd=%u fd=%u\n",arg,req.cmd,req.fd);fflush(stdout);}
   memset(&rep,0,sizeof(rep));handle(&req,&rep);
   if(writeall(h,&rep,sizeof(rep)))puts("XKS response write failed");
   else {
    if(req.cmd!=XKS_OP_RECV || rep.status<0){printf("SDIAG D11 pipe %lu reply status=%d\n",arg,rep.status);fflush(stdout);}
    /* The client acknowledges that it consumed the response before we
     * disconnect. OS/2 may discard unread pipe data on disconnect. */
    n=0;ack=0;rc=DosRead(h,&ack,1UL,&n);
    if(rc || n!=1UL || ack!=0xa5U)puts("XKS reply ACK missing");
   }
  }
  DosDisConnectNPipe(h);
 }
 (void)DosClose(h);
}
void xksrv_stop(void)
{
 int i,n=0;
 if(!tcp_proto)return;
 xk_core_enter();
 if(stopping){xk_core_leave();return;}
 stopping=1;
 /* Wake blocked recv/accept/poll before closing their sessions. */
 for(i=0;i<XKS_SLOTS;i++)if(slots[i].used){wake(&slots[i]);}
 poll_wake();
 for(i=0;i<XKS_SLOTS;i++)if(slots[i].used){
  printf("XKSTOP: closing socket fd=%d mode=%d\n",slots[i].fd,slots[i].mode);
  (void)op_close(&slots[i]);n++;
 }
 xk_core_leave();
 printf("XKSTOP: closed %d socket(s); rejecting further pipe requests\n",n);fflush(stdout);
 /* Any idle DosConnectNPipe thread remains process-owned until exit.
  * The OS closes those pipe handles when the process terminates. */
}
int xksrv_start(void)
{
 ULONG rc;int i;
 if(!tcp_proto || stopping)return -1;
 if(started)return 0;
 started=1;
 for(i=0;i<SK_PIPES;i++){
  pipe_tids[i]=0;
  rc=DosCreateThread(&pipe_tids[i],pipe_worker,(ULONG)i,0,49152UL);
  printf("XKS pipe thread %d rc=%lu tid=%lu\n",i,rc,(unsigned long)pipe_tids[i]);fflush(stdout);
  if(rc)return -2;
 }
 return 0;
}
#else
int xksrv_attach(XObj tcp){(void)tcp;return -1;}
int xksrv_start(void){return -1;}
void xksrv_stop(void){}
#endif
