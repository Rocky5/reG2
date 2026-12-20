#pragma once

#include <xtl.h>
#include <xgraphics.h>
#include "renderer.hpp"
#include <vector>

struct RTexture
{
    IDirect3DTexture8* mTex = NULL;
    s32 mWidth = 0;
    s32 mHeight = 0;
    f32 mUvScaleU = 1.0f;
    f32 mUvScaleV = 1.0f;
    bool mLinear = false;
    bool mSmooth = false; // uploaded at twice its size (SetDoubleUploads), drawn smoothed
    D3DFORMAT mFormat = D3DFMT_A8R8G8B8;
};

class XboxD3D8Renderer : public IRenderer
{
  public:
    XboxD3D8Renderer();
    ~XboxD3D8Renderer() override;

    bool AttachDevice(IDirect3DDevice8* pDevice);
    void Shutdown();
    bool HasDevice() const { return mDevice != NULL; }

    void SetLogicalSize(s32 width, s32 height);
    // ASPECT RATIO is set: the picture keeps its shape on the TV (ScreenShape), not only in pixels.
    void SetKeepShape(bool keep);
    // The screen's shape on the TV, width by height: a 480 or 576 line mode fills a 4:3 or a 16:9 one, whatever its pixels.
    static f32 ScreenShape(s32 width, s32 height);
    s32 LogicalWidth() const { return mLogicalW; }
    s32 LogicalHeight() const { return mLogicalH; }
    // The screen's, also while the menus are drawn at twice their size (BeginPrescale).
    s32 TargetWidth() const { return mPrescaleActive ? mRealW : mScreenW; }
    s32 TargetHeight() const { return mPrescaleActive ? mRealH : mScreenH; }

    void SetOptions(const RenderOptions& options);
    const RenderOptions& Options() const override { return mOptions; }

    // IRenderer interface
    RTexture* CreateTexture() override;
    void UploadTexture(RTexture* pTex, s32 width, s32 height, const u32* pRgba, RMipmaps mipmaps) override;
    void FreeTexture(RTexture* pTex) override;

    void BeginScene() override;
    void EndScene() override;

    void DrawTriangles(const RVertex* pVerts, s32 count, RTexture* pTex, u32 state) override;
    void SetClipRect(f32 left, f32 top, f32 right, f32 bottom) override;

    void SetLights(const RLight* pLights, s32 count, const f32* pAmbient, f32 unlitAmbient) override;
    void SetOcclusion(const u8* pCells, s32 width, s32 height, s32 depth, f32 strength) override;

    u32 GetDrawCallCount() const override { return mDrawCalls; }

    // Framebuffer & presentation helpers (used by xbox_video.cpp)
    void Clear(u8 r, u8 g, u8 b, s32 left, s32 top, s32 right, s32 bottom);
    void CompositeSurface(const u16* pRgb565, s32 pitchBytes, s32 width, s32 height, u16 colorKey);
    void Present();
    void PresentImage(const u8* pRgba, s32 width, s32 height);
    void SetGamma(f32 r, f32 g, f32 b);
    void SetVsync(bool enabled);
    bool Vsync() const { return mVsync; }

  private:
    struct D3DVert
    {
        f32 x, y, z, rhw;
        D3DCOLOR color;
        f32 u, v;
    };
    static const DWORD kFvf = D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1;
    static const size_t kMaxBatchVerts = 6144;

    void EnsureSceneBegun();
    void ComputeViewportRect(f32* pDstX, f32* pDstY, f32* pDstW, f32* pDstH) const;
    void ApplyState(RTexture* pTex, u32 state);
    void ApplyClipRect();
    void ClearScreen(D3DCOLOR colour);
    void Flush();
    void ReleaseTempTextures();
    void UpdateScreenSizeFromDevice();

    IDirect3DDevice8* mDevice;
    s32 mScreenW;
    s32 mScreenH;
    s32 mLogicalW;
    s32 mLogicalH;
    bool mKeepShape = false;

    RenderOptions mOptions;
    bool mInFrame;
    bool mSceneBegun;
    bool mVsync;

    bool mStateValid;
    RTexture* mBoundTex;
    u32 mBoundState;

    bool mClipActive;
    f32 mClipL, mClipT, mClipR, mClipB;

    std::vector<D3DVert> mBatch;
    u32 mDrawCalls;

    // Reusable linear textures for the 16-bit CPU overlay surface and Bink movies
    IDirect3DTexture8* mSurfaceTex;
    s32 mSurfaceTexW;
    s32 mSurfaceTexH;

    IDirect3DTexture8* mMovieTex;
    s32 mMovieTexW;
    s32 mMovieTexH;

public:
    // The menus (SHARP BILINEAR, as the PC's shader): drawn at twice the game's size with whole texels, then scaled
    // smoothly to the screen, so 480 lines on 720 are neither blocky nor blurred. From the next frame.
    void SetPrescale(bool prescale) { mPrescaleWanted = prescale; }
    // Back on the screen and its memory freed, before the screen's buffers change (a new mode).
    void DropPrescale()
    {
        mPrescaleWanted = false;
        EndPrescale(false);
        ReleasePrescale();
    }
    // The pause menu's textures, made while it draws: at twice their size in whole texels and drawn smoothed, the same
    // sharp look for a menu drawn straight on the 720p game screen, where a frame of twice the size would not fit.
    void SetDoubleUploads(bool doubled) { mDoubleUploads = doubled; }

private:
    void BeginPrescale();
    void EndPrescale(bool show);
    void ReleasePrescale();
    void FillRect(s32 x1, s32 y1, s32 x2, s32 y2, D3DCOLOR colour);

    bool mPrescaleWanted = false;
    bool mDoubleUploads = false;
    bool mPrescaleActive = false;
    IDirect3DTexture8* mPrescaleTex = NULL;
    s32 mPrescaleW = 0;
    s32 mPrescaleH = 0;
    IDirect3DSurface8* mBackBuffer = NULL;
    IDirect3DSurface8* mBackDepth = NULL;
    s32 mRealW = 0;
    s32 mRealH = 0;
};
