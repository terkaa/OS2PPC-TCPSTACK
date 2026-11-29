#include <stdlib.h>
#include <os2.h>
#include <string.h>
#include "XKSOCK.H"
int xks_errno=0;
int xks_resolve(const char *name,unsigned char *addresses,int max_addresses)
{
 if(getenv("TEST_INT"))(void)test_signal(XCPT_SIGNAL_INTR);
 static const unsigned char a[]={192,0,2,1,198,51,100,2};
 if(!strcmp(name,"fail.invalid")){xks_errno=110;return -1;}
 if(max_addresses<2){xks_errno=22;return -1;}
 memcpy(addresses,a,8);return 2;
}
