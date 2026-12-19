#ifndef IEM_WIN_HTTP_H
#define IEM_WIN_HTTP_H

#include <stddef.h>

/*
 * Fetches HTTPS URL body via WinHTTP with explicit TLS 1.2 support for Windows 7 SP1+.
 * Caller must free() returned NUL-terminated buffer. Returns NULL on error (fills err_buf).
 */
char *win_http_get(const char *host, const char *path_utf8, size_t *out_len, char *err_buf, size_t err_cap);

#endif
