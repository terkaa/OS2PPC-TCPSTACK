/* 
 * $RCSfile: ARPTABLE.H,v $
 *
 * x-kernel v3.2
 *
 * Copyright (c) 1993,1991,1990  Arizona Board of Regents
 *
 *
 * $Log: ARPTABLE.H,v $
 * Revision 1.6.2.1  1994/03/14 23:21:09  umass
 * Uses MAC48BitHosts instead of ETHhosts
 *
 */

typedef struct arpent	*ArpTbl;

/*
 * arpLookup -- Find the ETH/FDDI host equivalent of the given IP host.
 * If the value is not in the table, network ARP requests will be sent.
 * Returns 0 if the lookup was successful and -1 if it was not.
 */
int	arpLookup(
#ifdef __STDC__
		  XObj, IPhost *, MAC48bithost *
#endif
		  );

/*
 * arpRevLookup -- Find the IP host equivalent of the given ETH/FDDI host.
 * If the value is not in the table, network RARP requests will be sent.
 * Returns 0 if the lookup was successful and -1 if it was not.
 */
int	arpRevLookup(
#ifdef __STDC__
		     XObj, IPhost *, MAC48bithost *
#endif
		     );

/*
 * arpRevLookupTable -- Find the IP host equivalent of the given ETH/FDDI host.
 * Only looks in the local table, does not send network requests.
 * Returns 0 if the lookup was successful and -1 if it was not.
 */
int	arpRevLookupTable(
#ifdef __STDC__
			  XObj, IPhost *, MAC48bithost *
#endif
			  );

/*
 * Initialize the arp table.
 */
ArpTbl	arpTableInit(
#ifdef __STDC__
		     void
#endif
		     );

/*
 * Save the IPhost <-> ETHorFDDIhost binding, releasing any previous bindings
 * that either of these addresses might have had.  Unblocks processes
 * waiting for this binding.  One of ip or eth/fddi can be null, in which case 
 * the blocked processes will be freed and told that the address could not 
 * be resolved
 */
void 	arpSaveBinding(
#ifdef __STDC__
		       ArpTbl, IPhost *ip, MAC48bithost *ptr
#endif
		       );


/* 
 * Remove all entries from the table which are not on the same subnet
 * as the given host.  Entries will be removed regardless of lock
 * status. 
 */
void
arpTblPurge(
#ifdef __STDC__
	    ArpTbl, IPhost *
#endif
	    );


/*
 * arpLock -- lock the entry with the given IP host so the entry always
 * remains in the cache.
 */
void	arpLock(
#ifdef __STDC__
		ArpTbl, IPhost *h
#endif
		);


/*
 * arpForEach -- call the function in ArpForEach for each of the
 * entries in the arp table
 */
void
arpForEach( 
#ifdef __STDC__
    ArpTbl, ArpForEach *
#endif
	   );
