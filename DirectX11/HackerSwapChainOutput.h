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
protected:
    IDirect3DSwapChain9Ex*       mOrigSwapChainD3D9Ex;

    HRESULT                      InitD3D9Ex();
    HRESULT                      BindD3D9();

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
	IDXGIOutput *mRestrictToOutput; 
	IUnknown *mCoreWindow;

    HackerSwapChainD3D9(HackerDeviceDirectMode* pHackerDeviceDM, HackerContextDirectMode* pHackerContextDM, IDirect3DDevice9Ex* pDevice9Ex, IDXGISwapChain* pDX11SwapChain, DXGI_SWAP_CHAIN_DESC* pOverrideSwapChainDesc);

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
    HackerSwapChainKatanga(HackerDeviceDirectMode* pHackerDeviceDM, HackerContextDirectMode* pHackerContextDM, DXGI_SWAP_CHAIN_DESC* pDesc, IDXGISwapChain* pSwapChain);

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
