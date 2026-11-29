/*     
 * $RCSfile: TOTORDER.H,v $
 *
 * x-kernel v3.2
 *
 * Copyright (c) 1993,1991,1990  Arizona Board of Regents
 *
 *
 * $Log: TOTORDER.H,v $
 * Revision 1.1  1994/04/18 21:59:43  slm
 * Initial revision
 *
 */

/* TOTAL_ORDER protocol control operations */
#define TOTAL_RESTORE_SESSN (TOTAL_CTL*MAXOPS + 3)
#define TOTAL_GETCHECKPOINT (TOTAL_CTL*MAXOPS + 4)
