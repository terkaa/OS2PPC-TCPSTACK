/* Host-only linker stubs for checking FTPCLI option/logging behavior.
 * This DOES NOT implement a TCP or named-pipe server. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <os2.h>
#include "XKLOG.H"
#include "XKSOCK.H"
int xks_errno=XKS_EIO;
unsigned short xks_htons(unsigned short n)
{return (unsigned short)((n<<8)|(n>>8));}
unsigned int xks_inet_addr(const char *s)
{
 unsigned a,b,c,d;
 if(!s || sscanf(s,"%u.%u.%u.%u",&a,&b,&c,&d)!=4)return 0xffffffffU;
 if(a>255 || b>255 || c>255 || d>255)return 0xffffffffU;
 return (a<<24)|(b<<16)|(c<<8)|d;
}
int xks_socket(int f,int t,int p)
{
 (void)f;(void)t;(void)p;
 puts("SDIAG STUB socket called (no TCP backend)");
 xks_errno=XKS_EIO;
 if(getenv("TEST_INT"))(void)test_signal(XCPT_SIGNAL_INTR);
 return -1;
}
int xks_fcntl(int fd,int cmd,int val)
{(void)fd;(void)cmd;(void)val;return -1;}
int xks_connect(int fd,const struct xks_sockaddr_in *a,int n)
{(void)fd;(void)a;(void)n;return -1;}
int xks_poll(XksPollFd *f,int n,int ms)
{(void)f;(void)n;(void)ms;return -1;}
int xks_getsockopt(int fd,int lvl,int opt,int *v,int *n)
{(void)fd;(void)lvl;(void)opt;(void)v;(void)n;return -1;}
int xks_setsockopt(int fd,int lvl,int opt,const int *v,int n)
{(void)fd;(void)lvl;(void)opt;(void)v;(void)n;return -1;}
int xks_close(int fd)
{(void)fd;return 0;}
int xks_recv(int fd,void *b,int n,int flags)
{(void)fd;(void)b;(void)n;(void)flags;return -1;}
int xks_send(int fd,const void *b,int n,int flags)
{(void)fd;(void)b;(void)n;(void)flags;return -1;}
