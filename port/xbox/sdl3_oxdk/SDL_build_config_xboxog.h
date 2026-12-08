/*
 * OXDK override of SDL_build_config_xboxog.h for Microsoft XDK CRT (libcmt.lib).
 * Placed ahead of RXDK-SDL3/include/build_config on the include path so
 * upstream RXDK-SDL3 stays completely unmodified.
 */

#ifndef SDL_build_config_xboxog_h_
#define SDL_build_config_xboxog_h_
#define SDL_build_config_h_

#include <SDL3/SDL_platform_defines.h>

#ifndef SDL_DISABLE_ANALYZE_MACROS
#define SDL_DISABLE_ANALYZE_MACROS 1
#endif

#define HAVE_GCC_ATOMICS 1

#define HAVE_LIBC 1
#define HAVE_FLOAT_H 1
#define HAVE_STDARG_H 1
#define HAVE_STDDEF_H 1
#define HAVE_STDINT_H 1
#define HAVE_LIMITS_H 1
#define HAVE_MALLOC_H 1
#define HAVE_MATH_H 1
#define HAVE_MEMORY_H 1
#define HAVE_STDIO_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_WCHAR_H 1

#define HAVE_MALLOC 1
#define HAVE_ABS 1
#define HAVE_MEMSET 1
#define HAVE_MEMCPY 1
#define HAVE_MEMMOVE 1
#define HAVE_MEMCMP 1
#define HAVE_WCSLEN 1
#define HAVE_WCSSTR 1
#define HAVE_WCSCMP 1
#define HAVE_WCSNCMP 1
#define HAVE_WCSTOL 1
#define HAVE_STRLEN 1
#define HAVE_STRPBRK 1
#define HAVE_STRCHR 1
#define HAVE_STRRCHR 1
#define HAVE_STRSTR 1
#define HAVE_STRTOL 1
#define HAVE_STRTOUL 1
#define HAVE_STRTOD 1
#define HAVE_ATOI 1
#define HAVE_ATOF 1
#define HAVE_STRCMP 1
#define HAVE_STRNCMP 1
#define HAVE_SETJMP 1

/* Let SDL's built-in libm handle math functions missing or C99-only in XDK CRT */
#define HAVE_ACOS 1
#define HAVE_ASIN 1
#define HAVE_ATAN 1
#define HAVE_ATAN2 1
#define HAVE_CEIL 1
#define HAVE_COS 1
#define HAVE_EXP 1
#define HAVE_FABS 1
#define HAVE_FLOOR 1
#define HAVE_FMOD 1
#define HAVE_LOG 1
#define HAVE_LOG10 1
#define HAVE_MODF 1
#define HAVE_POW 1
#define HAVE_SIN 1
#define HAVE_SQRT 1
#define HAVE_TAN 1

/* Pentium III has SSE1 only; avoid SSE2+ intrinsics and clang MSVC-compat SSE decls */
#define SDL_DISABLE_SSE 1
#define SDL_DISABLE_SSE2 1
#define SDL_DISABLE_SSE3 1
#define SDL_DISABLE_SSE4_1 1
#define SDL_DISABLE_SSE4_2 1
#define SDL_DISABLE_AVX 1
#define SDL_DISABLE_AVX2 1
#define SDL_DISABLE_AVX512F 1
#define SDL_DISABLE_LSX 1
#define SDL_DISABLE_LASX 1
#define SDL_DISABLE_NEON 1
#define SDL_DISABLE_IMMINTRIN_H 1

/* Subsystems with no hardware on this console. */
#define SDL_GPU_DISABLED 1
#define SDL_HIDAPI_DISABLED 1

#define SDL_AUDIO_DRIVER_XBOXOG 1
#define SDL_AUDIO_DRIVER_DUMMY 1

#define SDL_JOYSTICK_XBOXOG 1
#define SDL_JOYSTICK_VIRTUAL 1

#define SDL_HAPTIC_DUMMY 1
#define SDL_SENSOR_DUMMY 1
#define SDL_CAMERA_DRIVER_DUMMY 1
#define SDL_PROCESS_DUMMY 1
#define SDL_LOADSO_DUMMY 1
#define SDL_DIALOG_DUMMY 1
#define SDL_TRAY_DUMMY 1
#define SDL_POWER_HARDWIRED 1

#define SDL_THREAD_XBOXOG 1
#define SDL_TIMER_XBOXOG 1
#define SDL_TIME_XBOXOG 1

#define SDL_FILESYSTEM_XBOXOG 1
#define SDL_FSOPS_XBOXOG 1

#define SDL_VIDEO_DRIVER_XBOXOG 1
#define SDL_VIDEO_DRIVER_DUMMY 1
#define SDL_VIDEO_DRIVER_OFFSCREEN 1

#endif /* SDL_build_config_xboxog_h_ */
