/* Minimal OS/2 ABI definitions for HOSTRX.SH only. */
#ifndef RX_OS2_H
#define RX_OS2_H
typedef unsigned long ULONG;
typedef unsigned long TID;
typedef unsigned long HMTX;
typedef unsigned long HEV;
typedef char *PSZ;
typedef void VOID;
#define APIENTRY
#define SEM_INDEFINITE_WAIT (~0UL)
extern ULONG DosRequestMutexSem(HMTX,ULONG);
extern ULONG DosReleaseMutexSem(HMTX);
extern ULONG DosPostEventSem(HEV);
extern ULONG DosResetEventSem(HEV,ULONG *);
extern ULONG DosWaitEventSem(HEV,ULONG);
extern ULONG DosCreateMutexSem(PSZ,HMTX *,ULONG,ULONG);
extern ULONG DosCreateEventSem(PSZ,HEV *,ULONG,ULONG);
extern ULONG DosCloseMutexSem(HMTX);
extern ULONG DosCreateThread(TID *,void (*)(ULONG),ULONG,ULONG,ULONG);
#endif
