/*
 * tcp_port.h
 *
 * x-kernel v3.2
 *
 * Copyright (c) 1993,1991,1990  Arizona Board of Regents
 *
 *
 * $Revision: 1.6 $
 * $Date: 1994/09/20 18:52:07 $
 */


typedef unsigned short TCPport;

#define MAX_PORT		0xffff
#define MIN_PORT		0

#define NAME 			tcp
#define PROT_NAME		"tcp"
#define TRACE_VAR		tcpp
#define	FIRST_USER_PORT		49152
#define PORT_MAP_SIZE		201

/* these defines are to support the Berkeley notion of reserved ports,
 * and are common to both udp and tcp.
 */
#define LOW_PORT_FLOOR 0
#define LOW_PORT_CEILING 1024

#define HIGH_PORT_FLOOR 1024
#define HIGH_PORT_CEILING MAX_PORT

#include "port_mgr.h"


