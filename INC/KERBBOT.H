/*
 * join.h
 *
 * x-kernel v3.2
 *
 * Copyright (c) 1993  Arizona Board of Regents
 *
 *
 * $Revision: 1.1 $
 * $Date: 1994/03/11 21:13:46 $
 *
 */

#ifndef kerb_serv_bottom_h
#define kerb_serv_bottom_h

#define END_AUTHENTICATION      (KERBSERVBOT_CTL*MAXOPS + 0)

#  ifdef __STDC__

void	kerb_serv_bottom_init( XObj );

#  endif


#endif
