/* Host-only close stub used by FULL.MAK regression harness. */
#include "LANRPC.H"
int bridge_close_device(bridge_word port){(void)port;return 0;}
