// Xbox filesystem path resolution and CRT wrappers.
// Relative paths are anchored to D:\ (the directory default.xbe launched from).
// PC CD-ROM drive probes (e.g. C:\GTAudio\...) fall back to D:\data\...
// Undo force-included xbox_prelude.hpp redirects so we call real libcmt / XAPI.
#undef fopen
#undef _findfirst
#undef _findnext
#undef _findclose
#undef remove
#undef rename
#undef _mkdir
#undef GetFileAttributesA
#undef FindFirstFileA
#undef DeleteFileA
#undef MoveFileA
#undef MoveFileExA
#undef CreateDirectoryA
#undef RemoveDirectoryA
#undef CopyFileA
#undef CloseHandle
#include <xtl.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <string>

#ifndef PATH_MAX
#define PATH_MAX 260
#endif

#ifndef INVALID_FILE_ATTRIBUTES
#define INVALID_FILE_ATTRIBUTES ((DWORD)-1)
#endif

static bool IsDrivePath(const char* path)
{
    if (!path || !path[0] || !path[1])
    {
        return false;
    }
    const char d = static_cast<char>(path[0] | 0x20);
    return (d >= 'a' && d <= 'z') && path[1] == ':' && (path[2] == '\\' || path[2] == '/' || path[2] == '\0');
}

static bool IsXboxDrive(char c)
{
    const char d = static_cast<char>(c | 0x20);
    return d == 'd' || d == 't' || d == 'u' || d == 'e' || d == 'z';
}

static void NormalizeSlashes(char* s)
{
    for (; *s; s++)
    {
        if (*s == '/')
        {
            *s = '\\';
        }
    }
}

const char* port_resolve_path(const char* path, char* out)
{
    if (!path || !*path)
    {
        snprintf(out, PATH_MAX, "D:\\");
        return out;
    }

    if (IsDrivePath(path))
    {
        if (IsXboxDrive(path[0]))
        {
            snprintf(out, PATH_MAX, "%s", path);
            NormalizeSlashes(out);
            return out;
        }
        // PC drive letter (CD probe like C:\GTAudio\... or C:\Movie\...) -> D:\data\<rest>
        const char* rest = path + 2;
        while (*rest == '\\' || *rest == '/')
        {
            rest++;
        }
        snprintf(out, PATH_MAX, "D:\\data\\%s", rest);
        NormalizeSlashes(out);
        return out;
    }

    // Relative path: strip leading .\ or / or ./
    const char* p = path;
    while (p[0] == '.' && (p[1] == '\\' || p[1] == '/'))
    {
        p += 2;
    }
    while (*p == '\\' || *p == '/')
    {
        p++;
    }

    snprintf(out, PATH_MAX, "D:\\%s", p);
    NormalizeSlashes(out);
    return out;
}

extern "C" {

static void EnsureParentDirs(const char* fullPath)
{
    char dir[PATH_MAX];
    snprintf(dir, sizeof(dir), "%s", fullPath);
    // Start after "X:\"
    char* p = dir;
    if (p[0] && p[1] == ':' && p[2] == '\\')
    {
        p += 3;
    }
    for (; *p; p++)
    {
        if (*p == '\\')
        {
            *p = '\0';
            CreateDirectoryA(dir, NULL);
            *p = '\\';
        }
    }
}

FILE* port_fopen(const char* path, const char* mode)
{
    char real[PATH_MAX];
    port_resolve_path(path, real);
    if (mode && (strchr(mode, 'w') || strchr(mode, 'a') || strchr(mode, '+')))
    {
        EnsureParentDirs(real);
    }
    return fopen(real, mode);
}

int port_remove(const char* path)
{
    char real[PATH_MAX];
    port_resolve_path(path, real);
    return DeleteFileA(real) ? 0 : -1;
}

int port_rename(const char* oldpath, const char* newpath)
{
    char oldr[PATH_MAX], newr[PATH_MAX];
    port_resolve_path(oldpath, oldr);
    port_resolve_path(newpath, newr);
    DeleteFileA(newr);
    return MoveFileA(oldr, newr) ? 0 : -1;
}

int port_mkdir(const char* path)
{
    char real[PATH_MAX];
    port_resolve_path(path, real);
    if (CreateDirectoryA(real, NULL))
    {
        return 0;
    }
    return GetLastError() == ERROR_ALREADY_EXISTS ? 0 : -1;
}

DWORD WINAPI port_GetFileAttributesA(LPCSTR path)
{
    char real[PATH_MAX];
    port_resolve_path(path, real);
    return GetFileAttributesA(real);
}

HANDLE WINAPI port_FindFirstFileA(LPCSTR pattern, LPWIN32_FIND_DATAA pData)
{
    char real[PATH_MAX];
    port_resolve_path(pattern, real);
    return FindFirstFileA(real, pData);
}

BOOL WINAPI port_DeleteFileA(LPCSTR path)
{
    char real[PATH_MAX];
    port_resolve_path(path, real);
    return DeleteFileA(real);
}

BOOL WINAPI port_MoveFileA(LPCSTR from, LPCSTR to)
{
    char f[PATH_MAX], t[PATH_MAX];
    port_resolve_path(from, f);
    port_resolve_path(to, t);
    EnsureParentDirs(t);
    return MoveFileA(f, t);
}

BOOL WINAPI port_MoveFileExA(LPCSTR from, LPCSTR to, DWORD flags)
{
    char f[PATH_MAX], t[PATH_MAX];
    port_resolve_path(from, f);
    port_resolve_path(to, t);
    EnsureParentDirs(t);
    if (flags & MOVEFILE_REPLACE_EXISTING)
    {
        DeleteFileA(t);
    }
    return MoveFileA(f, t);
}

BOOL WINAPI port_CreateDirectoryA(LPCSTR path, LPSECURITY_ATTRIBUTES sa)
{
    char real[PATH_MAX];
    port_resolve_path(path, real);
    return CreateDirectoryA(real, sa);
}

BOOL WINAPI port_RemoveDirectoryA(LPCSTR path)
{
    char real[PATH_MAX];
    port_resolve_path(path, real);
    return RemoveDirectoryA(real);
}

BOOL WINAPI port_CopyFileA(LPCSTR from, LPCSTR to, BOOL failIfExists)
{
    char f[PATH_MAX], t[PATH_MAX];
    port_resolve_path(from, f);
    port_resolve_path(to, t);
    EnsureParentDirs(t);
    return CopyFileA(f, t, failIfExists);
}

namespace
{
struct XboxFindState
{
    HANDLE hFind;
    bool hasFirst;
    WIN32_FIND_DATAA firstData;
};

void CopyFindData(const WIN32_FIND_DATAA& src, struct _finddata_t* pDst)
{
    memset(pDst, 0, sizeof(*pDst));
    pDst->attrib = 0;
    if (src.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) pDst->attrib |= _A_SUBDIR;
    if (src.dwFileAttributes & FILE_ATTRIBUTE_READONLY) pDst->attrib |= _A_RDONLY;
    if (src.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN) pDst->attrib |= _A_HIDDEN;
    if (src.dwFileAttributes & FILE_ATTRIBUTE_SYSTEM) pDst->attrib |= _A_SYSTEM;
    pDst->size = src.nFileSizeLow;
    strncpy(pDst->name, src.cFileName, sizeof(pDst->name) - 1);
    pDst->name[sizeof(pDst->name) - 1] = '\0';
}
} // namespace

intptr_t port_findfirst(const char* pattern, struct _finddata_t* pData)
{
    char real[PATH_MAX];
    port_resolve_path(pattern, real);
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(real, &fd);
    if (h == INVALID_HANDLE_VALUE)
    {
        return -1;
    }
    CopyFindData(fd, pData);
    XboxFindState* st = new XboxFindState{h, false, fd};
    return reinterpret_cast<intptr_t>(st);
}

int port_findnext(intptr_t handle, struct _finddata_t* pData)
{
    if (handle == -1 || handle == 0)
    {
        return -1;
    }
    XboxFindState* st = reinterpret_cast<XboxFindState*>(handle);
    WIN32_FIND_DATAA fd;
    if (!FindNextFileA(st->hFind, &fd))
    {
        return -1;
    }
    CopyFindData(fd, pData);
    return 0;
}

int port_findclose(intptr_t handle)
{
    if (handle == -1 || handle == 0)
    {
        return -1;
    }
    XboxFindState* st = reinterpret_cast<XboxFindState*>(handle);
    FindClose(st->hFind);
    delete st;
    return 0;
}

char* __cdecl _getcwd(char* buf, int size)
{
    if (!buf || size <= 0)
    {
        return NULL;
    }
    snprintf(buf, static_cast<size_t>(size), "D:\\");
    return buf;
}

int __cdecl _chdir(const char*)
{
    return 0;
}

} // extern "C"
