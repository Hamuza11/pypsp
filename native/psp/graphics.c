#include "graphics.h"

#include <math.h>
#include <malloc.h>
#include <stdlib.h>
#include <string.h>

#include <pspdebug.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspkernel.h>
#include <psputils.h>

#define BUFFER_WIDTH 512
#define FRAME_SIZE (BUFFER_WIDTH * PYPSP_SCREEN_HEIGHT * 4)
#define DISPLAY_LIST_WORDS 16384
#define MAX_TEXTURES 32

extern const uint8_t pypsp_font_start[]; /* generated from PSPSDK font.raw */

typedef struct {
    float u, v;
    uint32_t color;
    float x, y, z;
} TextVertex;

typedef struct {
    uint32_t color;
    float x, y, z;
} ColorVertex;

typedef struct {
    float u, v;
    uint32_t color;
    float x, y, z;
} TextureVertex;

typedef struct {
    uint8_t *pixels;
    int width;
    int height;
    int used;
} TextureSlot;

static uint32_t display_list[DISPLAY_LIST_WORDS] __attribute__((aligned(16)));
static TextureSlot textures[MAX_TEXTURES];
static int graphics_ready;

int pypsp_graphics_init(void) {
    if (graphics_ready) {
        return 0;
    }

    void *framebuffer_a = (void *)0;
    void *framebuffer_b = (void *)FRAME_SIZE;
    void *depth_buffer = (void *)(FRAME_SIZE * 2);
    int gu_result = sceGuInit();
    if (gu_result < 0) {
        pspDebugScreenPrintf("PyPSP: sceGuInit failed: %d\n", gu_result);
        return -2;
    }
    sceGuStart(GU_DIRECT, display_list);
    sceGuDrawBuffer(GU_PSM_8888, framebuffer_a, BUFFER_WIDTH);
    sceGuDispBuffer(PYPSP_SCREEN_WIDTH, PYPSP_SCREEN_HEIGHT, framebuffer_b, BUFFER_WIDTH);
    sceGuDepthBuffer(depth_buffer, BUFFER_WIDTH);
    sceGuOffset(2048 - (PYPSP_SCREEN_WIDTH / 2), 2048 - (PYPSP_SCREEN_HEIGHT / 2));
    sceGuViewport(2048, 2048, PYPSP_SCREEN_WIDTH, PYPSP_SCREEN_HEIGHT);
    sceGuDepthRange(0xc350, 0x2710);
    sceGuScissor(0, 0, PYPSP_SCREEN_WIDTH, PYPSP_SCREEN_HEIGHT);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuFrontFace(GU_CW);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
    sceGuEnable(GU_TEXTURE_2D);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);
    sceGuFinish();
    sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
    graphics_ready = 1;
    return 0;
}

void pypsp_graphics_shutdown(void) {
    if (!graphics_ready) {
        return;
    }
    for (int i = 0; i < MAX_TEXTURES; ++i) {
        if (textures[i].used) {
            free(textures[i].pixels);
            textures[i].pixels = NULL;
            textures[i].used = 0;
        }
    }
    sceGuDisplay(GU_FALSE);
    sceGuTerm();
    graphics_ready = 0;
}

void pypsp_graphics_begin_frame(void) {
    if (!graphics_ready) {
        return;
    }
    sceGuStart(GU_DIRECT, display_list);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
}

void pypsp_graphics_clear(uint32_t color) {
    if (!graphics_ready) {
        return;
    }
    sceGuClearColor(color);
    sceGuClear(GU_COLOR_BUFFER_BIT);
}

void pypsp_graphics_present(void) {
    if (!graphics_ready) {
        return;
    }
    sceGuFinish();
    sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
}

static void use_font_texture(void) {
    sceGuEnable(GU_TEXTURE_2D);
    sceGuTexMode(GU_PSM_8888, 0, 0, 0);
    sceGuTexImage(0, 256, 128, 256, pypsp_font_start);
    sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
    sceGuTexFilter(GU_NEAREST, GU_NEAREST);
    sceGuTexWrap(GU_CLAMP, GU_CLAMP);
    sceGuTexScale(1.0f / 256.0f, 1.0f / 128.0f);
    sceGuTexOffset(0.0f, 0.0f);
}

void pypsp_graphics_text(const char *text, int x, int y, uint32_t color, int scale) {
    if (!graphics_ready || text == NULL) {
        return;
    }
    size_t length = strlen(text);
    if (length == 0) {
        return;
    }
    if (scale < 1) {
        scale = 1;
    }
    if (scale > 8) {
        scale = 8;
    }
    TextVertex *vertices = (TextVertex *)sceGuGetMemory(length * 2 * sizeof(TextVertex));
    if (vertices == NULL) {
        return;
    }
    use_font_texture();
    int pen_x = x;
    for (size_t i = 0; i < length; ++i) {
        uint8_t c = (uint8_t)text[i];
        if (c < 32 || c >= 127) {
            c = '?';
        }
        int tx = (c & 0x0f) * 16;
        int ty = (c & 0xf0);
        TextVertex *a = &vertices[i * 2];
        TextVertex *b = &vertices[i * 2 + 1];
        a->u = (float)tx;
        a->v = (float)ty;
        a->color = color;
        a->x = (float)pen_x;
        a->y = (float)y;
        a->z = 0.0f;
        b->u = (float)(tx + 16);
        b->v = (float)(ty + 16);
        b->color = color;
        b->x = (float)(pen_x + 8 * scale);
        b->y = (float)(y + 16 * scale);
        b->z = 0.0f;
        pen_x += 8 * scale;
    }
    sceGuDrawArray(GU_SPRITES,
        GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D,
        (int)(length * 2), NULL, vertices);
}

void pypsp_graphics_rect(int x, int y, int width, int height, uint32_t color, int filled) {
    if (!graphics_ready || width == 0 || height == 0) {
        return;
    }
    sceGuDisable(GU_TEXTURE_2D);
    int count = filled ? 2 : 8;
    ColorVertex *vertices = (ColorVertex *)sceGuGetMemory(count * sizeof(ColorVertex));
    if (vertices == NULL) {
        return;
    }
    if (filled) {
        vertices[0].color = color;
        vertices[0].x = (float)x;
        vertices[0].y = (float)y;
        vertices[0].z = 0.0f;
        vertices[1].color = color;
        vertices[1].x = (float)(x + width);
        vertices[1].y = (float)(y + height);
        vertices[1].z = 0.0f;
    } else {
        float xs[8] = {(float)x, (float)(x + width), (float)(x + width), (float)(x + width),
            (float)(x + width), (float)x, (float)x, (float)x};
        float ys[8] = {(float)y, (float)y, (float)y, (float)(y + height),
            (float)(y + height), (float)(y + height), (float)(y + height), (float)y};
        for (int i = 0; i < 8; ++i) {
            vertices[i].color = color;
            vertices[i].x = xs[i];
            vertices[i].y = ys[i];
            vertices[i].z = 0.0f;
        }
    }
    sceGuDrawArray(filled ? GU_SPRITES : GU_LINES,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, count, NULL, vertices);
}

void pypsp_graphics_line(int x1, int y1, int x2, int y2, uint32_t color) {
    if (!graphics_ready) {
        return;
    }
    sceGuDisable(GU_TEXTURE_2D);
    ColorVertex *vertices = (ColorVertex *)sceGuGetMemory(2 * sizeof(ColorVertex));
    if (vertices == NULL) {
        return;
    }
    vertices[0].color = color;
    vertices[0].x = (float)x1;
    vertices[0].y = (float)y1;
    vertices[0].z = 0.0f;
    vertices[1].color = color;
    vertices[1].x = (float)x2;
    vertices[1].y = (float)y2;
    vertices[1].z = 0.0f;
    sceGuDrawArray(GU_LINES,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 2, NULL, vertices);
}

int pypsp_graphics_texture_load(const uint8_t *rgba, int width, int height) {
    if (!graphics_ready || rgba == NULL || width <= 0 || height <= 0) {
        return -1;
    }
    int handle = -1;
    for (int i = 0; i < MAX_TEXTURES; ++i) {
        if (!textures[i].used) {
            handle = i;
            break;
        }
    }
    if (handle < 0) {
        return -1;
    }
    size_t size = (size_t)width * (size_t)height * 4;
    uint8_t *pixels = (uint8_t *)memalign(16, size);
    if (pixels == NULL) {
        return -1;
    }
    memcpy(pixels, rgba, size);
    sceKernelDcacheWritebackRange(pixels, (unsigned int)size);
    textures[handle].pixels = pixels;
    textures[handle].width = width;
    textures[handle].height = height;
    textures[handle].used = 1;
    return handle;
}

int pypsp_graphics_texture_draw(int handle, float x, float y, float scale_x, float scale_y, float rotation, int alpha) {
    if (!graphics_ready || handle < 0 || handle >= MAX_TEXTURES || !textures[handle].used) {
        return -1;
    }
    if (alpha < 0) {
        alpha = 0;
    }
    if (alpha > 255) {
        alpha = 255;
    }
    TextureSlot *texture = &textures[handle];
    float width = texture->width * scale_x;
    float height = texture->height * scale_y;
    float center_x = x + width * 0.5f;
    float center_y = y + height * 0.5f;
    float cosine = cosf(rotation);
    float sine = sinf(rotation);
    float local_x[4] = {-width * 0.5f, width * 0.5f, width * 0.5f, -width * 0.5f};
    float local_y[4] = {-height * 0.5f, -height * 0.5f, height * 0.5f, height * 0.5f};
    float uv_x[4] = {0.0f, (float)texture->width, (float)texture->width, 0.0f};
    float uv_y[4] = {0.0f, 0.0f, (float)texture->height, (float)texture->height};

    TextureVertex *vertices = (TextureVertex *)sceGuGetMemory(4 * sizeof(TextureVertex));
    if (vertices == NULL) {
        return -1;
    }
    uint32_t color = ((uint32_t)alpha << 24) | 0x00ffffff;
    for (int i = 0; i < 4; ++i) {
        vertices[i].u = uv_x[i];
        vertices[i].v = uv_y[i];
        vertices[i].color = color;
        vertices[i].x = center_x + local_x[i] * cosine - local_y[i] * sine;
        vertices[i].y = center_y + local_x[i] * sine + local_y[i] * cosine;
        vertices[i].z = 0.0f;
    }
    sceGuEnable(GU_TEXTURE_2D);
    sceGuTexMode(GU_PSM_8888, 0, 0, 0);
    sceGuTexImage(0, texture->width, texture->height, texture->width, texture->pixels);
    sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
    sceGuTexFilter(GU_LINEAR, GU_LINEAR);
    sceGuTexWrap(GU_CLAMP, GU_CLAMP);
    sceGuTexScale(1.0f / texture->width, 1.0f / texture->height);
    sceGuTexOffset(0.0f, 0.0f);
    sceGuTexSync();
    sceGuDrawArray(GU_TRIANGLE_FAN,
        GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D,
        4, NULL, vertices);
    return 0;
}

void pypsp_graphics_texture_free(int handle) {
    if (handle < 0 || handle >= MAX_TEXTURES || !textures[handle].used) {
        return;
    }
    free(textures[handle].pixels);
    textures[handle].pixels = NULL;
    textures[handle].used = 0;
}
