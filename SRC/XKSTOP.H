#ifndef XKSTOP_H
#define XKSTOP_H
/* Common OS/2 PPC console signal cancellation. Caller owns the context
 * on the MAIN THREAD stack until xkstop_restore() returns.
 * The private OS/2 types are declared in XKSIG.H, included only by callers
 * which install a handler. Other worker files need only requested().
 */
typedef struct XkStopCtx XkStopCtx;
int xkstop_install(XkStopCtx *ctx);
int xkstop_requested(void);
void xkstop_restore(XkStopCtx *ctx);
#endif
