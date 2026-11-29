#ifdef XK_OS2_NATIVE_THREADS
#include "XKSIG.H"
#endif
/* Standalone native UPI + Ethernet regression test. Uses original x-kernel
 * Msg, XObj, idmap, Part, and eth.c. Does not access Ethernet hardware. */
#include "XKERNEL.H"
#include "ETH.H"
#include "ETH_I.H"
#include "XKSYNC.H"
#include "XKLAN.H"
#include "XKDIAG.H"
#include "XKCONFIG.H"
#ifdef XK_OS2_NATIVE_THREADS
#include "XKCORE.H"
#include "XKLANRX.H"
#include "XKSRV.H"
#include "XKSTOP.H"
#endif
#include <stdio.h>
#include "XKLOG.H"
#include <string.h>
#ifdef XK_OS2_NATIVE_THREADS
extern void xk_graph_stop_live(void);
extern void xk_timer_stop(void);
#endif
extern int xk_event_run(unsigned);
extern void xk_event_advance(unsigned);
static int event_hits=0;
static void event_callback(Event ev,void *data){(void)ev;(void)data;event_hits++;}
static ETHhost local = {0x0011,0x2233,0x4455};
static ETHhost remote = {0x6677,0x8899,0xaabb};
static XObj captured = 0;
static int deliveries=0, outgoing=0, errors=0;
static void check(int ok,const char *s){printf("%s %s\n",ok?"PASS":"FAIL",s); if(!ok)errors++;}
static int driverControl(XObj s,int op,char *buf,int len){
 (void)s;
 if(op==GETMYHOST && len >= (int)sizeof(local)){memcpy(buf,&local,sizeof(local));return sizeof(local);}
 if((op==GETMAXPACKET || op==GETOPTPACKET) && len >= (int)sizeof(int)){*(int*)buf=1500;return sizeof(int);}
 return -1;
}
static xkern_return_t driverEnable(XObj s,XObj a,XObj b,Part *p){(void)s;(void)a;(void)b;(void)p;return XK_SUCCESS;}
static xmsg_handle_t driverPush(XObj s, Msg *m){(void)s;(void)m; outgoing++;return XMSG_NULL_HANDLE;}
static xkern_return_t upOpened(XObj p,XObj s,XObj lower,XObj type){(void)p;(void)lower;(void)type;captured=s;return XK_SUCCESS;}
static xkern_return_t upDemux(XObj p,XObj s,Msg *m){(void)p;(void)s;if(msgLen(m)==5)deliveries++;return XK_SUCCESS;}
static int native_test(void){
 XObj drv,eth,ipv4,downs[1],sess;
 Part p[1]; Msg m; ETHhdr hdr; char data[5]={'h','e','l','l','o'};
 /* On 64-bit host, avoid original 32-bit specialized maps; generic fallback. */
 if(!msgInit()){puts("FAIL msgInit");return 1;}
 upiInit();
 check(xIsProtocol(xNullProtl),"UPI initializes null protocol");
 drv=xCreateProtl(0,"driver","",0,0,0);
 check(xIsProtocol(drv),"native driver XObj created");
 drv->control=driverControl;drv->openenable=driverEnable;drv->push=driverPush;
 downs[0]=drv;
 eth=xCreateProtl(eth_init,"eth","",0,1,downs);
 check(xIsProtocol(eth) && eth->state,"original Ethernet initializes through UPI");
 ipv4=xCreateProtl(0,"ipv4","",0,0,0);
 ipv4->opendone=upOpened;ipv4->demux=upDemux;
 check(xOpenEnable(ipv4,ipv4,eth,0)==XK_SUCCESS,"native UPI registers IPv4 open-enable");
 partInit(p,1);partPush(p[0],&remote,sizeof(remote));
 sess=xOpen(ipv4,ipv4,eth,p);
 check(xIsSession(sess),"native xOpen creates Ethernet session");
 msgConstructBuffer(&m,data,5);
 check(xPush(sess,&m)==XMSG_NULL_HANDLE && outgoing==1,"native Ethernet xPush reaches lower driver");
 msgDestroy(&m);
 memset(&hdr,0,sizeof(hdr));hdr.src=remote;hdr.dst=local;hdr.type=htons(0x0800);
 msgConstructBuffer(&m,data,5);
 check(msgSetAttr(&m,0,&hdr,sizeof(hdr))==XK_SUCCESS,"native Msg Ethernet attribute");
 /* original ethDemux destroys the incoming message */
 check(eth->demux(eth,drv,&m)==XK_SUCCESS,"original Ethernet demultiplexes IPv4");
 check(deliveries==1,"native upper-layer callback receives payload");
 check(captured==0,"existing native session is reused for inbound traffic");
 hdr.src.high=0x1122;
 msgConstructBuffer(&m,data,5); msgSetAttr(&m,0,&hdr,sizeof(hdr));
 check(eth->demux(eth,drv,&m)==XK_SUCCESS && captured!=0,"new sender creates native session via xOpenDone");
 check(deliveries==2,"second received message dispatched to upper protocol");
 {XKSemaphore sem; xk_sem_init(&sem,0);
  check(!xk_sem_trywait(&sem),"bootstrap semaphore detects unavailable token");
  xk_sem_signal(&sem);
  check(xk_sem_trywait(&sem) && !xk_sem_trywait(&sem),"bootstrap semaphore signal/consume");
 }
 check(xk_event_run(16)==0,"cooperative event queue initially empty");
 {Event ev=evSchedule(event_callback,0,1000);
  check(ev!=0 && xk_event_run(8)==0,"delayed event does not run before deadline");
  xk_event_advance(1000);
  check(xk_event_run(8)==1 && event_hits==1,"cooperative event runs at simulated deadline");
  check(evCancel(ev)==EVENT_FINISHED,"finished event reports correct state");
  evDetach(ev);
 }
 {Event ev=evSchedule(event_callback,0,10);
  check(evCancel(ev)==EVENT_CANCELLED,"pending event can be cancelled");
  xk_event_advance(10); xk_event_run(8);
  check(event_hits==1,"cancelled callback not executed");
  evDetach(ev);
 }
 printf("NATIVE ETHERNET: %s (%d errors)\n",errors?"FAIL":"PASS",errors);
 return errors?1:0;
}

static ETHhost hardware_mac;
static int hexchar(int c){if(c>='0' && c<='9')return c-'0';if(c>='a' && c<='f')return c-'a'+10;if(c>='A' && c<='F')return c-'A'+10;return -1;}
static int parse_mac(const char *s,ETHhost *out){
 unsigned char b[6];int n=0,high=-1,k;
 for(;*s;s++){if(*s==':'||*s=='-')continue;k=hexchar((unsigned char)*s);if(k<0)return -1;
  if(high<0)high=k;else{if(n>=6)return -1;b[n++]=(unsigned char)((high<<4)|k);high=-1;}}
 if(n!=6 || high>=0)return -1;memcpy(out,b,6);return 0;
}
static int lan_receive_demux(void){
 XObj drv,eth,ip,downs[1];
 if(!msgInit())return 3;upiInit();
 drv=xklan_driver();if(!drv){puts("LANIO: driver creation failed");return 3;}
 downs[0]=drv;eth=xCreateProtl(eth_init,"eth","",0,1,downs);
 if(!xIsProtocol(eth) || !eth->state){puts("LANIO: original eth initialization failed");return 3;}
 ip=xCreateProtl(0,"ipv4","",0,0,0);
 if(!xIsProtocol(ip))return 3;
 ip->opendone=upOpened;ip->demux=upDemux;
 if(xOpenEnable(ip,ip,eth,0)!=XK_SUCCESS)return 3;
 puts("LANIO: native x-kernel Ethernet attached; IPv4 receives diagnostic callback only.");
 return xklan_recv_one();
}
#ifdef XK_FULL_PROTOCOL
extern int xk_graph_boot_live(const char *,const char *);
extern int xk_graph_set_config(const XKConfig *);
#endif
/* Stage 16 --config FILE --lanio continuous service (native THREAD.MAK only). */
static int lan_service(const char *file,int cfg_only){
 XKConfig config;ETHhost mac;int rc=0,exit_code=0,close_rc;
#ifdef XK_OS2_NATIVE_THREADS
 XkStopCtx sigctx;
#endif
 unsigned char *b;char canonical[20];
 XDBG("S00","lan_service entry; loading NETWORK.CNF");
 rc=xk_config_load(file,&config);
 XDBGRC("S01","xk_config_load returned",rc);
 if(rc)return 2;
 xk_config_print(&config);
 if(cfg_only)return 0;
#ifndef XK_OS2_NATIVE_THREADS
 puts("SERVICE: requires THREAD.MAK native OS/2 threading build");return 2;
#else
 if(xkstop_install(&sigctx))return 10;
 XDBG("S02","before xklan_open (resolve + DD_Open)");
 rc=xklan_open(config.device,0);
 XDBGRC("S03","xklan_open returned",rc);
 if(rc){xkstop_restore(&sigctx);return 3;}
 puts("SERVICE: DD_Open succeeded");fflush(stdout);
 if(config.has_mac){
  if(parse_mac(config.mac,&mac)){
   puts("SERVICE: invalid MAC");exit_code=4;goto cleanup;
  }
  if(xklan_set_mac(&mac)){exit_code=4;goto cleanup;}
 }else{
  if(xklan_detect_mac(&mac)){
   puts("SERVICE: MAC detection not yet verified; configure mac= in NETWORK.CNF");
   exit_code=4;goto cleanup;
  }
  if(xklan_set_mac(&mac)){exit_code=4;goto cleanup;}
 }
 b=(unsigned char *)&mac;
 sprintf(canonical,"%02x:%02x:%02x:%02x:%02x:%02x",b[0],b[1],b[2],b[3],b[4],b[5]);
 XDBG("S04","before xk_graph_set_config");
 rc=xk_graph_set_config(&config);
 XDBGRC("S05","xk_graph_set_config returned",rc);
 if(rc){exit_code=5;goto cleanup;}
 XDBG("S06","before xk_core_init");
 rc=xk_core_init();
 XDBGRC("S07","xk_core_init returned",rc);
 if(rc){exit_code=5;goto cleanup;}
 XDBG("S08","before xk_core_enter");
 xk_core_enter();
 XDBG("S09","core gate entered; before xk_graph_boot_live");
 rc=xk_graph_boot_live(config.address,canonical);
 XDBGRC("S10","xk_graph_boot_live returned",rc);
 xk_core_leave();
 XDBG("S11","core gate left");
 if(rc){printf("SERVICE: graph initialization failed %d\n",rc);exit_code=6;goto cleanup;}
 printf("SERVICE: running continuously on devices/%s, TCP echo port 8080\n",config.device);
 XDBG("S12","before xksrv_start (named pipe socket server)");
 rc=xksrv_start();
 XDBGRC("S12A","xksrv_start returned",rc);
 if(rc){exit_code=9;goto cleanup;}
 XDBG("S12B","before xklan_threaded_run (callbacks)");
 rc=xklan_threaded_run(0);
 XDBGRC("S13","xklan_threaded_run returned",rc);
 exit_code=rc?7:0;
cleanup:
 XDBG("S80","stopping socket service and closing TCP sessions");
 xksrv_stop();
 XDBG("S81","disabling TCP echo listener");
 xk_core_enter();
 xk_graph_stop_live();
 xk_core_leave();
 XDBGRC("S90","before xklan_close; exit_code",exit_code);
 /* The caller closes the device even after partial setup failures.
    If the process crashes, a reboot may still be needed. */
 close_rc=xklan_close();
 XDBGRC("S91","xklan_close returned",close_rc);
 if(close_rc && !exit_code)exit_code=8;
 XDBG("S92","stopping native TCP timer worker");
 xk_timer_stop();
 xkstop_restore(&sigctx);
 puts("XKSTOP: shutdown completed; returning to OS/2");fflush(stdout);
 return exit_code;
#endif
}
static int lan_command(int count,char **args){
 const char *device="et0",*action="info",*mac=0;int rc;
 if(count>0)device=args[0];
 if(count>1)action=args[1];
 if(count>2)mac=args[2];
 if(strcmp(action,"info") && strcmp(action,"rx") && strcmp(action,"live")){
    puts("LANIO: action must be info, rx or live");return 2;
 }
 if(!strcmp(action,"live")){
#ifdef XK_FULL_PROTOCOL
   const char *ip="10.0.0.2";int frames=20,i;
   char canonical[18];
   unsigned char *b;
   if(count>5){puts("LANIO: usage --lanio et0 live MAC [IPv4 [frames]]");return 2;}
   if(!mac||parse_mac(mac,&hardware_mac)){puts("LANIO: live requires actual NIC MAC");return 2;}
   if(count>3)ip=args[3];
   if(count>4){frames=atoi(args[4]);if(frames<1 || frames>10000){puts("LANIO: frames must be 1..10000");return 2;}}
   rc=xklan_open(device,&hardware_mac);if(rc)return 3;
   b=(unsigned char *)&hardware_mac;
   sprintf(canonical,"%02x:%02x:%02x:%02x:%02x:%02x",b[0],b[1],b[2],b[3],b[4],b[5]);
#ifdef XK_OS2_NATIVE_THREADS
   if(xk_core_init()){puts("XKCORE: initialization failed");(void)xklan_close();return 4;}
   xk_core_enter();
#endif
   rc=xk_graph_boot_live(ip,canonical);
#ifdef XK_OS2_NATIVE_THREADS
   xk_core_leave();
#endif
   if(rc){printf("LANIO live graph failed: %d\n",rc);(void)xklan_close();return 4;}
   printf("LANIO LIVE: processing %d frames; DD_LanReceive callbacks.\n",frames);
   puts("LANIO LIVE: ARP, ICMP and TCP echo port 8080 enabled.");
#ifdef XK_OS2_NATIVE_THREADS
   puts("LANIO LIVE: OS/2 receive worker + serialized protocol dispatch + real TCP timer worker");
   puts("LANIO LIVE: callback server and bounded queue; 30-second status updates");
   rc=xklan_threaded_run(frames);
   if(rc){printf("LANIO threaded receive failed: %d\n",rc);(void)xklan_close();return 5;}
#else
   puts("LANIO LIVE: timer service is virtual, not wall-clock; no retransmission guarantee.");
   for(i=0;i<frames;i++){
      rc=xklan_recv_one();
      if(rc){printf("LANIO live RX failure after %d frames, rc=%d\n",i,rc);(void)xklan_close();return 5;}
      xk_event_advance(1000);
      xk_event_run(64);
   }
#endif
#ifdef XK_OS2_NATIVE_THREADS
   xk_core_enter();
#endif
   printf("LANIO LIVE: frames=%d tx=%d tx-errors=%d\n",xklan_rx_count(),xklan_tx_count(),xklan_tx_errors());
#ifdef XK_OS2_NATIVE_THREADS
   xk_core_leave();
#endif
#ifdef XK_HOST_LIVE_TEST
   {extern int xk_live_mock_verify(void);if(!xk_live_mock_verify()){(void)xklan_close();return 7;}}
#endif
   rc=xklan_tx_errors()?6:0;
   if(xklan_close()&&!rc)rc=8;
   return rc;
#else
   puts("LANIO live requires FULL.MAK protocol build");return 2;
#endif
 }
 if(count>3){puts("LANIO: too many arguments");return 2;}
 if(!strcmp(action,"rx")){
  if(!mac || parse_mac(mac,&hardware_mac)){puts("LANIO: rx requires 12-digit MAC");return 2;}
 }else if(mac){puts("LANIO: info does not take a MAC");return 2;}
 rc=xklan_open(device,!strcmp(action,"rx")?&hardware_mac:0);
 if(rc)return 3;
 if(!strcmp(action,"info"))rc=xklan_info()?4:0;
 else rc=lan_receive_demux()?5:0;
 if(xklan_close()&&!rc)rc=8;
 return rc;
}


#ifdef XK_FULL_PROTOCOL
/* Real Arizona UDP/TCP/ICMP initialization against a synthetic IP service.
 * This does not prove that IP/ARP routing or TCP handshakes work. */
extern void udp_init(XObj);
extern void tcp_init(XObj);
extern void icmp_init(XObj);
static int mockIpCtrl(XObj p,int op,char *b,int n) {
 (void)p;(void)op;(void)b;(void)n; return 0;
}
extern int xk_graph_boot(void);
extern int xk_graph_tcp(void);
extern int xk_peer_unit(void);
static int protocol_smoke(void) {
 XObj ip, udp, tcp, icmp, lowers[1];
 int failures=0;
 if (!msgInit()) return 1;
 upiInit();
 ip=xCreateProtl(0,"ipv4","",0,0,0);
 if (!xIsProtocol(ip)) {puts("FAIL create synthetic IP protocol"); return 1;}
 ip->control=mockIpCtrl;
 ip->openenable=driverEnable;
 lowers[0]=ip;
 udp=xCreateProtl(udp_init,"udp","",0,1,lowers);
 tcp=xCreateProtl(tcp_init,"tcp","",0,1,lowers);
 icmp=xCreateProtl(icmp_init,"icmp","",0,1,lowers);
 if(!xIsProtocol(udp)||!udp->state){puts("FAIL original UDP init"); failures++;}
 else puts("PASS original UDP protocol initialized");
 if(!xIsProtocol(tcp)||!tcp->state){puts("FAIL original TCP init"); failures++;}
 else puts("PASS original TCP protocol initialized (timers virtual)");
 if(!xIsProtocol(icmp)||!icmp->state){puts("FAIL original ICMP init"); failures++;}
 else puts("PASS original ICMP protocol initialized");
 return failures?1:0;
}
#endif /* XK_FULL_PROTOCOL */
#ifdef XK_OS2_NATIVE_THREADS
#include "XKOS2RT.H"
#endif
int main(int argc,char **argv){
 int i, start=0,test=0,help=0,proto=0,graph=0,peer=0,peerunit=0,lanindex=-1, osthreads=0;
 /* Strip --debug FILE before existing option handling. */
 {int rd,wr=1;const char *logpath=0;
  for(rd=1;rd<argc;rd++){
   if(!strcmp(argv[rd],"--debug")){
    if(rd+1>=argc){fputs("--debug requires filename\n",stderr);return 2;}
    logpath=argv[++rd];
   }else argv[wr++]=argv[rd];
  }
  argc=wr;
  if(logpath){
   if(xk_log_open(logpath)){fprintf(stderr,"Cannot open debug file: %s\n",logpath);return 2;}
   fprintf(stderr,"XKNATIVE: diagnostic logging to %s\n",logpath);
  }
 }
 /* Default to service output only. --verbose restores trace to console.
  * --debug FILE always saves the full trace regardless of console mode. */
 {int j,verbose=0;
  for(j=1;j<argc;j++) if(!strcmp(argv[j],"--verbose"))verbose=1;
  xk_log_native_quiet(!verbose);
 }
 XDBG("M00","XKNATIVE DEBUG BUILD: callback startup trace enabled");
 /* Stage 16: continuous mode with --lanio and optional config/stats switches.
  * Legacy explicit positional --lanio et0 live ... remains unchanged. */
 {
  const char *config_file="NETWORK.CNF";
  int have_config=0,has_lanio=0,service=1,config_only=0,j;
  for(j=1;j<argc;j++){
   if(!strcmp(argv[j],"--config")){
    if(j+1>=argc){puts("--config requires a path");return 2;}
    config_file=argv[++j];have_config=1;
   }else if(!strcmp(argv[j],"--lanio"))has_lanio=1;
   else if(!strcmp(argv[j],"--stats") || !strcmp(argv[j],"--verbose")){}
   else service=0;
  }
  if(service && has_lanio) {
   for(j=1;j<argc;j++)if(!strcmp(argv[j],"--verbose"))xklan_set_verbose(1);
   return lan_service(config_file,0);
  }
  config_only=(have_config && !has_lanio && service);
  if(config_only)return lan_service(config_file,1);
 }
 if(argc==1) {start=test=help=1;
#ifdef XK_FULL_PROTOCOL
 proto=graph=peer=peerunit=1;
#endif
 }
 for(i=1;i<argc;i++){
  if(!strcmp(argv[i],"--config")){i++;continue;}
  if(!strcmp(argv[i],"--stats")||!strcmp(argv[i],"--verbose"))continue;
  if(!strcmp(argv[i],"--lanio")){lanindex=i;break;}
  if(!strcmp(argv[i],"--start"))start=1;
  else if(!strcmp(argv[i],"--osthreads"))osthreads=1;
  else if(!strcmp(argv[i],"--test")||!strcmp(argv[i],"--native"))test=1;
  else if(!strcmp(argv[i],"--proto"))proto=1;
  else if(!strcmp(argv[i],"--graph"))graph=1;
  else if(!strcmp(argv[i],"--peer")){peer=1;graph=1;}
  else if(!strcmp(argv[i],"--peer-unit"))peerunit=1;
  else if(!strcmp(argv[i],"--?")||!strcmp(argv[i],"--help"))help=1;
  else {printf("Unknown option: %s\n",argv[i]);return 2;}
 }
 if(osthreads){
#ifdef XK_OS2_NATIVE_THREADS
  if(xk_os2_thread_test())return 8;
#else
  puts("OS2RT: this build does not include native OS/2 threading; use THREAD.MAK");return 2;
#endif
 }
 if(start) puts("XKNATIVE: executable startup OK (Ethernet not accessed)");
 if(help){puts("XKNATIVE usage: --start --test --native --proto --graph --peer-unit --peer --osthreads --? (no args runs offline tests)");
          puts("             --lanio [device [info|rx [mac]]] (hardware opt-in)");
          puts("             --lanio et0 info (no packet RX)");
          puts("             --lanio et0 rx 001122334455 (blocks for one frame)");
          puts("             --lanio et0 live 001122334455 10.0.0.2 20 (finite live test)");
          puts("             --lanio [--config FILE] [--stats] [--verbose] (continuous, THREAD.MAK)");
          puts("             --config FILE (validate and print configuration, then exit)");
          puts("             --debug FILE (save full diagnostics; console stays quiet)");
#ifdef XK_OS2_NATIVE_THREADS
          puts("THREAD.MAK: live uses separate blocking RX reader and serialized protocol callbacks");
#endif
          puts("Offline Arizona protocol graph and genuine TCP handshake with simulated peer");}
 if(test && native_test())return 1;
 #ifdef XK_FULL_PROTOCOL
 if(proto && protocol_smoke())return 1;
 if(peerunit && xk_peer_unit())return 1;
 if(graph && xk_graph_boot())return 1;
 if(peer && xk_graph_tcp())return 1;
#else
 if(proto || graph){puts("Protocol modules not linked; use FULL.MAK");return 2;}
#endif
 if(lanindex>=0)return lan_command(argc-lanindex-1,argv+lanindex+1);
 return 0;
}
