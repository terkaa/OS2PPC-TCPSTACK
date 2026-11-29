/* HOST TEST ONLY: small subset of OS/2 exception declarations. */
#ifndef TESTSIGOS2_H
#define TESTSIGOS2_H
typedef unsigned long ULONG;
typedef ULONG APIRET;
typedef void *PVOID;
#define APIENTRY
#define SIG_SETFOCUS 1UL
#define SIG_UNSETFOCUS 0UL
#define XCPT_SIGNAL 0xC0010003UL
#define XCPT_SIGNAL_INTR 1UL
#define XCPT_SIGNAL_KILLPROC 3UL
#define XCPT_SIGNAL_BREAK 4UL
#define XCPT_CONTINUE_EXECUTION (~0UL)
#define XCPT_CONTINUE_SEARCH 0UL
struct _EXCEPTIONREGISTRATIONRECORD;
typedef struct _EXCEPTIONREPORTRECORD {
 ULONG ExceptionNum;
 ULONG cParameters;
 ULONG ExceptionInfo[4];
} EXCEPTIONREPORTRECORD,*PEXCEPTIONREPORTRECORD;
typedef struct _CONTEXTRECORD {ULONG spare;} CONTEXTRECORD,*PCONTEXTRECORD;
typedef ULONG (APIENTRY *ERR)(PEXCEPTIONREPORTRECORD,
 struct _EXCEPTIONREGISTRATIONRECORD *,PCONTEXTRECORD,PVOID);
typedef struct _EXCEPTIONREGISTRATIONRECORD {
 struct _EXCEPTIONREGISTRATIONRECORD *prev;
 ERR ExceptionHandler;
} EXCEPTIONREGISTRATIONRECORD,*PEXCEPTIONREGISTRATIONRECORD;
extern APIRET DosSetExceptionHandler(PEXCEPTIONREGISTRATIONRECORD);
extern APIRET DosUnsetExceptionHandler(PEXCEPTIONREGISTRATIONRECORD);
extern APIRET DosSetSignalExceptionFocus(ULONG,ULONG *);
extern APIRET DosAcknowledgeSignalException(ULONG);
extern ULONG DosSleep(ULONG);
extern ULONG test_signal(ULONG);
extern int test_focus_count(void);
extern int test_ack_count(void);
#endif
