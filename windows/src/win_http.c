#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include "win_http.h"

#include <windows.h>
#include <winhttp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_1
#define WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_1 0x00000200
#endif
#ifndef WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2
#define WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 0x00000800
#endif

static void utf8_to_wide(const char *src, wchar_t *dst, int dst_chars) {
    if (!src || !dst || dst_chars <= 0) return;
    MultiByteToWideChar(CP_UTF8, 0, src, -1, dst, dst_chars);
    dst[dst_chars - 1] = L'\0';
}

char *win_http_get(const char *host, const char *path_utf8, size_t *out_len, char *err_buf, size_t err_cap) {
    if (out_len) *out_len = 0;
    if (err_buf && err_cap > 0) err_buf[0] = '\0';

    wchar_t whost[256];
    wchar_t wpath[1024];
    utf8_to_wide(host, whost, 256);
    utf8_to_wide(path_utf8, wpath, 1024);

    /* WINHTTP_ACCESS_TYPE_DEFAULT_PROXY works cleanly on Windows 7 SP1 through Windows 11 */
    HINTERNET hSession = WinHttpOpen(
        L"IEMAlertMonitor/1.0 (Windows)",
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        WINHTTP_NO_PROXY_NAME,
        WINHTTP_NO_PROXY_BYPASS,
        0
    );
    if (!hSession) {
        if (err_buf) snprintf(err_buf, err_cap, "WinHttpOpen failed (%lu)", GetLastError());
        return NULL;
    }

    /* Explicitly enable TLS 1.2 on Windows 7 SP1 (requires KB3140245 if unpatched) */
    DWORD protocols = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 |
                      WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_1 |
                      WINHTTP_FLAG_SECURE_PROTOCOL_TLS1;
    if (!WinHttpSetOption(hSession, WINHTTP_OPTION_SECURE_PROTOCOLS, &protocols, sizeof(protocols))) {
        DWORD fallback = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2;
        WinHttpSetOption(hSession, WINHTTP_OPTION_SECURE_PROTOCOLS, &fallback, sizeof(fallback));
    }

    WinHttpSetTimeouts(hSession, 8000, 10000, 12000, 15000);

    HINTERNET hConnect = WinHttpConnect(hSession, whost, INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!hConnect) {
        if (err_buf) snprintf(err_buf, err_cap, "WinHttpConnect failed (%lu)", GetLastError());
        WinHttpCloseHandle(hSession);
        return NULL;
    }

    HINTERNET hRequest = WinHttpOpenRequest(
        hConnect,
        L"GET",
        wpath,
        NULL,
        WINHTTP_NO_REFERER,
        WINHTTP_DEFAULT_ACCEPT_TYPES,
        WINHTTP_FLAG_SECURE
    );
    if (!hRequest) {
        if (err_buf) snprintf(err_buf, err_cap, "WinHttpOpenRequest failed (%lu)", GetLastError());
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return NULL;
    }

    BOOL ok = WinHttpSendRequest(
        hRequest,
        L"Accept-Encoding: identity\r\nAccept: application/json, text/plain, */*\r\n",
        (DWORD)-1L,
        WINHTTP_NO_REQUEST_DATA,
        0,
        0,
        0
    );
    if (ok) ok = WinHttpReceiveResponse(hRequest, NULL);
    if (!ok) {
        DWORD le = GetLastError();
        if (err_buf) {
            if (le == ERROR_WINHTTP_SECURE_FAILURE) {
                snprintf(err_buf, err_cap, "TLS error (%lu). On Windows 7 SP1, install KB3140245 for TLS 1.2.", le);
            } else {
                snprintf(err_buf, err_cap, "HTTP request failed (%lu)", le);
            }
        }
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return NULL;
    }

    DWORD status = 0, status_sz = sizeof(status);
    WinHttpQueryHeaders(
        hRequest,
        WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
        WINHTTP_HEADER_NAME_BY_INDEX,
        &status,
        &status_sz,
        WINHTTP_NO_HEADER_INDEX
    );
    if (status < 200 || status >= 300) {
        if (err_buf) snprintf(err_buf, err_cap, "HTTP status %lu", status);
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return NULL;
    }

    size_t cap = 65536, len = 0;
    char *buf = (char *)malloc(cap);
    if (!buf) {
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return NULL;
    }

    for (;;) {
        DWORD avail = 0;
        if (!WinHttpQueryDataAvailable(hRequest, &avail)) break;
        if (avail == 0) break;
        if (len + avail + 1 > cap) {
            size_t ncap = cap * 2;
            while (ncap < len + avail + 1) ncap *= 2;
            if (ncap > 32 * 1024 * 1024) break; /* 32 MB safety cap */
            char *nb = (char *)realloc(buf, ncap);
            if (!nb) break;
            buf = nb;
            cap = ncap;
        }
        DWORD read_bytes = 0;
        if (!WinHttpReadData(hRequest, buf + len, avail, &read_bytes)) break;
        len += read_bytes;
    }
    buf[len] = '\0';

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);
    if (out_len) *out_len = len;
    return buf;
}
