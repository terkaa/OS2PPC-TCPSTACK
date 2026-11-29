#ifndef XKLANRX_H
#define XKLANRX_H
/* Registers DD_LanReceive RPC server and dispatches queued frames. */
int xklan_threaded_run(int max_frames);
/* Driver callback ingress. */
int xklan_rx_enqueue(const unsigned char *frame, unsigned long length);
#endif
