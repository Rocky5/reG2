// Xbox SDL3 window and Win32 message loop (replaces port/compat/src/window.cpp).
// Creates a plain fullscreen RXDK-SDL3 window (no SDL_WINDOW_OPENGL) so RXDK-SDL3
// initializes the Xbox Direct3D 8 device and publishes it as a window property.
#include <windows.h>
#include <SDL3/SDL.h>
#include <deque>
#include <map>
#include <stdlib.h>
#include <string.h>
#include <string>
#include "port_platform.hpp"
#include "net_hooks.hpp"

namespace
{
struct Window
{
    SDL_Window* mSdl;
    WNDPROC mProc;
    LONG mStyle;
    LONG mExStyle;
    LONG_PTR mUserData;
    std::string mTitle;
    int mX, mY, mW, mH;
};

std::map<std::string, WNDPROC>& Classes()
{
    static std::map<std::string, WNDPROC> sClasses;
    return sClasses;
}

std::deque<MSG>& Queue()
{
    static std::deque<MSG> sQueue;
    return sQueue;
}

Window* sMainWindow;
int sCursorCount;

Window* W(HWND h)
{
    return reinterpret_cast<Window*>(h);
}

void Post(HWND h, UINT msg, WPARAM wParam, LPARAM lParam)
{
    MSG m = {};
    m.hwnd = h;
    m.message = msg;
    m.wParam = wParam;
    m.lParam = lParam;
    m.time = static_cast<DWORD>(SDL_GetTicks());
    Queue().push_back(m);
}

void Translate(const SDL_Event& e)
{
    HWND h = reinterpret_cast<HWND>(sMainWindow);
    if (!h)
    {
        return;
    }
    switch (e.type)
    {
        case SDL_EVENT_QUIT:
        case SDL_EVENT_TERMINATING:
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            Post(h, WM_CLOSE, 0, 0);
            break;
        default:
            break;
    }
}
} // namespace

bool port_IsAltEnter(const SDL_Event&)
{
    return false;
}

SDL_Window* port_GetSDLWindow(HWND h)
{
    return h ? W(h)->mSdl : NULL;
}

SDL_Window* port_MainSDLWindow()
{
    return sMainWindow ? sMainWindow->mSdl : NULL;
}

void port_XboxDropPrescale(); // xbox_video.cpp

void port_SetFullscreen(HWND h, bool)
{
    if (h && W(h)->mSdl)
    {
        port_XboxDropPrescale();
        SDL_SetWindowFullscreenMode(W(h)->mSdl, port_FullscreenMode());
        SDL_SetWindowFullscreen(W(h)->mSdl, true);
    }
}

extern "C" {

ATOM WINAPI RegisterClassA(const WNDCLASSA* pClass)
{
    Classes()[pClass->lpszClassName] = pClass->lpfnWndProc;
    return 1;
}

HWND WINAPI CreateWindowExA(DWORD exStyle, LPCSTR className, LPCSTR title, DWORD style, INT x, INT y, INT w, INT h, HWND, HMENU, HINSTANCE, LPVOID)
{
    auto it = Classes().find(className);
    if (it == Classes().end())
    {
        return NULL;
    }
    int windowW = 640;
    int windowH = 480;
    port_GetWindowSize(&windowW, &windowH);

    SDL_Window* pSdl = SDL_CreateWindow(title ? title : "reG2", windowW, windowH, SDL_WINDOW_FULLSCREEN);
    if (!pSdl)
    {
        SDL_Log("SDL_CreateWindow %dx%d failed: %s", windowW, windowH, SDL_GetError());
        return NULL;
    }
    Window* pWin = new Window{pSdl, it->second, static_cast<LONG>(style), static_cast<LONG>(exStyle), 0, title ? title : "", x, y, w, h};
    if (!sMainWindow)
    {
        SDL_Log("Xbox window created: %dx%d", windowW, windowH);
        sMainWindow = pWin;
        port_UpdateGameResolution();
    }
    return reinterpret_cast<HWND>(pWin);
}

BOOL WINAPI DestroyWindow(HWND h)
{
    if (!h)
    {
        return FALSE;
    }
    Window* pWin = W(h);
    pWin->mProc(h, WM_DESTROY, 0, 0);
    SDL_DestroyWindow(pWin->mSdl);
    if (pWin == sMainWindow)
    {
        sMainWindow = NULL;
    }
    delete pWin;
    return TRUE;
}

LRESULT WINAPI DefWindowProcA(HWND h, UINT msg, WPARAM wParam, LPARAM)
{
    switch (msg)
    {
        case WM_CLOSE:
            DestroyWindow(h);
            return 0;
        case WM_SYSCOMMAND:
            if ((wParam & 0xFFF0) == SC_CLOSE)
            {
                PostMessageA(h, WM_CLOSE, 0, 0);
            }
            return 0;
        default:
            return 0;
    }
}

LRESULT WINAPI CallWindowProcA(WNDPROC proc, HWND h, UINT msg, WPARAM wParam, LPARAM lParam)
{
    return proc(h, msg, wParam, lParam);
}

BOOL WINAPI PeekMessageA(MSG* pMsg, HWND, UINT, UINT, UINT flags)
{
    if (Queue().empty())
    {
        SDL_Event e;
        while (SDL_PollEvent(&e))
        {
            port_OnInputEvent(e);
            Translate(e);
        }
        port_UpdatePad();
    }
    if (Queue().empty())
    {
        if (gPortIdleHook)
        {
            gPortIdleHook();
        }
        return FALSE;
    }
    *pMsg = Queue().front();
    if (flags & PM_REMOVE)
    {
        Queue().pop_front();
    }
    return TRUE;
}

// The game waits here when it has nothing to do before the next message. The timeout keeps the pad polled (PeekMessageA).
BOOL WINAPI WaitMessage()
{
    if (Queue().empty())
    {
        SDL_WaitEventTimeout(NULL, 10);
    }
    return TRUE;
}

BOOL WINAPI TranslateMessage(const MSG*)
{
    return TRUE;
}

LRESULT WINAPI DispatchMessageA(const MSG* pMsg)
{
    if (pMsg->hwnd && W(pMsg->hwnd)->mProc)
    {
        return W(pMsg->hwnd)->mProc(pMsg->hwnd, pMsg->message, pMsg->wParam, pMsg->lParam);
    }
    return 0;
}

BOOL WINAPI PostMessageA(HWND h, UINT msg, WPARAM wParam, LPARAM lParam)
{
    Post(h ? h : reinterpret_cast<HWND>(sMainWindow), msg, wParam, lParam);
    return TRUE;
}

LRESULT WINAPI SendMessageA(HWND h, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (h && W(h)->mProc)
    {
        return W(h)->mProc(h, msg, wParam, lParam);
    }
    return 0;
}

void WINAPI PostQuitMessage(INT code)
{
    Post(NULL, WM_QUIT, static_cast<WPARAM>(code), 0);
}

BOOL WINAPI ShowWindow(HWND, INT)
{
    return TRUE;
}

BOOL WINAPI UpdateWindow(HWND)
{
    return TRUE;
}

BOOL WINAPI SetWindowPos(HWND h, HWND, INT x, INT y, INT cx, INT cy, UINT flags)
{
    if (h)
    {
        if (!(flags & SWP_NOMOVE))
        {
            W(h)->mX = x;
            W(h)->mY = y;
        }
        if (!(flags & SWP_NOSIZE))
        {
            W(h)->mW = cx;
            W(h)->mH = cy;
        }
    }
    return TRUE;
}

BOOL WINAPI GetClientRect(HWND h, RECT* pRect)
{
    pRect->left = 0;
    pRect->top = 0;
    pRect->right = h ? W(h)->mW : 640;
    pRect->bottom = h ? W(h)->mH : 480;
    return TRUE;
}

BOOL WINAPI GetWindowRect(HWND h, RECT* pRect)
{
    pRect->left = h ? W(h)->mX : 0;
    pRect->top = h ? W(h)->mY : 0;
    pRect->right = pRect->left + (h ? W(h)->mW : 640);
    pRect->bottom = pRect->top + (h ? W(h)->mH : 480);
    return TRUE;
}

LONG WINAPI GetWindowLongA(HWND h, INT index)
{
    if (!h)
    {
        return 0;
    }
    switch (index)
    {
        case GWL_STYLE: return W(h)->mStyle;
        case GWL_EXSTYLE: return W(h)->mExStyle;
        case GWL_USERDATA: return static_cast<LONG>(W(h)->mUserData);
        case GWL_WNDPROC: return static_cast<LONG>(reinterpret_cast<intptr_t>(W(h)->mProc));
        default: return 0;
    }
}

LONG WINAPI SetWindowLongA(HWND h, INT index, LONG value)
{
    if (!h)
    {
        return 0;
    }
    const LONG old = GetWindowLongA(h, index);
    switch (index)
    {
        case GWL_STYLE: W(h)->mStyle = value; break;
        case GWL_EXSTYLE: W(h)->mExStyle = value; break;
        case GWL_USERDATA: W(h)->mUserData = value; break;
        case GWL_WNDPROC: W(h)->mProc = reinterpret_cast<WNDPROC>(static_cast<intptr_t>(value)); break;
        default: break;
    }
    return old;
}

INT WINAPI GetSystemMetrics(INT index)
{
    const SDL_DisplayMode* pMode = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay());
    switch (index)
    {
        case SM_CXSCREEN: return pMode ? pMode->w : 640;
        case SM_CYSCREEN: return pMode ? pMode->h : 480;
        default: return 0;
    }
}

BOOL WINAPI SetForegroundWindow(HWND) { return TRUE; }
HWND WINAPI FindWindowExA(HWND, HWND, LPCSTR, LPCSTR) { return NULL; }
INT WINAPI ShowCursor(BOOL show) { return show ? ++sCursorCount : --sCursorCount; }
HICON WINAPI LoadIconA(HINSTANCE, LPCSTR) { return NULL; }
HCURSOR WINAPI LoadCursorA(HINSTANCE, LPCSTR) { return NULL; }
HDC WINAPI GetDC(HWND) { return reinterpret_cast<HDC>(1); }
INT WINAPI ReleaseDC(HWND, HDC) { return 1; }
INT WINAPI GetDeviceCaps(HDC, INT index) { return index == BITSPIXEL ? 16 : 0; }
UINT_PTR WINAPI SetTimer(HWND, UINT_PTR id, UINT, TIMERPROC) { return id ? id : 1; }
BOOL WINAPI KillTimer(HWND, UINT_PTR) { return TRUE; }
BOOL WINAPI SetWindowTextA(HWND h, LPCSTR text) { if (h) W(h)->mTitle = text ? text : ""; return TRUE; }
INT WINAPI GetWindowTextA(HWND h, LPSTR out, INT size)
{
    if (!h || !out || size <= 0) return 0;
    snprintf(out, static_cast<size_t>(size), "%s", W(h)->mTitle.c_str());
    return static_cast<INT>(strlen(out));
}

INT WINAPI MessageBoxA(HWND, LPCSTR text, LPCSTR caption, UINT)
{
    SDL_Log("MessageBox [%s]: %s", caption ? caption : "", text ? text : "");
    return IDOK;
}

INT_PTR WINAPI DialogBoxParamA(HINSTANCE, LPCSTR, HWND, DLGPROC, LPARAM) { return IDCANCEL; }
BOOL WINAPI EndDialog(HWND, INT_PTR) { return TRUE; }
BOOL WINAPI EnableWindow(HWND, BOOL) { return TRUE; }
HWND WINAPI GetDlgItem(HWND, INT) { return NULL; }
INT WINAPI GetDlgCtrlID(HWND) { return 0; }
UINT WINAPI GetDlgItemTextA(HWND, INT, LPSTR out, INT size) { if (out && size > 0) out[0] = 0; return 0; }
BOOL WINAPI SetDlgItemTextA(HWND, INT, LPCSTR) { return TRUE; }
LRESULT WINAPI SendDlgItemMessageA(HWND, INT, UINT, WPARAM, LPARAM) { return 0; }
HWND WINAPI GetParent(HWND) { return NULL; }

} // extern "C"
