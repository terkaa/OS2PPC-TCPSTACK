/*
 * $RCSfile: vsecsel.h,v $
 *
 * x-kernel v3.2
 *
 * Copyright (c) 1993,1991,1990  Arizona Board of Regents
 *
 *
 * $Log: vsecsel.h,v $
 * Revision 1.3  1994/10/01 01:32:04  ho
 * Added signature option.
 *
 * Revision 1.2  1993/12/17  17:45:40  menze
 * Added _init prototype
 *
 */

#define VSECSEL_CLEAR	 	 0
#define VSECSEL_SAFE		 1
#define VSECSEL_PRIVATE		 2
#define VSECSEL_SIG		 3

#ifdef __STDC__

void	vsecsel_init( XObj );

#endif /* __STDC__ */
