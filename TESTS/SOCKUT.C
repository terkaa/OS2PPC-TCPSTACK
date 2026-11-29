/* Stage 18 client wire protocol unit test on host, not PowerStack TCP. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "XKSOCK.H"
#include "OS2MIN.H"
static XksReq last;
static XksRep reply;
static int calls=0,send_bytes=0,acks=0,errors=0;
static void check(int ok,const char *label)
{printf("%s %s\n",ok?"PASS":"FAIL",label);if(!ok)errors++;}
ULONG DosOpen(PSZ path,HFILE *handle,ULONG *act,ULONG init,ULONG attr,
 ULONG flags,ULONG access,PEAOP2 ea)
{
 (void)init;(void)attr;(void)flags;(void)access;(void)ea;(void)act;
 if(strcmp(path,XKS_PIPE))return 5;
 *handle=1;return 0;
}
ULONG DosWaitNPipe(PSZ path,ULONG ms){(void)path;(void)ms;return 0;}
ULONG DosClose(HFILE h){(void)h;return 0;}
ULONG DosWrite(HFILE h,PVOID p,ULONG cb,ULONG *n)
{
 (void)h;
 if(cb==1 && *(unsigned char *)p==0xa5U){acks++;*n=1;return 0;}
 if(cb!=sizeof(last)){errors++;return 5;}
 memcpy(&last,p,sizeof(last));calls++;
 memset(&reply,0,sizeof(reply));reply.magic=XKS_MAGIC;
 if(last.magic!=XKS_MAGIC){errors++;reply.status=-XKS_EINVAL;}
 else if(last.cmd==XKS_OP_SOCKET)reply.status=20;
 else if(last.cmd==XKS_OP_ACCEPT)reply.status=21;
 else if(last.cmd==XKS_OP_SEND){reply.status=(int)last.len;send_bytes+=last.len;}
 else if(last.cmd==XKS_OP_RECV){reply.status=4;reply.len=4;memcpy(reply.data,"PONG",4);}
 else if(last.cmd==XKS_OP_POLL){
  XksPollFd *p=(XksPollFd *)reply.data;
  reply.status=1;reply.len=last.len*sizeof(XksPollFd);
  memcpy(reply.data,last.data,reply.len);
  if(last.len)p[0].revents=XKS_POLLIN;
 }
 else if(last.cmd==XKS_OP_RESOLVE){
  const unsigned char a[8]={10,10,20,30,10,10,20,31};
  if(last.len!=8 || strcmp((char *)last.data,"xk.test")){
   reply.status=-XKS_EINVAL;
  } else {reply.status=2;reply.len=8;memcpy(reply.data,a,8);}
 }
 else if(last.cmd==XKS_OP_GETOPT){
  int opt=(last.addr==XKS_SO_ERROR)?0:XKS_SOCK_STREAM;
  reply.status=0;reply.len=sizeof(opt);memcpy(reply.data,&opt,sizeof(opt));
 }
 else if(last.cmd==XKS_OP_IOCTL){
  int bytes=41;reply.status=0;reply.len=sizeof(bytes);
  memcpy(reply.data,&bytes,sizeof(bytes));
 }
 else if(last.cmd==XKS_OP_NAME || last.cmd==XKS_OP_PEER){
  XksName n;n.addr=0x01020304U;n.port=21;reply.len=sizeof(n);
  memcpy(reply.data,&n,sizeof(n));reply.status=0;
 }
 else reply.status=0;
 *n=cb;return 0;
}
ULONG DosRead(HFILE h,PVOID p,ULONG cb,ULONG *n)
{
 (void)h;
 if(cb!=sizeof(reply)){errors++;return 5;}
 memcpy(p,&reply,sizeof(reply));*n=cb;return 0;
}
int main(void)
{
 int fd,rc,v,len;char out[1600],in[10];unsigned int ip;unsigned char addrs[16];
 XksPollFd pd;struct xks_sockaddr_in peer;
 xks_fd_set rd,wr;struct xks_timeval tv;
 struct xks_sockaddr_in a;unsigned char *p;
 memset(&a,0,sizeof(a));a.sin_family=XKS_AF_INET;
 ip=xks_inet_addr("192.168.10.7");p=(unsigned char *)&ip;
 check(p[0]==192 && p[1]==168 && p[2]==10 && p[3]==7,"IPv4 bytes ordered");
 check(xks_inet_addr("1.2.3.256")==0xffffffffU,"invalid address rejected");
 check(sizeof(XksReq)==1048 && sizeof(XksRep)==1036,"fixed IPC frame sizes");
 fd=xks_socket(XKS_AF_INET,XKS_SOCK_STREAM,0);
 check(fd==20 && last.cmd==XKS_OP_SOCKET,"socket request");
 a.sin_addr.s_addr=ip;a.sin_port=xks_htons(21);
 check(xks_connect(fd,&a,sizeof(a))==0 && last.cmd==XKS_OP_CONNECT
     && last.port==21 && last.addr==ip,"connect request IPv4 port 21");
 memset(out,'A',sizeof(out));rc=xks_send(fd,out,1500,0);
 check(rc==1500 && send_bytes==1500 && last.len==476,"send segments at 1024");
 memset(in,0,sizeof(in));rc=xks_recv(fd,in,8,0);
 check(rc==4 && memcmp(in,"PONG",4)==0,"receive response payload");
 check(xks_close(fd)==0 && last.cmd==XKS_OP_CLOSE,"close request");
 check(xks_fcntl(fd,XKS_F_SETFL,XKS_O_NONBLOCK)==0 && last.cmd==XKS_OP_SETNB,
  "enable nonblocking");
 check(xks_fcntl(fd,XKS_F_GETFL,0)==0 && last.cmd==XKS_OP_SETNB,
  "read nonblocking flags");
 v=0;check(xks_ioctl(fd,XKS_FIONREAD,&v)==0 && v==41,"query FIONREAD");
 pd.fd=fd;pd.events=XKS_POLLIN;pd.revents=0;
 check(xks_poll(&pd,1,0)==1 && (pd.revents&XKS_POLLIN),"readiness poll");
 xks_fd_zero(&rd);xks_fd_zero(&wr);xks_fd_setbit(fd,&rd);tv.tv_sec=0;tv.tv_usec=0;
 check(xks_select(fd+1,&rd,&wr,0,&tv)==1 && xks_fd_isset(fd,&rd),"select readiness");
 len=sizeof(v);v=-1;
 check(xks_getsockopt(fd,XKS_SOL_SOCKET,XKS_SO_ERROR,&v,&len)==0 && v==0,
  "SO_ERROR query");
 v=200;check(xks_setsockopt(fd,XKS_SOL_SOCKET,XKS_SO_RCVTIMEO,&v,sizeof(v))==0,
  "SO_RCVTIMEO set");
 len=sizeof(peer);
 check(xks_getpeername(fd,&peer,&len)==0 && peer.sin_addr.s_addr==0x01020304U
    && xks_htons(peer.sin_port)==21,"peer address query");
 rc=xks_resolve("xk.test",addrs,4);
 check(rc==2 && last.cmd==XKS_OP_RESOLVE && addrs[0]==10 && addrs[3]==30 && addrs[7]==31,
       "hostname resolution RPC returns two A records");
 check(calls==15 && acks==15,"command count and reply ACKs");
 printf("SOCKET CLIENT UNIT: %s (%d errors)\n",errors?"FAIL":"PASS",errors);
 return errors?1:0;
}
