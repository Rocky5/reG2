// Original Xbox entry point for reG2 (OXDK + RXDK-SDL3 + XNet netplay).
#include "port_platform.hpp"
#include "reg2_version.h"
#include "port/net/net_main.hpp"
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>

void port_RegisterRenderer();

// Optional D:\cmdline.txt lets you pass flags like `--connect <host> --name Xbox`.
static void LoadXboxCmdline(std::vector<std::string>& args)
{
    FILE* f = port_fopen("D:\\cmdline.txt", "r");
    if (!f)
    {
        return;
    }
    char buf[512];
    if (fgets(buf, sizeof(buf), f))
    {
        char* p = buf;
        while (*p)
        {
            while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
            if (!*p) break;
            char* start = p;
            while (*p && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n') p++;
            args.emplace_back(start, static_cast<size_t>(p - start));
        }
    }
    fclose(f);
}

void port_InitSaves();

int __cdecl main(int argc, char** argv)
{
    port_StartLog(argc, argv);
    port_InitSaves(); // the settings and saves on U: (xbox_crt.cpp)
    port_InstallCrashHandler();

    std::vector<std::string> args;
    for (int i = 1; i < argc; i++)
    {
        args.push_back(argv[i]);
    }
    LoadXboxCmdline(args);

    const int net = NetMain_Init(args);
    if (net < 0)
    {
        SDL_Log("NetMain_Init failed");
        port_LogExit(1);
        return 1;
    }
    if (net > 0)
    {
        args.push_back("-N");
    }

    std::string cmdLine;
    for (const std::string& arg : args)
    {
        cmdLine += (cmdLine.empty() ? "" : " ");
        cmdLine += arg;
    }
    if (!cmdLine.empty())
    {
        SDL_Log("Command line: %s", cmdLine.c_str());
    }

    SDL_SetAppMetadata("reG2", GTA2_VERSION, GTA2_APP_ID);

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD))
    {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        port_LogExit(1);
        return 1;
    }

    const int ver = SDL_GetVersion();
    SDL_Log("SDL %d.%d.%d, video driver: %s, audio driver: %s",
            SDL_VERSIONNUM_MAJOR(ver), SDL_VERSIONNUM_MINOR(ver), SDL_VERSIONNUM_MICRO(ver),
            SDL_GetCurrentVideoDriver() ? SDL_GetCurrentVideoDriver() : "none",
            SDL_GetCurrentAudioDriver() ? SDL_GetCurrentAudioDriver() : "none");

    port_RegisterRenderer();

    const int result = WinMain(reinterpret_cast<HINSTANCE>(1), NULL, &cmdLine[0], SW_SHOWNORMAL);

    port_LogExit(result);
    SDL_Quit();
    return result;
}
