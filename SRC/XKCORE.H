#ifndef XKCORE_H
#define XKCORE_H
/* Stage 15: OS/2 Personality serialization of x-kernel entry points.
 * Only outer entry points acquire this lock; protocol calls remain nested.
 * A blocking x-kernel semaphore temporarily releases it. */
int xk_core_init(void);
void xk_core_enter(void);
void xk_core_leave(void);
int xk_core_drop_for_wait(void);
void xk_core_retake_after_wait(int dropped);
#endif
