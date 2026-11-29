/* OS/2 PowerPC LANIO adapter for the genuine x-kernel v3.2 Ethernet layer.
 * A hardware-only bridge: NO fabricated MAC and NO polling thread.
 * RX dispatch needs xklan_driver() to be underneath x-kernel eth object. */
#include "XKLAN.H"
#include "ETH_I.H"
#include "LANRPC.H"
#include <stdio.h>
#include "XKLOG.H"
#include <string.h>
static bridge_word lan_port=0;
static ETHhost lan_mac;
static XObj lan_driver=0;
static XObj lan_upper=0;
static int lan_has_mac=0;
static int rx_count=0,tx_count=0,tx_errors=0;
/* Packet-by-packet console/file I/O is opt-in (--verbose). */
static int lan_verbose=0;
void xklan_set_verbose(int on){lan_verbose=on?1:0;}
int xklan_get_verbose(void){return lan_verbose;}
int xklan_rx_count(void){return rx_count;}
int xklan_tx_count(void){return tx_count;}
int xklan_tx_errors(void){return tx_errors;}
static char receive_frame[LAN_RX_BUFSIZE];
static int lan_control(XObj self,int op,char *buf,int len) {
 (void)self;
 if(op==GETMYHOST && len >= (int)sizeof(lan_mac) && lan_has_mac){
   memcpy(buf,&lan_mac,sizeof(lan_mac));return sizeof(lan_mac);
 }
 if((op==GETMAXPACKET || op==GETOPTPACKET) && len >= (int)sizeof(int)){
   *(int *)buf=1500;return sizeof(int);
 }
 return -1;
}
static xkern_return_t lan_enable(XObj self,XObj hlp,XObj hlpType,Part *p){
 (void)self;(void)hlpType;(void)p;lan_upper=hlp;return XK_SUCCESS;
}
static xmsg_handle_t lan_push(XObj self,Msg *m){
 ETHhdr *h=(ETHhdr *)msgGetAttr(m,0);
 unsigned char packet[LAN_MAX_FRAME];
 bridge_word frame_len;
 long sz=msgLen(m);
 int rc;
 (void)self;
 if(!lan_port || !h || sz<0 || sz>1500){puts("LANIO TX: no port/header or oversized packet");return XMSG_NULL_HANDLE;}
 memcpy(packet,h,sizeof(ETHhdr));
 msg2buf(m,(char *)(packet+sizeof(ETHhdr)));
 frame_len=(bridge_word)(sz+sizeof(ETHhdr));
 /* Ethernet requires a 60-byte minimum frame without the 4-byte FCS.
    Padding must not change the IP/ARP lengths inside the payload. */
 if(frame_len<60UL){memset(packet+frame_len,0,(size_t)(60UL-frame_len));frame_len=60UL;}
 rc=lan_write(lan_port,packet,frame_len);
 if(rc)tx_errors++;else tx_count++;
 if(lan_verbose || rc)printf("LANIO DD_LanWrite: rc=%d bytes=%lu\n",rc,(unsigned long)frame_len);
 return XMSG_NULL_HANDLE;
}
int xklan_open(const char *device,const ETHhost *mac){
 bridge_word dev=0;int rc;
 if(!device || !*device)return -1;
 lan_port=0;lan_has_mac=0;lan_upper=0;lan_driver=0;
 rx_count=tx_count=tx_errors=0;
 rc=bridge_resolve_lan(device,&dev);
 if(rc){printf("LANIO NS_Resolve devices/%s failed: %d\n",device,rc);return rc;}
 rc=bridge_open_device(dev,&lan_port);
 if(rc){printf("LANIO DD_Open failed: %d\n",rc);return rc;}
 printf("LANIO: devices/%s opened, port=%08lx\n",device,(unsigned long)lan_port);
 if(mac){lan_mac=*mac;lan_has_mac=1;}
 return 0;
}
int xklan_info(void){bridge_word info[4];int rc;
 if(!lan_port)return -1;
 rc=bridge_getinfo(lan_port,info);
 if(rc)printf("LANIO DD_GetInfo failed: %d\n",rc);
 else printf("LANIO DD_GetInfo raw values: %08lx %08lx %08lx %08lx\n",
  (unsigned long)info[0],(unsigned long)info[1],(unsigned long)info[2],(unsigned long)info[3]);
 puts("LANIO: raw GetInfo values are not a verified MAC address.");
 return rc;
}
XObj xklan_driver(void){
 if(!lan_port || !lan_has_mac)return 0;
 if(!lan_driver){
  lan_driver=xCreateProtl(0,"driver","",0,0,0);
  if(!xIsProtocol(lan_driver))return 0;
  lan_driver->control=lan_control;lan_driver->openenable=lan_enable;lan_driver->push=lan_push;
 }
 return lan_driver;
}
/* Only this function enters the x-kernel; DD_LanRead runs outside it. */
int xklan_dispatch(const unsigned char *frame,bridge_word size){
 int rc;Msg m;ETHhdr h;
 if(!lan_upper || !lan_driver || !frame)return -1;
 if(size<sizeof(ETHhdr) || size>LAN_MAX_FRAME)return -2;
 memcpy(&h,frame,sizeof(h));
 rx_count++;
 if(lan_verbose)printf("LANIO RX: %lu bytes, ethertype=%04x\n",(unsigned long)size,
   (unsigned)(((unsigned)frame[12]<<8)|(unsigned)frame[13]));
 msgConstructBuffer(&m,(char *)(frame+sizeof(h)),(long)(size-sizeof(h)));
 msgSetAttr(&m,0,&h,sizeof(h));
 rc=lan_upper->demux(lan_upper,lan_driver,&m);
 return rc==XK_SUCCESS?0:-3;
}
int xklan_read_raw(unsigned char *buf,bridge_word cap,bridge_word *size){
 if(!lan_port || !buf || !size)return -1;
 return lan_read(lan_port,(char *)buf,cap,size);
}
int xklan_recv_one(void){
 bridge_word size=0;int rc;
 if(!lan_port || !lan_upper || !lan_driver)return -1;
 puts("LANIO: DD_LanRead may block indefinitely until a frame arrives.");
 fflush(stdout);
 rc=xklan_read_raw((unsigned char *)receive_frame,sizeof(receive_frame),&size);
 if(rc){printf("LANIO DD_LanRead failed: %d\n",rc);return rc;}
 return xklan_dispatch((unsigned char *)receive_frame,size);
}

/* IBM DD_GetInfo yields four words, not a proven MAC layout. Refuse to
   derive a MAC address from unverified offsets. */
int xklan_detect_mac(ETHhost *mac){
 bridge_word info[4];int rc;
 (void)mac;
 if(!lan_port)return -1;
 rc=bridge_getinfo(lan_port,info);
 if(rc)return rc;
 printf("LANIO: DD_GetInfo returned %08lx %08lx %08lx %08lx\n",
  (unsigned long)info[0],(unsigned long)info[1],
  (unsigned long)info[2],(unsigned long)info[3]);
 puts("LANIO: MAC field layout unknown; supply mac= in NETWORK.CNF");
 return -20;
}
int xklan_set_mac(const ETHhost *mac){
 if(!mac||!lan_port)return -1;
 lan_mac=*mac;lan_has_mac=1;return 0;
}

bridge_word xklan_opened_port(void){return lan_port;}

/* The client Open must be matched with Close on every normal exit
   and recoverable initialization failure. A process crash cannot be
   caught here and may still require a driver reset/reboot. */
int xklan_close(void)
{
 int rc;
 if(!lan_port)return 0;
 rc=bridge_close_device(lan_port);
 printf("LANIO DD_Close: rc=%d port=%08lx\n",rc,(unsigned long)lan_port);
 if(!rc){lan_port=0;lan_driver=0;lan_upper=0;lan_has_mac=0;}
 return rc;
}
