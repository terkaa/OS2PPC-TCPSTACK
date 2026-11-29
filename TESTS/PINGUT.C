/* Host test stub for PING's command line; not actual ICMP wire traffic. */
#include <os2.h>
#include "XKSOCK.H"
#include <string.h>
#include <stdlib.h>
int xks_errno=0;
unsigned int xks_inet_addr(const char *s){return !strcmp(s,"192.168.0.12")?0x0c00a8c0U:0xffffffffU;}
int xks_ping(const char *ip,unsigned int *ms){
 static int n=0;
 if(strcmp(ip,"192.168.0.12")){xks_errno=XKS_EINVAL;return -1;}
 *ms=(unsigned int)(100+10*n++);
 if(getenv("TEST_INT") && n==2)(void)test_signal(XCPT_SIGNAL_INTR);
 return 0;
}
ULONG DosSleep(ULONG n){(void)n;return 0;}
