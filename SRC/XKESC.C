/* Native OS/2 immediate Esc polling for XKSOCK clients.
 * Never terminate a process from this worker thread: the main thread
 * owns the sockets and must close them before exit.
 */
#define INCL_DOSPROCESS
#define INCL_KBD
#include <os2.h>
#include <stdio.h>
#include <string.h>
#include "XKESC.H"
static volatile int esc=0,active=0,reading=0;
static TID tid=0;
static VOID APIENTRY watcher(ULONG arg)
{
 KBDKEYINFO key; APIRET rc;
 (void)arg;
 while(active && !esc){
  if(!reading){
   memset(&key,0,sizeof(key));
   rc=KbdPeek(&key,0);
   if(rc==0 && (key.fbStatus & 0x40) && key.chChar==27){
    memset(&key,0,sizeof(key));
    if(KbdCharIn(&key,IO_NOWAIT,0)==0){
     if(key.chChar==27){esc=1;break;}
    }
   }
  }
  DosSleep(40UL);
 }
}
int xkesc_start(void)
{
 APIRET rc;esc=0;active=1;reading=0;tid=0;
 rc=DosCreateThread(&tid,watcher,0UL,0UL,16384UL);
 if(rc){active=0;return -1;}return 0;
}
int xkesc_requested(void){return esc;}
void xkesc_stop(void){active=0;}
/* Unbuffered interactive input. Esc works without Return at the FTP prompt.
 * The watcher does not read from the keyboard during this function.
 */
char *xkesc_getline(char *buf,unsigned size)
{
 KBDKEYINFO key;APIRET rc;unsigned n=0;unsigned char c;
 if(!buf || size<2)return 0;
 reading=1;
 while(!esc){
  memset(&key,0,sizeof(key));
  rc=KbdCharIn(&key,IO_NOWAIT,0);
  if(rc || !(key.fbStatus & 0x40)){DosSleep(20UL);continue;}
  c=(unsigned char)key.chChar;
  if(c==27){esc=1;break;}
  if(c=='\r' || c=='\n'){putchar('\n');break;}
  if(c==8){if(n){n--;fputs("\b \b",stdout);}continue;}
  if(c>=32 && c<127 && n<size-1){buf[n++]=(char)c;putchar((int)c);}
 }
 reading=0;
 if(esc)return 0;
 buf[n]=0;return buf;
}
