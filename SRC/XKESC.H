#ifndef XKESC_H
#define XKESC_H
/* Esc sets a flag; only the main thread closes sockets and exits. */
#ifdef XK_OS2PPC
int xkesc_start(void);
int xkesc_requested(void);
void xkesc_stop(void);
char *xkesc_getline(char *buf, unsigned size);
#else
#include <stdio.h>
static int xkesc_start(void){return 0;}
static int xkesc_requested(void){return 0;}
static void xkesc_stop(void){}
static char *xkesc_getline(char *buf,unsigned size){return fgets(buf,(int)size,stdin);}
#endif
#endif
