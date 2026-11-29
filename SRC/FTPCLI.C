/* FTPCLI: small passive FTP client for OS/2 PowerPC XKSOCK.
 * Original implementation; no IBM TCP/IP library dependency.
 * C89 and DOS 8.3 file names.  Server IP must be numeric IPv4.
 */
#include <stdio.h>
#include "XKLOG.H"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "XKSOCK.H"
#include "XKSIG.H"

#define CTLBUF 1024
#define LINEMAX 512
#define CONNMS 15000
#define RXMS 15000

static int ctl=-1;
static int binary_mode=1;
static int ftp_verbose=0;
static int ctlpos=0,ctlend=0;
static char ctlbuf[CTLBUF];
static char srvip[32];


static void sockerr(const char *where)
{ printf("%s: XKSOCK error %d\n",where,xks_errno); }

static int connect_ip(const char *ip,unsigned port)
{
 struct xks_sockaddr_in a;
 XksPollFd p;
 int fd,rc,err=0,sz;
 memset(&a,0,sizeof(a));
 a.sin_family=XKS_AF_INET;
 a.sin_port=xks_htons((unsigned short)port);
 a.sin_addr.s_addr=xks_inet_addr(ip);
 if(a.sin_addr.s_addr==0xffffffffU || !port || port>65535U){
  puts("Invalid IPv4 address or TCP port");return -1;
 }
 printf("FDBG C01 connect %s:%u: socket()\n",ip,port);
 fd=xks_socket(XKS_AF_INET,XKS_SOCK_STREAM,0);
 if(fd<0){sockerr("socket");return -1;}
 if(xks_fcntl(fd,XKS_F_SETFL,XKS_O_NONBLOCK)<0){sockerr("nonblock");goto bad;}
 printf("FDBG C02 fd=%d connect()\n",fd);
 rc=xks_connect(fd,&a,sizeof(a));
 if(rc<0 && xks_errno==XKS_EINPROGRESS){
  p.fd=fd;p.events=XKS_POLLOUT|XKS_POLLERR;p.revents=0;
  printf("FDBG C03 fd=%d poll connect %dms\n",fd,CONNMS);
  rc=xks_poll(&p,1,CONNMS);
  printf("FDBG C04 fd=%d poll rc=%d revents=%04x\n",fd,rc,(unsigned)p.revents);
  if(rc<=0){if(rc==0)puts("TCP connection timed out");else sockerr("poll");goto bad;}
  sz=sizeof(err);
  if(xks_getsockopt(fd,XKS_SOL_SOCKET,XKS_SO_ERROR,&err,&sz)<0 || err){
   if(err)printf("TCP connect: error %d\n",err);else sockerr("SO_ERROR");goto bad;
  }
 }else if(rc<0){sockerr("connect");goto bad;}
 if(xkstop_requested())goto bad;
 if(xks_fcntl(fd,XKS_F_SETFL,0)<0){sockerr("blocking mode");goto bad;}
 err=RXMS;
 if(xks_setsockopt(fd,XKS_SOL_SOCKET,XKS_SO_RCVTIMEO,&err,sizeof(err))<0)
  sockerr("SO_RCVTIMEO");
 printf("FDBG C05 connected fd=%d %s:%u\n",fd,ip,port);
 return fd;
bad:
 (void)xks_close(fd);return -1;
}

static int allsend(int fd,const char *buf,int len)
{
 int sent=0,n;
 while(sent<len && !xkstop_requested()){
  n=xks_send(fd,buf+sent,len-sent,0);
  if(n<=0){sockerr("send");return -1;}
  sent+=n;
 }
 return xkstop_requested()?-1:0;
}

/* Buffered line reads: avoid a named-pipe RPC for every FTP text byte. */
static int getbyte(void)
{
 int n;
 if(xkstop_requested())return -1;
 if(ctlpos>=ctlend){
  printf("FDBG R01 control fd=%d recv()\n",ctl);
  n=xks_recv(ctl,ctlbuf,CTLBUF,0);
  printf("FDBG R02 control recv result=%d errno=%d\n",n,xks_errno);
  if(n<=0){if(n<0)sockerr("control recv");else puts("FTP control connection closed");return -1;}
  ctlpos=0;ctlend=n;
 }
 return (unsigned char)ctlbuf[ctlpos++];
}

static int getline_ftp(char *line,int cap)
{
 int c=-1,k=0,overflow=0;
 while(!xkstop_requested() && (c=getbyte())>=0){
  if(c=='\n')break;
  if(c=='\r')continue;
  if(k<cap-1)line[k++]=(char)c;
  else overflow=1;
 }
 line[k]=0;
 if(c<0)return -1;
 if(overflow){puts("FTP reply line too long");return -1;}
 return k;
}

/* Return the numeric final FTP response; print all lines, including multiline. */
static int response(char *last,int cap)
{
 char line[LINEMAX];int rc=0,first=0,code=0;
 for(;;){
  if(xkstop_requested())return -1;
  if(getline_ftp(line,sizeof(line))<0)return -1;
  /* Keep the terminal useful; --verbose shows all server replies.
   * Routine TYPE/PASV successes are not useful during normal work. */
  if(ftp_verbose || !(strlen(line)>=3 && line[0]=='2' &&
      ((line[1]=='2' && line[2]=='7') ||
       (line[1]=='0' && line[2]=='0')))) puts(line);
  if(strlen(line)>=3 && isdigit((unsigned char)line[0]) &&
     isdigit((unsigned char)line[1]) && isdigit((unsigned char)line[2])){
   rc=(line[0]-'0')*100+(line[1]-'0')*10+line[2]-'0';
   if(!first){first=1;code=rc;if(line[3]=='-')continue;break;}
   if(rc==code && line[3]==' ')break;
  }
  if(!first){puts("Unexpected FTP reply");return -1;}
 }
 if(last && cap>0){strncpy(last,line,(size_t)(cap-1));last[cap-1]=0;}
 return rc;
}

static int command(const char *verb,const char *arg)
{
 char buf[LINEMAX];int n;
 if(arg && *arg){
  if(strlen(verb)+strlen(arg)+4>=sizeof(buf)){puts("Command too long");return -1;}
  sprintf(buf,"%s %s\r\n",verb,arg);
 }else{
  if(strlen(verb)+3>=sizeof(buf))return -1;
  sprintf(buf,"%s\r\n",verb);
 }
 n=(int)strlen(buf);
 printf("FDBG Q01 control fd=%d command=%s%s%s\n",ctl,verb,
        (arg&&*arg)?" ":"",
        (!strcmp(verb,"PASS"))?"<redacted>":((arg&&*arg)?arg:""));
 return allsend(ctl,buf,n);
}
static int do_command(const char *verb,const char *arg)
{if(command(verb,arg)<0)return -1;return response((char *)0,0);}

static int parse_pasv(const char *reply,char *ip,unsigned *port)
{
 const char *p=strchr(reply,'(');
 unsigned a[6];int i;char *end;
 if(!p){puts("PASV: missing address");return -1;}
 p++;
 for(i=0;i<6;i++){
  if(!isdigit((unsigned char)*p))return -1;
  a[i]=(unsigned)strtoul(p,&end,10);
  if(a[i]>255)return -1;
  p=end;
  if(i<5){if(*p!=',')return -1;p++;}
 }
 if(*p!=')')return -1;
 sprintf(ip,"%u.%u.%u.%u",a[0],a[1],a[2],a[3]);
 *port=a[4]*256U+a[5];
 return *port?0:-1;
}

/* Open the passive data socket before sending LIST/RETR/STOR. */
static int passive(void)
{
 char reply[LINEMAX],ip[32];unsigned port;int c,data;
 printf("FDBG P01 enter PASV\n");
 if(command("PASV",(char *)0)<0)return -1;
 c=response(reply,sizeof(reply));
 printf("FDBG P02 PASV reply code=%d\n",c);
 if(c!=227){puts("Server did not accept PASV");return -1;}
 if(parse_pasv(reply,ip,&port)<0){puts("Unable to parse PASV response");return -1;}
 /* A private LAN server normally returns its own IP. */
 printf("FDBG P04 passive data connection %s:%u\n",ip,port);
 data=connect_ip(ip,port);
 printf("FDBG P03 PASV data fd=%d\n",data);
 return data;
}

static int xfer(const char *verb,const char *remote,const char *local)
{
 int data=-1,code=0,rc=0,n,show,idle_timeouts=0;char buf[XKS_CHUNK];FILE *f=(FILE *)0;
 unsigned long count=0,recv_calls=0;
 if(strcmp(verb,"LIST")!=0 && strcmp(verb,"NLST")!=0){
  if(!local || !*local){puts("Missing local filename");return -1;}
  if(strcmp(verb,"STOR")==0){
   f=fopen(local,"rb");if(!f){printf("Cannot open local file %s\n",local);return -1;}
  }
 }
 printf("FDBG T01 begin %s remote=%s local=%s\n",verb,remote?remote:"(none)",local?local:"(none)");
 data=passive();if(data<0){rc=-1;goto done;}
 printf("FDBG T02 PASV socket ready fd=%d; sending %s\n",data,verb);
 if(command(verb,remote)<0){rc=-1;goto done;}
 printf("FDBG T03 wait 125/150 preliminary reply on control fd=%d\n",ctl);
 code=response((char *)0,0);
 printf("FDBG T04 preliminary response=%d\n",code);
 if(code!=125 && code!=150){rc=-1;goto done;}
 if(strcmp(verb,"RETR")==0){
  f=fopen(local,"wb");if(!f){printf("Cannot create local file %s\n",local);rc=-1;goto done;}
 }
 if(strcmp(verb,"STOR")==0){
  while(!xkstop_requested() && (n=(int)fread(buf,1,sizeof(buf),f))>0){
   if(allsend(data,buf,n)<0){rc=-1;break;}
   count+=(unsigned long)n;
  }
  if(ferror(f)){puts("Local read error");rc=-1;}
 }else{
  for(;;){
   if(xkstop_requested()){rc=-1;break;}
   recv_calls++;show=(recv_calls<=4UL || (recv_calls%64UL)==0);
   if(show)printf("FDBG T05 waiting data fd=%d bytes=%lu\n",data,count);
   n=xks_recv(data,buf,sizeof(buf),0);
   if(show || n<=0)printf("FDBG T06 data recv rc=%d errno=%d\n",n,xks_errno);
   if(n==0)break;
   if(n<0){
    if(xks_errno==XKS_EAGAIN && ++idle_timeouts<=4){
     printf("FTP data temporarily unavailable; retry %d/4 after receive timeout\n",idle_timeouts);
     continue;
    }
    sockerr("data recv");rc=-1;break;
   }
   idle_timeouts=0;
   if(f){if(fwrite(buf,1,(size_t)n,f)!=(size_t)n){puts("Local write error");rc=-1;break;}}
   else if(fwrite(buf,1,(size_t)n,stdout)!=(size_t)n){rc=-1;break;}
   count+=(unsigned long)n;
  }
 }
 done:
 if(f){if(fclose(f)!=0){puts("Local file close error");rc=-1;}f=(FILE *)0;}
 if(data>=0){printf("FDBG T07 close data fd=%d\n",data);(void)xks_close(data);}
 if(xkstop_requested())rc=-1;
 if(!xkstop_requested() && (code==125 || code==150)){
  printf("FDBG T08 waiting final 226/250 reply\n");
  code=response((char *)0,0);
  printf("FDBG T09 final reply=%d\n",code);
  if(code<200 || code>=300)rc=-1;
 }
 printf("FDBG T10 %s finished rc=%d bytes=%lu\n",verb,rc,count);
 if(rc==0)printf("Transferred %lu bytes\n",count);
 return rc;
}

static char *skipws(char *s)
{while(*s==' '||*s=='\t')s++;return s;}
static char *splitarg(char *s)
{while(*s && *s!=' ' && *s!='\t')s++;if(*s){*s++=0;s=skipws(s);}return s;}

static int login(void)
{
 char user[128],pass[128];int rc;
 printf("User (default anonymous): ");fflush(stdout);
 if(!fgets(user,sizeof(user),stdin) || xkstop_requested())return -1;
 user[strcspn(user,"\r\n")]=0;if(!*user)strcpy(user,"anonymous");
 rc=do_command("USER",user);if(rc<0)return -1;
 if(rc==230)return 0;
 if(rc!=331 && rc!=332)return -1;
 printf("Password: ");fflush(stdout);
 if(!fgets(pass,sizeof(pass),stdin) || xkstop_requested())return -1;
 pass[strcspn(pass,"\r\n")]=0;
 rc=do_command("PASS",pass);
 memset(pass,0,sizeof(pass));
 if(rc!=230 && rc!=202){puts("Login failed");return -1;}
 return 0;
}

static void usage(void)
{
 puts("FTPCLI IP [PORT] [--verbose] [--debug FILE] (default port 21)");
 puts("Commands: user, ls [dir], dir [dir], get REMOTE [LOCAL], put LOCAL [REMOTE],");
 puts("          cd DIR, pwd, binary, ascii, quit, help");
 puts("Passive FTP only; filenames with spaces not supported.");
}

int main(int argc,char **argv)
{
 char line[LINEMAX],*verb,*arg,*arg2;
 unsigned port=21;int rc;XkStopCtx sigctx;
 {int rd,wr=1,verbose=0;const char *logpath=0;
  for(rd=1;rd<argc;rd++){
   if(!strcmp(argv[rd],"--verbose")){
    verbose=1;
   }else if(!strcmp(argv[rd],"--debug")){
    if(rd+1>=argc || argv[rd+1][0]=='-'){
     fputs("--debug requires filename\n",stderr);return 2;
    }
    logpath=argv[++rd];
   }else argv[wr++]=argv[rd];
  }
  argc=wr;
  /* Diagnostics are always saved to --debug, but only shown with
   * --verbose.  Leave the shared logger's default unchanged for XKNATIVE. */
  ftp_verbose=verbose;
  xk_log_set_verbose(verbose);
  if(logpath){
   if(xk_log_open(logpath)){fprintf(stderr,"Cannot open debug file: %s\n",logpath);return 2;}
   fprintf(stderr,"FTPCLI: diagnostic logging to %s\n",logpath);
  }
 }
 if(argc<2 || argc>3){usage();return 2;}
 if(strlen(argv[1])>=sizeof(srvip)){usage();return 2;}
 strcpy(srvip,argv[1]);
 if(argc==3){
  int parsed=atoi(argv[2]);
  if(parsed<=0 || parsed>65535){usage();return 2;}
  port=(unsigned)parsed;
 }
 setvbuf(stdout,(char *)0,_IONBF,0);
 if(xkstop_install(&sigctx)){xk_log_close();return 3;}
 printf("FTP XKSOCK passive FTP: %s:%u (Ctrl+C to exit)\n",srvip,port);
 ctl=connect_ip(srvip,port);if(ctl<0){rc=3;goto finish;}
 rc=response((char *)0,0);
 if(rc!=220){puts("FTP greeting failed");goto finish;}
 if(login()<0)puts("Not logged in; use 'user' to retry");
 rc=do_command("TYPE","I");if(rc==200)binary_mode=1;
 if(ftp_verbose)usage();
 for(;!xkstop_requested();){
  printf("ftp> ");fflush(stdout);
  if(!fgets(line,sizeof(line),stdin) || xkstop_requested())break;
  line[strcspn(line,"\r\n")]=0;
  verb=skipws(line);if(!*verb)continue;
  arg=splitarg(verb);
  arg2=splitarg(arg);
  if(strcmp(verb,"quit")==0 || strcmp(verb,"bye")==0 || strcmp(verb,"exit")==0){
   (void)do_command("QUIT",(char *)0);break;
  }else if(strcmp(verb,"help")==0 || strcmp(verb,"?")==0){usage();}
  else if(strcmp(verb,"user")==0){(void)login();}
  else if(strcmp(verb,"ls")==0){
   (void)xfer("NLST",*arg?arg:(char *)0,(char *)0);
  }else if(strcmp(verb,"dir")==0){
   (void)xfer("LIST",*arg?arg:(char *)0,(char *)0);
  }else if(strcmp(verb,"get")==0){
   if(!*arg)puts("Usage: get REMOTE [LOCAL]");
   else (void)xfer("RETR",arg,*arg2?arg2:arg);
  }else if(strcmp(verb,"put")==0){
   if(!*arg)puts("Usage: put LOCAL [REMOTE]");
   else (void)xfer("STOR",*arg2?arg2:arg,arg);
  }else if(strcmp(verb,"cd")==0){
   if(!*arg)puts("Usage: cd DIRECTORY");
   else (void)do_command("CWD",arg);
  }else if(strcmp(verb,"pwd")==0){(void)do_command("PWD",(char *)0);}
  else if(strcmp(verb,"binary")==0){rc=do_command("TYPE","I");if(rc==200)binary_mode=1;}
  else if(strcmp(verb,"ascii")==0){rc=do_command("TYPE","A");if(rc==200)binary_mode=0;}
  else puts("Unknown command (type help)");
  (void)binary_mode;
 }
 finish:
 if(ctl>=0)(void)xks_close(ctl);
 if(xkstop_requested())puts("FTP interrupted by Ctrl+C");
 xkstop_restore(&sigctx);
 xk_log_close();
 return xkstop_requested()?130:(rc==3?3:0);
}
