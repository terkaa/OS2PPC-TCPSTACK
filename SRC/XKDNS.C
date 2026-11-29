/* TCPSTACK DNS A resolver (DNS/TCP, RFC 1035 + RFC 7766 framing).
 * The only server address comes from validated NETWORK.CNF via XKGRAPH.
 * No OS/2 x86 TCP/IP calls, no client-side DNS configuration.
 * C89-compatible; also compiled as a Linux wire-codec unit test.
 */
#include <string.h>
#include <ctype.h>
#define DNS_LIMIT 2048
#define DNS_REPLY 4
static unsigned short dns_get16(const unsigned char *p)
{return (unsigned short)(((unsigned int)p[0]<<8)|p[1]);}
static void dns_put16(unsigned char *p,unsigned int v)
{p[0]=(unsigned char)(v>>8);p[1]=(unsigned char)v;}
static int dns_encode(const char *host,unsigned char *out,int cap,unsigned int id)
{
 const char *s,*p;int n,pos=12,total=0;
 if(!host||!*host || !out || cap<20)return -1;
 memset(out,0,(size_t)cap);
 dns_put16(out,id);out[2]=1;out[5]=1; /* RD, QDCOUNT=1 */
 p=host;
 while(*p){
  s=p;while(*p && *p!='.')p++;
  n=(int)(p-s);total+=n+1;
  if(n<1 || n>63 || total>253 || pos+n+6>cap)return -1;
  if(*s=='-' || p[-1]=='-')return -1;
  out[pos++]=(unsigned char)n;
  while(s<p){unsigned char ch=(unsigned char)*s++;
   if(!isalnum(ch) && ch!='-')return -1;
   out[pos++]=ch;
  }
  if(*p=='.'){p++;if(!*p)break;} /* absolute trailing dot */
 }
 out[pos++]=0;dns_put16(out+pos,1);dns_put16(out+pos+2,1);
 return pos+4;
}
static int dns_skip(const unsigned char *p,int len,int pos)
{
 int count=0,c;
 while(pos<len && count++<128){
  c=p[pos++];
  if(!c)return pos;
  if((c&0xc0)==0xc0){
   int offset;
   if(pos>=len)return -1;
   offset=((c&0x3f)<<8)|p[pos];
   if(offset<12 || offset>=pos-1 || offset>=len)return -1;
   return pos+1;
  }
  if((c&0xc0)!=0 || pos+c>len)return -1;
  pos+=c;
 }
 return -1;
}
/* Return number of A records, -1 if malformed/NXDOMAIN/no A.
 * Parsing is strictly bounded by the declared DNS/TCP frame length. */
static int dns_parse(const unsigned char *p,int len,unsigned int id,
 unsigned char *out,int cap)
{
 int i,n,pos,ans,atype,acl,rdlen,count=0;
 if(!p || !out || cap<1 || cap>DNS_REPLY || len<12 || len>DNS_LIMIT)return -1;
 if(dns_get16(p)!=((unsigned short)id) || !(p[2]&0x80) ||
    (p[2]&0x02) || (p[3]&0x0f) || dns_get16(p+4)!=1)return -1;
 pos=dns_skip(p,len,12);if(pos<0||pos+4>len)return -1;
 if(dns_get16(p+pos)!=1 || dns_get16(p+pos+2)!=1)return -1;
 pos+=4;ans=(int)dns_get16(p+6);
 /* Keep loop bounded by actual length, even if count is 65535. */
 if(ans>len/11)return -1;
 for(i=0;i<ans;i++){
  n=dns_skip(p,len,pos);if(n<0||n+10>len)return -1;
  atype=dns_get16(p+n);acl=dns_get16(p+n+2);
  rdlen=dns_get16(p+n+8);pos=n+10;
  if(rdlen>len-pos)return -1;
  if(atype==1 && acl==1 && rdlen==4 && count<cap){
   memcpy(out+count*4,p+pos,4);count++;
  }
  pos+=rdlen;
 }
 return count?count:-1;
}
#ifndef XKS_DNS_UNIT
#define INCL_DOSSEMAPHORES
#define INCL_DOSSYSINFO
#include <os2.h>
#ifndef QSV_MS_COUNT
#define QSV_MS_COUNT 14UL
#endif
#include "XKERNEL.H"
#include "TCP.H"
#include "XKCORE.H"
#include "XKSOCK.H"
#include <stdio.h>
#include "XKLOG.H"
typedef struct {
 HEV event;
 unsigned char response[DNS_LIMIT+2];
 int have,failed;
} DnsCtx;
static unsigned char dns_server[4];
static int dns_ready=0;
static unsigned int dns_next_id=0x1900;
extern XObj xks_dns_get_tcp(void);
static ULONG dns_tick(void)
{ULONG t=0; (void)DosQuerySysInfo(QSV_MS_COUNT,QSV_MS_COUNT,&t,sizeof(t));return t;}
static int dns_parse_ip(const char *s,unsigned char *out)
{
 int i;unsigned int v;
 if(!s||!*s)return 0;
 for(i=0;i<4;i++){
  if(!isdigit((unsigned char)*s))return 0;
  v=0;do{v=v*10+(*s++-'0');if(v>255)return 0;}
    while(isdigit((unsigned char)*s));
  out[i]=(unsigned char)v;
  if(i<3){if(*s++!='.')return 0;}
 }
 return *s==0;
}
void xks_dns_config(const char *ip)
{
 dns_ready=dns_parse_ip(ip,dns_server);
 if(dns_ready)printf("XKS DNS: configured resolver %s:53 (TCP)\n",ip);
 else puts("XKS DNS: no DNS server configured");
}
static xkern_return_t dns_demux(XObj up,XObj sess,Msg *m)
{
 DnsCtx *ctx=(DnsCtx *)up->state;long len=msgLen(m);(void)sess;
 if(!ctx)return XK_FAILURE;
 if(len<0 || len>DNS_LIMIT+2-ctx->have){ctx->failed=1;}
 else if(len){msg2buf(m,(char *)ctx->response+ctx->have);ctx->have+=(int)len;}
 if(ctx->event)(void)DosPostEventSem(ctx->event);
 return ctx->failed?XK_FAILURE:XK_SUCCESS;
}
static xkern_return_t dns_closed(XObj sess)
{
 XObj up=sess->up;
 if(up && up->state){DnsCtx *ctx=(DnsCtx *)up->state;
  ctx->failed=1;if(ctx->event)(void)DosPostEventSem(ctx->event);}
 return XK_SUCCESS;
}
/* Call only with xk_core gate held, as for other XKSOCK operations. */
int xks_dns_resolve(const char *name,unsigned char *out,int max)
{
 unsigned char query[300],prefix[2],wire[302];
 DnsCtx ctx;XObj up=0,sess=0;XObj tcp;
 IPhost peer;Part part[1];Msg msg;
 int qlen,rc=-XKS_EIO,needed,bytes;unsigned int id;long port=53;
 ULONG start,elapsed,wait,osrc,n;
 const char *stage="entry";
 if(!dns_ready){puts("DNSD FAIL stage=not-configured: check dns= in TCPSTACK NETWORK.CNF");return -XKS_ENOTSUP;}
 if(!name || !out || max<1 || max>DNS_REPLY)return -XKS_EINVAL;
 id=++dns_next_id;qlen=dns_encode(name,query,sizeof(query),id);
 if(qlen<0)return -XKS_EINVAL;
 /* Peer address is an IPv4 wire-byte sequence, not a host-order uint32. */
 memcpy(&peer,dns_server,4);
 tcp=xks_dns_get_tcp(); /* graph's live TCP protocol */
 if(!xIsProtocol(tcp))return -XKS_ENOTSUP;
 memset(&ctx,0,sizeof(ctx));
 osrc=DosCreateEventSem((PSZ)0,&ctx.event,0,0);
 if(osrc){printf("DNSD FAIL stage=create-event osrc=%lu\n",(unsigned long)osrc);return -XKS_EIO;}
 stage="create-protocol";
 up=xCreateProtl(0,"ipv4","dns",0,0,0);
 if(!xIsProtocol(up))goto done;
 up->state=&ctx;up->demux=dns_demux;up->closedone=dns_closed;
 partInit(part,1);partPush(part[0],&peer,sizeof(peer));partPush(part[0],&port,sizeof(port));
 stage="tcp-open";
 sess=xOpen(up,up,tcp,part);
 if(!xIsSession(sess)){rc=-XKS_ETIMEDOUT;goto done;}
 /* single xPush avoids a partial TCP write of the length prefix */
 dns_put16(prefix,(unsigned int)qlen);
 wire[0]=prefix[0];wire[1]=prefix[1];memcpy(wire+2,query,(size_t)qlen);
 msgConstructBuffer(&msg,(char *)wire,(long)qlen+2);
 stage="tcp-push";
 {xmsg_handle_t h=xPush(sess,&msg);msgDestroy(&msg);
  if(h==XMSG_ERR_HANDLE || h==XMSG_ERR_WOULDBLOCK){rc=-XKS_EPIPE;goto done;}}
 start=dns_tick();rc=-XKS_ETIMEDOUT;stage="wait-for-reply";
 for(;;){
  needed=2;
  if(ctx.have>=2){
   bytes=(int)dns_get16(ctx.response);
   if(bytes<12 || bytes>DNS_LIMIT){stage="bad-frame-length";rc=-XKS_EIO;break;}
   needed=bytes+2;
  }
  if(ctx.have>=needed){
   int c=dns_parse(ctx.response+2,needed-2,id,out,max);
   rc=(c>0)?c:-XKS_EIO;
   if(c<=0)stage="dns-parse";
   else stage="completed";
   break;
  }
  /* Preserve a complete buffered reply even if peer immediately sent FIN. */
  if(ctx.failed){stage="peer-closed-before-complete-reply";rc=-XKS_EIO;break;}
  elapsed=dns_tick()-start;
  if(elapsed>=5000UL){stage="reply-timeout";break;}
  wait=5000UL-elapsed;
  n=0; (void)DosResetEventSem(ctx.event,&n);
  xk_core_leave();osrc=DosWaitEventSem(ctx.event,wait);xk_core_enter();
  if(osrc && osrc!=640UL){stage="event-wait";rc=-XKS_EIO;break;}
 }
done:
 /* One summary per DNS request, never per TCP frame.  The staged
  * message distinguishes DNS parsing, premature FIN, wait and TCP faults.
  * Do not change the XKS wire protocol or returned error values. */
 if(rc<0){
  printf("DNSD FAIL name=%s stage=%s rc=%d have=%d expected=%d closed=%d osrc=%lu\n",
    name,stage,rc,ctx.have,
    ctx.have>=2?(int)dns_get16(ctx.response)+2:2,ctx.failed,(unsigned long)osrc);
  if(ctx.have>=14){
   const unsigned char *p=ctx.response+2;
   printf("DNSD HEADER flags=%02x%02x rcode=%u qd=%u an=%u ns=%u ar=%u\n",
     (unsigned)p[2],(unsigned)p[3],(unsigned)(p[3]&15),
     (unsigned)dns_get16(p+4),(unsigned)dns_get16(p+6),
     (unsigned)dns_get16(p+8),(unsigned)dns_get16(p+10));
  }
 }else printf("DNSD OK name=%s records=%d reply=%d bytes\n",name,rc,ctx.have);
 fflush(stdout);
 if(xIsSession(sess))(void)xClose(sess);
 if(xIsProtocol(up)){up->state=0;(void)xDestroy(up);}
 (void)DosCloseEventSem(ctx.event);
 return rc;
}
#else
/* Test hooks: wire codec can be tested without OS/2 or an actual network. */
int xks_dns_encode_test(const char *name,unsigned char *out,int cap,int id)
{return dns_encode(name,out,cap,(unsigned int)id);}
int xks_dns_parse_test(const unsigned char *p,int n,int id,unsigned char *out,int cap)
{return dns_parse(p,n,(unsigned int)id,out,cap);}
#endif
