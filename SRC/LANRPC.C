/* Client-side DD_LanWrite and DD_LanRead wrappers reconstructed from
   IBM /MK/LIBLAN.SO and /MK/REMOTEFS. OS/2 PPC is 32-bit.
   No dependency on LIBLAN.SO: this uses existing mk_msg_call import. */
#include "LANRPC.H"

#define RPC_LAN_WRITE 0x000CF468UL
#define RPC_LAN_READ  0x000CF46AUL

extern int mk_msg_call(bridge_word, bridge_word, const void *, void *);

int lan_write(bridge_word port, const void *frame, bridge_word length)
{
    bridge_word request[2];
    bridge_word reply[1];
    int rc;
    if (!port || !frame || length < 14 || length > LAN_MAX_FRAME)
        return LAN_BAD_ARG;
    request[0] = (bridge_word)frame;
    request[1] = length;
    reply[0] = 0;
    rc = mk_msg_call(port, RPC_LAN_WRITE, request, reply);
    if (rc != 0)
        return rc;
    return (int)reply[0];
}

int lan_read(bridge_word port, void *buffer, bridge_word capacity,
             bridge_word *received_length)
{
    bridge_word request[1];
    bridge_word reply[2];
    int rc;
    if (received_length)
        *received_length = 0;
    /* IBM REMOTEFS used a 4096-byte buffer. The protocol does not send
       buffer capacity to the driver, so smaller buffers are unsafe. */
    if (!port || !buffer || !received_length || capacity < LAN_RX_BUFSIZE)
        return LAN_BAD_ARG;
    request[0] = (bridge_word)buffer;
    reply[0] = reply[1] = 0;
    rc = mk_msg_call(port, RPC_LAN_READ, request, reply);
    if (rc != 0)
        return rc;
    if (reply[0] != 0)
        return (int)reply[0];
    if (reply[1] > capacity)
        return LAN_TOO_LONG;
    *received_length = reply[1];
    return 0;
}
