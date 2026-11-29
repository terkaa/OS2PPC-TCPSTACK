/* Test RFC 1035 A answer parsing, response framing, invalid packets. */
#include <stdio.h>
#include <string.h>
int xks_dns_encode_test(const char *,unsigned char *,int,int);
int xks_dns_parse_test(const unsigned char *,int,int,unsigned char *,int);
static int fail=0;
static void check(int v,const char *s){printf("%s %s\n",v?"PASS":"FAIL",s);if(!v)fail++;}
int main(void)
{
 unsigned char q[300],r[300],out[16];int n,i,got;
 n=xks_dns_encode_test("xk.test",q,sizeof(q),0x4321);
 check(n==25 && q[0]==0x43 && q[1]==0x21 && q[12]==2 && q[15]==4,
    "encoded DNS/TCP A question");
 check(xks_dns_encode_test("a..b",q,sizeof(q),3)<0,"empty label rejected");
 check(xks_dns_encode_test("-name.com",q,sizeof(q),3)<0,"invalid leading dash rejected");
 check(xks_dns_encode_test("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa.com",q,sizeof(q),3)<0,
       "label longer than 63 rejected");
 n=xks_dns_encode_test("xk.test",q,sizeof(q),0x4321);
 memcpy(r,q,(size_t)n);r[2]=0x81;r[3]=0x80;r[6]=0;r[7]=2;
 i=n;
 r[i++]=0xc0;r[i++]=0x0c;r[i++]=0;r[i++]=1;r[i++]=0;r[i++]=1;
 r[i++]=0;r[i++]=0;r[i++]=0;r[i++]=30;r[i++]=0;r[i++]=4;
 r[i++]=10;r[i++]=10;r[i++]=20;r[i++]=30;
 r[i++]=0xc0;r[i++]=0x0c;r[i++]=0;r[i++]=1;r[i++]=0;r[i++]=1;
 r[i++]=0;r[i++]=0;r[i++]=0;r[i++]=30;r[i++]=0;r[i++]=4;
 r[i++]=10;r[i++]=10;r[i++]=20;r[i++]=31;
 got=xks_dns_parse_test(r,i,0x4321,out,4);
 check(got==2 && out[0]==10 && out[3]==30 && out[7]==31,
       "multiple DNS A answers parsed");
 check(xks_dns_parse_test(r,i,0x1234,out,4)<0,"mismatched transaction ID rejected");
 check(xks_dns_parse_test(r,i-1,0x4321,out,4)<0,"truncated RDATA rejected");
 r[3]=0x83;check(xks_dns_parse_test(r,i,0x4321,out,4)<0,"NXDOMAIN rejected");r[3]=0x80;
 r[2]|=2;check(xks_dns_parse_test(r,i,0x4321,out,4)<0,"truncated DNS response rejected");r[2]&=~2;
 r[12]=0xc0; r[13]=0xff;
 check(xks_dns_parse_test(r,i,0x4321,out,4)<0,"invalid question pointer rejected");
 printf("DNS WIRE TEST %s errors=%d\n",fail?"FAIL":"PASS",fail);
 return fail?1:0;
}
