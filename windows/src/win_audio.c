#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include "win_audio.h"
#include "wav_gen.h"

#include <windows.h>
#include <mmsystem.h>
#include <stdlib.h>

static CRITICAL_SECTION g_cs;
static int g_inited = 0;
static unsigned char *g_wav_buf = NULL;
static volatile LONG g_playing = 0;
static DWORD g_play_until = 0;

void win_audio_init(void) {
    if (!g_inited) {
        InitializeCriticalSection(&g_cs);
        g_inited = 1;
    }
}

void win_audio_stop(void) {
    PlaySoundW(NULL, NULL, 0);
    if (g_inited) {
        EnterCriticalSection(&g_cs);
        free(g_wav_buf);
        g_wav_buf = NULL;
        LeaveCriticalSection(&g_cs);
    }
    InterlockedExchange(&g_playing, 0);
    g_play_until = 0;
}

void win_audio_shutdown(void) {
    win_audio_stop();
    if (g_inited) {
        DeleteCriticalSection(&g_cs);
        g_inited = 0;
    }
}

int win_audio_is_playing(void) {
    if (InterlockedCompareExchange(&g_playing, 0, 0) == 0) return 0;
    if (g_play_until && (LONG)(GetTickCount() - g_play_until) > 0) {
        InterlockedExchange(&g_playing, 0);
        return 0;
    }
    return 1;
}

void win_audio_play_tier(AlertPriority tier, int is_emergency, const AppConfig *cfg) {
    const char *custom = "";
    ToneStyle style = TONE_NORMAL;
    float vol = 0.7f;
    int repeats = 1;
    int est_ms = 1200;

    if (tier == PRIO_URGENT) {
        if (!cfg->audio_urgent_enabled) return;
        custom = (is_emergency && cfg->audio_emergency_path[0]) ? cfg->audio_emergency_path : cfg->audio_urgent_path;
        style = is_emergency ? TONE_EMERGENCY : (cfg->audio_urgent_style == 1 ? TONE_EAS : (cfg->audio_urgent_style == 2 ? TONE_EMERGENCY : TONE_SIREN));
        vol = cfg->audio_urgent_vol;
        repeats = cfg->audio_urgent_repeats + (is_emergency ? 1 : 0);
        est_ms = repeats * 2600;
    } else if (tier == PRIO_HIGH) {
        if (!cfg->audio_watch_enabled) return;
        custom = cfg->audio_watch_path;
        style = TONE_WATCH;
        vol = cfg->audio_watch_vol;
        repeats = 1;
        est_ms = 1500;
    } else if (tier == PRIO_NORMAL) {
        if (!cfg->audio_normal_enabled) return;
        custom = cfg->audio_normal_path;
        style = TONE_NORMAL;
        vol = cfg->audio_normal_vol;
        repeats = 1;
        est_ms = 1000;
    } else {
        return;
    }

    win_audio_stop();

    if (custom && custom[0]) {
        wchar_t wpath[MAX_PATH];
        MultiByteToWideChar(CP_UTF8, 0, custom, -1, wpath, MAX_PATH);
        DWORD attr = GetFileAttributesW(wpath);
        if (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY)) {
            if (PlaySoundW(wpath, NULL, SND_FILENAME | SND_ASYNC | SND_NODEFAULT)) {
                InterlockedExchange(&g_playing, 1);
                g_play_until = GetTickCount() + (DWORD)est_ms;
                return;
            }
        }
    }

    size_t wav_len = 0;
    unsigned char *wav = wav_generate_tone(style, vol, repeats, &wav_len);
    if (!wav || wav_len < 44) {
        free(wav);
        return;
    }

    EnterCriticalSection(&g_cs);
    free(g_wav_buf);
    g_wav_buf = wav;
    BOOL ok = PlaySoundW((LPCWSTR)g_wav_buf, NULL, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
    LeaveCriticalSection(&g_cs);
    if (ok) {
        InterlockedExchange(&g_playing, 1);
        g_play_until = GetTickCount() + (DWORD)est_ms;
    }
}
