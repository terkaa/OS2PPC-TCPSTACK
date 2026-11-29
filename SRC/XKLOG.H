#ifndef XKLOG_H
#define XKLOG_H
/* Optional text-file tee.  Keep console visible and interactive. */
int xk_log_open(const char *path);
/* Native daemon console verbosity: diagnostics remain in --debug file. */
void xk_log_native_quiet(int quiet);
void xk_log_set_verbose(int enabled);
void xk_log_close(void);
int xk_log_printf(const char *fmt,...);
int xk_log_puts(const char *line);
#if (defined(XK_LOG_NATIVE) || defined(XK_LOG_CLIENT)) && !defined(XK_LOG_IMPL)
#define printf xk_log_printf
#define puts xk_log_puts
#endif
#endif
