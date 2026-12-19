#ifndef IEM_CORE_H
#define IEM_CORE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_WFOS 200
#define MAX_AREAS 64
#define MAX_WATCHED_WFOS 32
#define MAX_SIMPLE_GROUPS 11
#define MAX_ENTH_PRODUCTS 48
#define MAX_VTEC_ACTIONS 10
#define MAX_UGCS_PER_ALERT 64
#define MAX_STATES_PER_ALERT 16
#define MAX_ROOM_SEQS 40

typedef enum {
    PRIO_SILENT = 0,
    PRIO_NORMAL = 1,
    PRIO_HIGH = 2,
    PRIO_URGENT = 3
} AlertPriority;

typedef enum {
    SCOPE_COUNTY = 0,
    SCOPE_COUNTY_PLUS_URGENT_WFO = 1,
    SCOPE_WFO = 2
} AreaScope;

typedef struct {
    char id[8];
    char name[64];
    char state[8];
} WfoInfo;

typedef struct {
    char ugc[12];
    char name[64];
    char state[8];
    char wfo[8];
} AreaItem;

typedef struct {
    int enabled;
    AlertPriority priority;
    AreaScope scope; /* SCOPE_COUNTY or SCOPE_WFO */
} EnthRule;

typedef struct {
    const char *key;
    const char *label;
    const char *category;
    int default_enabled;
    AlertPriority default_priority;
    AreaScope default_scope;
} EnthProductDef;

typedef struct {
    const char *id;
    const char *label;
    const char *subtitle;
    AlertPriority tier;
    int default_enabled;
} SimpleGroupDef;

typedef struct {
    char room[16];
    long long seqnum;
} RoomSeq;

typedef struct {
    int enthusiast_mode;
    int paused;

    int has_primary_county;
    AreaItem primary_county;
    int auto_link_zone;
    AreaItem watched_counties[MAX_AREAS];
    int watched_county_count;
    AreaItem watched_zones[MAX_AREAS];
    int watched_zone_count;
    char wfos[MAX_WATCHED_WFOS][8];
    int wfo_count;
    AreaScope simple_scope;

    int nat_spc;
    int nat_wpc;
    int nat_nhc;
    int nat_botstalk;
    int filter_national_by_state;

    int simple_enabled[MAX_SIMPLE_GROUPS];
    EnthRule enth_rules[MAX_ENTH_PRODUCTS];
    int vtec_action_enabled[MAX_VTEC_ACTIONS];
    char custom_pil_allow[256];
    char custom_pil_block[256];

    /* IBW escalation & thresholds */
    int esc_emergency;
    int esc_pds;
    int esc_obs_tornado;
    int esc_considerable;
    int esc_destructive;
    int esc_wind_mph;
    double esc_hail_in;
    int svr_only_significant;
    int svr_min_wind_mph;
    double svr_min_hail_in;
    int asos_min_gust_mph;

    /* Notifications & DND */
    int notif_enabled;
    int bypass_dnd;
    int persistent_urgent;
    int urgent_popup_window;
    int show_vtec_in_body;
    int include_wmo_headers;
    int dedupe_window_sec;
    int quiet_hours_enabled;
    char quiet_start[8];
    char quiet_end[8];
    int quiet_allow_urgent;

    /* Audio */
    int audio_normal_enabled;
    float audio_normal_vol;
    char audio_normal_path[512];
    int audio_watch_enabled;
    float audio_watch_vol;
    char audio_watch_path[512];
    int audio_urgent_enabled;
    float audio_urgent_vol;
    int audio_urgent_repeats;
    int audio_urgent_style; /* 0=siren, 1=eas, 2=alarm */
    char audio_urgent_path[512];
    char audio_emergency_path[512];

    /* App */
    int close_to_tray;
    int autostart;
    int poll_interval_sec;
    int sbw_poll_interval_sec;
    int enable_sbw_sync;
    int auto_fetch_nwstext;

    RoomSeq room_seqs[MAX_ROOM_SEQS];
    int room_seq_count;
} AppConfig;

typedef struct {
    char uid[160];
    char room[16];
    long long seqnum;
    char ts_utc[32];
    double received_at;
    char product_id[96];
    char pil[16];
    char pil3[12];
    char wfo[8];
    char wfo4[8];
    char title[160];
    char summary[1024];
    char url[320];
    char vtec_url[320];
    char vtec_key[48];
    char vtec_action[8];
    char phenomena[8];
    char significance[4];
    char ps_code[12];
    int eventid;
    int is_emergency;
    int is_pds;
    char tornado_tag[32];
    char damage_threat[32];
    int wind_mph;
    double hail_in;
    double asos_gust_mph;
    char hazard[192];
    char source[192];
    char impact[256];
    char motion[128];
    char ugc_codes[MAX_UGCS_PER_ALERT][12];
    int ugc_count;
    char mentioned_states[MAX_STATES_PER_ALERT][4];
    int state_count;
    int area_truncated;
    int matched_area;
    AlertPriority priority;
    int notified;
    int simulated;
    char match_reason[128];
    char raw_text[8192];
} AlertRecord;

typedef struct {
    WfoInfo wfos[MAX_WFOS];
    int wfo_count;
    AreaItem *counties;
    int county_count;
    AreaItem *zones;
    int zone_count;
} Catalog;

typedef struct {
    char wfo[8];
    char ps[64];
    char phenomena[8];
    char significance[4];
    int year;
    int eventid;
    int is_emergency;
    int is_pds;
    int wind_mph;
    double hail_in;
    char tornado_tag[32];
    char damage_threat[32];
    char expire_utc[32];
    char href[256];
} SbwEntry;

extern const SimpleGroupDef SIMPLE_GROUP_DEFS[MAX_SIMPLE_GROUPS];
extern const EnthProductDef ENTH_PRODUCT_DEFS[MAX_ENTH_PRODUCTS];
extern const char *const VTEC_ACTION_CODES[MAX_VTEC_ACTIONS];
extern const char *const VTEC_ACTION_LABELS[MAX_VTEC_ACTIONS];

void config_init_defaults(AppConfig *cfg);
int config_load_json(AppConfig *cfg, const char *json_text, size_t len);
char *config_to_json(const AppConfig *cfg);
long long config_get_room_seq(const AppConfig *cfg, const char *room);
void config_set_room_seq(AppConfig *cfg, const char *room, long long seq);
int config_has_wfo(const AppConfig *cfg, const char *wfo);
void config_add_wfo(AppConfig *cfg, const char *wfo);
void config_remove_wfo(AppConfig *cfg, const char *wfo);
int config_active_rooms(const AppConfig *cfg, char out_rooms[][16], int max_rooms);

void catalog_init_fallback(Catalog *cat);
void catalog_free(Catalog *cat);
int catalog_parse_wfos_json(Catalog *cat, const char *json_text, size_t len);
int catalog_parse_ugcs_json(Catalog *cat, const char *json_text, size_t len);
const WfoInfo *catalog_find_wfo(const Catalog *cat, const char *id);

void parse_product_id(const char *pid, char *out_wfo, char *out_pil, char *out_pil3);
void classify_pil(const char *pil, char *out_pil3);
void strip_xhtml(const char *markup, char *out, size_t out_cap);
int parse_ugc_codes(const char *raw_text, char out_ugcs[][12], int max_ugcs);
void parse_iembot_message(
    const char *room,
    long long seqnum,
    const char *ts_utc,
    const char *product_id,
    const char *markup,
    AlertRecord *out
);
void enrich_alert_with_raw_text(AlertRecord *a, const char *raw_text, const SbwEntry *sbw);
int needs_raw_text_for_area(const AlertRecord *a);
int match_user_area(const AlertRecord *a, const AppConfig *cfg, const Catalog *cat);
int evaluate_alert(
    AlertRecord *a,
    const AppConfig *cfg,
    const Catalog *cat,
    AlertPriority *out_tier,
    char *out_reason,
    size_t reason_cap
);
int in_quiet_hours_hm(const AppConfig *cfg, int hour, int minute);
void build_simulated_alert(const char *preset, const AppConfig *cfg, double now_ts, AlertRecord *out);
const char *priority_label(AlertPriority p);

#ifdef __cplusplus
}
#endif

#endif
