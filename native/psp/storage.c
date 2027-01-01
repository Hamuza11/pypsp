#include "storage.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <pspiofilemgr.h>
#include <pspiofilemgr_fcntl.h>

#define SAVE_ROOT "ms0:/PSP/GAME/PyPSP/"
#define PATH_CAPACITY 512

static int resolve_path(const char *path, char *output, size_t capacity) {
    if (path == NULL || path[0] == '\0' || path[0] == '/' || path[0] == '\\') {
        return -1;
    }
    if (strstr(path, "..") != NULL || strchr(path, '\\') != NULL) {
        return -1;
    }
    int length = snprintf(output, capacity, "%s%s", SAVE_ROOT, path);
    if (length < 0 || (size_t)length >= capacity) {
        return -1;
    }
    return 0;
}

static void make_parent_directories(const char *path) {
    sceIoMkdir("ms0:/PSP/GAME/PyPSP", 0777);
    char partial[PATH_CAPACITY];
    size_t length = strlen(path);
    if (length >= sizeof(partial)) {
        return;
    }
    memcpy(partial, path, length + 1);
    for (size_t i = strlen(SAVE_ROOT); i < length; ++i) {
        if (partial[i] == '/') {
            partial[i] = '\0';
            sceIoMkdir(partial, 0777);
            partial[i] = '/';
        }
    }
}

int pypsp_storage_exists(const char *path) {
    char resolved[PATH_CAPACITY];
    if (resolve_path(path, resolved, sizeof(resolved)) != 0) {
        return 0;
    }
    SceIoStat stat;
    return sceIoGetstat(resolved, &stat) >= 0;
}

int pypsp_storage_read(const char *path, uint8_t **data, uint32_t *size) {
    *data = NULL;
    *size = 0;
    char resolved[PATH_CAPACITY];
    if (resolve_path(path, resolved, sizeof(resolved)) != 0) {
        return -1;
    }
    int fd = sceIoOpen(resolved, PSP_O_RDONLY, 0);
    if (fd < 0) {
        return -1;
    }
    int length = sceIoLseek32(fd, 0, SEEK_END);
    if (length < 0 || length > 4 * 1024 * 1024) {
        sceIoClose(fd);
        return -1;
    }
    sceIoLseek32(fd, 0, SEEK_SET);
    uint8_t *buffer = (uint8_t *)malloc(length ? (size_t)length : 1);
    if (buffer == NULL) {
        sceIoClose(fd);
        return -1;
    }
    int total = 0;
    while (total < length) {
        int result = sceIoRead(fd, buffer + total, (SceSize)(length - total));
        if (result <= 0) {
            free(buffer);
            sceIoClose(fd);
            return -1;
        }
        total += result;
    }
    sceIoClose(fd);
    *data = buffer;
    *size = (uint32_t)length;
    return 0;
}

static int write_data(const char *path, const uint8_t *data, uint32_t size, int append) {
    if (data == NULL && size != 0) {
        return -1;
    }
    char resolved[PATH_CAPACITY];
    if (resolve_path(path, resolved, sizeof(resolved)) != 0) {
        return -1;
    }
    make_parent_directories(resolved);
    int flags = PSP_O_WRONLY | PSP_O_CREAT | (append ? PSP_O_APPEND : PSP_O_TRUNC);
    int fd = sceIoOpen(resolved, flags, 0777);
    if (fd < 0) {
        return -1;
    }
    uint32_t total = 0;
    while (total < size) {
        int result = sceIoWrite(fd, data + total, (SceSize)(size - total));
        if (result <= 0) {
            sceIoClose(fd);
            return -1;
        }
        total += (uint32_t)result;
    }
    return sceIoClose(fd) < 0 ? -1 : 0;
}

int pypsp_storage_write(const char *path, const uint8_t *data, uint32_t size) {
    return write_data(path, data, size, 0);
}

int pypsp_storage_append(const char *path, const uint8_t *data, uint32_t size) {
    return write_data(path, data, size, 1);
}

int pypsp_storage_remove(const char *path) {
    char resolved[PATH_CAPACITY];
    if (resolve_path(path, resolved, sizeof(resolved)) != 0) {
        return -1;
    }
    return sceIoRemove(resolved);
}

int pypsp_storage_mkdir(const char *path) {
    char resolved[PATH_CAPACITY];
    if (resolve_path(path, resolved, sizeof(resolved)) != 0) {
        return -1;
    }
    make_parent_directories(resolved);
    return sceIoMkdir(resolved, 0777);
}
