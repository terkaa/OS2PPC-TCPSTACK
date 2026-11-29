/* 
 * tcp_hdr.c
 *
 * x-kernel v3.2
 *
 * Copyright (c) 1993,1991,1990  Arizona Board of Regents
 *
 *
 * $Revision: 1.12 $
 * $Date: 1996/11/04 23:01:14 $
 */

/*
 * TCP header store and load functions
 */

#include "xkernel.h"
#include <stdio.h>
#include "XKLOG.H"
#include "TCPINT.H"

#define CKSUM_TRACE 8

#ifdef __STDC__

static void	dispPseudoHdr( IPpseudoHdr * );
static void	dispHdr( struct tcphdr * );
static bool	dumpBytes( char *, long, void * );


#endif /* __STDC__ */


static void
dispPseudoHdr(h)
    IPpseudoHdr *h;
{
  xPrintf("   IP pseudo header: src: %s  dst: %s  \n   z:  %d  p: %d len: %d\n",
	 ipHostStr(&h->src), ipHostStr(&h->dst), h->zero, h->prot,
	 ntohs(h->len));
}


static void
dispHdr(h)
    struct tcphdr *h;
{
    xPrintf("sp: %d dp: %d ", h->th_sport, h->th_dport);
    xPrintf("seq: %x ack: %x ", h->th_seq, h->th_ack);
    xPrintf("off: %d w: %d ", h->th_off, h->th_win);
    xPrintf("urp: %d fg: %s\n", h->th_urp, tcpFlagStr(h->th_flags));
}


static bool
dumpBytes(buf, len, foo)
    char *buf;
    long int len;
    VOID *foo;
{
    int i;

    for (i=0; i < len; i++) {
	xPrintf("%x ",*(u_char *)buf++);
	if (i+1 % 50 == 0) {
	    xPrintf("\n");
	}
    }
    xPrintf("\n");
    return TRUE;
}



/*
 * tcpHdrStore -- 'arg' should point to an appropriate hdrStore_t 
 * note: '*hdr' and the length field of the pseudoheader in '*arg'
 * will be modified.
 */
void
tcpHdrStore(hdr, dst, len, arg)
    VOID *hdr;
    char *dst;
    long int len;
    VOID *arg;
{
    u_short 	sum;
    IPpseudoHdr	*pHdr;

    xAssert(len == sizeof(struct tcphdr));
    xIfTrace(tcpp, 6) {
	xPrintf("Outgoing header\n");
	dispHdr((struct tcphdr *)hdr);
    }
    ((struct tcphdr *)hdr)->th_sport = htons(((struct tcphdr *)hdr)->th_sport);
    ((struct tcphdr *)hdr)->th_dport = htons(((struct tcphdr *)hdr)->th_dport);
    xTrace1(tcpp, 4, "Storing hdr with seq # %d",
	    ((struct tcphdr *)hdr)->th_seq);
    ((struct tcphdr *)hdr)->th_seq   = htonl(((struct tcphdr *)hdr)->th_seq);
    ((struct tcphdr *)hdr)->th_ack   = htonl(((struct tcphdr *)hdr)->th_ack);
    ((struct tcphdr *)hdr)->th_win   = htons(((struct tcphdr *)hdr)->th_win);
    ((struct tcphdr *)hdr)->th_urp   = htons(((struct tcphdr *)hdr)->th_urp);
    ((struct tcphdr *)hdr)->th_sum   = 0;
    bcopy(hdr, dst, len);
    /*
     * Checksum
     */
#define msg (((hdrStore_t *)arg)->m)
    pHdr = ((hdrStore_t *)arg)->h;
    pHdr->len = htons(msgLen(msg));
    xIfTrace(tcpp, CKSUM_TRACE) {
	xPrintf("Sent: ");
	dispPseudoHdr(pHdr);
    }
    sum = inCkSum(msg, (u_short *)pHdr, sizeof(IPpseudoHdr));

    xTrace1(tcpp, CKSUM_TRACE, "Cksum(x): %x", sum);

    bcopy((char *)&sum, (char *)&((struct tcphdr *)dst)->th_sum,
	  sizeof(u_short));
    {
        static unsigned long ackheaders=0;
        const unsigned char *b=(const unsigned char *)dst;
        if ((b[13] & 0x02U) || ((b[13]==0x10U) && ackheaders<32UL)) {
            if (!(b[13] & 0x02U))ackheaders++;
            printf("TDBG H20 wire sp=%02x%02x dp=%02x%02x off=%02x flags=%02x "
                   "seq=%02x%02x%02x%02x ack=%02x%02x%02x%02x sum=%02x%02x\n",
                   (unsigned)b[0],(unsigned)b[1],(unsigned)b[2],(unsigned)b[3],
                   (unsigned)b[12],(unsigned)b[13],
                   (unsigned)b[4],(unsigned)b[5],(unsigned)b[6],(unsigned)b[7],
                   (unsigned)b[8],(unsigned)b[9],(unsigned)b[10],(unsigned)b[11],
                   (unsigned)b[16],(unsigned)b[17]);fflush(stdout);
        }
    }

    xIfTrace(tcpp, CKSUM_TRACE) {
	msgForEach(msg, dumpBytes, 0);
    }
    xAssert(inCkSum(msg, (u_short *)pHdr, sizeof(IPpseudoHdr)) == 0);
#undef msg
}


/*
 * tcpHdrLoad -- 'arg' should be a pointer to the message structure
 * The IP pseudoHdr should be attached as an attribute of the message.
 */
long
tcpHdrLoad(hdr, src, len, arg)
    VOID *hdr;
    char *src;
    long int len;
    VOID *arg;
{
    u_short	*pHdr;

    xAssert(len == sizeof(struct tcphdr));
    pHdr = (u_short *)msgGetAttr((Msg *)arg, 0);
    xAssert(pHdr);
    bcopy(src, hdr, len);
    xIfTrace(tcpp, CKSUM_TRACE) {
	xPrintf("Received: ");
	dispPseudoHdr((IPpseudoHdr *)pHdr);
    }
    xTrace1(tcpp, CKSUM_TRACE, "Incoming cksum: %x",
	    ((struct tcphdr *)hdr)->th_sum);

    ((struct tcphdr *)hdr)->th_sum = inCkSum((Msg *)arg, pHdr,
					      sizeof(IPpseudoHdr));

    xIfTrace(tcpp, CKSUM_TRACE) {
	msgForEach((Msg *)arg, dumpBytes, 0);
    }
#if 0
    {
	int i;
	u_char *c = src;

	for (i=0; i < len; i++) {
	    xPrintf("%x ", *c++);
	}
	xPrintf("\n");
    }
#endif
    ((struct tcphdr *)hdr)->th_sport = ntohs(((struct tcphdr *)hdr)->th_sport);
    ((struct tcphdr *)hdr)->th_dport = ntohs(((struct tcphdr *)hdr)->th_dport);
    ((struct tcphdr *)hdr)->th_seq   = ntohl(((struct tcphdr *)hdr)->th_seq);
    xTrace1(tcpp, 4, "Loading hdr with seq # %d",
	    ((struct tcphdr *)hdr)->th_seq);
    ((struct tcphdr *)hdr)->th_ack   = ntohl(((struct tcphdr *)hdr)->th_ack);
    ((struct tcphdr *)hdr)->th_win   = ntohs(((struct tcphdr *)hdr)->th_win);
    ((struct tcphdr *)hdr)->th_urp   = ntohs(((struct tcphdr *)hdr)->th_urp);
#if 0
    {
	int i;
	u_char *c = hdr;

	for (i=0; i < len; i++) {
	    xPrintf("%x ", *c++);
	}
	xPrintf("\n");
    }
#endif
    return sizeof(struct tcphdr);
}


/*
 * tcpOptionsStore -- pads the options with zero bytes to a 4-byte boundary
 * 'arg' should point to an integer which will contain the actual number of
 * bytes in 'hdr'
 */
void
tcpOptionsStore(hdr, dst, len, arg)
    VOID *hdr;
    char *dst;
    long int len;
    VOID *arg;
{
    int hdrLen;	
    
    hdrLen = *(int *)arg;
    bcopy(hdr, dst, hdrLen);
    if (hdrLen % 4) {
	dst += hdrLen;
	do {
	    *dst++ = 0;
	    hdrLen++;
	} while (hdrLen % 4);
    }
}


long
tcpOptionsLoad(hdr, src, len, arg)
    VOID *hdr;
    char *src;
    long int len;
    VOID *arg;
{
    bcopy(src, hdr, len);
    return len;
}
