/* C89 mock socket backend: two passive listings and their replies. */
#include <stdio.h>
#include <string.h>
#include "XKSOCK.H"
int xks_errno=0;
static int nextfd=20, req=0, active=0, ctlpos=0, datapos=0;
static char ctl[4096];
static const char *listing="ABC.TXT\r\n";
static void reply(const char *s)
{ strcat(ctl,s); }
unsigned short xks_htons(unsigned short n)
{ return (unsigned short)((n<<8)|(n>>8)); }
unsigned int xks_inet_addr(const char *s)
{ (void)s; return 0x0100007fU; }
int xks_socket(int a,int b,int c)
{(void)a;(void)b;(void)c;return nextfd++;}
int xks_connect(int fd,const struct xks_sockaddr_in *a,int n)
{(void)fd;(void)a;(void)n;xks_errno=XKS_EINPROGRESS;return -1;}
int xks_fcntl(int fd,int c,int v)
{(void)fd;(void)c;(void)v;return 0;}
int xks_poll(XksPollFd *p,int n,int t)
{(void)n;(void)t;p->revents=XKS_POLLOUT;return 1;}
int xks_getsockopt(int fd,int l,int o,int *v,int *sz)
{(void)fd;(void)l;(void)o;(void)sz;*v=0;return 0;}
int xks_setsockopt(int fd,int l,int o,const int *v,int n)
{(void)fd;(void)l;(void)o;(void)v;(void)n;return 0;}
int xks_close(int fd)
{(void)fd;return 0;}
int xks_recv(int fd,void *v,int n,int flags)
{
 int available,cnt;char *b=(char*)v;(void)flags;
 if(fd!=20){
  available=(int)strlen(listing)-datapos;
  if(available<=0){datapos=0;return 0;}
  cnt=available<n?available:n;memcpy(b,listing+datapos,(size_t)cnt);datapos+=cnt;return cnt;
 }
 available=(int)strlen(ctl)-ctlpos;
 if(available<=0)return 0;
 cnt=available<n?available:n;memcpy(b,ctl+ctlpos,(size_t)cnt);ctlpos+=cnt;return cnt;
}
int xks_send(int fd,const void *v,int n,int flags)
{
 const char *s=(const char*)v;
 (void)flags;
 if(fd!=20)return n;
 if(n>=4 && !strncmp(s,"USER",4))reply("331 Password required\r\n");
 else if(n>=4 && !strncmp(s,"PASS",4))reply("230 Logged in\r\n");
 else if(n>=4 && !strncmp(s,"TYPE",4))reply("200 Type set\r\n");
 else if(n>=4 && !strncmp(s,"PASV",4))reply("227 Entering Passive Mode (127,0,0,1,200,7)\r\n");
 else if(n>=4 && !strncmp(s,"NLST",4)){
  req++; active=1;datapos=0;reply("150 Data opening\r\n226 Done\r\n");
 }
 else if(n>=4 && !strncmp(s,"LIST",4)){
  req++; active=2;datapos=0;reply("150 Data opening\r\n226 Done\r\n");
 }
 else if(n>=4 && !strncmp(s,"QUIT",4))reply("221 Bye\r\n");
 else {fprintf(stderr,"UNEXPECTED COMMAND: %.*s",n,s);return -1;}
 if(req==1 && active!=1){fputs("first transfer must use NLST\n",stderr);return -1;}
 if(req==2 && active!=2){fputs("second transfer must use LIST\n",stderr);return -1;}
 if(req>2){fputs("extra transfer\n",stderr);return -1;}
 return n;
}
/* Initialize fake greeting before entering main. */
#if defined(__GNUC__)
__attribute__((constructor)) static void init_ftp(void)
{reply("220 Test FTP\r\n");}
#endif
