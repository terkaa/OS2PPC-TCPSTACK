/* Standalone OS/2 PowerPC DNS client with native Ctrl+C handler. */
#include "XKSIG.H"
#include <stdio.h>
#include "XKSOCK.H"
int main(int argc,char **argv)
{
 XkStopCtx sigctx;
 unsigned char addresses[16];int n,i,ret=0;
 const char *name=argc>1?argv[1]:"example.com";
 if(xkstop_install(&sigctx))return 3;
 n=xks_resolve(name,addresses,4);
 if(xkstop_requested()){
  puts("NSQUERY interrupted");ret=130;goto done;
 }
 if(n<1){printf("NSQUERY FAIL name=%s XKerr=%d\n",name,xks_errno);
  ret=1;goto done;}
 for(i=0;i<n;i++){
  const unsigned char *a=addresses+i*4;
  printf("NSQUERY A %s %u.%u.%u.%u\n",name,(unsigned)a[0],
    (unsigned)a[1],(unsigned)a[2],(unsigned)a[3]);
 }
 printf("NSQUERY OK records=%d\n",n);
done:
 xkstop_restore(&sigctx);
 return ret;
}
