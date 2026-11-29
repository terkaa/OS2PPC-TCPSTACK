# Full-protocol link audit — not yet a functioning TCP/IP stack

All 29 original protocol `.C` modules compile to host object files using the Stage 8 native ABI and headers. Attempting to link all those objects into XKNATIVE produces unresolved symbols. The important missing components are:

- Original platform-independent utilities: `netMaskFind`, `netMaskIsBroadcast`, `netMaskSubnetsEqual`, `netMaskNetsEqual`, `netMaskDefault`, `netMaskIsMulticast` (from `pi/netmask.c`), `str2ipHost`, `str2mac48bitHost`, `ipHostStr`, `mac48bitHostStr` (host-string conversion utilities), `initSessionCollector` (`pi/sessn_gc.c`), `ocsum`, `inCkSum` (`pi/ocsum.c`).
- Working synchronization: `semInit`, `semWait`, `semSignal`, required by ARP, ICMP, and TCP. Stage 8's cooperative bootstrap semaphore is not a blocking multithreaded implementation.
- UDP header store/load: `udpHdrStore`, `udpHdrLoad`. The copy in `mach3/inkernel/udp_hdr.c` ends with literal `ERROR`, so it cannot simply be added without source review.
- Static/default IP configuration: `IP_LOCAL_BCAST`, host/interface state and port/route initialization.

To **run** the protocol graph, the native test executable still needs real `XObj` creation and dependency binding for `eth -> arp/vnet -> ip -> icmp/udp/tcp`, compatible ROM/protocol number tables, a packet dispatcher, and real timers. The `PROTO.MAK` target deliberately only creates object files. Do not add these objects to the Stage 8 executable's link line and assume they are initialized.

Host compilation is not evidence of correctness of TCP's bit-field layouts on PPC; check MetaWare's actual layout and the source's endianness branches before running traffic.
