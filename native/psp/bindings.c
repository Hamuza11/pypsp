#include "bindings.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <pspkernel.h>
#include <pspsysmem.h>

#include "py/mphal.h"
#include "py/obj.h"
#include "py/runtime.h"

#include "assets.h"
#include "audio.h"
#include "graphics.h"
#include "input.h"
#include "storage.h"

static int application_running = 1;
static int native_ready;

void pypsp_native_request_exit(void) {
    application_running = 0;
}

int pypsp_native_running(void) {
    return application_running;
}

void pypsp_native_init(void) {
    if (native_ready) {
        return;
    }
    application_running = 1;
    pypsp_input_init();
    pypsp_input_update();
    native_ready = 1;
}

void pypsp_native_shutdown(void) {
    if (!native_ready) {
        return;
    }
    pypsp_audio_shutdown();
    pypsp_graphics_shutdown();
    native_ready = 0;
}

static mp_obj_t pypsp_init_func(void) {
    if (pypsp_graphics_init() != 0) {
        mp_raise_msg(&mp_type_RuntimeError, MP_ERROR_TEXT("could not initialize PSP graphics"));
    }
    return mp_const_none;
}
MP_DEFINE_CONST_FUN_OBJ_0(pypsp_init_obj, pypsp_init_func);

static mp_obj_t pypsp_shutdown_func(void) {
    pypsp_native_shutdown();
    return mp_const_none;
}
MP_DEFINE_CONST_FUN_OBJ_0(pypsp_shutdown_obj, pypsp_shutdown_func);

static mp_obj_t pypsp_running_func(void) {
    return mp_obj_new_bool(pypsp_native_running());
}
MP_DEFINE_CONST_FUN_OBJ_0(pypsp_running_obj, pypsp_running_func);

static mp_obj_t pypsp_request_exit_func(void) {
    pypsp_native_request_exit();
    return mp_const_none;
}
MP_DEFINE_CONST_FUN_OBJ_0(pypsp_request_exit_obj, pypsp_request_exit_func);

static mp_obj_t pypsp_screen_clear_func(mp_obj_t color) {
    pypsp_graphics_begin_frame();
    pypsp_graphics_clear((uint32_t)mp_obj_get_int_truncated(color));
    return mp_const_none;
}
MP_DEFINE_CONST_FUN_OBJ_1(pypsp_screen_clear_obj, pypsp_screen_clear_func);

static mp_obj_t pypsp_screen_present_func(void) {
    pypsp_graphics_present();
    pypsp_input_update();
    return mp_const_none;
}
MP_DEFINE_CONST_FUN_OBJ_0(pypsp_screen_present_obj, pypsp_screen_present_func);

static mp_obj_t pypsp_screen_size_func(void) {
    mp_obj_t values[2] = {
        mp_obj_new_int(PYPSP_SCREEN_WIDTH),
        mp_obj_new_int(PYPSP_SCREEN_HEIGHT),
    };
    return mp_obj_new_tuple(2, values);
}
MP_DEFINE_CONST_FUN_OBJ_0(pypsp_screen_size_obj, pypsp_screen_size_func);

static mp_obj_t pypsp_draw_text_func(size_t n_args, const mp_obj_t *args) {
    const char *text = mp_obj_str_get_str(args[0]);
    int x = mp_obj_get_int_truncated(args[1]);
    int y = mp_obj_get_int_truncated(args[2]);
    uint32_t color = (uint32_t)mp_obj_get_int_truncated(args[3]);
    int scale = n_args > 4 ? mp_obj_get_int_truncated(args[4]) : 1;
    pypsp_graphics_text(text, x, y, color, scale);
    return mp_const_none;
}
MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(pypsp_draw_text_obj, 4, 5, pypsp_draw_text_func);

static mp_obj_t pypsp_draw_rect_func(size_t n_args, const mp_obj_t *args) {
    (void)n_args;
    pypsp_graphics_rect(mp_obj_get_int_truncated(args[0]), mp_obj_get_int_truncated(args[1]), mp_obj_get_int_truncated(args[2]), mp_obj_get_int_truncated(args[3]),
        (uint32_t)mp_obj_get_int_truncated(args[4]), 0);
    return mp_const_none;
}
MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(pypsp_draw_rect_obj, 5, 5, pypsp_draw_rect_func);

static mp_obj_t pypsp_draw_fill_rect_func(size_t n_args, const mp_obj_t *args) {
    (void)n_args;
    pypsp_graphics_rect(mp_obj_get_int_truncated(args[0]), mp_obj_get_int_truncated(args[1]), mp_obj_get_int_truncated(args[2]), mp_obj_get_int_truncated(args[3]),
        (uint32_t)mp_obj_get_int_truncated(args[4]), 1);
    return mp_const_none;
}
MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(pypsp_draw_fill_rect_obj, 5, 5, pypsp_draw_fill_rect_func);

static mp_obj_t pypsp_draw_line_func(size_t n_args, const mp_obj_t *args) {
    (void)n_args;
    pypsp_graphics_line(mp_obj_get_int_truncated(args[0]), mp_obj_get_int_truncated(args[1]), mp_obj_get_int_truncated(args[2]), mp_obj_get_int_truncated(args[3]),
        (uint32_t)mp_obj_get_int_truncated(args[4]));
    return mp_const_none;
}
MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(pypsp_draw_line_obj, 5, 5, pypsp_draw_line_func);

static mp_obj_t pypsp_texture_load_func(mp_obj_t path) {
    const char *name = mp_obj_str_get_str(path);
    const PyPspAsset *asset = pypsp_asset_find(name);
    if (asset == NULL || asset->kind != 1) {
        mp_raise_msg(&mp_type_OSError, MP_ERROR_TEXT("image asset not found or not converted"));
    }
    int handle = pypsp_graphics_texture_load(asset->data, asset->width, asset->height);
    if (handle < 0) {
        mp_raise_msg(&mp_type_MemoryError, MP_ERROR_TEXT("could not allocate PSP texture"));
    }
    return mp_obj_new_int(handle);
}
MP_DEFINE_CONST_FUN_OBJ_1(pypsp_texture_load_obj, pypsp_texture_load_func);

static mp_obj_t pypsp_texture_draw_func(size_t n_args, const mp_obj_t *args) {
    (void)n_args;
    int handle = mp_obj_get_int_truncated(args[0]);
    float x = mp_obj_get_float(args[1]);
    float y = mp_obj_get_float(args[2]);
    float scale_x = mp_obj_get_float(args[3]);
    float scale_y = mp_obj_get_float(args[4]);
    float rotation = mp_obj_get_float(args[5]);
    int alpha = mp_obj_get_int_truncated(args[6]);
    if (pypsp_graphics_texture_draw(handle, x, y, scale_x, scale_y, rotation, alpha) != 0) {
        mp_raise_msg(&mp_type_ValueError, MP_ERROR_TEXT("invalid texture handle"));
    }
    return mp_const_none;
}
MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(pypsp_texture_draw_obj, 7, 7, pypsp_texture_draw_func);

static mp_obj_t pypsp_texture_free_func(mp_obj_t handle) {
    pypsp_graphics_texture_free(mp_obj_get_int_truncated(handle));
    return mp_const_none;
}
MP_DEFINE_CONST_FUN_OBJ_1(pypsp_texture_free_obj, pypsp_texture_free_func);

static mp_obj_t pypsp_asset_read_func(mp_obj_t path) {
    const PyPspAsset *asset = pypsp_asset_find(mp_obj_str_get_str(path));
    if (asset == NULL) {
        mp_raise_msg(&mp_type_OSError, MP_ERROR_TEXT("asset not found"));
    }
    return mp_obj_new_bytes(asset->data, asset->size);
}
MP_DEFINE_CONST_FUN_OBJ_1(pypsp_asset_read_obj, pypsp_asset_read_func);

static mp_obj_t pypsp_asset_info_func(mp_obj_t path) {
    const PyPspAsset *asset = pypsp_asset_find(mp_obj_str_get_str(path));
    if (asset == NULL) {
        return mp_const_none;
    }
    mp_obj_t values[3] = {
        mp_obj_new_int(asset->width),
        mp_obj_new_int(asset->height),
        mp_obj_new_int(asset->kind),
    };
    return mp_obj_new_tuple(3, values);
}
MP_DEFINE_CONST_FUN_OBJ_1(pypsp_asset_info_obj, pypsp_asset_info_func);

static mp_obj_t pypsp_pad_update_func(void) {
    pypsp_input_update();
    return mp_const_none;
}
MP_DEFINE_CONST_FUN_OBJ_0(pypsp_pad_update_obj, pypsp_pad_update_func);

static mp_obj_t pypsp_pad_pressed_func(mp_obj_t button) {
    return mp_obj_new_bool((pypsp_input_pressed() & (uint32_t)mp_obj_get_int_truncated(button)) != 0);
}
MP_DEFINE_CONST_FUN_OBJ_1(pypsp_pad_pressed_obj, pypsp_pad_pressed_func);

static mp_obj_t pypsp_pad_released_func(mp_obj_t button) {
    return mp_obj_new_bool((pypsp_input_released() & (uint32_t)mp_obj_get_int_truncated(button)) != 0);
}
MP_DEFINE_CONST_FUN_OBJ_1(pypsp_pad_released_obj, pypsp_pad_released_func);

static mp_obj_t pypsp_pad_held_func(mp_obj_t button) {
    return mp_obj_new_bool((pypsp_input_held() & (uint32_t)mp_obj_get_int_truncated(button)) != 0);
}
MP_DEFINE_CONST_FUN_OBJ_1(pypsp_pad_held_obj, pypsp_pad_held_func);

static mp_obj_t pypsp_pad_analog_func(void) {
    float x, y;
    pypsp_input_analog(&x, &y);
    mp_obj_t values[2] = {mp_obj_new_float(x), mp_obj_new_float(y)};
    return mp_obj_new_tuple(2, values);
}
MP_DEFINE_CONST_FUN_OBJ_0(pypsp_pad_analog_obj, pypsp_pad_analog_func);

static mp_obj_t pypsp_ticks_ms_func(void) {
    return mp_obj_new_int_from_uint(mp_hal_ticks_ms());
}
MP_DEFINE_CONST_FUN_OBJ_0(pypsp_ticks_ms_obj, pypsp_ticks_ms_func);

static mp_obj_t pypsp_sleep_ms_func(mp_obj_t milliseconds) {
    mp_hal_delay_ms((mp_uint_t)mp_obj_get_int_truncated(milliseconds));
    return mp_const_none;
}
MP_DEFINE_CONST_FUN_OBJ_1(pypsp_sleep_ms_obj, pypsp_sleep_ms_func);

static mp_obj_t pypsp_memory_available_func(void) {
    return mp_obj_new_int_from_uint(sceKernelTotalFreeMemSize());
}
MP_DEFINE_CONST_FUN_OBJ_0(pypsp_memory_available_obj, pypsp_memory_available_func);

static mp_obj_t pypsp_begin_frame_func(void) {
    pypsp_graphics_begin_frame();
    return mp_const_none;
}
MP_DEFINE_CONST_FUN_OBJ_0(pypsp_begin_frame_obj, pypsp_begin_frame_func);

static mp_obj_t pypsp_file_read_func(mp_obj_t path) {
    const char *name = mp_obj_str_get_str(path);
    const PyPspAsset *asset = pypsp_asset_find(name);
    if (asset != NULL) {
        return mp_obj_new_bytes(asset->data, asset->size);
    }
    uint8_t *data = NULL;
    uint32_t size = 0;
    if (pypsp_storage_read(name, &data, &size) != 0) {
        mp_raise_msg(&mp_type_OSError, MP_ERROR_TEXT("could not read file"));
    }
    mp_obj_t result = mp_obj_new_bytes(data, size);
    free(data);
    return result;
}
MP_DEFINE_CONST_FUN_OBJ_1(pypsp_file_read_obj, pypsp_file_read_func);

static mp_obj_t pypsp_file_write_func(mp_obj_t path, mp_obj_t data) {
    const char *name = mp_obj_str_get_str(path);
    if (pypsp_asset_find(name) != NULL) {
        mp_raise_msg(&mp_type_OSError, MP_ERROR_TEXT("embedded assets are read-only"));
    }
    size_t size = 0;
    const char *bytes = mp_obj_str_get_data(data, &size);
    if (pypsp_storage_write(name, (const uint8_t *)bytes, (uint32_t)size) != 0) {
        mp_raise_msg(&mp_type_OSError, MP_ERROR_TEXT("could not write file"));
    }
    return mp_const_none;
}
MP_DEFINE_CONST_FUN_OBJ_2(pypsp_file_write_obj, pypsp_file_write_func);

static mp_obj_t pypsp_file_append_func(mp_obj_t path, mp_obj_t data) {
    const char *name = mp_obj_str_get_str(path);
    if (pypsp_asset_find(name) != NULL) {
        mp_raise_msg(&mp_type_OSError, MP_ERROR_TEXT("embedded assets are read-only"));
    }
    size_t size = 0;
    const char *bytes = mp_obj_str_get_data(data, &size);
    if (pypsp_storage_append(name, (const uint8_t *)bytes, (uint32_t)size) != 0) {
        mp_raise_msg(&mp_type_OSError, MP_ERROR_TEXT("could not append file"));
    }
    return mp_const_none;
}
MP_DEFINE_CONST_FUN_OBJ_2(pypsp_file_append_obj, pypsp_file_append_func);

static mp_obj_t pypsp_file_exists_func(mp_obj_t path) {
    const char *name = mp_obj_str_get_str(path);
    return mp_obj_new_bool(pypsp_asset_find(name) != NULL || pypsp_storage_exists(name));
}
MP_DEFINE_CONST_FUN_OBJ_1(pypsp_file_exists_obj, pypsp_file_exists_func);

static mp_obj_t pypsp_file_remove_func(mp_obj_t path) {
    const char *name = mp_obj_str_get_str(path);
    if (pypsp_asset_find(name) != NULL) {
        mp_raise_msg(&mp_type_OSError, MP_ERROR_TEXT("embedded assets are read-only"));
    }
    return mp_obj_new_bool(pypsp_storage_remove(name) == 0);
}
MP_DEFINE_CONST_FUN_OBJ_1(pypsp_file_remove_obj, pypsp_file_remove_func);

static mp_obj_t pypsp_file_mkdir_func(mp_obj_t path) {
    return mp_obj_new_bool(pypsp_storage_mkdir(mp_obj_str_get_str(path)) == 0);
}
MP_DEFINE_CONST_FUN_OBJ_1(pypsp_file_mkdir_obj, pypsp_file_mkdir_func);

static mp_obj_t pypsp_audio_load_func(mp_obj_t path) {
    const PyPspAsset *asset = pypsp_asset_find(mp_obj_str_get_str(path));
    if (asset == NULL || asset->kind != 2) {
        mp_raise_msg(&mp_type_OSError, MP_ERROR_TEXT("PCM audio asset not found"));
    }
    int handle = pypsp_audio_load(asset->data, asset->size, asset->width, asset->height);
    if (handle < 0) {
        mp_raise_msg(&mp_type_ValueError, MP_ERROR_TEXT("unsupported PCM audio format"));
    }
    return mp_obj_new_int(handle);
}
MP_DEFINE_CONST_FUN_OBJ_1(pypsp_audio_load_obj, pypsp_audio_load_func);

static mp_obj_t pypsp_audio_play_func(mp_obj_t handle) {
    if (pypsp_audio_play(mp_obj_get_int_truncated(handle)) != 0) {
        mp_raise_msg(&mp_type_RuntimeError, MP_ERROR_TEXT("could not start audio playback"));
    }
    return mp_const_none;
}
MP_DEFINE_CONST_FUN_OBJ_1(pypsp_audio_play_obj, pypsp_audio_play_func);

static mp_obj_t pypsp_audio_stop_func(mp_obj_t handle) {
    pypsp_audio_stop(mp_obj_get_int_truncated(handle));
    return mp_const_none;
}
MP_DEFINE_CONST_FUN_OBJ_1(pypsp_audio_stop_obj, pypsp_audio_stop_func);

static mp_obj_t pypsp_audio_playing_func(mp_obj_t handle) {
    return mp_obj_new_bool(pypsp_audio_playing(mp_obj_get_int_truncated(handle)));
}
MP_DEFINE_CONST_FUN_OBJ_1(pypsp_audio_playing_obj, pypsp_audio_playing_func);

static mp_obj_t pypsp_audio_set_volume_func(mp_obj_t handle, mp_obj_t volume) {
    pypsp_audio_set_volume(mp_obj_get_int_truncated(handle), mp_obj_get_int_truncated(volume));
    return mp_const_none;
}
MP_DEFINE_CONST_FUN_OBJ_2(pypsp_audio_set_volume_obj, pypsp_audio_set_volume_func);

static mp_obj_t pypsp_audio_free_func(mp_obj_t handle) {
    if (pypsp_audio_free(mp_obj_get_int_truncated(handle)) != 0) {
        mp_raise_msg(&mp_type_ValueError, MP_ERROR_TEXT("invalid audio handle"));
    }
    return mp_const_none;
}
MP_DEFINE_CONST_FUN_OBJ_1(pypsp_audio_free_obj, pypsp_audio_free_func);

static const mp_rom_map_elem_t pypsp_globals_table[] = {
    {MP_ROM_QSTR(MP_QSTR_init), MP_ROM_PTR(&pypsp_init_obj)},
    {MP_ROM_QSTR(MP_QSTR_shutdown), MP_ROM_PTR(&pypsp_shutdown_obj)},
    {MP_ROM_QSTR(MP_QSTR_running), MP_ROM_PTR(&pypsp_running_obj)},
    {MP_ROM_QSTR(MP_QSTR_request_exit), MP_ROM_PTR(&pypsp_request_exit_obj)},
    {MP_ROM_QSTR(MP_QSTR_screen_clear), MP_ROM_PTR(&pypsp_screen_clear_obj)},
    {MP_ROM_QSTR(MP_QSTR_screen_present), MP_ROM_PTR(&pypsp_screen_present_obj)},
    {MP_ROM_QSTR(MP_QSTR_screen_size), MP_ROM_PTR(&pypsp_screen_size_obj)},
    {MP_ROM_QSTR(MP_QSTR_draw_text), MP_ROM_PTR(&pypsp_draw_text_obj)},
    {MP_ROM_QSTR(MP_QSTR_draw_rect), MP_ROM_PTR(&pypsp_draw_rect_obj)},
    {MP_ROM_QSTR(MP_QSTR_draw_fill_rect), MP_ROM_PTR(&pypsp_draw_fill_rect_obj)},
    {MP_ROM_QSTR(MP_QSTR_draw_line), MP_ROM_PTR(&pypsp_draw_line_obj)},
    {MP_ROM_QSTR(MP_QSTR_texture_load), MP_ROM_PTR(&pypsp_texture_load_obj)},
    {MP_ROM_QSTR(MP_QSTR_texture_draw), MP_ROM_PTR(&pypsp_texture_draw_obj)},
    {MP_ROM_QSTR(MP_QSTR_texture_free), MP_ROM_PTR(&pypsp_texture_free_obj)},
    {MP_ROM_QSTR(MP_QSTR_asset_read), MP_ROM_PTR(&pypsp_asset_read_obj)},
    {MP_ROM_QSTR(MP_QSTR_asset_info), MP_ROM_PTR(&pypsp_asset_info_obj)},
    {MP_ROM_QSTR(MP_QSTR_pad_update), MP_ROM_PTR(&pypsp_pad_update_obj)},
    {MP_ROM_QSTR(MP_QSTR_pad_pressed), MP_ROM_PTR(&pypsp_pad_pressed_obj)},
    {MP_ROM_QSTR(MP_QSTR_pad_released), MP_ROM_PTR(&pypsp_pad_released_obj)},
    {MP_ROM_QSTR(MP_QSTR_pad_held), MP_ROM_PTR(&pypsp_pad_held_obj)},
    {MP_ROM_QSTR(MP_QSTR_pad_analog), MP_ROM_PTR(&pypsp_pad_analog_obj)},
    {MP_ROM_QSTR(MP_QSTR_ticks_ms), MP_ROM_PTR(&pypsp_ticks_ms_obj)},
    {MP_ROM_QSTR(MP_QSTR_sleep_ms), MP_ROM_PTR(&pypsp_sleep_ms_obj)},
    {MP_ROM_QSTR(MP_QSTR_memory_available), MP_ROM_PTR(&pypsp_memory_available_obj)},
    {MP_ROM_QSTR(MP_QSTR_begin_frame), MP_ROM_PTR(&pypsp_begin_frame_obj)},
    {MP_ROM_QSTR(MP_QSTR_file_read), MP_ROM_PTR(&pypsp_file_read_obj)},
    {MP_ROM_QSTR(MP_QSTR_file_write), MP_ROM_PTR(&pypsp_file_write_obj)},
    {MP_ROM_QSTR(MP_QSTR_file_append), MP_ROM_PTR(&pypsp_file_append_obj)},
    {MP_ROM_QSTR(MP_QSTR_file_exists), MP_ROM_PTR(&pypsp_file_exists_obj)},
    {MP_ROM_QSTR(MP_QSTR_file_remove), MP_ROM_PTR(&pypsp_file_remove_obj)},
    {MP_ROM_QSTR(MP_QSTR_file_mkdir), MP_ROM_PTR(&pypsp_file_mkdir_obj)},
    {MP_ROM_QSTR(MP_QSTR_audio_load), MP_ROM_PTR(&pypsp_audio_load_obj)},
    {MP_ROM_QSTR(MP_QSTR_audio_play), MP_ROM_PTR(&pypsp_audio_play_obj)},
    {MP_ROM_QSTR(MP_QSTR_audio_stop), MP_ROM_PTR(&pypsp_audio_stop_obj)},
    {MP_ROM_QSTR(MP_QSTR_audio_playing), MP_ROM_PTR(&pypsp_audio_playing_obj)},
    {MP_ROM_QSTR(MP_QSTR_audio_set_volume), MP_ROM_PTR(&pypsp_audio_set_volume_obj)},
    {MP_ROM_QSTR(MP_QSTR_audio_free), MP_ROM_PTR(&pypsp_audio_free_obj)},
};
static MP_DEFINE_CONST_DICT(pypsp_globals, pypsp_globals_table);
const mp_obj_module_t pypsp_module = {
    .base = {&mp_type_module},
    .globals = &pypsp_globals,
};
MP_REGISTER_MODULE(MP_QSTR__pypsp, pypsp_module);
