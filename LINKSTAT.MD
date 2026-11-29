# Stage 10 link and initialization audit

- Original protocol C files: 29 from ARP, VNET, IP, ICMP, UDP and TCP; all linked into one host ELF executable.
- Original additional Arizona modules: `pi/netmask.c`, `pi/hoststr.c`, `pi/sessn_gc.c`, `pi/ocsum.c`, `pi/romopt.c`, and generated Mach 3 `udp_hdr.c` (trailing `ERROR` sentinel removed).
- `FULL.MAK`: PowerPC MetaWare compile and link target (not executed here).
- Host linker: complete link successful, no missing original-protocol symbols.
- Offline existing native UPI/Ethernet diagnostics: passed.
- `--proto`: real Arizona `udp_init`, `tcp_init`, `icmp_init` successful against synthetic IP service.
- NOT yet initialized: original ARP, vnet and IPv4 stack. The original ARP initializer loops on RARP when it cannot obtain its host IP; do not call it without configuring an IP-address source.
- NOT implemented: real blocking semaphores, wall-clock timer driver, complete protocol-number table and full TCP synthetic handshake.
- Ethernet hardware access remains behind the unchanged opt-in `--lanio` interface.
- `XKSEM.C` is fail-fast test-only code. It does not implement Mach or OS/2 scheduling.
- Runtime assertions of original protocol code require valid interface state; do not connect real network traffic with current implementation.
