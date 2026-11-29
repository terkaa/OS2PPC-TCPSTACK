/* Loopback alias separated from XKSRV.C for old HCOPPC compiler. */
#include <stdio.h>
extern const char *xk_graph_live_ip(void);
/* addr is an IPv4 byte sequence in network order. */
int xk_loop_alias(unsigned int *addr)
{
 unsigned char *p=(unsigned char *)addr;
 unsigned int a,b,c,d;
 const char *ip;
 if(!addr)return -1;
 if(p[0]!=127U || p[1]!=0U || p[2]!=0U || p[3]!=1U)return 0;
 ip=xk_graph_live_ip();
 if(!ip || sscanf(ip,"%u.%u.%u.%u",&a,&b,&c,&d)!=4)return -1;
 if(a>255U || b>255U || c>255U || d>255U)return -1;
 p[0]=(unsigned char)a;p[1]=(unsigned char)b;
 p[2]=(unsigned char)c;p[3]=(unsigned char)d;
 return 1;
}
