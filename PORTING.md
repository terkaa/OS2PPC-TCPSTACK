# Native-protocol integration status

- Stage 8 x-kernel native UPI, Msg, idmap, Ethernet and LANIO code remains unchanged.
- Original x-kernel ARP: 3 C files; VNET: 2; IPv4: 9; ICMP: 2; UDP: 2; TCP: 11.
- This package adds the **real source files and an object compilation target**, not a linked or initialized protocol graph.
- `TCP/TCPINT.H`: original source has OS-specific address and errno declarations. Under `XK_OS2PPC` we define `xk_u_int32` (unsigned 32-bit), define `struct in_addr` identically to its XKMACHKERNEL branch, and include `<errno.h>` instead of `<sys/errno.h>`. No changes to TCP algorithms.
- Other protocol C files are the original Arizona distribution files, renamed uppercase for OS/2. All shared protocol headers are available in `INC/` and local ones in their protocol directories.
- `PROTO.MAK` uses include paths and unique output object names; no two files in the same directory collide under case-insensitive comparison.
- Before link: protocol graph configuration/initialization; missing x-kernel platform service implementations (host table, routing, ROM options, GC); timers/real clock/threads; lower LANIO driver configuration; MAC/IP data; and runtime test harness must be connected.
- IMPORTANT: the byte-order conditional for OS/2 PPC in original TCP is not yet validated for this toolchain; verify headers and bit-field packing before sending live packets.
