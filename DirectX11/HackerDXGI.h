#pragma once

#include <dxgi1_2.h>

//#include "HackerDevice.h"
//#include "HackerContextDirectMode.h"
//#include "HackerTexture2D.h"
#include "Overlay.h"


// Forward references required because of circular references from the
// other 'Hacker' objects.
class HackerDeviceDirectMode;
class HackerContextDirectMode;
class HackerDevice;
class HackerContext;
class HackerBackBuffer;
class BaseOverlay;
//class OverlayD3D9;


void InstallWindowPosHooks();
void ActualOrigSwapChainWidthHeight(UINT* pWidth, UINT* pHeight, IDXGISwapChain1* pSwapchain);

void ForceDisplayMode(DXGI_MODE_DESC* BufferDesc);
DXGI_SWAP_CHAIN_DESC desc1ToDesc(DXGI_SWAP_CHAIN_DESC1* pDesc, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC* pFullscreenDesc);

// -----------------------------------------------------------------------------
// Hierarchy:
//	HackerSwapChain -> IDXGISwapChain1 -> IDXGISwapChain -> IDXGIDeviceSubObject -> IDXGIObject -> IUnknown

class HackerSwapChain : public IDXGISwapChain1
{
protected:
	IDXGISwapChain1 *mOrigSwapChain1;
	HackerDevice* mHackerDevice;
	HackerContext* mHackerContext;
	void ProcessResolution(UINT Width, UINT Height);
	void Delete();
	//HRESULT Present(UINT Flags, const std::function<HRESULT()>& present);
public:
	/*virtual void dm_wrap_back_buffer(UINT i);
	DXGI_SWAP_EFFECT mOrigSwapEffect;
	UINT mOrigBufferCount;
	std::vector<HackerTexture2D*> mHackerBackBuffers;*/
	HackerSwapChain(IDXGISwapChain1 *pSwapChain, HackerDevice *pDevice, HackerContext *pContext);
	HackerSwapChain(IDXGISwapChain1* pSwapChain, HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext);
	HackerSwapChain() : mOrigSwapChain1(nullptr), mOverlay(nullptr) {};

	void DrawOverlay();
	//~HackerSwapChain() {};

	void FrameActions() {};
	
	IDXGISwapChain1* GetOrigSwapChain1();
	void UpdateStereoParams();
	template<class HackerDevice, class HackerContext, class SwapChain, class Overlay>
	void RunFrameActions();
	//void NearestW();
	//void Autoconvergence();
	//void AutoconvergenceUAV();
	//void AutoconvergenceUAVStaging();
	BaseOverlay *mOverlay;

	/*HRESULT CreateRealBackBufferResources(D3D11_TEXTURE2D_DESC *pDesc);*/
	//HRESULT _ResizeBuffers(/* [in] */ UINT BufferCount,
	//	/* [in] */ UINT Width,
	//	/* [in] */ UINT Height,
	//	/* [in] */ DXGI_FORMAT NewFormat,
	//	/* [in] */ UINT SwapChainFlags);

	/** IUnknown **/

	HRESULT STDMETHODCALLTYPE QueryInterface(
		/* [in] */ REFIID riid,
		/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject);

	ULONG STDMETHODCALLTYPE AddRef(void);

	ULONG STDMETHODCALLTYPE Release(void);


	/** IDXGIObject **/

	HRESULT STDMETHODCALLTYPE SetPrivateData(
		/* [annotation][in] */
		_In_  REFGUID Name,
		/* [in] */ UINT DataSize,
		/* [annotation][in] */
		_In_reads_bytes_(DataSize)  const void *pData);

	HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(
		/* [annotation][in] */
		_In_  REFGUID Name,
		/* [annotation][in] */
		_In_  const IUnknown *pUnknown);

	HRESULT STDMETHODCALLTYPE GetPrivateData(
		/* [annotation][in] */
		_In_  REFGUID Name,
		/* [annotation][out][in] */
		_Inout_  UINT *pDataSize,
		/* [annotation][out] */
		_Out_writes_bytes_(*pDataSize)  void *pData);

	HRESULT STDMETHODCALLTYPE GetParent(
		/* [annotation][in] */
		_In_  REFIID riid,
		/* [annotation][retval][out] */
		_Out_  void **ppParent);


	/** IDXGIDeviceSubObject **/

	HRESULT STDMETHODCALLTYPE GetDevice(
		/* [annotation][in] */
		_In_  REFIID riid,
		/* [annotation][retval][out] */
		_Out_  void **ppDevice);


	/** IDXGISwapChain **/

	HRESULT STDMETHODCALLTYPE Present(
		/* [in] */ UINT SyncInterval,
		/* [in] */ UINT Flags);

	HRESULT STDMETHODCALLTYPE GetBuffer(
		/* [in] */ UINT Buffer,
		/* [annotation][in] */
		_In_  REFIID riid,
		/* [annotation][out][in] */
		_Out_  void **ppSurface);

	HRESULT STDMETHODCALLTYPE SetFullscreenState(
		/* [in] */ BOOL Fullscreen,
		/* [annotation][in] */
		_In_opt_  IDXGIOutput *pTarget);

	HRESULT STDMETHODCALLTYPE GetFullscreenState(
		/* [annotation][out] */
		_Out_opt_  BOOL *pFullscreen,
		/* [annotation][out] */
		_Out_opt_  IDXGIOutput **ppTarget);

	HRESULT STDMETHODCALLTYPE GetDesc(
		/* [annotation][out] */
		_Out_  DXGI_SWAP_CHAIN_DESC *pDesc);

	HRESULT STDMETHODCALLTYPE ResizeBuffers(
		/* [in] */ UINT BufferCount,
		/* [in] */ UINT Width,
		/* [in] */ UINT Height,
		/* [in] */ DXGI_FORMAT NewFormat,
		/* [in] */ UINT SwapChainFlags);

	HRESULT STDMETHODCALLTYPE ResizeTarget(
		/* [annotation][in] */
		_In_  const DXGI_MODE_DESC *pNewTargetParameters);

	HRESULT STDMETHODCALLTYPE GetContainingOutput(
		/* [annotation][out] */
		_Out_  IDXGIOutput **ppOutput);

	HRESULT STDMETHODCALLTYPE GetFrameStatistics(
		/* [annotation][out] */
		_Out_  DXGI_FRAME_STATISTICS *pStats);

	HRESULT STDMETHODCALLTYPE GetLastPresentCount(
		/* [annotation][out] */
		_Out_  UINT *pLastPresentCount);
        

	/** IDXGISwapChain1 **/

	HRESULT STDMETHODCALLTYPE GetDesc1(
		/* [annotation][out] */
		_Out_  DXGI_SWAP_CHAIN_DESC1 *pDesc);

	HRESULT STDMETHODCALLTYPE GetFullscreenDesc(
		/* [annotation][out] */
		_Out_  DXGI_SWAP_CHAIN_FULLSCREEN_DESC *pDesc);

	HRESULT STDMETHODCALLTYPE GetHwnd(
		/* [annotation][out] */
		_Out_  HWND *pHwnd);

	HRESULT STDMETHODCALLTYPE GetCoreWindow(
		/* [annotation][in] */
		_In_  REFIID refiid,
		/* [annotation][out] */
		_Out_  void **ppUnk);

	HRESULT STDMETHODCALLTYPE Present1(
		/* [in] */ UINT SyncInterval,
		/* [in] */ UINT PresentFlags,
		/* [annotation][in] */
		_In_  const DXGI_PRESENT_PARAMETERS *pPresentParameters);

	BOOL STDMETHODCALLTYPE IsTemporaryMonoSupported(void);

	HRESULT STDMETHODCALLTYPE GetRestrictToOutput(
		/* [annotation][out] */
		_Out_  IDXGIOutput **ppRestrictToOutput);

	HRESULT STDMETHODCALLTYPE SetBackgroundColor(
		/* [annotation][in] */
		_In_  const DXGI_RGBA *pColor);

	HRESULT STDMETHODCALLTYPE GetBackgroundColor(
		/* [annotation][out] */
		_Out_  DXGI_RGBA *pColor);

	HRESULT STDMETHODCALLTYPE SetRotation(
		/* [annotation][in] */
		_In_  DXGI_MODE_ROTATION Rotation);

	HRESULT STDMETHODCALLTYPE GetRotation(
		/* [annotation][out] */
		_Out_  DXGI_MODE_ROTATION *pRotation);
};


// -----------------------------------------------------------------------------

class HackerUpscalingSwapChain : public HackerSwapChain
{
protected:
    ID3D11Texture2D* mFakeBackBuffer;
    UINT             mActualBBWidth;
    UINT             mActualBBHeight;
    DXGI_FORMAT      mActualBBFormat;
    //DWORD GAME_WINDOW_STYLE;
    //DWORD GAME_WINDOW_STYLEEX;

    void Delete();

public:
	IDXGISwapChain1* mFakeSwapChain1;
	HackerUpscalingSwapChain::HackerUpscalingSwapChain(IDXGISwapChain1 *pSwapChain, HackerDevice *pHackerDevice, HackerContext *pHackerContext,
		DXGI_SWAP_CHAIN_DESC* pFakeSwapChainDesc, UINT newWidth, UINT newHeight);
	HackerUpscalingSwapChain::HackerUpscalingSwapChain(IDXGISwapChain1 *pSwapChain, HackerDevice *pHackerDevice, HackerContext *pHackerContext,
		DXGI_SWAP_CHAIN_DESC1* pFakeSwapChainDesc, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC *pFakeFullscreenDesc,
		UINT newWidth, UINT newHeight);

	HackerUpscalingSwapChain::HackerUpscalingSwapChain(IDXGISwapChain1* pSwapChain, HackerDeviceDirectMode* pHackerDevice, HackerContextDirectMode* pHackerContext,
		DXGI_SWAP_CHAIN_DESC* pFakeSwapChainDesc, UINT newWidth, UINT newHeight);
	HackerUpscalingSwapChain::HackerUpscalingSwapChain(IDXGISwapChain1* pSwapChain, HackerDeviceDirectMode* pHackerDevice, HackerContextDirectMode* pHackerContext,
		DXGI_SWAP_CHAIN_DESC1* pFakeSwapChainDesc, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC* pFakeFullscreenDesc,
		UINT newWidth, UINT newHeight);

	//~HackerUpscalingSwapChain();

private:
	void CreateRenderTarget(DXGI_SWAP_CHAIN_DESC* pFakeSwapChainDesc);
	void CreateRenderTarget(DXGI_SWAP_CHAIN_DESC1* pFakeSwapChainDesc, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC *pFakeFullscreenDesc);
	HRESULT CreateRenderTargetTexture(DXGI_SWAP_CHAIN_DESC1* pFakeSwapChainDesc);

public:
	ULONG STDMETHODCALLTYPE Release(void);

	STDMETHOD(GetBuffer)(THIS_
		/* [in] */ UINT Buffer,
		/* [annotation][in] */
		_In_  REFIID riid,
		/* [annotation][out][in] */
		_Out_  void **ppSurface);

	STDMETHOD(SetFullscreenState)(THIS_
		/* [in] */ BOOL Fullscreen,
		/* [annotation][in] */
		_In_opt_  IDXGIOutput *pTarget);

	STDMETHOD(GetFullscreenState)(THIS_
		/* [annotation][out] */
		_Out_opt_  BOOL* pFullscreen,
		/* [annotation][out] */
		_Out_opt_  IDXGIOutput** ppTarget);

	STDMETHOD(GetDesc)(THIS_
		/* [annotation][out] */
		_Out_  DXGI_SWAP_CHAIN_DESC *pDesc);

	STDMETHOD(ResizeBuffers)(THIS_
		/* [in] */ UINT BufferCount,
		/* [in] */ UINT Width,
		/* [in] */ UINT Height,
		/* [in] */ DXGI_FORMAT NewFormat,
		/* [in] */ UINT SwapChainFlags);

	STDMETHOD(ResizeTarget)(THIS_
		/* [annotation][in] */
		_In_  const DXGI_MODE_DESC *pNewTargetParameters);
};
class HackerSwapChainDirectMode : public HackerUpscalingSwapChain
{
protected:
	void Autoconvergence();
	void ProcessResolution(UINT Width, UINT Height);
	void Delete();
	//HRESULT Present(UINT Flags, const std::function<HRESULT()>& present);
private:
	bool mOrigUAV;
	bool mOrigSRV;
	bool mUAV;

    HRESULT ResizeFakeSwapChain(UINT BufferCount,
		/* [in] */ UINT Width,
		/* [in] */ UINT Height,
		/* [in] */ DXGI_FORMAT NewFormat,
		/* [in] */ UINT SwapChainFlags);
	//void RunFrameActions();
	void NearestW();
	void AutoconvergenceUAV();
	void Init(IDXGISwapChain1* pSwapChain, HackerDeviceDirectMode* pHackerDevice, HackerContextDirectMode* pHackerContext);
	
public:
	HackerDeviceDirectMode* mHackerDeviceDM;
	HackerContextDirectMode* mHackerContextDM;
	void dm_wrap_back_buffer(UINT i, UINT Width, UINT Height);
	//DXGI_SWAP_EFFECT mOrigSwapEffect;
	//UINT mOrigBufferCount;
	std::vector<HackerBackBuffer*> mHackerBackBuffers;
	void UpdateStereoParams();
	void FrameActions();
	void CreateRealBackBufferResources();
	void CreateFakeBackBufferResources(UINT BufferCount, UINT Width, UINT Height);
	//HRESULT CreateScaledResources(D3D11_TEXTURE2D_DESC *pDesc);

	void ReleaseRealBackBufferResources();
	void ReleaseFakeBackBufferResources();
//	void ReleaseScaledResources();

	// Managing the surface sharing for DX9 output
	HRESULT  ReCreateSharedResource();
    HRESULT  CreateSharedResource();

	
	HackerSwapChainDirectMode(IDXGISwapChain1 *pSwapChain, HackerDeviceDirectMode *pHackerDevice, HackerContextDirectMode *pHackerContext,
		DXGI_SWAP_CHAIN_DESC* pFakeSwapChainDesc, UINT OrigBufferCount, UINT newWidth, UINT newHeight, DXGI_SWAP_CHAIN_DESC* overrideSwapChainDesc);
	HackerSwapChainDirectMode(IDXGISwapChain1 *pSwapChain, HackerDeviceDirectMode*pHackerDevice, HackerContextDirectMode*pHackerContext,
		DXGI_SWAP_CHAIN_DESC1* pFakeSwapChainDesc, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC *pFakeFullscreenDesc,
		UINT OrigBufferCount, UINT newWidth, UINT newHeight, DXGI_SWAP_CHAIN_DESC1* overrideSwapChainDesc);

    HackerSwapChainDirectMode(IDXGISwapChain1* pSwapChain, HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, DXGI_SWAP_CHAIN_DESC* pDesc, UINT width, UINT height);

	void DrawOverlay();

	HRESULT STDMETHODCALLTYPE QueryInterface(
		/* [in] */ REFIID riid,
		/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR* __RPC_FAR* ppvObject);
	ULONG STDMETHODCALLTYPE Release(void);

	HRESULT STDMETHODCALLTYPE GetDevice(
		/* [annotation][in] */
		_In_  REFIID riid,
		/* [annotation][retval][out] */
		_Out_  void** ppDevice);

	HRESULT STDMETHODCALLTYPE Present(
		/* [in] */ UINT SyncInterval,
		/* [in] */ UINT Flags);

	STDMETHOD(GetBuffer)(THIS_
		/* [in] */ UINT Buffer,
		/* [annotation][in] */
		_In_  REFIID riid,
		/* [annotation][out][in] */
		_Out_  void **ppSurface);

	STDMETHOD(SetFullscreenState)(THIS_
		/* [in] */ BOOL Fullscreen,
		/* [annotation][in] */
		_In_opt_  IDXGIOutput *pTarget);

	STDMETHOD(GetDesc)(THIS_
		/* [annotation][out] */
		_Out_  DXGI_SWAP_CHAIN_DESC *pDesc);

	STDMETHOD(ResizeBuffers)(THIS_
		/* [in] */ UINT BufferCount,
		/* [in] */ UINT Width,
		/* [in] */ UINT Height,
		/* [in] */ DXGI_FORMAT NewFormat,
		/* [in] */ UINT SwapChainFlags);

	STDMETHOD(ResizeTarget)(THIS_
		/* [annotation][in] */
		_In_  const DXGI_MODE_DESC *pNewTargetParameters);

	STDMETHOD(GetDesc1)(THIS_
		/* [annotation][out] */
		_Out_  DXGI_SWAP_CHAIN_DESC1* pDesc);

	HRESULT STDMETHODCALLTYPE Present1(
		/* [in] */ UINT SyncInterval,
		/* [in] */ UINT PresentFlags,
		/* [annotation][in] */
		_In_  const DXGI_PRESENT_PARAMETERS* pPresentParameters);
};

class HackerSwapChainDirectModeD3D9 : public HackerSwapChainDirectMode
{
//private:
	//HackerSwapChainD3D9(IDXGIFactory *pFactory, IDirect3DSwapChain9Ex *pSwapChain, HackerDevice *pDevice, HackerContext *pContext, DXGI_SWAP_CHAIN_DESC *pDesc);// , bool fullscreen, DXGI_MODE_SCALING scaling, DXGI_MODE_SCANLINE_ORDER scanlineOrdering, DXGI_RATIONAL refreshrate);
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

	//HackerSwapChainDirectModeD3D9(IDXGIFactory *pFactory, IDirect3DSwapChain9Ex *pSwapChain, HackerDeviceDirectMode *pDevice, HackerContextDirectMode *pContext, DXGI_SWAP_CHAIN_DESC1 *pDesc, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC *pFullscreenDesc, IDXGIOutput *pRestrictToOutput,  IUnknown *pWindow, UINT OrigBufferCount, UINT newWidth, UINT newHeight);
	//HackerSwapChainDirectModeD3D9(IDXGIFactory *pFactory, IDirect3DSwapChain9Ex *pSwapChain, HackerDeviceDirectMode*pDevice, HackerContextDirectMode *pContext, DXGI_SWAP_CHAIN_DESC *pDesc, UINT OrigBufferCount, UINT newWidth, UINT newHeight);
    HackerSwapChainDirectModeD3D9(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDirect3DDevice9Ex* pDevice9Ex, IDXGISwapChain1* pDX11SwapChain, DXGI_SWAP_CHAIN_DESC* pOverrideSwapChainDesc);

	void DrawOverlay();
	IDirect3DSwapChain9* GetOrigSwapChainD3D9();

	//HRESULT _ResizeBuffers(/* [in] */ UINT BufferCount,
	//	/* [in] */ UINT Width,
	//	/* [in] */ UINT Height,
	//	/* [in] */ DXGI_FORMAT NewFormat,
	//	/* [in] */ UINT SwapChainFlags);

	//void UpdateStereoParams();
	//void RunFrameActions();
	//void AutoConvergence();
	//OverlayD3D9 *mOverlay;

	//HRESULT CreateScaledResources(D3D11_TEXTURE2D_DESC *pDesc);
	/** IUnknown **/
	//HRESULT STDMETHODCALLTYPE QueryInterface(
	//	/* [in] */ REFIID riid,
	//	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject);

	//ULONG STDMETHODCALLTYPE AddRef(void);

	ULONG STDMETHODCALLTYPE Release(void);


	/** IDXGIObject **/

	//HRESULT STDMETHODCALLTYPE SetPrivateData(
	//	/* [annotation][in] */
	//	_In_  REFGUID Name,
	//	/* [in] */ UINT DataSize,
	//	/* [annotation][in] */
	//	_In_reads_bytes_(DataSize)  const void *pData);

	//HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(
	//	/* [annotation][in] */
	//	_In_  REFGUID Name,
	//	/* [annotation][in] */
	//	_In_  const IUnknown *pUnknown);

	//HRESULT STDMETHODCALLTYPE GetPrivateData(
	//	/* [annotation][in] */
	//	_In_  REFGUID Name,
	//	/* [annotation][out][in] */
	//	_Inout_  UINT *pDataSize,
	//	/* [annotation][out] */
	//	_Out_writes_bytes_(*pDataSize)  void *pData);

	//HRESULT STDMETHODCALLTYPE GetParent(
	//	/* [annotation][in] */
	//	_In_  REFIID riid,
	//	/* [annotation][retval][out] */
	//	_Out_  void **ppParent);


	/** IDXGIDeviceSubObject **/

	//HRESULT STDMETHODCALLTYPE GetDevice(
	//	/* [annotation][in] */
	//	_In_  REFIID riid,
	//	/* [annotation][retval][out] */
	//	_Out_  void **ppDevice);


	/** IDXGISwapChain **/

	HRESULT STDMETHODCALLTYPE Present(
		/* [in] */ UINT SyncInterval,
		/* [in] */ UINT Flags);

	//HRESULT STDMETHODCALLTYPE GetBuffer(
	//	/* [in] */ UINT Buffer,
	//	/* [annotation][in] */
	//	_In_  REFIID riid,
	//	/* [annotation][out][in] */
	//	_Out_  void **ppSurface);

	HRESULT STDMETHODCALLTYPE SetFullscreenState(
		/* [in] */ BOOL Fullscreen,
		/* [annotation][in] */
		_In_opt_  IDXGIOutput *pTarget);

	HRESULT STDMETHODCALLTYPE GetFullscreenState(
		/* [annotation][out] */
		_Out_opt_  BOOL *pFullscreen,
		/* [annotation][out] */
		_Out_opt_  IDXGIOutput **ppTarget);

	//HRESULT STDMETHODCALLTYPE GetDesc(
	//	/* [annotation][out] */
	//	_Out_  DXGI_SWAP_CHAIN_DESC *pDesc);

	HRESULT STDMETHODCALLTYPE ResizeBuffers(
		/* [in] */ UINT BufferCount,
		/* [in] */ UINT Width,
		/* [in] */ UINT Height,
		/* [in] */ DXGI_FORMAT NewFormat,
		/* [in] */ UINT SwapChainFlags);

	HRESULT STDMETHODCALLTYPE ResizeTarget(
		/* [annotation][in] */
		_In_  const DXGI_MODE_DESC *pNewTargetParameters);

	//HRESULT STDMETHODCALLTYPE GetContainingOutput(
	//	/* [annotation][out] */
	//	_Out_  IDXGIOutput **ppOutput);

	//HRESULT STDMETHODCALLTYPE GetFrameStatistics(
	//	/* [annotation][out] */
	//	_Out_  DXGI_FRAME_STATISTICS *pStats);

	//HRESULT STDMETHODCALLTYPE GetLastPresentCount(
	//	/* [annotation][out] */
	//	_Out_  UINT *pLastPresentCount);


	/** IDXGISwapChain1 **/

	//HRESULT STDMETHODCALLTYPE GetDesc1(
	//	/* [annotation][out] */
	//	_Out_  DXGI_SWAP_CHAIN_DESC1 *pDesc);

	//HRESULT STDMETHODCALLTYPE GetFullscreenDesc(
	//	/* [annotation][out] */
	//	_Out_  DXGI_SWAP_CHAIN_FULLSCREEN_DESC *pDesc);

	//HRESULT STDMETHODCALLTYPE GetHwnd(
	//	/* [annotation][out] */
	//	_Out_  HWND *pHwnd);

	//HRESULT STDMETHODCALLTYPE GetCoreWindow(
	//	/* [annotation][in] */
	//	_In_  REFIID refiid,
	//	/* [annotation][out] */
	//	_Out_  void **ppUnk);

	HRESULT STDMETHODCALLTYPE Present1(
		/* [in] */ UINT SyncInterval,
		/* [in] */ UINT PresentFlags,
		/* [annotation][in] */
		_In_  const DXGI_PRESENT_PARAMETERS *pPresentParameters);

	//BOOL STDMETHODCALLTYPE IsTemporaryMonoSupported(void);

	//HRESULT STDMETHODCALLTYPE GetRestrictToOutput(
	//	/* [annotation][out] */
	//	_Out_  IDXGIOutput **ppRestrictToOutput);

	//HRESULT STDMETHODCALLTYPE SetBackgroundColor(
	//	/* [annotation][in] */
	//	_In_  const DXGI_RGBA *pColor);

	//HRESULT STDMETHODCALLTYPE GetBackgroundColor(
	//	/* [annotation][out] */
	//	_Out_  DXGI_RGBA *pColor);

	//HRESULT STDMETHODCALLTYPE SetRotation(
	//	/* [annotation][in] */
	//	_In_  DXGI_MODE_ROTATION Rotation);

	//HRESULT STDMETHODCALLTYPE GetRotation(
	//	/* [annotation][out] */
	//	_Out_  DXGI_MODE_ROTATION *pRotation);
};
