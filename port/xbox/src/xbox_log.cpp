// Xbox logging: mirrors SDL_Log to OutputDebugStringA (visible in xemu/xbWatson)
// and writes D:\reG2.log when writable.
// Undo force-included xbox_prelude.hpp redirects so we call real XAPI OutputDebugStringA / CloseHandle.
#undef OutputDebugStringA
#undef CloseHandle
#include <xtl.h>
#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>
#include <string>

namespace
{
HANDLE sLogFile = INVALID_HANDLE_VALUE;

void SDLCALL XboxLogOutput(void*, int, SDL_LogPriority, const char* message)
{
    if (!message)
    {
        return;
    }
    char buf[1024];
    const int n = snprintf(buf, sizeof(buf), "[reG2] %s\r\n", message);
    if (n > 0)
    {
        OutputDebugStringA(buf);
        if (sLogFile != INVALID_HANDLE_VALUE)
        {
            DWORD written = 0;
            WriteFile(sLogFile, buf, static_cast<DWORD>(n < (int)sizeof(buf) ? n : (int)sizeof(buf) - 1), &written, NULL);
            FlushFileBuffers(sLogFile);
        }
    }
}
} // namespace

void port_StartLog(int, char**)
{
    sLogFile = CreateFileA("D:\\reG2.log", GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    SDL_SetLogOutputFunction(XboxLogOutput, NULL);
    SDL_Log("reG2 Xbox (OXDK + RXDK-SDL3) starting");
}

const char* port_WriteLog()
{
    return (sLogFile != INVALID_HANDLE_VALUE) ? "D:\\reG2.log" : "";
}

std::string port_WithLogPath(const char* text)
{
    return text ? std::string(text) : std::string();
}

void port_LogWrite(const char* text, size_t size)
{
    if (!text || !size)
    {
        return;
    }
    if (sLogFile != INVALID_HANDLE_VALUE)
    {
        DWORD written = 0;
        WriteFile(sLogFile, text, static_cast<DWORD>(size), &written, NULL);
    }
}

void port_LogExit(int code)
{
    SDL_Log("Exiting with code %d", code);
    if (sLogFile != INVALID_HANDLE_VALUE)
    {
        CloseHandle(sLogFile);
        sLogFile = INVALID_HANDLE_VALUE;
    }
}

void port_InstallCrashHandler()
{
}

void port_InstallCrashReport()
{
}
