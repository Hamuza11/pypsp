#include "audio.h"

#include <malloc.h>
#include <stdlib.h>
#include <string.h>

#include <pspaudio.h>
#include <pspkernel.h>

#define MAX_AUDIO_STREAMS 4
#define AUDIO_BUFFER_FRAMES 1024

typedef struct {
    uint8_t *pcm;
    uint32_t size;
    uint32_t frames;
    int sample_rate;
    int channels;
    int volume;
    int used;
    volatile int playing;
    volatile int stop_requested;
    volatile int channel;
    int thread;
} AudioStream;

static AudioStream streams[MAX_AUDIO_STREAMS];

static int audio_thread(SceSize args, void *argp) {
    (void)args;
    /* sceKernelStartThread copies arglen bytes from argp for the new
     * thread.  Pass a handle rather than a raw pointer with arglen == 0. */
    if (argp == NULL || args != sizeof(int)) {
        return -1;
    }
    int handle = *(int *)argp;
    if (handle < 0 || handle >= MAX_AUDIO_STREAMS || !streams[handle].used) {
        return -1;
    }
    AudioStream *stream = &streams[handle];
    int format = stream->channels == 1 ? PSP_AUDIO_FORMAT_MONO : PSP_AUDIO_FORMAT_STEREO;
    int channel = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, AUDIO_BUFFER_FRAMES, format);
    if (channel < 0) {
        stream->playing = 0;
        return 0;
    }
    stream->channel = channel;
    size_t frame_size = (size_t)stream->channels * 2;
    size_t buffer_size = (size_t)AUDIO_BUFFER_FRAMES * frame_size;
    uint8_t *buffer = (uint8_t *)memalign(64, buffer_size);
    if (buffer == NULL) {
        sceAudioChRelease(channel);
        stream->channel = -1;
        stream->playing = 0;
        return 0;
    }

    uint32_t offset = 0;
    while (!stream->stop_requested && offset < stream->frames) {
        uint32_t count = stream->frames - offset;
        if (count > AUDIO_BUFFER_FRAMES) {
            count = AUDIO_BUFFER_FRAMES;
        }
        memset(buffer, 0, buffer_size);
        memcpy(buffer, stream->pcm + (size_t)offset * frame_size, (size_t)count * frame_size);
        if (sceAudioOutputBlocking(channel, stream->volume, buffer) < 0) {
            break;
        }
        offset += count;
    }
    free(buffer);
    sceAudioChRelease(channel);
    stream->channel = -1;
    stream->playing = 0;
    return 0;
}

int pypsp_audio_load(const uint8_t *pcm, uint32_t size, int sample_rate, int channels) {
    /* The host converter normalizes every audio asset to 44.1 kHz.  Reject
     * other rates rather than silently playing them at the wrong pitch. */
    if (pcm == NULL || size == 0 || (channels != 1 && channels != 2) || sample_rate != 44100) {
        return -1;
    }
    uint32_t frame_size = (uint32_t)channels * 2;
    if (size % frame_size != 0) {
        return -1;
    }
    int handle = -1;
    for (int i = 0; i < MAX_AUDIO_STREAMS; ++i) {
        if (!streams[i].used) {
            handle = i;
            break;
        }
    }
    if (handle < 0) {
        return -1;
    }
    AudioStream *stream = &streams[handle];
    uint8_t *copy = (uint8_t *)memalign(64, size);
    if (copy == NULL) {
        return -1;
    }
    memcpy(copy, pcm, size);
    stream->pcm = copy;
    stream->size = size;
    stream->frames = size / frame_size;
    stream->sample_rate = sample_rate;
    stream->channels = channels;
    stream->volume = PSP_AUDIO_VOLUME_MAX;
    stream->used = 1;
    stream->playing = 0;
    stream->stop_requested = 0;
    stream->channel = -1;
    stream->thread = -1;
    return handle;
}

int pypsp_audio_play(int handle) {
    if (handle < 0 || handle >= MAX_AUDIO_STREAMS || !streams[handle].used) {
        return -1;
    }
    AudioStream *stream = &streams[handle];
    if (stream->thread >= 0) {
        pypsp_audio_stop(handle);
    }
    stream->stop_requested = 0;
    stream->playing = 1;
    stream->thread = sceKernelCreateThread("pypsp_audio", audio_thread, 0x18, 4096, 0, NULL);
    if (stream->thread < 0) {
        stream->thread = -1;
        stream->playing = 0;
        return -1;
    }
    if (sceKernelStartThread(stream->thread, sizeof(handle), &handle) < 0) {
        sceKernelDeleteThread(stream->thread);
        stream->thread = -1;
        stream->playing = 0;
        return -1;
    }
    return 0;
}

int pypsp_audio_stop(int handle) {
    if (handle < 0 || handle >= MAX_AUDIO_STREAMS || !streams[handle].used) {
        return -1;
    }
    AudioStream *stream = &streams[handle];
    stream->stop_requested = 1;
    if (stream->thread >= 0) {
        sceKernelWaitThreadEnd(stream->thread, NULL);
        sceKernelDeleteThread(stream->thread);
        stream->thread = -1;
    }
    stream->playing = 0;
    stream->channel = -1;
    return 0;
}

int pypsp_audio_playing(int handle) {
    if (handle < 0 || handle >= MAX_AUDIO_STREAMS || !streams[handle].used) {
        return 0;
    }
    return streams[handle].playing;
}

int pypsp_audio_set_volume(int handle, int volume) {
    if (handle < 0 || handle >= MAX_AUDIO_STREAMS || !streams[handle].used) {
        return -1;
    }
    if (volume < 0) {
        volume = 0;
    }
    if (volume > PSP_AUDIO_VOLUME_MAX) {
        volume = PSP_AUDIO_VOLUME_MAX;
    }
    AudioStream *stream = &streams[handle];
    stream->volume = volume;
    if (stream->channel >= 0) {
        sceAudioChangeChannelVolume(stream->channel, volume, volume);
    }
    return 0;
}

int pypsp_audio_free(int handle) {
    if (handle < 0 || handle >= MAX_AUDIO_STREAMS || !streams[handle].used) {
        return -1;
    }
    pypsp_audio_stop(handle);
    AudioStream *stream = &streams[handle];
    free(stream->pcm);
    stream->pcm = NULL;
    stream->size = 0;
    stream->frames = 0;
    stream->used = 0;
    return 0;
}

void pypsp_audio_shutdown(void) {
    for (int i = 0; i < MAX_AUDIO_STREAMS; ++i) {
        if (streams[i].used) {
            pypsp_audio_free(i);
        }
    }
}
