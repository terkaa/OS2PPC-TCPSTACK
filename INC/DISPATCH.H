/*     
 * $RCSfile: dispatch.h,v $
 *
 * x-kernel v3.2
 *
 * Copyright (c) 1993,1991,1990  Arizona Board of Regents
 *
 *
 * $Log: dispatch.h,v $
 * Revision 1.1  1994/04/18 21:58:12  slm
 * Initial revision
 *
 */

/* DISPATCH protocol control operations */
#define DISPATCH_RESTORE_SESSN (DISPATCH_CTL*MAXOPS + 1)

/* DISPATCH session control operations */
#define DISPATCH_ISALIVE       (DISPATCH_CTL*MAXOPS + 2)
