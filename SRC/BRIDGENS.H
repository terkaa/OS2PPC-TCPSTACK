#ifndef BRIDGENS_H
#define BRIDGENS_H
typedef unsigned long bridge_word; /* 32-bit on OS/2 PPC */
typedef unsigned short bridge_uchar; /* 16-bit character */
#define BRIDGE_BAD_ARG       -1
#define BRIDGE_NO_ROOT       -2
#define BRIDGE_CONVERT_FAIL  -3
#define BRIDGE_RESOLVE_FAIL  -4
#define BRIDGE_NOT_FOUND     -5
#define BRIDGE_RPC_FAIL      -6
#define BRIDGE_DEVICE_FAIL   -7
#define BRIDGE_EMPTY_HANDLE  -8
int bridge_resolve_lan(const char *device, bridge_word *port);
int bridge_open_device(bridge_word device_port, bridge_word *opened_port);
int bridge_close_device(bridge_word opened_port);
int bridge_set_rx(bridge_word opened_port, bridge_word app_port, bridge_word ethertype);
int bridge_getinfo(bridge_word opened_port, bridge_word output[4]);
#endif
