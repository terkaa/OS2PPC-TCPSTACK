#ifndef XK_SYNC_H
#define XK_SYNC_H
/* Single-thread bootstrap primitive. Never blocks; no hardware concurrency. */
typedef struct { unsigned count; } XKSemaphore;
void xk_sem_init(XKSemaphore *s, unsigned initial);
int xk_sem_trywait(XKSemaphore *s);
void xk_sem_signal(XKSemaphore *s);
#endif
