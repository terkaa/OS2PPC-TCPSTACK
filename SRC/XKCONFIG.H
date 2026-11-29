#ifndef XKCONFIG_H
#define XKCONFIG_H
/* Stage 16 bounded configuration, C89/MetaWare-compatible. */
typedef struct {
 char device[32];
 char address[20];
 char netmask[20];
 char route[20];
 char dns[20];
 char hostname[64];
 char mac[20];
 int has_mac;
} XKConfig;
int xk_config_load(const char *filename, XKConfig *cfg);
int xk_config_validate_ipv4(const char *value);
void xk_config_print(const XKConfig *cfg);
#endif
