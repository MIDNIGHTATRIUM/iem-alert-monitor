#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/core.h"
#include "../src/json_mini.h"
#include "../src/wav_gen.h"

/* Release-safe check macro (assert() is compiled out when NDEBUG is set in Release CI builds). */
#define assert(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "CHECK FAILED (%s:%d): %s\n", __FILE__, __LINE__, #cond); \
        exit(1); \
    } \
} while (0)

static void test_json_and_config(void) {
    AppConfig cfg, cfg2;
    config_init_defaults(&cfg);
    cfg.enthusiast_mode = 1;
    cfg.has_primary_county = 1;
    strcpy(cfg.primary_county.ugc, "IAC153");
    strcpy(cfg.primary_county.name, "Polk");
    strcpy(cfg.primary_county.state, "IA");
    strcpy(cfg.primary_county.wfo, "DMX");
    config_add_wfo(&cfg, "KDMX");
    assert(cfg.wfo_count == 1 && strcmp(cfg.wfos[0], "DMX") == 0);
    config_set_room_seq(&cfg, "dmxchat", 10081234LL);
    strcpy(cfg.custom_pil_allow, "SWOMCD,AFD");

    char *js = config_to_json(&cfg);
    assert(js != NULL);
    config_init_defaults(&cfg2);
    assert(config_load_json(&cfg2, js, strlen(js)) == 1);
    assert(cfg2.enthusiast_mode == 1);
    assert(cfg2.has_primary_county == 1);
    assert(strcmp(cfg2.primary_county.ugc, "IAC153") == 0);
    assert(cfg2.wfo_count == 1 && strcmp(cfg2.wfos[0], "DMX") == 0);
    assert(config_get_room_seq(&cfg2, "dmxchat") == 10081234LL);
    assert(strcmp(cfg2.custom_pil_allow, "SWOMCD,AFD") == 0);
    free(js);

    char rooms[8][16];
    cfg2.nat_spc = 1;
    int nr = config_active_rooms(&cfg2, rooms, 8);
    assert(nr == 2 && strcmp(rooms[0], "dmxchat") == 0 && strcmp(rooms[1], "spcchat") == 0);
    printf("PASS: test_json_and_config\n");
}

static void test_parser_and_ugc(void) {
    char wfo[8], pil[16], pil3[12];
    parse_product_id("202612191611-KOTX-FTUS46-TAFPUW-AAA", wfo, pil, pil3);
    assert(strcmp(wfo, "OTX") == 0 && strcmp(pil, "TAFPUW") == 0 && strcmp(pil3, "TAF") == 0);

    parse_product_id("202612191613-KWNS-ACUS11-SWOMCD", wfo, pil, pil3);
    assert(strcmp(pil3, "MCD") == 0);

    char ugcs[64][12];
    const char *raw =
        "WWUS83 KDMX 162251\n"
        "SPSDMX\n"
        "IAZ004>007-015>017-\n"
        "044>046-170300-\n"
        "IAC153-170300-\n"
        "$$\n";
    int n = parse_ugc_codes(raw, ugcs, 64);
    int has004 = 0, has045 = 0, has153 = 0, has170 = 0;
    for (int i = 0; i < n; i++) {
        if (strcmp(ugcs[i], "IAZ004") == 0) has004 = 1;
        if (strcmp(ugcs[i], "IAZ045") == 0) has045 = 1;
        if (strcmp(ugcs[i], "IAC153") == 0) has153 = 1;
        if (strcmp(ugcs[i], "IAZ170") == 0) has170 = 1;
    }
    assert(has004 && has045 && has153 && !has170);

    AlertRecord a;
    parse_iembot_message(
        "apxchat", 10081354, "2026-12-19 16:15:00", "202612191615-KAPX-WHUS73-MWWAPX",
        "<p>APX <a href='https://mesonet.agron.iastate.edu/vtec/f/2026-O-EXB-KAPX-GL-W-0025_2026-12-19T21:00Z'>upgrades to Gale Warning</a></p>",
        &a
    );
    assert(strcmp(a.vtec_action, "EXB") == 0);
    assert(strcmp(a.ps_code, "GL.W") == 0);
    assert(a.eventid == 25);

    parse_iembot_message(
        "ounchat", 10005783, "2026-12-16 20:56:04", "",
        "<p>Frederick,OK (FDR) ASOS reports <strong>gust of 55 knots (63.3 mph) from WNW</strong></p>",
        &a
    );
    assert(strcmp(a.pil3, "ASOS") == 0);
    assert(fabs(a.asos_gust_mph - 63.3) < 0.2);
    printf("PASS: test_parser_and_ugc\n");
}

static void test_rules_and_ibw(void) {
    AppConfig cfg;
    Catalog cat;
    config_init_defaults(&cfg);
    catalog_init_fallback(&cat);
    cfg.has_primary_county = 1;
    strcpy(cfg.primary_county.ugc, "IAC153");
    strcpy(cfg.primary_county.name, "Polk");
    strcpy(cfg.primary_county.state, "IA");
    strcpy(cfg.primary_county.wfo, "DMX");
    config_add_wfo(&cfg, "DMX");

    AlertRecord a;
    AlertPriority tier;
    char reason[128];

    /* Tornado Warning inside Polk, IA -> URGENT */
    parse_iembot_message(
        "dmxchat", 1, "2026-05-21 21:15:00", "202605212115-KDMX-WFUS53-TORDMX",
        "<p>DMX <a href='https://mesonet.agron.iastate.edu/vtec/f/2026-O-NEW-KDMX-TO-W-0012_2026-05-21T22:00Z'>issues Tornado Warning</a> for Polk [IA]</p>",
        &a
    );
    assert(evaluate_alert(&a, &cfg, &cat, &tier, reason, sizeof(reason)) == 1);
    assert(tier == PRIO_URGENT);

    /* Cross-state Polk, MN must NOT match Polk, IA */
    parse_iembot_message(
        "fgfchat", 2, "2026-05-21 21:16:00", "202605212116-KFGF-WFUS53-TORFGF",
        "<p>FGF <a href='https://mesonet.agron.iastate.edu/vtec/f/2026-O-NEW-KFGF-TO-W-0001_2026-05-21T22:00Z'>issues Tornado Warning</a> for Polk [MN]</p>",
        &a
    );
    assert(evaluate_alert(&a, &cfg, &cat, &tier, reason, sizeof(reason)) == 0);

    /* Enthusiast mode IBW escalation & SVR gating */
    cfg.enthusiast_mode = 1;
    cfg.svr_only_significant = 1;
    cfg.svr_min_wind_mph = 70;
    cfg.svr_min_hail_in = 1.75;
    cfg.enth_rules[1].priority = PRIO_NORMAL; /* SVR */
    cfg.enth_rules[1].scope = SCOPE_WFO;
    parse_iembot_message(
        "dmxchat", 3, "2026-05-21 22:00:00", "202605212200-KDMX-WUUS53-SVRDMX",
        "<p>DMX <a href='https://mesonet.agron.iastate.edu/vtec/f/2026-O-NEW-KDMX-SV-W-0005_2026-05-21T23:00Z'>issues Severe Thunderstorm Warning</a> for Story [IA]</p>",
        &a
    );
    enrich_alert_with_raw_text(&a, "WIND...60MPH\nHAIL...1.00IN\n", NULL);
    assert(evaluate_alert(&a, &cfg, &cat, &tier, reason, sizeof(reason)) == 0);

    enrich_alert_with_raw_text(&a, "WIND...80MPH\nHAIL...2.00IN\nTHUNDERSTORM DAMAGE THREAT...DESTRUCTIVE\n", NULL);
    assert(evaluate_alert(&a, &cfg, &cat, &tier, reason, sizeof(reason)) == 1);
    assert(tier == PRIO_URGENT);

    /* Quiet hours overnight wrap */
    cfg.quiet_hours_enabled = 1;
    assert(in_quiet_hours_hm(&cfg, 23, 15) == 1);
    assert(in_quiet_hours_hm(&cfg, 3, 0) == 1);
    assert(in_quiet_hours_hm(&cfg, 12, 0) == 0);

    /* Simulated emergency */
    build_simulated_alert("tor_emergency", &cfg, 1700000000.0, &a);
    assert(a.is_emergency == 1 && a.is_pds == 1 && a.priority == PRIO_URGENT);

    catalog_free(&cat);
    printf("PASS: test_rules_and_ibw\n");
}

static void test_wav_gen(void) {
    ToneStyle styles[] = { TONE_NORMAL, TONE_WATCH, TONE_SIREN, TONE_EAS, TONE_EMERGENCY };
    for (size_t i = 0; i < 5; i++) {
        size_t len = 0;
        unsigned char *wav = wav_generate_tone(styles[i], 0.85f, 1, &len);
        assert(wav != NULL && len > 10000);
        assert(memcmp(wav, "RIFF", 4) == 0 && memcmp(wav + 8, "WAVE", 4) == 0);
        free(wav);
    }
    printf("PASS: test_wav_gen\n");
}

int main(void) {
    test_json_and_config();
    test_parser_and_ugc();
    test_rules_and_ibw();
    test_wav_gen();
    printf("ALL C CORE TESTS PASSED!\n");
    return 0;
}
