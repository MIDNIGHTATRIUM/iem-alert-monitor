#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include "core.h"
#include "json_mini.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const SimpleGroupDef SIMPLE_GROUP_DEFS[MAX_SIMPLE_GROUPS] = {
    { "tornado_warning",       "Tornado Warnings",             "TOR / TO.W - life-threatening rotation", PRIO_URGENT, 1 },
    { "severe_tstorm_warning", "Severe Thunderstorm Warnings", "SVR / SV.W - destructive wind or hail",  PRIO_URGENT, 1 },
    { "flash_flood_warning",   "Flash Flood Warnings",         "FFW / FF.W - rapid dangerous flooding",  PRIO_URGENT, 1 },
    { "extreme_warnings",      "Extreme & Special Warnings",   "SQW, EWW, Hurricane, Storm Surge, Tsunami, Dust", PRIO_URGENT, 1 },
    { "marine_warnings",       "Special Marine & Gale",        "SMW, Gale, Storm, Hazardous Seas",       PRIO_HIGH,   0 },
    { "watches",               "Severe, Flood & Winter Watches","TO.A, SV.A, FF.A, WS.A, HU.A",          PRIO_HIGH,   1 },
    { "winter_weather",        "Winter Warnings & Advisories", "BZ.W, WS.W, IS.W, LE.W, WW.Y, Cold",     PRIO_HIGH,   1 },
    { "flood_hydro",           "Flood Warnings & Advisories",  "River/Areal Flood warnings & advisories",PRIO_NORMAL, 1 },
    { "advisories_sps",        "Other Advisories & SPS",       "Wind, Heat, Freeze, Red Flag, Fog, SPS", PRIO_NORMAL, 1 },
    { "lsr",                   "Local Storm Reports (LSR)",    "Spotter reports of hail, wind, snow",    PRIO_NORMAL, 0 },
    { "discussions",           "Outlooks & Discussions",       "HWO & Area Forecast Discussion (AFD)",   PRIO_NORMAL, 0 }
};

const EnthProductDef ENTH_PRODUCT_DEFS[MAX_ENTH_PRODUCTS] = {
    { "TOR",  "Tornado Warning (TOR / TO.W)",              "Severe Warnings",       1, PRIO_URGENT, SCOPE_COUNTY },
    { "SVR",  "Severe Thunderstorm Warning (SVR / SV.W)",  "Severe Warnings",       1, PRIO_URGENT, SCOPE_COUNTY },
    { "FFW",  "Flash Flood Warning (FFW / FF.W)",          "Severe Warnings",       1, PRIO_URGENT, SCOPE_COUNTY },
    { "SVS",  "Severe Weather Statement (SVS)",            "Severe Warnings",       1, PRIO_NORMAL, SCOPE_COUNTY },
    { "FFS",  "Flash Flood Statement (FFS)",               "Severe Warnings",       1, PRIO_NORMAL, SCOPE_COUNTY },
    { "SQW",  "Snow Squall Warning (SQW / SQ.W)",          "Severe Warnings",       1, PRIO_URGENT, SCOPE_COUNTY },
    { "EWW",  "Extreme Wind Warning (EWW / EW.W)",         "Severe Warnings",       1, PRIO_URGENT, SCOPE_COUNTY },
    { "DSW",  "Dust Storm Warning (DSW / DS.W)",           "Severe Warnings",       1, PRIO_URGENT, SCOPE_COUNTY },
    { "SMW",  "Special Marine Warning (SMW / MA.W)",       "Marine & Tropical",     0, PRIO_HIGH,   SCOPE_WFO },
    { "TSU",  "Tsunami Message (TSU / TS.W)",              "Marine & Tropical",     1, PRIO_URGENT, SCOPE_WFO },
    { "WCN",  "Watch County Notification (WCN)",           "Watches & Advisories",  1, PRIO_HIGH,   SCOPE_COUNTY },
    { "SEL",  "Severe Weather Watch (SEL / SPC)",          "Watches & Advisories",  1, PRIO_HIGH,   SCOPE_WFO },
    { "SAW",  "Watch Preliminary Notice (SAW / SPC)",      "Watches & Advisories",  0, PRIO_NORMAL, SCOPE_WFO },
    { "WOU",  "Watch Outline Update (WOU / SPC)",          "Watches & Advisories",  0, PRIO_NORMAL, SCOPE_WFO },
    { "WSW",  "Winter Weather Message (WSW)",              "Watches & Advisories",  1, PRIO_HIGH,   SCOPE_COUNTY },
    { "NPW",  "Non-Precip Weather Message (NPW)",          "Watches & Advisories",  1, PRIO_NORMAL, SCOPE_COUNTY },
    { "FLW",  "Flood Warning (FLW)",                       "Hydro",                 1, PRIO_HIGH,   SCOPE_COUNTY },
    { "FLS",  "Flood Statement / Advisory (FLS)",          "Hydro",                 1, PRIO_NORMAL, SCOPE_COUNTY },
    { "FFA",  "Flood Watch (FFA)",                         "Hydro",                 1, PRIO_NORMAL, SCOPE_COUNTY },
    { "RFW",  "Red Flag / Fire Weather (RFW)",             "Watches & Advisories",  1, PRIO_NORMAL, SCOPE_COUNTY },
    { "CFW",  "Coastal / Lakeshore Flood (CFW)",           "Marine & Tropical",     0, PRIO_NORMAL, SCOPE_COUNTY },
    { "MWW",  "Marine Weather Message (MWW)",              "Marine & Tropical",     0, PRIO_NORMAL, SCOPE_WFO },
    { "MWS",  "Marine Weather Statement (MWS)",            "Marine & Tropical",     0, PRIO_SILENT, SCOPE_WFO },
    { "SPS",  "Special Weather Statement (SPS)",           "Statements & Reports",  1, PRIO_NORMAL, SCOPE_COUNTY },
    { "LSR",  "Local Storm Report (LSR)",                  "Statements & Reports",  0, PRIO_NORMAL, SCOPE_WFO },
    { "ASOS", "IEMBot ASOS Reports (gusts/extremes)",      "Statements & Reports",  0, PRIO_NORMAL, SCOPE_WFO },
    { "PNS",  "Public Information Statement (PNS)",        "Statements & Reports",  0, PRIO_NORMAL, SCOPE_WFO },
    { "HWO",  "Hazardous Weather Outlook (HWO)",           "Discussions & Outlooks",0, PRIO_NORMAL, SCOPE_WFO },
    { "AFD",  "Area Forecast Discussion (AFD)",            "Discussions & Outlooks",0, PRIO_NORMAL, SCOPE_WFO },
    { "NOW",  "Short Term Forecast (NOW)",                 "Discussions & Outlooks",0, PRIO_SILENT, SCOPE_WFO },
    { "RWS",  "Regional Weather Summary (RWS)",            "Discussions & Outlooks",0, PRIO_SILENT, SCOPE_WFO },
    { "MCD",  "SPC Mesoscale Discussion (SWOMCD)",         "National Centers",      0, PRIO_HIGH,   SCOPE_WFO },
    { "PTS",  "SPC Convective Outlook (PTS / SWODY)",      "National Centers",      0, PRIO_NORMAL, SCOPE_WFO },
    { "PFW",  "SPC Fire Weather Outlook (PFW)",            "National Centers",      0, PRIO_SILENT, SCOPE_WFO },
    { "MPD",  "WPC Mesoscale Precip Discussion (MPD)",     "National Centers",      0, PRIO_NORMAL, SCOPE_WFO },
    { "PMD",  "WPC Forecast Discussions (PMD)",            "National Centers",      0, PRIO_SILENT, SCOPE_WFO },
    { "TCP",  "NHC Tropical Public Advisory (TCP)",        "National Centers",      0, PRIO_HIGH,   SCOPE_WFO },
    { "TCD",  "NHC Tropical Discussion (TCD)",             "National Centers",      0, PRIO_NORMAL, SCOPE_WFO },
    { "TWO",  "NHC Tropical Weather Outlook (TWO)",        "National Centers",      0, PRIO_NORMAL, SCOPE_WFO },
    { "TWD",  "NHC Tropical Weather Discussion (TWD)",     "National Centers",      0, PRIO_SILENT, SCOPE_WFO },
    { "CLI",  "Daily Climate Report (CLI)",                "Routine & Aviation",    0, PRIO_SILENT, SCOPE_WFO },
    { "RTP",  "Regional Temp & Precip (RTP)",              "Routine & Aviation",    0, PRIO_SILENT, SCOPE_WFO },
    { "ZFP",  "Zone Forecast Package (ZFP)",               "Routine & Aviation",    0, PRIO_SILENT, SCOPE_WFO },
    { "TAF",  "Terminal Aerodrome Forecast (TAF)",         "Routine & Aviation",    0, PRIO_SILENT, SCOPE_WFO },
    { "PIR",  "Pilot Reports (PIREP)",                     "Routine & Aviation",    0, PRIO_SILENT, SCOPE_WFO },
    { "FTM",  "Radar Free Text Message (FTM)",             "Routine & Aviation",    0, PRIO_SILENT, SCOPE_WFO },
    { "HMD",  "RFC Hydrometeorological Discussion (HMD)",  "Routine & Aviation",    0, PRIO_SILENT, SCOPE_WFO },
    { "FWF",  "Fire Weather Planning Forecast (FWF)",      "Routine & Aviation",    0, PRIO_SILENT, SCOPE_WFO }
};

const char *const VTEC_ACTION_CODES[MAX_VTEC_ACTIONS] = {
    "NEW", "UPG", "EXA", "EXB", "EXT", "CON", "COR", "CAN", "EXP", "ROU"
};
const char *const VTEC_ACTION_LABELS[MAX_VTEC_ACTIONS] = {
    "NEW - New event issued",
    "UPG - Upgraded",
    "EXA - Extended in area",
    "EXB - Extended in area & time",
    "EXT - Extended in time",
    "CON - Continuation / update",
    "COR - Correction",
    "CAN - Cancelled",
    "EXP - Expired",
    "ROU - Routine"
};

/* ---- Portable string helpers ---- */
static void safe_copy(char *dst, size_t cap, const char *src) {
    if (!dst || cap == 0) return;
    if (!src) { dst[0] = '\0'; return; }
    size_t n = strlen(src);
    if (n >= cap) n = cap - 1;
    memcpy(dst, src, n);
    dst[n] = '\0';
}

static void str_to_upper(char *s) {
    while (s && *s) {
        *s = (char)toupper((unsigned char)*s);
        s++;
    }
}

static void str_to_lower(char *s) {
    while (s && *s) {
        *s = (char)tolower((unsigned char)*s);
        s++;
    }
}

static int ci_eq(const char *a, const char *b) {
    if (!a || !b) return 0;
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++; b++;
    }
    return *a == '\0' && *b == '\0';
}

static int ci_starts_with(const char *s, const char *prefix) {
    if (!s || !prefix) return 0;
    while (*prefix) {
        if (!*s || tolower((unsigned char)*s) != tolower((unsigned char)*prefix)) return 0;
        s++; prefix++;
    }
    return 1;
}

static const char *ci_strstr(const char *hay, const char *needle) {
    if (!hay || !needle || !*needle) return NULL;
    size_t nlen = strlen(needle);
    for (; *hay; hay++) {
        size_t i = 0;
        while (i < nlen && hay[i] && tolower((unsigned char)hay[i]) == tolower((unsigned char)needle[i])) {
            i++;
        }
        if (i == nlen) return hay;
    }
    return NULL;
}

static int is_word_char(char c) {
    return isalnum((unsigned char)c) || c == '_';
}

static int ci_contains_word(const char *hay, const char *word) {
    if (!hay || !word || !*word) return 0;
    size_t wlen = strlen(word);
    const char *p = hay;
    while ((p = ci_strstr(p, word)) != NULL) {
        int left_ok = (p == hay) || !is_word_char(*(p - 1));
        int right_ok = (p[wlen] == '\0') || !is_word_char(p[wlen]);
        if (left_ok && right_ok) return 1;
        p++;
    }
    return 0;
}

static const char *trim_left(const char *s) {
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') s++;
    return s;
}

static void trim_inplace(char *s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t' || s[len - 1] == '\r' || s[len - 1] == '\n')) {
        s[--len] = '\0';
    }
    const char *p = trim_left(s);
    if (p != s) memmove(s, p, strlen(p) + 1);
}

const char *priority_label(AlertPriority p) {
    switch (p) {
        case PRIO_URGENT: return "URGENT";
        case PRIO_HIGH:   return "HIGH";
        case PRIO_NORMAL: return "NORMAL";
        default:          return "SILENT";
    }
}

static const char *vtec_phen_name(const char *phen) {
    static const struct { const char *code; const char *name; } map[] = {
        {"TO","Tornado"},{"SV","Severe Thunderstorm"},{"FF","Flash Flood"},{"FA","Flood"},
        {"FL","River Flood"},{"SQ","Snow Squall"},{"EW","Extreme Wind"},{"HU","Hurricane"},
        {"TY","Typhoon"},{"TR","Tropical Storm"},{"TS","Tsunami"},{"MA","Special Marine"},
        {"DS","Dust Storm"},{"SS","Storm Surge"},{"BZ","Blizzard"},{"WS","Winter Storm"},
        {"IS","Ice Storm"},{"LE","Lake Effect Snow"},{"WW","Winter Weather"},{"WC","Wind Chill"},
        {"CW","Cold Weather"},{"EC","Extreme Cold"},{"HW","High Wind"},{"WI","Wind"},
        {"FW","Fire Weather"},{"RF","Fire Weather"},{"EH","Excessive Heat"},{"XH","Extreme Heat"},
        {"HT","Heat"},{"FZ","Freeze"},{"FR","Frost"},{"FG","Dense Fog"},{"ZF","Freezing Fog"},
        {"AQ","Air Quality"},{"GL","Gale"},{"SR","Storm"},{"SC","Small Craft"},{"SE","Hazardous Seas"},
        {"SU","High Surf"},{"CF","Coastal Flood"},{"LS","Lakeshore Flood"},{"RP","Rip Current"},
        {"BH","Beach Hazards"},{"DU","Blowing Dust"},{"SM","Dense Smoke"},{"AF","Ashfall"},
        {NULL, NULL}
    };
    int i;
    for (i = 0; map[i].code; i++) {
        if (ci_eq(phen, map[i].code)) return map[i].name;
    }
    return NULL;
}

static const char *vtec_sig_name(const char *sig) {
    if (ci_eq(sig, "W")) return "Warning";
    if (ci_eq(sig, "A")) return "Watch";
    if (ci_eq(sig, "Y")) return "Advisory";
    if (ci_eq(sig, "S")) return "Statement";
    if (ci_eq(sig, "O")) return "Outlook";
    return NULL;
}

/* ---- Config ---- */
void config_init_defaults(AppConfig *cfg) {
    int i;
    memset(cfg, 0, sizeof(*cfg));
    cfg->auto_link_zone = 1;
    cfg->simple_scope = SCOPE_COUNTY;
    cfg->filter_national_by_state = 1;
    for (i = 0; i < MAX_SIMPLE_GROUPS; i++) {
        cfg->simple_enabled[i] = SIMPLE_GROUP_DEFS[i].default_enabled;
    }
    for (i = 0; i < MAX_ENTH_PRODUCTS; i++) {
        cfg->enth_rules[i].enabled = ENTH_PRODUCT_DEFS[i].default_enabled;
        cfg->enth_rules[i].priority = ENTH_PRODUCT_DEFS[i].default_priority;
        cfg->enth_rules[i].scope = ENTH_PRODUCT_DEFS[i].default_scope;
    }
    /* NEW, UPG, EXA, EXB, EXT default on */
    for (i = 0; i < 5; i++) cfg->vtec_action_enabled[i] = 1;

    cfg->esc_emergency = 1;
    cfg->esc_pds = 1;
    cfg->esc_obs_tornado = 1;
    cfg->esc_considerable = 0;
    cfg->esc_destructive = 1;
    cfg->esc_wind_mph = 70;
    cfg->esc_hail_in = 1.75;
    cfg->svr_only_significant = 0;
    cfg->svr_min_wind_mph = 58;
    cfg->svr_min_hail_in = 1.0;
    cfg->asos_min_gust_mph = 50;

    cfg->notif_enabled = 1;
    cfg->bypass_dnd = 1;
    cfg->persistent_urgent = 1;
    cfg->urgent_popup_window = 1;
    cfg->show_vtec_in_body = 1;
    cfg->include_wmo_headers = 0;
    cfg->dedupe_window_sec = 90;
    cfg->quiet_hours_enabled = 0;
    safe_copy(cfg->quiet_start, sizeof(cfg->quiet_start), "22:30");
    safe_copy(cfg->quiet_end, sizeof(cfg->quiet_end), "07:00");
    cfg->quiet_allow_urgent = 1;

    cfg->audio_normal_enabled = 1;
    cfg->audio_normal_vol = 0.70f;
    cfg->audio_watch_enabled = 1;
    cfg->audio_watch_vol = 0.80f;
    cfg->audio_urgent_enabled = 1;
    cfg->audio_urgent_vol = 0.95f;
    cfg->audio_urgent_repeats = 3;
    cfg->audio_urgent_style = 0;

    cfg->close_to_tray = 1;
    cfg->autostart = 0;
    cfg->poll_interval_sec = 15;
    cfg->sbw_poll_interval_sec = 30;
    cfg->enable_sbw_sync = 1;
    cfg->auto_fetch_nwstext = 1;
}

static void load_area_obj(const JsonValue *obj, AreaItem *out) {
    memset(out, 0, sizeof(*out));
    safe_copy(out->ugc, sizeof(out->ugc), json_get_str(obj, "ugc", ""));
    safe_copy(out->name, sizeof(out->name), json_get_str(obj, "name", ""));
    safe_copy(out->state, sizeof(out->state), json_get_str(obj, "state", ""));
    safe_copy(out->wfo, sizeof(out->wfo), json_get_str(obj, "wfo", ""));
    str_to_upper(out->ugc);
    str_to_upper(out->state);
    str_to_upper(out->wfo);
}

int config_load_json(AppConfig *cfg, const char *json_text, size_t len) {
    int i;
    size_t idx;
    JsonValue *root = json_parse(json_text, len);
    if (!root || root->type != JSON_OBJECT) {
        json_free(root);
        return 0;
    }
    cfg->enthusiast_mode = json_get_bool(root, "enthusiast_mode", cfg->enthusiast_mode);
    cfg->paused = json_get_bool(root, "paused", cfg->paused);
    cfg->auto_link_zone = json_get_bool(root, "auto_link_zone", cfg->auto_link_zone);
    cfg->simple_scope = (AreaScope)json_get_int(root, "simple_scope", (int)cfg->simple_scope);
    cfg->nat_spc = json_get_bool(root, "nat_spc", cfg->nat_spc);
    cfg->nat_wpc = json_get_bool(root, "nat_wpc", cfg->nat_wpc);
    cfg->nat_nhc = json_get_bool(root, "nat_nhc", cfg->nat_nhc);
    cfg->nat_botstalk = json_get_bool(root, "nat_botstalk", cfg->nat_botstalk);
    cfg->filter_national_by_state = json_get_bool(root, "filter_national_by_state", cfg->filter_national_by_state);

    const JsonValue *pc = json_obj_get(root, "primary_county");
    if (pc && pc->type == JSON_OBJECT) {
        load_area_obj(pc, &cfg->primary_county);
        cfg->has_primary_county = (cfg->primary_county.ugc[0] != '\0');
    }
    const JsonValue *wfos = json_obj_get(root, "wfos");
    if (wfos && wfos->type == JSON_ARRAY) {
        cfg->wfo_count = 0;
        for (idx = 0; idx < wfos->u.arr.count && cfg->wfo_count < MAX_WATCHED_WFOS; idx++) {
            const JsonValue *w = wfos->u.arr.items[idx];
            if (w && w->type == JSON_STRING && w->u.str_val) {
                config_add_wfo(cfg, w->u.str_val);
            }
        }
    }
    const JsonValue *wc = json_obj_get(root, "watched_counties");
    if (wc && wc->type == JSON_ARRAY) {
        cfg->watched_county_count = 0;
        for (idx = 0; idx < wc->u.arr.count && cfg->watched_county_count < MAX_AREAS; idx++) {
            if (wc->u.arr.items[idx]->type == JSON_OBJECT) {
                load_area_obj(wc->u.arr.items[idx], &cfg->watched_counties[cfg->watched_county_count++]);
            }
        }
    }
    const JsonValue *wz = json_obj_get(root, "watched_zones");
    if (wz && wz->type == JSON_ARRAY) {
        cfg->watched_zone_count = 0;
        for (idx = 0; idx < wz->u.arr.count && cfg->watched_zone_count < MAX_AREAS; idx++) {
            if (wz->u.arr.items[idx]->type == JSON_OBJECT) {
                load_area_obj(wz->u.arr.items[idx], &cfg->watched_zones[cfg->watched_zone_count++]);
            }
        }
    }
    const JsonValue *sp = json_obj_get(root, "simple_enabled");
    if (sp && sp->type == JSON_OBJECT) {
        for (i = 0; i < MAX_SIMPLE_GROUPS; i++) {
            cfg->simple_enabled[i] = json_get_bool(sp, SIMPLE_GROUP_DEFS[i].id, cfg->simple_enabled[i]);
        }
    }
    const JsonValue *er = json_obj_get(root, "enth_rules");
    if (er && er->type == JSON_OBJECT) {
        for (i = 0; i < MAX_ENTH_PRODUCTS; i++) {
            const JsonValue *r = json_obj_get(er, ENTH_PRODUCT_DEFS[i].key);
            if (r && r->type == JSON_OBJECT) {
                cfg->enth_rules[i].enabled = json_get_bool(r, "enabled", cfg->enth_rules[i].enabled);
                cfg->enth_rules[i].priority = (AlertPriority)json_get_int(r, "priority", (int)cfg->enth_rules[i].priority);
                cfg->enth_rules[i].scope = (AreaScope)json_get_int(r, "scope", (int)cfg->enth_rules[i].scope);
            }
        }
    }
    const JsonValue *va = json_obj_get(root, "vtec_actions");
    if (va && va->type == JSON_OBJECT) {
        for (i = 0; i < MAX_VTEC_ACTIONS; i++) {
            cfg->vtec_action_enabled[i] = json_get_bool(va, VTEC_ACTION_CODES[i], cfg->vtec_action_enabled[i]);
        }
    }
    safe_copy(cfg->custom_pil_allow, sizeof(cfg->custom_pil_allow), json_get_str(root, "custom_pil_allow", cfg->custom_pil_allow));
    safe_copy(cfg->custom_pil_block, sizeof(cfg->custom_pil_block), json_get_str(root, "custom_pil_block", cfg->custom_pil_block));

    cfg->esc_emergency = json_get_bool(root, "esc_emergency", cfg->esc_emergency);
    cfg->esc_pds = json_get_bool(root, "esc_pds", cfg->esc_pds);
    cfg->esc_obs_tornado = json_get_bool(root, "esc_obs_tornado", cfg->esc_obs_tornado);
    cfg->esc_considerable = json_get_bool(root, "esc_considerable", cfg->esc_considerable);
    cfg->esc_destructive = json_get_bool(root, "esc_destructive", cfg->esc_destructive);
    cfg->esc_wind_mph = json_get_int(root, "esc_wind_mph", cfg->esc_wind_mph);
    cfg->esc_hail_in = json_get_num(root, "esc_hail_in", cfg->esc_hail_in);
    cfg->svr_only_significant = json_get_bool(root, "svr_only_significant", cfg->svr_only_significant);
    cfg->svr_min_wind_mph = json_get_int(root, "svr_min_wind_mph", cfg->svr_min_wind_mph);
    cfg->svr_min_hail_in = json_get_num(root, "svr_min_hail_in", cfg->svr_min_hail_in);
    cfg->asos_min_gust_mph = json_get_int(root, "asos_min_gust_mph", cfg->asos_min_gust_mph);

    cfg->notif_enabled = json_get_bool(root, "notif_enabled", cfg->notif_enabled);
    cfg->bypass_dnd = json_get_bool(root, "bypass_dnd", cfg->bypass_dnd);
    cfg->persistent_urgent = json_get_bool(root, "persistent_urgent", cfg->persistent_urgent);
    cfg->urgent_popup_window = json_get_bool(root, "urgent_popup_window", cfg->urgent_popup_window);
    cfg->show_vtec_in_body = json_get_bool(root, "show_vtec_in_body", cfg->show_vtec_in_body);
    cfg->include_wmo_headers = json_get_bool(root, "include_wmo_headers", cfg->include_wmo_headers);
    cfg->dedupe_window_sec = json_get_int(root, "dedupe_window_sec", cfg->dedupe_window_sec);
    cfg->quiet_hours_enabled = json_get_bool(root, "quiet_hours_enabled", cfg->quiet_hours_enabled);
    safe_copy(cfg->quiet_start, sizeof(cfg->quiet_start), json_get_str(root, "quiet_start", cfg->quiet_start));
    safe_copy(cfg->quiet_end, sizeof(cfg->quiet_end), json_get_str(root, "quiet_end", cfg->quiet_end));
    cfg->quiet_allow_urgent = json_get_bool(root, "quiet_allow_urgent", cfg->quiet_allow_urgent);

    cfg->audio_normal_enabled = json_get_bool(root, "audio_normal_enabled", cfg->audio_normal_enabled);
    cfg->audio_normal_vol = (float)json_get_num(root, "audio_normal_vol", cfg->audio_normal_vol);
    safe_copy(cfg->audio_normal_path, sizeof(cfg->audio_normal_path), json_get_str(root, "audio_normal_path", ""));
    cfg->audio_watch_enabled = json_get_bool(root, "audio_watch_enabled", cfg->audio_watch_enabled);
    cfg->audio_watch_vol = (float)json_get_num(root, "audio_watch_vol", cfg->audio_watch_vol);
    safe_copy(cfg->audio_watch_path, sizeof(cfg->audio_watch_path), json_get_str(root, "audio_watch_path", ""));
    cfg->audio_urgent_enabled = json_get_bool(root, "audio_urgent_enabled", cfg->audio_urgent_enabled);
    cfg->audio_urgent_vol = (float)json_get_num(root, "audio_urgent_vol", cfg->audio_urgent_vol);
    cfg->audio_urgent_repeats = json_get_int(root, "audio_urgent_repeats", cfg->audio_urgent_repeats);
    cfg->audio_urgent_style = json_get_int(root, "audio_urgent_style", cfg->audio_urgent_style);
    safe_copy(cfg->audio_urgent_path, sizeof(cfg->audio_urgent_path), json_get_str(root, "audio_urgent_path", ""));
    safe_copy(cfg->audio_emergency_path, sizeof(cfg->audio_emergency_path), json_get_str(root, "audio_emergency_path", ""));

    cfg->close_to_tray = json_get_bool(root, "close_to_tray", cfg->close_to_tray);
    cfg->autostart = json_get_bool(root, "autostart", cfg->autostart);
    cfg->poll_interval_sec = json_get_int(root, "poll_interval_sec", cfg->poll_interval_sec);
    cfg->sbw_poll_interval_sec = json_get_int(root, "sbw_poll_interval_sec", cfg->sbw_poll_interval_sec);
    cfg->enable_sbw_sync = json_get_bool(root, "enable_sbw_sync", cfg->enable_sbw_sync);
    cfg->auto_fetch_nwstext = json_get_bool(root, "auto_fetch_nwstext", cfg->auto_fetch_nwstext);

    const JsonValue *rs = json_obj_get(root, "room_seqs");
    if (rs && rs->type == JSON_OBJECT) {
        cfg->room_seq_count = 0;
        for (idx = 0; idx < rs->u.obj.count && cfg->room_seq_count < MAX_ROOM_SEQS; idx++) {
            const JsonValue *v = rs->u.obj.members[idx].value;
            if (v && v->type == JSON_NUMBER) {
                config_set_room_seq(cfg, rs->u.obj.members[idx].key, (long long)v->u.num_val);
            }
        }
    }
    json_free(root);
    return 1;
}

static void sb_append(char *dst, size_t cap, size_t *pos, const char *s) {
    size_t n = strlen(s);
    if (*pos + n + 1 >= cap) return;
    memcpy(dst + *pos, s, n);
    *pos += n;
    dst[*pos] = '\0';
}

static void sb_json_kv_str(char *dst, size_t cap, size_t *pos, const char *k, const char *v) {
    sb_append(dst, cap, pos, "  \"");
    sb_append(dst, cap, pos, k);
    sb_append(dst, cap, pos, "\": \"");
    json_append_escaped(dst, cap, pos, v ? v : "");
    sb_append(dst, cap, pos, "\",\n");
}

static void sb_area(char *dst, size_t cap, size_t *pos, const AreaItem *a) {
    sb_append(dst, cap, pos, "{\"ugc\":\"");
    json_append_escaped(dst, cap, pos, a->ugc);
    sb_append(dst, cap, pos, "\",\"name\":\"");
    json_append_escaped(dst, cap, pos, a->name);
    sb_append(dst, cap, pos, "\",\"state\":\"");
    json_append_escaped(dst, cap, pos, a->state);
    sb_append(dst, cap, pos, "\",\"wfo\":\"");
    json_append_escaped(dst, cap, pos, a->wfo);
    sb_append(dst, cap, pos, "\"}");
}

char *config_to_json(const AppConfig *cfg) {
    size_t cap = 65536;
    size_t pos = 0;
    int i;
    char tmp[1024];
    char *buf = (char *)calloc(1, cap);
    if (!buf) return NULL;

    sb_append(buf, cap, &pos, "{\n");
    snprintf(tmp, sizeof(tmp), "  \"enthusiast_mode\": %s,\n  \"paused\": %s,\n  \"auto_link_zone\": %s,\n  \"simple_scope\": %d,\n",
             cfg->enthusiast_mode ? "true" : "false",
             cfg->paused ? "true" : "false",
             cfg->auto_link_zone ? "true" : "false",
             (int)cfg->simple_scope);
    sb_append(buf, cap, &pos, tmp);

    sb_append(buf, cap, &pos, "  \"primary_county\": ");
    if (cfg->has_primary_county) sb_area(buf, cap, &pos, &cfg->primary_county);
    else sb_append(buf, cap, &pos, "null");
    sb_append(buf, cap, &pos, ",\n");

    sb_append(buf, cap, &pos, "  \"wfos\": [");
    for (i = 0; i < cfg->wfo_count; i++) {
        if (i > 0) sb_append(buf, cap, &pos, ",");
        sb_append(buf, cap, &pos, "\"");
        json_append_escaped(buf, cap, &pos, cfg->wfos[i]);
        sb_append(buf, cap, &pos, "\"");
    }
    sb_append(buf, cap, &pos, "],\n");

    sb_append(buf, cap, &pos, "  \"watched_counties\": [");
    for (i = 0; i < cfg->watched_county_count; i++) {
        if (i > 0) sb_append(buf, cap, &pos, ",");
        sb_area(buf, cap, &pos, &cfg->watched_counties[i]);
    }
    sb_append(buf, cap, &pos, "],\n");

    sb_append(buf, cap, &pos, "  \"watched_zones\": [");
    for (i = 0; i < cfg->watched_zone_count; i++) {
        if (i > 0) sb_append(buf, cap, &pos, ",");
        sb_area(buf, cap, &pos, &cfg->watched_zones[i]);
    }
    sb_append(buf, cap, &pos, "],\n");

    snprintf(tmp, sizeof(tmp),
             "  \"nat_spc\": %s, \"nat_wpc\": %s, \"nat_nhc\": %s, \"nat_botstalk\": %s, \"filter_national_by_state\": %s,\n",
             cfg->nat_spc ? "true" : "false", cfg->nat_wpc ? "true" : "false",
             cfg->nat_nhc ? "true" : "false", cfg->nat_botstalk ? "true" : "false",
             cfg->filter_national_by_state ? "true" : "false");
    sb_append(buf, cap, &pos, tmp);

    sb_append(buf, cap, &pos, "  \"simple_enabled\": {");
    for (i = 0; i < MAX_SIMPLE_GROUPS; i++) {
        if (i > 0) sb_append(buf, cap, &pos, ",");
        snprintf(tmp, sizeof(tmp), "\"%s\":%s", SIMPLE_GROUP_DEFS[i].id, cfg->simple_enabled[i] ? "true" : "false");
        sb_append(buf, cap, &pos, tmp);
    }
    sb_append(buf, cap, &pos, "},\n");

    sb_append(buf, cap, &pos, "  \"enth_rules\": {");
    for (i = 0; i < MAX_ENTH_PRODUCTS; i++) {
        if (i > 0) sb_append(buf, cap, &pos, ",");
        snprintf(tmp, sizeof(tmp), "\"%s\":{\"enabled\":%s,\"priority\":%d,\"scope\":%d}",
                 ENTH_PRODUCT_DEFS[i].key,
                 cfg->enth_rules[i].enabled ? "true" : "false",
                 (int)cfg->enth_rules[i].priority,
                 (int)cfg->enth_rules[i].scope);
        sb_append(buf, cap, &pos, tmp);
    }
    sb_append(buf, cap, &pos, "},\n");

    sb_append(buf, cap, &pos, "  \"vtec_actions\": {");
    for (i = 0; i < MAX_VTEC_ACTIONS; i++) {
        if (i > 0) sb_append(buf, cap, &pos, ",");
        snprintf(tmp, sizeof(tmp), "\"%s\":%s", VTEC_ACTION_CODES[i], cfg->vtec_action_enabled[i] ? "true" : "false");
        sb_append(buf, cap, &pos, tmp);
    }
    sb_append(buf, cap, &pos, "},\n");

    sb_json_kv_str(buf, cap, &pos, "custom_pil_allow", cfg->custom_pil_allow);
    sb_json_kv_str(buf, cap, &pos, "custom_pil_block", cfg->custom_pil_block);

    snprintf(tmp, sizeof(tmp),
             "  \"esc_emergency\": %s, \"esc_pds\": %s, \"esc_obs_tornado\": %s, \"esc_considerable\": %s, \"esc_destructive\": %s,\n"
             "  \"esc_wind_mph\": %d, \"esc_hail_in\": %.2f, \"svr_only_significant\": %s, \"svr_min_wind_mph\": %d, \"svr_min_hail_in\": %.2f, \"asos_min_gust_mph\": %d,\n",
             cfg->esc_emergency ? "true" : "false", cfg->esc_pds ? "true" : "false",
             cfg->esc_obs_tornado ? "true" : "false", cfg->esc_considerable ? "true" : "false",
             cfg->esc_destructive ? "true" : "false", cfg->esc_wind_mph, cfg->esc_hail_in,
             cfg->svr_only_significant ? "true" : "false", cfg->svr_min_wind_mph, cfg->svr_min_hail_in, cfg->asos_min_gust_mph);
    sb_append(buf, cap, &pos, tmp);

    snprintf(tmp, sizeof(tmp),
             "  \"notif_enabled\": %s, \"bypass_dnd\": %s, \"persistent_urgent\": %s, \"urgent_popup_window\": %s,\n"
             "  \"show_vtec_in_body\": %s, \"include_wmo_headers\": %s, \"dedupe_window_sec\": %d,\n"
             "  \"quiet_hours_enabled\": %s, \"quiet_allow_urgent\": %s,\n",
             cfg->notif_enabled ? "true" : "false", cfg->bypass_dnd ? "true" : "false",
             cfg->persistent_urgent ? "true" : "false", cfg->urgent_popup_window ? "true" : "false",
             cfg->show_vtec_in_body ? "true" : "false", cfg->include_wmo_headers ? "true" : "false",
             cfg->dedupe_window_sec, cfg->quiet_hours_enabled ? "true" : "false",
             cfg->quiet_allow_urgent ? "true" : "false");
    sb_append(buf, cap, &pos, tmp);

    sb_json_kv_str(buf, cap, &pos, "quiet_start", cfg->quiet_start);
    sb_json_kv_str(buf, cap, &pos, "quiet_end", cfg->quiet_end);

    snprintf(tmp, sizeof(tmp),
             "  \"audio_normal_enabled\": %s, \"audio_normal_vol\": %.2f,\n"
             "  \"audio_watch_enabled\": %s, \"audio_watch_vol\": %.2f,\n"
             "  \"audio_urgent_enabled\": %s, \"audio_urgent_vol\": %.2f, \"audio_urgent_repeats\": %d, \"audio_urgent_style\": %d,\n",
             cfg->audio_normal_enabled ? "true" : "false", (double)cfg->audio_normal_vol,
             cfg->audio_watch_enabled ? "true" : "false", (double)cfg->audio_watch_vol,
             cfg->audio_urgent_enabled ? "true" : "false", (double)cfg->audio_urgent_vol,
             cfg->audio_urgent_repeats, cfg->audio_urgent_style);
    sb_append(buf, cap, &pos, tmp);

    sb_json_kv_str(buf, cap, &pos, "audio_normal_path", cfg->audio_normal_path);
    sb_json_kv_str(buf, cap, &pos, "audio_watch_path", cfg->audio_watch_path);
    sb_json_kv_str(buf, cap, &pos, "audio_urgent_path", cfg->audio_urgent_path);
    sb_json_kv_str(buf, cap, &pos, "audio_emergency_path", cfg->audio_emergency_path);

    snprintf(tmp, sizeof(tmp),
             "  \"close_to_tray\": %s, \"autostart\": %s, \"poll_interval_sec\": %d, \"sbw_poll_interval_sec\": %d,\n"
             "  \"enable_sbw_sync\": %s, \"auto_fetch_nwstext\": %s,\n",
             cfg->close_to_tray ? "true" : "false", cfg->autostart ? "true" : "false",
             cfg->poll_interval_sec, cfg->sbw_poll_interval_sec,
             cfg->enable_sbw_sync ? "true" : "false", cfg->auto_fetch_nwstext ? "true" : "false");
    sb_append(buf, cap, &pos, tmp);

    sb_append(buf, cap, &pos, "  \"room_seqs\": {");
    for (i = 0; i < cfg->room_seq_count; i++) {
        if (i > 0) sb_append(buf, cap, &pos, ",");
        snprintf(tmp, sizeof(tmp), "\"%s\":%lld", cfg->room_seqs[i].room, cfg->room_seqs[i].seqnum);
        sb_append(buf, cap, &pos, tmp);
    }
    sb_append(buf, cap, &pos, "}\n}\n");
    return buf;
}

long long config_get_room_seq(const AppConfig *cfg, const char *room) {
    int i;
    for (i = 0; i < cfg->room_seq_count; i++) {
        if (ci_eq(cfg->room_seqs[i].room, room)) return cfg->room_seqs[i].seqnum;
    }
    return 0;
}

void config_set_room_seq(AppConfig *cfg, const char *room, long long seq) {
    int i;
    for (i = 0; i < cfg->room_seq_count; i++) {
        if (ci_eq(cfg->room_seqs[i].room, room)) {
            cfg->room_seqs[i].seqnum = seq;
            return;
        }
    }
    if (cfg->room_seq_count < MAX_ROOM_SEQS) {
        safe_copy(cfg->room_seqs[cfg->room_seq_count].room, 16, room);
        str_to_lower(cfg->room_seqs[cfg->room_seq_count].room);
        cfg->room_seqs[cfg->room_seq_count].seqnum = seq;
        cfg->room_seq_count++;
    }
}

int config_has_wfo(const AppConfig *cfg, const char *wfo) {
    int i;
    for (i = 0; i < cfg->wfo_count; i++) {
        if (ci_eq(cfg->wfos[i], wfo)) return 1;
    }
    return 0;
}

void config_add_wfo(AppConfig *cfg, const char *wfo) {
    char up[8];
    if (!wfo || !*wfo || cfg->wfo_count >= MAX_WATCHED_WFOS) return;
    safe_copy(up, sizeof(up), wfo);
    str_to_upper(up);
    if (strlen(up) == 4 && (up[0] == 'K' || up[0] == 'P' || up[0] == 'T')) {
        memmove(up, up + 1, 4);
    }
    if (config_has_wfo(cfg, up)) return;
    safe_copy(cfg->wfos[cfg->wfo_count++], 8, up);
}

void config_remove_wfo(AppConfig *cfg, const char *wfo) {
    int i;
    for (i = 0; i < cfg->wfo_count; i++) {
        if (ci_eq(cfg->wfos[i], wfo)) {
            memmove(&cfg->wfos[i], &cfg->wfos[i + 1], (size_t)(cfg->wfo_count - i - 1) * sizeof(cfg->wfos[0]));
            cfg->wfo_count--;
            return;
        }
    }
}

int config_active_rooms(const AppConfig *cfg, char out_rooms[][16], int max_rooms) {
    int count = 0, i;
    for (i = 0; i < cfg->wfo_count && count < max_rooms; i++) {
        char r[16];
        snprintf(r, sizeof(r), "%schat", cfg->wfos[i]);
        str_to_lower(r);
        safe_copy(out_rooms[count++], 16, r);
    }
    if (cfg->enthusiast_mode) {
        if (cfg->nat_spc && count < max_rooms) safe_copy(out_rooms[count++], 16, "spcchat");
        if (cfg->nat_wpc && count < max_rooms) safe_copy(out_rooms[count++], 16, "wpcchat");
        if (cfg->nat_nhc && count < max_rooms) safe_copy(out_rooms[count++], 16, "nhcchat");
        if (cfg->nat_botstalk && count < max_rooms) safe_copy(out_rooms[count++], 16, "botstalk");
    }
    return count;
}

/* ---- Catalog ---- */
void catalog_init_fallback(Catalog *cat) {
    static const WfoInfo fb[] = {
        {"ABQ","Albuquerque","NM"},{"BOU","Denver/Boulder","CO"},{"BOX","Boston/Norton","MA"},
        {"CLE","Cleveland","OH"},{"DMX","Des Moines","IA"},{"DTX","Detroit","MI"},
        {"EAX","Kansas City","MO"},{"FFC","Peachtree City","GA"},{"FWD","Fort Worth","TX"},
        {"HGX","Houston/Galveston","TX"},{"ICT","Wichita","KS"},{"ILN","Wilmington","OH"},
        {"IND","Indianapolis","IN"},{"JAX","Jacksonville","FL"},{"LIX","New Orleans","LA"},
        {"LOT","Chicago","IL"},{"LSX","St. Louis","MO"},{"LWX","Baltimore/Washington","VA"},
        {"MFL","Miami","FL"},{"MKX","Milwaukee","WI"},{"MPX","Twin Cities","MN"},
        {"MTR","San Francisco","CA"},{"OAX","Omaha/Valley","NE"},{"OHX","Nashville","TN"},
        {"OKX","New York","NY"},{"OUN","Norman","OK"},{"PBZ","Pittsburgh","PA"},
        {"PHI","Mount Holly","NJ"},{"PQR","Portland","OR"},{"PSR","Phoenix","AZ"},
        {"RAH","Raleigh","NC"},{"SEW","Seattle","WA"},{"SLC","Salt Lake City","UT"},
        {"TBW","Tampa Bay","FL"},{"TSA","Tulsa","OK"}
    };
    size_t i, n = sizeof(fb) / sizeof(fb[0]);
    memset(cat, 0, sizeof(*cat));
    for (i = 0; i < n && i < MAX_WFOS; i++) cat->wfos[i] = fb[i];
    cat->wfo_count = (int)n;
}

void catalog_free(Catalog *cat) {
    free(cat->counties);
    free(cat->zones);
    cat->counties = NULL;
    cat->zones = NULL;
    cat->county_count = 0;
    cat->zone_count = 0;
}

int catalog_parse_wfos_json(Catalog *cat, const char *json_text, size_t len) {
    size_t i;
    JsonValue *root = json_parse(json_text, len);
    const JsonValue *feats = json_obj_get(root, "features");
    if (!feats || feats->type != JSON_ARRAY) {
        json_free(root);
        return 0;
    }
    int count = 0;
    for (i = 0; i < feats->u.arr.count && count < MAX_WFOS; i++) {
        const JsonValue *f = feats->u.arr.items[i];
        const JsonValue *props = json_obj_get(f, "properties");
        const char *id = json_get_str(f, "id", json_get_str(props, "wfo", ""));
        if (!id || !*id) continue;
        safe_copy(cat->wfos[count].id, sizeof(cat->wfos[count].id), id);
        str_to_upper(cat->wfos[count].id);
        safe_copy(cat->wfos[count].name, sizeof(cat->wfos[count].name), json_get_str(props, "sname", id));
        safe_copy(cat->wfos[count].state, sizeof(cat->wfos[count].state), json_get_str(props, "state", ""));
        count++;
    }
    if (count > 0) cat->wfo_count = count;
    json_free(root);
    return count;
}

int catalog_parse_ugcs_json(Catalog *cat, const char *json_text, size_t len) {
    size_t i;
    JsonValue *root = json_parse(json_text, len);
    const JsonValue *data = json_obj_get(root, "data");
    if (!data || data->type != JSON_ARRAY) {
        json_free(root);
        return 0;
    }
    int ccap = 0, zcap = 0;
    for (i = 0; i < data->u.arr.count; i++) {
        const char *u = json_get_str(data->u.arr.items[i], "ugc", "");
        if (strlen(u) >= 6) {
            if (u[2] == 'C') ccap++;
            else if (u[2] == 'Z') zcap++;
        }
    }
    AreaItem *counties = ccap > 0 ? (AreaItem *)calloc((size_t)ccap, sizeof(AreaItem)) : NULL;
    AreaItem *zones = zcap > 0 ? (AreaItem *)calloc((size_t)zcap, sizeof(AreaItem)) : NULL;
    int cc = 0, zc = 0;
    for (i = 0; i < data->u.arr.count; i++) {
        const JsonValue *row = data->u.arr.items[i];
        const char *u = json_get_str(row, "ugc", "");
        if (strlen(u) < 6) continue;
        AreaItem *dst = NULL;
        if (u[2] == 'C' && counties && cc < ccap) dst = &counties[cc++];
        else if (u[2] == 'Z' && zones && zc < zcap) dst = &zones[zc++];
        if (!dst) continue;
        safe_copy(dst->ugc, sizeof(dst->ugc), u);
        safe_copy(dst->name, sizeof(dst->name), json_get_str(row, "name", ""));
        safe_copy(dst->state, sizeof(dst->state), json_get_str(row, "state", ""));
        safe_copy(dst->wfo, sizeof(dst->wfo), json_get_str(row, "wfo", ""));
        str_to_upper(dst->ugc);
        str_to_upper(dst->state);
        str_to_upper(dst->wfo);
    }
    if (cc > 0) {
        free(cat->counties);
        cat->counties = counties;
        cat->county_count = cc;
    } else {
        free(counties);
    }
    if (zc > 0) {
        free(cat->zones);
        cat->zones = zones;
        cat->zone_count = zc;
    } else {
        free(zones);
    }
    json_free(root);
    return cc + zc;
}

const WfoInfo *catalog_find_wfo(const Catalog *cat, const char *id) {
    int i;
    for (i = 0; i < cat->wfo_count; i++) {
        if (ci_eq(cat->wfos[i].id, id)) return &cat->wfos[i];
    }
    return NULL;
}

/* ---- Parser ---- */
void classify_pil(const char *pil, char *out_pil3) {
    char p[16];
    safe_copy(p, sizeof(p), pil);
    str_to_upper(p);
    if (!p[0]) { out_pil3[0] = '\0'; return; }
    if (ci_starts_with(p, "SWOMCD")) { safe_copy(out_pil3, 12, "MCD"); return; }
    if (ci_starts_with(p, "SWODY") || ci_starts_with(p, "PTSDY")) { safe_copy(out_pil3, 12, "PTS"); return; }
    if (ci_starts_with(p, "PFW")) { safe_copy(out_pil3, 12, "PFW"); return; }
    if (ci_starts_with(p, "FFGMPD") || ci_starts_with(p, "MPD")) { safe_copy(out_pil3, 12, "MPD"); return; }
    if (ci_starts_with(p, "PMD")) { safe_copy(out_pil3, 12, "PMD"); return; }
    if (ci_starts_with(p, "TCP") || ci_starts_with(p, "TCU")) { safe_copy(out_pil3, 12, "TCP"); return; }
    if (ci_starts_with(p, "TCD") || ci_starts_with(p, "TCM")) { safe_copy(out_pil3, 12, "TCD"); return; }
    if (ci_starts_with(p, "TWO")) { safe_copy(out_pil3, 12, "TWO"); return; }
    if (ci_starts_with(p, "TWD")) { safe_copy(out_pil3, 12, "TWD"); return; }
    if (ci_starts_with(p, "PIREP")) { safe_copy(out_pil3, 12, "PIR"); return; }
    if (ci_starts_with(p, "TSU") || ci_starts_with(p, "TIB")) { safe_copy(out_pil3, 12, "TSU"); return; }
    snprintf(out_pil3, 12, "%.3s", p);
}

void parse_product_id(const char *pid, char *out_wfo, char *out_pil, char *out_pil3) {
    char copy[128];
    char *parts[6];
    int n = 0;
    char *p;
    out_wfo[0] = '\0'; out_pil[0] = '\0'; out_pil3[0] = '\0';
    if (!pid || !*pid) return;
    safe_copy(copy, sizeof(copy), pid);
    p = copy;
    while (p && n < 6) {
        parts[n++] = p;
        char *dash = strchr(p, '-');
        if (!dash) break;
        *dash = '\0';
        p = dash + 1;
    }
    if (n >= 2) {
        char w4[12];
        safe_copy(w4, sizeof(w4), parts[1]);
        str_to_upper(w4);
        if (strlen(w4) == 4 && (w4[0] == 'K' || w4[0] == 'P' || w4[0] == 'T')) safe_copy(out_wfo, 8, w4 + 1);
        else safe_copy(out_wfo, 8, w4);
    }
    if (n >= 4) {
        safe_copy(out_pil, 16, parts[3]);
        str_to_upper(out_pil);
        classify_pil(out_pil, out_pil3);
    }
}

void strip_xhtml(const char *markup, char *out, size_t out_cap) {
    size_t op = 0;
    int in_tag = 0, last_ws = 1;
    const char *p = markup ? markup : "";
    if (!out || out_cap == 0) return;
    while (*p && op + 2 < out_cap) {
        if (*p == '<') {
            if (ci_starts_with(p, "<br") || ci_starts_with(p, "</p")) {
                if (!last_ws && op + 1 < out_cap) { out[op++] = ' '; last_ws = 1; }
            }
            in_tag = 1; p++; continue;
        }
        if (in_tag) {
            if (*p == '>') in_tag = 0;
            p++; continue;
        }
        char ch = *p;
        if (ch == '&') {
            if (strncmp(p, "&amp;", 5) == 0) { ch = '&'; p += 5; }
            else if (strncmp(p, "&lt;", 4) == 0) { ch = '<'; p += 4; }
            else if (strncmp(p, "&gt;", 4) == 0) { ch = '>'; p += 4; }
            else if (strncmp(p, "&quot;", 6) == 0) { ch = '"'; p += 6; }
            else if (strncmp(p, "&#39;", 5) == 0 || strncmp(p, "&apos;", 6) == 0) {
                ch = '\''; p += (p[1] == '#') ? 5 : 6;
            } else if (strncmp(p, "&nbsp;", 6) == 0) { ch = ' '; p += 6; }
            else { p++; }
        } else {
            p++;
        }
        if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') {
            if (!last_ws) { out[op++] = ' '; last_ws = 1; }
        } else {
            out[op++] = ch;
            last_ws = 0;
        }
    }
    while (op > 0 && out[op - 1] == ' ') op--;
    out[op] = '\0';
}

static void extract_first_href(const char *markup, char *url, size_t cap) {
    const char *h = markup ? ci_strstr(markup, "href=") : NULL;
    size_t op = 0;
    url[0] = '\0';
    if (!h) return;
    h += 5;
    if (*h != '\'' && *h != '"') return;
    char quote = *h++;
    while (*h && *h != quote && op + 1 < cap) {
        if (strncmp(h, "&amp;", 5) == 0) { url[op++] = '&'; h += 5; }
        else url[op++] = *h++;
    }
    url[op] = '\0';
}

static int parse_vtec_from_url(const char *url, AlertRecord *a) {
    const char *p = ci_strstr(url, "/vtec/f/");
    if (!p) return 0;
    p += 8;
    int yr = 0, etn = 0;
    char vcls = 0, act[8] = {0}, w4[8] = {0}, ph[8] = {0}, sg = 0;
    if (sscanf(p, "%4d-%c-%3[A-Z]-%4[A-Z0-9]-%2[A-Z]-%c-%4d", &yr, &vcls, act, w4, ph, &sg, &etn) == 7) {
        safe_copy(a->vtec_action, sizeof(a->vtec_action), act);
        safe_copy(a->wfo4, sizeof(a->wfo4), w4);
        safe_copy(a->phenomena, sizeof(a->phenomena), ph);
        a->significance[0] = sg; a->significance[1] = '\0';
        a->eventid = etn;
        snprintf(a->ps_code, sizeof(a->ps_code), "%s.%c", ph, sg);
        snprintf(a->vtec_key, sizeof(a->vtec_key), "%04d-%s-%s-%c-%04d", yr, w4, ph, sg, etn);
        snprintf(a->vtec_url, sizeof(a->vtec_url),
                 "https://mesonet.agron.iastate.edu/vtec/?year=%04d&wfo=%s&phenomena=%s&significance=%c&eventid=%04d",
                 yr, w4, ph, sg, etn);
        if (!a->wfo[0]) {
            if (strlen(w4) == 4 && (w4[0] == 'K' || w4[0] == 'P' || w4[0] == 'T')) safe_copy(a->wfo, 8, w4 + 1);
            else safe_copy(a->wfo, 8, w4);
        }
        return 1;
    }
    return 0;
}

static int parse_vtec_from_raw(const char *raw, AlertRecord *a) {
    const char *p = raw;
    while (p && (p = strchr(p, '/')) != NULL) {
        int etn = 0, yy = 26;
        char vc = 0, act[8] = {0}, w4[8] = {0}, ph[8] = {0}, sg = 0;
        if (sscanf(p, "/%c.%3[A-Z].%4[A-Z0-9].%2[A-Z].%c.%4d.%2d", &vc, act, w4, ph, &sg, &etn, &yy) >= 6) {
            int yr = 2000 + yy;
            safe_copy(a->vtec_action, sizeof(a->vtec_action), act);
            safe_copy(a->wfo4, sizeof(a->wfo4), w4);
            safe_copy(a->phenomena, sizeof(a->phenomena), ph);
            a->significance[0] = sg; a->significance[1] = '\0';
            a->eventid = etn;
            snprintf(a->ps_code, sizeof(a->ps_code), "%s.%c", ph, sg);
            snprintf(a->vtec_key, sizeof(a->vtec_key), "%04d-%s-%s-%c-%04d", yr, w4, ph, sg, etn);
            snprintf(a->vtec_url, sizeof(a->vtec_url),
                     "https://mesonet.agron.iastate.edu/vtec/?year=%04d&wfo=%s&phenomena=%s&significance=%c&eventid=%04d",
                     yr, w4, ph, sg, etn);
            return 1;
        }
        p++;
    }
    return 0;
}

static void add_ugc_unique(char out[][12], int *count, int max_u, const char *code) {
    int i;
    if (*count >= max_u) return;
    for (i = 0; i < *count; i++) {
        if (strcmp(out[i], code) == 0) return;
    }
    safe_copy(out[(*count)++], 12, code);
}

int parse_ugc_codes(const char *raw_text, char out_ugcs[][12], int max_ugcs) {
    int count = 0;
    char active_prefix[4] = {0};
    const char *p = raw_text ? raw_text : "";
    while (*p) {
        char line[256];
        size_t l = 0;
        while (*p && *p != '\n' && *p != '\r' && l + 1 < sizeof(line)) {
            line[l++] = *p++;
        }
        while (*p == '\r' || *p == '\n') p++;
        line[l] = '\0';
        trim_inplace(line);
        str_to_upper(line);

        if (!line[0] || !strchr(line, '-')) { active_prefix[0] = '\0'; continue; }
        int valid_chars = 1;
        size_t k;
        for (k = 0; line[k]; k++) {
            char c = line[k];
            if (!isalnum((unsigned char)c) && c != '-' && c != '>') { valid_chars = 0; break; }
        }
        if (!valid_chars) { active_prefix[0] = '\0'; continue; }

        char prefix[4];
        safe_copy(prefix, sizeof(prefix), active_prefix);
        char *tok = line;
        int parsed_any = 0, ended_exp = 0;
        while (*tok) {
            char *dash = strchr(tok, '-');
            if (dash) *dash = '\0';
            if (!*tok) {
                if (!dash) break;
                tok = dash + 1;
                continue;
            }
            size_t tlen = strlen(tok);
            if (tlen == 6 && isdigit((unsigned char)tok[0]) && isdigit((unsigned char)tok[5])) {
                int all_dig = 1;
                for (k = 0; k < 6; k++) if (!isdigit((unsigned char)tok[k])) all_dig = 0;
                if (all_dig) { ended_exp = 1; break; }
            }
            if (tlen >= 6 && isalpha((unsigned char)tok[0]) && isalpha((unsigned char)tok[1]) &&
                (tok[2] == 'C' || tok[2] == 'Z') && isdigit((unsigned char)tok[3])) {
                int s_num = 0, e_num = 0;
                int matched = sscanf(tok + 3, "%3d>%3d", &s_num, &e_num);
                if (matched >= 1 && (tlen == 6 || (tlen == 10 && tok[6] == '>'))) {
                    prefix[0] = tok[0]; prefix[1] = tok[1]; prefix[2] = tok[2]; prefix[3] = '\0';
                    if (matched < 2) e_num = s_num;
                    if (s_num >= 0 && e_num >= s_num && e_num - s_num <= 200) {
                        int num;
                        for (num = s_num; num <= e_num; num++) {
                            char code[12];
                            snprintf(code, sizeof(code), "%s%03d", prefix, num);
                            add_ugc_unique(out_ugcs, &count, max_ugcs, code);
                        }
                        parsed_any = 1;
                    }
                } else {
                    ended_exp = 1; break;
                }
            } else if (prefix[0] && (tlen == 3 || (tlen == 7 && tok[3] == '>')) && isdigit((unsigned char)tok[0])) {
                int s_num = 0, e_num = 0;
                int matched = sscanf(tok, "%3d>%3d", &s_num, &e_num);
                if (matched >= 1) {
                    if (matched < 2) e_num = s_num;
                    if (s_num >= 0 && e_num >= s_num && e_num - s_num <= 200) {
                        int num;
                        for (num = s_num; num <= e_num; num++) {
                            char code[12];
                            snprintf(code, sizeof(code), "%s%03d", prefix, num);
                            add_ugc_unique(out_ugcs, &count, max_ugcs, code);
                        }
                        parsed_any = 1;
                    }
                } else {
                    ended_exp = 1; break;
                }
            } else {
                ended_exp = 1; break;
            }
            if (!dash) break;
            tok = dash + 1;
        }
        if (parsed_any && !ended_exp) safe_copy(active_prefix, sizeof(active_prefix), prefix);
        else active_prefix[0] = '\0';
    }
    return count;
}

static void add_state_unique(AlertRecord *a, const char *st) {
    int i;
    if (strlen(st) != 2 || !isupper((unsigned char)st[0]) || !isupper((unsigned char)st[1])) return;
    for (i = 0; i < a->state_count; i++) {
        if (strcmp(a->mentioned_states[i], st) == 0) return;
    }
    if (a->state_count < MAX_STATES_PER_ALERT) {
        safe_copy(a->mentioned_states[a->state_count++], 4, st);
    }
}

static void extract_line_value(const char *raw, const char *key, char *out, size_t cap) {
    const char *p = ci_strstr(raw, key);
    if (!p) return;
    p += strlen(key);
    while (*p == '.' || *p == ' ' || *p == '\t') p++;
    size_t op = 0;
    while (*p && *p != '\r' && *p != '\n' && op + 1 < cap) {
        out[op++] = *p++;
    }
    out[op] = '\0';
    trim_inplace(out);
}

void parse_iembot_message(
    const char *room,
    long long seqnum,
    const char *ts_utc,
    const char *product_id,
    const char *markup,
    AlertRecord *out
) {
    memset(out, 0, sizeof(*out));
    safe_copy(out->room, sizeof(out->room), room ? room : "");
    out->seqnum = seqnum;
    safe_copy(out->ts_utc, sizeof(out->ts_utc), ts_utc ? ts_utc : "");
    safe_copy(out->product_id, sizeof(out->product_id), product_id ? product_id : "");
    snprintf(out->uid, sizeof(out->uid), "%s:%lld:%s", out->room, seqnum, out->product_id);

    strip_xhtml(markup, out->summary, sizeof(out->summary));
    extract_first_href(markup, out->url, sizeof(out->url));
    parse_product_id(out->product_id, out->wfo, out->pil, out->pil3);

    if (!out->wfo[0] && strlen(out->room) == 7 && ci_strstr(out->room, "chat") == out->room + 3) {
        snprintf(out->wfo, sizeof(out->wfo), "%.3s", out->room);
        str_to_upper(out->wfo);
    }

    if (!out->pil3[0]) {
        if (ci_strstr(out->summary, "asos") || ci_strstr(out->summary, "awos") || ci_strstr(out->summary, "reports gust")) {
            safe_copy(out->pil, sizeof(out->pil), "ASOS");
            safe_copy(out->pil3, sizeof(out->pil3), "ASOS");
            const char *gp = ci_strstr(out->summary, "(");
            if (gp) {
                double mph = 0.0;
                if (sscanf(gp, "(%lf mph", &mph) == 1) out->asos_gust_mph = mph;
            }
            if (out->asos_gust_mph <= 0.0) {
                const char *kp = ci_strstr(out->summary, "gust of ");
                if (kp) {
                    double kt = 0.0;
                    if (sscanf(kp + 8, "%lf knot", &kt) == 1) out->asos_gust_mph = kt * 1.15078;
                }
            }
        } else if (ci_strstr(out->summary, "pilot report") || ci_strstr(out->summary, "pirep")) {
            safe_copy(out->pil, sizeof(out->pil), "PIREP");
            safe_copy(out->pil3, sizeof(out->pil3), "PIR");
        } else {
            safe_copy(out->pil, sizeof(out->pil), "BOT");
            safe_copy(out->pil3, sizeof(out->pil3), "BOT");
        }
    }

    parse_vtec_from_url(out->url, out);
    if (!out->url[0] && out->product_id[0]) {
        snprintf(out->url, sizeof(out->url), "https://mesonet.agron.iastate.edu/p.php?pid=%s", out->product_id);
    }

    if (ci_strstr(out->summary, "TORNADO EMERGENCY") || ci_strstr(out->summary, "FLASH FLOOD EMERGENCY")) {
        out->is_emergency = 1;
    }
    if (ci_strstr(out->summary, "PARTICULARLY DANGEROUS SITUATION") || ci_strstr(out->summary, "PDS ")) {
        out->is_pds = 1;
    }
    if (ci_strstr(out->summary, "forecast zone") && ci_strstr(out->summary, "for ")) {
        const char *fp = ci_strstr(out->summary, "for ");
        if (fp && isdigit((unsigned char)fp[4])) out->area_truncated = 1;
    }

    /* Extract [ST] and [County Co, ST] state codes */
    const char *p = out->summary;
    while ((p = strchr(p, '[')) != NULL) {
        if (p[1] && p[2] && p[3] == ']' && isupper((unsigned char)p[1]) && isupper((unsigned char)p[2])) {
            char st[4] = { p[1], p[2], '\0', '\0' };
            add_state_unique(out, st);
        } else {
            const char *cb = strchr(p, ']');
            if (cb && cb - p >= 4 && cb[-3] == ' ' && cb[-4] == ',') {
                char st[4] = { cb[-2], cb[-1], '\0', '\0' };
                str_to_upper(st);
                add_state_unique(out, st);
            }
        }
        p++;
    }

    /* Human title */
    if (out->phenomena[0] && out->significance[0]) {
        const char *pn = vtec_phen_name(out->phenomena);
        const char *sn = vtec_sig_name(out->significance);
        if (pn && sn) {
            if (out->is_emergency) snprintf(out->title, sizeof(out->title), "%s %s - EMERGENCY", pn, sn);
            else if (out->is_pds) snprintf(out->title, sizeof(out->title), "PDS %s %s", pn, sn);
            else snprintf(out->title, sizeof(out->title), "%s %s", pn, sn);
        } else {
            safe_copy(out->title, sizeof(out->title), out->ps_code);
        }
    } else {
        int i, found = 0;
        for (i = 0; i < MAX_ENTH_PRODUCTS; i++) {
            if (ci_eq(ENTH_PRODUCT_DEFS[i].key, out->pil3)) {
                safe_copy(out->title, sizeof(out->title), ENTH_PRODUCT_DEFS[i].label);
                found = 1;
                break;
            }
        }
        if (!found) snprintf(out->title, sizeof(out->title), "%s %s", out->wfo, out->pil3);
    }
    out->priority = PRIO_NORMAL;
}

void enrich_alert_with_raw_text(AlertRecord *a, const char *raw_text, const SbwEntry *sbw) {
    if (raw_text && *raw_text) {
        safe_copy(a->raw_text, sizeof(a->raw_text), raw_text);
        a->ugc_count = parse_ugc_codes(raw_text, a->ugc_codes, MAX_UGCS_PER_ALERT);
        if (!a->vtec_key[0]) parse_vtec_from_raw(raw_text, a);

        if (ci_strstr(raw_text, "TORNADO EMERGENCY") || ci_strstr(raw_text, "FLASH FLOOD EMERGENCY")) {
            a->is_emergency = 1;
        }
        if (ci_strstr(raw_text, "PARTICULARLY DANGEROUS SITUATION") || ci_strstr(raw_text, "THIS IS A PDS")) {
            a->is_pds = 1;
        }
        extract_line_value(raw_text, "TORNADO...", a->tornado_tag, sizeof(a->tornado_tag));
        str_to_upper(a->tornado_tag);
        if (!a->damage_threat[0]) extract_line_value(raw_text, "TORNADO DAMAGE THREAT...", a->damage_threat, sizeof(a->damage_threat));
        if (!a->damage_threat[0]) extract_line_value(raw_text, "FLASH FLOOD DAMAGE THREAT...", a->damage_threat, sizeof(a->damage_threat));
        if (!a->damage_threat[0]) extract_line_value(raw_text, "THUNDERSTORM DAMAGE THREAT...", a->damage_threat, sizeof(a->damage_threat));
        str_to_upper(a->damage_threat);

        char tmp[64] = {0};
        extract_line_value(raw_text, "WIND...", tmp, sizeof(tmp));
        if (!tmp[0]) extract_line_value(raw_text, "MAX WIND GUST...", tmp, sizeof(tmp));
        if (tmp[0]) {
            int w = 0;
            if (sscanf(tmp, "%d", &w) == 1 && w > a->wind_mph) a->wind_mph = w;
        }
        tmp[0] = '\0';
        extract_line_value(raw_text, "HAIL...", tmp, sizeof(tmp));
        if (!tmp[0]) extract_line_value(raw_text, "MAX HAIL SIZE...", tmp, sizeof(tmp));
        if (tmp[0]) {
            double h = 0.0;
            const char *hp = tmp;
            while (*hp && !isdigit((unsigned char)*hp)) hp++;
            if (sscanf(hp, "%lf", &h) == 1 && h > a->hail_in) a->hail_in = h;
        }
        extract_line_value(raw_text, "HAZARD...", a->hazard, sizeof(a->hazard));
        extract_line_value(raw_text, "SOURCE...", a->source, sizeof(a->source));
        extract_line_value(raw_text, "IMPACT...", a->impact, sizeof(a->impact));
        extract_line_value(raw_text, "TIME...MOT...LOC", a->motion, sizeof(a->motion));
    }
    if (sbw) {
        if (sbw->is_emergency) a->is_emergency = 1;
        if (sbw->is_pds) a->is_pds = 1;
        if (sbw->tornado_tag[0] && !a->tornado_tag[0]) safe_copy(a->tornado_tag, sizeof(a->tornado_tag), sbw->tornado_tag);
        if (sbw->damage_threat[0] && !a->damage_threat[0]) safe_copy(a->damage_threat, sizeof(a->damage_threat), sbw->damage_threat);
        if (sbw->wind_mph > a->wind_mph) a->wind_mph = sbw->wind_mph;
        if (sbw->hail_in > a->hail_in) a->hail_in = sbw->hail_in;
    }
    if (a->is_emergency && !ci_strstr(a->title, "EMERGENCY")) {
        char buf[160];
        snprintf(buf, sizeof(buf), "%.145s - EMERGENCY", a->title);
        safe_copy(a->title, sizeof(a->title), buf);
    } else if (a->is_pds && !ci_strstr(a->title, "PDS")) {
        char buf[160];
        snprintf(buf, sizeof(buf), "PDS %.150s", a->title);
        safe_copy(a->title, sizeof(a->title), buf);
    }
}

int needs_raw_text_for_area(const AlertRecord *a) {
    static const char *const check_pils[] = {
        "TOR","SVR","FFW","SQW","EWW","DSW","WSW","NPW","SPS","WCN","FLW","FLS","FFA","RFW","CFW","SVS","FFS", NULL
    };
    int i;
    if (!a->product_id[0] || a->ugc_count > 0) return 0;
    if (a->area_truncated) return 1;
    for (i = 0; check_pils[i]; i++) {
        if (ci_eq(a->pil3, check_pils[i])) return 1;
    }
    return 0;
}

static int ugc_matches_area(const char *ugc, const AppConfig *cfg, const Catalog *cat) {
    int i;
    if (cfg->has_primary_county && ci_eq(ugc, cfg->primary_county.ugc)) return 1;
    if (cfg->enthusiast_mode) {
        for (i = 0; i < cfg->watched_county_count; i++) {
            if (ci_eq(ugc, cfg->watched_counties[i].ugc)) return 1;
        }
        for (i = 0; i < cfg->watched_zone_count; i++) {
            if (ci_eq(ugc, cfg->watched_zones[i].ugc)) return 1;
        }
    }
    if (cfg->auto_link_zone && cat && cat->zones && strlen(ugc) >= 6 && ugc[2] == 'Z') {
        for (i = 0; i < cat->zone_count; i++) {
            if (!ci_eq(cat->zones[i].ugc, ugc)) continue;
            if (cfg->has_primary_county && ci_eq(cat->zones[i].state, cfg->primary_county.state) &&
                ci_contains_word(cat->zones[i].name, cfg->primary_county.name)) {
                return 1;
            }
            if (cfg->enthusiast_mode) {
                int j;
                for (j = 0; j < cfg->watched_county_count; j++) {
                    if (ci_eq(cat->zones[i].state, cfg->watched_counties[j].state) &&
                        ci_contains_word(cat->zones[i].name, cfg->watched_counties[j].name)) {
                        return 1;
                    }
                }
            }
            break;
        }
    }
    return 0;
}

static int summary_matches_one_area(const AlertRecord *a, const AreaItem *it) {
    int i;
    if (!it || !it->name[0] || !it->state[0]) return 0;
    int state_ok = 0;
    for (i = 0; i < a->state_count; i++) {
        if (ci_eq(a->mentioned_states[i], it->state)) { state_ok = 1; break; }
    }
    if (!state_ok) {
        char pat[12];
        snprintf(pat, sizeof(pat), ", %s", it->state);
        if (!ci_strstr(a->summary, pat)) return 0;
    }
    return ci_contains_word(a->summary, it->name);
}

int match_user_area(const AlertRecord *a, const AppConfig *cfg, const Catalog *cat) {
    int i;
    if (a->ugc_count > 0) {
        for (i = 0; i < a->ugc_count; i++) {
            if (ugc_matches_area(a->ugc_codes[i], cfg, cat)) return 1;
        }
        return 0;
    }
    if (cfg->has_primary_county && summary_matches_one_area(a, &cfg->primary_county)) return 1;
    if (cfg->enthusiast_mode) {
        for (i = 0; i < cfg->watched_county_count; i++) {
            if (summary_matches_one_area(a, &cfg->watched_counties[i])) return 1;
        }
        for (i = 0; i < cfg->watched_zone_count; i++) {
            if (summary_matches_one_area(a, &cfg->watched_zones[i])) return 1;
        }
    }
    return 0;
}

static int csv_prefix_match(const char *csv, const char *pil, const char *pil3) {
    char copy[256];
    char *tok;
    if (!csv || !*csv) return 0;
    safe_copy(copy, sizeof(copy), csv);
    tok = copy;
    while (*tok) {
        char *comma = strchr(tok, ',');
        if (comma) *comma = '\0';
        trim_inplace(tok);
        if (*tok) {
            if (ci_starts_with(pil, tok) || ci_eq(pil3, tok)) return 1;
        }
        if (!comma) break;
        tok = comma + 1;
    }
    return 0;
}

static int find_simple_group_idx(const AlertRecord *a) {
    const char *ps = a->ps_code;
    const char *p3 = a->pil3;
    if (ci_eq(ps, "TO.W") || ci_eq(p3, "TOR")) return 0;
    if (ci_eq(ps, "SV.W") || ci_eq(p3, "SVR") || ci_eq(p3, "SVS")) return 1;
    if (ci_eq(ps, "FF.W") || ci_eq(p3, "FFW") || ci_eq(p3, "FFS")) return 2;
    if (ci_eq(ps, "SQ.W") || ci_eq(ps, "EW.W") || ci_eq(ps, "HU.W") || ci_eq(ps, "TY.W") ||
        ci_eq(ps, "TR.W") || ci_eq(ps, "SS.W") || ci_eq(ps, "TS.W") || ci_eq(ps, "DS.W") ||
        ci_eq(p3, "SQW") || ci_eq(p3, "EWW") || ci_eq(p3, "DSW") || ci_eq(p3, "TSU")) return 3;
    if (ci_eq(ps, "MA.W") || ci_eq(ps, "GL.W") || ci_eq(ps, "SR.W") || ci_eq(ps, "SE.W") || ci_eq(p3, "SMW")) return 4;
    if (ci_eq(ps, "TO.A") || ci_eq(ps, "SV.A") || ci_eq(ps, "FF.A") || ci_eq(ps, "WS.A") ||
        ci_eq(ps, "BZ.A") || ci_eq(ps, "HU.A") || ci_eq(ps, "TR.A") || ci_eq(ps, "SS.A") ||
        ci_eq(p3, "SEL") || ci_eq(p3, "SAW") || ci_eq(p3, "WOU") || ci_eq(p3, "FFA") || ci_eq(p3, "WCN")) return 5;
    if (ci_eq(ps, "BZ.W") || ci_eq(ps, "WS.W") || ci_eq(ps, "IS.W") || ci_eq(ps, "LE.W") ||
        ci_eq(ps, "WW.Y") || ci_eq(ps, "WC.W") || ci_eq(ps, "WC.Y") || ci_eq(ps, "EC.W") ||
        ci_eq(ps, "CW.Y") || ci_eq(p3, "WSW")) return 6;
    if (ci_eq(ps, "FL.W") || ci_eq(ps, "FA.W") || ci_eq(ps, "FL.A") || ci_eq(ps, "FA.A") ||
        ci_eq(ps, "FL.Y") || ci_eq(ps, "FA.Y") || ci_eq(p3, "FLW") || ci_eq(p3, "FLS")) return 7;
    if (ci_eq(p3, "NPW") || ci_eq(p3, "RFW") || ci_eq(p3, "CFW") || ci_eq(p3, "SPS") ||
        ci_eq(p3, "MWW") || ci_eq(p3, "AQW") || ci_eq(p3, "AQA")) return 8;
    if (ci_eq(p3, "LSR")) return 9;
    if (ci_eq(p3, "HWO") || ci_eq(p3, "AFD")) return 10;
    return -1;
}

static int find_enth_idx(const char *key) {
    int i;
    for (i = 0; i < MAX_ENTH_PRODUCTS; i++) {
        if (ci_eq(ENTH_PRODUCT_DEFS[i].key, key)) return i;
    }
    return -1;
}

static int has_any_area(const AppConfig *cfg) {
    return cfg->has_primary_county || (cfg->enthusiast_mode && (cfg->watched_county_count > 0 || cfg->watched_zone_count > 0));
}

static int state_watched(const AppConfig *cfg, const char *st) {
    int i;
    if (cfg->has_primary_county && ci_eq(cfg->primary_county.state, st)) return 1;
    for (i = 0; i < cfg->watched_county_count; i++) if (ci_eq(cfg->watched_counties[i].state, st)) return 1;
    for (i = 0; i < cfg->watched_zone_count; i++) if (ci_eq(cfg->watched_zones[i].state, st)) return 1;
    return 0;
}

int evaluate_alert(
    AlertRecord *a,
    const AppConfig *cfg,
    const Catalog *cat,
    AlertPriority *out_tier,
    char *out_reason,
    size_t reason_cap
) {
    int i;
    a->matched_area = match_user_area(a, cfg, cat);
    int has_area = has_any_area(cfg);
    *out_tier = PRIO_SILENT;
    if (out_reason && reason_cap) out_reason[0] = '\0';

    if (cfg->enthusiast_mode && cfg->filter_national_by_state && ci_eq(a->room, "botstalk") && has_area && a->state_count > 0) {
        int st_ok = 0;
        for (i = 0; i < a->state_count; i++) {
            if (state_watched(cfg, a->mentioned_states[i])) { st_ok = 1; break; }
        }
        if (!st_ok) { safe_copy(out_reason, reason_cap, "Outside watched state(s)"); return 0; }
    }

    if (!cfg->enthusiast_mode) {
        int gi = find_simple_group_idx(a);
        if (gi < 0) { safe_copy(out_reason, reason_cap, "Not in simple alert groups"); return 0; }
        if (!cfg->simple_enabled[gi]) { safe_copy(out_reason, reason_cap, "Category disabled"); return 0; }
        if (ci_eq(a->vtec_action, "EXP") || ci_eq(a->vtec_action, "CAN") || ci_eq(a->vtec_action, "ROU")) {
            safe_copy(out_reason, reason_cap, "Routine VTEC action"); return 0;
        }
        if (ci_eq(a->vtec_action, "CON") && !ci_eq(a->pil3, "TOR") && !ci_eq(a->pil3, "SVR") && !ci_eq(a->pil3, "FFW")) {
            safe_copy(out_reason, reason_cap, "Continuation suppressed"); return 0;
        }
        AlertPriority tier = SIMPLE_GROUP_DEFS[gi].tier;
        if (has_area && gi != 10) {
            if (cfg->simple_scope == SCOPE_COUNTY && !a->matched_area) {
                safe_copy(out_reason, reason_cap, "Outside selected county"); return 0;
            }
            if (cfg->simple_scope == SCOPE_COUNTY_PLUS_URGENT_WFO && !a->matched_area && tier != PRIO_URGENT) {
                safe_copy(out_reason, reason_cap, "Outside county (non-urgent)"); return 0;
            }
        }
        if (a->is_emergency || a->is_pds) tier = PRIO_URGENT;
        *out_tier = tier;
        safe_copy(out_reason, reason_cap, SIMPLE_GROUP_DEFS[gi].label);
        return 1;
    }

    /* Weather Enthusiast Mode */
    if (csv_prefix_match(cfg->custom_pil_block, a->pil, a->pil3)) {
        safe_copy(out_reason, reason_cap, "Blocked by custom PIL denylist");
        return 0;
    }
    int custom_allow = csv_prefix_match(cfg->custom_pil_allow, a->pil, a->pil3);

    if (a->vtec_action[0] && !a->is_emergency) {
        int act_ok = 0, known = 0;
        for (i = 0; i < MAX_VTEC_ACTIONS; i++) {
            if (ci_eq(a->vtec_action, VTEC_ACTION_CODES[i])) {
                known = 1;
                act_ok = cfg->vtec_action_enabled[i];
                break;
            }
        }
        if (known && !act_ok) { safe_copy(out_reason, reason_cap, "VTEC action filtered"); return 0; }
    }

    int ei = find_enth_idx(a->pil3);
    int enabled = custom_allow;
    AlertPriority tier = PRIO_NORMAL;
    AreaScope scope = SCOPE_WFO;
    if (ei >= 0) {
        enabled = cfg->enth_rules[ei].enabled || custom_allow;
        tier = cfg->enth_rules[ei].priority;
        scope = cfg->enth_rules[ei].scope;
    }
    if (!enabled) { safe_copy(out_reason, reason_cap, "Product disabled"); return 0; }
    if (has_area && scope == SCOPE_COUNTY && !a->matched_area) {
        safe_copy(out_reason, reason_cap, "Outside watched county/zone");
        return 0;
    }
    if (ci_eq(a->pil3, "ASOS") && a->asos_gust_mph < (double)cfg->asos_min_gust_mph) {
        safe_copy(out_reason, reason_cap, "ASOS gust below threshold");
        return 0;
    }
    if (ci_eq(a->pil3, "SVR") && cfg->svr_only_significant) {
        int sig_dmg = ci_eq(a->damage_threat, "CONSIDERABLE") || ci_eq(a->damage_threat, "DESTRUCTIVE") || ci_eq(a->damage_threat, "CATASTROPHIC");
        if (!sig_dmg && a->wind_mph < cfg->svr_min_wind_mph && a->hail_in < cfg->svr_min_hail_in) {
            safe_copy(out_reason, reason_cap, "SVR below threshold");
            return 0;
        }
    }

    int esc = 0;
    if (cfg->esc_emergency && a->is_emergency) esc = 1;
    if (cfg->esc_pds && a->is_pds) esc = 1;
    if (cfg->esc_obs_tornado && ci_strstr(a->tornado_tag, "OBSERVED")) esc = 1;
    if (cfg->esc_destructive && (ci_eq(a->damage_threat, "DESTRUCTIVE") || ci_eq(a->damage_threat, "CATASTROPHIC"))) esc = 1;
    if (cfg->esc_considerable && ci_eq(a->damage_threat, "CONSIDERABLE")) esc = 1;
    if (cfg->esc_wind_mph > 0 && a->wind_mph >= cfg->esc_wind_mph) esc = 1;
    if (cfg->esc_hail_in > 0.0 && a->hail_in >= cfg->esc_hail_in) esc = 1;
    if (esc && tier < PRIO_URGENT) tier = PRIO_URGENT;

    if (tier == PRIO_SILENT) { safe_copy(out_reason, reason_cap, "Silent log only"); return 0; }
    *out_tier = tier;
    snprintf(out_reason, reason_cap, "Matched %s%s", a->pil3, esc ? " (Escalated)" : "");
    return 1;
}

int in_quiet_hours_hm(const AppConfig *cfg, int hour, int minute) {
    int sh = 22, sm = 30, eh = 7, em = 0;
    if (!cfg->quiet_hours_enabled) return 0;
    if (sscanf(cfg->quiet_start, "%d:%d", &sh, &sm) != 2) return 0;
    if (sscanf(cfg->quiet_end, "%d:%d", &eh, &em) != 2) return 0;
    int now = hour * 60 + minute;
    int s = sh * 60 + sm;
    int e = eh * 60 + em;
    if (s <= e) return now >= s && now <= e;
    return now >= s || now <= e;
}

void build_simulated_alert(const char *preset, const AppConfig *cfg, double now_ts, AlertRecord *out) {
    const char *cname = cfg->has_primary_county ? cfg->primary_county.name : "Polk";
    const char *st = cfg->has_primary_county ? cfg->primary_county.state : "IA";
    const char *ugc = cfg->has_primary_county ? cfg->primary_county.ugc : "IAC153";
    const char *wfo = cfg->has_primary_county && cfg->primary_county.wfo[0] ? cfg->primary_county.wfo :
                      (cfg->wfo_count > 0 ? cfg->wfos[0] : "DMX");
    char room[16], pid[96], markup[512], raw[1024];
    AlertPriority tier = PRIO_NORMAL;
    snprintf(room, sizeof(room), "%schat", wfo);
    str_to_lower(room);

    if (ci_eq(preset, "tor_emergency")) {
        snprintf(pid, sizeof(pid), "202612191700-K%s-WFUS53-TOR%s", wfo, wfo);
        snprintf(markup, sizeof(markup), "<p>%s <a href='https://mesonet.agron.iastate.edu/vtec/f/2026-O-NEW-K%s-TO-W-0997_2026-12-19T17:45Z'>issues Tornado Warning</a> (TORNADO EMERGENCY) for %s [%s] (TEST)</p>", wfo, wfo, cname, st);
        snprintf(raw, sizeof(raw), "WFUS53 K%s\nTOR%s\n%s-235959-\n/O.NEW.K%s.TO.W.0997.261219T1700Z-261219T1745Z/\nTORNADO EMERGENCY\nTHIS IS A PARTICULARLY DANGEROUS SITUATION.\nHAZARD...Deadly tornado.\nSOURCE...Spotters confirmed.\nIMPACT...Life-threatening situation.\nTORNADO...OBSERVED\nTORNADO DAMAGE THREAT...CATASTROPHIC\nTIME...MOT...LOC 245DEG 42KT\n$$", wfo, wfo, ugc, wfo);
        tier = PRIO_URGENT;
    } else if (ci_eq(preset, "tor")) {
        snprintf(pid, sizeof(pid), "202612191700-K%s-WFUS53-TOR%s", wfo, wfo);
        snprintf(markup, sizeof(markup), "<p>%s <a href='https://mesonet.agron.iastate.edu/vtec/f/2026-O-NEW-K%s-TO-W-0999_2026-12-19T17:45Z'>issues Tornado Warning</a> for %s [%s] (TEST)</p>", wfo, wfo, cname, st);
        snprintf(raw, sizeof(raw), "WFUS53 K%s\nTOR%s\n%s-235959-\n/O.NEW.K%s.TO.W.0999.261219T1700Z-261219T1745Z/\nHAZARD...Tornado.\nSOURCE...Radar indicated.\nIMPACT...Flying debris dangerous.\nTORNADO...RADAR INDICATED\nTIME...MOT...LOC 240DEG 35KT\n$$", wfo, wfo, ugc, wfo);
        tier = PRIO_URGENT;
    } else if (ci_eq(preset, "svr")) {
        snprintf(pid, sizeof(pid), "202612191700-K%s-WUUS53-SVR%s", wfo, wfo);
        snprintf(markup, sizeof(markup), "<p>%s <a href='https://mesonet.agron.iastate.edu/vtec/f/2026-O-NEW-K%s-SV-W-0998_2026-12-19T18:00Z'>issues Severe Thunderstorm Warning</a> for %s [%s] (TEST)</p>", wfo, wfo, cname, st);
        snprintf(raw, sizeof(raw), "WUUS53 K%s\nSVR%s\n%s-235959-\n/O.NEW.K%s.SV.W.0998.261219T1700Z-261219T1800Z/\nHAZARD...70 mph wind gusts and quarter size hail.\nWIND...70MPH\nHAIL...1.00IN\nTHUNDERSTORM DAMAGE THREAT...CONSIDERABLE\n$$", wfo, wfo, ugc, wfo);
        tier = PRIO_URGENT;
    } else if (ci_eq(preset, "watch")) {
        snprintf(pid, sizeof(pid), "202612191700-K%s-WWUS63-WCN%s", wfo, wfo);
        snprintf(markup, sizeof(markup), "<p>%s <a href='https://mesonet.agron.iastate.edu/vtec/f/2026-O-NEW-K%s-TO-A-0999_2026-12-20T01:00Z'>issues Tornado Watch</a> for %s [%s] (TEST)</p>", wfo, wfo, cname, st);
        snprintf(raw, sizeof(raw), "WWUS63 K%s\nWCN%s\n%s-235959-\n/O.NEW.K%s.TO.A.0999.261219T1700Z-261220T0100Z/\nTornado Watch test simulation.\n$$", wfo, wfo, ugc, wfo);
        tier = PRIO_HIGH;
    } else if (ci_eq(preset, "lsr")) {
        snprintf(pid, sizeof(pid), "202612191700-K%s-NWUS53-LSR%s", wfo, wfo);
        snprintf(markup, sizeof(markup), "<p>2 N %s [%s Co, %s] TRAINED SPOTTER reports HAIL of 1.75 INCH (TEST)</p>", cname, cname, st);
        snprintf(raw, sizeof(raw), "NWUS53 K%s\nLSR%s\n1.75 inch golfball hail reported by spotter. (TEST)\n$$", wfo, wfo);
        tier = PRIO_NORMAL;
    } else if (ci_eq(preset, "afd")) {
        snprintf(pid, sizeof(pid), "202612191700-K%s-FXUS63-AFD%s", wfo, wfo);
        snprintf(markup, sizeof(markup), "<p>%s issues Area Forecast Discussion (AFD) (TEST)</p>", wfo);
        snprintf(raw, sizeof(raw), "FXUS63 K%s\nAFD%s\nStrong shear supports organized convection later today. (TEST)\n$$", wfo, wfo);
        tier = PRIO_NORMAL;
    } else {
        snprintf(pid, sizeof(pid), "202612191700-K%s-WWUS83-SPS%s", wfo, wfo);
        snprintf(markup, sizeof(markup), "<p>%s issues Special Weather Statement for %s [%s] (TEST)</p>", wfo, cname, st);
        snprintf(raw, sizeof(raw), "WWUS83 K%s\nSPS%s\n%s-235959-\nGusty winds to 45 mph expected. (TEST)\n$$", wfo, wfo, ugc);
        tier = PRIO_NORMAL;
    }

    parse_iembot_message(room, 90000000LL + (long long)((long long)now_ts % 999999), "TEST-UTC", pid, markup, out);
    enrich_alert_with_raw_text(out, raw, NULL);
    out->received_at = now_ts;
    out->simulated = 1;
    out->matched_area = 1;
    out->priority = tier;
    snprintf(out->match_reason, sizeof(out->match_reason), "Simulated %s", preset);
    char tbuf[160];
    snprintf(tbuf, sizeof(tbuf), "[TEST] %.150s", out->title);
    safe_copy(out->title, sizeof(out->title), tbuf);
}
