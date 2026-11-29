/* Stage 11 - native protocol graph bootstrap. Offline driver, no LAN access. */
#include "XKERNEL.H"
#include "ETH.H"
#include "ROM.H"
#include "IP.H"
#include "ARP.H"
#include "VNET.H"
#include "XKLAN.H"
#include "XKCONFIG.H"
#ifdef XK_OS2_NATIVE_THREADS
#include "XKSRV.H"
#endif
#include <stdio.h>
#include "XKLOG.H"
#include <string.h>
extern void eth_init(XObj);
extern void arp_init(XObj);
extern void vnet_init(XObj);
extern void ip_init(XObj);
extern void icmp_init(XObj);
extern void udp_init(XObj);
extern void tcp_init(XObj);
extern void netMaskInit(void);
static XObj graphTcp;
static XObj graphLiveEth;
static XObj graphLiveTcp;
static XObj graphLiveIcmp;
static XObj graphLiveListener;
static int graphEchoEnabled=0;
#define LIVE_ECHO_MAX 32
static XObj liveEchoSessions[LIVE_ECHO_MAX];
static char graphRomName[]="arp";
static char graphLiveIp[20];
static char graphLiveMac[20];
static char graphRomLock[]="lock";
static char graphRouteName[]="ip";
static char graphRouteOpt[]="gateway";
static char graphMaskName[]="netmask";
static char graphLiveMask[20];
static char graphLiveRoute[20];
static char graphLiveNetwork[20];
static int graph_cfg_enabled=0;
/* Called before boot_live, never concurrently with other graph clients. */
int xk_graph_set_config(const XKConfig *cfg){
 unsigned a,b,c,d,m1,m2,m3,m4;
 if(!cfg || !xk_config_validate_ipv4(cfg->address) ||
    !xk_config_validate_ipv4(cfg->netmask))return -1;
 if(sscanf(cfg->address,"%u.%u.%u.%u",&a,&b,&c,&d)!=4 ||
    sscanf(cfg->netmask,"%u.%u.%u.%u",&m1,&m2,&m3,&m4)!=4)return -1;
 sprintf(graphLiveNetwork,"%u.%u.%u.%u",a&m1,b&m2,c&m3,d&m4);
 strcpy(graphLiveMask,cfg->netmask);
 strcpy(graphLiveRoute,cfg->route);
#ifdef XK_OS2_NATIVE_THREADS
 {extern void xks_dns_config(const char *);
  xks_dns_config(cfg->dns);}
#endif
 graph_cfg_enabled=1;
 return 0;
}
XObj xk_peer_get_tcp(void){return graphTcp;}
XObj xk_graph_get_icmp(void){return graphLiveIcmp;}
#ifdef XK_OS2_NATIVE_THREADS
XObj xks_dns_get_tcp(void){return graphLiveTcp;}
#endif
/* Expose the configured local address for socket-service self-loopback. */
const char *xk_graph_live_ip(void){return graphLiveIp;}
static ETHhost mac={0x1100,0x3322,0x5544};
static int graphDriverControl(XObj o,int op,char *buf,int n)
{
 (void)o;
 if (op==GETMYHOST && n >= (int)sizeof(mac)) {memcpy(buf,&mac,sizeof(mac));return sizeof(mac);}
 if ((op==GETMAXPACKET || op==GETOPTPACKET) && n >= (int)sizeof(int)) {*(int *)buf=1500;return sizeof(int);}
 return -1;
}
static xkern_return_t graphDriverEnable(XObj s,XObj r,XObj t,Part *p)
{ (void)s;(void)r;(void)t;(void)p;return XK_SUCCESS; }
extern void xk_peer_transmit(Msg *);
extern void xk_peer_attach(XObj,XObj);
extern int xk_peer_result(void);
static xmsg_handle_t graphDriverPush(XObj s,Msg *m)
{ (void)s;xk_peer_transmit(m);return XMSG_NULL_HANDLE; }
int xk_graph_boot(void)
{
 XObj driver,eth,arp,vnet,ip,icmp,udp,tcp;
 XObj down[2];
 ArpBinding binding;
 int interfaces=0;
 static char romName[]="arp", romIp[]="10.0.0.2", romMac[]="00:11:22:33:44:55", romLock[]="lock";
 static char peerIp[]="10.0.0.3",peerMac[]="66:77:88:99:aa:bb";
 /* Use the original Arizona ARP ROM configuration to avoid RARP polling. */
 rom[0][0]=romName;rom[0][1]=romIp;rom[0][2]=romMac;rom[0][3]=romLock;rom[0][4]=0;
 rom[1][0]=romName;rom[1][1]=peerIp;rom[1][2]=peerMac;rom[1][3]=romLock;rom[1][4]=0;rom[2][0]=0;
 if (!msgInit()) return 1;
 upiInit();
 netMaskInit();
 driver=xCreateProtl(0,"driver","",0,0,0);
 if(!xIsProtocol(driver)) return 2;
 driver->control=graphDriverControl;
 driver->openenable=graphDriverEnable;
 driver->push=graphDriverPush;
 down[0]=driver;
 eth=xCreateProtl(eth_init,"eth","",0,1,down);
 if(!xIsProtocol(eth) || !eth->state) return 3;
 puts("GRAPH: original Ethernet initialized");
 down[0]=eth;
 arp=xCreateProtl(arp_init,"arp","",0,1,down);
 if(!xIsProtocol(arp) || !arp->state) return 4;
 if(xControl(arp,ARP_GETMYBINDING,(char *)&binding,sizeof(binding)) != sizeof(binding)) return 8;
 if(binding.ip.a!=10 || binding.ip.b!=0 || binding.ip.c!=0 || binding.ip.d!=2) return 9;
 puts("GRAPH: original ARP local binding verified 10.0.0.2");
 down[0]=eth;down[1]=arp;
 vnet=xCreateProtl(vnet_init,"vnet","",0,2,down);
 if(!xIsProtocol(vnet) || !vnet->state) return 5;
 if(xControl(vnet,VNET_GETNUMINTERFACES,(char *)&interfaces,sizeof(interfaces)) != sizeof(interfaces) || interfaces != 1) return 10;
 puts("GRAPH: original vnet verified one configured interface");
 down[0]=vnet;
 ip=xCreateProtl(ip_init,"ip","",0,1,down);
 if(!xIsProtocol(ip) || !ip->state) return 6;
 puts("GRAPH: original IPv4 initialized");
 down[0]=ip;
 icmp=xCreateProtl(icmp_init,"icmp","",0,1,down);
 udp=xCreateProtl(udp_init,"udp","",0,1,down);
 tcp=xCreateProtl(tcp_init,"tcp","",0,1,down);
 if(!xIsProtocol(icmp)||!icmp->state || !xIsProtocol(udp)||!udp->state || !xIsProtocol(tcp)||!tcp->state) return 7;
 graphTcp=tcp;
 puts("GRAPH: original ICMP / UDP / TCP initialized");
 xk_peer_attach(eth,driver);
 return 0;
}

/* Full graph + active TCP client test: creates original Arizona TCP session. */
int xk_graph_tcp(void) {
 XObj client,tcp;XObj down[1];XObj sess;Part p[2];
 IPhost remote={10,0,0,3},localIp={10,0,0,2};long dstport=8080,srcport=40000;
 extern XObj xk_peer_get_tcp(void);
 /* Obtain original TCP protocol object created by xk_graph_boot. */
 tcp=xk_peer_get_tcp();
 if(!xIsProtocol(tcp))return 21;
 client=xCreateProtl(0,"ipv4","",0,0,0);
 if(!xIsProtocol(client))return 22;
 partInit(p,2);partPush(p[0],&remote,sizeof(remote));partPush(p[0],&dstport,sizeof(dstport));
 partPush(p[1],&localIp,sizeof(localIp));partPush(p[1],&srcport,sizeof(srcport));
 puts("PEER: opening real Arizona TCP session to 10.0.0.3:8080");
 sess=xOpen(client,client,tcp,p);
 if(!xIsSession(sess)){puts("PEER: TCP xOpen did not establish session");return 23;}
 puts("PEER: original TCP xOpen returned session");
 return xk_peer_result()?0:24;
}

/* Stage 13: real LANIO backend, original Arizona protocols only.
 * No simulated peer is attached in this mode. */
static xkern_return_t live_tcp_closed(XObj session)
{
 int i;
 for(i=0;i<LIVE_ECHO_MAX;i++)if(liveEchoSessions[i]==session){
  liveEchoSessions[i]=0;break;
 }
 return XK_SUCCESS;
}
static xkern_return_t live_tcp_opened(XObj receiver,XObj session,XObj lower,XObj type)
{
 int i;
 (void)receiver;(void)lower;(void)type;
 for(i=0;i<LIVE_ECHO_MAX;i++)if(!liveEchoSessions[i]){
  liveEchoSessions[i]=session;break;
 }
 printf("LIVE TCP: incoming session established: %p\n",(void *)session);
 if(i==LIVE_ECHO_MAX)puts("LIVE TCP: too many echo sessions to track for shutdown");
 return XK_SUCCESS;
}
static xkern_return_t live_tcp_data(XObj receiver,XObj session,Msg *message)
{
 Msg echo;
 long count=msgLen(message);
 xmsg_handle_t result;
 (void)receiver;
 if(count<=0)return XK_SUCCESS;
 printf("LIVE TCP: received %ld data bytes\n",count);
 if(count>1024){puts("LIVE TCP: >1024-byte test payload not echoed");return XK_SUCCESS;}
 msgConstructCopy(&echo,message);
 result=xPush(session,&echo);
 msgDestroy(&echo);
 if(result==XMSG_ERR_HANDLE || result==XMSG_ERR_WOULDBLOCK){
   puts("LIVE TCP: echo send failed or would block");return XK_FAILURE;
 }
 puts("LIVE TCP: echoed received payload");
 return XK_SUCCESS;
}
/* Returns 0 when protocol chain, ARP address and passive TCP listener are ready. */
int xk_graph_boot_live(const char *ipAddress,const char *macAddress)
{
 XObj driver,eth,arp,vnet,ip,icmp,udp,tcp;
 XObj down[2];
 ArpBinding binding;
 Part part[1];
 long servicePort=8080;
 unsigned a,b,c,d;
 int interfaces=0;
 if(!ipAddress || !macAddress || strlen(ipAddress)>=sizeof(graphLiveIp)
    || strlen(macAddress)>=sizeof(graphLiveMac))return 30;
 if(sscanf(ipAddress,"%u.%u.%u.%u",&a,&b,&c,&d)!=4 || a>255 || b>255 || c>255 || d>255)return 31;
 strcpy(graphLiveIp,ipAddress);
 strcpy(graphLiveMac,macAddress);
 rom[0][0]=graphRomName;
 rom[0][1]=graphLiveIp;
 rom[0][2]=graphLiveMac;
 rom[0][3]=graphRomLock;
 rom[0][4]=0;
 rom[1][0]=0;
 if(graph_cfg_enabled){
  rom[1][0]=graphMaskName;
  rom[1][1]=graphLiveNetwork;
  rom[1][2]=graphLiveMask;
  rom[1][3]=0;
  if(graphLiveRoute[0]){
   rom[2][0]=graphRouteName;
   rom[2][1]=graphRouteOpt;
   rom[2][2]=graphLiveRoute;
   rom[2][3]=0;
   rom[3][0]=0;
  }else rom[2][0]=0;
 }
 if(!msgInit())return 32;
 upiInit();
 netMaskInit();
 driver=xklan_driver();
 if(!xIsProtocol(driver)){puts("LIVE: LANIO driver unavailable");return 33;}
 down[0]=driver;
 eth=xCreateProtl(eth_init,"eth","",0,1,down);
 if(!xIsProtocol(eth)||!eth->state)return 34;
 down[0]=eth;
 arp=xCreateProtl(arp_init,"arp","",0,1,down);
 if(!xIsProtocol(arp)||!arp->state)return 35;
 if(xControl(arp,ARP_GETMYBINDING,(char *)&binding,sizeof(binding))!=sizeof(binding) ||
    binding.ip.a!=a || binding.ip.b!=b || binding.ip.c!=c || binding.ip.d!=d){
    puts("LIVE: ARP local address verification failed");return 36;
 }
 down[0]=eth;down[1]=arp;
 vnet=xCreateProtl(vnet_init,"vnet","",0,2,down);
 if(!xIsProtocol(vnet)||!vnet->state)return 37;
 if(xControl(vnet,VNET_GETNUMINTERFACES,(char *)&interfaces,sizeof(interfaces))!=sizeof(interfaces)
    || interfaces!=1)return 38;
 down[0]=vnet;
 ip=xCreateProtl(ip_init,"ip","",0,1,down);
 if(!xIsProtocol(ip)||!ip->state)return 39;
 down[0]=ip;
 icmp=xCreateProtl(icmp_init,"icmp","",0,1,down);
 udp=xCreateProtl(udp_init,"udp","",0,1,down);
 tcp=xCreateProtl(tcp_init,"tcp","",0,1,down);
 if(!xIsProtocol(icmp)||!icmp->state || !xIsProtocol(udp)||!udp->state || !xIsProtocol(tcp)||!tcp->state)return 40;
 graphLiveEth=eth;
 graphLiveTcp=tcp;
 graphLiveIcmp=icmp;
 /* TCP passive open is real x-kernel TCP, port 8080; no socket emulation. */
 graphLiveListener=xCreateProtl(0,"ipv4","",0,0,0);
 if(!xIsProtocol(graphLiveListener))return 41;
 graphLiveListener->opendone=live_tcp_opened;
 graphLiveListener->closedone=live_tcp_closed;
 graphLiveListener->demux=live_tcp_data;
 partInit(part,1);
 partPush(part[0],&servicePort,sizeof(servicePort));
 if(xOpenEnable(graphLiveListener,graphLiveListener,tcp,part)!=XK_SUCCESS){
   puts("LIVE: TCP listen registration failed");return 42;
 }
 graphEchoEnabled=1;
#ifdef XK_OS2_NATIVE_THREADS
 if(xksrv_attach(tcp)){puts("LIVE: socket attach failed");return 43;}
#endif
 puts("LIVE: original eth / arp / vnet / ip / icmp / udp / tcp ready");
 printf("LIVE: IPv4=%s; passive TCP port=8080; no synthetic peer\n",graphLiveIp);
 return 0;
}

/* Prevent new TCP echo sessions when stopping the foreground service. */
void xk_graph_stop_live(void)
{
 Part p[1];long port=8080;int i,n=0;XObj sess;
 if(!graphEchoEnabled || !xIsProtocol(graphLiveListener) ||
    !xIsProtocol(graphLiveTcp))return;
 partInit(p,1);partPush(p[0],&port,sizeof(port));
 if(xOpenDisable(graphLiveListener,graphLiveListener,graphLiveTcp,p)!=XK_SUCCESS)
  puts("XKSTOP: TCP echo listener disable failed");
 else puts("XKSTOP: TCP echo listener disabled");
 graphEchoEnabled=0;
 for(i=0;i<LIVE_ECHO_MAX;i++){
  sess=liveEchoSessions[i];liveEchoSessions[i]=0;
  if(sess && xIsSession(sess)){
   if(xClose(sess)!=XK_SUCCESS)
    puts("XKSTOP: TCP echo session xClose failed");
   else n++;
  }
 }
 printf("XKSTOP: closed %d TCP echo session(s)\n",n);
}
