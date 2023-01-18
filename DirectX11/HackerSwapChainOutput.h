#pragma once

// This file is for different output modes as specified by the
// d3dxdm.ini current_mode parameter.  These are subclasses of
// HackerSwapChainDirectMode.

#include "HackerDXGI.h"
#include "vr_d3d11.hpp"

#include <d3d11_1.h>
#include <d3d9.h>
#include <Windows.h>

class HackerSwapChainD3D9 : public HackerSwapChainDirectMode
{
private:
    IDirect3DDevice9Ex*          mDevice9Ex;
    IDirect3DSwapChain9Ex*       mOrigSwapChainD3D9Ex;
    HWND                         mChildWindow;

    IDirect3DSurface9*           mD3D9BackBuffer;
    ISurfaceQueue*               m11to9Queue;
    ISurfaceQueue*               m9to11Queue;
    // Open for m_p9to11Queue.
    ISurfaceProducer*            mD3D9Producer;
    ISurfaceProducer*            mD3D11Producer;
    ISurfaceConsumer*            mD3D9Consumer;
    ISurfaceConsumer*            mD3D11Consumer;

    IDirect3DPixelShader9*       mSampleLeftPS;
    IDirect3DPixelShader9*       mSampleRightPS;
    IDirect3DVertexShader9*      mFullScreenQuadD3D9VS;
    IDirect3DVertexBuffer9*      mD3D9VertexBuffer;
    IDirect3DVertexDeclaration9* mD3D9VertexDeclaration;
    ID3D11RenderTargetView*      mD3D11RTV;

    HRESULT                      InitD3D9Ex();
    HRESULT                      BindD3D9();
    HRESULT                      Setup3DVision();

    void                         CopyToOutput();

    // Managing the surface sharing for DX9 output
    void                         DeleteSharedResources();
    HRESULT                      ReCreateSharedResource();
    HRESULT                      CreateSharedResource();

public:
    DXGI_RGBA                       mBackgroundColor;
    DXGI_SWAP_CHAIN_DESC            mOrigDesc;
    DXGI_SWAP_CHAIN_DESC1           mOrigDesc1;
    DXGI_MODE_DESC                  mDisplayMode;
    //DXGI_MODE_DESC mDisplayModeDesc;
    DXGI_SWAP_CHAIN_FULLSCREEN_DESC mOrigFullScreenDesc;

    HackerSwapChainD3D9(HackerDeviceDirectMode* pHackerDeviceDM, HackerContextDirectMode* pHackerContextDM, DXGI_SWAP_CHAIN_DESC* pOverrideSwapChainDesc, IDXGISwapChain* pDX11SwapChain, int upscaling);
    void                       Delete();

    IDirect3DSwapChain9*       GetOrigSwapChainD3D9();

    static IDirect3DDevice9Ex* CreateDX9Device(DXGI_SWAP_CHAIN_DESC* pOrigDesc);
    static IDirect3DDevice9Ex* CreateDX9Device(const DXGI_SWAP_CHAIN_DESC1* pOrigDesc1);
    static HWND                CreateChildWindow();

    /** IUnknown **/

	ULONG STDMETHODCALLTYPE Release(void);

	/** IDXGIObject **/

	/** IDXGIDeviceSubObject **/

	/** IDXGISwapChain **/

	HRESULT STDMETHODCALLTYPE Present(
		/* [in] */ UINT SyncInterval,
		/* [in] */ UINT Flags);

	HRESULT STDMETHODCALLTYPE SetFullscreenState(
		/* [in] */ BOOL Fullscreen,
		/* [annotation][in] */
		_In_opt_  IDXGIOutput *pTarget);

	HRESULT STDMETHODCALLTYPE GetFullscreenState(
		/* [annotation][out] */
		_Out_opt_  BOOL *pFullscreen,
		/* [annotation][out] */
		_Out_opt_  IDXGIOutput **ppTarget);

	HRESULT STDMETHODCALLTYPE ResizeBuffers(
		/* [in] */ UINT BufferCount,
		/* [in] */ UINT Width,
		/* [in] */ UINT Height,
		/* [in] */ DXGI_FORMAT NewFormat,
		/* [in] */ UINT SwapChainFlags);

	HRESULT STDMETHODCALLTYPE ResizeTarget(
		/* [annotation][in] */
		_In_  const DXGI_MODE_DESC *pNewTargetParameters);

	HRESULT STDMETHODCALLTYPE Present1(
		/* [in] */ UINT SyncInterval,
		/* [in] */ UINT PresentFlags,
		/* [annotation][in] */
		_In_  const DXGI_PRESENT_PARAMETERS *pPresentParameters);
};

    // Output mode for VR using the HelixVision Katanga Unity app
    // Katanga requires a shared texture passed via IPC with a
    // double-width stereo texture, R/L to match 3D Vision.

class HackerSwapChainKatanga : public HackerSwapChainDirectMode
{
    vr_d3d11* mVR;

public:
    HackerSwapChainKatanga(HackerDeviceDirectMode* pHackerDeviceDM, HackerContextDirectMode* pHackerContextDM, DXGI_SWAP_CHAIN_DESC* pDesc, IDXGISwapChain* pSwapChain, int upscaling);

	HRESULT STDMETHODCALLTYPE Present(
		/* [in] */ UINT SyncInterval,
		/* [in] */ UINT Flags);

	HRESULT STDMETHODCALLTYPE ResizeBuffers(
		/* [in] */ UINT BufferCount,
		/* [in] */ UINT Width,
		/* [in] */ UINT Height,
		/* [in] */ DXGI_FORMAT NewFormat,
		/* [in] */ UINT SwapChainFlags);

	HRESULT STDMETHODCALLTYPE ResizeTarget(
		/* [annotation][in] */
		_In_  const DXGI_MODE_DESC *pNewTargetParameters);
};
