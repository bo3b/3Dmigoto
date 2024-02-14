#pragma once
#include "HackerContextDirectMode.h"
#include "HookedResource.h"
class HackerTexture3D;
class HackerTexture1D;
//DEFINE_GUID(IID_HackerTexture,
//	0x2b14cd85, 0xc04e, 0x4235, 0x86, 0x17, 0x58, 0x98, 0x88, 0x66, 0xa0, 0xb6);
static bool stereo_rendertarget(UINT Width, UINT Height)
{
	if (Width == Height)
	{
		switch (G->gSurfaceSquareCreateMode)
		{
		case SquareSurfaceStereoMode::DeferredOnly:
			return false;
		case SquareSurfaceStereoMode::RenderTargetsGreaterThanRes:
		case SquareSurfaceStereoMode::GreaterThanRes:
			if (Width >= (UINT)G->mResolutionInfo.width)
				return true;
			break;
		case SquareSurfaceStereoMode::RenderTargetsNonSmall:
		case SquareSurfaceStereoMode::NonSmall:
			if (Width >= SMALL_WIDTH)
				return true;
			break;
		}
	}
	else {
		//if (G->gMono4x1Ratio)
		//{
		//	if ((Height * 4) == Width || (Width * 4) == Height)
		//		return false;
		//}
		if (G->stereo_aspect_ratio_restrict_to_game_res)
		{
			if (((float)Width / (float)Height) != ((float)G->mResolutionInfo.width / (float)G->mResolutionInfo.height))
				return false;
		}
		else {
			for (int x = 0; x < G->excluded_stereo_aspect_ratios.size(); x++)
			{
				if (((float)Width / (float)Height) == G->excluded_stereo_aspect_ratios[x])
					return false;
			}
		}
		switch (G->gSurfaceCreateMode)
		{
		case SurfaceStereoMode::RenderTargetsNonSmall:
		case SurfaceStereoMode::Tex2D3DNonSmall:
			if (Height >= SMALL_HEIGHT && Width >= SMALL_WIDTH)
				return true;
			break;
		case SurfaceStereoMode::AllRenderTargets:
			return true;
		default:
			if (Height >= (UINT)G->mResolutionInfo.height && Width >= (UINT)G->mResolutionInfo.width)
				return true;
		}
	}
	return false;
}
static bool upscale_render_target_to_array(unsigned width, unsigned height)
{
	if (width == height)
	{
		if (width < SMALL_WIDTH)
			return false;
	}
	else {
		// Exclude very small resolutions:
		if (width < SMALL_WIDTH || height < SMALL_HEIGHT)
			return false;

		//if (G->gMono4x1Ratio)
		//{
		//	// Special case for WATCH_DOGS2 1.09.154 update, which creates 16384 x 4096
		//	// shadow maps on ultra that are mistaken for the resolution. I don't
		//	// think that 4 is ever a valid aspect radio, so exclude it:
		//	if (width == height * 4)
		//		return false;

		//	//GTA V seems to do something simlar, but with a height 4x the width
		//	if (height == width * 4)
		//		return false;
		//}
		for (int x = 0; x < G->excluded_stereo_aspect_ratios.size(); x++)
		{
			if (((float)width / (float)height) == G->excluded_stereo_aspect_ratios[x])
				return false;
		}
	}
	return true;
}
static bool possibly_stereo_resource(unsigned width, unsigned height)
{
	if (width == height)
	{
		switch (G->gSurfaceSquareCreateMode)
		{
		case SquareSurfaceStereoMode::RenderTargetsGreaterThanRes:
		case SquareSurfaceStereoMode::GreaterThanRes:
			if (width < SMALL_WIDTH)
				return false;
			break;
		default:
			return false;
		}
	}
	else {
		// Exclude very small resolutions:
		if (SMALL_WIDTH < 640 || SMALL_HEIGHT < 480)
			return false;
		//if (G->gMono4x1Ratio)
		//{
		//	// Special case for WATCH_DOGS2 1.09.154 update, which creates 16384 x 4096
		//	// shadow maps on ultra that are mistaken for the resolution. I don't
		//	// think that 4 is ever a valid aspect radio, so exclude it:
		//	if (width == height * 4)
		//		return false;

		//	//GTA V seems to do something simlar, but with a height 4x the width
		//	if (height == width * 4)
		//		return false;
		//}
		for (int x = 0; x < G->excluded_stereo_aspect_ratios.size(); x++)
		{
			if (((float)width / (float)height) == G->excluded_stereo_aspect_ratios[x])
				return false;
		}
	}
	return true;
}
static int GetNumMipLevels(int width, int height)
{
	int numLevels = 1;
	while ((width > 1) || (height > 1))
	{
		width = max(width / 2, 1);
		height = max(height / 2, 1);
		++numLevels;
	}

	return numLevels;
}
enum RenderTargetStereoMode
{
	Array,
	Duplication
};
class HackerResource
{
protected:
	bool m_is_stereo;
	void Delete();
	HackerResource* hackerResource();
	//SurfaceCreateMode mCreateMode;
public:
	INT geo11Ref;
	//bool m_is_back_buffer;
	bool m_possibly_stereo;
	//D3D11_RESOURCE_DIMENSION resourceDim;
	bool m_init_deferred_views;
	//virtual HRESULT STDMETHODCALLTYPE QueryInterface(
	//		/* [in] */ REFIID riid,
	//		/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR* __RPC_FAR* ppvObject) = 0;

	//virtual ULONG STDMETHODCALLTYPE AddRef(void) = 0;

	//virtual ULONG STDMETHODCALLTYPE Release(void) = 0;

	//virtual void STDMETHODCALLTYPE GetDevice(
	//	/* [annotation] */
	//	_Outptr_  ID3D11Device** ppDevice) = 0;

	//virtual HRESULT STDMETHODCALLTYPE GetPrivateData(
	//	/* [annotation] */
	//	_In_  REFGUID guid,
	//	/* [annotation] */
	//	_Inout_  UINT* pDataSize,
	//	/* [annotation] */
	//	_Out_writes_bytes_opt_(*pDataSize)  void* pData) = 0;

	//virtual HRESULT STDMETHODCALLTYPE SetPrivateData(
	//	/* [annotation] */
	//	_In_  REFGUID guid,
	//	/* [annotation] */
	//	_In_  UINT DataSize,
	//	/* [annotation] */
	//	_In_reads_bytes_opt_(DataSize)  const void* pData) = 0;

	//virtual HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(
	//	/* [annotation] */
	//	_In_  REFGUID guid,
	//	/* [annotation] */
	//	_In_opt_  const IUnknown* pData) = 0;

	//virtual void STDMETHODCALLTYPE GetType(
	//	/* [annotation] */
	//	_Out_  D3D11_RESOURCE_DIMENSION* pResourceDimension) = 0;

	//virtual void STDMETHODCALLTYPE SetEvictionPriority(
	//	/* [annotation] */
	//	_In_  UINT EvictionPriority) = 0;

	//virtual UINT STDMETHODCALLTYPE GetEvictionPriority(void) = 0;

	RenderTargetStereoMode m_rt_stereo_mode;
	//ID3D11Resource* mOrigResource;
	//ID3D11Resource* mRightResource;
	HackerDeviceDirectMode* mHackerDevice;

	UINT mip_levels;
	UINT array_size;
	UINT height;
	UINT width;

	std::vector<HackerRenderTargetView*> mRTVs;
	std::vector<HackerUnorderedAccessView*> mUAVs;
	std::vector<HackerDepthStencilView*> mDSVs;
	std::vector<HackerShaderResourceView*> mSRVs;

	CRITICAL_SECTION mRTVsCS;
	CRITICAL_SECTION mUAVsCS;
	CRITICAL_SECTION mDSVsCS;
	CRITICAL_SECTION mSRVsCS;

	HackerResource(HackerDeviceDirectMode* pHackerDevice, RenderTargetStereoMode rt_stereo_mode, bool is_stereo, UINT mipLevels, UINT array_size, UINT height, UINT width, ID3D11Resource* pOrigResource, ID3D11Resource* pRightResource, bool stereoAllowed, bool dm_game_3dvision_fix_stereo_sig = false);
	
	bool is_stereo();
	void deferred_stereoize_create_views();

	bool stereoAllowed;
	bool deferredViews();

	virtual void deferred_stereoize(HackerContextDirectMode *pContext) = 0;
	virtual HRESULT CreateUnorderedAccessView(const D3D11_UNORDERED_ACCESS_VIEW_DESC* pDesc, ID3D11UnorderedAccessView **ppUAV, ID3D11UnorderedAccessView **ppUAVRight, D3D11_UNORDERED_ACCESS_VIEW_DESC *pOrigDesc);
	virtual HRESULT CreateRenderTargetView(const D3D11_RENDER_TARGET_VIEW_DESC** ppDesc, D3D11_RENDER_TARGET_VIEW_DESC *pNewDesc, ID3D11RenderTargetView** ppRTV, ID3D11RenderTargetView** ppRTVLeft, ID3D11RenderTargetView** ppRTVRight);
	virtual HRESULT CreateDepthStencilView(const D3D11_DEPTH_STENCIL_VIEW_DESC** ppDesc, D3D11_DEPTH_STENCIL_VIEW_DESC* pNewDesc, ID3D11DepthStencilView** ppDSV, ID3D11DepthStencilView** ppDSVLeft, ID3D11DepthStencilView** ppDSVRight);
	virtual void CreateShaderResourceView(const D3D11_SHADER_RESOURCE_VIEW_DESC** ppDesc, D3D11_SHADER_RESOURCE_VIEW_DESC* pNewDesc, ID3D11Resource** ppOrigResource, ID3D11ShaderResourceView** ppSRVRight, D3D11_SHADER_RESOURCE_VIEW_DESC* pRightDesc);

	bool possibleDepthBuffer;
	//HackerTexture2D *hackerTexture2D;

	ID3D11Resource* origResource;
	ID3D11Resource* rightResource;

	ID3D11Resource* wrappedResource;
	HackerBuffer* wrappedBuffer;
	HackerTexture1D* wrappedTex1D;
	HackerTexture2D* wrappedTex2D;
	HackerTexture3D* wrappedTex3D;

	bool dm_game_3dvision_fix_stereo_sig;

	ULONG AddRefGeo11();
	ULONG ReleaseGeo11();
};
