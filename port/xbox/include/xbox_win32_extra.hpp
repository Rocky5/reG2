// Desktop Win32 types, constants, and prototypes needed by reG2 that MS XDK's <xtl.h> omits.
// Included right after <xtl.h> by xbox/include/windows.h.
#pragma once

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifndef WINAPIV
#define WINAPIV __cdecl
#endif
#ifndef PASCAL
#define PASCAL WINAPI
#endif
#ifndef APIENTRY
#define APIENTRY WINAPI
#endif
#ifndef EXTERN_C
#ifdef __cplusplus
#define EXTERN_C extern "C"
#else
#define EXTERN_C extern
#endif
#endif

typedef LONG LSTATUS;
typedef DWORD REGSAM;

typedef LRESULT(CALLBACK* WNDPROC)(HWND, UINT, WPARAM, LPARAM);
typedef INT_PTR(CALLBACK* DLGPROC)(HWND, UINT, WPARAM, LPARAM);
typedef void(CALLBACK* TIMERPROC)(HWND, UINT, UINT_PTR, DWORD);

#ifndef MAKEINTRESOURCEA
#define MAKEINTRESOURCEA(i) ((LPSTR)((ULONG_PTR)((WORD)(i))))
#endif
#ifndef MAKELPARAM
#define MAKELPARAM(low, high) ((LPARAM)(DWORD)MAKELONG(low, high))
#endif
#ifndef mmioFOURCC
#define mmioFOURCC(c0, c1, c2, c3) MAKEFOURCC(c0, c1, c2, c3)
#endif
#ifndef INVALID_FILE_ATTRIBUTES
#define INVALID_FILE_ATTRIBUTES ((DWORD)-1)
#endif
#ifndef REGDB_E_CLASSNOTREG
#define REGDB_E_CLASSNOTREG ((HRESULT)0x80040154L)
#endif
#ifndef E_NOINTERFACE
#define E_NOINTERFACE ((HRESULT)0x80004002L)
#endif

#ifndef DRIVE_FIXED
#define DRIVE_FIXED 3
#endif
#ifndef DRIVE_CDROM
#define DRIVE_CDROM 5
#endif
#ifndef MUTEX_ALL_ACCESS
#define MUTEX_ALL_ACCESS 0x001F0001
#endif
#ifndef VER_PLATFORM_WIN32_WINDOWS
#define VER_PLATFORM_WIN32_WINDOWS 1
#endif
#ifndef VER_PLATFORM_WIN32_NT
#define VER_PLATFORM_WIN32_NT 2
#endif
#ifndef KL_NAMELENGTH
#define KL_NAMELENGTH 9
#endif
#ifndef LANG_GERMAN
#define LANG_GERMAN 0x07
#define LANG_SPANISH 0x0a
#define LANG_FRENCH 0x0c
#define LANG_ITALIAN 0x10
#define LANG_PORTUGUESE 0x16
#define LANG_RUSSIAN 0x19
#endif

#define HKEY_CURRENT_USER ((HKEY)(ULONG_PTR)0x80000001)
#define HKEY_LOCAL_MACHINE ((HKEY)(ULONG_PTR)0x80000002)
#define KEY_ALL_ACCESS 0x000F003F
#define KEY_WRITE 0x00020006
#define REG_SZ 1
#define REG_BINARY 3
#define REG_DWORD 4
#define REG_OPTION_NON_VOLATILE 0
#define REG_CREATED_NEW_KEY 1
#define REG_OPENED_EXISTING_KEY 2

#define WM_CREATE 0x0001
#define WM_DESTROY 0x0002
#define WM_SIZE 0x0005
#define WM_ACTIVATE 0x0006
#define WM_SETFOCUS 0x0007
#define WM_KILLFOCUS 0x0008
#define WM_PAINT 0x000f
#define WM_CLOSE 0x0010
#define WM_QUIT 0x0012
#define WM_ACTIVATEAPP 0x001c
#define WM_WINDOWPOSCHANGING 0x0046
#define WM_WINDOWPOSCHANGED 0x0047
#define WM_KEYDOWN 0x0100
#define WM_KEYUP 0x0101
#define WM_CHAR 0x0102
#define WM_SYSKEYDOWN 0x0104
#define WM_INITDIALOG 0x0110
#define WM_COMMAND 0x0111
#define WM_SYSCOMMAND 0x0112
#define WM_TIMER 0x0113
#define WM_HSCROLL 0x0114
#define WM_SIZING 0x0214
#define WM_USER 0x0400

#define WA_INACTIVE 0
#define WA_ACTIVE 1
#define WA_CLICKACTIVE 2
#define SIZE_RESTORED 0
#define SIZE_MINIMIZED 1
#define SIZE_MAXIMIZED 2
#define SC_MINIMIZE 0xf020
#define SC_MAXIMIZE 0xf030
#define SC_CLOSE 0xf060
#define SC_SCREENSAVE 0xf140
#define SC_MONITORPOWER 0xf170
#define KF_MENUMODE 0x1000
#define PM_NOREMOVE 0x0000
#define PM_REMOVE 0x0001

#define WS_OVERLAPPED 0x00000000L
#define WS_MAXIMIZEBOX 0x00010000L
#define WS_MINIMIZEBOX 0x00020000L
#define WS_THICKFRAME 0x00040000L
#define WS_SYSMENU 0x00080000L
#define WS_DLGFRAME 0x00400000L
#define WS_BORDER 0x00800000L
#define WS_CAPTION 0x00C00000L
#define WS_VISIBLE 0x10000000L
#define WS_OVERLAPPEDWINDOW (WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX)
#define CS_VREDRAW 0x0001
#define CS_HREDRAW 0x0002
#define GWLP_WNDPROC (-4)
#define GWL_WNDPROC (-4)
#define GWL_STYLE (-16)
#define GWL_EXSTYLE (-20)
#define GWLP_USERDATA (-21)
#define GWL_USERDATA (-21)
#define SW_HIDE 0
#define SW_SHOWNORMAL 1
#define SW_SHOWMINIMIZED 2
#define SW_SHOW 5
#define SW_MINIMIZE 6
#define SW_SHOWMINNOACTIVE 7
#define SWP_NOSIZE 0x0001
#define SWP_NOMOVE 0x0002
#define SWP_NOZORDER 0x0004
#define SWP_NOACTIVATE 0x0010
#define HWND_TOP ((HWND)0)
#define SM_CXSCREEN 0
#define SM_CYSCREEN 1
#define BITSPIXEL 12
#define IDC_ARROW MAKEINTRESOURCEA(32512)
#define MB_OK 0x00000000
#define MB_ICONHAND 0x00000010
#define MB_ICONERROR MB_ICONHAND
#define MB_ICONEXCLAMATION 0x00000030
#define MB_ICONMASK 0x000000F0
#define IDOK 1
#define IDCANCEL 2
#define SE_ERR_FNF 2

#ifndef VK_RETURN
#define VK_RETURN 0x0D
#define VK_MENU 0x12
#define VK_SCROLL 0x91
#define VK_F10 0x79
#define VK_LMENU 0xA4
#endif

#define BM_SETCHECK 0x00f1
#define BM_GETSTATE 0x00f2
#define BST_CHECKED 0x0001
#define EM_LINESCROLL 0x00b6
#define EM_GETLINECOUNT 0x00ba
#define EN_CHANGE 0x0300
#define CB_ADDSTRING 0x0143
#define CB_GETCURSEL 0x0147
#define CB_SETCURSEL 0x014e
#define CB_GETITEMDATA 0x0150
#define CB_SETITEMDATA 0x0151
#define CBN_SELCHANGE 1
#define LB_ADDSTRING 0x0180
#define LB_RESETCONTENT 0x0184
#define LB_SETCURSEL 0x0186
#define LB_GETCURSEL 0x0188
#define LB_GETTEXT 0x0189
#define LB_SELECTSTRING 0x018c
#define LB_GETITEMDATA 0x0199
#define LB_SETITEMDATA 0x019a
#define LB_ERR (-1)
#define LB_ERRSPACE (-2)
#define LBN_DBLCLK 2

typedef struct tagMSG
{
    HWND hwnd;
    UINT message;
    WPARAM wParam;
    LPARAM lParam;
    DWORD time;
    POINT pt;
} MSG, *LPMSG;

typedef struct tagWNDCLASSA
{
    UINT style;
    WNDPROC lpfnWndProc;
    INT cbClsExtra;
    INT cbWndExtra;
    HINSTANCE hInstance;
    HICON hIcon;
    HCURSOR hCursor;
    HBRUSH hbrBackground;
    LPCSTR lpszMenuName;
    LPCSTR lpszClassName;
} WNDCLASSA;

typedef struct tagWINDOWPOS
{
    HWND hwnd;
    HWND hwndInsertAfter;
    INT x;
    INT y;
    INT cx;
    INT cy;
    UINT flags;
} WINDOWPOS, *LPWINDOWPOS;

typedef struct _OSVERSIONINFOA
{
    DWORD dwOSVersionInfoSize;
    DWORD dwMajorVersion;
    DWORD dwMinorVersion;
    DWORD dwBuildNumber;
    DWORD dwPlatformId;
    CHAR szCSDVersion[128];
} OSVERSIONINFOA;

typedef struct tagVS_FIXEDFILEINFO
{
    DWORD dwSignature;
    DWORD dwStrucVersion;
    DWORD dwFileVersionMS;
    DWORD dwFileVersionLS;
    DWORD dwProductVersionMS;
    DWORD dwProductVersionLS;
    DWORD dwFileFlagsMask;
    DWORD dwFileFlags;
    DWORD dwFileOS;
    DWORD dwFileType;
    DWORD dwFileSubtype;
    DWORD dwFileDateMS;
    DWORD dwFileDateLS;
} VS_FIXEDFILEINFO;

#ifndef CLSCTX_INPROC_SERVER
#define CLSCTX_INPROC_SERVER 0x1
#endif

#ifndef STDMETHOD
#define interface struct
#define STDMETHODCALLTYPE WINAPI
#define STDMETHOD(method) virtual HRESULT STDMETHODCALLTYPE method
#define STDMETHOD_(type, method) virtual type STDMETHODCALLTYPE method
#define PURE = 0
#define THIS_
#define THIS void
#define DECLARE_INTERFACE(iface) interface iface
#define DECLARE_INTERFACE_(iface, base) interface iface : public base
#endif

#ifdef __cplusplus
extern "C" {
#endif

// Kernel / version / user helpers not in XDK
INT WINAPI GetPrivateProfileStringA(LPCSTR section, LPCSTR key, LPCSTR def, LPSTR out, UINT size, LPCSTR file);
BOOL WINAPI GetUserNameA(LPSTR out, LPDWORD pSize);
BOOL WINAPI GetVersionExA(OSVERSIONINFOA* pInfo);
DWORD WINAPI GetFileVersionInfoSizeA(LPCSTR file, LPDWORD pHandle);
BOOL WINAPI GetFileVersionInfoA(LPCSTR file, DWORD handle, DWORD size, LPVOID pData);
BOOL WINAPI VerQueryValueA(LPCVOID pBlock, LPCSTR subBlock, LPVOID* ppBuffer, PUINT pSize);
BOOL WINAPI GetKeyboardLayoutNameA(LPSTR out);
INT WINAPIV wsprintfA(LPSTR dst, LPCSTR fmt, ...);
INT WINAPI wvsprintfA(LPSTR dst, LPCSTR fmt, va_list args);
UINT WINAPI port_GetDriveTypeA(LPCSTR root);

// Port-redirected kernel/DLL/COM/Registry/Window functions
HMODULE WINAPI port_LoadLibraryA(LPCSTR name);
FARPROC WINAPI port_GetProcAddress(HMODULE h, LPCSTR name);
BOOL WINAPI port_FreeLibrary(HMODULE h);
#ifndef LoadLibrary
#define LoadLibrary port_LoadLibraryA
#endif

BOOL WINAPI port_CloseHandle(HANDLE h);
HANDLE WINAPI port_CreateEventA(LPSECURITY_ATTRIBUTES attributes, BOOL manualReset, BOOL initialState, LPCSTR name);
HANDLE WINAPI port_CreateMutexA(LPSECURITY_ATTRIBUTES attributes, BOOL initialOwner, LPCSTR name);
HANDLE WINAPI port_OpenMutexA(DWORD access, BOOL inherit, LPCSTR name);
BOOL WINAPI port_ReleaseMutex(HANDLE h);
void WINAPI port_Sleep(DWORD ms);
DWORD WINAPI port_GetTickCount(void);
DWORD WINAPI port_timeGetTime(void);
void WINAPI port_OutputDebugStringA(LPCSTR s);

LSTATUS WINAPI port_RegOpenKeyA(HKEY root, LPCSTR subKey, PHKEY pResult);
LSTATUS WINAPI port_RegOpenKeyExA(HKEY root, LPCSTR subKey, DWORD options, REGSAM access, PHKEY pResult);
LSTATUS WINAPI port_RegCreateKeyExA(HKEY root, LPCSTR subKey, DWORD reserved, LPSTR className, DWORD options, REGSAM access,
                                    LPSECURITY_ATTRIBUTES attributes, PHKEY pResult, LPDWORD pDisposition);
LSTATUS WINAPI port_RegCloseKey(HKEY h);
LSTATUS WINAPI port_RegQueryValueExA(HKEY h, LPCSTR name, LPDWORD reserved, LPDWORD pType, LPBYTE pData, LPDWORD pSize);
LSTATUS WINAPI port_RegSetValueExA(HKEY h, LPCSTR name, DWORD reserved, DWORD type, const BYTE* pData, DWORD size);
LSTATUS WINAPI port_RegDeleteValueA(HKEY h, LPCSTR name);

ATOM WINAPI port_RegisterClassA(const WNDCLASSA* pClass);
HWND WINAPI port_CreateWindowExA(DWORD exStyle, LPCSTR className, LPCSTR title, DWORD style, INT x, INT y, INT w, INT h,
                                 HWND parent, HMENU menu, HINSTANCE instance, LPVOID param);
BOOL WINAPI port_DestroyWindow(HWND h);
LRESULT WINAPI port_DefWindowProcA(HWND h, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT WINAPI port_CallWindowProcA(WNDPROC proc, HWND h, UINT msg, WPARAM wParam, LPARAM lParam);
BOOL WINAPI port_PeekMessageA(MSG* pMsg, HWND h, UINT filterMin, UINT filterMax, UINT flags);
BOOL WINAPI port_WaitMessage();
BOOL WINAPI port_TranslateMessage(const MSG* pMsg);
LRESULT WINAPI port_DispatchMessageA(const MSG* pMsg);
BOOL WINAPI port_PostMessageA(HWND h, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT WINAPI port_SendMessageA(HWND h, UINT msg, WPARAM wParam, LPARAM lParam);
void WINAPI port_PostQuitMessage(INT code);
BOOL WINAPI port_ShowWindow(HWND h, INT cmd);
BOOL WINAPI port_UpdateWindow(HWND h);
BOOL WINAPI port_SetWindowPos(HWND h, HWND after, INT x, INT y, INT cx, INT cy, UINT flags);
BOOL WINAPI port_GetClientRect(HWND h, RECT* pRect);
BOOL WINAPI port_GetWindowRect(HWND h, RECT* pRect);
LONG WINAPI port_GetWindowLongA(HWND h, INT index);
LONG WINAPI port_SetWindowLongA(HWND h, INT index, LONG value);
INT WINAPI port_GetSystemMetrics(INT index);
BOOL WINAPI port_SetForegroundWindow(HWND h);
HWND WINAPI port_FindWindowExA(HWND parent, HWND after, LPCSTR className, LPCSTR title);
INT WINAPI port_ShowCursor(BOOL show);
HICON WINAPI port_LoadIconA(HINSTANCE instance, LPCSTR name);
HCURSOR WINAPI port_LoadCursorA(HINSTANCE instance, LPCSTR name);
HDC WINAPI port_GetDC(HWND h);
INT WINAPI port_ReleaseDC(HWND h, HDC dc);
INT WINAPI port_GetDeviceCaps(HDC dc, INT index);
UINT_PTR WINAPI port_SetTimer(HWND h, UINT_PTR id, UINT ms, TIMERPROC proc);
BOOL WINAPI port_KillTimer(HWND h, UINT_PTR id);
BOOL WINAPI port_SetWindowTextA(HWND h, LPCSTR text);
INT WINAPI port_GetWindowTextA(HWND h, LPSTR out, INT size);
INT WINAPI port_MessageBoxA(HWND h, LPCSTR text, LPCSTR caption, UINT type);
INT_PTR WINAPI port_DialogBoxParamA(HINSTANCE instance, LPCSTR templateName, HWND parent, DLGPROC proc, LPARAM param);
BOOL WINAPI port_EndDialog(HWND h, INT_PTR result);
BOOL WINAPI port_EnableWindow(HWND h, BOOL enable);
HWND WINAPI port_GetDlgItem(HWND h, INT id);
INT WINAPI port_GetDlgCtrlID(HWND h);
UINT WINAPI port_GetDlgItemTextA(HWND h, INT id, LPSTR out, INT size);
BOOL WINAPI port_SetDlgItemTextA(HWND h, INT id, LPCSTR text);
LRESULT WINAPI port_SendDlgItemMessageA(HWND h, INT id, UINT msg, WPARAM wParam, LPARAM lParam);
HWND WINAPI port_GetParent(HWND h);

HINSTANCE WINAPI port_ShellExecuteA(HWND h, LPCSTR op, LPCSTR file, LPCSTR params, LPCSTR dir, INT show);
HRESULT WINAPI port_CoInitialize(LPVOID reserved);
void WINAPI port_CoUninitialize(void);
HRESULT WINAPI port_CoCreateInstance(REFCLSID clsid, LPUNKNOWN outer, DWORD context, REFIID iid, LPVOID* ppv);

INT WINAPI WinMain(HINSTANCE instance, HINSTANCE prevInstance, LPSTR cmdLine, INT cmdShow);

#ifdef __cplusplus
}
#endif

#include "mmsystem.h"
