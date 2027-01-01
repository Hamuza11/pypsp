#ifndef PYPSP_GRAPHICS_H
#define PYPSP_GRAPHICS_H

#include <stdint.h>

#define PYPSP_SCREEN_WIDTH 480
#define PYPSP_SCREEN_HEIGHT 272

int pypsp_graphics_init(void);
void pypsp_graphics_shutdown(void);
void pypsp_graphics_begin_frame(void);
void pypsp_graphics_clear(uint32_t color);
void pypsp_graphics_present(void);
void pypsp_graphics_text(const char *text, int x, int y, uint32_t color, int scale);
void pypsp_graphics_rect(int x, int y, int width, int height, uint32_t color, int filled);
void pypsp_graphics_line(int x1, int y1, int x2, int y2, uint32_t color);
int pypsp_graphics_texture_load(const uint8_t *rgba, int width, int height);
int pypsp_graphics_texture_draw(int handle, float x, float y, float scale_x, float scale_y, float rotation, int alpha);
void pypsp_graphics_texture_free(int handle);

#endif
