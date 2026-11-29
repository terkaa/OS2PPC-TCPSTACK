#include "XKSYNC.H"
#include "XKLOG.H"
void xk_sem_init(XKSemaphore *s,unsigned initial){s->count=initial;}
int xk_sem_trywait(XKSemaphore *s){if(!s->count)return 0;--s->count;return 1;}
void xk_sem_signal(XKSemaphore *s){++s->count;}
