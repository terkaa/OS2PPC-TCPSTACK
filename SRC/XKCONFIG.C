/* NETWORK.CNF parsing: no silent fallback when malformed. C89 compatible. */
#include "XKCONFIG.H"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
static int equals(const char *a,const char *b){
 unsigned char x,y;
 while(*a&&*b){x=(unsigned char)*a++;y=(unsigned char)*b++;
  if(tolower(x)!=tolower(y))return 0;}
 return !*a&&!*b;
}
static char *trim(char *s){char *e;while(*s&&isspace((unsigned char)*s))s++;
 e=s+strlen(s);while(e>s&&isspace((unsigned char)e[-1]))*--e=0;return s;}
int xk_config_validate_ipv4(const char *s){
 int i;unsigned v;
 for(i=0;i<4;i++){
  if(!isdigit((unsigned char)*s))return 0;
  v=0;
  while(isdigit((unsigned char)*s)){v=v*10u+(unsigned)(*s++-'0');if(v>255u)return 0;}
  if(i<3){if(*s++!='.')return 0;}
 }
 return *s==0;
}
static int valid_mask(const char *s){unsigned b[4],i,v,bit,zero=0;const char *x=s;
 for(i=0;i<4;i++){v=0;while(isdigit((unsigned char)*x)){v=v*10+(unsigned)(*x++-'0');}b[i]=v;if(i<3)x++;}
 for(i=0;i<4;i++)for(bit=128;bit;bit>>=1){if(b[i]&bit){if(zero)return 0;}else zero=1;}
 return 1;
}
static int valid_mac(const char *s){int n=0,v=0;char c;
 while((c=*s++)!=0){if(c==':'||c=='-')continue;
  if(!isxdigit((unsigned char)c))return 0;
  v++;}
 n=v;return n==12;
}
static int store(char *out,int cap,const char *v){if((int)strlen(v)>=cap)return -1;strcpy(out,v);return 0;}
int xk_config_load(const char *filename,XKConfig *cfg){
 FILE *f;char line[256],*key,*value,*eq,*end;int n=0,rc=0,seen=0;
 if(!cfg||!filename)return -1;
 memset(cfg,0,sizeof(*cfg));strcpy(cfg->device,"et0");strcpy(cfg->netmask,"255.255.255.0");
 f=fopen(filename,"r");if(!f){printf("CONFIG: cannot open %s\n",filename);return -2;}
 while(fgets(line,sizeof(line),f)){
  n++;if(!strchr(line,'\n') && strlen(line)==sizeof(line)-1){printf("CONFIG: line %d too long\n",n);rc=-3;break;}
  key=trim(line);if(!*key||*key=='#'||*key==';')continue;
  eq=strchr(key,'=');if(!eq){rc=-4;break;}*eq++=0;key=trim(key);value=trim(eq);
  if(*value=='"'){value++;end=strchr(value,'"');if(!end){rc=-5;break;}*end++=0;
   end=trim(end);if(*end&&*end!='#'&&*end!=';'){rc=-6;break;}}
  else {end=value+strlen(value);while(end>value&&isspace((unsigned char)end[-1]))*--end=0;
    end=strchr(value,'#');if(end)*end=0;value=trim(value);}
  if(equals(key,"address")){rc=store(cfg->address,sizeof(cfg->address),value);seen=1;}
  else if(equals(key,"netmask"))rc=store(cfg->netmask,sizeof(cfg->netmask),value);
  else if(equals(key,"route"))rc=store(cfg->route,sizeof(cfg->route),value);
  else if(equals(key,"dns"))rc=store(cfg->dns,sizeof(cfg->dns),value);
  else if(equals(key,"device"))rc=store(cfg->device,sizeof(cfg->device),value);
  else if(equals(key,"hostname"))rc=store(cfg->hostname,sizeof(cfg->hostname),value);
  else if(equals(key,"mac")){rc=store(cfg->mac,sizeof(cfg->mac),value);cfg->has_mac=1;}
  else {printf("CONFIG: unknown key '%s' on line %d\n",key,n);rc=-7;}
  if(rc)break;
 }
 fclose(f);
 if(rc){printf("CONFIG: invalid line %d (code %d)\n",n,rc);return rc;}
 if(!seen||!xk_config_validate_ipv4(cfg->address)){puts("CONFIG: valid Address required");return -8;}
 if(!xk_config_validate_ipv4(cfg->netmask)||!valid_mask(cfg->netmask)){puts("CONFIG: bad netmask");return -9;}
 if(*cfg->route&&!xk_config_validate_ipv4(cfg->route)){puts("CONFIG: bad route");return -10;}
 if(*cfg->dns&&!xk_config_validate_ipv4(cfg->dns)){puts("CONFIG: bad dns");return -11;}
 if(cfg->has_mac&&!valid_mac(cfg->mac)){puts("CONFIG: bad MAC");return -12;}
 if(!*cfg->device){puts("CONFIG: empty device");return -13;}
 return 0;
}
void xk_config_print(const XKConfig *c){
 printf("CONFIG: device=%s IPv4=%s mask=%s gateway=%s dns=%s MAC=%s\n",
 c->device,c->address,c->netmask,*c->route?c->route:"none",*c->dns?c->dns:"not implemented",c->has_mac?c->mac:"auto (unverified)");
}
