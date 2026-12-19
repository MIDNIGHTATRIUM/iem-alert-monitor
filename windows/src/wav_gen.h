#ifndef IEM_WAV_GEN_H
#define IEM_WAV_GEN_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    TONE_NORMAL = 0,
    TONE_WATCH = 1,
    TONE_SIREN = 2,
    TONE_EAS = 3,
    TONE_EMERGENCY = 4
} ToneStyle;

/*
 * Builds a complete RIFF/WAVE mono 16-bit PCM buffer in memory (suitable for PlaySoundW SND_MEMORY).
 * Caller must free() returned pointer. volume in [0.0, 1.0]. repeats clamped [1, 6].
 */
unsigned char *wav_generate_tone(ToneStyle style, float volume, int repeats, size_t *out_len);

#ifdef __cplusplus
}
#endif

#endif
