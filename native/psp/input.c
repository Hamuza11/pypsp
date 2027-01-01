#include "input.h"

#include <pspctrl.h>

static SceCtrlData current_pad;
static SceCtrlData previous_pad;
static int input_ready;

void pypsp_input_init(void) {
    if (input_ready) {
        return;
    }
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    current_pad.Buttons = 0;
    previous_pad.Buttons = 0;
    current_pad.Lx = 128;
    current_pad.Ly = 128;
    previous_pad.Lx = 128;
    previous_pad.Ly = 128;
    input_ready = 1;
}

void pypsp_input_update(void) {
    pypsp_input_init();
    previous_pad = current_pad;
    SceCtrlData next;
    if (sceCtrlReadBufferPositive(&next, 1) > 0) {
        current_pad = next;
    }
}

uint32_t pypsp_input_held(void) {
    pypsp_input_init();
    return current_pad.Buttons;
}

uint32_t pypsp_input_pressed(void) {
    pypsp_input_init();
    return current_pad.Buttons & ~previous_pad.Buttons;
}

uint32_t pypsp_input_released(void) {
    pypsp_input_init();
    return previous_pad.Buttons & ~current_pad.Buttons;
}

static float analog_axis(uint8_t value) {
    float result = ((float)value - 128.0f) / 128.0f;
    if (result > -0.12f && result < 0.12f) {
        return 0.0f;
    }
    return result;
}

void pypsp_input_analog(float *x, float *y) {
    pypsp_input_init();
    *x = analog_axis(current_pad.Lx);
    *y = analog_axis(current_pad.Ly);
}
