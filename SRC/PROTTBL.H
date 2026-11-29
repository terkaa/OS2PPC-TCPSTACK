/*
 * $RCSfile: prottbl.h,v $
 *
 * x-kernel v3.2
 *
 * Copyright (c) 1993,1991,1990  Arizona Board of Regents
 *
 *
 * $Log: prottbl.h,v $
 * Revision 1.9.1.1  1994/04/19 00:21:20  menze
 * prottbl functions now use 32-bit ProtId
 *
 * Revision 1.9  1993/12/15  23:06:15  menze
 * Modifications from UMass:
 *
 *   [ 93/07/27          yates ]
 *   added relProtNumById() function
 *
 */

/* 
 * Interface to the protocol table utility
 */

#ifndef prottbl_h
#define prottbl_h

#ifndef upi_h
#  include "UPI.H"
#endif

#ifndef platform_h
#  include "PLATFORM.H"
#endif

typedef	xk_int32	ProtId;
#define	PROTID_HEX_FORMAT	XK_INT32_HEX_FORMAT
#define PROTID_DEC_FORMAT	XK_INT32_DEC_FORMAT

/* 
 * return the protocol id number of the protocol by looking in the table.
 * If no entry for this protocol exists, -1 is returned.
 */
extern ProtId	protTblGetId(
#ifdef __STDC__
			 char *protocolName
#endif
			 );

/* 
 * relProtNum -- return the number of hlp relative to llp.  If this
 * number can not be determined from the table, -1 is returned.  This
 * should be considered an error.
 */
extern ProtId	relProtNum(
#ifdef __STDC__
			   XObj hlp, XObj llp
#endif
			   );

/* 
 * relProtNumById -- return the number of protocol with ID hlpId relative 
 * to llp.  If this number can not be determined from the table, -1 is 
 * returned.  This should be considered an error.
 */
extern ProtId	relProtNumById(
#ifdef __STDC__
                               ProtId hlpId, XObj llp
#endif
                              );


extern void	prottbl_init( void );


#  ifdef XK_DEBUG

/* 
 * Display the contents of the protocol table map
 */
void
protTblDisplayMap(
#    ifdef __STDC__
		  void
#    endif
		  );
#  endif  /* XK_DEBUG */

#endif /* !prottbl_h */
