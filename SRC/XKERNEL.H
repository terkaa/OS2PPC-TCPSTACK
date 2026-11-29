/* 
 * $RCSfile: xkernel.h,v $
 *
 * x-kernel v3.2
 *
 * Copyright (c) 1993,1991,1990  Arizona Board of Regents
 *
 *
 * $Log: xkernel.h,v $
 * Revision 1.27  1994/02/05 00:05:56  menze
 *   [ 1994/01/28          menze ]
 *   Renamed assert.h to XKASSERT.H
 *   Added romopt.h
 *
 */

#ifndef xkernel_h
#define xkernel_h

#include "PLATFORM.H"
#include "XK_DEBUG.H"
#include "UPI.H"
#include "PART.H"
#include "EVENT.H"
#include "XKASSERT.H"
#include "XTIME.H"
#include "PROTTBL.H"
#include "NETMASK.H"
#include "X_LIBC.H"
#include "X_UTIL.H"
#include "UPIINLIN.H"
#include "RWLOCK.H"
#include "GETHOST.H"
#include "ROMOPT.H"

/* Explicit return type: avoids implicit-int ABI mismatch for 16-bit checksum. */
u_short inCkSum(Msg *m, u_short *buf, int len);
#endif /* xkernel_h */
