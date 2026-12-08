// Additional Win32 helpers omitted by XDK, plus stubs for desktop-only setup/net/cursor modules.
#include <windows.h>
#include <SDL3/SDL.h>
#include "port_platform.hpp"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

// Setup stubs (Xbox reads game data directly from D:\data\)
bool port_PrepareGameFolder(bool, bool, const char*) { return true; }
int port_Prepare(const char*, const char*, std::string*) { return 0; }
void port_SetWindowIcon(SDL_Window*) {}

// Cursor / test input stubs
void port_SetGameCursor() {}
void port_InitTestInput() {}
void port_InjectTestInput(unsigned) {}

extern "C" {

static void (__stdcall *sAtExitFns[32])(void);
static int sAtExitCount = 0;

static void __cdecl RunStdcallAtExit(void)
{
    for (int i = sAtExitCount - 1; i >= 0; i--)
    {
        if (sAtExitFns[i])
        {
            sAtExitFns[i]();
        }
    }
}

int __cdecl port_atexit_stdcall(void (__stdcall *fn)(void))
{
    static bool sRegistered = false;
    if (!sRegistered)
    {
        sRegistered = true;
        ::atexit(RunStdcallAtExit);
    }
    if (sAtExitCount < 32)
    {
        sAtExitFns[sAtExitCount++] = fn;
        return 0;
    }
    return -1;
}

INT WINAPI GetPrivateProfileStringA(LPCSTR section, LPCSTR key, LPCSTR def, LPSTR out, UINT size, LPCSTR file)
{
    if (!out || size == 0)
    {
        return 0;
    }
    snprintf(out, size, "%s", def ? def : "");
    FILE* f = port_fopen(file, "r");
    if (!f)
    {
        return static_cast<INT>(strlen(out));
    }
    char line[1024];
    bool inSection = false;
    while (fgets(line, sizeof(line), f))
    {
        char* p = line;
        while (*p == ' ' || *p == '\t') p++;
        p[strcspn(p, "\r\n")] = 0;
        if (*p == '[')
        {
            char* end = strchr(p, ']');
            if (end) *end = 0;
            inSection = (_stricmp(p + 1, section) == 0);
            continue;
        }
        char* eq = strchr(p, '=');
        if (!inSection || !eq) continue;
        *eq = 0;
        char* k = p;
        char* kEnd = eq;
        while (kEnd > k && (kEnd[-1] == ' ' || kEnd[-1] == '\t')) *--kEnd = 0;
        if (_stricmp(k, key) == 0)
        {
            char* v = eq + 1;
            while (*v == ' ' || *v == '\t') v++;
            snprintf(out, size, "%s", v);
            break;
        }
    }
    fclose(f);
    return static_cast<INT>(strlen(out));
}

BOOL WINAPI GetUserNameA(LPSTR out, LPDWORD pSize)
{
    if (!out || !pSize || *pSize == 0)
    {
        return FALSE;
    }
    snprintf(out, *pSize, "Xbox");
    *pSize = static_cast<DWORD>(strlen(out) + 1);
    return TRUE;
}

BOOL WINAPI GetVersionExA(OSVERSIONINFOA* pInfo)
{
    if (!pInfo) return FALSE;
    pInfo->dwMajorVersion = 5;
    pInfo->dwMinorVersion = 1;
    pInfo->dwBuildNumber = 2600;
    pInfo->dwPlatformId = VER_PLATFORM_WIN32_NT;
    pInfo->szCSDVersion[0] = 0;
    return TRUE;
}

DWORD WINAPI GetFileVersionInfoSizeA(LPCSTR, LPDWORD pHandle)
{
    if (pHandle) *pHandle = 0;
    return 0;
}

BOOL WINAPI GetFileVersionInfoA(LPCSTR, DWORD, DWORD, LPVOID) { return FALSE; }
BOOL WINAPI VerQueryValueA(LPCVOID, LPCSTR, LPVOID*, PUINT) { return FALSE; }

BOOL WINAPI GetKeyboardLayoutNameA(LPSTR out)
{
    if (!out) return FALSE;
    strcpy(out, "00000409");
    return TRUE;
}

} // extern "C"
