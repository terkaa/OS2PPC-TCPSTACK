#ifndef LANRPC_H
#define LANRPC_H
#include "BRIDGENS.H"

/* Reconstructed IBM OS/2 PowerPC LAN RPC protocol.
   The caller MUST use the device communication port from DD_Open.
   These calls have not been verified against physical Ethernet hardware. */
#define LAN_RX_BUFSIZE 4096UL
#define LAN_MAX_FRAME   1518UL
#define LAN_BAD_ARG      (-21)
#define LAN_TOO_LONG     (-22)

int lan_write(bridge_word port, const void *frame, bridge_word length);
int lan_read(bridge_word port, void *buffer, bridge_word capacity,
             bridge_word *received_length);
#endif
