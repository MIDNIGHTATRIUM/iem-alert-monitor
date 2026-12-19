#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlobj.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "../res/resource.h"
#include "core.h"
#include "json_mini.h"
#include "win_audio.h"
#include "win_http.h"

#ifdef _MSC_VER
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "ole32.lib")
#endif

#ifndef NIIF_RESPECT_QUIET_TIME
#define NIIF_RESPECT_QUIET_TIME 0x00000080
#endif

#define WM_APP_TRAY         (WM_APP + 1)
#define WM_APP_NEW_ALERT    (WM_APP + 2)
#define WM_APP_STATE        (WM_APP + 3)
#define WM_APP_URGENT_POPUP (WM_APP + 4)
#define WM_APP_CATALOG_DONE (WM_APP + 5)
#define WM_APP_NWSTEXT_DONE (WM_APP + 6)
#define WM_APP_SHOW_SELF    (WM_APP + 7)

#define TRAY_ICON_ID        1
#define TIMER_UI_TICK       1
#define MAX_HISTORY_MEM     500

/* Control IDs */
enum {
    IDC_HDR_STATUS = 1001,
    IDC_HDR_ENTH,
    IDC_HDR_REFRESH,
    IDC_HDR_PAUSE,
    IDC_HDR_STOP_ALARM,
    IDC_TABS,

    /* Alerts Tab */
    IDC_AL_ACTIVE_LBL = 1101,
    IDC_AL_FLT_ALL,
    IDC_AL_FLT_COUNTY,
    IDC_AL_FLT_URGENT,
    IDC_AL_FLT_NOTIF,
    IDC_AL_SEARCH,
    IDC_AL_LIST,
    IDC_AL_VIEW_BTN,
    IDC_AL_CLEAR_BTN,

    /* Areas Tab */
    IDC_AR_PRIMARY_LBL = 1201,
    IDC_AR_PICK_PRIMARY,
    IDC_AR_CLEAR_PRIMARY,
    IDC_AR_AUTOLINK_ZONE,
    IDC_AR_SCOPE_LBL,
    IDC_AR_SCOPE_COMBO,
    IDC_AR_WFO_LIST,
    IDC_AR_WFO_ADD,
    IDC_AR_WFO_RM,
    IDC_AR_CAT_LBL,
    IDC_AR_CAT_REFRESH,
    IDC_AR_ENTH_LBL,
    IDC_AR_EXTRA_LIST,
    IDC_AR_EXTRA_ADD_C,
    IDC_AR_EXTRA_ADD_Z,
    IDC_AR_EXTRA_RM,
    IDC_AR_NAT_SPC,
    IDC_AR_NAT_WPC,
    IDC_AR_NAT_NHC,
    IDC_AR_NAT_BOTSTALK,
    IDC_AR_NAT_STATEFLT,

    /* Products Tab */
    IDC_PR_SIMPLE_BASE = 1300, /* +0..10 */
    IDC_PR_ENTH_HINT = 1320,
    IDC_PR_ENTH_LIST,
    IDC_PR_ENTH_TOGGLE,
    IDC_PR_ENTH_PRIO,
    IDC_PR_ENTH_SCOPE,
    IDC_PR_ENTH_PRESET_SEV,
    IDC_PR_ENTH_PRESET_DEF,
    IDC_PR_VTEC_BASE = 1340, /* +0..9 */
    IDC_PR_ESC_EMERG = 1360,
    IDC_PR_ESC_PDS,
    IDC_PR_ESC_OBS,
    IDC_PR_ESC_DESTR,
    IDC_PR_ESC_CONS,
    IDC_PR_ESC_WIND,
    IDC_PR_ESC_HAIL,
    IDC_PR_SVR_GATE,
    IDC_PR_ASOS_MIN,
    IDC_PR_ALLOW_EDIT,
    IDC_PR_BLOCK_EDIT,
    IDC_PR_SAVE_ENTH,

    /* Audio & App Tab */
    IDC_AU_NOTIF_EN = 1401,
    IDC_AU_BYPASS_DND,
    IDC_AU_POPUP_URGENT,
    IDC_AU_SHOW_VTEC,
    IDC_AU_NORM_EN,
    IDC_AU_NORM_VOL,
    IDC_AU_NORM_TEST,
    IDC_AU_WATCH_EN,
    IDC_AU_WATCH_VOL,
    IDC_AU_WATCH_TEST,
    IDC_AU_URG_EN,
    IDC_AU_URG_VOL,
    IDC_AU_URG_STYLE,
    IDC_AU_URG_REPEATS,
    IDC_AU_URG_TEST,
    IDC_AU_STOP_BTN,
    IDC_AU_SIM_NORM,
    IDC_AU_SIM_WATCH,
    IDC_AU_SIM_TOR,
    IDC_AU_SIM_EMERG,
    IDC_AU_SIM_SVR,
    IDC_AU_CLOSE_TRAY,
    IDC_AU_AUTOSTART,
    IDC_AU_POLL_SEC,
    IDC_AU_SBW_EN,
    IDC_AU_RAW_EN,
    IDC_AU_DEDUPE_SEC,
    IDC_AU_QH_EN,
    IDC_AU_QH_START,
    IDC_AU_QH_END,
    IDC_AU_QH_URG,
    IDC_AU_WAV_URG_BTN,
    IDC_AU_WAV_CLR_BTN,
    IDC_AU_EXPORT_JSON,
    IDC_AU_EXPORT_CSV,
    IDC_AU_SAVE_ADV,

    /* Tray Menu */
    IDM_OPEN = 2001,
    IDM_REFRESH,
    IDM_STOP_ALARM,
    IDM_PAUSE,
    IDM_ENTH,
    IDM_TEST_NORM,
    IDM_TEST_URG,
    IDM_QUIT,

    /* Dialog Controls */
    IDC_DLG_SEARCH = 3001,
    IDC_DLG_LIST,
    IDC_DLG_OK,
    IDC_DLG_CANCEL,
    IDC_DET_TEXT,
    IDC_DET_OPEN_WEB,
    IDC_DET_FETCH_RAW,
    IDC_POP_ACK,
    IDC_POP_VIEW
};

/* Global State */
static HINSTANCE g_hInst = NULL;
static HWND g_hMain = NULL;
static HFONT g_hFont = NULL;
static HFONT g_hBold = NULL;
static HFONT g_hTitle = NULL;
static HFONT g_hMono = NULL;
static HICON g_icons[4]; /* 0=normal,1=advisory,2=urgent,3=paused */
static UINT g_wmTaskbarCreated = 0;
static int g_tray_added = 0;
static int g_quitting = 0;
static int g_cur_tab = 0;
static int g_alert_filter = 0; /* 0=all,1=county,2=urgent,3=notified */

static CRITICAL_SECTION g_lock;
static AppConfig g_cfg;
static Catalog g_cat;
static AlertRecord g_history[MAX_HISTORY_MEM];
static int g_history_count = 0;
static SbwEntry g_sbws[128];
static int g_sbw_count = 0;
static char g_status_text[160] = "Starting...";
static char g_last_error[160] = "";
static char g_seeded_names[MAX_ROOM_SEQS][16];
static int g_seeded_count = 0;
static HANDLE g_poll_event = NULL;
static HANDLE g_poll_thread = NULL;

static wchar_t g_data_dir[MAX_PATH];
static wchar_t g_cfg_path[MAX_PATH];
static wchar_t g_cat_wfo_path[MAX_PATH];
static wchar_t g_cat_ugc_path[MAX_PATH];

/* Tab control groups for clean show/hide */
static HWND g_tab_ctrl = NULL;
static HWND g_hdr_status = NULL, g_hdr_enth = NULL, g_hdr_pause = NULL, g_hdr_stop = NULL;
static HWND g_page_alerts[12];  static int g_page_alerts_n = 0;
static HWND g_page_areas_s[16]; static int g_page_areas_s_n = 0;
static HWND g_page_areas_e[12]; static int g_page_areas_e_n = 0;
static HWND g_page_prod_s[16];  static int g_page_prod_s_n = 0;
static HWND g_page_prod_e[32];  static int g_page_prod_e_n = 0;
static HWND g_page_audio_s[26]; static int g_page_audio_s_n = 0;
static HWND g_page_audio_e[20]; static int g_page_audio_e_n = 0;

/* Key dynamic HWNDs */
static HWND g_al_active = NULL, g_al_search = NULL, g_al_list = NULL;
static HWND g_ar_primary = NULL, g_ar_autozone = NULL, g_ar_scope = NULL, g_ar_wfo_list = NULL, g_ar_cat_lbl = NULL, g_ar_extra_list = NULL;
static HWND g_ar_nat[5];
static HWND g_pr_simple[MAX_SIMPLE_GROUPS], g_pr_enth_list = NULL, g_pr_enth_prio = NULL, g_pr_enth_scope = NULL;
static HWND g_pr_vtec[MAX_VTEC_ACTIONS], g_pr_allow = NULL, g_pr_block = NULL;
static HWND g_pr_esc_wind = NULL, g_pr_esc_hail = NULL, g_pr_asos_min = NULL;
static HWND g_au_norm_vol = NULL, g_au_watch_vol = NULL, g_au_urg_vol = NULL, g_au_urg_style = NULL, g_au_urg_rep = NULL;
static HWND g_au_poll = NULL, g_au_dedupe = NULL, g_au_qh_s = NULL, g_au_qh_e = NULL;

static void u8_to_w(const char *src, wchar_t *dst, int cap) {
    if (!dst || cap <= 0) return;
    if (!src) { dst[0] = L'\0'; return; }
    MultiByteToWideChar(CP_UTF8, 0, src, -1, dst, cap);
    dst[cap - 1] = L'\0';
}

static void w_to_u8(const wchar_t *src, char *dst, int cap) {
    if (!dst || cap <= 0) return;
    if (!src) { dst[0] = '\0'; return; }
    WideCharToMultiByte(CP_UTF8, 0, src, -1, dst, cap, NULL, NULL);
    dst[cap - 1] = '\0';
}

static char *read_file_all(const wchar_t *path, size_t *out_len) {
    if (out_len) *out_len = 0;
    HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return NULL;
    DWORD sz = GetFileSize(h, NULL);
    if (sz == INVALID_FILE_SIZE || sz > 32 * 1024 * 1024) { CloseHandle(h); return NULL; }
    char *buf = (char *)malloc((size_t)sz + 1);
    if (!buf) { CloseHandle(h); return NULL; }
    DWORD rd = 0;
    ReadFile(h, buf, sz, &rd, NULL);
    buf[rd] = '\0';
    CloseHandle(h);
    if (out_len) *out_len = rd;
    return buf;
}

static void write_file_all(const wchar_t *path, const char *data, size_t len) {
    HANDLE h = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return;
    DWORD wr = 0;
    WriteFile(h, data, (DWORD)len, &wr, NULL);
    CloseHandle(h);
}

static void init_paths(void) {
    wchar_t appdata[MAX_PATH] = {0};
    SHGetFolderPathW(NULL, CSIDL_APPDATA, NULL, 0, appdata);
    swprintf(g_data_dir, MAX_PATH, L"%ls\\IEMAlertMonitor", appdata);
    CreateDirectoryW(g_data_dir, NULL);
    swprintf(g_cfg_path, MAX_PATH, L"%ls\\config.json", g_data_dir);
    swprintf(g_cat_wfo_path, MAX_PATH, L"%ls\\wfos.geojson", g_data_dir);
    swprintf(g_cat_ugc_path, MAX_PATH, L"%ls\\ugcs.json", g_data_dir);
}

static void save_config(void) {
    char *js = NULL;
    EnterCriticalSection(&g_lock);
    js = config_to_json(&g_cfg);
    LeaveCriticalSection(&g_lock);
    if (js) {
        write_file_all(g_cfg_path, js, strlen(js));
        free(js);
    }
}

static void sync_autostart_reg(int enabled) {
    HKEY hk = NULL;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_SET_VALUE, &hk) == ERROR_SUCCESS) {
        if (enabled) {
            wchar_t exe[MAX_PATH], val[MAX_PATH + 32];
            GetModuleFileNameW(NULL, exe, MAX_PATH);
            swprintf(val, MAX_PATH + 32, L"\"%ls\" --background", exe);
            RegSetValueExW(hk, L"IEMAlertMonitor", 0, REG_SZ, (const BYTE *)val, (DWORD)((wcslen(val) + 1) * sizeof(wchar_t)));
        } else {
            RegDeleteValueW(hk, L"IEMAlertMonitor");
        }
        RegCloseKey(hk);
    }
}

static int is_room_seeded(const char *room) {
    int i;
    for (i = 0; i < g_seeded_count; i++) {
        if (_stricmp(g_seeded_names[i], room) == 0) return 1;
    }
    return 0;
}

static void mark_room_seeded(const char *room) {
    if (is_room_seeded(room) || g_seeded_count >= MAX_ROOM_SEQS) return;
    strncpy(g_seeded_names[g_seeded_count], room, 15);
    g_seeded_names[g_seeded_count][15] = '\0';
    g_seeded_count++;
}

static void push_history(const AlertRecord *a) {
    int i;
    EnterCriticalSection(&g_lock);
    for (i = 0; i < g_history_count; i++) {
        if (strcmp(g_history[i].uid, a->uid) == 0) {
            LeaveCriticalSection(&g_lock);
            return;
        }
    }
    if (g_history_count >= MAX_HISTORY_MEM) {
        memmove(&g_history[1], &g_history[0], (MAX_HISTORY_MEM - 1) * sizeof(AlertRecord));
        g_history[0] = *a;
    } else {
        memmove(&g_history[1], &g_history[0], (size_t)g_history_count * sizeof(AlertRecord));
        g_history[0] = *a;
        g_history_count++;
    }
    LeaveCriticalSection(&g_lock);
}

static int lookup_sbw_for_alert(const AlertRecord *a, SbwEntry *out) {
    int i, found = 0;
    EnterCriticalSection(&g_lock);
    for (i = 0; i < g_sbw_count; i++) {
        if (_stricmp(g_sbws[i].wfo, a->wfo) == 0 &&
            _stricmp(g_sbws[i].phenomena, a->phenomena) == 0 &&
            _stricmp(g_sbws[i].significance, a->significance) == 0 &&
            g_sbws[i].eventid == a->eventid) {
            *out = g_sbws[i];
            found = 1;
            break;
        }
    }
    LeaveCriticalSection(&g_lock);
    return found;
}

static void parse_sbw_geojson(const char *json_text, size_t len) {
    JsonValue *root = json_parse(json_text, len);
    const JsonValue *feats = json_obj_get(root, "features");
    if (!feats || feats->type != JSON_ARRAY) {
        json_free(root);
        return;
    }
    EnterCriticalSection(&g_lock);
    g_sbw_count = 0;
    for (size_t i = 0; i < feats->u.arr.count && g_sbw_count < 128; i++) {
        const JsonValue *p = json_obj_get(feats->u.arr.items[i], "properties");
        if (!p) continue;
        const char *wfo = json_get_str(p, "wfo", "");
        if (!config_has_wfo(&g_cfg, wfo)) continue;
        SbwEntry *e = &g_sbws[g_sbw_count++];
        memset(e, 0, sizeof(*e));
        strncpy(e->wfo, wfo, 7);
        strncpy(e->ps, json_get_str(p, "ps", ""), 63);
        strncpy(e->phenomena, json_get_str(p, "phenomena", ""), 7);
        strncpy(e->significance, json_get_str(p, "significance", ""), 3);
        e->year = json_get_int(p, "year", 0);
        e->eventid = json_get_int(p, "eventid", 0);
        e->is_emergency = json_get_bool(p, "is_emergency", 0);
        e->is_pds = json_get_bool(p, "is_pds", 0);
        e->wind_mph = json_get_int(p, "windtag", 0);
        e->hail_in = json_get_num(p, "hailtag", 0.0);
        strncpy(e->tornado_tag, json_get_str(p, "tornadotag", ""), 31);
        const char *dmg = json_get_str(p, "damagetag", json_get_str(p, "floodtag_damage", ""));
        strncpy(e->damage_threat, dmg, 31);
        strncpy(e->expire_utc, json_get_str(p, "expire_utc", ""), 31);
        strncpy(e->href, json_get_str(p, "href", ""), 255);
    }
    LeaveCriticalSection(&g_lock);
    json_free(root);
}

/* ---- Tray Icon ---- */
static void tray_update(void) {
    if (!g_hMain) return;
    NOTIFYICONDATAW nid;
    memset(&nid, 0, sizeof(nid));
    nid.cbSize = sizeof(nid);
    nid.hWnd = g_hMain;
    nid.uID = TRAY_ICON_ID;
    nid.uFlags = NIF_ICON | NIF_TIP | NIF_MESSAGE;
    nid.uCallbackMessage = WM_APP_TRAY;

    int icon_idx = 0;
    char tip[128];
    EnterCriticalSection(&g_lock);
    if (g_cfg.paused) {
        icon_idx = 3;
        snprintf(tip, sizeof(tip), "IEM Alert Monitor - Paused");
    } else if (!g_cfg.has_primary_county && g_cfg.wfo_count == 0) {
        icon_idx = 0;
        snprintf(tip, sizeof(tip), "IEM Alert Monitor - Setup needed");
    } else {
        int has_urg = 0;
        for (int i = 0; i < g_sbw_count; i++) {
            if ((strcmp(g_sbws[i].phenomena, "TO") == 0 || strcmp(g_sbws[i].phenomena, "SV") == 0 ||
                 strcmp(g_sbws[i].phenomena, "FF") == 0 || strcmp(g_sbws[i].phenomena, "SQ") == 0) &&
                strcmp(g_sbws[i].significance, "W") == 0) {
                has_urg = 1;
                break;
            }
        }
        if (has_urg) icon_idx = 2;
        else if (g_sbw_count > 0) icon_idx = 1;
        else icon_idx = 0;
        snprintf(tip, sizeof(tip), "IEM Alert Monitor - %d active | %s", g_sbw_count, g_status_text);
    }
    LeaveCriticalSection(&g_lock);

    nid.hIcon = g_icons[icon_idx];
    u8_to_w(tip, nid.szTip, 128);
    if (!g_tray_added) {
        Shell_NotifyIconW(NIM_ADD, &nid);
        g_tray_added = 1;
    } else {
        Shell_NotifyIconW(NIM_MODIFY, &nid);
    }
}

static void tray_show_balloon(const AlertRecord *a) {
    if (!g_tray_added || !g_hMain) return;
    NOTIFYICONDATAW nid;
    memset(&nid, 0, sizeof(nid));
    nid.cbSize = sizeof(nid);
    nid.hWnd = g_hMain;
    nid.uID = TRAY_ICON_ID;
    nid.uFlags = NIF_INFO;

    char title_buf[128];
    snprintf(title_buf, sizeof(title_buf), "%s%s",
             a->is_emergency ? "EMERGENCY: " : (a->priority == PRIO_URGENT ? "URGENT: " : ""),
             a->title);
    u8_to_w(title_buf, nid.szInfoTitle, 64);

    char body_buf[512];
    if (g_cfg.show_vtec_in_body && a->vtec_key[0]) {
        snprintf(body_buf, sizeof(body_buf), "%.190s\nVTEC: %s", a->summary, a->vtec_key);
    } else {
        snprintf(body_buf, sizeof(body_buf), "%.240s", a->summary);
    }
    u8_to_w(body_buf, nid.szInfo, 256);

    nid.dwInfoFlags = NIIF_NOSOUND;
    if (a->priority == PRIO_URGENT) {
        nid.dwInfoFlags |= NIIF_ERROR;
        /* Intentionally omit NIIF_RESPECT_QUIET_TIME when bypassing DND/Quiet Hours */
        if (!g_cfg.bypass_dnd) nid.dwInfoFlags |= NIIF_RESPECT_QUIET_TIME;
    } else if (a->priority == PRIO_HIGH) {
        nid.dwInfoFlags |= NIIF_WARNING | NIIF_RESPECT_QUIET_TIME;
    } else {
        nid.dwInfoFlags |= NIIF_INFO | NIIF_RESPECT_QUIET_TIME;
    }
    Shell_NotifyIconW(NIM_MODIFY, &nid);
}

static void tray_remove(void) {
    if (g_tray_added && g_hMain) {
        NOTIFYICONDATAW nid;
        memset(&nid, 0, sizeof(nid));
        nid.cbSize = sizeof(nid);
        nid.hWnd = g_hMain;
        nid.uID = TRAY_ICON_ID;
        Shell_NotifyIconW(NIM_DELETE, &nid);
        g_tray_added = 0;
    }
}

/* ---- Dispatch Notification + Sound + Urgent Popup ---- */
static void dispatch_alert(AlertRecord *a, AlertPriority tier) {
    int paused, notif_en, qh_skip = 0, play_audio = 0, open_popup = 0;
    AppConfig snap;
    EnterCriticalSection(&g_lock);
    snap = g_cfg;
    LeaveCriticalSection(&g_lock);

    paused = snap.paused;
    notif_en = snap.notif_enabled;
    if (paused || !notif_en) return;

    SYSTEMTIME st;
    GetLocalTime(&st);
    if (in_quiet_hours_hm(&snap, st.wHour, st.wMinute)) {
        if (tier != PRIO_URGENT || !snap.quiet_allow_urgent) qh_skip = 1;
    }
    if (qh_skip) return;

    a->priority = tier;
    a->notified = 1;
    play_audio = (tier == PRIO_URGENT && snap.audio_urgent_enabled) ||
                 (tier == PRIO_HIGH && snap.audio_watch_enabled) ||
                 (tier == PRIO_NORMAL && snap.audio_normal_enabled);
    if (play_audio) win_audio_play_tier(tier, a->is_emergency, &snap);
    tray_show_balloon(a);
    open_popup = (tier == PRIO_URGENT && snap.urgent_popup_window);
    if (open_popup && g_hMain) {
        AlertRecord *copy = (AlertRecord *)malloc(sizeof(AlertRecord));
        if (copy) {
            *copy = *a;
            PostMessageW(g_hMain, WM_APP_URGENT_POPUP, 0, (LPARAM)copy);
        }
    }
}

/* ---- Worker Thread: Poll IEM & IEMBot ---- */
static DWORD WINAPI poll_thread_proc(LPVOID _param) {
    (void)_param;
    /* Initial catalog fetch if empty */
    if (g_cat.county_count == 0) {
        char err[160];
        size_t len = 0;
        char *wfo_js = win_http_get("mesonet.agron.iastate.edu", "/geojson/network/WFO.geojson", &len, err, sizeof(err));
        if (wfo_js) {
            write_file_all(g_cat_wfo_path, wfo_js, len);
            EnterCriticalSection(&g_lock);
            catalog_parse_wfos_json(&g_cat, wfo_js, len);
            LeaveCriticalSection(&g_lock);
            free(wfo_js);
        }
        char *ugc_js = win_http_get("mesonet.agron.iastate.edu", "/api/1/nws/ugcs.json", &len, err, sizeof(err));
        if (ugc_js) {
            write_file_all(g_cat_ugc_path, ugc_js, len);
            EnterCriticalSection(&g_lock);
            catalog_parse_ugcs_json(&g_cat, ugc_js, len);
            LeaveCriticalSection(&g_lock);
            free(ugc_js);
        }
        if (g_hMain) PostMessageW(g_hMain, WM_APP_CATALOG_DONE, 1, 0);
    }

    DWORD last_sbw_tick = 0;
    while (!g_quitting) {
        AppConfig snap;
        char rooms[MAX_ROOM_SEQS][16];
        int room_count = 0;
        EnterCriticalSection(&g_lock);
        snap = g_cfg;
        room_count = config_active_rooms(&g_cfg, rooms, MAX_ROOM_SEQS);
        LeaveCriticalSection(&g_lock);

        char err[160] = {0};
        DWORD now_tick = GetTickCount();
        if (snap.enable_sbw_sync && (last_sbw_tick == 0 || (now_tick - last_sbw_tick) >= (DWORD)(snap.sbw_poll_interval_sec * 1000))) {
            size_t slen = 0;
            char *sbw_js = win_http_get("mesonet.agron.iastate.edu", "/geojson/sbw.geojson", &slen, err, sizeof(err));
            if (sbw_js) {
                parse_sbw_geojson(sbw_js, slen);
                free(sbw_js);
                last_sbw_tick = now_tick;
            }
        }

        if (room_count == 0) {
            EnterCriticalSection(&g_lock);
            snprintf(g_status_text, sizeof(g_status_text), "Pick a County or WFO");
            g_last_error[0] = '\0';
            LeaveCriticalSection(&g_lock);
            if (g_hMain) PostMessageW(g_hMain, WM_APP_STATE, 0, 0);
        } else {
            int seq_dirty = 0;
            char first_err[160] = {0};
            for (int r = 0; r < room_count && !g_quitting; r++) {
                long long saved_seq = 0;
                int already_seeded = 0;
                EnterCriticalSection(&g_lock);
                saved_seq = config_get_room_seq(&g_cfg, rooms[r]);
                already_seeded = is_room_seeded(rooms[r]);
                LeaveCriticalSection(&g_lock);

                char path[160];
                snprintf(path, sizeof(path), "/iembot-json/room/%s?seqnum=%lld", rooms[r], saved_seq > 0 ? saved_seq : 0LL);
                size_t mlen = 0;
                char rerr[160] = {0};
                char *js = win_http_get("weather.im", path, &mlen, rerr, sizeof(rerr));
                if (!js) {
                    if (!first_err[0]) snprintf(first_err, sizeof(first_err), "%s: %s", rooms[r], rerr);
                    continue;
                }
                JsonValue *root = json_parse(js, mlen);
                const JsonValue *msgs = json_obj_get(root, "messages");
                if (msgs && msgs->type == JSON_ARRAY) {
                    int seed_only = (saved_seq == 0 && !already_seeded) || (!already_seeded && saved_seq > 0 && msgs->u.arr.count > 15);
                    long long high_seq = saved_seq;
                    for (size_t i = 0; i < msgs->u.arr.count; i++) {
                        const JsonValue *m = msgs->u.arr.items[i];
                        long long seq = (long long)json_get_num(m, "seqnum", 0.0);
                        if (seq > high_seq) high_seq = seq;
                        if (seq > 0 && saved_seq > 0 && seq <= saved_seq) continue;

                        AlertRecord a;
                        parse_iembot_message(
                            rooms[r], seq,
                            json_get_str(m, "ts", ""),
                            json_get_str(m, "product_id", ""),
                            json_get_str(m, "message", ""),
                            &a
                        );
                        a.received_at = (double)time(NULL);
                        SbwEntry sbw;
                        int has_sbw = lookup_sbw_for_alert(&a, &sbw);
                        if (has_sbw) enrich_alert_with_raw_text(&a, "", &sbw);

                        if (!seed_only && snap.auto_fetch_nwstext && a.product_id[0] &&
                            (needs_raw_text_for_area(&a) || _stricmp(a.pil3, "TOR") == 0 ||
                             _stricmp(a.pil3, "SVR") == 0 || _stricmp(a.pil3, "FFW") == 0)) {
                            char tpath[160], terr[96];
                            size_t tlen = 0;
                            snprintf(tpath, sizeof(tpath), "/api/1/nwstext/%s", a.product_id);
                            char *raw = win_http_get("mesonet.agron.iastate.edu", tpath, &tlen, terr, sizeof(terr));
                            if (raw) {
                                enrich_alert_with_raw_text(&a, raw, has_sbw ? &sbw : NULL);
                                free(raw);
                            }
                        }

                        AlertPriority tier = PRIO_SILENT;
                        char reason[128] = {0};
                        int should_notify = 0;
                        EnterCriticalSection(&g_lock);
                        should_notify = evaluate_alert(&a, &g_cfg, &g_cat, &tier, reason, sizeof(reason));
                        LeaveCriticalSection(&g_lock);
                        a.priority = tier;
                        strncpy(a.match_reason, reason, sizeof(a.match_reason) - 1);

                        if (!seed_only && should_notify) {
                            dispatch_alert(&a, tier);
                        }
                        push_history(&a);
                        if (g_hMain) PostMessageW(g_hMain, WM_APP_NEW_ALERT, 0, 0);
                    }
                    if (high_seq > saved_seq) {
                        EnterCriticalSection(&g_lock);
                        config_set_room_seq(&g_cfg, rooms[r], high_seq);
                        LeaveCriticalSection(&g_lock);
                        seq_dirty = 1;
                    }
                }
                EnterCriticalSection(&g_lock);
                mark_room_seeded(rooms[r]);
                LeaveCriticalSection(&g_lock);
                json_free(root);
                free(js);
            }
            if (seq_dirty) save_config();
            EnterCriticalSection(&g_lock);
            if (first_err[0]) {
                strncpy(g_last_error, first_err, sizeof(g_last_error) - 1);
                snprintf(g_status_text, sizeof(g_status_text), "Err: %.80s", first_err);
            } else {
                g_last_error[0] = '\0';
                snprintf(g_status_text, sizeof(g_status_text), "Live | %d room%s", room_count, room_count == 1 ? "" : "s");
            }
            LeaveCriticalSection(&g_lock);
            if (g_hMain) PostMessageW(g_hMain, WM_APP_STATE, 0, 0);
        }

        DWORD wait_ms = (DWORD)((snap.poll_interval_sec < 5 ? 5 : snap.poll_interval_sec) * 1000);
        WaitForSingleObject(g_poll_event, wait_ms);
    }
    return 0;
}

static DWORD WINAPI catalog_refresh_proc(LPVOID _p) {
    (void)_p;
    char err[160];
    size_t len = 0;
    int ok = 0;
    char *wfo_js = win_http_get("mesonet.agron.iastate.edu", "/geojson/network/WFO.geojson", &len, err, sizeof(err));
    if (wfo_js) {
        write_file_all(g_cat_wfo_path, wfo_js, len);
        EnterCriticalSection(&g_lock);
        catalog_parse_wfos_json(&g_cat, wfo_js, len);
        LeaveCriticalSection(&g_lock);
        free(wfo_js);
        ok = 1;
    }
    char *ugc_js = win_http_get("mesonet.agron.iastate.edu", "/api/1/nws/ugcs.json", &len, err, sizeof(err));
    if (ugc_js) {
        write_file_all(g_cat_ugc_path, ugc_js, len);
        EnterCriticalSection(&g_lock);
        catalog_parse_ugcs_json(&g_cat, ugc_js, len);
        LeaveCriticalSection(&g_lock);
        free(ugc_js);
        ok = 1;
    }
    if (g_hMain) PostMessageW(g_hMain, WM_APP_CATALOG_DONE, (WPARAM)ok, 0);
    return 0;
}

/* ---- Forward Declarations ---- */
static void show_alert_detail(HWND parent, const AlertRecord *a);
static void refresh_alerts_ui(void);
static void refresh_areas_ui(void);
static void refresh_products_ui(void);
static void refresh_audio_ui(void);
static void update_tab_visibility(void);
static void update_header_ui(void);

/* ---- Urgent Popup Window ---- */
typedef struct {
    AlertRecord alert;
    HWND hwnd;
} PopupState;

static LRESULT CALLBACK urgent_popup_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    PopupState *st = (PopupState *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    switch (msg) {
        case WM_CREATE: {
            CREATESTRUCTW *cs = (CREATESTRUCTW *)lp;
            st = (PopupState *)cs->lpCreateParams;
            st->hwnd = hwnd;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)st);

            wchar_t wbuf[1024];
            char body[1024];
            snprintf(body, sizeof(body), "%s\r\n%s%s%s%s",
                     st->alert.summary,
                     st->alert.tornado_tag[0] ? "\r\nTornado: " : "", st->alert.tornado_tag,
                     st->alert.damage_threat[0] ? "   Threat: " : "", st->alert.damage_threat);
            u8_to_w(body, wbuf, 1024);
            HWND hBody = CreateWindowExW(0, L"STATIC", wbuf, WS_CHILD | WS_VISIBLE | SS_LEFT,
                                         16, 86, 468, 128, hwnd, NULL, g_hInst, NULL);
            SendMessageW(hBody, WM_SETFONT, (WPARAM)g_hFont, TRUE);

            HWND hAck = CreateWindowExW(0, L"BUTTON", L"Stop Alarm && Acknowledge",
                                        WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                                        16, 224, 290, 34, hwnd, (HMENU)IDC_POP_ACK, g_hInst, NULL);
            SendMessageW(hAck, WM_SETFONT, (WPARAM)g_hBold, TRUE);
            HWND hView = CreateWindowExW(0, L"BUTTON", L"View Full Alert",
                                         WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                         320, 224, 164, 34, hwnd, (HMENU)IDC_POP_VIEW, g_hInst, NULL);
            SendMessageW(hView, WM_SETFONT, (WPARAM)g_hFont, TRUE);

            FLASHWINFO fw;
            fw.cbSize = sizeof(fw);
            fw.hwnd = hwnd;
            fw.dwFlags = FLASHW_ALL | FLASHW_TIMERNOFG;
            fw.uCount = 6;
            fw.dwTimeout = 0;
            FlashWindowEx(&fw);
            return 0;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT r = { 0, 0, 520, 74 };
            COLORREF bg = (st && st->alert.is_emergency) ? RGB(122, 16, 25) : RGB(192, 28, 40);
            HBRUSH br = CreateSolidBrush(bg);
            FillRect(hdc, &r, br);
            DeleteObject(br);
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(255, 255, 255));
            SelectObject(hdc, g_hBold);
            RECT er = { 16, 10, 480, 28 };
            DrawTextW(hdc, (st && st->alert.is_emergency) ? L"EMERGENCY - LIFE-THREATENING WEATHER" : L"URGENT WEATHER WARNING",
                      -1, &er, DT_LEFT | DT_SINGLELINE);
            SelectObject(hdc, g_hTitle);
            RECT tr = { 16, 30, 484, 68 };
            wchar_t wt[160];
            u8_to_w(st ? st->alert.title : "Urgent Alert", wt, 160);
            DrawTextW(hdc, wt, -1, &tr, DT_LEFT | DT_END_ELLIPSIS | DT_SINGLELINE);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_COMMAND:
            if (LOWORD(wp) == IDC_POP_ACK) {
                win_audio_stop();
                DestroyWindow(hwnd);
            } else if (LOWORD(wp) == IDC_POP_VIEW && st) {
                win_audio_stop();
                AlertRecord copy = st->alert;
                DestroyWindow(hwnd);
                ShowWindow(g_hMain, SW_SHOW);
                SetForegroundWindow(g_hMain);
                show_alert_detail(g_hMain, &copy);
            }
            return 0;
        case WM_DESTROY:
            free(st);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void open_urgent_popup(const AlertRecord *a) {
    PopupState *st = (PopupState *)calloc(1, sizeof(PopupState));
    if (!st) return;
    st->alert = *a;
    int sx = GetSystemMetrics(SM_CXSCREEN);
    int sy = GetSystemMetrics(SM_CYSCREEN);
    HWND h = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_DLGMODALFRAME,
        L"IEMAlertPopupClass",
        L"URGENT WEATHER ALERT",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        (sx - 506) / 2, (sy - 308) / 3, 506, 308,
        NULL, NULL, g_hInst, st
    );
    if (!h) free(st);
}

/* ---- Alert Detail Dialog ---- */
typedef struct {
    AlertRecord alert;
    HWND hText;
} DetailState;

static void build_detail_text(const AlertRecord *a, char *out, size_t cap) {
    snprintf(out, cap,
        "Title: %s\r\n"
        "Priority: %s%s%s | Area Match: %s\r\n"
        "WFO: %s | PIL: %s | Room: %s | Time (UTC): %s\r\n"
        "VTEC: %s (%s)\r\n"
        "Match: %s\r\n"
        "Tags: Wind=%d mph  Hail=%.2f in  Tornado=%s  Threat=%s\r\n"
        "Summary:\r\n%s\r\n"
        "%s%s%s%s"
        "\r\n--- RAW NWS TEXT ---\r\n%s",
        a->title, priority_label(a->priority),
        a->is_emergency ? " [EMERGENCY]" : "", a->is_pds ? " [PDS]" : "",
        a->matched_area ? "YES" : "No",
        a->wfo, a->pil, a->room, a->ts_utc,
        a->vtec_key[0] ? a->vtec_key : "-", a->vtec_action[0] ? a->vtec_action : "-",
        a->match_reason,
        a->wind_mph, a->hail_in,
        a->tornado_tag[0] ? a->tornado_tag : "-",
        a->damage_threat[0] ? a->damage_threat : "-",
        a->summary,
        a->hazard[0] ? "\r\nHazard: " : "", a->hazard,
        a->impact[0] ? "\r\nImpact: " : "", a->impact,
        a->raw_text[0] ? a->raw_text : "(Click 'Fetch Raw NWS Text' to retrieve from IEM)"
    );
}

typedef struct {
    HWND hDetail;
    char product_id[96];
} RawFetchReq;

static DWORD WINAPI fetch_raw_thread(LPVOID lp) {
    RawFetchReq *req = (RawFetchReq *)lp;
    char path[160], err[96];
    size_t len = 0;
    snprintf(path, sizeof(path), "/api/1/nwstext/%s", req->product_id);
    char *raw = win_http_get("mesonet.agron.iastate.edu", path, &len, err, sizeof(err));
    if (IsWindow(req->hDetail)) {
        PostMessageW(req->hDetail, WM_APP_NWSTEXT_DONE, 0, (LPARAM)raw);
    } else {
        free(raw);
    }
    free(req);
    return 0;
}

static LRESULT CALLBACK detail_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    DetailState *ds = (DetailState *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    switch (msg) {
        case WM_CREATE: {
            ds = (DetailState *)((CREATESTRUCTW *)lp)->lpCreateParams;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)ds);
            ds->hText = CreateWindowExW(
                WS_EX_CLIENTEDGE, L"EDIT", L"",
                WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | WS_VSCROLL | ES_AUTOVSCROLL,
                12, 12, 656, 440, hwnd, (HMENU)IDC_DET_TEXT, g_hInst, NULL
            );
            SendMessageW(ds->hText, WM_SETFONT, (WPARAM)g_hMono, TRUE);

            char buf[12288];
            build_detail_text(&ds->alert, buf, sizeof(buf));
            wchar_t *wb = (wchar_t *)calloc(16384, sizeof(wchar_t));
            if (wb) {
                u8_to_w(buf, wb, 16384);
                SetWindowTextW(ds->hText, wb);
                free(wb);
            }
            HWND b1 = CreateWindowExW(0, L"BUTTON", L"Fetch Raw NWS Text", WS_CHILD | WS_VISIBLE,
                                      12, 462, 160, 28, hwnd, (HMENU)IDC_DET_FETCH_RAW, g_hInst, NULL);
            HWND b2 = CreateWindowExW(0, L"BUTTON", L"Open on IEM", WS_CHILD | WS_VISIBLE,
                                      182, 462, 120, 28, hwnd, (HMENU)IDC_DET_OPEN_WEB, g_hInst, NULL);
            HWND b3 = CreateWindowExW(0, L"BUTTON", L"Close", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                                      580, 462, 88, 28, hwnd, (HMENU)IDC_DLG_CANCEL, g_hInst, NULL);
            SendMessageW(b1, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            SendMessageW(b2, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            SendMessageW(b3, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            if (!ds->alert.product_id[0]) EnableWindow(b1, FALSE);
            return 0;
        }
        case WM_APP_NWSTEXT_DONE: {
            char *raw = (char *)lp;
            if (ds && raw) {
                enrich_alert_with_raw_text(&ds->alert, raw, NULL);
                char buf[12288];
                build_detail_text(&ds->alert, buf, sizeof(buf));
                wchar_t *wb = (wchar_t *)calloc(16384, sizeof(wchar_t));
                if (wb) {
                    u8_to_w(buf, wb, 16384);
                    SetWindowTextW(ds->hText, wb);
                    free(wb);
                }
            }
            free(raw);
            return 0;
        }
        case WM_COMMAND:
            if (LOWORD(wp) == IDC_DLG_CANCEL) DestroyWindow(hwnd);
            else if (LOWORD(wp) == IDC_DET_OPEN_WEB && ds) {
                const char *u = ds->alert.vtec_url[0] ? ds->alert.vtec_url : ds->alert.url;
                if (u[0]) {
                    wchar_t wu[320];
                    u8_to_w(u, wu, 320);
                    ShellExecuteW(hwnd, L"open", wu, NULL, NULL, SW_SHOWNORMAL);
                }
            } else if (LOWORD(wp) == IDC_DET_FETCH_RAW && ds && ds->alert.product_id[0]) {
                RawFetchReq *req = (RawFetchReq *)calloc(1, sizeof(RawFetchReq));
                if (req) {
                    req->hDetail = hwnd;
                    strncpy(req->product_id, ds->alert.product_id, sizeof(req->product_id) - 1);
                    HANDLE t = CreateThread(NULL, 0, fetch_raw_thread, req, 0, NULL);
                    if (t) CloseHandle(t);
                    else free(req);
                }
            }
            return 0;
        case WM_DESTROY:
            free(ds);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void show_alert_detail(HWND parent, const AlertRecord *a) {
    DetailState *ds = (DetailState *)calloc(1, sizeof(DetailState));
    if (!ds) return;
    ds->alert = *a;
    CreateWindowExW(
        WS_EX_DLGMODALFRAME, L"IEMAlertDetailClass", L"Alert Details",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        140, 100, 696, 538, parent, NULL, g_hInst, ds
    );
}

/* ---- Searchable Picker Dialog (mode: 0=county, 1=zone, 2=wfo) ---- */
typedef struct {
    int mode;
    int target; /* 0=primary, 1=extra_county, 2=extra_zone, 3=wfo */
    HWND hSearch;
    HWND hList;
    int *map_idx;
    int map_count;
    int done;
} PickerState;

static void picker_populate(PickerState *ps) {
    SendMessageW(ps->hList, LB_RESETCONTENT, 0, 0);
    wchar_t wq[128] = {0};
    char q[128] = {0};
    GetWindowTextW(ps->hSearch, wq, 128);
    w_to_u8(wq, q, 128);
    ps->map_count = 0;

    EnterCriticalSection(&g_lock);
    if (ps->mode == 2) {
        char ql[128];
        strncpy(ql, q, 127); ql[127] = '\0';
        for (char *c = ql; *c; c++) if (*c >= 'A' && *c <= 'Z') *c = (char)(*c + 32);
        for (int i = 0; i < g_cat.wfo_count && ps->map_count < 256; i++) {
            char line[160], low[160];
            snprintf(line, sizeof(line), "%s - %s (%s)", g_cat.wfos[i].id, g_cat.wfos[i].name, g_cat.wfos[i].state);
            strncpy(low, line, 159); low[159] = '\0';
            for (char *c = low; *c; c++) if (*c >= 'A' && *c <= 'Z') *c = (char)(*c + 32);
            if (!ql[0] || strstr(low, ql)) {
                wchar_t wl[160];
                u8_to_w(line, wl, 160);
                SendMessageW(ps->hList, LB_ADDSTRING, 0, (LPARAM)wl);
                ps->map_idx[ps->map_count++] = i;
            }
        }
    } else {
        AreaItem *arr = (ps->mode == 0) ? g_cat.counties : g_cat.zones;
        int total = (ps->mode == 0) ? g_cat.county_count : g_cat.zone_count;
        char ql[128];
        strncpy(ql, q, 127); ql[127] = '\0';
        for (char *c = ql; *c; c++) if (*c >= 'A' && *c <= 'Z') *c = (char)(*c + 32);
        for (int i = 0; i < total && ps->map_count < 250; i++) {
            char hay[160], line[160];
            snprintf(hay, sizeof(hay), "%s %s %s %s", arr[i].name, arr[i].state, arr[i].ugc, arr[i].wfo);
            for (char *c = hay; *c; c++) if (*c >= 'A' && *c <= 'Z') *c = (char)(*c + 32);
            if (!ql[0] || strstr(hay, ql)) {
                snprintf(line, sizeof(line), "%s, %s   [%s | WFO %s]", arr[i].name, arr[i].state, arr[i].ugc, arr[i].wfo);
                wchar_t wl[160];
                u8_to_w(line, wl, 160);
                SendMessageW(ps->hList, LB_ADDSTRING, 0, (LPARAM)wl);
                ps->map_idx[ps->map_count++] = i;
            }
        }
    }
    LeaveCriticalSection(&g_lock);
}

static LRESULT CALLBACK picker_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    PickerState *ps = (PickerState *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    switch (msg) {
        case WM_CREATE: {
            ps = (PickerState *)((CREATESTRUCTW *)lp)->lpCreateParams;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)ps);
            ps->map_idx = (int *)calloc(300, sizeof(int));
            HWND lbl = CreateWindowExW(0, L"STATIC",
                ps->mode == 2 ? L"Search 3-letter WFO, city, or state:" : L"Search name, state, UGC, or WFO:",
                WS_CHILD | WS_VISIBLE, 12, 10, 420, 20, hwnd, NULL, g_hInst, NULL);
            ps->hSearch = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                12, 32, 420, 24, hwnd, (HMENU)IDC_DLG_SEARCH, g_hInst, NULL);
            ps->hList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", NULL,
                WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
                12, 64, 420, 310, hwnd, (HMENU)IDC_DLG_LIST, g_hInst, NULL);
            HWND bOk = CreateWindowExW(0, L"BUTTON", L"Select", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                252, 384, 86, 28, hwnd, (HMENU)IDC_DLG_OK, g_hInst, NULL);
            HWND bCan = CreateWindowExW(0, L"BUTTON", L"Cancel", WS_CHILD | WS_VISIBLE,
                346, 384, 86, 28, hwnd, (HMENU)IDC_DLG_CANCEL, g_hInst, NULL);
            SendMessageW(lbl, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            SendMessageW(ps->hSearch, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            SendMessageW(ps->hList, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            SendMessageW(bOk, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            SendMessageW(bCan, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            picker_populate(ps);
            SetFocus(ps->hSearch);
            return 0;
        }
        case WM_COMMAND:
            if (LOWORD(wp) == IDC_DLG_SEARCH && HIWORD(wp) == EN_CHANGE && ps) {
                picker_populate(ps);
            } else if ((LOWORD(wp) == IDC_DLG_OK) || (LOWORD(wp) == IDC_DLG_LIST && HIWORD(wp) == LBN_DBLCLK)) {
                int sel = (int)SendMessageW(ps->hList, LB_GETCURSEL, 0, 0);
                if (sel >= 0 && sel < ps->map_count) {
                    int idx = ps->map_idx[sel];
                    EnterCriticalSection(&g_lock);
                    if (ps->mode == 2) {
                        config_add_wfo(&g_cfg, g_cat.wfos[idx].id);
                    } else {
                        AreaItem item = (ps->mode == 0) ? g_cat.counties[idx] : g_cat.zones[idx];
                        if (ps->target == 0) {
                            g_cfg.primary_county = item;
                            g_cfg.has_primary_county = 1;
                            if (item.wfo[0]) config_add_wfo(&g_cfg, item.wfo);
                        } else if (ps->target == 1 && g_cfg.watched_county_count < MAX_AREAS) {
                            g_cfg.watched_counties[g_cfg.watched_county_count++] = item;
                            if (item.wfo[0]) config_add_wfo(&g_cfg, item.wfo);
                        } else if (ps->target == 2 && g_cfg.watched_zone_count < MAX_AREAS) {
                            g_cfg.watched_zones[g_cfg.watched_zone_count++] = item;
                        }
                    }
                    LeaveCriticalSection(&g_lock);
                    save_config();
                    refresh_areas_ui();
                    update_header_ui();
                    tray_update();
                    SetEvent(g_poll_event);
                    DestroyWindow(hwnd);
                }
            } else if (LOWORD(wp) == IDC_DLG_CANCEL) {
                DestroyWindow(hwnd);
            }
            return 0;
        case WM_DESTROY:
            if (ps) { free(ps->map_idx); free(ps); }
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void open_picker(int mode, int target) {
    PickerState *ps = (PickerState *)calloc(1, sizeof(PickerState));
    if (!ps) return;
    ps->mode = mode;
    ps->target = target;
    const wchar_t *title = (mode == 2) ? L"Add Weather Forecast Office (WFO)" :
                           (mode == 1) ? L"Add Forecast Zone (XXZ###)" : L"Choose County";
    CreateWindowExW(
        WS_EX_DLGMODALFRAME, L"IEMAlertPickerClass", title,
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        180, 120, 456, 456, g_hMain, NULL, g_hInst, ps
    );
}

/* ---- Main UI Refresh Helpers ---- */
static void update_header_ui(void) {
    wchar_t buf[256];
    char line[256];
    EnterCriticalSection(&g_lock);
    snprintf(line, sizeof(line), "%s  |  %s",
             g_cfg.paused ? "PAUSED" : g_status_text,
             g_cfg.enthusiast_mode ? "Enthusiast Mode" : "Simple Mode");
    LeaveCriticalSection(&g_lock);
    u8_to_w(line, buf, 256);
    if (g_hdr_status) SetWindowTextW(g_hdr_status, buf);
    if (g_hdr_enth) SendMessageW(g_hdr_enth, BM_SETCHECK, g_cfg.enthusiast_mode ? BST_CHECKED : BST_UNCHECKED, 0);
    if (g_hdr_pause) SetWindowTextW(g_hdr_pause, g_cfg.paused ? L"Resume" : L"Pause");
    if (g_hdr_stop) EnableWindow(g_hdr_stop, win_audio_is_playing());
}

static int g_displayed_map[MAX_HISTORY_MEM];

static void refresh_alerts_ui(void) {
    if (!g_al_list) return;
    wchar_t wq[128] = {0};
    char q[128] = {0};
    if (g_al_search) GetWindowTextW(g_al_search, wq, 128);
    w_to_u8(wq, q, 128);
    for (char *c = q; *c; c++) if (*c >= 'A' && *c <= 'Z') *c = (char)(*c + 32);

    /* Active SBW banner */
    EnterCriticalSection(&g_lock);
    char abuf[256];
    if (g_sbw_count > 0) {
        snprintf(abuf, sizeof(abuf), "Active Storm-Based Warnings (%d): %s %s%s",
                 g_sbw_count, g_sbws[0].wfo, g_sbws[0].ps,
                 g_sbw_count > 1 ? " (+more)" : "");
    } else {
        snprintf(abuf, sizeof(abuf), "No active storm-based warnings in watched WFO(s).");
    }
    LeaveCriticalSection(&g_lock);
    wchar_t wab[256];
    u8_to_w(abuf, wab, 256);
    if (g_al_active) SetWindowTextW(g_al_active, wab);

    ListView_DeleteAllItems(g_al_list);
    int out_idx = 0;
    EnterCriticalSection(&g_lock);
    for (int i = 0; i < g_history_count; i++) {
        AlertRecord *a = &g_history[i];
        if (g_alert_filter == 1 && !a->matched_area) continue;
        if (g_alert_filter == 2 && a->priority != PRIO_URGENT && !a->is_emergency && !a->is_pds) continue;
        if (g_alert_filter == 3 && !a->notified) continue;
        if (q[0]) {
            char hay[512];
            snprintf(hay, sizeof(hay), "%s %s %s %s %s", a->title, a->wfo, a->pil, a->summary, a->product_id);
            for (char *c = hay; *c; c++) if (*c >= 'A' && *c <= 'Z') *c = (char)(*c + 32);
            if (!strstr(hay, q)) continue;
        }
        g_displayed_map[out_idx] = i;
        LVITEMW lvi;
        memset(&lvi, 0, sizeof(lvi));
        lvi.mask = LVIF_TEXT;
        lvi.iItem = out_idx;
        wchar_t col[256];
        u8_to_w(a->ts_utc, col, 64);
        lvi.pszText = col;
        ListView_InsertItem(g_al_list, &lvi);

        u8_to_w(a->is_emergency ? "EMERG" : priority_label(a->priority), col, 32);
        ListView_SetItemText(g_al_list, out_idx, 1, col);
        u8_to_w(a->wfo, col, 16);
        ListView_SetItemText(g_al_list, out_idx, 2, col);
        u8_to_w(a->pil3, col, 16);
        ListView_SetItemText(g_al_list, out_idx, 3, col);
        u8_to_w(a->matched_area ? "YES" : "", col, 16);
        ListView_SetItemText(g_al_list, out_idx, 4, col);
        u8_to_w(a->title, col, 160);
        ListView_SetItemText(g_al_list, out_idx, 5, col);
        out_idx++;
    }
    LeaveCriticalSection(&g_lock);
}

static void refresh_areas_ui(void) {
    if (!g_ar_primary) return;
    char buf[256];
    wchar_t wb[256];
    EnterCriticalSection(&g_lock);
    if (g_cfg.has_primary_county) {
        snprintf(buf, sizeof(buf), "Primary County: %s, %s  [%s | WFO %s]",
                 g_cfg.primary_county.name, g_cfg.primary_county.state,
                 g_cfg.primary_county.ugc, g_cfg.primary_county.wfo);
    } else {
        snprintf(buf, sizeof(buf), "Primary County: (none selected - click Choose County)");
    }
    u8_to_w(buf, wb, 256);
    SetWindowTextW(g_ar_primary, wb);
    SendMessageW(g_ar_autozone, BM_SETCHECK, g_cfg.auto_link_zone ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_ar_scope, CB_SETCURSEL, (WPARAM)g_cfg.simple_scope, 0);

    SendMessageW(g_ar_wfo_list, LB_RESETCONTENT, 0, 0);
    for (int i = 0; i < g_cfg.wfo_count; i++) {
        const WfoInfo *wi = catalog_find_wfo(&g_cat, g_cfg.wfos[i]);
        char rlow[12];
        strncpy(rlow, g_cfg.wfos[i], 7); rlow[7] = '\0';
        for (char *c = rlow; *c; c++) if (*c >= 'A' && *c <= 'Z') *c = (char)(*c + 32);
        snprintf(buf, sizeof(buf), "%s - %s (%schat)", g_cfg.wfos[i], wi ? wi->name : g_cfg.wfos[i], rlow);
        u8_to_w(buf, wb, 256);
        SendMessageW(g_ar_wfo_list, LB_ADDSTRING, 0, (LPARAM)wb);
    }

    snprintf(buf, sizeof(buf), "Catalog: %d WFOs | %d counties | %d zones",
             g_cat.wfo_count, g_cat.county_count, g_cat.zone_count);
    u8_to_w(buf, wb, 256);
    SetWindowTextW(g_ar_cat_lbl, wb);

    SendMessageW(g_ar_extra_list, LB_RESETCONTENT, 0, 0);
    for (int i = 0; i < g_cfg.watched_county_count; i++) {
        snprintf(buf, sizeof(buf), "[County] %s, %s (%s)", g_cfg.watched_counties[i].name, g_cfg.watched_counties[i].state, g_cfg.watched_counties[i].ugc);
        u8_to_w(buf, wb, 256);
        SendMessageW(g_ar_extra_list, LB_ADDSTRING, 0, (LPARAM)wb);
    }
    for (int i = 0; i < g_cfg.watched_zone_count; i++) {
        snprintf(buf, sizeof(buf), "[Zone] %s, %s (%s)", g_cfg.watched_zones[i].name, g_cfg.watched_zones[i].state, g_cfg.watched_zones[i].ugc);
        u8_to_w(buf, wb, 256);
        SendMessageW(g_ar_extra_list, LB_ADDSTRING, 0, (LPARAM)wb);
    }
    SendMessageW(g_ar_nat[0], BM_SETCHECK, g_cfg.nat_spc ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_ar_nat[1], BM_SETCHECK, g_cfg.nat_wpc ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_ar_nat[2], BM_SETCHECK, g_cfg.nat_nhc ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_ar_nat[3], BM_SETCHECK, g_cfg.nat_botstalk ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_ar_nat[4], BM_SETCHECK, g_cfg.filter_national_by_state ? BST_CHECKED : BST_UNCHECKED, 0);
    LeaveCriticalSection(&g_lock);
}

static void refresh_products_ui(void) {
    if (!g_pr_enth_list) return;
    EnterCriticalSection(&g_lock);
    for (int i = 0; i < MAX_SIMPLE_GROUPS; i++) {
        SendMessageW(g_pr_simple[i], BM_SETCHECK, g_cfg.simple_enabled[i] ? BST_CHECKED : BST_UNCHECKED, 0);
    }
    ListView_DeleteAllItems(g_pr_enth_list);
    for (int i = 0; i < MAX_ENTH_PRODUCTS; i++) {
        LVITEMW lvi;
        memset(&lvi, 0, sizeof(lvi));
        lvi.mask = LVIF_TEXT;
        lvi.iItem = i;
        wchar_t wb[160];
        u8_to_w(ENTH_PRODUCT_DEFS[i].key, wb, 32);
        lvi.pszText = wb;
        ListView_InsertItem(g_pr_enth_list, &lvi);
        u8_to_w(g_cfg.enth_rules[i].enabled ? "ON" : "off", wb, 16);
        ListView_SetItemText(g_pr_enth_list, i, 1, wb);
        u8_to_w(priority_label(g_cfg.enth_rules[i].priority), wb, 16);
        ListView_SetItemText(g_pr_enth_list, i, 2, wb);
        u8_to_w(g_cfg.enth_rules[i].scope == SCOPE_COUNTY ? "County" : "WFO", wb, 16);
        ListView_SetItemText(g_pr_enth_list, i, 3, wb);
        u8_to_w(ENTH_PRODUCT_DEFS[i].label, wb, 128);
        ListView_SetItemText(g_pr_enth_list, i, 4, wb);
    }
    for (int i = 0; i < MAX_VTEC_ACTIONS; i++) {
        SendMessageW(g_pr_vtec[i], BM_SETCHECK, g_cfg.vtec_action_enabled[i] ? BST_CHECKED : BST_UNCHECKED, 0);
    }
    CheckDlgButton(g_hMain, IDC_PR_ESC_EMERG, g_cfg.esc_emergency ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_hMain, IDC_PR_ESC_PDS, g_cfg.esc_pds ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_hMain, IDC_PR_ESC_OBS, g_cfg.esc_obs_tornado ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_hMain, IDC_PR_ESC_DESTR, g_cfg.esc_destructive ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_hMain, IDC_PR_ESC_CONS, g_cfg.esc_considerable ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_hMain, IDC_PR_SVR_GATE, g_cfg.svr_only_significant ? BST_CHECKED : BST_UNCHECKED);
    wchar_t nb[32], tb[256];
    swprintf(nb, 32, L"%d", g_cfg.esc_wind_mph); SetWindowTextW(g_pr_esc_wind, nb);
    swprintf(nb, 32, L"%.2f", g_cfg.esc_hail_in); SetWindowTextW(g_pr_esc_hail, nb);
    swprintf(nb, 32, L"%d", g_cfg.asos_min_gust_mph); SetWindowTextW(g_pr_asos_min, nb);
    u8_to_w(g_cfg.custom_pil_allow, tb, 256); SetWindowTextW(g_pr_allow, tb);
    u8_to_w(g_cfg.custom_pil_block, tb, 256); SetWindowTextW(g_pr_block, tb);
    LeaveCriticalSection(&g_lock);
}

static void refresh_audio_ui(void) {
    if (!g_au_norm_vol) return;
    EnterCriticalSection(&g_lock);
    CheckDlgButton(g_hMain, IDC_AU_NOTIF_EN, g_cfg.notif_enabled ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_hMain, IDC_AU_BYPASS_DND, g_cfg.bypass_dnd ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_hMain, IDC_AU_POPUP_URGENT, g_cfg.urgent_popup_window ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_hMain, IDC_AU_SHOW_VTEC, g_cfg.show_vtec_in_body ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_hMain, IDC_AU_NORM_EN, g_cfg.audio_normal_enabled ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_hMain, IDC_AU_WATCH_EN, g_cfg.audio_watch_enabled ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_hMain, IDC_AU_URG_EN, g_cfg.audio_urgent_enabled ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_hMain, IDC_AU_CLOSE_TRAY, g_cfg.close_to_tray ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_hMain, IDC_AU_AUTOSTART, g_cfg.autostart ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_hMain, IDC_AU_SBW_EN, g_cfg.enable_sbw_sync ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_hMain, IDC_AU_RAW_EN, g_cfg.auto_fetch_nwstext ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_hMain, IDC_AU_QH_EN, g_cfg.quiet_hours_enabled ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(g_hMain, IDC_AU_QH_URG, g_cfg.quiet_allow_urgent ? BST_CHECKED : BST_UNCHECKED);
    SendMessageW(g_au_norm_vol, TBM_SETPOS, TRUE, (LPARAM)(g_cfg.audio_normal_vol * 100.0f));
    SendMessageW(g_au_watch_vol, TBM_SETPOS, TRUE, (LPARAM)(g_cfg.audio_watch_vol * 100.0f));
    SendMessageW(g_au_urg_vol, TBM_SETPOS, TRUE, (LPARAM)(g_cfg.audio_urgent_vol * 100.0f));
    SendMessageW(g_au_urg_style, CB_SETCURSEL, (WPARAM)g_cfg.audio_urgent_style, 0);
    wchar_t nb[32];
    swprintf(nb, 32, L"%d", g_cfg.audio_urgent_repeats); SetWindowTextW(g_au_urg_rep, nb);
    swprintf(nb, 32, L"%d", g_cfg.poll_interval_sec); SetWindowTextW(g_au_poll, nb);
    swprintf(nb, 32, L"%d", g_cfg.dedupe_window_sec); SetWindowTextW(g_au_dedupe, nb);
    u8_to_w(g_cfg.quiet_start, nb, 32); SetWindowTextW(g_au_qh_s, nb);
    u8_to_w(g_cfg.quiet_end, nb, 32); SetWindowTextW(g_au_qh_e, nb);
    LeaveCriticalSection(&g_lock);
}

static void show_group(HWND *arr, int n, int vis) {
    for (int i = 0; i < n; i++) {
        if (arr[i]) ShowWindow(arr[i], vis ? SW_SHOW : SW_HIDE);
    }
}

static void update_tab_visibility(void) {
    int enth = g_cfg.enthusiast_mode;
    show_group(g_page_alerts, g_page_alerts_n, g_cur_tab == 0);
    show_group(g_page_areas_s, g_page_areas_s_n, g_cur_tab == 1);
    show_group(g_page_areas_e, g_page_areas_e_n, g_cur_tab == 1 && enth);
    show_group(g_page_prod_s, g_page_prod_s_n, g_cur_tab == 2 && !enth);
    show_group(g_page_prod_e, g_page_prod_e_n, g_cur_tab == 2 && enth);
    show_group(g_page_audio_s, g_page_audio_s_n, g_cur_tab == 3);
    show_group(g_page_audio_e, g_page_audio_e_n, g_cur_tab == 3 && enth);
}

static HWND mk_ctrl(HWND *grp, int *cnt, const wchar_t *cls, const wchar_t *txt, DWORD style, DWORD exstyle,
                    int x, int y, int w, int h, int id, HWND parent, HFONT font) {
    HWND hw = CreateWindowExW(exstyle, cls, txt, WS_CHILD | style, x, y, w, h, parent, (HMENU)(INT_PTR)id, g_hInst, NULL);
    SendMessageW(hw, WM_SETFONT, (WPARAM)(font ? font : g_hFont), TRUE);
    if (grp && cnt) grp[(*cnt)++] = hw;
    return hw;
}

static void build_main_controls(HWND hwnd) {
    /* Header bar */
    g_hdr_status = CreateWindowExW(0, L"STATIC", L"Starting...", WS_CHILD | WS_VISIBLE | SS_LEFT,
                                   14, 12, 360, 22, hwnd, (HMENU)IDC_HDR_STATUS, g_hInst, NULL);
    SendMessageW(g_hdr_status, WM_SETFONT, (WPARAM)g_hBold, TRUE);

    g_hdr_enth = CreateWindowExW(0, L"BUTTON", L"Weather Enthusiast Mode", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                                 386, 10, 190, 24, hwnd, (HMENU)IDC_HDR_ENTH, g_hInst, NULL);
    SendMessageW(g_hdr_enth, WM_SETFONT, (WPARAM)g_hBold, TRUE);

    HWND bRef = CreateWindowExW(0, L"BUTTON", L"Refresh", WS_CHILD | WS_VISIBLE, 586, 8, 72, 26, hwnd, (HMENU)IDC_HDR_REFRESH, g_hInst, NULL);
    g_hdr_pause = CreateWindowExW(0, L"BUTTON", L"Pause", WS_CHILD | WS_VISIBLE, 664, 8, 70, 26, hwnd, (HMENU)IDC_HDR_PAUSE, g_hInst, NULL);
    g_hdr_stop = CreateWindowExW(0, L"BUTTON", L"Stop Alarm", WS_CHILD | WS_VISIBLE, 740, 8, 92, 26, hwnd, (HMENU)IDC_HDR_STOP_ALARM, g_hInst, NULL);
    SendMessageW(bRef, WM_SETFONT, (WPARAM)g_hFont, TRUE);
    SendMessageW(g_hdr_pause, WM_SETFONT, (WPARAM)g_hFont, TRUE);
    SendMessageW(g_hdr_stop, WM_SETFONT, (WPARAM)g_hFont, TRUE);

    g_tab_ctrl = CreateWindowExW(0, WC_TABCONTROLW, L"", WS_CHILD | WS_VISIBLE | TCS_TABS,
                                 10, 42, 826, 540, hwnd, (HMENU)IDC_TABS, g_hInst, NULL);
    SendMessageW(g_tab_ctrl, WM_SETFONT, (WPARAM)g_hFont, TRUE);
    const wchar_t *tabs[] = { L"Alerts", L"Areas (County & WFO)", L"Products", L"Audio & App" };
    for (int i = 0; i < 4; i++) {
        TCITEMW ti; memset(&ti, 0, sizeof(ti)); ti.mask = TCIF_TEXT; ti.pszText = (LPWSTR)tabs[i];
        TabCtrl_InsertItem(g_tab_ctrl, i, &ti);
    }

    int ox = 24, oy = 76;

    /* ---- Tab 0: Alerts ---- */
    g_al_active = mk_ctrl(g_page_alerts, &g_page_alerts_n, L"STATIC", L"No active warnings.", SS_LEFT, 0, ox, oy, 790, 20, IDC_AL_ACTIVE_LBL, hwnd, g_hBold);
    mk_ctrl(g_page_alerts, &g_page_alerts_n, L"BUTTON", L"All", BS_AUTORADIOBUTTON | WS_GROUP, 0, ox, oy + 26, 52, 22, IDC_AL_FLT_ALL, hwnd, NULL);
    mk_ctrl(g_page_alerts, &g_page_alerts_n, L"BUTTON", L"My County", BS_AUTORADIOBUTTON, 0, ox + 56, oy + 26, 92, 22, IDC_AL_FLT_COUNTY, hwnd, NULL);
    mk_ctrl(g_page_alerts, &g_page_alerts_n, L"BUTTON", L"Urgent", BS_AUTORADIOBUTTON, 0, ox + 150, oy + 26, 70, 22, IDC_AL_FLT_URGENT, hwnd, NULL);
    mk_ctrl(g_page_alerts, &g_page_alerts_n, L"BUTTON", L"Notified", BS_AUTORADIOBUTTON, 0, ox + 224, oy + 26, 78, 22, IDC_AL_FLT_NOTIF, hwnd, NULL);
    CheckDlgButton(hwnd, IDC_AL_FLT_ALL, BST_CHECKED);
    g_al_search = mk_ctrl(g_page_alerts, &g_page_alerts_n, L"EDIT", L"", ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, ox + 312, oy + 25, 290, 24, IDC_AL_SEARCH, hwnd, NULL);
    mk_ctrl(g_page_alerts, &g_page_alerts_n, L"BUTTON", L"View Details", 0, 0, ox + 610, oy + 24, 92, 26, IDC_AL_VIEW_BTN, hwnd, NULL);
    mk_ctrl(g_page_alerts, &g_page_alerts_n, L"BUTTON", L"Clear Feed", 0, 0, ox + 708, oy + 24, 88, 26, IDC_AL_CLEAR_BTN, hwnd, NULL);

    g_al_list = mk_ctrl(g_page_alerts, &g_page_alerts_n, WC_LISTVIEWW, L"", LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS, WS_EX_CLIENTEDGE,
                        ox, oy + 58, 796, 434, IDC_AL_LIST, hwnd, NULL);
    ListView_SetExtendedListViewStyle(g_al_list, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    const struct { const wchar_t *n; int w; } cols[] = {
        {L"Time (UTC)", 130}, {L"Tier", 68}, {L"WFO", 52}, {L"PIL", 52}, {L"Area", 46}, {L"Title", 420}
    };
    for (int i = 0; i < 6; i++) {
        LVCOLUMNW c; memset(&c, 0, sizeof(c)); c.mask = LVCF_TEXT | LVCF_WIDTH; c.cx = cols[i].w; c.pszText = (LPWSTR)cols[i].n;
        ListView_InsertColumn(g_al_list, i, &c);
    }

    /* ---- Tab 1: Areas ---- */
    g_ar_primary = mk_ctrl(g_page_areas_s, &g_page_areas_s_n, L"STATIC", L"Primary County: (none)", SS_LEFT, 0, ox, oy + 4, 520, 22, IDC_AR_PRIMARY_LBL, hwnd, g_hBold);
    mk_ctrl(g_page_areas_s, &g_page_areas_s_n, L"BUTTON", L"Choose County...", 0, 0, ox + 530, oy, 145, 28, IDC_AR_PICK_PRIMARY, hwnd, NULL);
    mk_ctrl(g_page_areas_s, &g_page_areas_s_n, L"BUTTON", L"Clear", 0, 0, ox + 684, oy, 72, 28, IDC_AR_CLEAR_PRIMARY, hwnd, NULL);
    g_ar_autozone = mk_ctrl(g_page_areas_s, &g_page_areas_s_n, L"BUTTON", L"Auto-link matching forecast zone (recommended for winter/wind/fog alerts)", BS_AUTOCHECKBOX, 0, ox, oy + 34, 540, 22, IDC_AR_AUTOLINK_ZONE, hwnd, NULL);
    mk_ctrl(g_page_areas_s, &g_page_areas_s_n, L"STATIC", L"Simple Mode Scope:", SS_LEFT, 0, ox, oy + 66, 136, 20, IDC_AR_SCOPE_LBL, hwnd, NULL);
    g_ar_scope = mk_ctrl(g_page_areas_s, &g_page_areas_s_n, L"COMBOBOX", L"", CBS_DROPDOWNLIST, 0, ox + 140, oy + 62, 320, 140, IDC_AR_SCOPE_COMBO, hwnd, NULL);
    SendMessageW(g_ar_scope, CB_ADDSTRING, 0, (LPARAM)L"My County Only (recommended)");
    SendMessageW(g_ar_scope, CB_ADDSTRING, 0, (LPARAM)L"My County + Urgent Warnings Across WFO");
    SendMessageW(g_ar_scope, CB_ADDSTRING, 0, (LPARAM)L"All Alerts Across Selected WFO(s)");

    mk_ctrl(g_page_areas_s, &g_page_areas_s_n, L"STATIC", L"Watched NWS WFO Offices (IEMBot chatrooms):", SS_LEFT, 0, ox, oy + 98, 360, 20, 0, hwnd, g_hBold);
    g_ar_wfo_list = mk_ctrl(g_page_areas_s, &g_page_areas_s_n, L"LISTBOX", NULL, WS_VSCROLL | LBS_NOTIFY, WS_EX_CLIENTEDGE, ox, oy + 120, 360, 130, IDC_AR_WFO_LIST, hwnd, NULL);
    mk_ctrl(g_page_areas_s, &g_page_areas_s_n, L"BUTTON", L"Add WFO...", 0, 0, ox + 372, oy + 120, 120, 28, IDC_AR_WFO_ADD, hwnd, NULL);
    mk_ctrl(g_page_areas_s, &g_page_areas_s_n, L"BUTTON", L"Remove Selected", 0, 0, ox + 372, oy + 156, 120, 28, IDC_AR_WFO_RM, hwnd, NULL);
    g_ar_cat_lbl = mk_ctrl(g_page_areas_s, &g_page_areas_s_n, L"STATIC", L"Catalog: loading...", SS_LEFT, 0, ox, oy + 258, 360, 20, IDC_AR_CAT_LBL, hwnd, NULL);
    mk_ctrl(g_page_areas_s, &g_page_areas_s_n, L"BUTTON", L"Refresh IEM Catalog", 0, 0, ox + 372, oy + 252, 150, 28, IDC_AR_CAT_REFRESH, hwnd, NULL);

    /* Areas Enthusiast */
    mk_ctrl(g_page_areas_e, &g_page_areas_e_n, L"STATIC", L"Additional Watched Counties & Explicit Forecast Zones (Enthusiast):", SS_LEFT, 0, ox, oy + 292, 500, 20, IDC_AR_ENTH_LBL, hwnd, g_hBold);
    g_ar_extra_list = mk_ctrl(g_page_areas_e, &g_page_areas_e_n, L"LISTBOX", NULL, WS_VSCROLL | LBS_NOTIFY, WS_EX_CLIENTEDGE, ox, oy + 314, 360, 130, IDC_AR_EXTRA_LIST, hwnd, NULL);
    mk_ctrl(g_page_areas_e, &g_page_areas_e_n, L"BUTTON", L"Add County...", 0, 0, ox + 372, oy + 314, 120, 28, IDC_AR_EXTRA_ADD_C, hwnd, NULL);
    mk_ctrl(g_page_areas_e, &g_page_areas_e_n, L"BUTTON", L"Add Zone...", 0, 0, ox + 372, oy + 348, 120, 28, IDC_AR_EXTRA_ADD_Z, hwnd, NULL);
    mk_ctrl(g_page_areas_e, &g_page_areas_e_n, L"BUTTON", L"Remove Selected", 0, 0, ox + 372, oy + 382, 120, 28, IDC_AR_EXTRA_RM, hwnd, NULL);

    mk_ctrl(g_page_areas_e, &g_page_areas_e_n, L"STATIC", L"National Center Rooms:", SS_LEFT, 0, ox + 520, oy + 292, 240, 20, 0, hwnd, g_hBold);
    g_ar_nat[0] = mk_ctrl(g_page_areas_e, &g_page_areas_e_n, L"BUTTON", L"SPC (spcchat) - Outlooks/MCDs", BS_AUTOCHECKBOX, 0, ox + 520, oy + 316, 270, 22, IDC_AR_NAT_SPC, hwnd, NULL);
    g_ar_nat[1] = mk_ctrl(g_page_areas_e, &g_page_areas_e_n, L"BUTTON", L"WPC (wpcchat) - Excessive Rain", BS_AUTOCHECKBOX, 0, ox + 520, oy + 340, 270, 22, IDC_AR_NAT_WPC, hwnd, NULL);
    g_ar_nat[2] = mk_ctrl(g_page_areas_e, &g_page_areas_e_n, L"BUTTON", L"NHC (nhcchat) - Tropical", BS_AUTOCHECKBOX, 0, ox + 520, oy + 364, 270, 22, IDC_AR_NAT_NHC, hwnd, NULL);
    g_ar_nat[3] = mk_ctrl(g_page_areas_e, &g_page_areas_e_n, L"BUTTON", L"botstalk (Global - high volume!)", BS_AUTOCHECKBOX, 0, ox + 520, oy + 388, 270, 22, IDC_AR_NAT_BOTSTALK, hwnd, NULL);
    g_ar_nat[4] = mk_ctrl(g_page_areas_e, &g_page_areas_e_n, L"BUTTON", L"Filter botstalk by watched state(s)", BS_AUTOCHECKBOX, 0, ox + 520, oy + 416, 270, 22, IDC_AR_NAT_STATEFLT, hwnd, NULL);

    /* ---- Tab 2: Products (Simple) ---- */
    mk_ctrl(g_page_prod_s, &g_page_prod_s_n, L"STATIC", L"Choose which NWS alert groups trigger notifications (toggle Weather Enthusiast Mode above for all 48 AFOS/PIL codes, VTEC actions & IBW tags):",
            SS_LEFT, 0, ox, oy, 780, 34, 0, hwnd, g_hBold);
    for (int i = 0; i < MAX_SIMPLE_GROUPS; i++) {
        wchar_t wl[160];
        char txt[160];
        snprintf(txt, sizeof(txt), "%s   [%s]   - %s", SIMPLE_GROUP_DEFS[i].label, priority_label(SIMPLE_GROUP_DEFS[i].tier), SIMPLE_GROUP_DEFS[i].subtitle);
        u8_to_w(txt, wl, 160);
        g_pr_simple[i] = mk_ctrl(g_page_prod_s, &g_page_prod_s_n, L"BUTTON", wl, BS_AUTOCHECKBOX, 0,
                                 ox, oy + 42 + i * 32, 760, 26, IDC_PR_SIMPLE_BASE + i, hwnd, NULL);
    }

    /* ---- Tab 2: Products (Enthusiast) ---- */
    g_pr_enth_list = mk_ctrl(g_page_prod_e, &g_page_prod_e_n, WC_LISTVIEWW, L"", LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS, WS_EX_CLIENTEDGE,
                             ox, oy, 490, 260, IDC_PR_ENTH_LIST, hwnd, NULL);
    ListView_SetExtendedListViewStyle(g_pr_enth_list, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    const struct { const wchar_t *n; int w; } pcols[] = {
        {L"PIL", 52}, {L"On", 38}, {L"Priority", 68}, {L"Scope", 56}, {L"Product", 260}
    };
    for (int i = 0; i < 5; i++) {
        LVCOLUMNW c; memset(&c, 0, sizeof(c)); c.mask = LVCF_TEXT | LVCF_WIDTH; c.cx = pcols[i].w; c.pszText = (LPWSTR)pcols[i].n;
        ListView_InsertColumn(g_pr_enth_list, i, &c);
    }
    mk_ctrl(g_page_prod_e, &g_page_prod_e_n, L"BUTTON", L"Toggle ON/off", 0, 0, ox, oy + 266, 108, 26, IDC_PR_ENTH_TOGGLE, hwnd, NULL);
    g_pr_enth_prio = mk_ctrl(g_page_prod_e, &g_page_prod_e_n, L"COMBOBOX", L"", CBS_DROPDOWNLIST, 0, ox + 114, oy + 267, 88, 120, IDC_PR_ENTH_PRIO, hwnd, NULL);
    SendMessageW(g_pr_enth_prio, CB_ADDSTRING, 0, (LPARAM)L"Silent");
    SendMessageW(g_pr_enth_prio, CB_ADDSTRING, 0, (LPARAM)L"Normal");
    SendMessageW(g_pr_enth_prio, CB_ADDSTRING, 0, (LPARAM)L"High");
    SendMessageW(g_pr_enth_prio, CB_ADDSTRING, 0, (LPARAM)L"Urgent");
    g_pr_enth_scope = mk_ctrl(g_page_prod_e, &g_page_prod_e_n, L"COMBOBOX", L"", CBS_DROPDOWNLIST, 0, ox + 208, oy + 267, 84, 100, IDC_PR_ENTH_SCOPE, hwnd, NULL);
    SendMessageW(g_pr_enth_scope, CB_ADDSTRING, 0, (LPARAM)L"County");
    SendMessageW(g_pr_enth_scope, CB_ADDSTRING, 0, (LPARAM)L"WFO");
    mk_ctrl(g_page_prod_e, &g_page_prod_e_n, L"BUTTON", L"Severe Only", 0, 0, ox + 300, oy + 266, 90, 26, IDC_PR_ENTH_PRESET_SEV, hwnd, NULL);
    mk_ctrl(g_page_prod_e, &g_page_prod_e_n, L"BUTTON", L"Defaults", 0, 0, ox + 396, oy + 266, 94, 26, IDC_PR_ENTH_PRESET_DEF, hwnd, NULL);

    /* Right column: IBW & Escalation */
    mk_ctrl(g_page_prod_e, &g_page_prod_e_n, L"STATIC", L"IBW Auto-Escalation & Gates:", SS_LEFT, 0, ox + 506, oy, 290, 20, 0, hwnd, g_hBold);
    mk_ctrl(g_page_prod_e, &g_page_prod_e_n, L"BUTTON", L"Escalate Emergency (TOR/FFW)", BS_AUTOCHECKBOX, 0, ox + 506, oy + 24, 280, 22, IDC_PR_ESC_EMERG, hwnd, NULL);
    mk_ctrl(g_page_prod_e, &g_page_prod_e_n, L"BUTTON", L"Escalate PDS", BS_AUTOCHECKBOX, 0, ox + 506, oy + 48, 280, 22, IDC_PR_ESC_PDS, hwnd, NULL);
    mk_ctrl(g_page_prod_e, &g_page_prod_e_n, L"BUTTON", L"Escalate TORNADO...OBSERVED", BS_AUTOCHECKBOX, 0, ox + 506, oy + 72, 280, 22, IDC_PR_ESC_OBS, hwnd, NULL);
    mk_ctrl(g_page_prod_e, &g_page_prod_e_n, L"BUTTON", L"Escalate DESTRUCTIVE/CATASTROPHIC", BS_AUTOCHECKBOX, 0, ox + 506, oy + 96, 290, 22, IDC_PR_ESC_DESTR, hwnd, NULL);
    mk_ctrl(g_page_prod_e, &g_page_prod_e_n, L"BUTTON", L"Escalate CONSIDERABLE", BS_AUTOCHECKBOX, 0, ox + 506, oy + 120, 280, 22, IDC_PR_ESC_CONS, hwnd, NULL);
    mk_ctrl(g_page_prod_e, &g_page_prod_e_n, L"BUTTON", L"Only notify significant SVR", BS_AUTOCHECKBOX, 0, ox + 506, oy + 144, 280, 22, IDC_PR_SVR_GATE, hwnd, NULL);
    mk_ctrl(g_page_prod_e, &g_page_prod_e_n, L"STATIC", L"Esc Wind >= (mph):", SS_LEFT, 0, ox + 506, oy + 174, 130, 20, 0, hwnd, NULL);
    g_pr_esc_wind = mk_ctrl(g_page_prod_e, &g_page_prod_e_n, L"EDIT", L"70", ES_NUMBER, WS_EX_CLIENTEDGE, ox + 642, oy + 172, 60, 22, IDC_PR_ESC_WIND, hwnd, NULL);
    mk_ctrl(g_page_prod_e, &g_page_prod_e_n, L"STATIC", L"Esc Hail >= (in):", SS_LEFT, 0, ox + 506, oy + 202, 130, 20, 0, hwnd, NULL);
    g_pr_esc_hail = mk_ctrl(g_page_prod_e, &g_page_prod_e_n, L"EDIT", L"1.75", 0, WS_EX_CLIENTEDGE, ox + 642, oy + 200, 60, 22, IDC_PR_ESC_HAIL, hwnd, NULL);
    mk_ctrl(g_page_prod_e, &g_page_prod_e_n, L"STATIC", L"ASOS Min Gust (mph):", SS_LEFT, 0, ox + 506, oy + 230, 136, 20, 0, hwnd, NULL);
    g_pr_asos_min = mk_ctrl(g_page_prod_e, &g_page_prod_e_n, L"EDIT", L"50", ES_NUMBER, WS_EX_CLIENTEDGE, ox + 642, oy + 228, 60, 22, IDC_PR_ASOS_MIN, hwnd, NULL);

    /* VTEC Actions + Custom PIL Allow/Deny */
    mk_ctrl(g_page_prod_e, &g_page_prod_e_n, L"STATIC", L"VTEC Action Codes:", SS_LEFT, 0, ox, oy + 306, 200, 20, 0, hwnd, g_hBold);
    for (int i = 0; i < MAX_VTEC_ACTIONS; i++) {
        wchar_t wl[48]; u8_to_w(VTEC_ACTION_CODES[i], wl, 48);
        g_pr_vtec[i] = mk_ctrl(g_page_prod_e, &g_page_prod_e_n, L"BUTTON", wl, BS_AUTOCHECKBOX, 0,
                               ox + (i % 5) * 96, oy + 328 + (i / 5) * 24, 88, 22, IDC_PR_VTEC_BASE + i, hwnd, NULL);
    }
    mk_ctrl(g_page_prod_e, &g_page_prod_e_n, L"STATIC", L"PIL Allowlist (comma-sep):", SS_LEFT, 0, ox, oy + 390, 175, 20, 0, hwnd, NULL);
    g_pr_allow = mk_ctrl(g_page_prod_e, &g_page_prod_e_n, L"EDIT", L"", ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, ox + 178, oy + 388, 300, 24, IDC_PR_ALLOW_EDIT, hwnd, NULL);
    mk_ctrl(g_page_prod_e, &g_page_prod_e_n, L"STATIC", L"PIL Denylist (priority):", SS_LEFT, 0, ox, oy + 422, 175, 20, 0, hwnd, NULL);
    g_pr_block = mk_ctrl(g_page_prod_e, &g_page_prod_e_n, L"EDIT", L"", ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, ox + 178, oy + 420, 300, 24, IDC_PR_BLOCK_EDIT, hwnd, NULL);
    mk_ctrl(g_page_prod_e, &g_page_prod_e_n, L"BUTTON", L"Apply Thresholds & Filters", 0, 0, ox + 506, oy + 388, 210, 32, IDC_PR_SAVE_ENTH, hwnd, g_hBold);

    /* ---- Tab 3: Audio & App ---- */
    mk_ctrl(g_page_audio_s, &g_page_audio_s_n, L"STATIC", L"Notifications & Do Not Disturb (Windows 7 - 11):", SS_LEFT, 0, ox, oy, 420, 20, 0, hwnd, g_hBold);
    mk_ctrl(g_page_audio_s, &g_page_audio_s_n, L"BUTTON", L"Enable desktop tray notifications", BS_AUTOCHECKBOX, 0, ox, oy + 24, 290, 22, IDC_AU_NOTIF_EN, hwnd, NULL);
    mk_ctrl(g_page_audio_s, &g_page_audio_s_n, L"BUTTON", L"Bypass Quiet Hours / Focus Assist for Urgent alerts", BS_AUTOCHECKBOX, 0, ox + 300, oy + 24, 380, 22, IDC_AU_BYPASS_DND, hwnd, NULL);
    mk_ctrl(g_page_audio_s, &g_page_audio_s_n, L"BUTTON", L"Open Urgent Always-on-Top Popup Window", BS_AUTOCHECKBOX, 0, ox, oy + 48, 290, 22, IDC_AU_POPUP_URGENT, hwnd, NULL);
    mk_ctrl(g_page_audio_s, &g_page_audio_s_n, L"BUTTON", L"Show VTEC code in notification body", BS_AUTOCHECKBOX, 0, ox + 300, oy + 48, 300, 22, IDC_AU_SHOW_VTEC, hwnd, NULL);

    mk_ctrl(g_page_audio_s, &g_page_audio_s_n, L"STATIC", L"Alert Tones & Volume:", SS_LEFT, 0, ox, oy + 82, 300, 20, 0, hwnd, g_hBold);
    mk_ctrl(g_page_audio_s, &g_page_audio_s_n, L"BUTTON", L"Normal Tone", BS_AUTOCHECKBOX, 0, ox, oy + 108, 120, 22, IDC_AU_NORM_EN, hwnd, NULL);
    g_au_norm_vol = mk_ctrl(g_page_audio_s, &g_page_audio_s_n, TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_AUTOTICKS, 0, ox + 126, oy + 104, 180, 28, IDC_AU_NORM_VOL, hwnd, NULL);
    SendMessageW(g_au_norm_vol, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
    mk_ctrl(g_page_audio_s, &g_page_audio_s_n, L"BUTTON", L"Test", 0, 0, ox + 318, oy + 106, 60, 24, IDC_AU_NORM_TEST, hwnd, NULL);

    mk_ctrl(g_page_audio_s, &g_page_audio_s_n, L"BUTTON", L"Watch Tone", BS_AUTOCHECKBOX, 0, ox, oy + 140, 120, 22, IDC_AU_WATCH_EN, hwnd, NULL);
    g_au_watch_vol = mk_ctrl(g_page_audio_s, &g_page_audio_s_n, TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_AUTOTICKS, 0, ox + 126, oy + 136, 180, 28, IDC_AU_WATCH_VOL, hwnd, NULL);
    SendMessageW(g_au_watch_vol, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
    mk_ctrl(g_page_audio_s, &g_page_audio_s_n, L"BUTTON", L"Test", 0, 0, ox + 318, oy + 138, 60, 24, IDC_AU_WATCH_TEST, hwnd, NULL);

    mk_ctrl(g_page_audio_s, &g_page_audio_s_n, L"BUTTON", L"Urgent Siren", BS_AUTOCHECKBOX, 0, ox, oy + 172, 120, 22, IDC_AU_URG_EN, hwnd, NULL);
    g_au_urg_vol = mk_ctrl(g_page_audio_s, &g_page_audio_s_n, TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_AUTOTICKS, 0, ox + 126, oy + 168, 180, 28, IDC_AU_URG_VOL, hwnd, NULL);
    SendMessageW(g_au_urg_vol, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
    mk_ctrl(g_page_audio_s, &g_page_audio_s_n, L"BUTTON", L"Test", 0, 0, ox + 318, oy + 170, 60, 24, IDC_AU_URG_TEST, hwnd, NULL);
    mk_ctrl(g_page_audio_s, &g_page_audio_s_n, L"BUTTON", L"Stop", 0, 0, ox + 384, oy + 170, 60, 24, IDC_AU_STOP_BTN, hwnd, NULL);

    g_au_urg_style = mk_ctrl(g_page_audio_s, &g_page_audio_s_n, L"COMBOBOX", L"", CBS_DROPDOWNLIST, 0, ox + 456, oy + 170, 195, 120, IDC_AU_URG_STYLE, hwnd, NULL);
    SendMessageW(g_au_urg_style, CB_ADDSTRING, 0, (LPARAM)L"Sweeping Warning Siren");
    SendMessageW(g_au_urg_style, CB_ADDSTRING, 0, (LPARAM)L"EAS Dual-Tone (853/960 Hz)");
    SendMessageW(g_au_urg_style, CB_ADDSTRING, 0, (LPARAM)L"Emergency Klaxon");
    mk_ctrl(g_page_audio_s, &g_page_audio_s_n, L"STATIC", L"Repeats:", SS_LEFT, 0, ox + 662, oy + 173, 56, 20, 0, hwnd, NULL);
    g_au_urg_rep = mk_ctrl(g_page_audio_s, &g_page_audio_s_n, L"EDIT", L"3", ES_NUMBER, WS_EX_CLIENTEDGE, ox + 720, oy + 170, 42, 24, IDC_AU_URG_REPEATS, hwnd, NULL);

    mk_ctrl(g_page_audio_s, &g_page_audio_s_n, L"STATIC", L"Simulate Alert Pipeline (tests notification + tone + popup):", SS_LEFT, 0, ox, oy + 214, 460, 20, 0, hwnd, g_hBold);
    mk_ctrl(g_page_audio_s, &g_page_audio_s_n, L"BUTTON", L"Test Normal (SPS)", 0, 0, ox, oy + 238, 126, 28, IDC_AU_SIM_NORM, hwnd, NULL);
    mk_ctrl(g_page_audio_s, &g_page_audio_s_n, L"BUTTON", L"Test Watch", 0, 0, ox + 134, oy + 238, 100, 28, IDC_AU_SIM_WATCH, hwnd, NULL);
    mk_ctrl(g_page_audio_s, &g_page_audio_s_n, L"BUTTON", L"Test 70mph SVR", 0, 0, ox + 242, oy + 238, 120, 28, IDC_AU_SIM_SVR, hwnd, NULL);
    mk_ctrl(g_page_audio_s, &g_page_audio_s_n, L"BUTTON", L"Test Tornado Warn", 0, 0, ox + 370, oy + 238, 134, 28, IDC_AU_SIM_TOR, hwnd, NULL);
    mk_ctrl(g_page_audio_s, &g_page_audio_s_n, L"BUTTON", L"Test TOR Emergency", 0, 0, ox + 512, oy + 238, 148, 28, IDC_AU_SIM_EMERG, hwnd, NULL);

    mk_ctrl(g_page_audio_s, &g_page_audio_s_n, L"STATIC", L"System Tray & Startup:", SS_LEFT, 0, ox, oy + 282, 300, 20, 0, hwnd, g_hBold);
    mk_ctrl(g_page_audio_s, &g_page_audio_s_n, L"BUTTON", L"Close window to system tray (keep monitoring silently)", BS_AUTOCHECKBOX, 0, ox, oy + 306, 390, 22, IDC_AU_CLOSE_TRAY, hwnd, NULL);
    mk_ctrl(g_page_audio_s, &g_page_audio_s_n, L"BUTTON", L"Start hidden to tray at Windows login", BS_AUTOCHECKBOX, 0, ox + 400, oy + 306, 300, 22, IDC_AU_AUTOSTART, hwnd, NULL);

    /* Audio Enthusiast Extras */
    mk_ctrl(g_page_audio_e, &g_page_audio_e_n, L"STATIC", L"Advanced Enthusiast Controls:", SS_LEFT, 0, ox, oy + 344, 300, 20, 0, hwnd, g_hBold);
    mk_ctrl(g_page_audio_e, &g_page_audio_e_n, L"STATIC", L"Poll (sec):", SS_LEFT, 0, ox, oy + 372, 68, 20, 0, hwnd, NULL);
    g_au_poll = mk_ctrl(g_page_audio_e, &g_page_audio_e_n, L"EDIT", L"15", ES_NUMBER, WS_EX_CLIENTEDGE, ox + 70, oy + 369, 48, 23, IDC_AU_POLL_SEC, hwnd, NULL);
    mk_ctrl(g_page_audio_e, &g_page_audio_e_n, L"BUTTON", L"Sync SBW polygons", BS_AUTOCHECKBOX, 0, ox + 132, oy + 370, 145, 22, IDC_AU_SBW_EN, hwnd, NULL);
    mk_ctrl(g_page_audio_e, &g_page_audio_e_n, L"BUTTON", L"Auto-fetch raw NWS text", BS_AUTOCHECKBOX, 0, ox + 286, oy + 370, 180, 22, IDC_AU_RAW_EN, hwnd, NULL);
    mk_ctrl(g_page_audio_e, &g_page_audio_e_n, L"STATIC", L"Dedupe (sec):", SS_LEFT, 0, ox + 474, oy + 372, 86, 20, 0, hwnd, NULL);
    g_au_dedupe = mk_ctrl(g_page_audio_e, &g_page_audio_e_n, L"EDIT", L"90", ES_NUMBER, WS_EX_CLIENTEDGE, ox + 562, oy + 369, 50, 23, IDC_AU_DEDUPE_SEC, hwnd, NULL);

    mk_ctrl(g_page_audio_e, &g_page_audio_e_n, L"BUTTON", L"Enable Quiet Hours:", BS_AUTOCHECKBOX, 0, ox, oy + 404, 140, 22, IDC_AU_QH_EN, hwnd, NULL);
    g_au_qh_s = mk_ctrl(g_page_audio_e, &g_page_audio_e_n, L"EDIT", L"22:30", 0, WS_EX_CLIENTEDGE, ox + 144, oy + 402, 56, 23, IDC_AU_QH_START, hwnd, NULL);
    mk_ctrl(g_page_audio_e, &g_page_audio_e_n, L"STATIC", L"to", SS_LEFT, 0, ox + 206, oy + 405, 18, 20, 0, hwnd, NULL);
    g_au_qh_e = mk_ctrl(g_page_audio_e, &g_page_audio_e_n, L"EDIT", L"07:00", 0, WS_EX_CLIENTEDGE, ox + 228, oy + 402, 56, 23, IDC_AU_QH_END, hwnd, NULL);
    mk_ctrl(g_page_audio_e, &g_page_audio_e_n, L"BUTTON", L"Allow Urgent during Quiet Hours", BS_AUTOCHECKBOX, 0, ox + 296, oy + 404, 230, 22, IDC_AU_QH_URG, hwnd, NULL);

    mk_ctrl(g_page_audio_e, &g_page_audio_e_n, L"BUTTON", L"Custom Urgent WAV...", 0, 0, ox, oy + 438, 150, 28, IDC_AU_WAV_URG_BTN, hwnd, NULL);
    mk_ctrl(g_page_audio_e, &g_page_audio_e_n, L"BUTTON", L"Reset Built-in Tone", 0, 0, ox + 158, oy + 438, 134, 28, IDC_AU_WAV_CLR_BTN, hwnd, NULL);
    mk_ctrl(g_page_audio_e, &g_page_audio_e_n, L"BUTTON", L"Export CSV...", 0, 0, ox + 310, oy + 438, 108, 28, IDC_AU_EXPORT_CSV, hwnd, NULL);
    mk_ctrl(g_page_audio_e, &g_page_audio_e_n, L"BUTTON", L"Apply Advanced Settings", 0, 0, ox + 436, oy + 438, 182, 28, IDC_AU_SAVE_ADV, hwnd, g_hBold);
}

static void export_history_csv(HWND hwnd) {
    wchar_t path[MAX_PATH] = L"iem-alerts.csv";
    OPENFILENAMEW ofn;
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFilter = L"CSV Files (*.csv)\0*.csv\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_OVERWRITEPROMPT;
    ofn.lpstrDefExt = L"csv";
    if (!GetSaveFileNameW(&ofn)) return;

    FILE *fp = _wfopen(path, L"wb");
    if (!fp) return;
    fprintf(fp, "ts_utc,wfo,room,pil,vtec_key,priority,matched_area,title,summary\r\n");
    EnterCriticalSection(&g_lock);
    for (int i = 0; i < g_history_count; i++) {
        const AlertRecord *a = &g_history[i];
        fprintf(fp, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",%d,\"%s\",\"%s\"\r\n",
                a->ts_utc, a->wfo, a->room, a->pil, a->vtec_key, priority_label(a->priority),
                a->matched_area, a->title, a->summary);
    }
    LeaveCriticalSection(&g_lock);
    fclose(fp);
    MessageBoxW(hwnd, L"Alert history exported to CSV.", L"IEM Alert Monitor", MB_OK | MB_ICONINFORMATION);
}

static void trigger_simulation(const char *preset) {
    AlertRecord a;
    EnterCriticalSection(&g_lock);
    build_simulated_alert(preset, &g_cfg, (double)time(NULL), &a);
    LeaveCriticalSection(&g_lock);
    push_history(&a);
    dispatch_alert(&a, a.priority);
    refresh_alerts_ui();
    update_header_ui();
}

static void show_tray_menu(HWND hwnd) {
    HMENU menu = CreatePopupMenu();
    wchar_t st_buf[128];
    u8_to_w(g_status_text, st_buf, 128);
    AppendMenuW(menu, MF_STRING | MF_GRAYED, 0, st_buf);
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, IDM_OPEN, L"Open IEM Alert Monitor");
    AppendMenuW(menu, MF_STRING, IDM_REFRESH, L"Refresh Now");
    if (win_audio_is_playing()) AppendMenuW(menu, MF_STRING, IDM_STOP_ALARM, L"Stop Active Alarm");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING | (g_cfg.paused ? MF_CHECKED : 0), IDM_PAUSE, L"Pause Notifications");
    AppendMenuW(menu, MF_STRING | (g_cfg.enthusiast_mode ? MF_CHECKED : 0), IDM_ENTH, L"Weather Enthusiast Mode");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, IDM_TEST_NORM, L"Send Test Normal Alert");
    AppendMenuW(menu, MF_STRING, IDM_TEST_URG, L"Send Test Urgent Tornado Alert");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, IDM_QUIT, L"Quit");

    POINT pt;
    GetCursorPos(&pt);
    SetForegroundWindow(hwnd);
    TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, hwnd, NULL);
    PostMessageW(hwnd, WM_NULL, 0, 0);
    DestroyMenu(menu);
}

static void quit_app(void) {
    g_quitting = 1;
    SetEvent(g_poll_event);
    win_audio_stop();
    tray_remove();
    save_config();
    DestroyWindow(g_hMain);
}

static LRESULT CALLBACK main_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == g_wmTaskbarCreated && g_wmTaskbarCreated != 0) {
        g_tray_added = 0;
        tray_update();
        return 0;
    }
    switch (msg) {
        case WM_CREATE:
            g_hMain = hwnd;
            build_main_controls(hwnd);
            update_tab_visibility();
            refresh_alerts_ui();
            refresh_areas_ui();
            refresh_products_ui();
            refresh_audio_ui();
            update_header_ui();
            tray_update();
            SetTimer(hwnd, TIMER_UI_TICK, 700, NULL);
            return 0;

        case WM_TIMER:
            if (wp == TIMER_UI_TICK && g_hdr_stop) {
                EnableWindow(g_hdr_stop, win_audio_is_playing());
            }
            return 0;

        case WM_APP_TRAY:
            if (lp == WM_LBUTTONUP || lp == WM_LBUTTONDBLCLK) {
                if (IsWindowVisible(hwnd)) {
                    ShowWindow(hwnd, SW_HIDE);
                } else {
                    ShowWindow(hwnd, SW_SHOW);
                    SetForegroundWindow(hwnd);
                }
            } else if (lp == WM_RBUTTONUP || lp == WM_CONTEXTMENU) {
                show_tray_menu(hwnd);
            }
            return 0;

        case WM_APP_SHOW_SELF:
            ShowWindow(hwnd, SW_SHOW);
            SetForegroundWindow(hwnd);
            return 0;

        case WM_APP_NEW_ALERT:
            refresh_alerts_ui();
            update_header_ui();
            tray_update();
            return 0;

        case WM_APP_STATE:
            update_header_ui();
            refresh_alerts_ui();
            tray_update();
            return 0;

        case WM_APP_CATALOG_DONE:
            refresh_areas_ui();
            return 0;

        case WM_APP_URGENT_POPUP: {
            AlertRecord *a = (AlertRecord *)lp;
            if (a) { open_urgent_popup(a); free(a); }
            return 0;
        }

        case WM_NOTIFY: {
            NMHDR *nm = (NMHDR *)lp;
            if (nm->idFrom == IDC_TABS && nm->code == TCN_SELCHANGE) {
                g_cur_tab = TabCtrl_GetCurSel(g_tab_ctrl);
                update_tab_visibility();
            } else if (nm->idFrom == IDC_AL_LIST && nm->code == NM_DBLCLK) {
                int sel = ListView_GetNextItem(g_al_list, -1, LVNI_SELECTED);
                if (sel >= 0) {
                    EnterCriticalSection(&g_lock);
                    AlertRecord copy = g_history[g_displayed_map[sel]];
                    LeaveCriticalSection(&g_lock);
                    show_alert_detail(hwnd, &copy);
                }
            } else if (nm->idFrom == IDC_PR_ENTH_LIST && nm->code == LVN_ITEMCHANGED) {
                int sel = ListView_GetNextItem(g_pr_enth_list, -1, LVNI_SELECTED);
                if (sel >= 0 && sel < MAX_ENTH_PRODUCTS) {
                    SendMessageW(g_pr_enth_prio, CB_SETCURSEL, (WPARAM)g_cfg.enth_rules[sel].priority, 0);
                    SendMessageW(g_pr_enth_scope, CB_SETCURSEL, (WPARAM)(g_cfg.enth_rules[sel].scope == SCOPE_COUNTY ? 0 : 1), 0);
                }
            } else if (nm->idFrom == IDC_PR_ENTH_LIST && nm->code == NM_DBLCLK) {
                int sel = ListView_GetNextItem(g_pr_enth_list, -1, LVNI_SELECTED);
                if (sel >= 0 && sel < MAX_ENTH_PRODUCTS) {
                    g_cfg.enth_rules[sel].enabled = !g_cfg.enth_rules[sel].enabled;
                    save_config();
                    refresh_products_ui();
                }
            }
            return 0;
        }

        case WM_HSCROLL: {
            HWND h = (HWND)lp;
            if (h == g_au_norm_vol) g_cfg.audio_normal_vol = (float)SendMessageW(h, TBM_GETPOS, 0, 0) / 100.0f;
            else if (h == g_au_watch_vol) g_cfg.audio_watch_vol = (float)SendMessageW(h, TBM_GETPOS, 0, 0) / 100.0f;
            else if (h == g_au_urg_vol) g_cfg.audio_urgent_vol = (float)SendMessageW(h, TBM_GETPOS, 0, 0) / 100.0f;
            save_config();
            return 0;
        }

        case WM_COMMAND: {
            int id = LOWORD(wp);
            int code = HIWORD(wp);

            /* Simple product checkboxes */
            if (id >= IDC_PR_SIMPLE_BASE && id < IDC_PR_SIMPLE_BASE + MAX_SIMPLE_GROUPS) {
                int gi = id - IDC_PR_SIMPLE_BASE;
                g_cfg.simple_enabled[gi] = IsDlgButtonChecked(hwnd, id) == BST_CHECKED;
                save_config();
                return 0;
            }
            /* VTEC checkboxes */
            if (id >= IDC_PR_VTEC_BASE && id < IDC_PR_VTEC_BASE + MAX_VTEC_ACTIONS) {
                int vi = id - IDC_PR_VTEC_BASE;
                g_cfg.vtec_action_enabled[vi] = IsDlgButtonChecked(hwnd, id) == BST_CHECKED;
                save_config();
                return 0;
            }

            switch (id) {
                case IDC_HDR_ENTH:
                case IDM_ENTH:
                    g_cfg.enthusiast_mode = (id == IDM_ENTH) ? !g_cfg.enthusiast_mode : (IsDlgButtonChecked(hwnd, IDC_HDR_ENTH) == BST_CHECKED);
                    save_config();
                    update_tab_visibility();
                    update_header_ui();
                    tray_update();
                    SetEvent(g_poll_event);
                    break;
                case IDC_HDR_REFRESH:
                case IDM_REFRESH:
                    SetEvent(g_poll_event);
                    break;
                case IDC_HDR_PAUSE:
                case IDM_PAUSE:
                    g_cfg.paused = !g_cfg.paused;
                    save_config();
                    update_header_ui();
                    tray_update();
                    break;
                case IDC_HDR_STOP_ALARM:
                case IDC_AU_STOP_BTN:
                case IDM_STOP_ALARM:
                    win_audio_stop();
                    update_header_ui();
                    break;
                case IDM_OPEN:
                    ShowWindow(hwnd, SW_SHOW);
                    SetForegroundWindow(hwnd);
                    break;
                case IDM_TEST_NORM:
                case IDC_AU_SIM_NORM:
                    trigger_simulation("normal");
                    break;
                case IDC_AU_SIM_WATCH:
                    trigger_simulation("watch");
                    break;
                case IDC_AU_SIM_SVR:
                    trigger_simulation("svr");
                    break;
                case IDM_TEST_URG:
                case IDC_AU_SIM_TOR:
                    trigger_simulation("tor");
                    break;
                case IDC_AU_SIM_EMERG:
                    trigger_simulation("tor_emergency");
                    break;
                case IDM_QUIT:
                    quit_app();
                    break;

                /* Alerts Tab */
                case IDC_AL_FLT_ALL: g_alert_filter = 0; refresh_alerts_ui(); break;
                case IDC_AL_FLT_COUNTY: g_alert_filter = 1; refresh_alerts_ui(); break;
                case IDC_AL_FLT_URGENT: g_alert_filter = 2; refresh_alerts_ui(); break;
                case IDC_AL_FLT_NOTIF: g_alert_filter = 3; refresh_alerts_ui(); break;
                case IDC_AL_SEARCH:
                    if (code == EN_CHANGE) refresh_alerts_ui();
                    break;
                case IDC_AL_VIEW_BTN: {
                    int sel = ListView_GetNextItem(g_al_list, -1, LVNI_SELECTED);
                    if (sel >= 0) {
                        EnterCriticalSection(&g_lock);
                        AlertRecord copy = g_history[g_displayed_map[sel]];
                        LeaveCriticalSection(&g_lock);
                        show_alert_detail(hwnd, &copy);
                    }
                    break;
                }
                case IDC_AL_CLEAR_BTN:
                    EnterCriticalSection(&g_lock);
                    g_history_count = 0;
                    LeaveCriticalSection(&g_lock);
                    refresh_alerts_ui();
                    break;

                /* Areas Tab */
                case IDC_AR_PICK_PRIMARY: open_picker(0, 0); break;
                case IDC_AR_CLEAR_PRIMARY:
                    g_cfg.has_primary_county = 0;
                    memset(&g_cfg.primary_county, 0, sizeof(g_cfg.primary_county));
                    save_config(); refresh_areas_ui(); tray_update();
                    break;
                case IDC_AR_AUTOLINK_ZONE:
                    g_cfg.auto_link_zone = IsDlgButtonChecked(hwnd, id) == BST_CHECKED;
                    save_config();
                    break;
                case IDC_AR_SCOPE_COMBO:
                    if (code == CBN_SELCHANGE) {
                        g_cfg.simple_scope = (AreaScope)SendMessageW(g_ar_scope, CB_GETCURSEL, 0, 0);
                        save_config();
                    }
                    break;
                case IDC_AR_WFO_ADD: open_picker(2, 3); break;
                case IDC_AR_WFO_RM: {
                    int sel = (int)SendMessageW(g_ar_wfo_list, LB_GETCURSEL, 0, 0);
                    if (sel >= 0 && sel < g_cfg.wfo_count) {
                        config_remove_wfo(&g_cfg, g_cfg.wfos[sel]);
                        save_config(); refresh_areas_ui(); tray_update(); SetEvent(g_poll_event);
                    }
                    break;
                }
                case IDC_AR_CAT_REFRESH: {
                    HANDLE t = CreateThread(NULL, 0, catalog_refresh_proc, NULL, 0, NULL);
                    if (t) CloseHandle(t);
                    break;
                }
                case IDC_AR_EXTRA_ADD_C: open_picker(0, 1); break;
                case IDC_AR_EXTRA_ADD_Z: open_picker(1, 2); break;
                case IDC_AR_EXTRA_RM: {
                    int sel = (int)SendMessageW(g_ar_extra_list, LB_GETCURSEL, 0, 0);
                    if (sel >= 0) {
                        if (sel < g_cfg.watched_county_count) {
                            memmove(&g_cfg.watched_counties[sel], &g_cfg.watched_counties[sel + 1],
                                    (size_t)(g_cfg.watched_county_count - sel - 1) * sizeof(AreaItem));
                            g_cfg.watched_county_count--;
                        } else {
                            int zi = sel - g_cfg.watched_county_count;
                            if (zi < g_cfg.watched_zone_count) {
                                memmove(&g_cfg.watched_zones[zi], &g_cfg.watched_zones[zi + 1],
                                        (size_t)(g_cfg.watched_zone_count - zi - 1) * sizeof(AreaItem));
                                g_cfg.watched_zone_count--;
                            }
                        }
                        save_config(); refresh_areas_ui();
                    }
                    break;
                }
                case IDC_AR_NAT_SPC: g_cfg.nat_spc = IsDlgButtonChecked(hwnd, id) == BST_CHECKED; save_config(); SetEvent(g_poll_event); break;
                case IDC_AR_NAT_WPC: g_cfg.nat_wpc = IsDlgButtonChecked(hwnd, id) == BST_CHECKED; save_config(); SetEvent(g_poll_event); break;
                case IDC_AR_NAT_NHC: g_cfg.nat_nhc = IsDlgButtonChecked(hwnd, id) == BST_CHECKED; save_config(); SetEvent(g_poll_event); break;
                case IDC_AR_NAT_BOTSTALK: g_cfg.nat_botstalk = IsDlgButtonChecked(hwnd, id) == BST_CHECKED; save_config(); SetEvent(g_poll_event); break;
                case IDC_AR_NAT_STATEFLT: g_cfg.filter_national_by_state = IsDlgButtonChecked(hwnd, id) == BST_CHECKED; save_config(); break;

                /* Products Enthusiast */
                case IDC_PR_ENTH_TOGGLE: {
                    int sel = ListView_GetNextItem(g_pr_enth_list, -1, LVNI_SELECTED);
                    if (sel >= 0 && sel < MAX_ENTH_PRODUCTS) {
                        g_cfg.enth_rules[sel].enabled = !g_cfg.enth_rules[sel].enabled;
                        save_config(); refresh_products_ui();
                    }
                    break;
                }
                case IDC_PR_ENTH_PRIO:
                    if (code == CBN_SELCHANGE) {
                        int sel = ListView_GetNextItem(g_pr_enth_list, -1, LVNI_SELECTED);
                        if (sel >= 0 && sel < MAX_ENTH_PRODUCTS) {
                            g_cfg.enth_rules[sel].priority = (AlertPriority)SendMessageW(g_pr_enth_prio, CB_GETCURSEL, 0, 0);
                            save_config(); refresh_products_ui();
                        }
                    }
                    break;
                case IDC_PR_ENTH_SCOPE:
                    if (code == CBN_SELCHANGE) {
                        int sel = ListView_GetNextItem(g_pr_enth_list, -1, LVNI_SELECTED);
                        if (sel >= 0 && sel < MAX_ENTH_PRODUCTS) {
                            g_cfg.enth_rules[sel].scope = SendMessageW(g_pr_enth_scope, CB_GETCURSEL, 0, 0) == 0 ? SCOPE_COUNTY : SCOPE_WFO;
                            save_config(); refresh_products_ui();
                        }
                    }
                    break;
                case IDC_PR_ENTH_PRESET_SEV:
                    for (int i = 0; i < MAX_ENTH_PRODUCTS; i++) {
                        const char *k = ENTH_PRODUCT_DEFS[i].key;
                        g_cfg.enth_rules[i].enabled = (strcmp(k,"TOR")==0||strcmp(k,"SVR")==0||strcmp(k,"FFW")==0||
                            strcmp(k,"SQW")==0||strcmp(k,"EWW")==0||strcmp(k,"DSW")==0||strcmp(k,"WCN")==0||strcmp(k,"SEL")==0);
                    }
                    save_config(); refresh_products_ui(); break;
                case IDC_PR_ENTH_PRESET_DEF:
                    for (int i = 0; i < MAX_ENTH_PRODUCTS; i++) {
                        g_cfg.enth_rules[i].enabled = ENTH_PRODUCT_DEFS[i].default_enabled;
                        g_cfg.enth_rules[i].priority = ENTH_PRODUCT_DEFS[i].default_priority;
                        g_cfg.enth_rules[i].scope = ENTH_PRODUCT_DEFS[i].default_scope;
                    }
                    save_config(); refresh_products_ui(); break;
                case IDC_PR_ESC_EMERG: g_cfg.esc_emergency = IsDlgButtonChecked(hwnd, id) == BST_CHECKED; save_config(); break;
                case IDC_PR_ESC_PDS: g_cfg.esc_pds = IsDlgButtonChecked(hwnd, id) == BST_CHECKED; save_config(); break;
                case IDC_PR_ESC_OBS: g_cfg.esc_obs_tornado = IsDlgButtonChecked(hwnd, id) == BST_CHECKED; save_config(); break;
                case IDC_PR_ESC_DESTR: g_cfg.esc_destructive = IsDlgButtonChecked(hwnd, id) == BST_CHECKED; save_config(); break;
                case IDC_PR_ESC_CONS: g_cfg.esc_considerable = IsDlgButtonChecked(hwnd, id) == BST_CHECKED; save_config(); break;
                case IDC_PR_SVR_GATE: g_cfg.svr_only_significant = IsDlgButtonChecked(hwnd, id) == BST_CHECKED; save_config(); break;
                case IDC_PR_SAVE_ENTH: {
                    wchar_t wb[256];
                    GetWindowTextW(g_pr_esc_wind, wb, 32); g_cfg.esc_wind_mph = _wtoi(wb);
                    GetWindowTextW(g_pr_esc_hail, wb, 32); g_cfg.esc_hail_in = _wtof(wb);
                    GetWindowTextW(g_pr_asos_min, wb, 32); g_cfg.asos_min_gust_mph = _wtoi(wb);
                    GetWindowTextW(g_pr_allow, wb, 256); w_to_u8(wb, g_cfg.custom_pil_allow, 256);
                    GetWindowTextW(g_pr_block, wb, 256); w_to_u8(wb, g_cfg.custom_pil_block, 256);
                    save_config();
                    MessageBoxW(hwnd, L"Enthusiast filters saved.", L"IEM Alert Monitor", MB_OK | MB_ICONINFORMATION);
                    break;
                }

                /* Audio & App */
                case IDC_AU_NOTIF_EN: g_cfg.notif_enabled = IsDlgButtonChecked(hwnd, id) == BST_CHECKED; save_config(); break;
                case IDC_AU_BYPASS_DND: g_cfg.bypass_dnd = IsDlgButtonChecked(hwnd, id) == BST_CHECKED; save_config(); break;
                case IDC_AU_POPUP_URGENT: g_cfg.urgent_popup_window = IsDlgButtonChecked(hwnd, id) == BST_CHECKED; save_config(); break;
                case IDC_AU_SHOW_VTEC: g_cfg.show_vtec_in_body = IsDlgButtonChecked(hwnd, id) == BST_CHECKED; save_config(); break;
                case IDC_AU_NORM_EN: g_cfg.audio_normal_enabled = IsDlgButtonChecked(hwnd, id) == BST_CHECKED; save_config(); break;
                case IDC_AU_WATCH_EN: g_cfg.audio_watch_enabled = IsDlgButtonChecked(hwnd, id) == BST_CHECKED; save_config(); break;
                case IDC_AU_URG_EN: g_cfg.audio_urgent_enabled = IsDlgButtonChecked(hwnd, id) == BST_CHECKED; save_config(); break;
                case IDC_AU_NORM_TEST: win_audio_play_tier(PRIO_NORMAL, 0, &g_cfg); break;
                case IDC_AU_WATCH_TEST: win_audio_play_tier(PRIO_HIGH, 0, &g_cfg); break;
                case IDC_AU_URG_TEST: win_audio_play_tier(PRIO_URGENT, 0, &g_cfg); break;
                case IDC_AU_URG_STYLE:
                    if (code == CBN_SELCHANGE) {
                        g_cfg.audio_urgent_style = (int)SendMessageW(g_au_urg_style, CB_GETCURSEL, 0, 0);
                        save_config();
                    }
                    break;
                case IDC_AU_URG_REPEATS:
                    if (code == EN_CHANGE) {
                        wchar_t wb[16]; GetWindowTextW(g_au_urg_rep, wb, 16);
                        int r = _wtoi(wb);
                        if (r >= 1 && r <= 6) { g_cfg.audio_urgent_repeats = r; save_config(); }
                    }
                    break;
                case IDC_AU_CLOSE_TRAY: g_cfg.close_to_tray = IsDlgButtonChecked(hwnd, id) == BST_CHECKED; save_config(); break;
                case IDC_AU_AUTOSTART:
                    g_cfg.autostart = IsDlgButtonChecked(hwnd, id) == BST_CHECKED;
                    sync_autostart_reg(g_cfg.autostart);
                    save_config();
                    break;
                case IDC_AU_SBW_EN: g_cfg.enable_sbw_sync = IsDlgButtonChecked(hwnd, id) == BST_CHECKED; save_config(); break;
                case IDC_AU_RAW_EN: g_cfg.auto_fetch_nwstext = IsDlgButtonChecked(hwnd, id) == BST_CHECKED; save_config(); break;
                case IDC_AU_QH_EN: g_cfg.quiet_hours_enabled = IsDlgButtonChecked(hwnd, id) == BST_CHECKED; save_config(); break;
                case IDC_AU_QH_URG: g_cfg.quiet_allow_urgent = IsDlgButtonChecked(hwnd, id) == BST_CHECKED; save_config(); break;
                case IDC_AU_WAV_URG_BTN: {
                    wchar_t path[MAX_PATH] = {0};
                    OPENFILENAMEW ofn; memset(&ofn, 0, sizeof(ofn));
                    ofn.lStructSize = sizeof(ofn); ofn.hwndOwner = hwnd;
                    ofn.lpstrFilter = L"WAV Audio (*.wav)\0*.wav\0All Files (*.*)\0*.*\0";
                    ofn.lpstrFile = path; ofn.nMaxFile = MAX_PATH;
                    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
                    if (GetOpenFileNameW(&ofn)) {
                        w_to_u8(path, g_cfg.audio_urgent_path, sizeof(g_cfg.audio_urgent_path));
                        save_config();
                    }
                    break;
                }
                case IDC_AU_WAV_CLR_BTN:
                    g_cfg.audio_urgent_path[0] = '\0';
                    save_config();
                    break;
                case IDC_AU_EXPORT_CSV: export_history_csv(hwnd); break;
                case IDC_AU_SAVE_ADV: {
                    wchar_t wb[32];
                    GetWindowTextW(g_au_poll, wb, 32);
                    int p = _wtoi(wb); if (p < 5) p = 5; if (p > 300) p = 300;
                    g_cfg.poll_interval_sec = p;
                    GetWindowTextW(g_au_dedupe, wb, 32); g_cfg.dedupe_window_sec = _wtoi(wb);
                    GetWindowTextW(g_au_qh_s, wb, 32); w_to_u8(wb, g_cfg.quiet_start, 8);
                    GetWindowTextW(g_au_qh_e, wb, 32); w_to_u8(wb, g_cfg.quiet_end, 8);
                    save_config();
                    SetEvent(g_poll_event);
                    MessageBoxW(hwnd, L"Advanced settings applied.", L"IEM Alert Monitor", MB_OK | MB_ICONINFORMATION);
                    break;
                }
            }
            return 0;
        }

        case WM_CLOSE:
            if (g_cfg.close_to_tray && !g_quitting) {
                ShowWindow(hwnd, SW_HIDE);
                return 0;
            }
            quit_app();
            return 0;

        case WM_DESTROY:
            KillTimer(hwnd, TIMER_UI_TICK);
            tray_remove();
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE _prev, LPWSTR cmdLine, int _cmdShow) {
    (void)_prev; (void)_cmdShow;
    g_hInst = hInst;
    int start_bg = (cmdLine && wcsstr(cmdLine, L"--background") != NULL);

    HANDLE hMutex = CreateMutexW(NULL, TRUE, L"Local\\IEMAlertMonitor_SingleInstance");
    if (hMutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND existing = FindWindowW(L"IEMAlertMonitorWndClass", NULL);
        if (existing && !start_bg) PostMessageW(existing, WM_APP_SHOW_SELF, 0, 0);
        CloseHandle(hMutex);
        return 0;
    }

    INITCOMMONCONTROLSEX icc;
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_TAB_CLASSES | ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icc);

    InitializeCriticalSection(&g_lock);
    win_audio_init();
    init_paths();
    config_init_defaults(&g_cfg);
    catalog_init_fallback(&g_cat);

    size_t clen = 0;
    char *cjs = read_file_all(g_cfg_path, &clen);
    if (cjs) { config_load_json(&g_cfg, cjs, clen); free(cjs); }
    char *wjs = read_file_all(g_cat_wfo_path, &clen);
    if (wjs) { catalog_parse_wfos_json(&g_cat, wjs, clen); free(wjs); }
    char *ujs = read_file_all(g_cat_ugc_path, &clen);
    if (ujs) { catalog_parse_ugcs_json(&g_cat, ujs, clen); free(ujs); }

    NONCLIENTMETRICSW ncm; memset(&ncm, 0, sizeof(ncm)); ncm.cbSize = sizeof(ncm);
    if (SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0)) {
        g_hFont = CreateFontIndirectW(&ncm.lfMessageFont);
        LOGFONTW bf = ncm.lfMessageFont; bf.lfWeight = FW_BOLD;
        g_hBold = CreateFontIndirectW(&bf);
        LOGFONTW tf = ncm.lfMessageFont; tf.lfWeight = FW_BOLD; tf.lfHeight = (LONG)(tf.lfHeight * 1.45);
        g_hTitle = CreateFontIndirectW(&tf);
    } else {
        g_hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
        g_hBold = g_hFont;
        g_hTitle = g_hFont;
    }
    g_hMono = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, ANSI_CHARSET,
                          OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                          FIXED_PITCH | FF_MODERN, L"Consolas");

    g_icons[0] = LoadIconW(hInst, MAKEINTRESOURCEW(IDI_NORMAL));
    g_icons[1] = LoadIconW(hInst, MAKEINTRESOURCEW(IDI_ADVISORY));
    g_icons[2] = LoadIconW(hInst, MAKEINTRESOURCEW(IDI_URGENT));
    g_icons[3] = LoadIconW(hInst, MAKEINTRESOURCEW(IDI_PAUSED));
    g_wmTaskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");

    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.hIcon = g_icons[0];
    wc.hIconSm = g_icons[0];
    wc.lpfnWndProc = main_wnd_proc;
    wc.lpszClassName = L"IEMAlertMonitorWndClass";
    RegisterClassExW(&wc);

    wc.lpfnWndProc = picker_proc;
    wc.lpszClassName = L"IEMAlertPickerClass";
    RegisterClassExW(&wc);

    wc.lpfnWndProc = detail_proc;
    wc.lpszClassName = L"IEMAlertDetailClass";
    RegisterClassExW(&wc);

    wc.lpfnWndProc = urgent_popup_proc;
    wc.lpszClassName = L"IEMAlertPopupClass";
    RegisterClassExW(&wc);

    HWND hMain = CreateWindowExW(
        0, L"IEMAlertMonitorWndClass", L"IEM Alert Monitor",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 862, 628,
        NULL, NULL, hInst, NULL
    );
    if (!start_bg) ShowWindow(hMain, SW_SHOW);

    g_poll_event = CreateEventW(NULL, FALSE, FALSE, NULL);
    g_poll_thread = CreateThread(NULL, 0, poll_thread_proc, NULL, 0, NULL);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (g_poll_thread) {
        g_quitting = 1;
        SetEvent(g_poll_event);
        WaitForSingleObject(g_poll_thread, 2500);
        CloseHandle(g_poll_thread);
    }
    if (g_poll_event) CloseHandle(g_poll_event);
    win_audio_shutdown();
    catalog_free(&g_cat);
    DeleteCriticalSection(&g_lock);
    if (hMutex) CloseHandle(hMutex);
    return 0;
}
