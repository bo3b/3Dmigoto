#include "HackerShaderResourceView.h"
#include "HackerTexture2D.h"
void HackerShaderResourceView::Delete()
{
	//HackerView::Delete();
	LogDebug("HackerShaderResourceView::Delete this=%p\n", this);
	//ULONG ulRef = mOrigShaderResourceView->Release();
	//LogDebug("HackerShaderResourceView::Release counter=%d, this=%p\n", ulRef, this);

	//if (ulRef <= 0)
	//{
	//	if (!gLogDebug)
	//		LogInfo("HackerShaderResourceView::Release counter=%d, this=%p\n", ulRef, this);
		if (mRightShaderResourceView) {
			mRightShaderResourceView->Release();
			mHackerDevice->migotoResourceCount--;
		}
		if (mHackerResource)
		{
			if (mHackerResource->m_init_deferred_views)
			{
				EnterCriticalSectionPretty(&mHackerResource->mSRVsCS);
				if (deferredViews)
				{
					auto it = std::find(mHackerResource->mSRVs.begin(), mHackerResource->mSRVs.end(), this);
					if (it != mHackerResource->mSRVs.end())
						mHackerResource->mSRVs.erase(it);
				}
				LeaveCriticalSection(&mHackerResource->mSRVsCS);
			}
			mHackerResource->ReleaseGeo11();
		}
		LogDebug("  deleting self\n");
		delete this;
		//return 0L;
	//}
	//return ulRef;
}
//void HackerShaderResourceView::deferred_stereoize(HackerTexture2D * pHackerTexture2D)
//{
//
//}
//static ID3D11ShaderResourceView *create_right(HackerDevice *pHackerDevice, StereoTexture2D *pStereoTexture2D, const D3D11_SHADER_RESOURCE_VIEW_DESC *pDesc)
//{
//	if (!pStereoTexture2D)
//		return nullptr;
//	ID3D11ShaderResourceView* right = nullptr;
//	pHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(pStereoTexture2D->mRightTexture2D, pDesc, &right);
//	return right;
//}
ID3D11ShaderResourceView * HackerShaderResourceView::get(Eye eye)
{
	if (eye == Eye::Right)
		return get_right();
	else
		return mOrigShaderResourceView;
}
ID3D11ShaderResourceView * HackerShaderResourceView::get_right()
{
	if (mRightShaderResourceView)
		return mRightShaderResourceView;
	else
	{
		if (mHackerResource->rightResource)
		{
			D3D11_SHADER_RESOURCE_VIEW_DESC desc;
			mOrigShaderResourceView->GetDesc(&desc);
			HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(mHackerResource->rightResource, &desc, &mRightShaderResourceView);
			if (FAILED(hr))
				LogDebug("failed to create right srv - %i \n", hr);
			else
				mHackerDevice->migotoResourceCount++;
		}
		else {
			HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(mHackerResource->origResource, &right_desc, &mRightShaderResourceView);
			if (FAILED(hr))
				LogDebug("failed to create right srv - %i \n", hr);
			else
				mHackerDevice->migotoResourceCount++;
		}
		rightView = mRightShaderResourceView;
		return mRightShaderResourceView;
	}
}
void HackerShaderResourceView::deferredStereoizeCreate()
{
	if (mRightShaderResourceView)
		return;
	//if (mHackerResource->rightResource)
	//{
		D3D11_SHADER_RESOURCE_VIEW_DESC desc;
		mOrigShaderResourceView->GetDesc(&desc);
		HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(mHackerResource->rightResource, &desc, &mRightShaderResourceView);
		if (FAILED(hr))
			LogDebug("failed to create right srv - %i \n", hr);
		else {
			mHackerDevice->migotoResourceCount++;
			rightView = mRightShaderResourceView;
		}
	/*}
	else if (mHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Array){
		HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(mHackerResource->origResource, &right_desc, &mRightShaderResourceView);
		if (FAILED(hr))
			LogDebug("failed to create right srv - %i \n", hr);
		else
			mHackerDevice->migotoResourceCount++;
	}*/
	//mRightView = mRightShaderResourceView;
}
//
//ID3D11ShaderResourceView * HackerShaderResourceView::left_eye()
//{
//	return mOrigShaderResourceView;
//}
//
//ID3D11ShaderResourceView * HackerShaderResourceView::right_eye()
//{
//	return mRightShaderResourceView;
//}
//ID3D11ShaderResourceView * HackerShaderResourceView::orig()
//{
//	return mOrigShaderResourceView;
//}

//ID3D11ShaderResourceView * HackerShaderResourceView::binding(HackerContext *hackerContext, UINT slot, Eye eye)
//{
//	if (is_stereo())
//	{
//		hackerContext->bound_stereo_resources.emplace(slot, this);
//		if (eye == Eye::Right)
//			return mRightShaderResourceView;
//		else
//			return mOrigShaderResourceView;
//	}
//	else {
//
//		return mOrigShaderResourceView;
//	}
//}

HackerShaderResourceView::HackerShaderResourceView(ID3D11ShaderResourceView *pShaderResourceView, HackerDeviceDirectMode* pHackerDevice, HackerResource *pHackerResource, ID3D11ShaderResourceView *pRightShaderResourceView, D3D11_SHADER_RESOURCE_VIEW_DESC *pRightDesc)//StereoTexture2D *pStereoTexture2D, const D3D11_SHADER_RESOURCE_VIEW_DESC *pDesc)
	: HackerView(pHackerDevice, pHackerResource, pShaderResourceView, pRightShaderResourceView), mOrigShaderResourceView(pShaderResourceView), right_desc(pRightDesc ? *pRightDesc : D3D11_SHADER_RESOURCE_VIEW_DESC()), mRightShaderResourceView(pRightShaderResourceView)//,// mEyeLastBoundAsInput(BoundEye::Unbound)
	//, hud_aspect_ratio(false)
	//, hud_render_target(false)
	//, hud_aspect_ratio_only(false)
	//, hud_render_target_only(false)
{
	if (pHackerResource) {
		pHackerResource->AddRefGeo11();
		if (deferredViews)
		{
			EnterCriticalSectionPretty(&pHackerResource->mSRVsCS);
			pHackerResource->mSRVs.emplace_back(this);
			LeaveCriticalSection(&pHackerResource->mSRVsCS);
		}
	}
	//if (G->dm_hud_detection > 0)
	//{
	//	ID3D11Resource* pRes = nullptr;
	//	pShaderResourceView->GetResource(&pRes);
	//	D3D11_RESOURCE_DIMENSION dim;
	//	pRes->GetType(&dim);
	//	D3D11_BUFFER_DESC bufDesc;
	//	D3D11_TEXTURE1D_DESC tex1DDesc;
	//	D3D11_TEXTURE2D_DESC tex2DDesc;
	//	D3D11_TEXTURE3D_DESC tex3DDesc;
	//	switch (dim)
	//	{
	//	//case D3D11_RESOURCE_DIMENSION::D3D11_RESOURCE_DIMENSION_BUFFER:
	//	//	reinterpret_cast<ID3D11Buffer*>(pRes)->GetDesc(&bufDesc);
	//	//	render_texture = ((bufDesc.BindFlags & D3D11_BIND_FLAG::D3D11_BIND_DEPTH_STENCIL) || (bufDesc.BindFlags & D3D11_BIND_FLAG::D3D11_BIND_RENDER_TARGET) || (bufDesc.BindFlags & D3D11_BIND_FLAG::D3D11_BIND_UNORDERED_ACCESS));
	//	//	break;
	//	//case D3D11_RESOURCE_DIMENSION::D3D11_RESOURCE_DIMENSION_TEXTURE1D:
	//	//	reinterpret_cast<ID3D11Texture1D*>(pRes)->GetDesc(&tex1DDesc);
	//	//	render_texture = ((tex1DDesc.BindFlags & D3D11_BIND_FLAG::D3D11_BIND_DEPTH_STENCIL) || (tex1DDesc.BindFlags & D3D11_BIND_FLAG::D3D11_BIND_RENDER_TARGET) || (bufDesc.BindFlags & D3D11_BIND_FLAG::D3D11_BIND_UNORDERED_ACCESS));
	//	//	break;
	//	case D3D11_RESOURCE_DIMENSION::D3D11_RESOURCE_DIMENSION_TEXTURE2D:
	//		reinterpret_cast<ID3D11Texture2D*>(pRes)->GetDesc(&tex2DDesc);
	//		//if ((((float)tex2DDesc.Width / (float)tex2DDesc.Height) == (float)G->mResolutionInfo.width / (float)G->mResolutionInfo.height))
	//		//	hud_aspect_ratio_only = true;
	//		//if (hud_aspect_ratio_only || tex2DDesc.Height > 360 || tex2DDesc.Width > 640)
	//		//	hud_aspect_ratio = true;
	//		//hud_render_target = ((tex2DDesc.BindFlags & D3D11_BIND_FLAG::D3D11_BIND_DEPTH_STENCIL) || (tex2DDesc.BindFlags & D3D11_BIND_FLAG::D3D11_BIND_RENDER_TARGET) || (tex2DDesc.BindFlags & D3D11_BIND_FLAG::D3D11_BIND_UNORDERED_ACCESS));// = ((tex2DDesc.BindFlags & D3D11_BIND_FLAG::D3D11_BIND_DEPTH_STENCIL) || (tex2DDesc.BindFlags & D3D11_BIND_FLAG::D3D11_BIND_RENDER_TARGET) || (bufDesc.BindFlags & D3D11_BIND_FLAG::D3D11_BIND_UNORDERED_ACCESS));
	//		//if (hud_aspect_ratio && hud_render_target)
	//		//	hud_render_target = ((tex2DDesc.BindFlags & D3D11_BIND_FLAG::D3D11_BIND_DEPTH_STENCIL) || (tex2DDesc.BindFlags & D3D11_BIND_FLAG::D3D11_BIND_RENDER_TARGET) || (tex2DDesc.BindFlags & D3D11_BIND_FLAG::D3D11_BIND_UNORDERED_ACCESS));
	//		if ((((float)tex2DDesc.Width / (float)tex2DDesc.Height) == (float)G->mResolutionInfo.width / (float)G->mResolutionInfo.height) || tex2DDesc.Height > 360 || tex2DDesc.Width > 640)
	//			hud_aspect_ratio = true;
	//		if (hud_aspect_ratio)
	//			hud_render_target = ((tex2DDesc.BindFlags & D3D11_BIND_FLAG::D3D11_BIND_DEPTH_STENCIL) || (tex2DDesc.BindFlags & D3D11_BIND_FLAG::D3D11_BIND_RENDER_TARGET) || (tex2DDesc.BindFlags & D3D11_BIND_FLAG::D3D11_BIND_UNORDERED_ACCESS));
	//		break;
	//	/*case D3D11_RESOURCE_DIMENSION::D3D11_RESOURCE_DIMENSION_TEXTURE3D:
	//		reinterpret_cast<ID3D11Texture3D*>(pRes)->GetDesc(&tex3DDesc);
	//		render_texture = ((tex3DDesc.BindFlags & D3D11_BIND_FLAG::D3D11_BIND_DEPTH_STENCIL) || (tex3DDesc.BindFlags & D3D11_BIND_FLAG::D3D11_BIND_RENDER_TARGET) || (bufDesc.BindFlags & D3D11_BIND_FLAG::D3D11_BIND_UNORDERED_ACCESS));
	//		break;*/
	//	}
	//	pRes->Release();
	//}
	/*if (!pRightShaderResourceView && pHackerTexture2D && pHackerTexture2D->is_stereo())
	{
		HRESULT hr = pHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(pHackerTexture2D->mOrigTexture2D, pRightDesc, &mRightShaderResourceView);
		if (FAILED(hr))
			LogDebug("failed to create right srv - %i \n", hr);
		mRightView = mRightShaderResourceView;
	}*/
//mRightShaderResourceView = create_right(pHackerDevice, pStereoTexture2D, pDesc);
//mRightView = mRightShaderResourceView;
}

HRESULT STDMETHODCALLTYPE HackerShaderResourceView::QueryInterface(
	/* [in] */ REFIID riid,
	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject)
{
	if (ppvObject && IsEqualIID(riid, IID_HackerView))
	{
		//migoto call
		*ppvObject = hackerView();
		return S_OK;
	}
	LogDebug("HackerShaderResourceView::QueryInterface(%p) called with IID: %s\n", this, NameFromIID(riid).c_str());

	HRESULT hr = mOrigShaderResourceView->QueryInterface(riid, ppvObject);
	if (FAILED(hr))
	{
		LogInfo("  failed result = %x for %p\n", hr, ppvObject);
		return hr;
	}

	// No need for further checks of null ppvObject, as it could not have successfully
	// called the original in that case.

	if (riid == __uuidof(ID3D11ShaderResourceView))
	{
		*ppvObject = this;
		LogDebug("  return HackerShaderResourceView(%p) wrapper of %p\n", this, mOrigShaderResourceView);
	}

	LogDebug("  returns result = %x for %p\n", hr, *ppvObject);
	return hr;
}
STDMETHODIMP_(ULONG) HackerShaderResourceView::AddRef(THIS)
{
	LogDebug("HackerShaderResourceView::AddRef this=%p\n", this);
	return mOrigShaderResourceView->AddRef();
		//HackerView::AddRef();// mOrigShaderResourceView->AddRef();
}

STDMETHODIMP_(ULONG) HackerShaderResourceView::Release(THIS)
{
	LogDebug("HackerShaderResourceView::Release this=%p\n", this);
	//return HackerView::Release();
	ULONG ulRef = mOrigShaderResourceView->Release();
	if (ulRef == 0)
	{
		Delete();
	}
	return ulRef;
	/*ULONG ulRef = mOrigShaderResourceView->Release();
	LogDebug("HackerShaderResourceView::Release counter=%d, this=%p\n", ulRef, this);

	if (ulRef <= 0)
	{
		if (!gLogDebug)
			LogInfo("HackerShaderResourceView::Release counter=%d, this=%p\n", ulRef, this);
		if (mRightShaderResourceView) {
			mRightShaderResourceView->Release();
			mHackerDevice->migotoResourceCount--;
		}
		LogInfo("  deleting self\n");
		delete this;
		return 0L;
	}
	return ulRef;*/
}
STDMETHODIMP_(void) HackerShaderResourceView::GetDevice(THIS_
	/* [annotation] */
	__out  ID3D11Device **ppDevice)
{
	LogDebug("HackerShaderResourceView::GetDevice(%p) returns %p\n", this, mHackerDevice);

	// Fix ref counting bug that slowly eats away at the device until we
	// crash. In FC4 this can happen after about 10 minutes, or when
	// running in windowed mode during launch.

	// Follow our rule of always calling the original call first to ensure that
	// any side-effects (including ref counting) are activated.
	mOrigShaderResourceView->GetDevice(ppDevice);

	// Return our wrapped device though.
	if (!(G->enable_hooks & EnableHooks::DEVICE))
		*ppDevice = mHackerDevice;
}

STDMETHODIMP HackerShaderResourceView::GetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__inout  UINT *pDataSize,
	/* [annotation] */
	__out_bcount_opt(*pDataSize)  void *pData)
{
	LogDebug("HackerShaderResourceView::GetPrivateData(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigShaderResourceView->GetPrivateData(guid, pDataSize, pData);
	LogDebug("  returns result = %x, DataSize = %d\n", hr, *pDataSize);

	return hr;
}

STDMETHODIMP HackerShaderResourceView::SetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in  UINT DataSize,
	/* [annotation] */
	__in_bcount_opt(DataSize)  const void *pData)
{
	LogInfo("HackerShaderResourceView::SetPrivateData(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());
	LogInfo("  DataSize = %d\n", DataSize);

	HRESULT hr = mOrigShaderResourceView->SetPrivateData(guid, DataSize, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

STDMETHODIMP HackerShaderResourceView::SetPrivateDataInterface(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in_opt  const IUnknown *pData)
{
	LogInfo("HackerShaderResourceView::SetPrivateDataInterface(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigShaderResourceView->SetPrivateDataInterface(guid, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}
void STDMETHODCALLTYPE HackerShaderResourceView::GetResource(THIS_
	/* [annotation] */
	_Outptr_  ID3D11Resource **ppResource)
{
	LogDebug("HackerShaderResourceView::GetResource(%p) \n", this);
	//mOrigShaderResourceView->GetResource(ppResource);
	//mHackerResource->origResource->AddRef();
	//*ppResource = mHackerResource;
	if (mHackerResource) {
		mHackerResource->origResource->AddRef();
		*ppResource = mHackerResource->wrappedResource;
	}
	else
		mOrigShaderResourceView->GetResource(ppResource);
	LogDebug("  returns %p\n", ppResource ? *ppResource : NULL);
}
void STDMETHODCALLTYPE HackerShaderResourceView::GetDesc(THIS_
	/* [annotation] */
	_Out_  D3D11_SHADER_RESOURCE_VIEW_DESC *pDesc)
{
	LogDebug("HackerShaderResourceView::GetDesc(%p) \n", this);
	mOrigShaderResourceView->GetDesc(pDesc);
	if (pDesc && mHackerResource && mHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Array)
	{
		if (pDesc->ViewDimension == D3D11_SRV_DIMENSION_TEXTURE2DMSARRAY)
			pDesc->ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DMS;
		else
			pDesc->ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
	}
}

//ID3D11View* HackerShaderResourceView::rightView()
//{
//	return mRightShaderResourceView;
//}
//
//ID3D11View* HackerShaderResourceView::origView()
//{
//	return mOrigShaderResourceView;
//}
