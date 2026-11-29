/*     
 * $RCSfile: ip_rom.c,v $
 *
 * x-kernel v3.2
 *
 * Copyright (c) 1993,1991,1990  Arizona Board of Regents
 *
 *
 * $Log: ip_rom.c,v $
 * Revision 1.5  1994/01/27 17:09:23  menze
 *   [ 1994/01/13          menze ]
 *   Now uses library routines for rom options
 *
 */

/* 
 * ROM file processing
 */


#include "xkernel.h"
#include "ip_i.h"
#include "romopt.h"

#ifdef __STDC__

static xkern_return_t   gwOpt( XObj, char **, int, int, VOID * );

#else

static xkern_return_t   gwOpt();

#endif /* __STDC__ */


static XObjRomOpt	rOpts[] = {
    { "gateway", 3, gwOpt }
};


static xkern_return_t
gwOpt( self, str, nFields, line, arg )
    XObj	self;
    char	**str;
    int		nFields, line;
    VOID	*arg;
{
    IPhost	iph;

    if ( str2ipHost(&iph, str[2]) == XK_FAILURE ) {
	return XK_FAILURE;
    }
    ipSiteGateway = iph;
    xTraceP1(self, TR_EVENTS, "loaded default GW %s from rom file",
	    ipHostStr(&ipSiteGateway));
    return XK_SUCCESS;
}


void
ipProcessRomFile( self )
    XObj	self;
{
    findXObjRomOpts(self, rOpts, sizeof(rOpts)/sizeof(XObjRomOpt), 0);
}
