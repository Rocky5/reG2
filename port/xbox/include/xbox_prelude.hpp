// Force-included prelude for all reG2 + xbox C++ translation units under OXDK.
#pragma once

// Provide C99 float/double math functions missing from OXDK's C89 XDK <math.h>
// BEFORE <cmath> so libc++'s <cmath> and reG2/port/src/ both find them cleanly.
#include <math.h>
#ifdef __cplusplus
inline float floorf(float x) { return static_cast<float>(floor(static_cast<double>(x))); }
inline float ceilf(float x) { return static_cast<float>(ceil(static_cast<double>(x))); }
inline float sinf(float x) { return static_cast<float>(sin(static_cast<double>(x))); }
inline float cosf(float x) { return static_cast<float>(cos(static_cast<double>(x))); }
inline float tanf(float x) { return static_cast<float>(tan(static_cast<double>(x))); }
inline float asinf(float x) { return static_cast<float>(asin(static_cast<double>(x))); }
inline float acosf(float x) { return static_cast<float>(acos(static_cast<double>(x))); }
inline float atanf(float x) { return static_cast<float>(atan(static_cast<double>(x))); }
inline float atan2f(float y, float x) { return static_cast<float>(atan2(static_cast<double>(y), static_cast<double>(x))); }
inline float sinhf(float x) { return static_cast<float>(sinh(static_cast<double>(x))); }
inline float coshf(float x) { return static_cast<float>(cosh(static_cast<double>(x))); }
inline float tanhf(float x) { return static_cast<float>(tanh(static_cast<double>(x))); }
extern "C" {
float __cdecl expf(float x);
float __cdecl logf(float x);
float __cdecl ldexpf(float x, int e);
double __cdecl trunc(double x);
}
inline float log10f(float x) { return static_cast<float>(log10(static_cast<double>(x))); }
inline float frexpf(float x, int* e) { return static_cast<float>(frexp(static_cast<double>(x), e)); }
inline float modff(float x, float* ip) { double d; float r = static_cast<float>(modf(static_cast<double>(x), &d)); *ip = static_cast<float>(d); return r; }
inline double log2(double x) { return log(x) * 1.44269504088896340736; }
inline float log2f(float x) { return static_cast<float>(log(static_cast<double>(x)) * 1.44269504088896340736); }
inline double fmin(double a, double b) { return isnan(a) ? b : (isnan(b) ? a : (a < b ? a : b)); }
inline double fmax(double a, double b) { return isnan(a) ? b : (isnan(b) ? a : (a > b ? a : b)); }
inline float fminf(float a, float b) { return isnan(a) ? b : (isnan(b) ? a : (a < b ? a : b)); }
inline float fmaxf(float a, float b) { return isnan(a) ? b : (isnan(b) ? a : (a > b ? a : b)); }
inline float truncf(float x) { return static_cast<float>(trunc(static_cast<double>(x))); }
inline double round(double x) { return x < 0.0 ? ceil(x - 0.5) : floor(x + 0.5); }
inline float roundf(float x) { return static_cast<float>(round(static_cast<double>(x))); }
inline long lround(double x) { return static_cast<long>(round(x)); }
inline long lroundf(float x) { return static_cast<long>(round(static_cast<double>(x))); }
inline double hypot(double x, double y) { return _hypot(x, y); }
inline float hypotf(float x, float y) { return static_cast<float>(_hypot(static_cast<double>(x), static_cast<double>(y))); }
inline double copysign(double x, double y) { return signbit(y) ? -fabs(x) : fabs(x); }
inline float copysignf(float x, float y) { return signbit(y) ? -fabsf(x) : fabsf(x); }
inline double remainder(double x, double y) { return x - rint(x / y) * y; }
inline float remainderf(float x, float y) { return static_cast<float>(remainder(static_cast<double>(x), static_cast<double>(y))); }
#endif

// Standard C++ headers first (with NOMINMAX active so <xtl.h> won't clash).
#ifdef __cplusplus
#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <chrono>
#include <climits>
#include <cmath>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <cwchar>
#include <deque>
#include <fstream>
#include <functional>
#include <limits>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <new>
#include <numeric>
#include <queue>
#include <set>
#include <sstream>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>
#define _SET_
#define _VECTOR_
#endif

#include <assert.h>
#include <ctype.h>
#include <direct.h>
#include <errno.h>
#include <fcntl.h>
#include <float.h>
#include <io.h>
#include <limits.h>
#include <locale.h>
#include <malloc.h>
#include <math.h>
#include <memory.h>
#include <setjmp.h>
#include <signal.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <wchar.h>
#include <wctype.h>

#ifndef PATH_MAX
#define PATH_MAX 260
#endif

#ifndef strcasecmp
#define strcasecmp _stricmp
#endif
#ifndef strncasecmp
#define strncasecmp _strnicmp
#endif

// Pull in real <xtl.h> + desktop Win32 extra decls + SDL3 BEFORE applying port_* redirects
// so libc++ threading/chrono and SDL3 headers already saw real XAPI functions and _MSC_VER.
#include <windows.h>
#include <SDL3/SDL.h>

// Undo 16-bit Win16 pointer-qualifier macros from XDK windef.h (reG2/port/net uses `near` and `far` as variable names).
#undef near
#undef far
#undef NEAR
#undef FAR
#define NEAR
#define FAR

// C99/POSIX/Win32 small helpers used by reG2/port/net/.
#ifdef __cplusplus
inline void _Exit(int code) { _exit(code); }
inline int _putenv_s(const char* name, const char* value)
{
    if (!name || !value) return -1;
    return SDL_setenv_unsafe(name, value, 1) ? 0 : -1;
}
#ifndef CTRL_CLOSE_EVENT
#define CTRL_CLOSE_EVENT 2
#endif
typedef BOOL(WINAPI* PHANDLER_ROUTINE)(DWORD);
inline BOOL WINAPI SetConsoleCtrlHandler(PHANDLER_ROUTINE, BOOL) { return TRUE; }
inline void (__cdecl *port_signal_wrap(int sig, void (__cdecl *fn)(int)))(int) { return ::signal(sig, fn); }
inline void (__stdcall *port_signal_wrap(int, void (__stdcall *fn)(int)))(int) { return fn; }
#define signal port_signal_wrap

// OXDK libc++ disables std::random_device; provide a lightweight hardware-seeded implementation.
namespace std {
inline namespace __1 {
class random_device
{
  public:
    typedef unsigned int result_type;
    random_device() = default;
    explicit random_device(const string&) {}
    static constexpr result_type min() { return 0; }
    static constexpr result_type max() { return 0xFFFFFFFFu; }
    double entropy() const noexcept { return 32.0; }
    result_type operator()()
    {
        static unsigned int sState = 0x9E3779B9u;
        LARGE_INTEGER ctr = {};
        QueryPerformanceCounter(&ctr);
        sState ^= static_cast<unsigned int>(ctr.LowPart ^ (ctr.HighPart * 2654435761u) ^ GetTickCount());
        sState ^= sState << 13;
        sState ^= sState >> 17;
        sState ^= sState << 5;
        return sState;
    }
};
} // namespace __1
} // namespace std
#endif

// reG2/Source/ uses `#ifdef _MSC_VER` exclusively to distinguish the legacy VC6 matching
// decomp build (naked Marker_* exports, VC98/Include/DPLAY.H, fake std::vector) from the
// portable Clang build. System/XDK/libc++/SDL3 headers are already included above.
#if !defined(XBOX_KEEP_MSC_VER)
#undef _MSC_VER
#endif

// Redirects matching reG2/port/compat/win32_redirect.hpp so reG2's compat layer
// never collides with xapilib.lib symbols.
#ifndef XBOX_NO_WIN32_REDIRECT

#define RegisterClassA port_RegisterClassA
#define CreateWindowExA port_CreateWindowExA
#define DestroyWindow port_DestroyWindow
#define DefWindowProcA port_DefWindowProcA
#define CallWindowProcA port_CallWindowProcA
#define PeekMessageA port_PeekMessageA
#define WaitMessage port_WaitMessage
#define TranslateMessage port_TranslateMessage
#define DispatchMessageA port_DispatchMessageA
#define PostMessageA port_PostMessageA
#define SendMessageA port_SendMessageA
#define PostQuitMessage port_PostQuitMessage
#define ShowWindow port_ShowWindow
#define UpdateWindow port_UpdateWindow
#define SetWindowPos port_SetWindowPos
#define GetClientRect port_GetClientRect
#define GetWindowRect port_GetWindowRect
#define GetWindowLongA port_GetWindowLongA
#define SetWindowLongA port_SetWindowLongA
#define GetSystemMetrics port_GetSystemMetrics
#define SetForegroundWindow port_SetForegroundWindow
#define FindWindowExA port_FindWindowExA
#define ShowCursor port_ShowCursor
#define LoadIconA port_LoadIconA
#define LoadCursorA port_LoadCursorA
#define GetDC port_GetDC
#define ReleaseDC port_ReleaseDC
#define GetDeviceCaps port_GetDeviceCaps
#define SetTimer port_SetTimer
#define KillTimer port_KillTimer
#define SetWindowTextA port_SetWindowTextA
#define GetWindowTextA port_GetWindowTextA
#define MessageBoxA port_MessageBoxA
#define DialogBoxParamA port_DialogBoxParamA
#define EndDialog port_EndDialog
#define EnableWindow port_EnableWindow
#define GetDlgItem port_GetDlgItem
#define GetDlgCtrlID port_GetDlgCtrlID
#define GetDlgItemTextA port_GetDlgItemTextA
#define SetDlgItemTextA port_SetDlgItemTextA
#define SendDlgItemMessageA port_SendDlgItemMessageA
#define GetParent port_GetParent

#define LoadLibraryA port_LoadLibraryA
#define GetProcAddress port_GetProcAddress
#define FreeLibrary port_FreeLibrary

#define DirectInputCreateA port_DirectInputCreateA
#define DirectPlayCreate port_DirectPlayCreate
#define DirectPlayLobbyCreateW port_DirectPlayLobbyCreateW
#define CoInitialize port_CoInitialize
#define CoUninitialize port_CoUninitialize
#define CoCreateInstance port_CoCreateInstance

#define RegOpenKeyExA port_RegOpenKeyExA
#define RegOpenKeyA port_RegOpenKeyA
#define RegCreateKeyExA port_RegCreateKeyExA
#define RegCloseKey port_RegCloseKey
#define RegQueryValueExA port_RegQueryValueExA
#define RegSetValueExA port_RegSetValueExA
#define RegDeleteValueA port_RegDeleteValueA

#define CloseHandle port_CloseHandle
#define CreateEventA port_CreateEventA
#define CreateMutexA port_CreateMutexA
#define OpenMutexA port_OpenMutexA
#define ReleaseMutex port_ReleaseMutex
#define Sleep port_Sleep
#define GetTickCount port_GetTickCount
#define timeGetTime port_timeGetTime
#define OutputDebugStringA port_OutputDebugStringA
#define GetDriveTypeA port_GetDriveTypeA
#define ShellExecuteA port_ShellExecuteA

// File I/O routed through xbox_crt.cpp (prepends D:\ to relative paths, resolves CD paths).
#ifdef __cplusplus
extern "C" {
#endif
FILE* port_fopen(const char* path, const char* mode);
intptr_t port_findfirst(const char* pattern, struct _finddata_t* pData);
int port_findnext(intptr_t handle, struct _finddata_t* pData);
int port_findclose(intptr_t handle);
int port_remove(const char* path);
int port_rename(const char* oldpath, const char* newpath);
int port_mkdir(const char* path);
DWORD WINAPI port_GetFileAttributesA(LPCSTR path);
HANDLE WINAPI port_FindFirstFileA(LPCSTR pattern, LPWIN32_FIND_DATAA pData);
BOOL WINAPI port_DeleteFileA(LPCSTR path);
BOOL WINAPI port_MoveFileA(LPCSTR from, LPCSTR to);
BOOL WINAPI port_MoveFileExA(LPCSTR from, LPCSTR to, DWORD flags);
BOOL WINAPI port_CreateDirectoryA(LPCSTR path, LPSECURITY_ATTRIBUTES sa);
BOOL WINAPI port_RemoveDirectoryA(LPCSTR path);
BOOL WINAPI port_CopyFileA(LPCSTR from, LPCSTR to, BOOL failIfExists);
#ifdef __cplusplus
}
#endif

#undef fopen
#define fopen port_fopen
#undef _findfirst
#define _findfirst port_findfirst
#undef _findnext
#define _findnext port_findnext
#undef _findclose
#define _findclose port_findclose
#undef remove
#define remove port_remove
#undef rename
#define rename port_rename
#undef _mkdir
#define _mkdir port_mkdir
#define GetFileAttributesA port_GetFileAttributesA
#define FindFirstFileA port_FindFirstFileA
#define DeleteFileA port_DeleteFileA
#define MoveFileA port_MoveFileA
#define MoveFileExA port_MoveFileExA
#define CreateDirectoryA port_CreateDirectoryA
#define RemoveDirectoryA port_RemoveDirectoryA
#define CopyFileA port_CopyFileA

#ifdef __cplusplus
extern "C" int __cdecl port_atexit_stdcall(void (__stdcall *fn)(void));
inline int port_atexit_wrap(void (__stdcall *fn)(void)) { return port_atexit_stdcall(fn); }
inline int port_atexit_wrap(void (__cdecl *fn)(void)) { return ::atexit(fn); }
#define atexit port_atexit_wrap
#endif

#endif // XBOX_NO_WIN32_REDIRECT
