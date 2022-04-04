#include "HackerRenderTargetView.h"
//static ID3D11RenderTargetView *create_right(HackerDevice *pHackerDevice, StereoTexture2D *pStereoTexture2D, const D3D11_RENDER_TARGET_VIEW_DESC *pDesc)
//{
//	if (!pStereoTexture2D)
//		return nullptr;
//	ID3D11RenderTargetView* right = nullptr;
//	HRESULT hr = pHackerDevice->GetPassThroughOrigDevice1()->CreateRenderTargetView(pStereoTexture2D->mRightTexture2D, pDesc, &right);
//	if (FAILED(hr))
//		LogDebug("Failed to create stereo right render target view - %i \n", hr);
//	return right;
//}
//ID3D11RenderTargetView * HackerRenderTargetView::get(Eye eye)
//{
//	if (eye == Eye::Right)
//		return mRightRenderTarget;
//	else
//		return mOrigRenderTargetView;
//}
//
//ID3D11RenderTargetView * HackerRenderTargetView::left_eye()
//{
//	return mOrigRenderTargetView;
//}
//
//ID3D11RenderTargetView * HackerRenderTargetView::right_eye()
//{
//	return mRightRenderTarget;
//}

//ID3D11RenderTargetView * HackerRenderTargetView::orig()
//{
//	return mOrigRenderTargetView;
//}

//ID3D11RenderTargetView * HackerRenderTargetView::bind(Eye eye, UINT slot, HackerContext *pContext)
//{
//	pContext->bound_render_targets.emplace(slot, this);
//	return get(eye);
//}

//void HackerRenderTargetView::stereoize()
//{
//	D3D11_RENDER_TARGET_VIEW_DESC desc;
//	mOrigRenderTargetView->GetDesc(&desc);
//	D3D11_RENDER_TARGET_VIEW_DESC new_desc = mHackerDevice->stereo_rtv_desc(&desc, mHackerTexture2D);
//	ID3D11RenderTargetView *replacement;
//	mHackerDevice->GetPassThroughOrigDevice1()->CreateRenderTargetView(mHackerTexture2D->mOrigTexture2D, &new_desc, &replacement);
//
//	OMState state;
//	save_om_state(mHackerDevice->GetPassThroughOrigContext1(), &state);
//	bool bound = false;
//	for (UINT i = 0; i < state.NumRTVs; i++)
//	{
//		if (state.rtvs[i] == mOrigRenderTargetView)
//		{
//			bound = true;
//			state.rtvs[i] = replacement;
//			break;
//		}
//	}
//	if (bound)
//		restore_om_state(mHackerDevice->GetPassThroughOrigContext1(), &state);
//
//	UINT ref = mOrigRenderTargetView->Release();
//	for (UINT i = 0; i < ref; i++) {
//		replacement->AddRef();
//		mOrigRenderTargetView->Release();
//	}
//	mOrigRenderTargetView = replacement;
//}
//
//void HackerRenderTargetView::deferred_stereoize()
//{
//	mHackerTexture2D->deferred_stereoize(true);
//}

void HackerRenderTargetView::Delete()
{
	//if (!gLogDebug)
	//HackerView::Delete();
	LogInfo("HackerRenderTargetView::Delete this=%p\n", this);
	if (mLeftWindow && mLeftWindow != mOrigRenderTargetView)
	{
		mLeftWindow->Release();
		mHackerDevice->migotoResourceCount--;
	}
	if (mRightWindow && mRightWindow != mRightRenderTargetView)
	{
		mRightWindow->Release();
		mHackerDevice->migotoResourceCount--;
	}
	if (mRightRenderTargetView) {
		mRightRenderTargetView->Release();
		mHackerDevice->migotoResourceCount--;
	}
	if (mHackerResource)
	{
		if (mHackerResource->m_init_deferred_views)
		{
			EnterCriticalSectionPretty(&mHackerResource->mRTVsCS);
			if (deferredViews)
			{
				auto it = std::find(mHackerResource->mRTVs.begin(), mHackerResource->mRTVs.end(), this);
				if (it != mHackerResource->mRTVs.end())
					mHackerResource->mRTVs.erase(it);
			}
			LeaveCriticalSection(&mHackerResource->mRTVsCS);
		}
		mHackerResource->wrappedRealResource->Release();
	}
	delete this;
	//return 0L;
}

void HackerRenderTargetView::deferred_stereoize(HackerContextDirectMode* pContext)
{
	LogDebug("deferred_stereoize rtv = %p \n", this);
	mHackerResource->deferred_stereoize(pContext);
}

void HackerRenderTargetView::deferredStereoizeCreate()
{
	if (mRightRenderTargetView)
		return;
	//if (mHackerResource->rightResource)
	//{
		D3D11_RENDER_TARGET_VIEW_DESC desc;
		mOrigRenderTargetView->GetDesc(&desc);
		HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateRenderTargetView(mHackerResource->rightResource, &desc, &mRightRenderTargetView);
		if (FAILED(hr))
			LogDebug(" failed to create right rtv %i", hr);
		else
			mHackerDevice->migotoResourceCount++;
		mRightWindow = mRightRenderTargetView;
		rightView = mRightRenderTargetView;
	//}
}

ID3D11RenderTargetView * HackerRenderTargetView::get_right()
{
	/*if (mHackerTexture2D->m_rt_stereo_mode == RenderTargetStereoMode::Array)
		return mOrigRenderTargetView;*/
	//else 
	if (mRightRenderTargetView)
		return mRightRenderTargetView;
	else
	{
		D3D11_RENDER_TARGET_VIEW_DESC desc;
		mOrigRenderTargetView->GetDesc(&desc);
		HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateRenderTargetView(mHackerResource->rightResource, &desc, &mRightRenderTargetView);
		if (FAILED(hr))
			LogDebug(" failed to create right rtv %i", hr);
		else
			mHackerDevice->migotoResourceCount++;
		rightView = mRightRenderTargetView;
		//mRightView = mRightRenderTargetView;
		return mRightRenderTargetView;
	}
	/*if (mRightRenderTargetView)
		return mRightRenderTargetView;
	else if (mHackerTexture2D->mRightTexture2D)
	{
		D3D11_RENDER_TARGET_VIEW_DESC desc;
		mOrigRenderTargetView->GetDesc(&desc);
		HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateRenderTargetView(mHackerTexture2D->mRightTexture2D, &desc, &mRightRenderTargetView);
		if (FAILED(hr))
			LogDebug(" failed to create right rtv %i", hr);
		mRightView = mRightRenderTargetView;
		return mRightRenderTargetView;
	}
	else
		return mOrigRenderTargetView;*/
			/*switch (desc.ViewDimension)
			{
			case D3D11_RTV_DIMENSION_TEXTURE2DARRAY:
				desc.Texture2DArray.FirstArraySlice += mHackerTexture2D->orig_desc.ArraySize;
				break;
			case D3D11_RTV_DIMENSION_TEXTURE2DMSARRAY:
				desc.Texture2DMSArray.FirstArraySlice += mHackerTexture2D->orig_desc.ArraySize;
				break;
			}
			HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateRenderTargetView(mHackerTexture2D->mOrigTexture2D, &desc, &mRightRenderTargetView);
			if (FAILED(hr))
				LogDebug(" failed to create right rtv %i", hr);
		}
		mRightView = mRightRenderTargetView;*/
		//return mRightRenderTargetView;
	//}
}

HackerRenderTargetView::HackerRenderTargetView(ID3D11RenderTargetView *pRenderTargetView, HackerDeviceDirectMode *pHackerDevice, HackerResource *pHackerResource, ID3D11RenderTargetView* pRightWindow, ID3D11RenderTargetView* pLeftWindow)//const D3D11_RENDER_TARGET_VIEW_DESC *p_desc)//, UINT orig_array_size)//StereoTexture2D *pStereoTexture2D, const D3D11_RENDER_TARGET_VIEW_DESC *pDesc)
	: HackerView(pHackerDevice, pHackerResource, pRenderTargetView, !pHackerResource || pHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Array ? nullptr : pRightWindow), mOrigRenderTargetView(pRenderTargetView), mRightRenderTargetView(!pHackerResource || pHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Array ? nullptr : pRightWindow), mLeftWindow(pLeftWindow), mRightWindow(pRightWindow)
{
	if (pHackerResource)
	{
		pHackerResource->origResource->AddRef();
		if (deferredViews)
		{
			EnterCriticalSectionPretty(&pHackerResource->mRTVsCS);
			pHackerResource->mRTVs.emplace_back(this);
			LeaveCriticalSection(&pHackerResource->mRTVsCS);
		}
	}
		
	/*if (pHackerTexture2D->orig_desc.ArraySize > 1 && pHackerTexture2D->is_stereo())
	{
		D3D11_RENDER_TARGET_VIEW_DESC right_desc;
		right_desc = *p_desc;
		switch (right_desc.ViewDimension)
		{
		case D3D11_RTV_DIMENSION_TEXTURE2DARRAY:
			right_desc.Texture2DArray.FirstArraySlice += pHackerTexture2D->orig_desc.ArraySize;
			break;
		case D3D11_RTV_DIMENSION_TEXTURE2DMSARRAY:
			right_desc.Texture2DMSArray.FirstArraySlice += pHackerTexture2D->orig_desc.ArraySize;
			break;
		}
		HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateRenderTargetView(pHackerTexture2D->mOrigTexture2D, &right_desc, &mRightRenderTargetView);
		if (FAILED(hr))
			LogDebug(" failed to create right rtv %i", hr);
		mRightView = mRightRenderTargetView;
	}	*/
}

HRESULT STDMETHODCALLTYPE HackerRenderTargetView::QueryInterface(
	/* [in] */ REFIID riid,
	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject)
{
	LogDebug("HackerRenderTargetView::QueryInterface(%p) called with IID: %s\n", this, NameFromIID(riid).c_str());
	if (ppvObject && IsEqualIID(riid, IID_HackerView))
	{
		//migoto call
		*ppvObject = hackerView();
		return S_OK;
	}
	HRESULT hr = mOrigRenderTargetView->QueryInterface(riid, ppvObject);
	if (FAILED(hr))
	{
		LogInfo("  failed result = %x for %p\n", hr, ppvObject);
		return hr;
	}

	// No need for further checks of null ppvObject, as it could not have successfully
	// called the original in that case.

	if (riid == __uuidof(ID3D11RenderTargetView))
	{
		*ppvObject = this;
		LogDebug("  return HackerRenderTargetView(%p) wrapper of %p\n", this, mOrigRenderTargetView);
	}

	LogDebug("  returns result = %x for %p\n", hr, *ppvObject);
	return hr;
}
STDMETHODIMP_(ULONG) HackerRenderTargetView::AddRef(THIS)
{
	LogDebug("HackerRenderTargetView::AddRef this=%p\n", this);
	return mOrigRenderTargetView->AddRef();
		//HackerView::AddRef();
		//mOrigRenderTargetView->AddRef();
}

STDMETHODIMP_(ULONG) HackerRenderTargetView::Release(THIS)
{
	LogDebug("HackerRenderTargetView::Release this=%p\n", this);
	//return HackerView::Release();

	ULONG ulRef = mOrigRenderTargetView->Release();
	if (ulRef == 0)
	{
		Delete();
	}
	return ulRef;
	//LogDebug("HackerRenderTargetView::Release counter=%d, this=%p\n", ulRef, this);

	/*if (ulRef <= 0)
	{
		if (!gLogDebug)
			LogInfo("HackerRenderTargetView::Release counter=%d, this=%p\n", ulRef, this);
		if (mRightRenderTargetView) {
			mRightRenderTargetView->Release();
			mHackerDevice->migotoResourceCount--;
		}
		LogInfo("  deleting self\n");
		delete this;
		return 0L;
	}
	return ulRef;*/
}
STDMETHODIMP_(void) HackerRenderTargetView::GetDevice(THIS_
	/* [annotation] */
	__out  ID3D11Device **ppDevice)
{
	LogDebug("HackerRenderTargetView::GetDevice(%p) returns %p\n", this, mHackerDevice);

	// Fix ref counting bug that slowly eats away at the device until we
	// crash. In FC4 this can happen after about 10 minutes, or when
	// running in windowed mode during launch.

	// Follow our rule of always calling the original call first to ensure that
	// any side-effects (including ref counting) are activated.
	mOrigRenderTargetView->GetDevice(ppDevice);

	// Return our wrapped device though.
	if (!(G->enable_hooks & EnableHooks::DEVICE))
		*ppDevice = mHackerDevice;
}

STDMETHODIMP HackerRenderTargetView::GetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__inout  UINT *pDataSize,
	/* [annotation] */
	__out_bcount_opt(*pDataSize)  void *pData)
{
	LogDebug("HackerRenderTargetView::GetPrivateData(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigRenderTargetView->GetPrivateData(guid, pDataSize, pData);
	LogDebug("  returns result = %x, DataSize = %d\n", hr, *pDataSize);

	return hr;
}

STDMETHODIMP HackerRenderTargetView::SetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in  UINT DataSize,
	/* [annotation] */
	__in_bcount_opt(DataSize)  const void *pData)
{
	LogInfo("HackerRenderTargetView::SetPrivateData(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());
	LogInfo("  DataSize = %d\n", DataSize);

	HRESULT hr = mOrigRenderTargetView->SetPrivateData(guid, DataSize, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

STDMETHODIMP HackerRenderTargetView::SetPrivateDataInterface(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in_opt  const IUnknown *pData)
{
	LogInfo("HackerRenderTargetView::SetPrivateDataInterface(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigRenderTargetView->SetPrivateDataInterface(guid, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}
void STDMETHODCALLTYPE HackerRenderTargetView::GetResource(THIS_
	/* [annotation] */
	_Outptr_  ID3D11Resource **ppResource)
{
	LogDebug("HackerRenderTargetView::GetResource(%p) \n", this);

	//mOrigRenderTargetView->GetResource(ppResource);
	//mHackerResource->mOrigResource->AddRef();
	//*ppResource = mHackerResource;
	if (mHackerResource) {
		mHackerResource->origResource->AddRef();
		*ppResource = mHackerResource->wrappedRealResource;
	}
	else
		mOrigRenderTargetView->GetResource(ppResource);
	LogInfo("  returns %p\n", ppResource ? *ppResource : NULL);
}
void STDMETHODCALLTYPE HackerRenderTargetView::GetDesc(THIS_
	/* [annotation] */
	_Out_  D3D11_RENDER_TARGET_VIEW_DESC *pDesc)
{
	LogDebug("HackerRenderTargetView::GetDesc(%p) \n", this);
	mOrigRenderTargetView->GetDesc(pDesc);
	if (pDesc && mHackerResource && mHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Array)
	{
		if (pDesc->ViewDimension == D3D11_RTV_DIMENSION_TEXTURE2DMSARRAY)
			pDesc->ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2DMS;
		else
			pDesc->ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
	}
}
//
//ID3D11View* HackerRenderTargetView::rightView()
//{
//	return mRightRenderTargetView;
//}
//
//ID3D11View* HackerRenderTargetView::origView()
//{
//	return mOrigRenderTargetView;
//}
