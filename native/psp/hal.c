#include "mphalport.h"

#include <string.h>

#include <pspdebug.h>
#include <pspkernel.h>
#include <psprtc.h>

static uint64_t psp_ticks(void) {
    uint64_t tick = 0;
    sceRtcGetCurrentTick(&tick);
    return tick;
}

static uint32_t psp_tick_resolution(void) {
    uint32_t resolution = sceRtcGetTickResolution();
    return resolution ? resolution : 1000000;
}

mp_uint_t mp_hal_ticks_ms(void) {
    return (mp_uint_t)((psp_ticks() * 1000) / psp_tick_resolution());
}

mp_uint_t mp_hal_ticks_us(void) {
    return (mp_uint_t)((psp_ticks() * 1000000) / psp_tick_resolution());
}

mp_uint_t mp_hal_ticks_cpu(void) {
    return mp_hal_ticks_us();
}

uint64_t mp_hal_time_ns(void) {
    return (psp_ticks() * 1000000000ULL) / psp_tick_resolution();
}

void mp_hal_delay_ms(mp_uint_t ms) {
    sceKernelDelayThread((SceUInt)ms * 1000);
}

void mp_hal_delay_us(mp_uint_t us) {
    sceKernelDelayThread((SceUInt)us);
}

int mp_hal_stdin_rx_chr(void) {
    return -1;
}

void mp_hal_stdout_tx_str(const char *str) {
    if (str != NULL) {
        mp_hal_stdout_tx_strn(str, strlen(str));
    }
}

mp_uint_t mp_hal_stdout_tx_strn(const char *str, size_t len) {
    if (str != NULL && len != 0) {
        pspDebugScreenPrintf("%.*s", (int)len, str);
    }
    return len;
}

void mp_hal_stdout_tx_strn_cooked(const char *str, size_t len) {
    mp_hal_stdout_tx_strn(str, len);
}

uintptr_t mp_hal_stdio_poll(uintptr_t poll_flags) {
    (void)poll_flags;
    return 0;
}

void mp_hal_set_interrupt_char(char c) {
    (void)c;
}
