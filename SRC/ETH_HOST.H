/* 
 * eth_host.h
 *
 * x-kernel v3.2
 *
 * Copyright (c) 1993,1991,1990  Arizona Board of Regents
 *
 *
 * $Revision: 1.3 $
 * $Date: 1993/12/11 00:23:13 $
 */


#ifndef eth_host_h
#define eth_host_h

/* Address types */
typedef struct {
    unsigned short	high;
    unsigned short	mid;
    unsigned short	low;
} ETHhost, ethAd_t;

#endif /* eth_host_h */
