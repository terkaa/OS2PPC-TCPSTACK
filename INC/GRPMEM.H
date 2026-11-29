/*
 * $RCSfile: grpmem.h,v $
 *
 * x-kernel v3.2
 *
 * Copyright (c) 1993,1991,1990  Arizona Board of Regents
 *
 *
 */


/* These are the accepted control ops: */

enum {
    GRPMEM_ADDMEM = GRPMEM_CTL*MAXOPS,
    GRPMEM_DELMEM,
    GRPMEM_CNTMEM,
    GRPMEM_ALLMEM,
    GRPMEM_CNTGRP,
    GRPMEM_ALLGRP,
    GRPMEM_DELGRP,
    GRPMEM_SETOWN,
    GRPMEM_GETOWN,
    GRPMEM_CNTOWN
};
