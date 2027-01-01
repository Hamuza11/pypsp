#include "assets.h"
#include <string.h>

const PyPspAsset *pypsp_asset_find(const char *path) {
    if (path == NULL) {
        return NULL;
    }
    for (uint32_t i = 0; i < pypsp_asset_count; ++i) {
        if (strcmp(path, pypsp_assets[i].path) == 0) {
            return &pypsp_assets[i];
        }
    }
    return NULL;
}
