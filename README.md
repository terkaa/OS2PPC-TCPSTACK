# OS2PPC-TCPSTACK

An experimental native IPv4 networking stack for **IBM OS/2 Warp PowerPC**, developed and tested on the Motorola PowerStack (Blackhawk). The project provides TCP/IP networking and a socket service without requiring IBM's original TCP/IP runtime.

## Origin

The protocol implementation is derived from **x-kernel 3.2**, developed at the University of Arizona. This port adapts the original protocol framework to the native OS/2 PowerPC environment, including its LAN driver RPC interface, threads, synchronization, timers and interprocess communication.

- [Original x-kernel 3.2 source archive](https://ftp.lip6.fr/pub/distributed_systems/xkernel/xkernel.v3.2.tar.gz)
- [x-kernel programmer's manual](https://www2.cs.arizona.edu/projects/xkernel/www/manual/section3_2.html)
- [Companion DEC21040 Ethernet driver](https://github.com/terkaa/OS2PPC-DECTULIP)

## Architecture

```text
FTPCLI / PING / NSQUERY / applications
                 |
            XKSOCK API
                 |
          OS/2 named pipe
            \PIPE\XKSOCK
                 |
          TCPSTACK service
                 |
      TCP / UDP / ICMP / IPv4 / ARP
                 |
      x-kernel Ethernet / LAN RPC
                 |
       Native OS/2 PPC LAN driver
                 |
           Ethernet hardware
```

The client-side socket interface is implemented in `SRC/XKSOCK.C` and `SRC/XKSOCK.H`. The server in `SRC/XKSRV.C` dispatches requests to the protocol stack. Ethernet reception uses native driver callbacks; transmission uses the OS/2 PPC LAN RPC interface.

## Features and test status

- Static IPv4 configuration, subnet mask, gateway and DNS server.
- ARP, IPv4, ICMP, UDP and TCP support in the complete development version.
- Socket operations through the local named-pipe service, including TCP streams, polling and non-blocking operations.
- Passive-mode FTP client, ICMP ping and DNS A-record lookup utilities.
- Console diagnostics and optional diagnostic log files.
- Networking support for the separate Mozilla M7 OS/2 PowerPC port through XKSOCK.

The development baseline XK47FOC has been tested on the PowerStack with the companion DEC112 interrupt-driven Ethernet driver. Ping, FTP transfers and DNS resolution have been demonstrated during development. Occasional connection failures have been observed; long-term stability is still under evaluation. This is a historical-platform development project, not a production or security-hardened TCP/IP stack.

The current socket service uses 1,024-byte pipe records and a 4 KiB TCP receive window. It is not a drop-in binary replacement for IBM's socket DLLs.

## Requirements and build

- IBM OS/2 Warp PowerPC and a working native LAN driver (DEC112 is the tested DEC21040 baseline).
- MetaWare High C/C++ PowerPC toolchain (`HCOPPC`), OS/2 PPC development headers and import libraries, and NMAKE.
- Preserve the original directory structure and DOS 8.3 source filenames.

**Source upload status:** The current repository contains the native adaptation, headers, ARP, ICMP and IP sources. The original TCP, UDP and VNET source directories and the complete native threaded build makefile are not yet present. The included `SRC/XKNATIVE.MAK` is an earlier standalone build configuration, not the complete XK47FOC service/client build. Use the complete development distribution until those missing files have been uploaded. A clean native build from this checkout has not yet been verified.

## Network configuration

Create a file named `NETWORK.CNF` in the directory from which TCPSTACK is launched. Example values below are illustrative; replace them with the actual network configuration and adapter MAC address.

```ini
device=et0
address=192.168.1.50
netmask=255.255.255.0
route=192.168.1.1
dns=192.168.1.1
mac=001122334455
```

The MAC address can be entered as 12 hexadecimal digits. Set an explicit MAC address if automatic detection is unavailable. Use an unused IPv4 address on your local network.

## Running

With the complete native executables built and the LAN driver installed, start the service in its own OS/2 command session:

```cmd
TCPSTACK --lanio --config NETWORK.CNF
```

For diagnostics:

```cmd
TCPSTACK --lanio --config NETWORK.CNF --verbose --debug TCP.LOG
```

In another session, run the clients (the FTP client source is `SRC/FTPCLI.C`):

```cmd
PING 192.168.1.1 -n 4
NSQUERY example.com
FTPCLI 192.168.1.10
```

FTPCLI accepts a numeric IPv4 server address and optional port (default 21). It supports interactive file transfers; use `help` at the client prompt. FTP transfers credentials and data without encryption: use it only on trusted networks. Stop the TCPSTACK service using its native shutdown mechanism before restarting it.

## Source layout

| Directory / file | Purpose |
| --- | --- |
| `SRC/` | OS/2 native adaptation, Ethernet RPC bridge, socket client/server and utilities |
| `INC/` | Original x-kernel protocol headers |
| `ARP/`, `ICMP/`, `IP/` | Original protocol implementations with platform adaptations |
| `SRC/XKNETTH.C` | Main service and protocol startup |
| `SRC/XKCONFIG.C` | NETWORK.CNF parser |
| `SRC/XKLANRX.C`, `SRC/LANRPC.C` | Native LAN interface |
| `SRC/XKSOCK.C`, `SRC/XKSRV.C` | Socket API and named-pipe server |

## Copyright and licensing

Original x-kernel source files retain their Arizona Board of Regents copyright notices and applicable upstream terms. The original distribution is the reference for those terms. This repository does not assign a new license to third-party code. Refer to the individual source headers and original distribution before redistribution or reuse.
