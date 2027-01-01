#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <pspdebug.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspkernel.h>
#include <pspuser.h>

#include "py/builtin.h"
#include "py/compile.h"
#include "py/gc.h"
#include "py/mperrno.h"
#include "py/runtime.h"
#include "shared/runtime/pyexec.h"
#include "bindings.h"

PSP_MODULE_INFO("PyPSP Python Runtime", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER);

extern const char pypsp_entry[];

static char *stack_top;
static uint32_t python_heap[MICROPY_HEAP_SIZE / sizeof(uint32_t)] __attribute__((aligned(16)));

static int exit_callback(int arg1, int arg2, void *common) {
    (void)arg1;
    (void)arg2;
    (void)common;
    pypsp_native_request_exit();
    sceKernelExitGame();
    return 0;
}

static int callback_thread(SceSize args, void *argp) {
    (void)args;
    (void)argp;
    int cbid = sceKernelCreateCallback("PyPSP Exit Callback", exit_callback, NULL);
    sceKernelRegisterExitCallback(cbid);
    sceKernelSleepThreadCB();
    return 0;
}

static void setup_callbacks(void) {
    int thid = sceKernelCreateThread("pypsp_callbacks", callback_thread, 0x11, 0xFA0, 0, 0);
    if (thid >= 0) {
        sceKernelStartThread(thid, 0, NULL);
    }
}

int main(void) {
    int stack_dummy;
    stack_top = (char *)&stack_dummy;

    pspDebugScreenInit();
    setup_callbacks();
    pypsp_native_init();

    gc_init(python_heap, (char *)python_heap + sizeof(python_heap));
    mp_init();

    int result = pyexec_frozen_module(pypsp_entry, false);
    if (result != 0) {
        sceGuDisplay(GU_FALSE);
        /* NULL asks PSPSDK to allocate its default VRAM debug buffer.
         * A main-RAM address such as 0x180000 is not a valid vram_base for
         * this API and causes invalid writes in the diagnostic path. */
        pspDebugScreenInitEx(NULL, PSP_DISPLAY_PIXEL_FORMAT_8888, 1);
        pspDebugScreenPrintf("\nPyPSP: Python application failed (%d)\n", result);
        /* Keep the diagnostic visible instead of silently returning to XMB. */
        for (;;) {
            sceKernelDelayThread(1000000);
        }
    }

    mp_deinit();
    pypsp_native_shutdown();
    sceKernelExitGame();
    return result;
}

void gc_collect(void) {
    void *dummy;
    gc_collect_start();
    gc_collect_root(&dummy, ((mp_uint_t)stack_top - (mp_uint_t)&dummy) / sizeof(mp_uint_t));
    gc_collect_end();
}

mp_lexer_t *mp_lexer_new_from_file(qstr filename) {
    (void)filename;
    mp_raise_OSError(MP_ENOENT);
}

mp_import_stat_t mp_import_stat(const char *path) {
    (void)path;
    /* Application and library modules are frozen into the EBOOT. */
    return MP_IMPORT_STAT_NO_EXIST;
}

void nlr_jump_fail(void *val) {
    (void)val;
    pspDebugScreenPrintf("\nPyPSP: uncaught native exception\n");
    for (;;) {
        sceKernelDelayThread(1000000);
    }
}

void MP_NORETURN __fatal_error(const char *msg) {
    pspDebugScreenPrintf("\nPyPSP: fatal error: %s\n", msg ? msg : "unknown");
    for (;;) {
        sceKernelDelayThread(1000000);
    }
}

#ifndef NDEBUG
void MP_WEAK __assert_func(const char *file, int line, const char *func, const char *expr) {
    pspDebugScreenPrintf("Assertion '%s' failed at %s:%d %s\n", expr, file, line, func);
    __fatal_error("assertion failed");
}
#endif
