/*
 * XAPI-backed fsops for RXDK-SDL3 under OXDK (MS XDK).
 * Replaces src/filesystem/posix/SDL_sysfsops.c.
 */
#include "SDL_internal.h"

#ifdef SDL_FSOPS_XBOXOG

#include "filesystem/SDL_sysfilesystem.h"
#include "core/xboxog/SDL_xboxog.h"

#ifndef INVALID_FILE_ATTRIBUTES
#define INVALID_FILE_ATTRIBUTES ((DWORD)-1)
#endif

static void NormalizeSlashes(const char *src, char *dst, size_t dstSize)
{
    size_t i = 0;
    if (!src) {
        if (dstSize) dst[0] = '\0';
        return;
    }
    while (src[i] && i + 1 < dstSize) {
        dst[i] = (src[i] == '/') ? '\\' : src[i];
        i++;
    }
    dst[i] = '\0';
}

bool SDL_SYS_EnumerateDirectory(const char *path, SDL_EnumerateDirectoryCallback cb, void *userdata)
{
    char dir[MAX_PATH];
    char pattern[MAX_PATH];
    WIN32_FIND_DATAA fd;
    HANDLE hFind;
    size_t len;

    NormalizeSlashes(path, dir, sizeof(dir));
    len = SDL_strlen(dir);
    while (len > 0 && dir[len - 1] == '\\') {
        dir[--len] = '\0';
    }
    SDL_snprintf(pattern, sizeof(pattern), "%s\\*", dir);

    hFind = FindFirstFileA(pattern, &fd);
    if (hFind == INVALID_HANDLE_VALUE) {
        DWORD err = GetLastError();
        if (err == ERROR_FILE_NOT_FOUND || err == ERROR_NO_MORE_FILES) {
            return true;
        }
        return XBOXOG_SetErrorFromCode("FindFirstFileA", err);
    }

    bool ok = true;
    do {
        if (SDL_strcmp(fd.cFileName, ".") == 0 || SDL_strcmp(fd.cFileName, "..") == 0) {
            continue;
        }
        SDL_EnumerationResult res = cb(userdata, path, fd.cFileName);
        if (res == SDL_ENUM_FAILURE) {
            ok = false;
            break;
        }
        if (res == SDL_ENUM_SUCCESS) {
            break;
        }
    } while (FindNextFileA(hFind, &fd));

    FindClose(hFind);
    return ok;
}

bool SDL_SYS_RemovePath(const char *path)
{
    char norm[MAX_PATH];
    NormalizeSlashes(path, norm, sizeof(norm));
    DWORD attr = GetFileAttributesA(norm);
    if (attr == INVALID_FILE_ATTRIBUTES) {
        DWORD err = GetLastError();
        if (err == ERROR_FILE_NOT_FOUND || err == ERROR_PATH_NOT_FOUND) {
            return true;
        }
        return XBOXOG_SetErrorFromCode("GetFileAttributesA", err);
    }
    if (attr & FILE_ATTRIBUTE_DIRECTORY) {
        if (!RemoveDirectoryA(norm)) {
            return XBOXOG_SetError("RemoveDirectoryA");
        }
    } else {
        if (!DeleteFileA(norm)) {
            return XBOXOG_SetError("DeleteFileA");
        }
    }
    return true;
}

bool SDL_SYS_RenamePath(const char *oldpath, const char *newpath)
{
    char oldn[MAX_PATH], newn[MAX_PATH];
    NormalizeSlashes(oldpath, oldn, sizeof(oldn));
    NormalizeSlashes(newpath, newn, sizeof(newn));
    DeleteFileA(newn);
    if (!MoveFileA(oldn, newn)) {
        return XBOXOG_SetError("MoveFileA");
    }
    return true;
}

bool SDL_SYS_CopyFile(const char *oldpath, const char *newpath)
{
    char oldn[MAX_PATH], newn[MAX_PATH];
    NormalizeSlashes(oldpath, oldn, sizeof(oldn));
    NormalizeSlashes(newpath, newn, sizeof(newn));
    if (!CopyFileA(oldn, newn, FALSE)) {
        return XBOXOG_SetError("CopyFileA");
    }
    return true;
}

bool SDL_SYS_CreateDirectory(const char *path)
{
    char norm[MAX_PATH];
    NormalizeSlashes(path, norm, sizeof(norm));
    if (!CreateDirectoryA(norm, NULL)) {
        DWORD err = GetLastError();
        if (err != ERROR_ALREADY_EXISTS) {
            return XBOXOG_SetErrorFromCode("CreateDirectoryA", err);
        }
    }
    return true;
}

bool SDL_SYS_GetPathInfo(const char *path, SDL_PathInfo *info)
{
    char norm[MAX_PATH];
    WIN32_FILE_ATTRIBUTE_DATA fad;

    NormalizeSlashes(path, norm, sizeof(norm));
    if (!GetFileAttributesExA(norm, GetFileExInfoStandard, &fad)) {
        return XBOXOG_SetError("GetFileAttributesExA");
    }

    SDL_zerop(info);
    if (fad.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
        info->type = SDL_PATHTYPE_DIRECTORY;
    } else {
        info->type = SDL_PATHTYPE_FILE;
        info->size = ((Uint64)fad.nFileSizeHigh << 32) | (Uint64)fad.nFileSizeLow;
    }
    info->create_time = SDL_TimeFromWindows(fad.ftCreationTime.dwLowDateTime, fad.ftCreationTime.dwHighDateTime);
    info->modify_time = SDL_TimeFromWindows(fad.ftLastWriteTime.dwLowDateTime, fad.ftLastWriteTime.dwHighDateTime);
    info->access_time = SDL_TimeFromWindows(fad.ftLastAccessTime.dwLowDateTime, fad.ftLastAccessTime.dwHighDateTime);
    return true;
}

char *SDL_SYS_GetCurrentDirectory(void)
{
    return SDL_strdup("D:\\");
}

#endif /* SDL_FSOPS_XBOXOG */
