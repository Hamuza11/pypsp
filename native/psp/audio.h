#ifndef PYPSP_AUDIO_H
#define PYPSP_AUDIO_H

#include <stdint.h>

int pypsp_audio_load(const uint8_t *pcm, uint32_t size, int sample_rate, int channels);
int pypsp_audio_play(int handle);
int pypsp_audio_stop(int handle);
int pypsp_audio_playing(int handle);
int pypsp_audio_set_volume(int handle, int volume);
int pypsp_audio_free(int handle);
void pypsp_audio_shutdown(void);

#endif
