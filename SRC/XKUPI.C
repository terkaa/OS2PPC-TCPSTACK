/* 
 * $RCSfile: upi.c,v $
 *
 * x-kernel v3.2
 *
 * Copyright (c) 1993,1991,1990  Arizona Board of Regents
 *
 *
 * $Log: upi.c,v $
 * Revision 1.65  1994/08/10 05:35:32  davidm
 * (xGetDown): now an inlinable function defined in upi_inline.h.
 *
 * Revision 1.64  1994/03/13  03:32:58  davidm
 * Pointers are now printed as "%lx" and cast to (u_long).
 *
 * Revision 1.63  1994/02/05  00:08:03  menze
 *   [ 1994/01/30          menze ]
 *   assert.h renamed to XKASSERT.H
 *   No longer includes varargs.h directly
 *
 * Revision 1.62  1994/01/25  03:19:29  davidm
 * Removed #include "process.h" (it's included via platform.h already).
 *
 * Revision 1.61  1993/12/13  20:24:19  menze
 * Modifications from UMass:
 *
 *   [ 93/12/13          menze ]
 *   Previous trace deadlock modifications weren't getting reply lengths
 *   right.
 *
 *   [ 93/06/21          nahum ]
 *   Fixed trace deadlock by removing msgLen() calls from within xTrace macros.
 *
 *   [ 93/06/09          nahum ]
 *   Fixed some IRIX build bugs.
 *
 */


#include "UPI.H"
#include "XK_DEBUG.H"
#include "XKASSERT.H"
#include "PROTTBL.H"
#include "PLATFORM.H"
#include "EVENT.H"

#define UPI_PROTL_MAP_SZ	 64
#define UPI_SAFEOBJ_MAP_SZ	512

XObj	xNullProtl;
static	Map	protlMap;
static	Map	safeObjMap;


#ifdef XK_DEBUG
static char *controlops[] = {
  "getmyhost",
  "getmyhostcount",
  "getpeerhost",
  "getpeerhostcount",
  "getbcasthost",
  "getmaxpacket",
  "getoptpacket",
  "getmyproto",
  "getpeerproto",
  "resolve",
  "rresolve",
  "freeresources",
  "getparticipants",
  "setnonblockingio"
};

#  define CONTROLMSG(n) ((n) < sizeof controlops / sizeof(char *) ? \
	controlops[n] : "non-standard")
#else
#  define CONTROLMSG(n) ""
#endif /* XK_DEBUG */

#ifdef __STDC__

static xkern_return_t	defaultDuplicate( XObj );
static XObj		defaultOpen( XObj, XObj, XObj, Part * );
static int		findProtl( void *, void *, void * );
static int		noop( void );
static xkern_return_t	returnFailure( void );
static int		shutdownProtls( void *, void *, void * );
static XObj 		xCreateXObj(int downc, XObj *downv);
static xkern_return_t 	xDestroyXObj(XObj s);

#else

static XObj xCreateXObj();
static xkern_return_t xDestroyXObj();
static XObj	defaultOpen();

#endif /* __STDC__ */

/* 
 * If inline functions are not being used, the upi_inline functions
 * will be instantiated here.
 */

#define UPI_INLINE_INSTANTIATE
#include "UPIINLIN.H"



/*************************************************
 * Uniform Protocol Interface Operations
 *************************************************/


XObj
xOpen(hlpRcv, hlpType, llp, participants)
    XObj hlpRcv, hlpType, llp;
    Part *participants;
{
    XObj s;
    
    xAssert(xIsProtocol(llp));
    xAssert(xIsProtocol(hlpType));
    xAssert(xIsProtocol(hlpRcv));
    xTrace3(protocol, TR_MAJOR_EVENTS, "Calling open[%s] by (%s,%s)",
	    llp->fullName, hlpRcv->fullName, hlpType->fullName);
    s = (XObj)(*(llp->open))(llp, hlpRcv, hlpType, participants);
    if (xIsXObj(s)) {
	s->rcnt++;
    }
    xTrace5(protocol, TR_MAJOR_EVENTS,
	    "Open[%s] by (%s,%s) returns %lx (rcnt == %d)",
	    llp->fullName, hlpRcv->fullName, hlpType->fullName, (u_long) s,
	    xIsXObj(s) ? s->rcnt : 0);
    return s;
}


xkern_return_t
xOpenEnable( hlpRcv, hlpType, llp, p )
    XObj hlpRcv, hlpType, llp;
    Part *p;
{
    xAssert(xIsProtocol(llp));
    xAssert(xIsXObj(hlpType));
    xAssert(xIsXObj(hlpRcv));
    xTrace3(protocol, TR_MAJOR_EVENTS, "Calling openenable[%s] by (%s,%s)",
	    llp->fullName, hlpRcv->fullName, hlpType->fullName);
    return (*(llp->openenable))(llp, hlpRcv, hlpType, p);
}


xkern_return_t
xOpenDone(hlp, s, llp)
    XObj	hlp, s, llp;
{
    register XOpenDoneFunc od;

    xAssert(xIsXObj(s));
    xAssert(xIsXObj(hlp));
    xAssert(xIsXObj(llp));
    xIfTrace(protocol, TR_MAJOR_EVENTS) {
	if ( s->up != hlp ) {
	    xTrace4(protocol, TR_MAJOR_EVENTS,
		    "hlpRcv of session %lx(%s) becomes %lx(%s)",
		    (u_long) s, s->fullName, (u_long) hlp, hlp->fullName);
	  }
    }
    s->up = hlp;
    if (!(od = hlp->opendone)) return XK_SUCCESS;
    xTrace2(protocol, TR_MAJOR_EVENTS, "Calling opendone[%s] by %s",
	    hlp->fullName, llp->fullName);
    xTrace4(protocol, TR_FUNCTIONAL_TRACE, 
            "hlp == %lx, lls == %lx, llp == %lx, hlpType == %lx",
	    (u_long)hlp, (u_long)s, (u_long)llp, (u_long)s->hlpType);
    return (*od)(hlp, s, llp, s->hlpType);
}


xkern_return_t
xCloseDone(s)
    XObj s;
{
    register XCloseDoneFunc cd;

  xAssert(xIsXObj(s));
  if (!(cd = s->up->closedone)) return XK_SUCCESS;
  xTrace2(protocol, TR_MAJOR_EVENTS, "Calling closedone[%s] by %s", s->up->fullName,
	 s->myprotl->fullName);
  return (*cd)(s);
}


xkern_return_t
xOpenDisable( hlpRcv, hlpType, llp, participants )
    XObj hlpRcv, hlpType, llp;
    Part *participants;
{
    xAssert(xIsProtocol(llp));
    xAssert(xIsXObj(hlpRcv));
    xAssert(xIsXObj(hlpType));
    xTrace3(protocol, TR_MAJOR_EVENTS, "Calling opendisable[%s] by (%s,%s)",
	    llp->fullName, hlpRcv->fullName, hlpType->fullName);
    return (*(llp->opendisable))(llp, hlpRcv, hlpType, participants);
}


xkern_return_t
xOpenDisableAll( hlpRcv, llp )
    XObj hlpRcv, llp;
{
    xAssert(xIsProtocol(llp));
    xAssert(xIsXObj(hlpRcv));
    xTrace2(protocol, TR_MAJOR_EVENTS, "Calling openDisableAll[%s] by (%s)",
	    llp->fullName, hlpRcv->fullName);
    return (*(llp->opendisableall))(llp, hlpRcv);
}


xkern_return_t
xClose(s)
    XObj s;
{
  xTrace0(protocol, TR_EVENTS, "xClose: entered");
  /*
   * DEC_REF_COUNT_UNCOND comes from UPIINLIN.H
   */
  DEC_REF_COUNT_UNCOND(s, "xClose");
  xTrace0(protocol, TR_FULL_TRACE, "xClose returning");
  return XK_SUCCESS;
}


xkern_return_t
xDuplicate(s)
    XObj s;
{
  xTrace1(protocol, TR_EVENTS, "calling duplicate[%s]", s->myprotl->fullName);
  return (*s->duplicate)(s);
}


static xkern_return_t
defaultDuplicate(s)
    XObj s;
{
    s->rcnt++;
    return XK_SUCCESS;
}


static XObj
defaultOpen( hlpRcv, hlpType, llp, p )
    XObj	hlpRcv, hlpType, llp;
    Part	*p;
{
    return ERR_XOBJ;
}


static xkern_return_t
returnFailure()
{
    xTrace0(protocol, TR_SOFT_ERRORS, "default UPI operation is invoked");
    return XK_FAILURE;
}

/*
 * xDemux, xCallDemux, xPush and xCall are defined as macros in upi.h when
 * optimized
 */

#if defined(XK_DEBUG) && ! defined(XK_UPI_MACROS)

xkern_return_t
xCall(s, msg, replyMsg)
    XObj s;
    Msg *msg;
    Msg *replyMsg;
{
    xkern_return_t retVal;
    int len;
    
    xAssert(xIsXObj(s));

    xIfTrace(protocol, TR_EVENTS) { len = msgLen(msg); }
    xTrace3(protocol, TR_EVENTS, "Calling call[%s] by %s, %d bytes", 
            s->myprotl->fullName, s->up->fullName, len);
    xIfTrace(protocol, TR_FUNCTIONAL_TRACE) {
	xTrace0(protocol, TR_ALWAYS, "       Message:");
	msgShow(msg);
    }
    retVal = (*s->call)(s, msg, replyMsg);
    xIfTrace(protocol, TR_EVENTS) { len = msgLen(replyMsg); }
    xTrace3(protocol, TR_EVENTS, "call[%s] returns %d bytes in reply to %s",
	    s->myprotl->fullName, len, s->up->fullName);
    return retVal;
}


xmsg_handle_t
xPush(s, msg)
    XObj s;
    Msg *msg;
{
    int retVal, len;
    
    EV_CHECK_STACK("xPush");
    xAssert(xIsXObj(s));
    xIfTrace(protocol, TR_EVENTS) { len = msgLen(msg); }
    xTrace3(protocol, TR_EVENTS, "Calling push[%s] by %s, %d bytes", 
            s->myprotl->fullName, s->up->fullName, len);
    xIfTrace(protocol, TR_FUNCTIONAL_TRACE) {
	xTrace0(protocol, TR_ALWAYS, "       Message:");
	msgShow(msg);
    }
    retVal = (*s->push)(s, msg);
    xTrace3(protocol, TR_EVENTS, "push[%s] by %s returns %d", 
            s->myprotl->fullName, s->up->fullName, retVal);
    return retVal;
}


xkern_return_t
xDemux(s, msg)
    XObj s;
    Msg *msg;
{
  register XDemuxFunc	demux;
  int	len;

  xAssert(xIsXObj(s));
  xAssert(xIsXObj(s->up));
  xIfTrace(protocol, TR_EVENTS) { len = msgLen(msg); }
  xTrace4(protocol, TR_EVENTS, "Calling demux[%s(%lx)] by %s, %d bytes",
	  s->up->fullName, (u_long) s->up, s->myprotl->fullName, len);
  xIfTrace(protocol, TR_FUNCTIONAL_TRACE) {
      xTrace0(protocol, TR_ALWAYS, "       Message:");
      msgShow(msg);
  }
  if (!(demux = s->up->demux)) return XK_SUCCESS;
  return (*demux)(s->up, s, msg);
}


xkern_return_t
xCallDemux(s, msg, replyMsg)
    XObj s;
    Msg *msg;
    Msg *replyMsg;
{
  register XCallDemuxFunc	calldemux;
  xkern_return_t	retVal;
  int len;

  xAssert(xIsXObj(s));
  xIfTrace(protocol, TR_EVENTS) { len = msgLen(msg); }
  xTrace3(protocol, TR_EVENTS, "Calling calldemux[%s] by %s, %d bytes", 
         s->up->fullName, s->myprotl->fullName, len);
  xIfTrace(protocol, TR_FUNCTIONAL_TRACE) {
    xTrace0(protocol, TR_ALWAYS, "       Message:");
    msgShow(msg);
  }
  if (!(calldemux = s->up->calldemux)) return XK_SUCCESS;
  retVal = (*calldemux)(s->up, s, msg, replyMsg);
  xIfTrace(protocol, TR_EVENTS) { len = msgLen(replyMsg); }
  xTrace2(protocol, TR_EVENTS, "calldemux[%s] returns %d bytes",
	  s->up->fullName, len);
  return retVal;
}


#endif /* defined(XK_DEBUG) && ! defined(XK_UPI_MACROS) */


int
xControl(s, opcode, buf, len)
    XObj s;
    int opcode;
    char *buf;
    int len;
{
    register XControlFunc c;

  int res;
  if (! (c = s->control)) {
    return 0;
  }
  xTrace3(protocol, TR_EVENTS, "Calling control[%s] op %s (%d)",
	 s->myprotl->fullName, CONTROLMSG(opcode), opcode);
  res = c(s, opcode, buf, len);
  xTrace4(protocol, TR_EVENTS, "Control[%s] op %s (%d) returns %d",
	s->myprotl->fullName, CONTROLMSG(opcode), opcode, res);
  return res;
}


xkern_return_t
xShutDown( obj )
    XObj obj;
{
    xAssert(xIsXObj(obj));
    xTrace2(protocol, TR_MAJOR_EVENTS, "Calling shutdown[%s(%lx)]",
	    obj->fullName, (u_long) obj);
    return obj->shutdown(obj);
}



/*************************************************
 * Create and Destroy XObj's Sessions and Protocols 
 *************************************************/

static int
noop()
{
    return 0;
}


XObj
xCreateSessn( f, hlpRcv, hlpType, llp, downc, downv )
    Pfvo	f;
    XObj 	hlpRcv, hlpType, llp;
    int downc;
    XObj *downv;
{
    XObj s;
    
    xTrace3(protocol, TR_MAJOR_EVENTS, "xCreateSession:[%s] by [%s,%s]",
	    llp->fullName, hlpRcv->fullName, hlpType->fullName);
    if ((s = xCreateXObj(downc, downv)) == ERR_XOBJ) {
	xTrace0(protocol, TR_ERRORS, "CreateSessn failed at CreateXObj");
	return s;
    }
    s->type = Session;
    s->rcnt = 0;
    s->name = llp->name;
    s->instName = llp->instName;
    s->fullName = llp->fullName;
    s->myprotl = llp;
    s->id = 0;			/* only relevant to protocols */
    s->up = hlpRcv;
    s->hlpType = hlpType;
    s->traceVar = llp->traceVar;
    llp->rcnt++;
/*     hlpRcv->rcnt++; */
    if (f) (*f)(s);
    xTrace1(protocol, TR_EVENTS, "xCreateSession returns %lx", (u_long) s);
    return s;
}


XObj
xCreateProtl(f, name, instName, tracePtr, downc, downv)
    Pfvo f;
    char *name, *instName;
    int	*tracePtr;
    int downc;
    XObj *downv;
{
  XObj s;
  int  id;

  xTrace1(protocol, TR_MAJOR_EVENTS, "xCreateProtocol:[%s]", name);
  if ( (id = protTblGetId(name)) == -1 ) {
    xTrace1(protocol, TR_ERRORS, "CreateProtl could not find protocol id for %s", name);
      return ERR_XOBJ;
  }
  if ((s = xCreateXObj(downc, downv)) == ERR_XOBJ) {
    xTrace0(protocol, TR_ERRORS, "CreateProtl failed at CreateXObj");
    return ERR_XOBJ;
  }
  s->close = (XCloseFunc)noop;
  s->type = Protocol;
  s->rcnt = 1;
  s->traceVar = tracePtr;
  s->name = xMalloc(strlen(name) + 1);
  strcpy(s->name, name);
  s->instName = xMalloc(strlen(instName) + 1);
  strcpy(s->instName, instName);
  s->fullName = xMalloc(strlen(name) + strlen(instName) + 2);
  sprintf(s->fullName, "%s%c%s", name, (*instName ? '/' : '\0'), instName);
  s->myprotl = s;
  s->id = id;
  s->up = ERR_XOBJ;		/* only relevant to sessions */
  {
      Bind	b;

      b = mapBind(protlMap, &s, s);
      xAssert( b != ERR_BIND );
  }
  if (f) (*f)(s);
  return s;
}
		     

static XObj
xCreateXObj(downc, downv)
    int downc;
    XObj *downv;
{
  XObj s;
  XObj *dv;
  int  i;
  Bind	b;

  s = (struct xobj *) xMalloc(sizeof(struct xobj));
  if (! s) {
    xTrace0(protocol, TR_ERRORS, "xCreateObj malloc failure(1)");
    return ERR_XOBJ;
  }
  bzero((char *)s, sizeof(struct xobj));
  s->numdown = downc;
  if (downc > STD_DOWN) {
    s->downlistsz = (((downc - STD_DOWN) / STD_DOWN) + 1) * STD_DOWN;
    s->downlist = (XObj *) xMalloc(s->downlistsz * sizeof(XObj));
    if (! s->downlist) {
      xFree((char *)s);
      xTrace0(protocol, TR_ERRORS, "xCreateObj malloc failure(2)");
      return ERR_XOBJ;
    }
  } else {
    s->downlistsz = 0;
  }
  dv = s->down;
  for (i=0; i < downc; i++, dv++) {
    if (i == STD_DOWN) {
      dv = s->downlist;
    }
    *dv = downv[i];
  }
  s->idle = FALSE;
  s->open = defaultOpen;
  s->close = (XCloseFunc)returnFailure;
  s->closedone = (XCloseDoneFunc)noop;
  s->openenable = (XOpenEnableFunc)returnFailure;
  s->opendisable = (XOpenDisableFunc)returnFailure;
  s->opendisableall = (XOpenDisableAllFunc)noop;
  s->opendone = (XOpenDoneFunc)noop;
  s->demux = (XDemuxFunc)returnFailure;
  s->calldemux = (XCallDemuxFunc)returnFailure;
  s->callpop = (XCallPopFunc)returnFailure;
  s->pop = (XPopFunc)returnFailure;
  s->push = (XPushFunc)returnFailure;
  s->call = (XCallFunc)returnFailure;
  s->control = (XControlFunc)returnFailure;
  s->shutdown = (XShutDownFunc)noop;
  s->duplicate = defaultDuplicate;
  b = mapBind(safeObjMap, &s, s);
  xAssert( b != ERR_BIND );
  return (XObj)s;
}


static xkern_return_t
xDestroyXObj(s)
    XObj s;
{
    xkern_return_t	xkr;

    xkr = mapUnbind(safeObjMap, &s);
    xAssert(xkr == XK_SUCCESS);
    if ( s->type == Protocol ) {
	xkr = mapUnbind(protlMap, &s);
	xAssert(xkr == XK_SUCCESS);
    }
    if (s->state) {
	xFree((char *)s->state);
    }
    xFree((char *)s);
    return XK_SUCCESS;
}


xkern_return_t
xDestroy(s)
    XObj s;
{
    xTrace2(protocol, TR_EVENTS, "xDestroy[%s(%lx)]", s->fullName, (u_long) s);
    if ( s->type == Session ) {
	xClose(s->myprotl);
    } 
    return xDestroyXObj(s);
}



/*************************************************
 * Utility Routines
 *************************************************/



typedef struct {
    char	*name;
    XObj	protl;
} FindProtlArg;


static int
findProtl( key, val, arg )
    VOID	*key, *val, *arg;
{
    XObj		p = (XObj)val;
    FindProtlArg	*a = (FindProtlArg *)arg; 

    /* 
     * getProtlByName -- return a protocol matching the
     * indicated protocol class (e.g., "tcp", "udp") rather than
     * looking at the instance name at all.  If there are multiple
     * instances a protocol will be returned at random.
     */
    xAssert( xIsProtocol(p) );
    if ( ! strcmp(p->name, a->name) ) {
	a->protl = p;
	return 0;
    } else {
	return MFE_CONTINUE;
    }
}


XObj
xGetProtlByName( name )
    char *name;
{
    FindProtlArg	arg;
    
    arg.name = name;
    arg.protl = ERR_XOBJ;
    mapForEach(protlMap, findProtl, &arg);
    return arg.protl;
}


xkern_return_t
xSetDown( s, i, obj )
    XObj s;
    int i;
    XObj obj;
{
    XObj *newdl;
    int  newsz, n;
    
    if (i < STD_DOWN) {
	s->down[i] = obj;
    } else {
	n = i - STD_DOWN;
	if (n >= s->downlistsz) {
	    /* 
	     * Make newsz the smallest sufficient multiple of STD_DOWN
	     */
	    newsz = ((n / STD_DOWN) + 1) * STD_DOWN;
	    newdl = (XObj *) xMalloc(newsz * sizeof(XObj));
	    if ( s->downlist ) {
		bcopy((char *)s->downlist, (char *)newdl,
		      s->downlistsz * sizeof(XObj));
		xFree((char *)s->downlist);
	    }
	    s->downlist = newdl;
	    s->downlistsz = newsz;
	}
	s->downlist[n] = obj;
    }
    if (i + 1 > s->numdown) {
	s->numdown = i + 1;
    }
    return XK_SUCCESS;
}


/*************************************************
 * Miscellaneous Routines
 *************************************************/


bool
xIsValidXObj( obj )
    XObj	obj;
{
    return (mapResolve(safeObjMap, &obj, 0) == XK_SUCCESS);
}


void
xPrintXObj(p)
    XObj p;
{
    int 	i;
    
    if ( !p ) {
	xTrace0(protocol, TR_ALWAYS, "XOBJ NULL");
	return;
    }
    xTrace2(protocol, TR_ALWAYS, "XOBJ %lx %s", (u_long) p, p->fullName);
    xTrace1(protocol, TR_ALWAYS, "type = %s",
	    p->type == Protocol ? "Protocol" : "Session");
    xTrace4(protocol, TR_ALWAYS, "myprotocol = %lx %s %s %s",
	    (u_long) p->myprotl, p->myprotl->name, p->myprotl->instName,
	    p->myprotl->fullName);
    xTrace1(protocol, TR_ALWAYS, "id = %d", p->id);
    xTrace1(protocol, TR_ALWAYS, "rcnt = %d", p->rcnt);
    xTrace1(protocol, TR_ALWAYS, "up = %lx ", (u_long) p->up);
    if ( xIsXObj(p->up) ) {
	xTrace1(protocol, TR_ALWAYS, "up->type = %s ",
		p->type == Protocol ? "Protocol" : "Session");
	xTrace1(protocol, TR_ALWAYS, "up->fullName = %s\n", p->up->fullName);
    }
    xTrace1(protocol, TR_ALWAYS, "numdown = %d ", p->numdown);
    for ( i=0; i < p->numdown; i++ ) {
	xTrace2(protocol, TR_ALWAYS, "down[%d] = %lx",
		i, (u_long) xGetDown(p, i));
    }
}



void
upiInit()
{
    xTrace0(init, TR_EVENTS, "upi init");
    protlMap = mapCreate(UPI_PROTL_MAP_SZ, sizeof(XObj));
    safeObjMap = mapCreate(UPI_SAFEOBJ_MAP_SZ, sizeof(XObj));
    xNullProtl = xCreateProtl((Pfvo)noop, "null", "",
#ifdef XK_DEBUG
			      &traceprotocol,
#else
			      0,
#endif
			      0, 0);
}


#if 0

static int
closeProtls( key, val, arg )
    VOID	*key, *val, *arg;
{
    if ( xIsProtocol((XObj)val) ) {
	xClose((XObj)val);
    }
    return TRUE;
}

#endif


static int
shutdownProtls( key, val, arg )
    VOID	*key, *val, *arg;
{
    if ( xIsProtocol((XObj)val) ) {
	xShutDown((XObj)val);
    }
    return TRUE;
}


void
xRapture()
{
/*    mapForEach(safeObjMap, closeProtls, 0); */
    mapForEach(safeObjMap, shutdownProtls, 0);
}
