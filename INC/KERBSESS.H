#ifndef KERB_SERV_H
#define KERB_SERV_H


enum Status { None, Safe, Private };


#define ENHANCEMENT   (KERBSERV_CTL*MAXOPS + 0)


#ifdef __STDC__

void kerb_services_init( XObj );

#endif



#endif
