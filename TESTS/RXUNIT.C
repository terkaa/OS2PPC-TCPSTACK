/* Compile the real native queue implementation with mock OS/2 semaphores.
   Runs no real driver code, and does not claim PowerStack hardware coverage. */
#define XK_OS2_NATIVE_THREADS
#include "../SRC/XKLANRX.C"
static int errors=0;
static unsigned posts=0;
static int locked=0;
ULONG DosRequestMutexSem(HMTX h,ULONG ms){(void)ms;if(!h || locked)return 1;locked=1;return 0;}
ULONG DosReleaseMutexSem(HMTX h){if(!h || !locked)return 1;locked=0;return 0;}
ULONG DosPostEventSem(HEV h){if(!h || !locked){errors++;return 1;}posts++;return 0;}
static void verify(int ok,const char *message){
 printf("%s %s\n",ok?"PASS":"FAIL",message);
 if(!ok)errors++;
}
int main(void){
 unsigned i;int rc;unsigned char pkt[60];
 memset(&rx,0,sizeof(rx));rx.lock=1;rx.available=1;
 memset(pkt,0,sizeof(pkt));
 verify(RX_SLOTS==128,"queue has 128 slots");
 for(i=0;i<RX_SLOTS;i++){
  pkt[14]=(unsigned char)i;
  rc=xklan_rx_enqueue(pkt,sizeof(pkt));
  if(rc!=0){errors++;break;}
 }
 verify(rx.count==RX_SLOTS && rx.peak==RX_SLOTS && rx.dropped==0,
        "128 queued frames without loss; peak recorded");
 pkt[14]=200;
 rc=xklan_rx_enqueue(pkt,sizeof(pkt));
 verify(rc==-4 && rx.dropped==1 && rx.count==RX_SLOTS && !locked,
        "129th frame reports overflow and releases mutex");
 for(i=0;i<40;i++){
  if(rx.slots[rx.read_index].data[14]!=(unsigned char)i)errors++;
  rx.read_index=(rx.read_index+1)%RX_SLOTS;rx.count--;
 }
 for(i=128;i<168;i++){
  pkt[14]=(unsigned char)i;
  rc=xklan_rx_enqueue(pkt,sizeof(pkt));if(rc)errors++;
 }
 verify(rx.count==RX_SLOTS && rx.write_index==40 && rx.peak==RX_SLOTS,
        "wraparound refills available slots without overflow");
 for(i=40;i<168;i++){
  if(rx.slots[rx.read_index].data[14]!=(unsigned char)i)errors++;
  rx.read_index=(rx.read_index+1)%RX_SLOTS;rx.count--;
 }
 verify(rx.count==0 && rx.read_index==rx.write_index && !locked,
        "FIFO order preserved across wraparound");
 verify(posts==168,"one wakeup post per accepted frame");
 verify(!errors,"native RX queue host regression");
 return errors?1:0;
}
