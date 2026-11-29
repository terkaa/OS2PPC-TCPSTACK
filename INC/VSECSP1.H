/*
 * $RCSfile: VSECSP1.H,v $
 *
 * x-kernel v3.2
 *
 * Copyright (c) 1993,1991,1990  Arizona Board of Regents
 *
 *
 * $Log: VSECSP1.H,v $
 * Revision 1.2  1995/05/01 22:57:36  spatsch
 *  Changed algorithm nameing.
 *
 * Revision 1.1  1995/04/21  20:35:29  spatsch
 * Initial revision
 *
 *
 */

#define VSECSEL_CLEAR	 	 0
#define VSECSEL_SAFE		 1
#define VSECSEL_PRIVATE		 2
#define VSECSEL_SIG		 3

#define VSECSEL_SAID_IP		 0
#define VSECSEL_ANY_ALGORITHM	 1

#ifdef __STDC__

void	vsecselspi_init( XObj );

#endif /* __STDC__ */
