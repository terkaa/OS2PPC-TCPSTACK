/*
 * join.h
 *
 * x-kernel v3.2
 *
 * Copyright (c) 1993  Arizona Board of Regents
 *
 *
 * $Revision: 1.1 $
 * $Date: 1994/03/06 21:06:55 $
 *
 */

#ifndef sendauth_bottom_h
#define sendauth_bottom_h

#define JOINMAXSEG  16

#define JOINGETNUMSEG  		(JOIN_CTL*MAXOPS + 0)
#define JOINGETORDER  		(JOIN_CTL*MAXOPS + 1)
#define JOINDONE 		(JOIN_CTL*MAXOPS + 2)
#define JOINSETCONTROL 		(JOIN_CTL*MAXOPS + 4)


#  ifdef __STDC__

void	sendauth_bottom_init( XObj );

#  endif


#endif
