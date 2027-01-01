#ifndef PYPSP_ASSETS_H
#define PYPSP_ASSETS_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    const char *path;
    const uint8_t *data;
    uint32_t size;
    int32_t width;
    int32_t height;
    /* kind 0 = raw bytes, 1 = RGBA8 image, 2 = PCM audio.
     * For audio, width is the sample rate and height is the channel count. */
    uint8_t kind;
} PyPspAsset;

extern const PyPspAsset pypsp_assets[];
extern const uint32_t pypsp_asset_count;

const PyPspAsset *pypsp_asset_find(const char *path);

#endif
