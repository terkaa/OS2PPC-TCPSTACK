/* 
 * $RCSfile: vdrop.h,v $
 *
 * x-kernel v3.2
 *
 * Copyright (c) 1993,1991,1990  Arizona Board of Regents
 *
 *
 * $Revision: 1.4 $
 * $Date: 1993/12/11 00:23:19 $
 */

#ifndef vdrop_h
#define vdrop_h
   
#  ifdef __STDC__

void	vdrop_init( XObj );

#  endif

#define VDROP_GETINTERVAL	(VDROP_CTL * MAXOPS + 0)
#define VDROP_SETINTERVAL	(VDROP_CTL * MAXOPS + 1)


#endif /* ! vcache_h */
