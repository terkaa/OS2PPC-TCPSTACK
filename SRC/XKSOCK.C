/* Native OS/2 socket client: each operation sends one named pipe request. */
#define INCL_DOSFILEMGR
#define INCL_DOSNMPIPES
#include <os2.h>
#include <stdlib.h>
#include <stdio.h>
#include "XKLOG.H"
#include <string.h>
#include "XKSOCK.H"
int xks_errno=0;
unsigned short xks_htons(unsigned short n)
{
 union {unsigned short s; unsigned char c[2];} v;
 v.s=1;
 if(v.c[0]==1) return (unsigned short)((n<<8)|(n>>8));
 return n;
}
unsigned int xks_inet_addr(const char *s)
{
 unsigned int out=0; unsigned char *p=(unsigned char *)&out;
 unsigned int val; int k;
 if(!s)return 0xffffffffU;
 for(k=0;k<4;k++){
  if(*s<'0'||*s>'9')return 0xffffffffU;
  val=0;
  do {val=val*10+(*s-'0');if(val>255)return 0xffffffffU;s++;}
   while(*s>='0'&&*s<='9');
  p[k]=(unsigned char)val;
  if(k!=3){if(*s!='.')return 0xffffffffU;s++;}
 }
 if(*s)return 0xffffffffU;
 return out;
}
static int xks_allread(HFILE h,void *p,ULONG length)
{
 ULONG n=0;ULONG rc;char *b=(char *)p;
 while(length){n=0;rc=DosRead(h,b,length,&n);if(rc||!n)return -1;b+=n;length-=n;}
 return 0;
}
static int xks_allwrite(HFILE h,const void *p,ULONG length)
{
 ULONG n=0;ULONG rc;const char *b=(const char *)p;
 while(length){n=0;rc=DosWrite(h,(PVOID)b,length,&n);if(rc||!n)return -1;b+=n;length-=n;}
 return 0;
}
static int xks_call(XksReq *q,XksRep *r)
{
 HFILE h=0;ULONG action=0,rc;unsigned char ack=0xa5U;
 memset(r,0,sizeof(*r));q->magic=XKS_MAGIC;
 printf("SDIAG P00 cmd=%u fd=%u before DosOpen\n",q->cmd,q->fd);
 rc=DosOpen((PSZ)XKS_PIPE,&h,&action,0,FILE_NORMAL,OPEN_ACTION_OPEN_IF_EXISTS|OPEN_ACTION_FAIL_IF_NEW,
    OPEN_ACCESS_READWRITE|OPEN_SHARE_DENYNONE,(PEAOP2)0);
 if(rc){
  /* Multiple concurrent clients can exhaust the pipe instances briefly. */
  if(rc==231UL){DosWaitNPipe((PSZ)XKS_PIPE,10000UL);
   rc=DosOpen((PSZ)XKS_PIPE,&h,&action,0,FILE_NORMAL,OPEN_ACTION_OPEN_IF_EXISTS|OPEN_ACTION_FAIL_IF_NEW,
      OPEN_ACCESS_READWRITE|OPEN_SHARE_DENYNONE,(PEAOP2)0);}
 }
 if(rc){printf("SDIAG P01 DosOpen failed rc=%lu\n",rc);xks_errno=XKS_EIO;return -1;}
 printf("SDIAG P02 DosOpen OK h=%lu; writing request\n",(unsigned long)h);
 if(xks_allwrite(h,q,sizeof(*q))){
  puts("SDIAG P03 request write failed");
  DosClose(h);xks_errno=XKS_EIO;return -1;
 }
 printf("SDIAG P04 request sent; waiting for cmd=%u response\n",q->cmd);
 if(xks_allread(h,r,sizeof(*r))){
  puts("SDIAG P05 response read failed");
  DosClose(h);xks_errno=XKS_EIO;return -1;
 }
 printf("SDIAG P06 response cmd=%u status=%d len=%u magic=%08x\n",q->cmd,r->status,r->len,r->magic);
 if(r->magic!=XKS_MAGIC){DosClose(h);xks_errno=XKS_EIO;return -1;}
 /* ACK tells server the entire reply was read before it disconnects. */
 (void)xks_allwrite(h,&ack,1UL);
 DosClose(h);
 printf("SDIAG P07 close IPC for cmd=%u\n",q->cmd);
 if(r->status<0){xks_errno=-r->status;return -1;}
 xks_errno=0;return r->status;
}
static void xks_req(XksReq *q,unsigned int cmd,int fd)
{memset(q,0,sizeof(*q));q->cmd=cmd;q->fd=(unsigned int)fd;}
int xks_socket(int family,int type,int protocol)
{
 XksReq q;XksRep r;
 if(family!=XKS_AF_INET || type!=XKS_SOCK_STREAM ||
  (protocol!=0&&protocol!=XKS_IPPROTO_TCP)){xks_errno=XKS_ENOTSUP;return -1;}
 xks_req(&q,XKS_OP_SOCKET,0);return xks_call(&q,&r);
}
static int xks_addr(XksReq *q,const struct xks_sockaddr_in *a,int n)
{
 if(!a || n<(int)sizeof(*a) || a->sin_family!=XKS_AF_INET){xks_errno=XKS_EINVAL;return -1;}
 q->port=(unsigned int)xks_htons(a->sin_port);q->addr=a->sin_addr.s_addr;
 return 0;
}
int xks_bind(int fd,const struct xks_sockaddr_in *a,int n)
{
 XksReq q;XksRep r;xks_req(&q,XKS_OP_BIND,fd);
 if(xks_addr(&q,a,n))return -1;
 return xks_call(&q,&r);
}
int xks_listen(int fd,int backlog)
{
 XksReq q;XksRep r;xks_req(&q,XKS_OP_LISTEN,fd);
 q.len=(unsigned int)(backlog<1?1:backlog>8?8:backlog);return xks_call(&q,&r);
}
int xks_accept(int fd,struct xks_sockaddr_in *a,int *n)
{
 XksReq q;XksRep r;int ret;
 xks_req(&q,XKS_OP_ACCEPT,fd);ret=xks_call(&q,&r);
 if(ret>=0 && a && n){
  int length=*n;
  if(length>=(int)sizeof(*a)){
   if(xks_getpeername(ret,a,&length)==0)*n=length;
   else *n=0;
  }else *n=0;
 }
 return ret;
}
int xks_connect(int fd,const struct xks_sockaddr_in *a,int n)
{
 XksReq q;XksRep r;xks_req(&q,XKS_OP_CONNECT,fd);
 if(xks_addr(&q,a,n))return -1;
 if(!q.port){xks_errno=XKS_EINVAL;return -1;}
 return xks_call(&q,&r);
}
int xks_send(int fd,const void *buf,int len,int flags)
{
 XksReq q;XksRep r;int n=0,rc;
 if(!buf || len<0 || flags){xks_errno=XKS_EINVAL;return -1;}
 while(n<len){
  int part=len-n;if(part>XKS_CHUNK)part=XKS_CHUNK;
  xks_req(&q,XKS_OP_SEND,fd);q.len=(unsigned int)part;
  memcpy(q.data,(const char *)buf+n,(size_t)part);
  rc=xks_call(&q,&r);if(rc<0)return n?n:-1;
  if(!rc)break;
  n+=rc;
 }
 return n;
}
int xks_recv(int fd,void *buf,int len,int flags)
{
 XksReq q;XksRep r;int rc;
 if(!buf || len<0 || flags){xks_errno=XKS_EINVAL;return -1;}
 if(!len)return 0;
 xks_req(&q,XKS_OP_RECV,fd);q.len=(unsigned int)(len>XKS_CHUNK?XKS_CHUNK:len);
 rc=xks_call(&q,&r);if(rc<0)return -1;
 if(rc>(int)q.len || rc>(int)r.len){xks_errno=XKS_EIO;return -1;}
 memcpy(buf,r.data,(size_t)rc);return rc;
}
int xks_close(int fd)
{XksReq q;XksRep r;xks_req(&q,XKS_OP_CLOSE,fd);return xks_call(&q,&r);}
/* Stage 19 client extensions. All calls use the same Stage 18 wire records. */
int xks_fcntl(int fd,int cmd,int val)
{
 XksReq q;XksRep r;int rc;
 xks_req(&q,XKS_OP_SETNB,fd);
 if(cmd==XKS_F_GETFL){q.port=0;rc=xks_call(&q,&r);
  return rc<0?-1:(rc?XKS_O_NONBLOCK:0);}
 if(cmd!=XKS_F_SETFL || (val&~XKS_O_NONBLOCK)){
  xks_errno=XKS_EINVAL;return -1;
 }
 q.port=1;q.len=(val&XKS_O_NONBLOCK)?1U:0U;
 return xks_call(&q,&r);
}
int xks_ioctl(int fd,unsigned int command,int *arg)
{
 XksReq q;XksRep r;int rc;
 if(!arg || (command!=XKS_FIONBIO && command!=XKS_FIONREAD)){
  xks_errno=XKS_EINVAL;return -1;
 }
 xks_req(&q,XKS_OP_IOCTL,fd);q.port=command;
 memcpy(q.data,arg,sizeof(*arg));q.len=sizeof(*arg);
 rc=xks_call(&q,&r);
 if(rc<0)return -1;
 if(r.len!=sizeof(*arg)){xks_errno=XKS_EIO;return -1;}
 memcpy(arg,r.data,sizeof(*arg));return 0;
}
int xks_poll(XksPollFd *fds,int nfds,int ms)
{
 XksReq q;XksRep r;int rc;unsigned int n;
 if(nfds<0 || nfds>XKS_MAXPOLL || (nfds && !fds) || ms< -1){
  xks_errno=XKS_EINVAL;return -1;
 }
 n=(unsigned int)nfds*sizeof(XksPollFd);
 if(n>XKS_CHUNK){xks_errno=XKS_EINVAL;return -1;}
 xks_req(&q,XKS_OP_POLL,0);q.port=(unsigned int)ms;q.len=(unsigned int)nfds;
 if(n)memcpy(q.data,fds,n);
 rc=xks_call(&q,&r);
 if(rc<0)return -1;
 if(r.len!=n){xks_errno=XKS_EIO;return -1;}
 if(n)memcpy(fds,r.data,n);
 return rc;
}
void xks_fd_zero(xks_fd_set *s){if(s)memset(s,0,sizeof(*s));}
void xks_fd_setbit(int fd,xks_fd_set *s)
{if(s && fd>=0 && fd<XKS_FD_SETSIZE)s->bits[fd/32]|=(1U<<(fd%32));}
void xks_fd_clrbit(int fd,xks_fd_set *s)
{if(s && fd>=0 && fd<XKS_FD_SETSIZE)s->bits[fd/32]&=~(1U<<(fd%32));}
int xks_fd_isset(int fd,const xks_fd_set *s)
{return s && fd>=0 && fd<XKS_FD_SETSIZE && (s->bits[fd/32]&(1U<<(fd%32)))!=0;}
int xks_select(int nfds,xks_fd_set *rd,xks_fd_set *wr,xks_fd_set *ex,
 const struct xks_timeval *tv)
{
 XksPollFd p[XKS_MAXPOLL];int n=0,i,ms=-1,rc,count=0;
 if(nfds<0 || nfds>XKS_FD_SETSIZE){xks_errno=XKS_EINVAL;return -1;}
 if(tv){
  if(tv->tv_sec<0 || tv->tv_usec<0 || tv->tv_usec>=1000000L){
   xks_errno=XKS_EINVAL;return -1;
  }
  if(tv->tv_sec>2147482L)ms=2147483647;
  else ms=(int)(tv->tv_sec*1000L+(tv->tv_usec+999L)/1000L);
 }
 for(i=0;i<nfds;i++){
  unsigned short ev=0;
  if(xks_fd_isset(i,rd))ev|=XKS_POLLIN;
  if(xks_fd_isset(i,wr))ev|=XKS_POLLOUT;
  if(xks_fd_isset(i,ex))ev|=XKS_POLLERR;
  if(ev){if(n==XKS_MAXPOLL){xks_errno=XKS_EINVAL;return -1;}
   p[n].fd=i;p[n].events=ev;p[n].revents=0;n++;}
 }
 rc=xks_poll(p,n,ms);
 if(rc<0)return -1;
 /* A bad descriptor makes select fail, unlike poll's POLLNVAL. */
 for(i=0;i<n;i++)if(p[i].revents&XKS_POLLNVAL){xks_errno=XKS_EBADF;return -1;}
 if(rd)xks_fd_zero(rd);
 if(wr)xks_fd_zero(wr);
 if(ex)xks_fd_zero(ex);
 for(i=0;i<n;i++){
  unsigned short ev=p[i].revents;int ready=0;
  if(rd && (ev&(XKS_POLLIN|XKS_POLLHUP|XKS_POLLERR)) && (p[i].events&XKS_POLLIN)){
   xks_fd_setbit(p[i].fd,rd);ready=1;}
  if(wr && (ev&(XKS_POLLOUT|XKS_POLLERR)) && (p[i].events&XKS_POLLOUT)){
   xks_fd_setbit(p[i].fd,wr);ready=1;}
  if(ex && (ev&XKS_POLLERR) && (p[i].events&XKS_POLLERR)){
   xks_fd_setbit(p[i].fd,ex);ready=1;}
  if(ready)count++;
 }
 return count;
}
int xks_getsockopt(int fd,int level,int opt,int *val,int *len)
{
 XksReq q;XksRep r;int rc;
 if(!val||!len||*len<(int)sizeof(int)){xks_errno=XKS_EINVAL;return -1;}
 xks_req(&q,XKS_OP_GETOPT,fd);q.port=(unsigned int)level;q.addr=(unsigned int)opt;
 rc=xks_call(&q,&r);if(rc<0)return -1;
 if(r.len!=sizeof(int)){xks_errno=XKS_EIO;return -1;}
 memcpy(val,r.data,sizeof(*val));*len=sizeof(*val);return 0;
}
int xks_setsockopt(int fd,int level,int opt,const int *val,int len)
{
 XksReq q;XksRep r;
 if(!val||len!=(int)sizeof(int)){xks_errno=XKS_EINVAL;return -1;}
 xks_req(&q,XKS_OP_SETOPT,fd);q.port=(unsigned int)level;q.addr=(unsigned int)opt;
 memcpy(q.data,val,sizeof(*val));q.len=sizeof(*val);
 return xks_call(&q,&r);
}
static int xks_name(int fd,int cmd,struct xks_sockaddr_in *a,int *length)
{
 XksReq q;XksRep r;XksName name;int rc;
 if(!a || !length || *length<(int)sizeof(*a)){xks_errno=XKS_EINVAL;return -1;}
 xks_req(&q,(unsigned int)cmd,fd);rc=xks_call(&q,&r);
 if(rc<0)return -1;
 if(r.len!=sizeof(name)){xks_errno=XKS_EIO;return -1;}
 memcpy(&name,r.data,sizeof(name));memset(a,0,sizeof(*a));
 a->sin_family=XKS_AF_INET;a->sin_port=xks_htons((unsigned short)name.port);
 a->sin_addr.s_addr=name.addr;*length=sizeof(*a);return 0;
}
int xks_getsockname(int fd,struct xks_sockaddr_in *a,int *n)
{return xks_name(fd,XKS_OP_NAME,a,n);}
int xks_getpeername(int fd,struct xks_sockaddr_in *a,int *n)
{return xks_name(fd,XKS_OP_PEER,a,n);}
int xks_shutdown(int fd,int how)
{
 XksReq q;XksRep r;
 if(how<0 || how>2){xks_errno=XKS_EINVAL;return -1;}
 xks_req(&q,XKS_OP_SHUTDOWN,fd);q.len=(unsigned int)how;
 return xks_call(&q,&r);
}

/* Ping is a standalone XKSOCK RPC; it does not create a TCP descriptor. */
int xks_ping(const char *ip,unsigned int *rtt_ms)
{
 XksReq q;XksRep r;int rc;
 if(!ip || !rtt_ms){xks_errno=XKS_EINVAL;return -1;}
 xks_req(&q,XKS_OP_PING,0);q.addr=xks_inet_addr(ip);
 if(q.addr==0xffffffffU){xks_errno=XKS_EINVAL;return -1;}
 rc=xks_call(&q,&r);
 if(rc<0)return -1;
 if(r.len!=sizeof(unsigned int)){xks_errno=XKS_EIO;return -1;}
 memcpy(rtt_ms,r.data,sizeof(unsigned int));
 return 0;
}

/* TCPSTACK resolves using its own NETWORK.CNF; no client DNS settings. */
int xks_resolve(const char *name,unsigned char *addresses,int max_addresses)
{
 XksReq q;XksRep r;size_t n;int rc;
 if(!name || !addresses || max_addresses<1 || max_addresses>4){xks_errno=XKS_EINVAL;return -1;}
 n=strlen(name)+1;
 if(n<2 || n>253){xks_errno=XKS_EINVAL;return -1;}
 xks_req(&q,XKS_OP_RESOLVE,0);q.len=(unsigned int)n;
 memcpy(q.data,name,n);
 rc=xks_call(&q,&r);
 if(rc<1)return -1;
 if(rc>4 || r.len!=(unsigned int)(rc*4)){xks_errno=XKS_EIO;return -1;}
 if(rc>max_addresses)rc=max_addresses;
 memcpy(addresses,r.data,(size_t)(rc*4));return rc;
}
