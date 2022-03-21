#include "HackerResource.h"
//#include "HackerResource.h"
//ID3D11Resource * HackerResource::get(Eye eye)
//{
//	if (eye == Eye::Right)
//		return mRightResource;
//	else
//		return mOrigResource;
//}
//ID3D11Resource * HackerResource::left_eye()
//{
//	return mOrigResource;
//}
//ID3D11Resource * HackerResource::right_eye()
//{
//	return mRightResource;
//}
//bool HackerResource::is_stereo()
//{
//	return (mRightResource != nullptr);
//}
//HackerResource::HackerResource(ID3D11Resource *pOrigResource, HackerDevice *pHackerDevice, ID3D11Resource *pRightResource)
//	: mOrigResource(pOrigResource), mHackerDevice(pHackerDevice), mRightResource(pRightResource)
//{
//
//}
#include "HackerRenderTargetView.h"
#include "HackerUnorderedAccessView.h"
#include "HackerShaderResourceView.h"
#include "HackerDepthStencilView.h"
void HackerResource::Delete()
{ 
	if (rightResource) {
		rightResource->Release();
		mHackerDevice->migotoResourceCount--;
	}
	EnterCriticalSectionPretty(&G->mResourcesLock);
	G->mResources.erase(wrappedRealResource);
	LeaveCriticalSection(&G->mResourcesLock);
	/*EnterCriticalSectionPretty(&mRTVsCS);
	for (UINT i = 0; i < mRTVs.size(); i++)
		mRTVs[i]->deferredViews = false;
	mRTVs.clear();
	LeaveCriticalSection(&mRTVsCS);
	EnterCriticalSectionPretty(&mDSVsCS);
	for (UINT i = 0; i < mDSVs.size(); i++)
		mDSVs[i]->deferredViews = false;
	mDSVs.clear();
	LeaveCriticalSection(&mDSVsCS);
	EnterCriticalSectionPretty(&mSRVsCS);
	for (UINT i = 0; i < mSRVs.size(); i++)
		mSRVs[i]->deferredViews = false;
	mSRVs.clear();
	LeaveCriticalSection(&mSRVsCS);
	EnterCriticalSectionPretty(&mUAVsCS);
	for (UINT i = 0; i < mUAVs.size(); i++)
		mUAVs[i]->deferredViews = false;
	mUAVs.clear();
	LeaveCriticalSection(&mUAVsCS);*/
}

HackerResource* HackerResource::hackerResource()
{
	return this;
}

HackerResource::HackerResource(HackerDeviceDirectMode* pHackerDevice, RenderTargetStereoMode rt_stereo_mode, bool is_stereo, UINT mip_levels, UINT array_size, UINT height, UINT width, ID3D11Resource* pOrigResource, ID3D11Resource* pRightResource, bool stereoAllowed, bool dm_game_3dvision_fix_stereo_sig)
	: //mOrigResource(pOrigResource), 
	mHackerDevice(pHackerDevice), m_rt_stereo_mode(rt_stereo_mode), m_is_stereo(is_stereo)//, mRightResource(pRightResource)
	, mip_levels(mip_levels), array_size(array_size), height(height), width(width)
	//, stereoAllowed(stereoAllowed)
	, possibleDepthBuffer(false)
	, origResource(pOrigResource)
	, rightResource(pRightResource)
	, hackerTexture2D(nullptr)
	, dm_game_3dvision_fix_stereo_sig(dm_game_3dvision_fix_stereo_sig)
	, stereoAllowed(stereoAllowed)
	//, mCreateMode(createMode)
{
	if (!mip_levels)
		mip_levels = GetNumMipLevels(width, height);
	m_init_deferred_views = deferredViews();
	if (m_init_deferred_views)
	{
		InitializeCriticalSection(&mRTVsCS);
		InitializeCriticalSection(&mUAVsCS);
		InitializeCriticalSection(&mDSVsCS);
		InitializeCriticalSection(&mSRVsCS);
	}
}

bool HackerResource::is_stereo()
{
	return m_is_stereo;
}

void HackerResource::deferred_stereoize_create_views()
{
	EnterCriticalSectionPretty(&mRTVsCS);
	LogDebug("deferred stereoize create rtvs \n");
	for (UINT i = 0; i < mRTVs.size(); i++)
	{
		HackerRenderTargetView* pRTV = mRTVs[i];
		pRTV->deferredStereoizeCreate();
		pRTV->deferredViews = false;
	}
	//mRTVs.clear();
	LeaveCriticalSection(&mRTVsCS);
	EnterCriticalSectionPretty(&mDSVsCS);
	LogDebug("deferred stereoize create dsvs \n");
	for (UINT i = 0; i < mDSVs.size(); i++)
	{
		HackerDepthStencilView* pDSV = mDSVs[i];
		pDSV->deferredStereoizeCreate();
		pDSV->deferredViews = false;
	}
	//mDSVs.clear();
	LeaveCriticalSection(&mDSVsCS);
	EnterCriticalSectionPretty(&mSRVsCS);
	LogDebug("deferred stereoize create srvs \n");
	for (UINT i = 0; i < mSRVs.size(); i++)
	{
		HackerShaderResourceView* pSRV = mSRVs[i];
		pSRV->deferredStereoizeCreate();
		pSRV->deferredViews = false;
	}
	//mSRVs.clear();
	LeaveCriticalSection(&mSRVsCS);
	EnterCriticalSectionPretty(&mUAVsCS);
	LogDebug("deferred stereoize create uavs \n");
	for (UINT i = 0; i < mUAVs.size(); i++)
	{
		HackerUnorderedAccessView* pUAV = mUAVs[i];
		pUAV->deferredStereoizeCreate();
		pUAV->deferredViews = false;
	}
	//mUAVs.clear();
	LeaveCriticalSection(&mUAVsCS);
}

//bool HackerResource::stereoAllowed
//{
//	return true;// mCreateMode != SurfaceCreateMode::Mono;
//}

bool HackerResource::deferredViews()
{
	return (m_rt_stereo_mode == RenderTargetStereoMode::Duplication && !is_stereo());
}

HRESULT HackerResource::CreateUnorderedAccessView(const D3D11_UNORDERED_ACCESS_VIEW_DESC* pDesc, ID3D11UnorderedAccessView** ppUAV, ID3D11UnorderedAccessView** ppUAVRight, D3D11_UNORDERED_ACCESS_VIEW_DESC* pOrigDesc)
{
	HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateUnorderedAccessView(origResource, pDesc, ppUAV);
	if (FAILED(hr)) {
		LogDebug(" failed to create uav %i \n", hr);
		return hr;
	}
	(*ppUAV)->GetDesc(pOrigDesc);
	if (is_stereo()) {
		hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateUnorderedAccessView(rightResource, pDesc, ppUAVRight);
		if (FAILED(hr))
			LogDebug(" failed to create right uav on duplicate %i \n", hr);
		else
			mHackerDevice->migotoResourceCount++;
	}
	return hr;
}

HRESULT HackerResource::CreateRenderTargetView(const D3D11_RENDER_TARGET_VIEW_DESC** ppDesc, D3D11_RENDER_TARGET_VIEW_DESC* pNewDesc, ID3D11RenderTargetView** ppRTV, ID3D11RenderTargetView** ppRTVLeft, ID3D11RenderTargetView** ppRTVRight)
{
	LogDebug("orig resource_handle = %p\n", origResource);
	HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateRenderTargetView(origResource, *ppDesc, ppRTV);
	if (FAILED(hr)) {
		LogDebug(" failed to create rtv %i", hr);
		return hr;
	}
	*ppRTVLeft = *ppRTV;
	if (is_stereo()) {
		hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateRenderTargetView(rightResource, *ppDesc, ppRTVRight);
		if (FAILED(hr))
			LogDebug(" failed to create right rtv %i", hr);
		else
			mHackerDevice->migotoResourceCount++;
	}
	return hr;
}

HRESULT HackerResource::CreateDepthStencilView(const D3D11_DEPTH_STENCIL_VIEW_DESC** ppDesc, D3D11_DEPTH_STENCIL_VIEW_DESC* pNewDesc, ID3D11DepthStencilView** ppDSV, ID3D11DepthStencilView** ppDSVLeft, ID3D11DepthStencilView** ppDSVRight)
{
	LogDebug("orig resource_handle = %p\n", origResource);
	HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateDepthStencilView(origResource, *ppDesc, ppDSV);
	if (FAILED(hr)) {
		LogDebug(" failed to create dsv %i", hr);
		return hr;
	}
	*ppDSVLeft = *ppDSV;
	if (is_stereo()) {
		HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateDepthStencilView(rightResource, *ppDesc, ppDSVRight);
		if (FAILED(hr))
			LogDebug(" failed to create right dsv %i", hr);
		else
			mHackerDevice->migotoResourceCount++;
	}
	return hr;
}

void HackerResource::CreateShaderResourceView(const D3D11_SHADER_RESOURCE_VIEW_DESC** ppDesc, D3D11_SHADER_RESOURCE_VIEW_DESC* pNewDesc, ID3D11Resource** ppOrigResource, ID3D11ShaderResourceView** ppSRVRight, D3D11_SHADER_RESOURCE_VIEW_DESC* pRightDesc)
{
	HRESULT hr;
	*ppOrigResource = origResource;
	if (rightResource)
	{
		hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(rightResource, *ppDesc, ppSRVRight);
		if (FAILED(hr))
			LogDebug(" failed to create right srv %i", hr);
		else
			mHackerDevice->migotoResourceCount++;
	}
}

//bool HackerResource::possibleDepthBuffer()
//{
//	return false;
//}

//HackerTexture2D* HackerResource::hackerTexture2D()
//{
//	return nullptr;
//}

//bool HackerResource::dm_game_3dvision_fix_stereo_sig()
//{
//	LogDebug("HackerResource::dm_game_3dvision_fix_stereo_sig - %i\n", 0);
//	return false;
//}
