/* XKSOCK Stage 19: OS/2 PPC sockets over local XKNATIVE named pipe.
 * Not an OS/2 system socket ABI. IPC record layout is frozen from Stage 18.
 */
#ifndef XKSOCK_H
#define XKSOCK_H
#define XKS_PIPE "\\PIPE\\XKSOCK"
#define XKS_MAGIC 0x584b5331U
#define XKS_SLOTS 12
#define XKS_CHUNK 1024
#define XKS_AF_INET 2
#define XKS_SOCK_STREAM 1
#define XKS_IPPROTO_TCP 6
#define XKS_OP_SOCKET 1
#define XKS_OP_BIND 2
#define XKS_OP_LISTEN 3
#define XKS_OP_ACCEPT 4
#define XKS_OP_CONNECT 5
#define XKS_OP_SEND 6
#define XKS_OP_RECV 7
#define XKS_OP_CLOSE 8
/* Extended protocol; old Stage 18 records retain their exact layout. */
#define XKS_OP_SETNB 9
#define XKS_OP_POLL 10
#define XKS_OP_GETOPT 11
#define XKS_OP_SETOPT 12
#define XKS_OP_IOCTL 13
#define XKS_OP_NAME 14
#define XKS_OP_PEER 15
#define XKS_OP_SHUTDOWN 16
#define XKS_OP_PING 17 /* addr = remote IPv4 bytes, reply len = RTT ms */
#define XKS_OP_RESOLVE 18 /* q.data = NUL hostname, r.data = IPv4 bytes */
#define XKS_EINVAL 22
#define XKS_EBADF 9
#define XKS_EMFILE 24
#define XKS_ENOTCONN 107
#define XKS_ECONNREFUSED 111
#define XKS_EADDRINUSE 98
#define XKS_EIO 5
#define XKS_ENOTSUP 95
#define XKS_EPIPE 32
#define XKS_ETIMEDOUT 110
#define XKS_EAGAIN 11
#define XKS_EWOULDBLOCK XKS_EAGAIN
#define XKS_EINPROGRESS 115
#define XKS_EALREADY 114
#define XKS_EISCONN 106
#define XKS_ENOPROTOOPT 92
#define XKS_ESOCKTNOSUPPORT 94
#define XKS_POLLIN 0x0001
#define XKS_POLLOUT 0x0004
#define XKS_POLLERR 0x0008
#define XKS_POLLHUP 0x0010
#define XKS_POLLNVAL 0x0020
#define XKS_MAXPOLL 64
#define XKS_FD_SETSIZE 256
#define XKS_SOL_SOCKET 1
#define XKS_SO_ERROR 4
#define XKS_SO_TYPE 3
#define XKS_SO_RCVBUF 8
#define XKS_SO_SNDBUF 7
#define XKS_SO_RCVTIMEO 20 /* milliseconds in this experimental ABI */
#define XKS_IPPROTO_TCP_LVL 6
#define XKS_TCP_NODELAY 1
#define XKS_F_GETFL 3
#define XKS_F_SETFL 4
#define XKS_O_NONBLOCK 0x0004
#define XKS_FIONBIO 0x8004667eU
#define XKS_FIONREAD 0x4004667fU
#define XKS_SHUT_RD 0
#define XKS_SHUT_WR 1
#define XKS_SHUT_RDWR 2
/* All wire words are 32-bit, native-endian. Fixed-size fields are intentional. */
typedef struct {
 unsigned int magic,cmd,fd,port,addr,len;
 unsigned char data[XKS_CHUNK];
} XksReq;
typedef struct {
 unsigned int magic;
 int status;
 unsigned int len;
 unsigned char data[XKS_CHUNK];
} XksRep;
typedef struct {
 int fd;
 unsigned short events,revents;
} XksPollFd;
typedef struct {
 unsigned int addr,port; /* sockaddr address bytes, host-order port */
} XksName;
typedef struct {unsigned int bits[XKS_FD_SETSIZE/32];} xks_fd_set;
struct xks_timeval {long tv_sec,tv_usec;};
struct xks_in_addr {unsigned int s_addr;};
struct xks_sockaddr_in {
 unsigned short sin_family,sin_port;
 struct xks_in_addr sin_addr;
 unsigned char sin_zero[8];
};
extern int xks_errno;
unsigned short xks_htons(unsigned short n);
unsigned int xks_inet_addr(const char *str);
int xks_socket(int family,int type,int protocol);
int xks_bind(int fd,const struct xks_sockaddr_in *addr,int addrlen);
int xks_listen(int fd,int backlog);
int xks_accept(int fd,struct xks_sockaddr_in *addr,int *addrlen);
int xks_connect(int fd,const struct xks_sockaddr_in *addr,int addrlen);
int xks_send(int fd,const void *buf,int len,int flags);
int xks_recv(int fd,void *buf,int len,int flags);
int xks_close(int fd);
int xks_fcntl(int fd,int cmd,int val);
int xks_ioctl(int fd,unsigned int command,int *arg);
int xks_poll(XksPollFd *fds,int nfds,int timeout_ms);
void xks_fd_zero(xks_fd_set *s);
void xks_fd_setbit(int fd,xks_fd_set *s);
void xks_fd_clrbit(int fd,xks_fd_set *s);
int xks_fd_isset(int fd,const xks_fd_set *s);
int xks_select(int nfds,xks_fd_set *rd,xks_fd_set *wr,xks_fd_set *ex,
 const struct xks_timeval *tv);
int xks_getsockopt(int fd,int level,int opt,int *val,int *len);
int xks_setsockopt(int fd,int level,int opt,const int *val,int len);
int xks_getsockname(int fd,struct xks_sockaddr_in *addr,int *len);
int xks_getpeername(int fd,struct xks_sockaddr_in *addr,int *len);
int xks_shutdown(int fd,int how);
int xks_ping(const char *ip,unsigned int *rtt_ms);
int xks_resolve(const char *name,unsigned char *addresses,int max_addresses);
/* Source aliases are opt-in; never collide with IBM TCP/IP by default. */
#ifdef XKS_BSD_NAMES
#define AF_INET XKS_AF_INET
#define SOCK_STREAM XKS_SOCK_STREAM
#define IPPROTO_TCP XKS_IPPROTO_TCP
#define sockaddr_in xks_sockaddr_in
#define socket xks_socket
#define bind xks_bind
#define listen xks_listen
#define accept xks_accept
#define connect xks_connect
#define send xks_send
#define recv xks_recv
#define closesocket xks_close
#define soclose xks_close
#define fcntl xks_fcntl
#define ioctl xks_ioctl
#define poll xks_poll
#define fd_set xks_fd_set
#define FD_SETSIZE XKS_FD_SETSIZE
#define timeval xks_timeval
#define getsockopt xks_getsockopt
#define setsockopt xks_setsockopt
#define getsockname xks_getsockname
#define getpeername xks_getpeername
#define shutdown xks_shutdown
#define select xks_select
#define FD_ZERO(s) xks_fd_zero(s)
#define FD_SET(f,s) xks_fd_setbit((f),(s))
#define FD_CLR(f,s) xks_fd_clrbit((f),(s))
#define FD_ISSET(f,s) xks_fd_isset((f),(s))
#endif
#endif
