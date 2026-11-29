/* Host-only OS/2 API declarations for XKSRV.C regression. */
#ifndef OS2_EXT_H
#define OS2_EXT_H
#include <stddef.h>
typedef unsigned long ULONG;
typedef unsigned long HFILE;
typedef unsigned long HPIPE;
typedef unsigned long HEV;
typedef unsigned long TID;
typedef void VOID;
typedef void *PVOID;
typedef char *PSZ;
typedef void *PEAOP2;
#define APIENTRY
#define FILE_NORMAL 0
#define OPEN_ACTION_OPEN_IF_EXISTS 1
#define OPEN_ACTION_FAIL_IF_NEW 0
#define OPEN_ACCESS_READWRITE 2
#define OPEN_SHARE_DENYNONE 3
#define SEM_INDEFINITE_WAIT 0xffffffffUL
#define NP_ACCESS_DUPLEX 2
#define NP_TYPE_BYTE 0
#define NP_READMODE_BYTE 0
#define NP_WAIT 0
#define QSV_MS_COUNT 14
extern ULONG DosRead(HFILE,PVOID,ULONG,ULONG *);
extern ULONG DosWrite(HFILE,PVOID,ULONG,ULONG *);
extern ULONG DosOpen(PSZ,HFILE *,ULONG *,ULONG,ULONG,ULONG,ULONG,PEAOP2);
extern ULONG DosWaitNPipe(PSZ,ULONG);
extern ULONG DosClose(HFILE);
extern ULONG DosCreateEventSem(PSZ,HEV *,ULONG,ULONG);
extern ULONG DosPostEventSem(HEV);
extern ULONG DosCloseEventSem(HEV);
extern ULONG DosResetEventSem(HEV,ULONG *);
extern ULONG DosWaitEventSem(HEV,ULONG);
extern ULONG DosCreateNPipe(PSZ,HPIPE *,ULONG,ULONG,ULONG,ULONG,ULONG);
extern ULONG DosConnectNPipe(HPIPE);
extern ULONG DosDisConnectNPipe(HPIPE);
extern ULONG DosCreateThread(TID *,VOID(APIENTRY *)(ULONG),ULONG,ULONG,ULONG);
extern ULONG DosSleep(ULONG);
extern ULONG DosQuerySysInfo(ULONG,ULONG,PVOID,ULONG);
#endif
