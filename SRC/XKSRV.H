#ifndef XKSRV_H
#define XKSRV_H
#include "XKERNEL.H"
int xksrv_attach(XObj tcp);
int xksrv_start(void);
void xksrv_stop(void);
#endif
