/* 
 * xtype.h
 *
 * x-kernel v3.2
 *
 * Copyright (c) 1993,1991,1990  Arizona Board of Regents
 *
 *
 * $Revision: 1.14 $
 * $Date: 1993/12/11 00:23:31 $
 */

#ifndef xtype_h
#define xtype_h

#ifdef XK_OS2PPC
typedef unsigned char u_char;
typedef unsigned short u_short;
typedef unsigned int u_int;
typedef unsigned long u_long;
typedef char *caddr_t;
#else
#include <sys/types.h>
#endif

typedef unsigned int	bool;

/*
 * upi internal error codes
 */
typedef enum xkret { XK_SUCCESS = 0, XK_FAILURE = -1 } xkern_return_t;

typedef int	xmsg_handle_t;
#define XMSG_NULL_HANDLE	0
#define XMSG_ERR_HANDLE		-1
#define XMSG_ERR_WOULDBLOCK	-2

#if defined(__STDC__) || defined(__GNUC__)
#   define VOID		void
#else
#   define VOID		char
#endif


#define XK_MAX_HOST_LEN		6


#ifndef __STDC__

typedef	xkern_return_t (*Pfk) ();
typedef	int (*Pfi) ();
typedef void (*Pfv)();
typedef struct session *(*Pfs)();
typedef struct xobj *(*Pfo)();
typedef xmsg_handle_t (*Pfh)();

#endif


#endif /* ! xtype_h */
