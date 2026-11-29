/* Standard-C logging, shared by FTPCLI and XKNATIVE.
 * Uses C89 facilities and flushes every diagnostic line. */
#define XK_LOG_IMPL
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "XKLOG.H"
static FILE *xk_log_file=0;
static int xk_native_quiet=0;
static int xk_client_quiet=0;
void xk_log_set_verbose(int enabled) { xk_client_quiet=enabled?0:1; }
void xk_log_native_quiet(int quiet) { xk_native_quiet=quiet?1:0; }
/* Skip high-volume trace on the console only. Errors and service status
 * still print. The optional file always receives the complete trace. */
static int xk_console_print(const char *s)
{
 if (xk_client_quiet && s && (!strncmp(s,"FDBG ",5) || !strncmp(s,"SDIAG ",6))) return 0;
 if (!xk_native_quiet || !s) return 1;
 if (!strncmp(s,"TDBG ",5) || !strncmp(s,"SDIAG ",6) ||
     !strncmp(s,"XDBG ",5)) return 0;
 if (!strncmp(s,"XKS EOF ",8) || !strncmp(s,"XKS connected ",14) ||
     !strncmp(s,"XKS connect fd=",15) ||
     !strncmp(s,"XKS pipe ",9) ||
     !strncmp(s,"LANIO RX:",9) ||
     !strncmp(s,"LANIO DD_LanWrite:",19)) return 0;
 return 1;
}
int xk_log_open(const char *path)
{
 if(!path || !*path)return -1;
 if(xk_log_file){fclose(xk_log_file);xk_log_file=0;}
 xk_log_file=fopen(path,"a");
 if(!xk_log_file)return -1;
 setvbuf(xk_log_file,(char *)0,_IONBF,0);
 return 0;
}
void xk_log_close(void)
{if(xk_log_file){fflush(xk_log_file);fclose(xk_log_file);xk_log_file=0;}}
int xk_log_printf(const char *fmt,...)
{
 int n=0; va_list ap;
 if(xk_console_print(fmt)){
  va_start(ap,fmt);n=vfprintf(stdout,fmt,ap);va_end(ap);fflush(stdout);
 }
 if(xk_log_file){va_start(ap,fmt);vfprintf(xk_log_file,fmt,ap);va_end(ap);fflush(xk_log_file);}
 return n;
}
int xk_log_puts(const char *line)
{
 int r=0;
 if(xk_console_print(line)){r=puts(line);fflush(stdout);}
 if(xk_log_file){fputs(line,xk_log_file);fputc('\n',xk_log_file);fflush(xk_log_file);}
 return r;
}
