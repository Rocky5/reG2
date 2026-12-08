/*
 * XAPI-backed filesystem helpers for RXDK-SDL3 under OXDK (MS XDK).
 * Replaces src/filesystem/xboxog/SDL_sysfilesystem.c (which called POSIX mkdir).
 */
#include "SDL_internal.h"

#ifdef SDL_FILESYSTEM_XBOXOG

#include "filesystem/SDL_sysfilesystem.h"
#include "core/xboxog/SDL_xboxog.h"

#define XBOXOG_BASE_PATH "D:\\"
#define XBOXOG_PREF_ROOT "T:\\"
#define XBOXOG_SAVE_ROOT "U:\\"

char *SDL_SYS_GetBasePath(void)
{
    return SDL_strdup(XBOXOG_BASE_PATH);
}

char *SDL_SYS_GetExeName(void)
{
    return SDL_strdup(XBOXOG_BASE_PATH "default.xbe");
}

static bool MakeDirectory(const char *path)
{
    if (!CreateDirectoryA(path, NULL)) {
        DWORD err = GetLastError();
        if (err != ERROR_ALREADY_EXISTS) {
            return XBOXOG_SetErrorFromCode("Couldn't create directory", err);
        }
    }
    return true;
}

char *SDL_SYS_GetPrefPath(const char *org, const char *app)
{
    char *path = NULL;

    if (org && *org) {
        if (SDL_asprintf(&path, "%s%s\\", XBOXOG_PREF_ROOT, org) < 0) {
            return NULL;
        }
        if (!MakeDirectory(path)) {
            SDL_free(path);
            return NULL;
        }
        SDL_free(path);
        if (SDL_asprintf(&path, "%s%s\\%s\\", XBOXOG_PREF_ROOT, org, app) < 0) {
            return NULL;
        }
    } else {
        if (SDL_asprintf(&path, "%s%s\\", XBOXOG_PREF_ROOT, app) < 0) {
            return NULL;
        }
    }

    if (!MakeDirectory(path)) {
        SDL_free(path);
        return NULL;
    }
    return path;
}

char *SDL_SYS_GetUserFolder(SDL_Folder folder)
{
    switch (folder) {
    case SDL_FOLDER_HOME:
        return SDL_strdup(XBOXOG_BASE_PATH);
    case SDL_FOLDER_SAVEDGAMES:
        return SDL_strdup(XBOXOG_SAVE_ROOT);
    default:
        SDL_Unsupported();
        return NULL;
    }
}

#endif /* SDL_FILESYSTEM_XBOXOG */
