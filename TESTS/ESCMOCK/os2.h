#ifndef OS2_H
#define OS2_H
#define APIENTRY
#define IO_WAIT 0
#define IO_NOWAIT 1
#define INCL_DOSPROCESS
#define INCL_KBD
#define SEM_INDEFINITE_WAIT 0xffffffffUL
typedef unsigned long ULONG;
typedef unsigned long APIRET;
typedef unsigned long TID;
typedef void VOID;
typedef struct {unsigned char chChar, chScan, fbStatus, bNlsShift; unsigned short fsState; unsigned long time;} KBDKEYINFO;
APIRET KbdPeek(KBDKEYINFO *,unsigned short);
APIRET KbdCharIn(KBDKEYINFO *, unsigned short,unsigned short);
APIRET DosCreateThread(TID *,VOID (APIENTRY *)(ULONG),ULONG,ULONG,ULONG);
void DosSleep(ULONG);
#endif
