#include "wav_gen.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define SAMPLE_RATE 44100

static void put_u16_le(unsigned char *p, unsigned int v) {
    p[0] = (unsigned char)(v & 0xFFu);
    p[1] = (unsigned char)((v >> 8) & 0xFFu);
}

static void put_u32_le(unsigned char *p, unsigned int v) {
    p[0] = (unsigned char)(v & 0xFFu);
    p[1] = (unsigned char)((v >> 8) & 0xFFu);
    p[2] = (unsigned char)((v >> 16) & 0xFFu);
    p[3] = (unsigned char)((v >> 24) & 0xFFu);
}

static float env_at(double t, double dur, double att, double rel) {
    if (t < att) return (float)(t / (att > 1e-6 ? att : 1e-6));
    if (t > dur - rel) {
        double r = (dur - t) / (rel > 1e-6 ? rel : 1e-6);
        return r < 0.0 ? 0.0f : (float)r;
    }
    return 1.0f;
}

typedef struct {
    short *pcm;
    size_t count;
    size_t cap;
} PcmBuf;

static void pcm_push(PcmBuf *b, double sample) {
    if (b->count == b->cap) {
        size_t ncap = b->cap ? b->cap * 2 : 16384;
        short *np = (short *)realloc(b->pcm, ncap * sizeof(short));
        if (!np) return;
        b->pcm = np;
        b->cap = ncap;
    }
    if (sample > 0.98) sample = 0.98;
    if (sample < -0.98) sample = -0.98;
    b->pcm[b->count++] = (short)(sample * 32767.0);
}

static void add_silence(PcmBuf *b, double dur) {
    size_t i, n = (size_t)(SAMPLE_RATE * dur);
    for (i = 0; i < n; i++) pcm_push(b, 0.0);
}

static void add_tone(PcmBuf *b, double freq, double dur, double amp, double att, double rel) {
    size_t i, n = (size_t)(SAMPLE_RATE * dur);
    for (i = 0; i < n; i++) {
        double t = (double)i / SAMPLE_RATE;
        double e = env_at(t, dur, att, rel);
        pcm_push(b, sin(2.0 * M_PI * freq * t) * amp * e);
    }
}

static void add_dual(PcmBuf *b, double f1, double f2, double dur, double amp) {
    size_t i, n = (size_t)(SAMPLE_RATE * dur);
    for (i = 0; i < n; i++) {
        double t = (double)i / SAMPLE_RATE;
        double e = env_at(t, dur, 0.008, 0.025);
        double v = 0.46 * sin(2.0 * M_PI * f1 * t)
                 + 0.46 * sin(2.0 * M_PI * f2 * t)
                 + 0.08 * sin(2.0 * M_PI * f1 * 3.0 * t);
        pcm_push(b, v * amp * e);
    }
}

static void render_cycle(PcmBuf *b, ToneStyle style, double vol) {
    int i;
    size_t j, n;
    switch (style) {
        case TONE_NORMAL:
            add_tone(b, 523.25, 0.14, 0.36 * vol, 0.01, 0.06);
            add_silence(b, 0.03);
            add_tone(b, 783.99, 0.24, 0.34 * vol, 0.01, 0.12);
            break;
        case TONE_WATCH:
            add_tone(b, 698.46, 0.14, 0.46 * vol, 0.01, 0.06);
            add_silence(b, 0.04);
            add_tone(b, 880.0, 0.14, 0.46 * vol, 0.01, 0.06);
            add_silence(b, 0.04);
            add_tone(b, 1046.5, 0.28, 0.46 * vol, 0.01, 0.06);
            break;
        case TONE_EAS:
            add_dual(b, 853.0, 960.0, 0.70, 0.82 * vol);
            add_silence(b, 0.10);
            add_dual(b, 853.0, 960.0, 0.70, 0.82 * vol);
            add_silence(b, 0.10);
            add_dual(b, 853.0, 960.0, 0.70, 0.82 * vol);
            break;
        case TONE_EMERGENCY:
            for (i = 0; i < 4; i++) {
                add_dual(b, 853.0, 960.0, 0.20, 0.90 * vol);
                add_silence(b, 0.04);
                add_dual(b, 1120.0, 1480.0, 0.20, 0.90 * vol);
                add_silence(b, 0.05);
            }
            break;
        case TONE_SIREN:
        default:
            for (i = 0; i < 3; i++) {
                n = (size_t)(SAMPLE_RATE * 0.32);
                for (j = 0; j < n; j++) {
                    double t = (double)j / SAMPLE_RATE;
                    double freq = 640.0 + 460.0 * sin(M_PI * (t / 0.32));
                    double e = env_at(t, 0.32, 0.008, 0.018);
                    double v = 0.70 * sin(2.0 * M_PI * freq * t)
                             + 0.22 * sin(2.0 * M_PI * freq * 1.5 * t)
                             + 0.08 * sin(2.0 * M_PI * freq * 2.0 * t);
                    pcm_push(b, v * 0.80 * vol * e);
                }
                n = (size_t)(SAMPLE_RATE * 0.22);
                for (j = 0; j < n; j++) {
                    double t = (double)j / SAMPLE_RATE;
                    double e = env_at(t, 0.22, 0.005, 0.015);
                    double v = 0.5 * sin(2.0 * M_PI * 960.0 * t) + 0.5 * sin(2.0 * M_PI * 853.0 * t);
                    pcm_push(b, v * 0.82 * vol * e);
                }
                add_silence(b, 0.08);
            }
            break;
    }
}

unsigned char *wav_generate_tone(ToneStyle style, float volume, int repeats, size_t *out_len) {
    PcmBuf b = { NULL, 0, 0 };
    int r;
    if (volume < 0.0f) volume = 0.0f;
    if (volume > 1.0f) volume = 1.0f;
    if (repeats < 1) repeats = 1;
    if (repeats > 6) repeats = 6;

    for (r = 0; r < repeats; r++) {
        render_cycle(&b, style, (double)volume);
        if (r + 1 < repeats) {
            add_silence(&b, style == TONE_EMERGENCY ? 0.22 : 0.35);
        }
    }

    size_t data_bytes = b.count * 2;
    size_t total = 44 + data_bytes;
    unsigned char *wav = (unsigned char *)malloc(total);
    if (!wav) {
        free(b.pcm);
        if (out_len) *out_len = 0;
        return NULL;
    }
    memcpy(wav + 0, "RIFF", 4);
    put_u32_le(wav + 4, (unsigned int)(36 + data_bytes));
    memcpy(wav + 8, "WAVE", 4);
    memcpy(wav + 12, "fmt ", 4);
    put_u32_le(wav + 16, 16);
    put_u16_le(wav + 20, 1); /* PCM */
    put_u16_le(wav + 22, 1); /* mono */
    put_u32_le(wav + 24, SAMPLE_RATE);
    put_u32_le(wav + 28, SAMPLE_RATE * 2);
    put_u16_le(wav + 32, 2);
    put_u16_le(wav + 34, 16);
    memcpy(wav + 36, "data", 4);
    put_u32_le(wav + 40, (unsigned int)data_bytes);
    if (b.count > 0) {
        memcpy(wav + 44, b.pcm, data_bytes);
    }
    free(b.pcm);
    if (out_len) *out_len = total;
    return wav;
}
