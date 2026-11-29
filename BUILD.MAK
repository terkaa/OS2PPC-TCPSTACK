# Convenience build for OS/2 PowerPC programs.
all:
	NMAKE /F THREAD.MAK
	NMAKE /F FTP.MAK
	NMAKE /F PING.MAK
	NMAKE /F SOCK.MAK
