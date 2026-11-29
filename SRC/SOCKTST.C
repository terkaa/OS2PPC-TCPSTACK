/* Stage 19: outbound TCP, nonblocking connect, poll, and FTP banner probe. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "XKSOCK.H"
#include "XKESC.H"
int main(int argc,char **argv)
{
 int fd,n,nb=1,base=1,rc,opt,sz;char reply[1025];
 struct xks_sockaddr_in addr,peer;XksPollFd pd;
 if(argc==4 && strcmp(argv[1],"-n")==0){nb=1;base=2;}
 if(argc==4 && strcmp(argv[1],"-b")==0){nb=0;base=2;}
 if(argc!=base+2){puts("Usage: SOCKTST [-n|-b] IP PORT (default -n)");return 2;}
 setvbuf(stdout,(char *)0,_IONBF,0);
 if(xkesc_start()!=0)puts("Warning: Esc keyboard monitor unavailable");
 puts("SDIAG V1: diagnostic SOCKTST; default nonblocking TCP, -b blocking");
 memset(&addr,0,sizeof(addr));addr.sin_family=XKS_AF_INET;
 addr.sin_addr.s_addr=xks_inet_addr(argv[base]);
 addr.sin_port=xks_htons((unsigned short)atoi(argv[base+1]));
 if(addr.sin_addr.s_addr==0xffffffffU || !addr.sin_port){puts("Invalid address or port");return 2;}
 puts("SDIAG S00 before socket()");
 fd=xks_socket(XKS_AF_INET,XKS_SOCK_STREAM,0);
 if(fd<0){printf("socket error=%d\n",xks_errno);return 3;}
 printf("socket fd=%d\n",fd);fflush(stdout);
 if(xkesc_requested())goto fail;
 if(nb)puts("SDIAG S10 before nonblocking fcntl");
 if(nb && xks_fcntl(fd,XKS_F_SETFL,XKS_O_NONBLOCK)<0){
  printf("nonblock error=%d\n",xks_errno);goto fail;}
 printf("SDIAG S20 before connect fd=%d nonblock=%d\n",fd,nb);
 rc=xks_connect(fd,&addr,sizeof(addr));
 printf("SDIAG S21 connect returned rc=%d errno=%d\n",rc,xks_errno);
 if(nb && rc<0 && xks_errno==XKS_EINPROGRESS){
  puts("connect in progress; polling up to 15 s");fflush(stdout);
  pd.fd=fd;pd.events=XKS_POLLOUT|XKS_POLLERR;pd.revents=0;
  puts("SDIAG S30 before poll 15000ms");
  rc=xks_poll(&pd,1,15000);
  printf("poll rc=%d revents=%04x errno=%d\n",rc,pd.revents,xks_errno);
  if(rc<=0)goto fail;
  puts("SDIAG S31 poll returned");
  opt=-1;sz=sizeof(opt);
  if(xks_getsockopt(fd,XKS_SOL_SOCKET,XKS_SO_ERROR,&opt,&sz)<0 || opt){
   printf("SO_ERROR=%d errno=%d\n",opt,xks_errno);goto fail;}
  if(xks_fcntl(fd,XKS_F_SETFL,0)<0){
   printf("clear nonblock error=%d\n",xks_errno);goto fail;}
 }else if(rc<0){printf("connect error=%d\n",xks_errno);goto fail;}
 if(xkesc_requested())goto fail;
 puts("SDIAG S40 TCP connected; checking peer");
 sz=sizeof(peer);
 if(xks_getpeername(fd,&peer,&sz)==0)
  printf("peer port=%u\n",(unsigned)xks_htons(peer.sin_port));
 else printf("getpeername status=%d\n",xks_errno);
 puts("TCP connected; waiting for banner");fflush(stdout);
 opt=5000;
 if(xks_setsockopt(fd,XKS_SOL_SOCKET,XKS_SO_RCVTIMEO,&opt,sizeof(opt))<0)
  printf("SDIAG S41 SO_RCVTIMEO setup failed errno=%d\n",xks_errno);
 puts("SDIAG S42 before recv (5s receive timeout requested)");
 if(xkesc_requested())goto fail;
 n=xks_recv(fd,reply,1024,0);
 if(n<0){printf("recv error=%d\n",xks_errno);goto fail;}
 reply[n]=0;printf("received %d bytes: %s\n",n,reply);
 xkesc_stop();
 if(xks_close(fd))printf("close error=%d\n",xks_errno);
 return 0;
fail:
 xkesc_stop();
 (void)xks_close(fd);return 4;
}
