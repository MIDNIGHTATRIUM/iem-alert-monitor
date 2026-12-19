#ifndef IEM_WIN_AUDIO_H
#define IEM_WIN_AUDIO_H

#include "core.h"

void win_audio_init(void);
void win_audio_shutdown(void);
void win_audio_play_tier(AlertPriority tier, int is_emergency, const AppConfig *cfg);
void win_audio_stop(void);
int win_audio_is_playing(void);

#endif
