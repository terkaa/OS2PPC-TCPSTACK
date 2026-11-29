#include "SRC/XKCONFIG.H"
#include <stdio.h>
#include <string.h>
int main(int argc,char **argv){XKConfig c;int rc;
 if(argc!=2)return 2;
 rc=xk_config_load(argv[1],&c);if(rc)return 3;
 if(strcmp(c.address,"10.0.0.2")||strcmp(c.netmask,"255.255.255.0")||strcmp(c.route,"10.0.0.1"))return 4;
 xk_config_print(&c);return 0;}
