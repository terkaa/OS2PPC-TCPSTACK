/*
 * $RCSfile: ICMPRESP.C,v $
 *
 * x-kernel v3.2
 *
 * Copyright (c) 1993,1991,1990  Arizona Board of Regents
 *
 *
 * $Log: ICMPRESP.C,v $
 * Revision 1.18  1995/11/14 16:26:32  spatsch
 * Fixed byte order bug for ping.
 *
 * Revision 1.17  1993/12/13  22:48:49  menze
 * Modifications from UMass:
 *
 *   [ 93/11/12          yates ]
 *   Changed casting of Map manager calls so that the header file does it all.
 *
 */

/*
 * coordination of ICMP requests and replies
 */

#include "xkernel.h"
#include "icmp.h"
#include "ICMPINT.H"

#ifdef __STDC__

static void 	echoReqTimeout( Event, void * );
static void	signalWaiter( Sstate *st, int res );

#else

static void 	echoReqTimeout();
static void	signalWaiter();

#endif

int
icmpSendEchoReq(s, msgLength)
    XObj s;
    int msgLength;
{
  Msg msg;
  char *b;
  ICMPEcho echoHdr;
  ICMPHeader stdHdr;
  Pstate *pstate = (Pstate *)s->myprotl->state;
  Sstate *sstate = (Sstate *)s->state;
  mapId key;

  xTrace0(icmpp, 3, "ICMP echo request initiated ");
  
  msgConstructAllocate(&msg, msgLength, &b);
  echoHdr.icmp_id = sstate->sessId;
  echoHdr.icmp_seqnum = sstate->seqNum;
  key.id = echoHdr.icmp_id;
  key.seq = echoHdr.icmp_seqnum;
  msgPush(&msg, icmpEchoStore, &echoHdr, sizeof(ICMPEcho), NULL);
  stdHdr.icmp_type = ICMP_ECHO_REQ;
  stdHdr.icmp_code = 0;
  msgPush(&msg, icmpHdrStore, &stdHdr, sizeof(ICMPHeader), &msg);
  xTrace3(icmpp, 4, "id = %d, seq = %d, data len = %d",
	  key.id, key.seq, msgLen(&msg));
  sstate->waitBind = mapBind(pstate->waitMap, &key, s);
  xPush(xGetDown(s, 0), &msg);
  /* Echo replies belong to this ICMP control request, not an upper demux. */
  sstate->writer = 0;
  sstate->timeoutEvent = evSchedule(echoReqTimeout, s, REQ_TIMEOUT * 1000);
  msgDestroy(&msg);
  semWait(&sstate->replySem);
  return sstate->result;
}


void
icmpPopEchoRep(self, msg)
    XObj self;
    Msg *msg;
{
  Pstate *pstate;
  Sstate *sstate;
  ICMPEcho echoHdr;
  Sessn s;
  mapId key;
  
  xAssert(xIsProtocol(self));
  xTrace0(icmpp, 3, "ICMP echo reply received");
  msgPop(msg, icmpEchoLoad, &echoHdr, sizeof(ICMPEcho), NULL);
  pstate = (Pstate *)self->state;
  key.id = echoHdr.icmp_id;
  key.seq = echoHdr.icmp_seqnum;
  xTrace3(icmpp, 4, "id = %d, seq = %d, data len = %d",
	  key.id, key.seq, msgLen(msg));
  if ( mapResolve(pstate->waitMap, &key, &s) == XK_FAILURE ) {
    xTrace1(icmpp, 3, "ICMP echo reply received for nonexistent session %x",
	    echoHdr.icmp_id);
    return;
  }
  sstate = (Sstate *)s->state;
  if (evCancel(sstate->timeoutEvent) == 1) {
    /*
     * Timeout event will not run
     */
    mapRemoveBinding(pstate->waitMap, sstate->waitBind);
    signalWaiter(sstate, 0);
  }
}


static void
echoReqTimeout(ev, arg)
    Event	ev;
    VOID 	*arg;
{
  XObj	s = (XObj)arg;    
  Sstate *sstate;
  Pstate *pstate;

  xTrace1(icmpp, 3, "ICMP Request timeout for session %x", s);
  xAssert(xIsSession(s));
  sstate = (Sstate *)s->state;
  pstate = (Pstate *)s->myprotl->state;
  mapRemoveBinding(pstate->waitMap, sstate->waitBind);
  signalWaiter(sstate, -1);
}


static void
signalWaiter(st, res)
    Sstate *st;
    int res;
{
  st->result = res;
  st->seqNum++;
  semSignal(&st->replySem);
}
