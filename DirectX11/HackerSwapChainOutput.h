#pragma once

// This file is for different output modes as specified by the
// d3dxdm.ini current_mode parameter.  These are subclasses of
// HackerSwapChainDirectMode.

#include "HackerDXGI.h"

#include <d3d11_1.h>
#include <d3d9.h>
#include <Windows.h>

class HackerSwapChainDirectModeD3D9 : public HackerSwapChainDirectMode
{
protected:
	IDirect3DSwapChain9Ex *mOrigSwapChainD3D9Ex;
    void CopyToOutput();
public:
	DXGI_RGBA mBackgroundColor;
	DXGI_SWAP_CHAIN_DESC mOrigDesc;
	DXGI_SWAP_CHAIN_DESC1 mOrigDesc1;
	DXGI_MODE_DESC mDisplayMode;
	//DXGI_MODE_DESC mDisplayModeDesc;
	DXGI_SWAP_CHAIN_FULLSCREEN_DESC mOrigFullScreenDesc;
	IDXGIOutput *mRestrictToOutput; 
	IUnknown *mCoreWindow;

    HackerSwapChainDirectModeD3D9(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDirect3DDevice9Ex* pDevice9Ex, IDXGISwapChain1* pDX11SwapChain, DXGI_SWAP_CHAIN_DESC* pOverrideSwapChainDesc);

	void DrawOverlay();
	IDirect3DSwapChain9* GetOrigSwapChainD3D9();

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
