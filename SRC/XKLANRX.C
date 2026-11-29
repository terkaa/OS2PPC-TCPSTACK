/* Callback-driven LAN receive. DD_LanReceive invokes an application RPC
 * server which queues frames; main thread dispatches under x-kernel gate. */
#define INCL_DOSPROCESS
#define INCL_DOSSEMAPHORES
#include <os2.h>
#include <stdio.h>
#include "XKLOG.H"
#include <stdlib.h>
#include <string.h>
#include "XKLAN.H"
#include "LANRPC.H"
#include "BRIDGENS.H"
#include "XKCORE.H"
#include "XKLANRX.H"
#include "XKDIAG.H"
#include "XKSTOP.H"
#ifdef XK_OS2_NATIVE_THREADS
#define RX_SLOTS 128 /* 194 KB of frame storage; absorb RX bursts */
#define RX_WAIT_MS 250UL /* check Ctrl+C four times per second */
#define RX_STACK 65536UL
typedef struct { unsigned char data[LAN_MAX_FRAME]; bridge_word size; } RxSlot;
static struct {
 HMTX lock;
 HEV available;
 RxSlot slots[RX_SLOTS];
 unsigned read_index,write_index,count,peak;
 int failed,dropped;
 int stop;
 bridge_word cb_port, cb_max, cb_class;
 TID cb_tid;
} rx;
/* Callback ingress copies complete frames without entering x-kernel. */
int xklan_rx_enqueue(const unsigned char *frame, bridge_word n)
{
 ULONG osrc;
 RxSlot *slot;
 if(!frame || n<14UL || n>LAN_MAX_FRAME || !rx.lock || !rx.available) {
  XDBG("F80","invalid callback data or queue not initialized");
  return -1;
 }
 osrc=DosRequestMutexSem(rx.lock,SEM_INDEFINITE_WAIT);
 if(osrc){XDBGRC("F81","DosRequestMutexSem failed",osrc);return -2;}
 if(rx.stop){DosReleaseMutexSem(rx.lock);return -3;}
 if(rx.count==RX_SLOTS){
  int drops=++rx.dropped;
  DosReleaseMutexSem(rx.lock);
  /* Report only the first overflow and then every 64 drops.
   * Never write to the console/file while holding the RX mutex. */
  if(drops==1 || (drops%64)==0)
   printf("LANIO RX overflow: dropped=%d capacity=%u\n",drops,(unsigned)RX_SLOTS);
  return -4;
 }
 slot=&rx.slots[rx.write_index];
 memcpy(slot->data,frame,(size_t)n);
 slot->size=n;
 rx.write_index=(rx.write_index+1)%RX_SLOTS;
 rx.count++;
 if(rx.count>rx.peak)rx.peak=rx.count;
 DosPostEventSem(rx.available);
 DosReleaseMutexSem(rx.lock);
 return 0;
}
/* LAN99 IBM application LAN RPC server ABI; imported from libaland/libmk. */
extern bridge_word _mk_portspace_self_;
extern bridge_word _mk_vmspace_self_;
extern int vm_deallocate(bridge_word,bridge_word,bridge_word);
extern int dd_rpc_init_applan(bridge_word,bridge_word *,bridge_word *,void *);
extern int dd_lan_app_server(void *,void *,bridge_word,bridge_word);
extern int port_create(bridge_word,bridge_word,bridge_word *);
extern int port_insert_right(bridge_word,bridge_word *,bridge_word,bridge_word);
extern int mk_msg_server(int (*)(void *,void *,bridge_word,bridge_word),bridge_word,bridge_word);
/* DD_LanReceive callback: copy before releasing transferred VM memory. */
static int rx_onframe(bridge_word port,const void *frame,bridge_word n)
{
 int rc,vmrc=0;
 static unsigned callback_count=0;
 int sample;
 ++callback_count;
 sample=xklan_get_verbose() && (callback_count<=8 || (callback_count%64)==0);
 if(sample){
  printf("XDBG F10 DD_LanReceive #%u port=%08lx frame=%08lx len=%lu\n",
   callback_count,(unsigned long)port,(unsigned long)(bridge_word)frame,
   (unsigned long)n);fflush(stdout);
  XDBG("F11","before RX queue copy");
 }
 rc=xklan_rx_enqueue((const unsigned char *)frame,n);
 /* RX overflow is already rate-limited in enqueue. */
 if(sample || (rc && rc!=-4)) XDBGRC("F12","RX queue copy returned",rc);
 if(frame && n){
  if(sample) XDBG("F13","before vm_deallocate callback frame");
  vmrc=vm_deallocate(_mk_vmspace_self_,(bridge_word)frame,n);
  if(sample || vmrc) XDBGRC("F14","vm_deallocate returned",vmrc);
 }
 return rc?5:0;
}
static void *callback_table[1]={(void *)rx_onframe};
static int rx_demux(void *req,void *reply,bridge_word a,bridge_word b)
{
 int rc;
 static unsigned demux_count=0;
 int sample;
 ++demux_count;
 sample=xklan_get_verbose() && (demux_count<=8 || (demux_count%64)==0);
 if(sample) XDBG("D00","callback RPC demux entered");
 rc=dd_lan_app_server(req,reply,a,b);
 /* Return 1 is the normal 'RPC handled' result, not an error. */
 if(sample || (rc!=1 && rc!=0)) XDBGRC("D01","callback RPC demux returned",rc);
 return rc;
}
static VOID APIENTRY rx_server(ULONG unused)
{
 int rc; ULONG osrc; (void)unused;
 XDBG("C00","callback thread entered");
 printf("XDBG C01 before mk_msg_server max=%lu port=%08lx\n",
  (unsigned long)rx.cb_max,(unsigned long)rx.cb_port);fflush(stdout);
 rc=mk_msg_server(rx_demux,rx.cb_max,rx.cb_port);
 XDBGRC("C02","mk_msg_server returned unexpectedly",rc);
 if(rx.lock && rx.available){
  osrc=DosRequestMutexSem(rx.lock,SEM_INDEFINITE_WAIT);
  if(!osrc){rx.failed=rc?rc:5;DosPostEventSem(rx.available);DosReleaseMutexSem(rx.lock);}
  else XDBGRC("C03","unable to signal RPC server exit",osrc);
 }
 return;
}
static int rx_start(void)
{
 int rc; ULONG trc;
 XDBG("R00","before dd_rpc_init_applan");
 rc=dd_rpc_init_applan(0UL,&rx.cb_max,&rx.cb_class,callback_table);
 XDBGRC("R01","dd_rpc_init_applan returned",rc);
 if(rc)return rc;
 printf("XDBG R02 callback class=%08lx max=%lu table=%08lx\n",
   (unsigned long)rx.cb_class,(unsigned long)rx.cb_max,
   (unsigned long)(bridge_word)callback_table);fflush(stdout);
 XDBG("R03","before port_create");
 rc=port_create(_mk_portspace_self_,rx.cb_class,&rx.cb_port);
 XDBGRC("R04","port_create returned",rc);
 printf("XDBG R05 created callback port=%08lx\n",(unsigned long)rx.cb_port);fflush(stdout);
 if(rc || !rx.cb_port)return rc?rc:6;
 XDBG("R06","before port_insert_right");
 rc=port_insert_right(_mk_portspace_self_,&rx.cb_port,rx.cb_port,20UL);
 XDBGRC("R07","port_insert_right returned",rc);
 if(rc)return rc;
 XDBG("R08","before DosCreateThread callback RPC server");
 rx.cb_tid=0;
 trc=DosCreateThread(&rx.cb_tid,rx_server,0UL,0UL,RX_STACK);
 XDBGRC("R09","DosCreateThread returned",trc);
 printf("XDBG R10 callback thread tid=%lu stack=%lu\n",
  (unsigned long)rx.cb_tid,(unsigned long)RX_STACK);fflush(stdout);
 if(trc || !rx.cb_tid)return trc?(int)trc:6;
 XDBG("R11","OS/2 thread created; Mach RPC server will start on this thread");
 printf("LANIO: DD_LanReceive port=%08lx class=%08lx size=%lu\n",
   rx.cb_port,rx.cb_class,rx.cb_max);fflush(stdout);
 XDBG("R12","before bridge_set_rx (DD_SetInfo selector=3 wildcard=ffff)");
 rc=bridge_set_rx(xklan_opened_port(),rx.cb_port,0xffffUL);
 XDBGRC("R13","bridge_set_rx returned",rc);
 return rc;
}
int xklan_threaded_run(int max_frames)
{
 int i,rc,failed=0;ULONG osrc,posts;unsigned idle_ticks=0;RxSlot frame;
 XDBG("Q00","enter xklan_threaded_run");
 if(max_frames<0)return -1;
 memset(&rx,0,sizeof(rx));
 XDBG("Q01","before xk_core_init");
 rc=xk_core_init();
 XDBGRC("Q02","xk_core_init returned",rc);
 if(rc)return -2;
 XDBG("Q03","before DosCreateMutexSem RX queue");
 osrc=DosCreateMutexSem((PSZ)0,&rx.lock,0,0);
 XDBGRC("Q04","DosCreateMutexSem returned",osrc);
 if(osrc)return -3;
 XDBG("Q05","before DosCreateEventSem RX queue");
 osrc=DosCreateEventSem((PSZ)0,&rx.available,0,0);
 XDBGRC("Q06","DosCreateEventSem returned",osrc);
 if(osrc){DosCloseMutexSem(rx.lock);return -4;}
 XDBG("Q07","before rx_start");
 rc=rx_start();
 XDBGRC("Q08","rx_start returned",rc);
 if(rc){printf("LANIO: receive registration failed rc=%d\n",rc);fflush(stdout);
  /* Queue remains allocated: RPC thread may already be running. */
  return -5;}
 XDBG("Q09","receive callback registered; entering RX queue wait loop");
 for(i=0;max_frames==0 || i<max_frames;i++){
  for(;;){
   if(xkstop_requested()){
    XDBG("Q90","Ctrl+C request observed by RX dispatcher");goto finish;
   }
   osrc=DosRequestMutexSem(rx.lock,SEM_INDEFINITE_WAIT);if(osrc)abort();
   if(rx.count){
    RxSlot *s=&rx.slots[rx.read_index];
    /* Copy under queue lock; dispatch occurs after releasing it. */
    frame=*s;rx.read_index=(rx.read_index+1)%RX_SLOTS;rx.count--;
    if(!rx.count)DosResetEventSem(rx.available,&posts);
    DosReleaseMutexSem(rx.lock);break;
   }
   if(rx.failed){failed=rx.failed;DosReleaseMutexSem(rx.lock);goto finish;}
   /* Clear event while holding queue lock to avoid lost wakeups. */
   DosResetEventSem(rx.available,&posts);
   DosReleaseMutexSem(rx.lock);
   osrc=DosWaitEventSem(rx.available,RX_WAIT_MS);
   if(osrc==640UL){ /* OS/2 ERROR_TIMEOUT */
    if(max_frames==0){
     if(++idle_ticks>=120){
      printf("LANIO continuous: RX=%d TX=%d TX-errors=%d dropped=%d peak=%u/%u processed=%d\n",
       xklan_rx_count(),xklan_tx_count(),xklan_tx_errors(),rx.dropped,
       rx.peak,(unsigned)RX_SLOTS,i);
      fflush(stdout);idle_ticks=0;
     }
     continue;
    }
    failed=-6;goto finish;
   }
   if(osrc){
    if(xkstop_requested())goto finish;
    failed=-6;goto finish;
   }
   idle_ticks=0;
  }
  if(xklan_get_verbose() && (i<8 || (i%64)==0)) XDBG("Q20","before xk_core_enter for frame");
  xk_core_enter();
  if(xklan_get_verbose() && (i<8 || (i%64)==0)) XDBG("Q21","before xklan_dispatch");
  rc=xklan_dispatch(frame.data,frame.size);
  if((xklan_get_verbose() && (i<8 || (i%64)==0)) || rc) XDBGRC("Q22","xklan_dispatch returned",rc);
  xk_core_leave();
  if(xklan_get_verbose() && (i<8 || (i%64)==0)) XDBG("Q23","frame dispatched and gate released");
  if(rc){failed=rc;goto finish;}
 }
finish:
 osrc=DosRequestMutexSem(rx.lock,SEM_INDEFINITE_WAIT);if(osrc)abort();
 rx.stop=1;
 printf("LANIO threaded: processed=%d dropped=%d peak=%u/%u error=%d\n",
  i,rx.dropped,rx.peak,(unsigned)RX_SLOTS,failed);
 DosReleaseMutexSem(rx.lock);
 /* DD_Close in the caller clears DEC98W's callback registration.
  * Leave callback objects alive until the process exits.  This prevents
  * an in-flight Mach RPC from dereferencing a destroyed queue.
  * Callback port lifetime is process-scoped; live registration should only
  * be torn down when the driver provides a verified unregister procedure. */
 return failed;
}
#else
int xklan_threaded_run(int max_frames){(void)max_frames;return -1;}
#endif
