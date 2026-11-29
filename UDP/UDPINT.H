/*
 * $RCSfile: UDPINT.H,v $
 *
 * x-kernel v3.2
 *
 * Copyright (c) 1993,1991,1990  Arizona Board of Regents
 *
 *
 * $Log: UDPINT.H,v $
 * Revision 1.14  1994/11/23 00:00:42  dorgival
 * Added prototypes for some functions now in udp_hdr.
 *
 * Revision 1.14  1994/11/18  22:08:03  dorgival
 * Added prototypes for some functions now in udp_hdr.
 *
 * Revision 1.13  1993/12/07  00:59:41  menze
 * Now uses IP_GETPSEUDOHDR to determine protocol number relative to IP,
 * so llpProtNum no longer stored in protocol state
 *
 */

#include "udp_port.h"

#define	HLEN	(sizeof(HDR))

typedef struct header {
    UDPport 	sport;	/* source port */
    UDPport 	dport;	/* destination port */
    u_short 	ulen;	/* udp length */
    u_short	sum;	/* udp checksum */
} HDR;

typedef struct pstate {
    Map   	activemap;
    Map		passivemap;
    VOID	*portstate;
} PSTATE;

typedef struct sstate {
    HDR         hdr;
    IPpseudoHdr	pHdr;
    u_char	useCkSum;
} SSTATE;

/*
 * The active map is keyed on the pair of ports and the lower level IP
 * session.
 */
typedef struct {
    UDPport   	localport;
    UDPport  	remoteport;
    Sessn	lls;
} ActiveId;

typedef struct {
    Msg		*m;
    XObj 	s;
} storeInfo;

/*
 * The key for the passive map is just the local UDP port number.
 */
typedef UDPport PassiveId;

#define USE_CHECKSUM_DEF 0

/*
 * The following variables/functions are shared by udp_marshal.usit and udp.c
 */

extern int traceudpp;

long udpHdrLoad( void *, char *, long, void * );
void udpHdrStore( void *, char *, long, void * );
