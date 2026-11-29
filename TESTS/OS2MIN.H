/* Minimal OS/2 header for the HOSTSOCK.SH test ONLY. */
#ifndef OS2_MIN_H
#define OS2_MIN_H
typedef unsigned long ULONG;
typedef unsigned long HFILE;
typedef void *PVOID;
typedef char *PSZ;
typedef void *PEAOP2;
#define FILE_NORMAL 0
#define OPEN_ACTION_OPEN_IF_EXISTS 1
#define OPEN_ACTION_FAIL_IF_NEW 0
#define OPEN_ACCESS_READWRITE 2
#define OPEN_SHARE_DENYNONE 3
extern ULONG DosRead(HFILE,PVOID,ULONG,ULONG *);
extern ULONG DosWrite(HFILE,PVOID,ULONG,ULONG *);
extern ULONG DosOpen(PSZ,HFILE *,ULONG *,ULONG,ULONG,ULONG,ULONG,PEAOP2);
extern ULONG DosWaitNPipe(PSZ,ULONG);
extern ULONG DosClose(HFILE);
#endif
