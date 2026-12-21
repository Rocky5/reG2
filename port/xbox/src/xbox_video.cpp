// Original Xbox Direct3D 8 video backend implementing reG2's Vid_* DLL exports
// and port_* video hooks on top of RXDK-SDL3 + XboxD3D8Renderer.
#include "port_platform.hpp"
#include "xbox_d3d8_renderer.hpp"
#include <algorithm>
#include <stdlib.h>
#include <string.h>
#include <vector>

#define VID_EXPORT extern "C"

void port_RegistryTick(); // compat/src/registry.cpp

namespace
{
class XboxVidSystem
{
  public:
    static const u16 kSurfaceKey = 0xF81F;
    static const s32 kWindowedModeId = -2;
    static const u32 kMaxModes = 64;

    XboxVidSystem()
        : mEnumIdx(0), mEnumBpp(0), mSurfaceW(0), mSurfaceH(0),
          mSurfaceGrabbed(false), mSurfaceClean(false), mFrame(0)
    {
        memset(&mHeader, 0, sizeof(mHeader));
        mHeader.mMagic = kGLVideoMagic;
        mHeader.mRenderer = &mRenderer;
        mHeader.mFlipCounter = &mFrame;

        memset(&mDevice, 0, sizeof(mDevice));
        mDevice.field_0_id = 1;
        mDevice.field_4_flags = 1;
        mDevice.field_8_driver_name = const_cast<char*>("xboxd3d8");
        mDevice.field_C_driver_desc = const_cast<char*>("Xbox Direct3D 8");

        static const s32 kModeSizes[][2] = {
            {640, 480}, {720, 480}, {640, 576}, {720, 576}, {800, 600}, {1280, 720}
        };
        mModes.reserve(kMaxModes);
        for (u32 i = 0; i < sizeof(kModeSizes) / sizeof(kModeSizes[0]); i++)
        {
            SDisplayMode m;
            memset(&m, 0, sizeof(m));
            m.field_0_display_mode_idx = i + 1;
            m.field_4_deviceId = 1;
            m.field_8_width = kModeSizes[i][0];
            m.field_C_height = kModeSizes[i][1];
            m.field_10_pitch = kModeSizes[i][0] * 2;
            m.field_14_rgb_bit_count = 16;
            mModes.push_back(m);
        }
        for (size_t i = 0; i + 1 < mModes.size(); i++)
        {
            mModes[i].field_38_pnext = &mModes[i + 1];
        }
    }

    ~XboxVidSystem()
    {
        mRenderer.Shutdown();
    }

    static XboxVidSystem* FromVideo(SVideo* pVideo)
    {
        GLVideoHeader* pHeader = reinterpret_cast<GLVideoHeader*>(pVideo);
        if (!pHeader || pHeader->mMagic != kGLVideoMagic)
        {
            return NULL;
        }
        return reinterpret_cast<XboxVidSystem*>(pHeader);
    }

    SVideo* Video() { return &mHeader.mVideo; }
    XboxD3D8Renderer& Renderer() { return mRenderer; }

    void Init(void* hInstance, u16 flags, void* pVidFuncs)
    {
        SVideo& v = mHeader.mVideo;
        v.field_0 = 1;
        v.field_4_flags = (flags & 0x40) | 0x200;
        v.field_7C_self_dll_handle = hInstance;
        v.field_84_from_initDLL = pVidFuncs;
        v.field_14_display_mode_count_2_q = 1;
        v.field_18_num_guids = 1;
        v.field_1C_num_display_modes = static_cast<u32>(mModes.size());
        v.field_24_head_ptr = &mModes[0];
        v.field_28_display_mode_array = &mModes[0];
        v.field_2C_device_info_head_ptr = &mDevice;
        v.field_30_device_info_last = &mDevice;
        v.field_34_active_device_id = 1;
        // RGB565 bit layout (read by Bink / software surface writers)
        v.field_5C = 5;
        v.field_60_g = 5;
        v.field_64_r = 6;
        v.field_68_b = 11;
        v.field_6C = 5;
        v.field_70 = 0;
        v.field_10_found_rgb_bit_count = 16;
    }

    s32 CheckMode(s32 width, s32 height, s32 bpp)
    {
        for (size_t i = 0; i < mModes.size(); i++)
        {
            if (static_cast<s32>(mModes[i].field_8_width) == width &&
                static_cast<s32>(mModes[i].field_C_height) == height &&
                (bpp == 0 || static_cast<s32>(mModes[i].field_14_rgb_bit_count) == bpp))
            {
                return static_cast<s32>(mModes[i].field_0_display_mode_idx);
            }
        }
        if (width < 320 || height < 240 || width > 1920 || height > 1080 || mModes.size() >= kMaxModes)
        {
            return 0;
        }
        SDisplayMode m;
        memset(&m, 0, sizeof(m));
        m.field_0_display_mode_idx = static_cast<u32>(mModes.size() + 1);
        m.field_4_deviceId = 1;
        m.field_8_width = static_cast<u32>(width);
        m.field_C_height = static_cast<u32>(height);
        m.field_10_pitch = static_cast<u32>(width * 2);
        m.field_14_rgb_bit_count = 16;
        mModes.push_back(m);
        mModes[mModes.size() - 2].field_38_pnext = &mModes.back();
        mHeader.mVideo.field_1C_num_display_modes = static_cast<u32>(mModes.size());
        return static_cast<s32>(m.field_0_display_mode_idx);
    }

    SDisplayMode* FindMode(s32 modeId)
    {
        for (size_t i = 0; i < mModes.size(); i++)
        {
            if (static_cast<s32>(mModes[i].field_0_display_mode_idx) == modeId)
            {
                return &mModes[i];
            }
        }
        return NULL;
    }

    s32 FindFirstMode(s32 bppFilter)
    {
        mEnumIdx = 0;
        mEnumBpp = bppFilter;
        return FindNextMode();
    }

    s32 FindNextMode()
    {
        while (mEnumIdx < static_cast<s32>(mModes.size()))
        {
            SDisplayMode& m = mModes[mEnumIdx++];
            if (mEnumBpp == 0 || static_cast<s32>(m.field_14_rgb_bit_count) == mEnumBpp)
            {
                mHeader.mVideo.field_3C_current_enum_ptr = &m;
                mHeader.mVideo.field_8_found_width = m.field_8_width;
                mHeader.mVideo.field_C_found_height = m.field_C_height;
                mHeader.mVideo.field_10_found_rgb_bit_count = m.field_14_rgb_bit_count;
                return static_cast<s32>(m.field_0_display_mode_idx);
            }
        }
        return 0;
    }

    SDevice* FindDevice(s32) { return &mDevice; }

    void SetMode(s32 modeId, s32 width, s32 height)
    {
        mRenderer.ReleaseForMode();
        SVideo& v = mHeader.mVideo;
        v.field_40_full_screen = modeId;
        v.field_80_active_mode_q = modeId;
        v.field_48_rect_right = static_cast<u32>(width);
        v.field_4C_rect_bottom = static_cast<u32>(height);
        mRenderer.SetLogicalSize(width, height);
        ResizeSurface(width, height);
    }

    void ResizeSurface(s32 width, s32 height)
    {
        mSurfaceW = width;
        mSurfaceH = height;
        std::vector<u16>().swap(mSurface); // assign alone keeps a 720p game's 1.8 MB in the menus
        mSurface.assign(static_cast<size_t>(width) * static_cast<size_t>(height), kSurfaceKey);
        mHeader.mVideo.field_50_surface_pixels_ptr = &mSurface[0];
        mHeader.mVideo.field_54_surface_pixels_pitch = static_cast<u32>(width * 2);
        mSurfaceClean = true;
    }

    void GetSurface()
    {
        SVideo& v = mHeader.mVideo;
        if (mSurface.empty())
        {
            return;
        }
        if (!mSurfaceGrabbed)
        {
            if (!mSurfaceClean)
            {
                std::fill(mSurface.begin(), mSurface.end(), kSurfaceKey);
                mSurfaceClean = true;
            }
            mSurfaceGrabbed = true;
        }
        v.field_50_surface_pixels_ptr = &mSurface[0];
        v.field_54_surface_pixels_pitch = static_cast<u32>(mSurfaceW * 2);
        v.field_4_flags |= 2;
    }

    void FreeSurface()
    {
        mHeader.mVideo.field_4_flags &= ~2u;
    }

    void Flip(bool scanSurface)
    {
        if (!mRenderer.HasDevice())
        {
            return;
        }
        mFrame++;
        if (mSurfaceGrabbed && scanSurface && !mSurface.empty())
        {
            const u32 key2 = kSurfaceKey | (static_cast<u32>(kSurfaceKey) << 16);
            const u32* p = reinterpret_cast<const u32*>(&mSurface[0]);
            const size_t n = mSurface.size() / 2;
            size_t i = 0;
            while (i < n && p[i] == key2)
            {
                i++;
            }
            const bool dirty = (i < n);
            mSurfaceClean = !dirty;
            if (dirty)
            {
                mRenderer.CompositeSurface(&mSurface[0], mSurfaceW * 2, mSurfaceW, mSurfaceH, kSurfaceKey);
            }
        }
        mSurfaceGrabbed = false;
        mRenderer.Present();
    }

    void ShowImage(const u8* pRgba, s32 width, s32 height)
    {
        if (!mRenderer.HasDevice())
        {
            return;
        }
        mFrame++;
        mRenderer.PresentImage(pRgba, width, height);
    }

    void Represent()
    {
        if (!mRenderer.HasDevice())
        {
            return;
        }
        mRenderer.Present();
    }

    void Clear(u8 r, u8 g, u8 b, s32 left, s32 top, s32 right, s32 bottom)
    {
        mRenderer.Clear(r, g, b, left, top, right, bottom);
    }

    s32 SetGamma(f32 r, f32 g, f32 b)
    {
        mRenderer.SetGamma(r, g, b);
        return 0;
    }

  private:
    GLVideoHeader mHeader; // MUST remain first so FromVideo() cast is valid
    XboxD3D8Renderer mRenderer;
    SDevice mDevice;
    std::vector<SDisplayMode> mModes;
    s32 mEnumIdx;
    s32 mEnumBpp;
    std::vector<u16> mSurface;
    s32 mSurfaceW;
    s32 mSurfaceH;
    bool mSurfaceGrabbed;
    bool mSurfaceClean;
    u32 mFrame;
};

XboxVidSystem* Sys(SVideo* pVideo)
{
    return XboxVidSystem::FromVideo(pVideo);
}

void* sVidFuncs;
XboxVidSystem* sVidSystem;
RenderOptions sGameOptions;
bool sHasGameOptions;
unsigned sTestFrame;
bool sGameFlip;

void LogFirstFrames()
{
    static bool sPresented, sFrontend, sGame;
    if (!sPresented)
    {
        sPresented = true;
        SDL_Log("First frame presented");
    }
    if (!sFrontend && port_FrontendActive())
    {
        sFrontend = true;
        SDL_Log("First frontend frame presented");
    }
    if (!sGame && port_GameRunning())
    {
        sGame = true;
        MEMORYSTATUS ms = {};
        ms.dwLength = sizeof(ms);
        GlobalMemoryStatus(&ms);
        SDL_Log("First game frame presented (RAM free: %lu / %lu MB)",
                static_cast<unsigned long>(ms.dwAvailPhys / (1024 * 1024)),
                static_cast<unsigned long>(ms.dwTotalPhys / (1024 * 1024)));
    }
}

DWORD ScreenGet(const char* name, DWORD def)
{
    HKEY hKey;
    DWORD value = def;
    DWORD size = sizeof(value);
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\DMA Design Ltd\\GTA2\\Screen", 0, KEY_ALL_ACCESS, &hKey) == ERROR_SUCCESS)
    {
        if (RegQueryValueExA(hKey, name, NULL, NULL, reinterpret_cast<BYTE*>(&value), &size) != ERROR_SUCCESS)
        {
            value = def;
        }
        RegCloseKey(hKey);
    }
    return value;
}

void ScreenSet(const char* name, DWORD value)
{
    HKEY hKey;
    if (RegCreateKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\DMA Design Ltd\\GTA2\\Screen", 0, NULL, 0, KEY_ALL_ACCESS, NULL, &hKey, NULL) == ERROR_SUCCESS)
    {
        RegSetValueExA(hKey, name, 0, REG_DWORD, reinterpret_cast<const BYTE*>(&value), sizeof(value));
        RegCloseKey(hKey);
    }
}

struct FullscreenMode
{
    SDL_DisplayMode mMode;
    int mCentiHz;
};

int CentiHz(const SDL_DisplayMode& mode)
{
    return static_cast<int>(mode.refresh_rate * 100.0f + 0.5f);
}

std::vector<FullscreenMode> FullscreenModes()
{
    std::vector<FullscreenMode> modes(1);
    modes[0].mMode = SDL_DisplayMode();
    modes[0].mCentiHz = 0;
    if (const SDL_DisplayMode* pDesktop = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay()))
    {
        modes[0].mMode = *pDesktop;
        modes[0].mCentiHz = CentiHz(*pDesktop);
    }
    int count = 0;
    SDL_DisplayMode** ppModes = SDL_GetFullscreenDisplayModes(SDL_GetPrimaryDisplay(), &count);
    for (int i = 0; ppModes && i < count; i++)
    {
        // Cap Xbox backbuffer choices at 720p so we stay well within 64 MB RAM.
        if (ppModes[i]->w > 1280 || ppModes[i]->h > 720)
        {
            continue;
        }
        const FullscreenMode mode = {*ppModes[i], CentiHz(*ppModes[i])};
        bool known = false;
        for (size_t j = 0; j < modes.size(); j++) // the default mode too: it is one of the list's
        {
            known = known || (modes[j].mMode.w == mode.mMode.w && modes[j].mMode.h == mode.mMode.h &&
                              (modes[j].mCentiHz + 50) / 100 == (mode.mCentiHz + 50) / 100);
        }
        if (!known)
        {
            modes.push_back(mode);
        }
    }
    SDL_free(ppModes);
    return modes;
}

// ASPECT RATIO (port/src/settings.cpp): the size of the largest picture in that shape on the TV, black bars around it.
// Drawn at no less than the game's 640x480: at 480 lines, 16:9 is 852x480 scaled to the 360 lines it has.
bool FitAspect(int* pW, int* pH)
{
    static const float kRatios[] = {4.0f / 3, 16.0f / 10, 16.0f / 9, 21.0f / 9};
    const DWORD index = ScreenGet("port_aspect_ratio", 0);
    if (index == 0 || *pW <= 0 || *pH <= 0)
    {
        return false;
    }
    const float ratio = kRatios[(index > 4 ? 4 : index) - 1];
    const float h = std::max(480.0f, std::min(1.0f, XboxD3D8Renderer::ScreenShape(*pW, *pH) / ratio) * *pH);
    *pW = static_cast<int>(h * ratio + 0.5f) & ~1;
    *pH = static_cast<int>(h + 0.5f);
    return true;
}

void GameSize(int screenW, int screenH, int* pW, int* pH)
{
    FitAspect(&screenW, &screenH);
    *pW = screenW < 640 ? 640 : screenW & ~1;
    *pH = screenH < 480 ? 480 : screenH;
}
} // namespace

void port_FreeAllTextures(); // port/renderer/gbh_api.cpp

// For gbh_api.cpp's TrimTextures.
u32 port_XboxFreeKb()
{
    MEMORYSTATUS ms = {};
    ms.dwLength = sizeof(ms);
    GlobalMemoryStatus(&ms);
    return static_cast<u32>(ms.dwAvailPhys / 1024);
}

void port_XboxTexturesTrimmed(u32 count, u32 beforeKb, u32 afterKb)
{
    static u32 sLogged;
    if (count && sLogged < 20) // the log is a file on the hard disk
    {
        sLogged++;
        SDL_Log("Memory: %u textures freed, RAM free %u -> %u KB", count, beforeKb, afterKb);
    }
}

void port_SetRenderOptions(bool trueColour, int bloomTenths, bool perPixelLighting, int textureFilter, int msaa, bool softShadows)
{
    sGameOptions = RenderOptions();
    sGameOptions.mTrueColour = trueColour;
    sGameOptions.mBloom = bloomTenths / 10.0f;
    sGameOptions.mPerPixelLighting = perPixelLighting;
    sGameOptions.mTextureFilter = textureFilter;
    sGameOptions.mMsaa = msaa;
    sGameOptions.mSoftShadows = softShadows;
    sHasGameOptions = true;
    if (sVidSystem)
    {
        sVidSystem->Renderer().SetOptions(sGameOptions);
    }
}

bool port_SoftShadows()
{
    return false;
}

int port_MaxMsaaSamples()
{
    return 1;
}

void port_RecoverGLContext()
{
}

unsigned port_FrameCount()
{
    return sTestFrame;
}

void port_CountGameStep()
{
    sTestFrame++;
}

// Where the menu's page is drawn on a wide screen (gbh_BlitImage): XboxD3D8Renderer::PlaceMenu. In the middle with
// ASPECT RATIO at 4:3.
float port_XboxPlaceMenu(bool left, bool wide)
{
    if (!sVidSystem)
    {
        return 0.0f;
    }
    if (ScreenGet("port_aspect_ratio", 0) == 1)
    {
        left = wide = false;
    }
    return sVidSystem->Renderer().PlaceMenu(left, wide);
}

// The pause menu's textures sharp on the 720p game screen (XboxD3D8Renderer::SetDoubleUploads): while it draws.
void port_XboxMenuTextures(bool menu)
{
    if (sVidSystem)
    {
        sVidSystem->Renderer().SetDoubleUploads(menu);
    }
}

void port_SetGameFlip(bool gameFlip)
{
    sGameFlip = gameFlip;
}

unsigned long long port_NowNs()
{
    return static_cast<unsigned long long>(SDL_GetTicksNS() * port_ClockSpeed());
}

void port_DelayNs(unsigned long long ns)
{
    SDL_DelayPrecise(static_cast<Uint64>(ns / port_ClockSpeed()));
}

unsigned long long port_SwapRefreshNs()
{
    if (!sVidSystem || !sVidSystem->Renderer().Vsync())
    {
        return 0;
    }
    const SDL_DisplayMode* pMode = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay());
    const float hz = (pMode && pMode->refresh_rate > 0.0f) ? pMode->refresh_rate : 60.0f;
    return static_cast<unsigned long long>(1e9 / hz + 0.5);
}

void port_PresentAgain()
{
    if (sVidSystem)
    {
        sVidSystem->Represent();
    }
}

void port_PresentContent(unsigned long long)
{
}

void port_FrameSize(int* pW, int* pH)
{
    if (sVidSystem)
    {
        *pW = sVidSystem->Renderer().LogicalWidth();
        *pH = sVidSystem->Renderer().LogicalHeight();
    }
}

float port_PixelScale()
{
    const int height = sVidSystem ? sVidSystem->Renderer().LogicalHeight() : 0;
    return height > 0 ? static_cast<float>(sVidSystem->Renderer().TargetHeight()) / height : 1.0f;
}

int port_SetFrameWidth(bool wide)
{
    int w = 640;
    if (wide && sVidSystem)
    {
        int sw = sVidSystem->Renderer().TargetWidth();
        int sh = sVidSystem->Renderer().TargetHeight();
        FitAspect(&sw, &sh);
        if (sh > 0 && sw * 480 / sh > 640)
        {
            w = (sw * 480 / sh) & ~1;
        }
    }
    if (sVidSystem && sVidSystem->Renderer().LogicalWidth() != w)
    {
        sVidSystem->Renderer().SetLogicalSize(w, 480);
    }
    return w;
}

void port_ShowMovieFrame(const unsigned char* pRgba, int width, int height)
{
    if (!sVidSystem)
    {
        return;
    }
    sTestFrame++;
    sVidSystem->ShowImage(pRgba, width, height);
    LogFirstFrames();
}

void port_GetWindowSize(int* pW, int* pH)
{
    const SDL_DisplayMode* pMode = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay());
    *pW = pMode ? pMode->w : 640;
    *pH = pMode ? pMode->h : 480;
}

void port_SaveWindowSize(int, int)
{
}

int port_FullscreenModeCount()
{
    return static_cast<int>(FullscreenModes().size());
}

int port_FullscreenModeIndex()
{
    const int w = static_cast<int>(ScreenGet("port_fullscreen_width", 0));
    const int h = static_cast<int>(ScreenGet("port_fullscreen_height", 0));
    const int centiHz = static_cast<int>(ScreenGet("port_fullscreen_centihz", 0));
    const std::vector<FullscreenMode> modes = FullscreenModes();
    for (size_t i = 1; i < modes.size(); i++)
    {
        if (modes[i].mMode.w == w && modes[i].mMode.h == h && modes[i].mCentiHz == centiHz)
        {
            return static_cast<int>(i);
        }
    }
    return 0;
}

void port_FullscreenModeSize(int index, int* pW, int* pH, int* pCentiHz)
{
    const std::vector<FullscreenMode> modes = FullscreenModes();
    const FullscreenMode& mode = modes[index > 0 && index < static_cast<int>(modes.size()) ? index : 0];
    *pW = mode.mMode.w;
    *pH = mode.mMode.h;
    *pCentiHz = mode.mCentiHz;
}

void port_SetFullscreenModeIndex(int index)
{
    int w = 0, h = 0, centiHz = 0;
    if (index > 0)
    {
        port_FullscreenModeSize(index, &w, &h, &centiHz);
    }
    ScreenSet("port_fullscreen_width", static_cast<DWORD>(w));
    ScreenSet("port_fullscreen_height", static_cast<DWORD>(h));
    ScreenSet("port_fullscreen_centihz", static_cast<DWORD>(centiHz));
    port_UpdateGameResolution();
}

const SDL_DisplayMode* port_FullscreenMode()
{
    static SDL_DisplayMode sMode;
    const int index = port_FullscreenModeIndex();
    if (!index)
    {
        return NULL;
    }
    sMode = FullscreenModes()[index].mMode;
    return &sMode;
}

void port_ApplyVsync()
{
    if (sVidSystem)
    {
        sVidSystem->Renderer().SetVsync(true); // always, as the device presents
    }
}

void port_UpdateGameResolution()
{
    int w = 640, h = 480;
    const SDL_DisplayMode* pMode = port_FullscreenMode();
    if (!pMode)
    {
        pMode = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay());
    }
    if (pMode)
    {
        GameSize(pMode->w, pMode->h, &w, &h);
    }
    ScreenSet("full_width", static_cast<DWORD>(w));
    ScreenSet("full_height", static_cast<DWORD>(h));
    ScreenSet("window_width", static_cast<DWORD>(w));
    ScreenSet("window_height", static_cast<DWORD>(h));
}

VID_EXPORT SVidVersion* GTA2_CC Vid_GetVersion()
{
    static SVidVersion version = {0x3FE7AE14, "Xbox Direct3D 8 video"};
    return &version;
}

VID_EXPORT s32 GTA2_CC Vid_InitDLL(void*, void* pFuncs)
{
    sVidFuncs = pFuncs;
    return 0;
}

VID_EXPORT SVideo* GTA2_CC Vid_Init_SYS(void* hInstance, u16 flags)
{
    XboxVidSystem* pSys = new XboxVidSystem();
    pSys->Init(hInstance, flags, sVidFuncs);
    sVidSystem = pSys;
    if (sHasGameOptions)
    {
        pSys->Renderer().SetOptions(sGameOptions);
    }
    return pSys->Video();
}

VID_EXPORT s32 GTA2_CC Vid_CheckMode(SVideo* pVideo, s32 width, s32 height, s32 bpp)
{
    XboxVidSystem* pSys = Sys(pVideo);
    return pSys ? pSys->CheckMode(width, height, bpp) : 0;
}

VID_EXPORT SDisplayMode* GTA2_CC Vid_FindMode(SVideo* pVideo, s32 modeId)
{
    XboxVidSystem* pSys = Sys(pVideo);
    return pSys ? pSys->FindMode(modeId) : NULL;
}

VID_EXPORT s32 GTA2_CC Vid_FindFirstMode(SVideo* pVideo, s32 bpp)
{
    XboxVidSystem* pSys = Sys(pVideo);
    return pSys ? pSys->FindFirstMode(bpp) : 0;
}

VID_EXPORT s32 GTA2_CC Vid_FindNextMode(SVideo* pVideo)
{
    XboxVidSystem* pSys = Sys(pVideo);
    return pSys ? pSys->FindNextMode() : 0;
}

VID_EXPORT SDevice* GTA2_CC Vid_FindDevice(SVideo* pVideo, s32 deviceId)
{
    XboxVidSystem* pSys = Sys(pVideo);
    return pSys ? pSys->FindDevice(deviceId) : NULL;
}

VID_EXPORT s32 GTA2_CC Vid_SetDevice(SVideo*, s32)
{
    return 0;
}

VID_EXPORT void GTA2_CC Vid_CloseScreen(SVideo*)
{
}

VID_EXPORT s32 GTA2_CC Vid_SetMode(SVideo* pVideo, HWND hWnd, s32 modeId)
{
    XboxVidSystem* pSys = Sys(pVideo);
    SDL_Window* pWindow = port_GetSDLWindow(hWnd);
    if (!pSys || !pWindow)
    {
        SDL_Log("Vid_SetMode %d: no %s", modeId, pSys ? "window" : "video system");
        return 1;
    }

    s32 w = 640;
    s32 h = 480;
    if (modeId == XboxVidSystem::kWindowedModeId)
    {
        RECT rc;
        GetClientRect(hWnd, &rc);
        w = rc.right - rc.left;
        h = rc.bottom - rc.top;
    }
    else
    {
        SDisplayMode* pMode = pSys->FindMode(modeId);
        if (!pMode)
        {
            SDL_Log("Vid_SetMode %d: no such mode", modeId);
            return 1;
        }
        w = static_cast<s32>(pMode->field_8_width);
        h = static_cast<s32>(pMode->field_C_height);
    }
    if (w <= 0 || h <= 0)
    {
        w = 640;
        h = 480;
    }

    pSys->Renderer().ReleaseForMode();
    port_FreeAllTextures();
    port_SetFullscreen(hWnd, true);
    pVideo->field_4C0_hwnd = hWnd;

    if (!pSys->Renderer().HasDevice())
    {
        IDirect3DDevice8* pDevice = static_cast<IDirect3DDevice8*>(
            SDL_GetPointerProperty(SDL_GetWindowProperties(pWindow), SDL_PROP_WINDOW_XBOXOG_D3DDEVICE_POINTER, NULL));
        if (!pDevice || !pSys->Renderer().AttachDevice(pDevice))
        {
            SDL_Log("Xbox Direct3D 8 device not available on SDL window");
            return 1;
        }
        port_ApplyVsync();
    }

    pSys->Renderer().SetKeepShape(ScreenGet("port_aspect_ratio", 0) != 0);
    pSys->SetMode(modeId, w, h);
    SDL_Log("Vid_SetMode %d: %dx%d (screen %dx%d), RAM free %u KB", modeId, w, h,
            pSys->Renderer().TargetWidth(), pSys->Renderer().TargetHeight(), port_XboxFreeKb());
    return 0;
}

VID_EXPORT void GTA2_CC Vid_FlipBuffers(SVideo* pVideo)
{
    if (!sGameFlip)
    {
        sTestFrame++;
    }
    XboxVidSystem* pSys = Sys(pVideo);
    if (pSys)
    {
        pSys->Flip(!port_GameRunning());
        LogFirstFrames();
    }
    port_MouseEndFrame();
    port_RegistryTick();
}

VID_EXPORT void GTA2_CC Vid_ReleaseSurface(SVideo*)
{
}

VID_EXPORT void GTA2_CC Vid_GrabSurface(SVideo*)
{
}

VID_EXPORT void GTA2_CC Vid_ShutDown_SYS(SVideo* pVideo)
{
    XboxVidSystem* pSys = Sys(pVideo);
    if (pSys == sVidSystem)
    {
        sVidSystem = NULL;
    }
    delete pSys;
}

VID_EXPORT s32 GTA2_CC Vid_EnableWrites(SVideo* pVideo)
{
    if (XboxVidSystem* pSys = Sys(pVideo))
    {
        pSys->GetSurface();
    }
    return 0;
}

VID_EXPORT s32 GTA2_CC Vid_DisableWrites(SVideo* pVideo)
{
    if (XboxVidSystem* pSys = Sys(pVideo))
    {
        pSys->FreeSurface();
    }
    return 0;
}

VID_EXPORT s32 GTA2_CC Vid_GetSurface(SVideo* pVideo)
{
    if (XboxVidSystem* pSys = Sys(pVideo))
    {
        pSys->GetSurface();
    }
    return 0;
}

VID_EXPORT s32 GTA2_CC Vid_FreeSurface(SVideo* pVideo)
{
    if (XboxVidSystem* pSys = Sys(pVideo))
    {
        pSys->FreeSurface();
    }
    return 0;
}

VID_EXPORT s32 GTA2_CC Vid_ClearScreen(SVideo* pVideo, u8 r, u8 g, u8 b, s32 left, s32 top, s32 right, s32 bottom)
{
    if (XboxVidSystem* pSys = Sys(pVideo))
    {
        pSys->Clear(r, g, b, left, top, right, bottom);
    }
    return 0;
}

VID_EXPORT s32 GTA2_CC Vid_SetGamma(SVideo* pVideo, f32 r, f32 g, f32 b)
{
    XboxVidSystem* pSys = Sys(pVideo);
    return pSys ? pSys->SetGamma(r, g, b) : 0;
}

VID_EXPORT s32 GTA2_CC Vid_WindowProc(SVideo*, HWND, DWORD, WPARAM, LPARAM)
{
    return 0;
}

namespace
{
#define VID_ENTRY(name) {#name, reinterpret_cast<void*>(&name)}
const PortExport kVidExports[] = {
    VID_ENTRY(Vid_GetVersion),
    VID_ENTRY(Vid_InitDLL),
    VID_ENTRY(Vid_Init_SYS),
    VID_ENTRY(Vid_CheckMode),
    VID_ENTRY(Vid_FindMode),
    VID_ENTRY(Vid_FindFirstMode),
    VID_ENTRY(Vid_FindNextMode),
    VID_ENTRY(Vid_FindDevice),
    VID_ENTRY(Vid_SetDevice),
    VID_ENTRY(Vid_CloseScreen),
    VID_ENTRY(Vid_SetMode),
    VID_ENTRY(Vid_FlipBuffers),
    VID_ENTRY(Vid_ReleaseSurface),
    VID_ENTRY(Vid_GrabSurface),
    VID_ENTRY(Vid_ShutDown_SYS),
    VID_ENTRY(Vid_EnableWrites),
    VID_ENTRY(Vid_DisableWrites),
    VID_ENTRY(Vid_GetSurface),
    VID_ENTRY(Vid_FreeSurface),
    VID_ENTRY(Vid_ClearScreen),
    VID_ENTRY(Vid_SetGamma),
    VID_ENTRY(Vid_WindowProc),
};
} // namespace

void port_RegisterRenderer()
{
    const int vidCount = sizeof(kVidExports) / sizeof(kVidExports[0]);
    for (const char* name : {"dmavideo.dll", "glvideo.dll"})
    {
        port_RegisterDll(name, kVidExports, vidCount);
    }
    for (const char* name : {"d3ddll.dll", "glrender.dll"})
    {
        port_RegisterDll(name, kGbhExports, kGbhExportCount);
    }
}
