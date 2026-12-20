#include "xbox_d3d8_renderer.hpp"
#include <algorithm>
#include <math.h>
#include <string.h>

extern volatile unsigned gXboxPresents; // xbox_crash.cpp: a game that stops presenting hangs

namespace
{
inline bool IsPowerOfTwo(s32 n)
{
    return n > 0 && (n & (n - 1)) == 0;
}

inline D3DCOLOR RgbaToD3D(u32 rgba)
{
    // RVertex::rgba is bytes R, G, B, A in memory (0xAABBGGRR).
    // D3DCOLOR is 0xAARRGGBB.
    return (rgba & 0xFF00FF00u) | ((rgba & 0x00FF0000u) >> 16) | ((rgba & 0x000000FFu) << 16);
}

inline u16 RgbaToRgb565(u32 c)
{
    const u32 r = (c) & 0xFFu;
    const u32 g = (c >> 8) & 0xFFu;
    const u32 b = (c >> 16) & 0xFFu;
    return static_cast<u16>(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}

inline u16 RgbaToArgb1555(u32 c)
{
    const u32 r = (c) & 0xFFu;
    const u32 g = (c >> 8) & 0xFFu;
    const u32 b = (c >> 16) & 0xFFu;
    const u32 a = (c >> 24) & 0xFFu;
    return static_cast<u16>(((a >= 128u) ? 0x8000u : 0u) | ((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3));
}

inline u16 RgbaToArgb4444(u32 c)
{
    const u32 r = (c) & 0xFFu;
    const u32 g = (c >> 8) & 0xFFu;
    const u32 b = (c >> 16) & 0xFFu;
    const u32 a = (c >> 24) & 0xFFu;
    return static_cast<u16>(((a >> 4) << 12) | ((r >> 4) << 8) | ((g >> 4) << 4) | (b >> 4));
}

inline u16 Rgb565ToArgb1555Keyed(u16 px, u16 key)
{
    if (px == key)
    {
        return 0;
    }
    const u16 r5 = (px >> 11) & 0x1Fu;
    const u16 g5 = (px >> 6) & 0x1Fu;
    const u16 b5 = px & 0x1Fu;
    return static_cast<u16>(0x8000u | (r5 << 10) | (g5 << 5) | b5);
}
} // namespace

XboxD3D8Renderer::XboxD3D8Renderer()
    : mDevice(NULL), mScreenW(640), mScreenH(480), mLogicalW(640), mLogicalH(480),
      mInFrame(false), mSceneBegun(false), mVsync(true),
      mStateValid(false), mBoundTex(NULL), mBoundState(0),
      mClipActive(false), mClipL(0), mClipT(0), mClipR(0), mClipB(0),
      mDrawCalls(0),
      mSurfaceTex(NULL), mSurfaceTexW(0), mSurfaceTexH(0),
      mMovieTex(NULL), mMovieTexW(0), mMovieTexH(0)
{
    mBatch.reserve(kMaxBatchVerts);
}

XboxD3D8Renderer::~XboxD3D8Renderer()
{
    Shutdown();
}

void XboxD3D8Renderer::UpdateScreenSizeFromDevice()
{
    if (!mDevice)
    {
        return;
    }
    IDirect3DSurface8* pBack = NULL;
    if (SUCCEEDED(mDevice->GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &pBack)) && pBack)
    {
        D3DSURFACE_DESC desc;
        if (SUCCEEDED(pBack->GetDesc(&desc)))
        {
            mScreenW = static_cast<s32>(desc.Width);
            mScreenH = static_cast<s32>(desc.Height);
        }
        pBack->Release();
    }
}

bool XboxD3D8Renderer::AttachDevice(IDirect3DDevice8* pDevice)
{
    if (!pDevice)
    {
        return false;
    }
    mDevice = pDevice;
    UpdateScreenSizeFromDevice();

    // Baseline 2D/pre-transformed fixed-function pipeline states.
    mDevice->SetRenderState(D3DRS_LIGHTING, FALSE);
    mDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    mDevice->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
    mDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    mDevice->SetRenderState(D3DRS_FOGENABLE, FALSE);
    mDevice->SetRenderState(D3DRS_STENCILENABLE, FALSE);
    mDevice->SetRenderState(D3DRS_SPECULARENABLE, FALSE);
    mDevice->SetRenderState(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
    mDevice->SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL);
    mDevice->SetRenderState(D3DRS_ALPHAREF, 128);
    mDevice->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);

    mDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    mDevice->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    mDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    mDevice->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    mDevice->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    mDevice->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    mDevice->SetTextureStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    mDevice->SetTextureStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);

    mDevice->SetVertexShader(kFvf);
    mStateValid = false;
    return true;
}

void XboxD3D8Renderer::ReleaseTempTextures()
{
    if (mSurfaceTex)
    {
        mSurfaceTex->Release();
        mSurfaceTex = NULL;
        mSurfaceTexW = mSurfaceTexH = 0;
    }
    if (mMovieTex)
    {
        mMovieTex->Release();
        mMovieTex = NULL;
        mMovieTexW = mMovieTexH = 0;
    }
}

void XboxD3D8Renderer::Shutdown()
{
    if (mDevice)
    {
        Flush();
        if (mSceneBegun)
        {
            mDevice->EndScene();
            mSceneBegun = false;
        }
        mDevice->SetTexture(0, NULL);
        ReleaseTempTextures();
        // Device is owned by RXDK-SDL3's window; do not release mDevice here.
        mDevice = NULL;
    }
    mInFrame = false;
    mStateValid = false;
}

void XboxD3D8Renderer::SetLogicalSize(s32 width, s32 height)
{
    if (width > 0 && height > 0 && (width != mLogicalW || height != mLogicalH))
    {
        Flush();
        mLogicalW = width;
        mLogicalH = height;
        ApplyClipRect();
    }
}

void XboxD3D8Renderer::SetKeepShape(bool keep)
{
    if (keep != mKeepShape)
    {
        Flush();
        mKeepShape = keep;
        ApplyClipRect();
    }
}

f32 XboxD3D8Renderer::ScreenShape(s32 width, s32 height)
{
    static const bool sWide = (XGetVideoFlags() & XC_VIDEO_FLAGS_WIDESCREEN) != 0;
    const f32 pixels = static_cast<f32>(width) / static_cast<f32>(height);
    return pixels > 1.6f ? pixels : (sWide ? 16.0f / 9.0f : 4.0f / 3.0f);
}

void XboxD3D8Renderer::SetOptions(const RenderOptions& options)
{
    mOptions = options;
    // Fixed-function D3D8 path: keep enhanced shader-only effects off so gbh_api
    // uses classic vertex lighting and classic sprite shadows.
    mOptions.mPerPixelLighting = false;
    mOptions.mBloom = 0.0f;
    mOptions.mSoftShadows = false;
    mOptions.mMsaa = 0;
    if (mOptions.mTextureFilter != 3)
    {
        // Treat bilinear / trilinear / anisotropic / sharp-bilinear as linear on D3D8.
        mOptions.mTextureFilter = 0;
    }
    mStateValid = false;
}

RTexture* XboxD3D8Renderer::CreateTexture()
{
    return new RTexture();
}

void XboxD3D8Renderer::UploadTexture(RTexture* pTex, s32 width, s32 height, const u32* pRgba, RMipmaps mipmaps)
{
    (void)mipmaps;
    if (!pTex || !mDevice || !pRgba || width <= 0 || height <= 0)
    {
        return;
    }

    // Wait if this texture is currently queued in our batch.
    if (pTex == mBoundTex)
    {
        Flush();
        mDevice->SetTexture(0, NULL);
        mBoundTex = NULL;
        mStateValid = false;
    }

    // Each texel as 2x2 (SetDoubleUploads).
    std::vector<u32> doubled;
    const bool smooth = mDoubleUploads && width <= 512 && height <= 512;
    if (smooth)
    {
        doubled.resize(static_cast<size_t>(width) * height * 4);
        for (s32 y = 0; y < height * 2; y++)
        {
            const u32* pSrc = pRgba + static_cast<size_t>(y / 2) * width;
            u32* pDst = &doubled[static_cast<size_t>(y) * width * 2];
            for (s32 x = 0; x < width * 2; x++)
            {
                pDst[x] = pSrc[x / 2];
            }
        }
        width *= 2;
        height *= 2;
        // Smoothed, a clear texel's colour shows at the edges of those beside it: theirs instead (the PC's smooth
        // magnification mixes the visible texels only).
        std::vector<u32> edged(doubled);
        for (s32 y = 0; y < height; y++)
        {
            for (s32 x = 0; x < width; x++)
            {
                u32& c = edged[static_cast<size_t>(y) * width + x];
                if (c >> 24)
                {
                    continue;
                }
                static const s32 kNear[8][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-1, -1}, {1, -1}, {-1, 1}, {1, 1}};
                for (const auto& d : kNear)
                {
                    const s32 nx = x + d[0], ny = y + d[1];
                    if (nx < 0 || ny < 0 || nx >= width || ny >= height)
                    {
                        continue;
                    }
                    const u32 n = doubled[static_cast<size_t>(ny) * width + nx];
                    if (n >> 24)
                    {
                        c = n & 0x00FFFFFFu;
                        break;
                    }
                }
            }
        }
        doubled.swap(edged);
        pRgba = doubled.data();
    }
    pTex->mSmooth = smooth;

    const bool pot = IsPowerOfTwo(width) && IsPowerOfTwo(height);
    const size_t pixelCount = static_cast<size_t>(width) * static_cast<size_t>(height);

    // Inspect alpha distribution so we can pick the tightest 16-bit format on 64 MB Xbox.
    bool hasZeroAlpha = false;
    bool hasMidAlpha = false;
    for (size_t i = 0; i < pixelCount; i++)
    {
        const u32 a = pRgba[i] >> 24;
        if (a == 0)
        {
            hasZeroAlpha = true;
        }
        else if (a < 255)
        {
            hasMidAlpha = true;
            break;
        }
    }

    D3DFORMAT fmt;
    bool use32 = false;
    if (!pot)
    {
        // Linear NPOT texture (UI banners, etc.).
        if (hasMidAlpha || mOptions.mTrueColour)
        {
            fmt = D3DFMT_LIN_A8R8G8B8;
            use32 = true;
        }
        else if (hasZeroAlpha)
        {
            fmt = D3DFMT_LIN_A1R5G5B5;
        }
        else
        {
            fmt = D3DFMT_LIN_R5G6B5;
        }
    }
    else
    {
        // Swizzled POT texture (all game tiles, sprites, fonts, particles).
        if (hasMidAlpha)
        {
            // Keep smooth alpha gradients (particles/shadows/UI prompts) crisp.
            fmt = (width * height <= 64 * 64 || mOptions.mTrueColour) ? D3DFMT_A8R8G8B8 : D3DFMT_A4R4G4B4;
            use32 = (fmt == D3DFMT_A8R8G8B8);
        }
        else if (mOptions.mTrueColour && width * height <= 128 * 128)
        {
            fmt = D3DFMT_A8R8G8B8;
            use32 = true;
        }
        else if (hasZeroAlpha)
        {
            fmt = D3DFMT_A1R5G5B5;
        }
        else
        {
            fmt = D3DFMT_R5G6B5;
        }
    }

    if (!pTex->mTex || pTex->mWidth != width || pTex->mHeight != height || pTex->mFormat != fmt)
    {
        if (pTex->mTex)
        {
            pTex->mTex->Release();
            pTex->mTex = NULL;
        }
        if (FAILED(mDevice->CreateTexture(static_cast<UINT>(width), static_cast<UINT>(height), 1, 0, fmt, D3DPOOL_MANAGED, &pTex->mTex)))
        {
            return;
        }
        pTex->mWidth = width;
        pTex->mHeight = height;
        pTex->mFormat = fmt;
        pTex->mLinear = !pot;
        pTex->mUvScaleU = pot ? 1.0f : static_cast<f32>(width);
        pTex->mUvScaleV = pot ? 1.0f : static_cast<f32>(height);
    }

    D3DLOCKED_RECT locked;
    if (FAILED(pTex->mTex->LockRect(0, &locked, NULL, 0)))
    {
        return;
    }

    if (use32)
    {
        if (pot)
        {
            std::vector<u32> tmp(pixelCount);
            for (size_t i = 0; i < pixelCount; i++)
            {
                tmp[i] = RgbaToD3D(pRgba[i]);
            }
            XGSwizzleRect(tmp.data(), width * 4, NULL, locked.pBits, width, height, NULL, 4);
        }
        else
        {
            u8* pDst = static_cast<u8*>(locked.pBits);
            for (s32 y = 0; y < height; y++)
            {
                u32* pRow = reinterpret_cast<u32*>(pDst + y * locked.Pitch);
                const u32* pSrc = pRgba + static_cast<size_t>(y) * width;
                for (s32 x = 0; x < width; x++)
                {
                    pRow[x] = RgbaToD3D(pSrc[x]);
                }
            }
        }
    }
    else
    {
        const bool is565 = (fmt == D3DFMT_R5G6B5 || fmt == D3DFMT_LIN_R5G6B5);
        const bool is4444 = (fmt == D3DFMT_A4R4G4B4 || fmt == D3DFMT_LIN_A4R4G4B4);
        if (pot)
        {
            std::vector<u16> tmp(pixelCount);
            if (is565)
            {
                for (size_t i = 0; i < pixelCount; i++)
                {
                    tmp[i] = RgbaToRgb565(pRgba[i]);
                }
            }
            else if (is4444)
            {
                for (size_t i = 0; i < pixelCount; i++)
                {
                    tmp[i] = RgbaToArgb4444(pRgba[i]);
                }
            }
            else
            {
                for (size_t i = 0; i < pixelCount; i++)
                {
                    tmp[i] = RgbaToArgb1555(pRgba[i]);
                }
            }
            XGSwizzleRect(tmp.data(), width * 2, NULL, locked.pBits, width, height, NULL, 2);
        }
        else
        {
            u8* pDst = static_cast<u8*>(locked.pBits);
            for (s32 y = 0; y < height; y++)
            {
                u16* pRow = reinterpret_cast<u16*>(pDst + y * locked.Pitch);
                const u32* pSrc = pRgba + static_cast<size_t>(y) * width;
                if (is565)
                {
                    for (s32 x = 0; x < width; x++)
                    {
                        pRow[x] = RgbaToRgb565(pSrc[x]);
                    }
                }
                else
                {
                    for (s32 x = 0; x < width; x++)
                    {
                        pRow[x] = RgbaToArgb1555(pSrc[x]);
                    }
                }
            }
        }
    }

    pTex->mTex->UnlockRect(0);
}

void XboxD3D8Renderer::FreeTexture(RTexture* pTex)
{
    if (!pTex)
    {
        return;
    }
    if (pTex == mBoundTex)
    {
        Flush();
        if (mDevice)
        {
            mDevice->SetTexture(0, NULL);
        }
        mBoundTex = NULL;
        mStateValid = false;
    }
    if (pTex->mTex)
    {
        pTex->mTex->Release();
        pTex->mTex = NULL;
    }
    delete pTex;
}

void XboxD3D8Renderer::EnsureSceneBegun()
{
    if (!mDevice || mSceneBegun)
    {
        return;
    }
    UpdateScreenSizeFromDevice();
    BeginPrescale();
    mDevice->BeginScene();
    mSceneBegun = true;
    mDevice->SetVertexShader(kFvf);
    mStateValid = false;
    ApplyClipRect();
}

void XboxD3D8Renderer::BeginScene()
{
    if (!mDevice)
    {
        return;
    }
    if (!mInFrame)
    {
        mInFrame = true;
        mDrawCalls = 0;
        EnsureSceneBegun();
        // Clear letterbox bars and frame to black if game hasn't cleared yet.
        ClearScreen(D3DCOLOR_XRGB(0, 0, 0));
    }
    else
    {
        EnsureSceneBegun();
    }
}

void XboxD3D8Renderer::EndScene()
{
    Flush();
}

void XboxD3D8Renderer::BeginPrescale()
{
    mRealW = mScreenW;
    mRealH = mScreenH;
    if (!mPrescaleWanted || mPrescaleActive)
    {
        if (!mPrescaleWanted)
        {
            ReleasePrescale();
        }
        return;
    }
    f32 dx, dy, dw, dh;
    ComputeViewportRect(&dx, &dy, &dw, &dh);
    // Only where the game's lines are stretched by a fraction (480 on 720): at 480p or twice it, pixels are whole.
    const f32 scale = dh / static_cast<f32>(mLogicalH > 0 ? mLogicalH : 480);
    if (scale <= 1.01f || fabsf(scale - floorf(scale + 0.5f)) < 0.01f)
    {
        ReleasePrescale();
        return;
    }
    const s32 w = (mLogicalW > 0 ? mLogicalW : 640) * 2;
    const s32 h = (mLogicalH > 0 ? mLogicalH : 480) * 2;
    if (!mPrescaleTex || mPrescaleW != w || mPrescaleH != h)
    {
        ReleasePrescale();
        if (FAILED(mDevice->CreateTexture(static_cast<UINT>(w), static_cast<UINT>(h), 1, D3DUSAGE_RENDERTARGET,
                                          D3DFMT_LIN_X8R8G8B8, D3DPOOL_DEFAULT, &mPrescaleTex)))
        {
            mPrescaleTex = NULL;
            return;
        }
        mPrescaleW = w;
        mPrescaleH = h;
    }
    IDirect3DSurface8* pTarget = NULL;
    if (FAILED(mPrescaleTex->GetSurfaceLevel(0, &pTarget)) || !pTarget)
    {
        return;
    }
    if (FAILED(mDevice->GetRenderTarget(&mBackBuffer)))
    {
        mBackBuffer = NULL;
    }
    if (FAILED(mDevice->GetDepthStencilSurface(&mBackDepth)))
    {
        mBackDepth = NULL;
    }
    if (!mBackBuffer || FAILED(mDevice->SetRenderTarget(pTarget, NULL)))
    {
        pTarget->Release();
        EndPrescale(false);
        return;
    }
    pTarget->Release();
    mPrescaleActive = true;
    mScreenW = w;
    mScreenH = h;
    const D3DVIEWPORT8 viewport = {0, 0, static_cast<DWORD>(w), static_cast<DWORD>(h), 0.0f, 1.0f};
    mDevice->SetViewport(&viewport);
}

// A rectangle of the target in one colour. The menus' double-size frame is filled by drawing: a clear there left the
// memory as it was (a white page under the CHEATS page's lines).
void XboxD3D8Renderer::FillRect(s32 x1, s32 y1, s32 x2, s32 y2, D3DCOLOR colour)
{
    if (!mPrescaleActive)
    {
        D3DRECT rc = {x1, y1, x2, y2};
        mDevice->Clear(1, &rc, D3DCLEAR_TARGET, colour, 1.0f, 0);
        return;
    }
    Flush();
    mDevice->SetTexture(0, NULL);
    mDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
    mDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
    mDevice->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    mDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    const f32 l = static_cast<f32>(x1) - 0.5f, t = static_cast<f32>(y1) - 0.5f;
    const f32 r = static_cast<f32>(x2) - 0.5f, b = static_cast<f32>(y2) - 0.5f;
    const D3DVert quad[4] = {
        {l, t, 0.0f, 1.0f, colour, 0.0f, 0.0f},
        {r, t, 0.0f, 1.0f, colour, 0.0f, 0.0f},
        {l, b, 0.0f, 1.0f, colour, 0.0f, 0.0f},
        {r, b, 0.0f, 1.0f, colour, 0.0f, 0.0f},
    };
    mDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(D3DVert));
    mBoundTex = NULL;
    mStateValid = false;
}

// Back to the screen; with show, the menu drawn on it, smoothly scaled to its place.
void XboxD3D8Renderer::EndPrescale(bool show)
{
    if (mPrescaleActive)
    {
        Flush();
        mDevice->SetRenderTarget(mBackBuffer, mBackDepth);
        mPrescaleActive = false;
        mScreenW = mRealW;
        mScreenH = mRealH;
        const D3DVIEWPORT8 viewport = {0, 0, static_cast<DWORD>(mScreenW), static_cast<DWORD>(mScreenH), 0.0f, 1.0f};
        mDevice->SetViewport(&viewport);
    }
    if (mBackBuffer)
    {
        mBackBuffer->Release();
        mBackBuffer = NULL;
    }
    if (mBackDepth)
    {
        mBackDepth->Release();
        mBackDepth = NULL;
    }
    if (!show || !mPrescaleTex)
    {
        return;
    }
    mDevice->SetScissors(0, FALSE, NULL);
    mDevice->Clear(0, NULL, D3DCLEAR_TARGET, D3DCOLOR_XRGB(0, 0, 0), 1.0f, 0);
    f32 dx, dy, dw, dh;
    ComputeViewportRect(&dx, &dy, &dw, &dh);
    mDevice->SetTexture(0, mPrescaleTex);
    mDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    mDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    mDevice->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
    mDevice->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
    mDevice->SetTextureStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    mDevice->SetTextureStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    mDevice->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    mDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    // A linear texture: coordinates in texels.
    const f32 fw = static_cast<f32>(mPrescaleW);
    const f32 fh = static_cast<f32>(mPrescaleH);
    const D3DVert quad[4] = {
        {dx - 0.5f, dy - 0.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, 0.0f},
        {dx + dw - 0.5f, dy - 0.5f, 0.0f, 1.0f, 0xFFFFFFFFu, fw, 0.0f},
        {dx - 0.5f, dy + dh - 0.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, fh},
        {dx + dw - 0.5f, dy + dh - 0.5f, 0.0f, 1.0f, 0xFFFFFFFFu, fw, fh},
    };
    mDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(D3DVert));
    mDevice->SetTexture(0, NULL);
    mBoundTex = NULL;
    mStateValid = false;
}

// Its memory back to the game once the menus are left.
void XboxD3D8Renderer::ReleasePrescale()
{
    if (mPrescaleTex && !mPrescaleActive)
    {
        mPrescaleTex->Release();
        mPrescaleTex = NULL;
        mPrescaleW = mPrescaleH = 0;
    }
}

void XboxD3D8Renderer::ComputeViewportRect(f32* pDstX, f32* pDstY, f32* pDstW, f32* pDstH) const
{
    if (mPrescaleActive)
    {
        // The whole target, made in the game's shape.
        *pDstX = 0.0f;
        *pDstY = 0.0f;
        *pDstW = static_cast<f32>(mScreenW);
        *pDstH = static_cast<f32>(mScreenH);
        return;
    }
    const f32 sw = static_cast<f32>(mScreenW);
    const f32 sh = static_cast<f32>(mScreenH);
    const f32 lw = static_cast<f32>(mLogicalW > 0 ? mLogicalW : 640);
    const f32 lh = static_cast<f32>(mLogicalH > 0 ? mLogicalH : 480);

    // If logical matches screen aspect closely (e.g. widescreen gameplay), fill full screen.
    const f32 sAspect = mKeepShape ? ScreenShape(mScreenW, mScreenH) : sw / sh;
    const f32 lAspect = lw / lh;
    if (fabsf(sAspect - lAspect) < 0.02f)
    {
        *pDstX = 0.0f;
        *pDstY = 0.0f;
        *pDstW = sw;
        *pDstH = sh;
        return;
    }

    if (sAspect > lAspect)
    {
        *pDstH = sh;
        *pDstW = sw * lAspect / sAspect;
        *pDstX = (sw - *pDstW) * 0.5f;
        *pDstY = 0.0f;
    }
    else
    {
        *pDstW = sw;
        *pDstH = sh * sAspect / lAspect;
        *pDstX = 0.0f;
        *pDstY = (sh - *pDstH) * 0.5f;
    }
}

// The whole screen, the bars beside the picture too.
void XboxD3D8Renderer::ClearScreen(D3DCOLOR colour)
{
    mDevice->SetScissors(0, FALSE, NULL);
    if (mPrescaleActive)
    {
        FillRect(0, 0, mScreenW, mScreenH, colour);
    }
    else
    {
        mDevice->Clear(0, NULL, D3DCLEAR_TARGET, colour, 1.0f, 0);
    }
    ApplyClipRect();
}

void XboxD3D8Renderer::ApplyClipRect()
{
    if (!mDevice)
    {
        return;
    }
    f32 dx, dy, dw, dh;
    ComputeViewportRect(&dx, &dy, &dw, &dh);
    // Where the picture is: nothing is drawn on the bars beside it.
    const s32 left = static_cast<s32>(dx + 0.5f), top = static_cast<s32>(dy + 0.5f);
    const s32 right = static_cast<s32>(dx + dw + 0.5f), bottom = static_cast<s32>(dy + dh + 0.5f);
    if (!mClipActive)
    {
        if (left <= 0 && top <= 0 && right >= mScreenW && bottom >= mScreenH)
        {
            mDevice->SetScissors(0, FALSE, NULL);
            return;
        }
        D3DRECT rc = {left, top, right, bottom};
        mDevice->SetScissors(1, FALSE, &rc);
        return;
    }
    const f32 sx = dw / static_cast<f32>(mLogicalW);
    const f32 sy = dh / static_cast<f32>(mLogicalH);

    s32 x1 = static_cast<s32>(floorf(dx + mClipL * sx));
    s32 y1 = static_cast<s32>(floorf(dy + mClipT * sy));
    s32 x2 = static_cast<s32>(ceilf(dx + mClipR * sx));
    s32 y2 = static_cast<s32>(ceilf(dy + mClipB * sy));
    x1 = std::max<s32>(left, std::min<s32>(right, x1));
    y1 = std::max<s32>(top, std::min<s32>(bottom, y1));
    x2 = std::max<s32>(x1, std::min<s32>(right, x2));
    y2 = std::max<s32>(y1, std::min<s32>(bottom, y2));

    D3DRECT rc;
    rc.x1 = x1;
    rc.y1 = y1;
    rc.x2 = x2;
    rc.y2 = y2;
    mDevice->SetScissors(1, FALSE, &rc);
}

void XboxD3D8Renderer::SetClipRect(f32 left, f32 top, f32 right, f32 bottom)
{
    const bool active = !(left <= 0.0f && top <= 0.0f && right >= static_cast<f32>(mLogicalW) && bottom >= static_cast<f32>(mLogicalH));
    if (active == mClipActive && (!active || (mClipL == left && mClipT == top && mClipR == right && mClipB == bottom)))
    {
        return;
    }
    Flush();
    mClipActive = active;
    mClipL = left;
    mClipT = top;
    mClipR = right;
    mClipB = bottom;
    ApplyClipRect();
}

void XboxD3D8Renderer::ApplyState(RTexture* pTex, u32 state)
{
    if (!mDevice)
    {
        return;
    }
    const bool noTex = (state & RS_NO_TEXTURE) != 0 || !pTex || !pTex->mTex;
    RTexture* effTex = noTex ? NULL : pTex;
    if (mStateValid && effTex == mBoundTex && state == mBoundState)
    {
        return;
    }

    if (!mStateValid || effTex != mBoundTex)
    {
        mDevice->SetTexture(0, effTex ? effTex->mTex : NULL);
        if (effTex)
        {
            const DWORD addr = effTex->mLinear ? D3DTADDRESS_CLAMP : D3DTADDRESS_CLAMP;
            mDevice->SetTextureStageState(0, D3DTSS_ADDRESSU, addr);
            mDevice->SetTextureStageState(0, D3DTSS_ADDRESSV, addr);
        }
    }

    if (noTex)
    {
        mDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
        mDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
    }
    else
    {
        mDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        mDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    }

    mDevice->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE); // nothing asks for it (upstream dropped RS_ALPHA_TEST)

    if (state & RS_BLEND_ADD)
    {
        mDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        mDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
        mDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
    }
    else if (state & RS_BLEND_ALPHA)
    {
        mDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        mDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        mDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    }
    else
    {
        mDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    }

    // In the menus drawn at twice the size, whole texels: the smoothing is the scale to the screen (EndPrescale).
    const bool wantLinear = ((state & RS_FILTER_LINEAR) != 0 && mOptions.mTextureFilter != 3 && !mPrescaleActive) ||
        (effTex && effTex->mSmooth && !mPrescaleActive);
    const DWORD filter = wantLinear ? D3DTEXF_LINEAR : D3DTEXF_POINT;
    mDevice->SetTextureStageState(0, D3DTSS_MINFILTER, filter);
    mDevice->SetTextureStageState(0, D3DTSS_MAGFILTER, filter);
    mDevice->SetTextureStageState(0, D3DTSS_MIPFILTER, D3DTEXF_NONE);

    mBoundTex = effTex;
    mBoundState = state;
    mStateValid = true;
}

void XboxD3D8Renderer::Flush()
{
    if (!mDevice || mBatch.empty())
    {
        return;
    }
    EnsureSceneBegun();
    const UINT primCount = static_cast<UINT>(mBatch.size() / 3);
    if (primCount > 0)
    {
        mDevice->DrawPrimitiveUP(D3DPT_TRIANGLELIST, primCount, mBatch.data(), sizeof(D3DVert));
        mDrawCalls++;
    }
    mBatch.clear();
}

void XboxD3D8Renderer::DrawTriangles(const RVertex* pVerts, s32 count, RTexture* pTex, u32 state)
{
    if (!mDevice || !pVerts || count <= 0)
    {
        return;
    }
    EnsureSceneBegun();

    const bool noTex = (state & RS_NO_TEXTURE) != 0 || !pTex || !pTex->mTex;
    RTexture* effTex = noTex ? NULL : pTex;
    const u32 effState = noTex ? (state | RS_NO_TEXTURE) : state;

    if (!mBatch.empty() && (effTex != mBoundTex || effState != mBoundState || mBatch.size() + static_cast<size_t>(count) > kMaxBatchVerts))
    {
        Flush();
    }

    ApplyState(effTex, effState);

    f32 dx, dy, dw, dh;
    ComputeViewportRect(&dx, &dy, &dw, &dh);
    const f32 sx = dw / static_cast<f32>(mLogicalW);
    const f32 sy = dh / static_cast<f32>(mLogicalH);
    const f32 uvU = effTex ? effTex->mUvScaleU : 1.0f;
    const f32 uvV = effTex ? effTex->mUvScaleV : 1.0f;

    s32 i = 0;
    while (i < count)
    {
        const s32 space = static_cast<s32>(kMaxBatchVerts - mBatch.size());
        const s32 chunk = std::min<s32>(count - i, (space / 3) * 3);
        if (chunk <= 0)
        {
            Flush();
            continue;
        }
        const size_t base = mBatch.size();
        mBatch.resize(base + static_cast<size_t>(chunk));
        D3DVert* pOut = &mBatch[base];
        for (s32 k = 0; k < chunk; k++)
        {
            const RVertex& v = pVerts[i + k];
            pOut[k].x = dx + v.x * sx - 0.5f;
            pOut[k].y = dy + v.y * sy - 0.5f;
            pOut[k].z = 0.0f;
            pOut[k].rhw = (v.rhw > 1e-7f) ? v.rhw : 1.0f;
            pOut[k].color = RgbaToD3D(v.rgba);
            pOut[k].u = v.u * uvU;
            pOut[k].v = v.v * uvV;
        }
        i += chunk;
        if (mBatch.size() >= kMaxBatchVerts)
        {
            Flush();
        }
    }
}

void XboxD3D8Renderer::SetLights(const RLight*, s32, const f32*, f32)
{
}

void XboxD3D8Renderer::SetOcclusion(const u8*, s32, s32, s32, f32)
{
}

void XboxD3D8Renderer::Clear(u8 r, u8 g, u8 b, s32 left, s32 top, s32 right, s32 bottom)
{
    if (!mDevice)
    {
        return;
    }
    EnsureSceneBegun();
    Flush();

    const bool full = (left <= 0 && top <= 0 && (right <= 0 || right >= mLogicalW) && (bottom <= 0 || bottom >= mLogicalH));
    if (full)
    {
        ClearScreen(D3DCOLOR_XRGB(r, g, b));
        return;
    }

    f32 dx, dy, dw, dh;
    ComputeViewportRect(&dx, &dy, &dw, &dh);
    const f32 sx = dw / static_cast<f32>(mLogicalW);
    const f32 sy = dh / static_cast<f32>(mLogicalH);

    D3DRECT rc;
    rc.x1 = std::max<s32>(0, static_cast<s32>(floorf(dx + left * sx)));
    rc.y1 = std::max<s32>(0, static_cast<s32>(floorf(dy + top * sy)));
    rc.x2 = std::min<s32>(mScreenW, static_cast<s32>(ceilf(dx + right * sx)));
    rc.y2 = std::min<s32>(mScreenH, static_cast<s32>(ceilf(dy + bottom * sy)));
    if (rc.x2 > rc.x1 && rc.y2 > rc.y1)
    {
        FillRect(rc.x1, rc.y1, rc.x2, rc.y2, D3DCOLOR_XRGB(r, g, b));
    }
}

void XboxD3D8Renderer::CompositeSurface(const u16* pRgb565, s32 pitchBytes, s32 width, s32 height, u16 colorKey)
{
    if (!mDevice || !pRgb565 || width <= 0 || height <= 0)
    {
        return;
    }
    EnsureSceneBegun();
    Flush();

    if (!mSurfaceTex || mSurfaceTexW != width || mSurfaceTexH != height)
    {
        if (mSurfaceTex)
        {
            mSurfaceTex->Release();
            mSurfaceTex = NULL;
        }
        if (FAILED(mDevice->CreateTexture(static_cast<UINT>(width), static_cast<UINT>(height), 1, 0, D3DFMT_LIN_A1R5G5B5, D3DPOOL_MANAGED, &mSurfaceTex)))
        {
            return;
        }
        mSurfaceTexW = width;
        mSurfaceTexH = height;
    }

    D3DLOCKED_RECT locked;
    if (FAILED(mSurfaceTex->LockRect(0, &locked, NULL, 0)))
    {
        return;
    }
    const u8* pSrcBase = reinterpret_cast<const u8*>(pRgb565);
    u8* pDstBase = static_cast<u8*>(locked.pBits);
    for (s32 y = 0; y < height; y++)
    {
        const u16* pSrc = reinterpret_cast<const u16*>(pSrcBase + y * pitchBytes);
        u16* pDst = reinterpret_cast<u16*>(pDstBase + y * locked.Pitch);
        for (s32 x = 0; x < width; x++)
        {
            pDst[x] = Rgb565ToArgb1555Keyed(pSrc[x], colorKey);
        }
    }
    mSurfaceTex->UnlockRect(0);

    // Draw fullscreen keyed quad on top of the current frame.
    const bool prevClip = mClipActive;
    if (prevClip)
    {
        mDevice->SetScissors(0, FALSE, NULL);
    }

    f32 dx, dy, dw, dh;
    ComputeViewportRect(&dx, &dy, &dw, &dh);

    mDevice->SetTexture(0, mSurfaceTex);
    mDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    mDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    mDevice->SetTextureStageState(0, D3DTSS_MINFILTER, mPrescaleActive ? D3DTEXF_POINT : D3DTEXF_LINEAR);
    mDevice->SetTextureStageState(0, D3DTSS_MAGFILTER, mPrescaleActive ? D3DTEXF_POINT : D3DTEXF_LINEAR);
    mDevice->SetTextureStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    mDevice->SetTextureStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    mDevice->SetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
    mDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);

    const f32 fw = static_cast<f32>(width);
    const f32 fh = static_cast<f32>(height);
    const D3DVert quad[4] = {
        {dx - 0.5f, dy - 0.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, 0.0f},
        {dx + dw - 0.5f, dy - 0.5f, 0.0f, 1.0f, 0xFFFFFFFFu, fw, 0.0f},
        {dx - 0.5f, dy + dh - 0.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, fh},
        {dx + dw - 0.5f, dy + dh - 0.5f, 0.0f, 1.0f, 0xFFFFFFFFu, fw, fh},
    };
    mDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(D3DVert));
    mDevice->SetTexture(0, NULL);
    mBoundTex = NULL;
    mStateValid = false;

    if (prevClip)
    {
        ApplyClipRect();
    }
}

void XboxD3D8Renderer::Present()
{
    if (!mDevice)
    {
        return;
    }
    Flush();
    EndPrescale(true);
    if (mSceneBegun)
    {
        mDevice->EndScene();
        mSceneBegun = false;
    }
    mDevice->Present(NULL, NULL, NULL, NULL);
    gXboxPresents++;
    mInFrame = false;
}

void XboxD3D8Renderer::PresentImage(const u8* pRgba, s32 width, s32 height)
{
    if (!mDevice || !pRgba || width <= 0 || height <= 0)
    {
        return;
    }
    Flush();
    if (!mSceneBegun)
    {
        EnsureSceneBegun();
    }
    EndPrescale(false); // movies straight to the screen

    if (!mMovieTex || mMovieTexW != width || mMovieTexH != height)
    {
        if (mMovieTex)
        {
            mMovieTex->Release();
            mMovieTex = NULL;
        }
        if (FAILED(mDevice->CreateTexture(static_cast<UINT>(width), static_cast<UINT>(height), 1, 0, D3DFMT_LIN_R5G6B5, D3DPOOL_MANAGED, &mMovieTex)))
        {
            return;
        }
        mMovieTexW = width;
        mMovieTexH = height;
    }

    D3DLOCKED_RECT locked;
    if (SUCCEEDED(mMovieTex->LockRect(0, &locked, NULL, 0)))
    {
        const u32* pSrc = reinterpret_cast<const u32*>(pRgba);
        u8* pDstBase = static_cast<u8*>(locked.pBits);
        for (s32 y = 0; y < height; y++)
        {
            u16* pDst = reinterpret_cast<u16*>(pDstBase + y * locked.Pitch);
            const u32* pRow = pSrc + static_cast<size_t>(y) * width;
            for (s32 x = 0; x < width; x++)
            {
                pDst[x] = RgbaToRgb565(pRow[x]);
            }
        }
        mMovieTex->UnlockRect(0);
    }

    mDevice->SetScissors(0, FALSE, NULL);
    mDevice->Clear(0, NULL, D3DCLEAR_TARGET, D3DCOLOR_XRGB(0, 0, 0), 1.0f, 0);

    // Aspect-preserving letterboxed rect for movie frames.
    const f32 sw = static_cast<f32>(mScreenW);
    const f32 sh = static_cast<f32>(mScreenH);
    const f32 mAspect = static_cast<f32>(width) / static_cast<f32>(height);
    const f32 sAspect = sw / sh;
    f32 dx = 0, dy = 0, dw = sw, dh = sh;
    if (sAspect > mAspect)
    {
        dh = sh;
        dw = sh * mAspect;
        dx = (sw - dw) * 0.5f;
    }
    else
    {
        dw = sw;
        dh = sw / mAspect;
        dy = (sh - dh) * 0.5f;
    }

    mDevice->SetTexture(0, mMovieTex);
    mDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    mDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    mDevice->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
    mDevice->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
    mDevice->SetTextureStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    mDevice->SetTextureStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    mDevice->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    mDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);

    const f32 fw = static_cast<f32>(width);
    const f32 fh = static_cast<f32>(height);
    const D3DVert quad[4] = {
        {dx - 0.5f, dy - 0.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, 0.0f},
        {dx + dw - 0.5f, dy - 0.5f, 0.0f, 1.0f, 0xFFFFFFFFu, fw, 0.0f},
        {dx - 0.5f, dy + dh - 0.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, fh},
        {dx + dw - 0.5f, dy + dh - 0.5f, 0.0f, 1.0f, 0xFFFFFFFFu, fw, fh},
    };
    mDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(D3DVert));
    mDevice->SetTexture(0, NULL);
    mBoundTex = NULL;
    mStateValid = false;

    mDevice->EndScene();
    mSceneBegun = false;
    mDevice->Present(NULL, NULL, NULL, NULL);
    gXboxPresents++;
    mInFrame = false;
}

void XboxD3D8Renderer::SetGamma(f32 r, f32 g, f32 b)
{
    if (!mDevice)
    {
        return;
    }
    D3DGAMMARAMP ramp;
    for (int i = 0; i < 256; i++)
    {
        const f32 v = static_cast<f32>(i) / 255.0f;
        const f32 cr = powf(v, 1.0f / std::max(0.1f, r));
        const f32 cg = powf(v, 1.0f / std::max(0.1f, g));
        const f32 cb = powf(v, 1.0f / std::max(0.1f, b));
        ramp.red[i] = static_cast<BYTE>(std::min(255.0f, std::max(0.0f, cr * 255.0f + 0.5f)));
        ramp.green[i] = static_cast<BYTE>(std::min(255.0f, std::max(0.0f, cg * 255.0f + 0.5f)));
        ramp.blue[i] = static_cast<BYTE>(std::min(255.0f, std::max(0.0f, cb * 255.0f + 0.5f)));
    }
    mDevice->SetGammaRamp(0, &ramp);
}

void XboxD3D8Renderer::SetVsync(bool enabled)
{
    mVsync = enabled;
}
