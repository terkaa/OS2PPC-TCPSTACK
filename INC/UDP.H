/* 
 * $RCSfile: udp.h,v $
 *
 * x-kernel v3.2
 *
 * Copyright (c) 1993,1991,1990  Arizona Board of Regents
 *
 *
 * $Log: udp.h,v $
 * Revision 1.9  1994/01/10 17:53:33  menze
 *   [ 1994/01/05          menze ]
 *   PROTNUM changed to PORTNUM
 *
 */

#ifndef udp_h
#define udp_h

#ifndef ip_h
#include "ip.h"
#endif

#define UDP_ENABLE_CHECKSUM (UDP_CTL * MAXOPS + 0)
#define UDP_DISABLE_CHECKSUM (UDP_CTL * MAXOPS + 1)
#define UDP_GETFREEPORTNUM	(UDP_CTL * MAXOPS + 2)
#define UDP_RELEASEPORTNUM	(UDP_CTL * MAXOPS + 3)

#  ifdef __STDC__

void	udp_init( XObj );

#  endif


#endif
