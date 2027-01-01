#ifndef PYPSP_STORAGE_H
#define PYPSP_STORAGE_H

#include <stdint.h>

int pypsp_storage_exists(const char *path);
int pypsp_storage_read(const char *path, uint8_t **data, uint32_t *size);
int pypsp_storage_write(const char *path, const uint8_t *data, uint32_t size);
int pypsp_storage_append(const char *path, const uint8_t *data, uint32_t size);
int pypsp_storage_remove(const char *path);
int pypsp_storage_mkdir(const char *path);

#endif
