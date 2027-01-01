/* PyPSP MicroPython port configuration for the PSP Allegrex/MIPS CPU. */
#ifndef PYPSP_MPCONFIGPORT_H
#define PYPSP_MPCONFIGPORT_H

#include <stdint.h>
#include <stddef.h>
#include <alloca.h>

typedef long mp_off_t;

#define MICROPY_CONFIG_ROM_LEVEL             (MICROPY_CONFIG_ROM_LEVEL_CORE_FEATURES)
#define MICROPY_ENABLE_COMPILER              (1)
#define MICROPY_ENABLE_GC                    (1)
#define MICROPY_ENABLE_EXTERNAL_IMPORT       (1)
#define MICROPY_MODULE_FROZEN_STR            (1)
#define MICROPY_MODULE_FROZEN_MPY            (1)
#define MICROPY_QSTR_EXTRA_POOL              mp_qstr_frozen_const_pool
#define MICROPY_MODULE___FILE__              (1)

#define MICROPY_PY_SYS_PLATFORM              "psp"
#define MICROPY_PY_SYS_PATH_DEFAULT          ".frozen"
#define MICROPY_PY_SYS_PATH                  (1)
#define MICROPY_PY_SYS_ARGV                  (0)
#define MICROPY_PY_SYS_MODULES               (1)
#define MICROPY_PY_SYS_EXIT                  (1)
#define MICROPY_PY_SYS_PATH_ARGV_DEFAULTS    (1)

#define MICROPY_PY_BUILTINS_INPUT            (0)
#define MICROPY_PY_BUILTINS_COMPILE          (0)
#define MICROPY_PY_BUILTINS_HELP             (0)
#define MICROPY_PY_BUILTINS_STR_UNICODE      (1)
#define MICROPY_PY_BUILTINS_BYTEARRAY        (1)
#define MICROPY_PY_BUILTINS_MEMORYVIEW       (1)
#define MICROPY_PY_BUILTINS_SET              (1)
#define MICROPY_PY_BUILTINS_PROPERTY         (1)
#define MICROPY_PY_GC                        (1)
#define MICROPY_PY_MICROPYTHON               (1)
#define MICROPY_PY_MATH                      (1)
#define MICROPY_PY_STRUCT                    (1)
#define MICROPY_PY_IO                        (0)

#define MICROPY_LONGINT_IMPL                 (MICROPY_LONGINT_IMPL_MPZ)
#define MICROPY_FLOAT_IMPL                   (MICROPY_FLOAT_IMPL_FLOAT)
#define MICROPY_HEAP_SIZE                    (1024 * 1024)
#define MICROPY_ALLOC_PATH_MAX               (128)
#define MICROPY_HELPER_REPL                  (1)
#define MICROPY_USE_READLINE                 (0)
#define MICROPY_REPL_INFO                    (0)
#define MICROPY_ENABLE_EMERGENCY_EXCEPTION_BUF (0)
#define MICROPY_PYEXEC_ENABLE_EXIT_CODE_HANDLING (1)

#define MP_STATE_PORT                        MP_STATE_VM

#endif
