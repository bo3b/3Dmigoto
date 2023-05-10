#pragma once

//#include "HackerDevice.h"
//#include "HackerContextDirectMode.h"
//#include "HackerTexture2D.h"
#include "Overlay.h"

#include <dxgi1_6.h>
#ifndef _WIN64
#undef SPATIAL_LABS
#endif
#ifdef SPATIAL_LABS
#include "sr/sense/eyetracker/eyepair.h"
#endif
// Forward references required because of circular references from the
// other 'Hacker' objects.
class HackerDeviceDirectMode;
class HackerContextDirectMode;
class HackerDevice;
class HackerContext;
class HackerBackBuffer;
class BaseOverlay;
//class OverlayD3D9;
struct State
{
	State(UINT UAVSlotCount) : om_state(OMState(UAVSlotCount)) {};
	OMState om_state;
	UINT num_viewports = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
	D3D11_VIEWPORT viewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
	UINT num_scissor_rects = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
	RECT scissor_rects[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
	ID3D11BlendState* blend_state = nullptr;
	FLOAT blend_factor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	UINT sample_mask = 0;
	ID3D11DepthStencilState* ds_state = nullptr;
	UINT stencil_ref = 0;
	D3D11_PRIMITIVE_TOPOLOGY topology = D3D11_PRIMITIVE_TOPOLOGY::D3D10_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;

	UINT vertex_num_class_instances = 0;
	ID3D11ClassInstance* vertex_class_instances[256];
	ID3D11VertexShader* vertex_shader = nullptr;

	UINT pixel_num_class_instances = 0;
	ID3D11ClassInstance* pixel_class_instances[256];
	ID3D11PixelShader* pixel_shader = nullptr;

	UINT compute_num_class_instances = 0;
	ID3D11ClassInstance* compute_class_instances[256];
	ID3D11ComputeShader* compute_shader = nullptr;

	ID3D11ShaderResourceView* pst100 = nullptr;
	ID3D11ShaderResourceView* cst127 = nullptr;
	ID3D11UnorderedAccessView* u7 = nullptr;
};

void InstallWindowPosHooks();
void ActualOrigSwapChainWidthHeight(UINT* pWidth, UINT* pHeight, IDXGISwapChain* pSwapchain);

void ForceDisplayMode(DXGI_MODE_DESC* BufferDesc, bool upscaling);
DXGI_SWAP_CHAIN_DESC desc1ToDesc(DXGI_SWAP_CHAIN_DESC1* pDesc, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC* pFullscreenDesc);

// -----------------------------------------------------------------------------
// Hierarchy:
//	HackerSwapChain -> IDXGISwapChain4 -> IDXGISwapChain3 -> IDXGISwapChain2 -> IDXGISwapChain1 -> IDXGISwapChain -> IDXGIDeviceSubObject -> IDXGIObject -> IUnknown

class HackerSwapChain : public IDXGISwapChain4
{
protected:
	// Allow for the highest level objects currently in use.
	// We will QueryInterface to uplevel to this whenever possible.
	// This also keeps our goal of only a single level of wrapping
	// above the highest level object we support via wrap routines.
	IDXGISwapChain4* mOrigSwapChain;

	HackerDevice* mHackerDevice;
	HackerContext* mHackerContext;

	void ProcessResolution(UINT Width, UINT Height);
	void Delete();
	std::atomic<bool> wndProcInit;
	//HRESULT Present(UINT Flags, const std::function<HRESULT()>& present);

public:
	/*virtual void dm_wrap_back_buffer(UINT i);
	DXGI_SWAP_EFFECT mOrigSwapEffect;
	UINT mOrigBufferCount;
	std::vector<HackerTexture2D*> mHackerBackBuffers;*/
	HackerSwapChain(IDXGISwapChain *pSwapChain, HackerDevice *pDevice, HackerContext *pContext);
	HackerSwapChain() : mOrigSwapChain(nullptr), mOverlay(nullptr), wndProcInit(false) {};

	void DrawOverlay();
	//~HackerSwapChain() {};

	void FrameActions() {};
	
	IDXGISwapChain* GetOrigSwapChain();
	void UpdateStereoParams();
	template<class HackerDevice, class HackerContext, class SwapChain>
	void RunFrameActions(bool draw_overlay);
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


	/** IDXGISwapChain2 **/

    HRESULT STDMETHODCALLTYPE SetSourceSize( 
        UINT Width,
        UINT Height);

    HRESULT STDMETHODCALLTYPE GetSourceSize( 
        /* [annotation][out] */ 
        _Out_  UINT *pWidth,
        /* [annotation][out] */ 
        _Out_  UINT *pHeight);

    HRESULT STDMETHODCALLTYPE SetMaximumFrameLatency( 
        UINT MaxLatency);

    HRESULT STDMETHODCALLTYPE GetMaximumFrameLatency( 
        /* [annotation][out] */ 
        _Out_  UINT *pMaxLatency);

    HANDLE STDMETHODCALLTYPE GetFrameLatencyWaitableObject( void);

    HRESULT STDMETHODCALLTYPE SetMatrixTransform( 
        const DXGI_MATRIX_3X2_F *pMatrix);

    HRESULT STDMETHODCALLTYPE GetMatrixTransform( 
        /* [annotation][out] */ 
        _Out_  DXGI_MATRIX_3X2_F *pMatrix);


	/** IDXGISwapChain3 **/

    UINT STDMETHODCALLTYPE GetCurrentBackBufferIndex( void);
    
    HRESULT STDMETHODCALLTYPE CheckColorSpaceSupport( 
        /* [annotation][in] */ 
        _In_  DXGI_COLOR_SPACE_TYPE ColorSpace,
        /* [annotation][out] */ 
        _Out_  UINT *pColorSpaceSupport);
    
    HRESULT STDMETHODCALLTYPE SetColorSpace1( 
        /* [annotation][in] */ 
        _In_  DXGI_COLOR_SPACE_TYPE ColorSpace);
    
    HRESULT STDMETHODCALLTYPE ResizeBuffers1( 
        /* [annotation][in] */ 
        _In_  UINT BufferCount,
        /* [annotation][in] */ 
        _In_  UINT Width,
        /* [annotation][in] */ 
        _In_  UINT Height,
        /* [annotation][in] */ 
        _In_  DXGI_FORMAT Format,
        /* [annotation][in] */ 
        _In_  UINT SwapChainFlags,
        /* [annotation][in] */ 
        _In_reads_(BufferCount)  const UINT *pCreationNodeMask,
        /* [annotation][in] */ 
        _In_reads_(BufferCount)  IUnknown *const *ppPresentQueue);
        

	/** IDXGISwapChain4 **/

    HRESULT STDMETHODCALLTYPE SetHDRMetaData( 
        /* [annotation][in] */ 
        _In_  DXGI_HDR_METADATA_TYPE Type,
        /* [annotation][in] */ 
        _In_  UINT Size,
        /* [annotation][size_is][in] */ 
        _In_reads_opt_(Size)  void *pMetaData);

	void wndProcInitSwapChain();
	virtual void adjustSwapChainWindow();
};


// -----------------------------------------------------------------------------

class HackerUpscalingSwapChain : public HackerSwapChain
{
protected:
    ID3D11Texture2D* mFakeBackBuffer;
    DXGI_FORMAT      mActualBBFormat;

    //DWORD GAME_WINDOW_STYLE;
    //DWORD GAME_WINDOW_STYLEEX;

    void Delete();

public:
	UINT             mActualBBWidth;
	UINT             mActualBBHeight;
	IDXGISwapChain1* mFakeSwapChain1;
	HackerUpscalingSwapChain(IDXGISwapChain *pSwapChain, HackerDevice *pHackerDevice, HackerContext *pHackerContext,
		DXGI_SWAP_CHAIN_DESC* pFakeSwapChainDesc, UINT newWidth, UINT newHeight);
	HackerUpscalingSwapChain(IDXGISwapChain *pSwapChain, HackerDevice *pHackerDevice, HackerContext *pHackerContext,
		DXGI_SWAP_CHAIN_DESC1* pFakeSwapChainDesc, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC *pFakeFullscreenDesc,
		UINT newWidth, UINT newHeight);

	HackerUpscalingSwapChain(IDXGISwapChain* pSwapChain, HackerDeviceDirectMode* pHackerDevice, HackerContextDirectMode* pHackerContext,
		DXGI_SWAP_CHAIN_DESC* pFakeSwapChainDesc, UINT newWidth, UINT newHeight);
	HackerUpscalingSwapChain(IDXGISwapChain* pSwapChain, HackerDeviceDirectMode* pHackerDevice, HackerContextDirectMode* pHackerContext,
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

	void adjustSwapChainWindow() override;
};
#ifdef SPATIAL_LABS
class EyeTrackerListener;
#endif
class HackerSwapChainDirectMode : public HackerUpscalingSwapChain
{
protected:
	void Autoconvergence();
	void UpdateStereoParamsShader();
	void ProcessResolution(UINT Width, UINT Height);
	void Delete();
	void HudDetectionTex();
	int mUpscaling;
	//HRESULT Present(UINT Flags, const std::function<HRESULT()>& present);
private:
#ifdef SPATIAL_LABS
	EyeTrackerListener *mEyeTrackerListener;
	SR_eyePair mLatestEyePair;
	bool mLatestEyePairDirty;
#endif
	bool mOrigUAV;
	bool mOrigSRV;
	bool mUAV;
	bool mUAVUpdateThisFrame;
	int mUAVWasStillDrawingCount;
	bool mPrevConvDirty;

	float start_of_frame_final_sep;
	float start_of_frame_conv;

    HRESULT ResizeFakeSwapChain(UINT BufferCount,
		/* [in] */ UINT Width,
		/* [in] */ UINT Height,
		/* [in] */ DXGI_FORMAT NewFormat,
		/* [in] */ UINT SwapChainFlags);
	//void RunFrameActions();
	void NearestW();
	void AutoconvergenceUAV();
	void NearestWUAV();
	void Init(HackerDeviceDirectMode* pHackerDevice, HackerContextDirectMode* pHackerContext);
	State state;
	
public:
	HackerDeviceDirectMode* mHackerDeviceDM;
	HackerContextDirectMode* mHackerContextDM;
	void dm_wrap_back_buffer(UINT i, UINT Width, UINT Height);

	ID3D11Texture2D* mRealBackBuffer;
	ID3D11RenderTargetView* mRealBackBufferRenderTargetView;
	ID3D11ShaderResourceView* mFakeBackBufferShaderResourceViewLeft;
	ID3D11ShaderResourceView* mFakeBackBufferShaderResourceViewRight;
	ID3D11ShaderResourceView* mFakeBackBufferShaderResourceView;

	ID3D11RenderTargetView* mOverlayRTVLeft;
	ID3D11RenderTargetView* mOverlayRTVRight;
	ID3D11UnorderedAccessView* mRealBackBufferUnorderedAccessView;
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

	
	HackerSwapChainDirectMode(IDXGISwapChain* pSwapChain, HackerDeviceDirectMode* pHackerDeviceDM, HackerContextDirectMode* pHackerContextDM, DXGI_SWAP_CHAIN_DESC* pFakeSwapChainDesc, UINT OrigBufferCount, UINT newWidth, UINT newHeight, DXGI_SWAP_CHAIN_DESC* overrideSwapChainDesc, int upscaling);
    HackerSwapChainDirectMode(IDXGISwapChain* pSwapChain, HackerDeviceDirectMode* pHackerDeviceDM, HackerContextDirectMode* pHackerContextDM, DXGI_SWAP_CHAIN_DESC1* pFakeSwapChainDesc, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC* pFakeFullscreenDesc, UINT OrigBufferCount, UINT newWidth, UINT newHeight, DXGI_SWAP_CHAIN_DESC1* overrideSwapChainDesc, int upscaling);

    HackerSwapChainDirectMode(IDXGISwapChain* pSwapChain, HackerDeviceDirectMode* pHackerDeviceDM, HackerContextDirectMode* pHackerContextDM, DXGI_SWAP_CHAIN_DESC* pDesc, UINT width, UINT height, int upscaling);

	void DrawOverlay();

	void SaveState();
	void RestoreState();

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

	void adjustSwapChainWindow() override;
};

