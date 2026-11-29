/* Host-only no-device mocks. Never ship this object in OS/2 build. */
#include "LANRPC.H"
#include <stdio.h>
bridge_word ns_root_dir=0;
int bridge_resolve_lan(const char *d,bridge_word *p){(void)d;(void)p;puts("HOST MOCK: no IBM LAN device");return -99;}
int bridge_open_device(bridge_word d,bridge_word *p){(void)d;(void)p;return -99;}
int bridge_getinfo(bridge_word p,bridge_word o[4]){(void)p;(void)o;return -99;}
int lan_write(bridge_word p,const void *f,bridge_word n){(void)p;(void)f;(void)n;return -99;}
int lan_read(bridge_word p,void *b,bridge_word c,bridge_word *n){(void)p;(void)b;(void)c;(void)n;return -99;}
