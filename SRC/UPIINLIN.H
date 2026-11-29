/* 
 * $RCSfile: UPIINLIN.H,v $
 *
 * x-kernel v3.2
 *
 * Copyright (c) 1993,1991,1990  Arizona Board of Regents
 *
 *
 * $Log: UPIINLIN.H,v $
 * Revision 1.22  1994/08/10 16:30:14  davidm
 * xGetDown() now checks s->numdown before accessing the variable length
 * array.  The common case where i < STD_DOWN is as efficient as before.
 *
 * Revision 1.21  1994/08/10  05:34:56  davidm
 * xGetDown is now an inlinable function.  FUNC_TYPE renamed into
 * FUNC_SCLASS as it only specifies the storage class, not the
 * full type anymore (because xGetDown returns XObj, not xkern_return_t).
 * Also added "#undef FUNC_SCLASS" at end of include file.
 *
 * Revision 1.20  1994/03/13  03:33:42  davidm
 * Pointers are now printed as "%lx" and cast to (u_long).
 *
 * Revision 1.19  1993/12/12  05:07:20  menze
 * Previous merge was botched
 *
 * Revision 1.18  1993/12/11  01:17:09  menze
 * Fixed trace deadlock problem with msgLen() inside of xTrace macro.
 * [93/06/21	erich]
 *
 *
 */

#ifndef upi_inline_h
#define upi_inline_h

#include "PLATFORM.H"

/*
 * definitions of xPop and xCallPop
 *
 * If XK_USE_INLINE is defined, these are inline functions.  If not,
 * these are the prototypes for regular functions.  One source file
 * should define UPI_INLINE_INSTANTIATE before including this file.
 * This will cause the actual functions to be instantiated in that
 * source file.
 */

#ifdef XK_USE_INLINE
#  define FUNC_SCLASS static __inline__
#else
#  define FUNC_SCLASS
#endif /* XK_USE_INLINE */

#ifdef __STDC__

FUNC_SCLASS XObj		xGetDown( XObj, int);
FUNC_SCLASS xkern_return_t	xPop( XObj, XObj, Msg *, void * );
FUNC_SCLASS xkern_return_t	xCallPop( XObj, XObj, Msg *, void *, Msg * );

#else 

FUNC_SCLASS XObj		xGetDown();
FUNC_SCLASS xkern_return_t	xPop();
FUNC_SCLASS xkern_return_t	xCallPop();

#endif /* __STDC__ */


#if defined(XK_USE_INLINE) || defined(UPI_INLINE_INSTANTIATE)

/*
 * OP_COUNTS controls whether session reference counts are raised and
 * lowered around each operation in order to count the number of
 * operations "outstanding" on that session
 */
#define OP_COUNTS	



#ifdef OP_COUNTS
#define INC_REF_COUNT(sessn, func) 					\
  {									\
    (sessn)->rcnt++;							\
    xTrace4(protocol, TR_MORE_EVENTS,					\
	    "%s increased ref count of %lx[%s] to %d",			\
	    (func), (u_long) sessn, (sessn)->myprotl->name, (sessn)->rcnt); \
  }
#else
#define INC_REF_COUNT(s, func) 1
#endif
  	

#define DEC_REF_COUNT_UNCOND(sessn, func)				\
  {									\
    if (--(sessn)->rcnt <= 0) {						\
	xTrace4(protocol, TR_MORE_EVENTS,				\
		"%s -- ref count of %lx[%s] is %d, calling close",	\
		(func), (u_long) s, (sessn)->myprotl->name, (sessn)->rcnt); \
	(*(sessn)->close)(sessn);					\
    } else {								\
	xTrace4(protocol, TR_MORE_EVENTS,				\
		"%s -- decreased ref count of %lx[%s] to %d",		\
		(func), (u_long) s, (sessn)->myprotl->name, (sessn)->rcnt); \
    }									\
  }


#ifdef OP_COUNTS
#define DEC_REF_COUNT(s, func) DEC_REF_COUNT_UNCOND((s), (func))
#else
#define DEC_REF_COUNT(s, func) 1
#endif  


FUNC_SCLASS XObj
xGetDown(s, i)
     XObj s;
     int i;
{
    xAssert( xIsXObj(s) );
    if (i < STD_DOWN) {
	return s->down[i];
    } /* if */
    if (i < s->numdown) {
	return s->downlist[i - STD_DOWN];
    } else {
	return ERR_XOBJ;
    } /* if */
}


FUNC_SCLASS xkern_return_t
xPop(s, ds, msg, hdr)
    XObj 	s;
    XObj 	ds;
    Msg 	*msg;
    VOID	*hdr;
{
    xkern_return_t retVal;
    int	len;
    
    xAssert(!ds || xIsXObj(ds));
    INC_REF_COUNT(s, "xPop");
    xIfTrace(protocol, TR_EVENTS) { len = msgLen(msg); }
    xTrace2(protocol, TR_EVENTS, "Calling pop[%s], %d bytes", s->myprotl->name,
	    len);
    retVal = (*s->pop)(s, ds, msg, hdr);
    DEC_REF_COUNT(s, "xPop");
    return retVal;
}


FUNC_SCLASS xkern_return_t
xCallPop(s, ds, msg, hdr, replyMsg)
    XObj 	s;
    XObj 	ds;
    Msg 	*msg;
    Msg 	*replyMsg;
    VOID	*hdr;
{
    xkern_return_t retVal;
    int	len;
    
    xAssert(!ds || xIsXObj(ds));
    INC_REF_COUNT(s, "xCallPop");
    xIfTrace(protocol, TR_EVENTS) { len = msgLen(msg); }
    xTrace2(protocol, TR_EVENTS, "Calling callpop[%s], %d bytes",
	    s->myprotl->name, len);
    retVal =  (*s->callpop)(s, ds, msg, hdr, replyMsg);
    xIfTrace(protocol, TR_EVENTS) { len = msgLen(replyMsg); }
    xTrace2(protocol, TR_EVENTS, "callpop[%s] returns %d bytes",
	    s->myprotl->name, len);
    DEC_REF_COUNT(s, "xCallPop");
    return retVal;
}

#endif /* defined(XK_USE_INLINE) || defined(UPI_INLINE_INSTANTIATE) */

#undef FUNC_SCLASS

#endif /* ! upi_inline_h */

