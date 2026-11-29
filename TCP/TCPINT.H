/*
 * $RCSfile: TCPINT.H,v $
 *
 * Derived from:
 *
 * Copyright (c) 1982, 1986 Regents of the University of California.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms are permitted
 * provided that this notice is preserved and that due credit is given
 * to the University of California at Berkeley. The name of the University
 * may not be used to endorse or promote products derived from this
 * software without specific prior written permission. This software
 * is provided ``as is'' without express or implied warranty.
 *
 *	@(#)tcp.h	7.3 (Berkeley) 12/7/87
 *
 * Modified for x-kernel v3.2
 * Modifications Copyright (c) 1993,1991,1990  Arizona Board of Regents
 *
 * $Log: TCPINT.H,v $
 * Revision 1.41  1996/02/15 22:00:31  mjk
 * If TCP_NODELAY or TCP_MAXSEG are already defined do not redefine them.
 *
 * Revision 1.40  1995/11/04  00:01:54  ho
 * Added code for dealing with multiple saids on the security participant.
 *
 * Revision 1.39  1995/06/07  21:43:31  spatsch
 * added ipsec support.
 *
 * Revision 1.38  1994/11/22  23:59:17  dorgival
 * Header structure was changed; endianess details now dealt with by usit.
 *
 * Revision 1.38  1994/11/18  22:03:04  dorgival
 * Header structure was changed; endianess details now dealt with by usit.
 *
 * Revision 1.37  1994/04/22  02:15:35  davidm
 * struct in_addr and tcp_seq are now of type xk_u_int32
 * instead of u_long.
 *
 * Revision 1.36  1993/12/16  01:41:38  menze
 * fixed '#else' comment
 *
 */

/**************************************************************************

TCPINT.H

**************************************************************************/
#include "xkernel.h"
#include "sb.h"
#include "ip.h"
#include "tcp.h"
#include "tcp_port.h"

#ifndef ENDIAN
/*
 * Definitions for byte order,
 * according to byte significance from low address to high.
 */
#define	LITTLE	1234		/* least-significant byte first (vax) */
#define	BIG	4321		/* most-significant byte first */
#define	PDP	3412		/* LSB first in word, MSW first in long (pdp) */
#if defined(vax) || defined(pmax)
#define	ENDIAN	LITTLE
#else
#define	ENDIAN	BIG		/* byte order on mc68000, tahoe, most others */
#endif
#endif /* ENDIAN */

typedef u_long 		n_time;
#undef KPROF
#define PR_SLOWHZ	2
#define PR_FASTHZ	5
/* #define KERNEL */
#define BSD 43
#define TCP_COMPAT_42
#ifndef MIN
#define MIN(A,B) ((A) <= (B) ? (A) : (B))
#endif
#ifndef MAX
#define MAX(A,B) ((A) >= (B) ? (A) : (B))
#endif

typedef struct {
    Semaphore	s;
    int		waitCount;
} TcpSem;

struct tcpstate {
    u_int	flags;		/* see below */
    struct inpcb *inpcb;
    struct tcpcb *tcpcb;
    TcpSem	waiting;
    TcpSem	lock;
    XObj	hlpType;	/* for passively opened sessions */
    struct sb	*snd;
    int		rcv_space;	/* amount of space in the receiver's buffer */
    int		rcv_hiwat;	/* size of receiver's buffer */
    int		closed;
};

#define TCPST_NBIO		0x0001	/* non-blocking i/o operations */
#define TCPST_OOBINLINE		0x0002	/* inline urgent data */
#define TCPST_PUSH_ALWAYS	0x0004	/* assume TCP-push after every xPush */
#define TCPST_RCV_ACK_ALWAYS	0x0008	/* assume infinite receive buffer */

#define sotoinpcb(S) (((struct tcpstate *)((S)->state))->inpcb)
#define sototcpst(S) ((struct tcpstate *)(S)->state)
#define tcpcbtoso(tp) (tp->t_inpcb->inp_session)
extern int tracetcpp;

/*
 * The arguments to usrreq are:
 *	(*protosw[].pr_usrreq)(up, req, m, nam, opt);
 * where up is a (struct socket *), req is one of these requests,
 * m is a optional mbuf chain containing a message,
 * nam is an optional mbuf chain containing an address,
 * and opt is a pointer to a socketopt structure or nil.
 * The protocol is responsible for disposal of the mbuf chain m,
 * the caller is responsible for any space held by nam and opt.
 * A non-zero return from usrreq gives an
 * UNIX error number which should be passed to higher level software.
 */
#define	PRU_ATTACH		0	/* attach protocol to up */
#define	PRU_DETACH		1	/* detach protocol from up */
#define	PRU_BIND		2	/* bind socket to address */
#define	PRU_LISTEN		3	/* listen for connection */
#define	PRU_CONNECT		4	/* establish connection to peer */
#define	PRU_ACCEPT		5	/* accept connection from peer */
#define	PRU_DISCONNECT		6	/* disconnect from peer */
#define	PRU_SHUTDOWN		7	/* won't send any more data */
#define	PRU_RCVD		8	/* have taken data; more room now */
#define	PRU_SEND		9	/* send this data */
#define	PRU_ABORT		10	/* abort (fast DISCONNECT, DETATCH) */
#define	PRU_CONTROL		11	/* control operations on protocol */
#define	PRU_SENSE		12	/* return status into m */
#define	PRU_RCVOOB		13	/* retrieve out of band data */
#define	PRU_SENDOOB		14	/* send out of band data */
#define	PRU_SOCKADDR		15	/* fetch socket's address */
#define	PRU_PEERADDR		16	/* fetch peer's address */
#define	PRU_CONNECT2		17	/* connect two sockets */
/* begin for protocols internal use */
#define	PRU_FASTTIMO		18	/* 200ms timeout */
#define	PRU_SLOWTIMO		19	/* 500ms timeout */
#define	PRU_PROTORCV		20	/* receive from below */
#define	PRU_PROTOSEND		21	/* send to below */

#if	!defined(KERNEL) || MACH_VMTP
#define PRU_INVOKE		22	/* Invoke a message transaction */
#define PRU_RECVREQ		23	/* Receive a request */
#define PRU_REPLY		24	/* Send a reply */
#define PRU_FORWARD		25	/* Forward a request */
#define PRU_PROBE		26	/* Probe an entity */
#define PRU_GETREPLY		27 	/* Get next reply (multicast) */
#define	PRU_NREQ		27
#else	/* !defined(KERNEL) || MACH_VMTP */
#define PRU_NREQ		21	
#endif /* !defined(KERNEL) || MACH_VMTP */


extern char *prurequests[];

#ifdef XK_OS2PPC
typedef unsigned int xk_u_int32;
#endif

/*
 * Subset of the inpcb defined in /usr/include/netinet/in_pcb.h
 */
#if defined(XKMACHKERNEL) || defined(XK_OS2PPC)
struct in_addr
	{
		xk_u_int32 s_addr;
	} ;
#endif /* XKMACHKERNEL or XK_OS2PPC */

struct inpcb {
	struct	inpcb *inp_next,*inp_prev;
	struct	inpcb *inp_head;
	caddr_t	inp_ppcb;		/* pointer to per-protocol pcb */
	struct in_addr inp_laddr, inp_raddr;
	u_short	inp_lport, inp_rport;
	XObj	inp_session;
};

#define RCV 0
#define SND 1

#if defined(XK_OS2PPC)
#include <errno.h>
#elif !defined(XKMACHKERNEL)
#include <sys/errno.h>
#else
#define	EINVAL		22		/* Invalid argument */
#define	EWOULDBLOCK	35		/* Operation would block */
#define	EOPNOTSUPP	45		/* Operation not supported on socket */
#define ECONNRESET	54
#define ENOBUFS		55
#define	EISCONN		56		/* Socket is already connected */
#define ETIMEDOUT	60
#define ECONNREFUSED	61
#endif /* XKMACHKERNEL */

typedef	xk_u_int32	tcp_seq;
/*
 * TCP header.
 * Per RFC 793, September, 1981.
 */
struct tcphdr {
	u_short	th_sport;		/* source port */
	u_short	th_dport;		/* destination port */
	u_int	th_seq;			/* sequence number */
	u_int	th_ack;			/* acknowledgement number */
#if ENDIAN == LITTLE
	u_int	th_x2:4,		/* (unused) */
		th_off:4;		/* data offset */
#else
	u_int	th_off:4,		/* data offset */
		th_x2:4;		/* (unused) */
#endif
	u_char	th_flags;
#define	TH_FIN	0x01
#define	TH_SYN	0x02
#define	TH_RST	0x04
#define	TH_PUSH	0x08
#define	TH_ACK	0x10
#define	TH_URG	0x20
	u_short	th_win;			/* window */
	u_short	th_sum;			/* checksum */
	u_short	th_urp;			/* urgent pointer */
};

#define	TCPOPT_EOL	0
#define	TCPOPT_NOP	1
#define	TCPOPT_MAXSEG	2

/*
 * Default maximum segment size for TCP.
 * With an IP MSS of 576, this is 536,
 * but 512 is probably more convenient.
 */
#ifdef	lint
#define	TCP_MSS	536
#else
#ifndef IP_MSS
#define	IP_MSS	576
#endif
#define	TCP_MSS	MIN(512, IP_MSS - sizeof (struct tcpiphdr))
#endif

/*
 * User-settable options (used with setsockopt).
 */
				/* Linux provides these (same values) 	*/
#ifndef TCP_NODELAY
#define	TCP_NODELAY	0x01	/* don't delay send to coalesce packets */
#endif
#ifndef TCP_MAXSEG
#define	TCP_MAXSEG	0x02	/* set maximum segment size */
#endif


/*
 * X-Kernel defines
 */

/*====================  #8 10 lines added 070390 cliff ===================*/

#define TCP_IPSEC		/* Compiles with code necessary for IPSEC */
#define IPSEC		        /* Compiles with code necessary for RFC1825 */

typedef struct pstate  {
    IPhost	myHost;
    Map     	activeMap;
    Map      	passiveMap;
    VOID	*portstate;
    struct tcpstat	*tcpstat;	/* tcp statistics */
    struct inpcb	*tcb;		/* head of queue of active tcpcb's */
#ifdef TCP_IPSEC
    int 	useIpsec;
#endif	
}  PSTATE;


typedef TCPport  PassiveId;

typedef struct {
      unsigned short localport;
      unsigned short remoteport;
      IPhost         remoteaddr;
} ActiveId;

typedef struct {
	IPpseudoHdr	*h;
	Msg		*m;
} hdrStore_t;

#define FROM_ENABLE	-1
#define TCPRCVWIN	(TCP_BUFFER_SPACE)

extern char *tcpstates[];

#if defined(__STDC__) || defined(__GNUC__)

/*
 * in_hacks.c
 */
int	in_pcballoc( XObj );
void	in_pcbdisconnect( struct inpcb * );
void 	in_pcbdetach( struct inpcb * );
bool	in_broadcast( struct in_addr );
u_short	in_cksum( Msg *, u_short *, int len );

/*
 * tcp_subr.c
 */
struct tcpiphdr *	tcp_template( struct tcpcb * );
struct tcpcb *	tcp_newtcpcb( struct inpcb * );
struct tcpcb *	tcp_drop( struct tcpcb *, int errnum );
struct tcpcb * 	tcp_destroy( struct tcpcb * );
void	tcp_notify( struct inpcb * );
void	tcp_quench( struct inpcb * );
void	tcp_respond( struct tcpcb *, struct tcphdr *, IPpseudoHdr *,
			     tcp_seq ack, tcp_seq seq, int flags,
		             XObj tcpProtl );
 
/*
 * tcp_hdr.c
 */
void 	tcpHdrStore(void *, char *, long, void *);
void 	tcpOptionsStore(void *, char *, long, void *);
long	tcpOptionsLoad(void *, char *, long, void *);
long 	tcpHdrLoad(void *, char *, long, void *);

/*
 * TCPTIMER.C
 */
void	tcp_fasttimo( Event, void * );
void	tcp_slowtimo( Event, void * );
void	tcp_canceltimers( struct tcpcb * );
struct tcpcb *	tcp_timers( struct tcpcb *, int );

/*
 * tcp_x.c
 */
void	delete_tcpstate( struct tcpstate * );
struct tcpstate	*	new_tcpstate( void );
void	sorwakeup( XObj );
void	sowwakeup( XObj );
void	soabort( XObj );
void	socantsendmore( XObj );
void	socantrcvmore( XObj );
void	sohasoutofband( XObj, u_int );
void	soisdisconnected( XObj );
void	soisdisconnecting( XObj );
void	soisconnected( XObj );
void	soisconnecting( XObj );
int	soreserve( XObj, int, int );
#ifdef TCP_IPSEC
XObj	sonewconn( XObj, XObj, XObj, XObj, IPhost *, IPhost *, int, int );
#else
XObj	sonewconn( XObj, XObj, XObj, IPhost *, IPhost *, int, int );
#endif
void	tcpSemWait( TcpSem * );
void	tcpSemSignal( TcpSem * );
void	tcpSemInit( TcpSem *, int );
void	tcpVAll( TcpSem * );

/* 
 * TCPOUTPT.C
 */
int	tcp_output( struct tcpcb * );
void	tcp_setpersist( struct tcpcb * );

/* 
 * TCPUSREQ.C
 */
int	tcp_attach( XObj );
int	tcp_usrreq( XObj, int, Msg *, Msg * );
struct tcpcb *tcp_disconnect(struct tcpcb * );
struct tcpcb *tcp_usrclosed( struct tcpcb * );

/* 
 * TCPINPUT.C
 */
void	print_reass( struct tcpcb *, char * );
xkern_return_t	tcp_input( XObj, XObj, Msg * );
int	tcp_mss( struct tcpcb * );
xkern_return_t	tcpPop( XObj, XObj, Msg *, VOID * );
int	tcp_reass( struct tcpcb *, struct tcphdr *, XObj, Msg *, Msg * );

/* 
 * TCPDEBUG.C
 */
void	tcp_trace(int, int, struct tcpcb *, struct tcpiphdr *, int );
char *	tcpFlagStr( int );

#else

/*
 * in_hacks.c
 */
int	in_pcballoc();
void	in_pcbdisconnect();
void 	in_pcbdetach();
bool	in_broadcast();
u_short	in_cksum();

/*
 * tcp_subr.c
 */
struct tcpiphdr *	tcp_template();
struct tcpcb *	tcp_newtcpcb();
struct tcpcb *	tcp_drop();
struct tcpcb * 	tcp_destroy();
void	tcp_notify();
void	tcp_quench();
void	tcp_respond();
 
/*
 * tcp_hdr.c
 */
void 	tcpHdrStore();
void 	tcpOptionsStore();
long	tcpOptionsLoad();
long 	tcpHdrLoad();

/*
 * TCPTIMER.C
 */
void	tcp_fasttimo();
void	tcp_slowtimo();
void	tcp_canceltimers();
struct tcpcb *	tcp_timers();

/*
 * tcp_x.c
 */
void	delete_tcpstate();
struct tcpstate	*	new_tcpstate();
void	sorwakeup();
void	sowwakeup();
void	soabort();
void	socantsendmore();
void	socantrcvmore();
void	sohasoutofband();
void	soisdisconnected();
void	soisdisconnecting();
void	soisconnected();
void	soisconnecting();
int	soreserve();
XObj	sonewconn();
void	tcpSemWait();
void	tcpSemSignal();
void	tcpSemInit();
void	tcpVAll();

/* 
 * TCPOUTPT.C
 */
int	tcp_output();
void	tcp_setpersist();

/* 
 * TCPUSREQ.C
 */
int	tcp_attach();
int	tcp_usrreq();
struct tcpcb *tcp_disconnect();
struct tcpcb *tcp_usrclosed();

/* 
 * TCPINPUT.C
 */
void	print_reass();
xkern_return_t	tcp_input();
int	tcp_mss();
xkern_return_t	tcpPop();
int	tcp_reass();

/* 
 * TCPDEBUG.C
 */
void	tcp_trace();
char *	tcpFlagStr();

#endif /* __STDC__ */

#include "insque.h"
