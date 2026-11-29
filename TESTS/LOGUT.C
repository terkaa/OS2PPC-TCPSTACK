#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "XKLOG.H"
int main(void)
{
 FILE *f;char line[96];
 if(xk_log_open("build/LOGUT.LOG"))return 2;
 printf("LOGTEST %d\n",123);
 puts("LOGTEST DONE");
 xk_log_close();
 f=fopen("build/LOGUT.LOG","r");if(!f)return 3;
 if(!fgets(line,sizeof(line),f) || !strstr(line,"LOGTEST 123")){fclose(f);return 4;}
 if(!fgets(line,sizeof(line),f) || !strstr(line,"LOGTEST DONE")){fclose(f);return 5;}
 fclose(f);
 puts("PASS console tee and file content");
 return 0;
}
