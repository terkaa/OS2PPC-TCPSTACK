/* 
 * $RCSfile: idmap.h,v $
 *
 * x-kernel v3.2
 *
 * Copyright (c) 1993,1991,1990  Arizona Board of Regents
 *
 *
 * $Log: idmap.h,v $
 * Revision 1.24  1994/08/04 17:49:17  menze
 *   [ 1994/04/14          menze ]
 *   Added mapVarUnbind
 *
 */

#ifndef idmap_h
#define idmap_h

#include "XTYPE.H"


#define MAX_MAP_KEY_SIZE	100


typedef struct mapelement {
  struct mapelement *next;
  int  elmlen;
  VOID *internalid;
  VOID *externalid;
} MapElement, *Bind;

#define ERR_BIND	((Bind) XK_FAILURE)

typedef struct map	*Map;

#ifdef __STDC__

typedef xkern_return_t (* XMapResolveFunc)( Map, void *, void ** );
typedef Bind 	       (* XMapBindFunc)( Map, void *, void * );
typedef xkern_return_t (* XMapRemoveFunc)( Map, Bind );
typedef xkern_return_t (* XMapUnbindFunc)( Map, void * );

#else

typedef xkern_return_t (* XMapResolveFunc)();
typedef Bind 	       (* XMapBindFunc)();
typedef xkern_return_t (* XMapRemoveFunc)();
typedef xkern_return_t (* XMapUnbindFunc)();

#endif /* __STDC__ */


struct map {
  int tableSize, keySize;
  MapElement *cache;
  MapElement *freelist;
  MapElement **table;
  XMapResolveFunc resolve;
  XMapBindFunc bind;
  XMapRemoveFunc remove;
  XMapUnbindFunc unbind;
};


#define mapResolve(_map, _key, _valPtr) \
  (_map)->resolve(_map, (VOID *)_key, (VOID **)_valPtr)
#define mapBind(_map, _key, _value)   (_map)->bind(_map, (VOID *)_key, (VOID *)(_value))
#define mapRemoveBinding(_map, _binding)   (_map)->remove((_map), (_binding))
#define mapUnbind(_map, _key)   (_map)->unbind((_map), (VOID *)(_key))
#define mapKeySize(_map) ((_map)->keySize)

/* 
 * msgForEach return value flags
 */
#define MFE_CONTINUE	1
#define MFE_REMOVE	2

#ifdef __STDC__

typedef	int (*MapForEachFun)( void *key, void *value, void *arg );

extern void 	mapClose( Map );
extern Map 	mapCreate( int tableSize, int keySize );
extern void	mapForEach( Map, MapForEachFun, void * );
extern xkern_return_t mapVarResolve(Map, VOID *, int, VOID **);
extern Bind	mapVarBind(Map, VOID *, int, VOID *);
extern xkern_return_t	mapVarUnbind(Map, VOID *, int );

/* 
 * map_init is not part of the public map interface.  It is to be
 * called once at xkernel initialization time.
 */
extern void	map_init( void );

#else

typedef	int (*MapForEachFun)();

extern void 	mapClose();
extern Map 	mapCreate();
extern void	mapForEach();
extern xkern_return_t mapVarResolve();
extern Bind	mapVarBind();

extern void	map_init();

#endif /* __STDC__ */


#endif /* idmap_h */
