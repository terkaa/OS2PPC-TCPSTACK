/*
 *
 * crchash.h -- header file for implementation of CRC
 *
 * x-kernel v3.2
 *
 * This file is derived from software created by RSA Data Security, Inc.
 * Modifications Copyright (c) 1993  Arizona Board of Regents
 *
 * $Revision: 1.1 $
 * $Date: 1995/05/05 02:48:37 $
 *
 * RSA Data Security, Inc. CRC Message-Digest Algorithm
 * Created: 2/17/90 RLR  (Ron Rivest)
 * Revised: 12/27/90 SRD,AJ,BSK,JT Reference C version
 * Revised (for CRC): RLR 4/27/91
 *
 ***********************************************************************
 ** Copyright (C) 1990, RSA Data Security, Inc. All rights reserved.  **
 **                                                                   **
 ** License to copy and use this software is granted provided that    **
 ** it is identified as the "RSA Data Security, Inc. CRC Message-     **
 ** Digest Algorithm" in all material mentioning or referencing this  **
 ** software or this function.                                        **
 **                                                                   **
 ** License is also granted to make and use derivative works          **
 ** provided that such works are identified as "derived from the RSA  **
 ** Data Security, Inc. CRC Message-Digest Algorithm" in all          **
 ** material mentioning or referencing the derived work.              **
 **                                                                   **
 ** RSA Data Security, Inc. makes no representations concerning       **
 ** either the merchantability of this software or the suitability    **
 ** of this software for any particular purpose.  It is provided "as  **
 ** is" without express or implied warranty of any kind.              **
 **                                                                   **
 ** These notices must be retained in any copies of any part of this  **
 ** documentation and/or software.                                    **
 ***********************************************************************
 */

/* typedef a 32-bit type */
typedef unsigned long int UINT4;

/* Data structure for CRC (Message-Digest) computation */
typedef struct {
  UINT4 i[2];                   /* number of _bits_ handled mod 2^64 */
  UINT4 buf[4];                                    /* scratch buffer */
  unsigned char in[64];                              /* input buffer */
  unsigned char digest[16];     /* actual digest after CRCFinal call */
} CRC_CTX;


#if 0
#ifdef __STDC__
void CRCInit (CRC_CTX *);
void CRCUpdate (CRC_CTX *, unsigned char *, unsigned int);
void CRCFinal (CRC_CTX *);
#else
void CRCInit ();
void CRCUpdate ();
void CRCFinal ();
#endif /* __STDC__ */

#endif
