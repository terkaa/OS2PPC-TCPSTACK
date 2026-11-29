#ifndef XKLAN_H
#define XKLAN_H
#include "XKERNEL.H"
#include "ETH.H"
/* Real hardware access is explicitly opt-in.  MAC must be supplied by caller
 * because the reconstructed DD_GetInfo ABI has NOT established MAC bytes. */
int xklan_open(const char *device, const ETHhost *mac);
int xklan_info(void);
int xklan_close(void);
void xklan_set_verbose(int on);
int xklan_get_verbose(void);
int xklan_detect_mac(ETHhost *mac);
int xklan_set_mac(const ETHhost *mac);
int xklan_dispatch(const unsigned char *frame, unsigned long size);
int xklan_read_raw(unsigned char *buf, unsigned long capacity, unsigned long *size);
int xklan_recv_one(void); /* blocking DD_LanRead: requires functioning NIC */
XObj xklan_driver(void);
int xklan_rx_count(void);
int xklan_tx_count(void);
int xklan_tx_errors(void);
unsigned long xklan_opened_port(void);
#endif
