#include "HackerUnorderedAccessView.h"
//static ID3D11UnorderedAccessView *create_right(HackerDevice *pHackerDevice, StereoTexture2D *pStereoTexture, const D3D11_UNORDERED_ACCESS_VIEW_DESC *pDesc)
//{
//	if (!pStereoTexture)
//		return nullptr;
//	ID3D11UnorderedAccessView* right = nullptr;
//	pHackerDevice->GetPassThroughOrigDevice1()->CreateUnorderedAccessView(pStereoTexture->mRightTexture2D, pDesc, &right);
//	return right;
//}
//ID3D11UnorderedAccessView * HackerUnorderedAccessView::get(Eye eye)
//{
//	if (eye == Eye::Right)
//		return mRightUnorderedAccessView;
//	else
//		return mOrigUnorderedAccessView;
//}
//
//ID3D11UnorderedAccessView * HackerUnorderedAccessView::left_eye()
//{
//	return mOrigUnorderedAccessView;
//}
//
//ID3D11UnorderedAccessView * HackerUnorderedAccessView::right_eye()
//{
//	return mRightUnorderedAccessView;
//}

//ID3D11UnorderedAccessView * HackerUnorderedAccessView::orig()
//{
//	return mOrigUnorderedAccessView;
//}
//
//void HackerUnorderedAccessView::deferred_stereoize()
//{
//	mHackerTexture2D->deferred_stereoize(true);
//}
//
//void HackerUnorderedAccessView::stereoize()
//{
//	D3D11_UNORDERED_ACCESS_VIEW_DESC desc;
//	mOrigUnorderedAccessView->GetDesc(&desc);
//	D3D11_UNORDERED_ACCESS_VIEW_DESC new_desc = mHackerDevice->stereo_uav_desc(&desc, mHackerTexture2D);
//	ID3D11UnorderedAccessView *replacement;
//	mHackerDevice->GetPassThroughOrigDevice1()->CreateUnorderedAccessView(mHackerTexture2D->mOrigTexture2D, &new_desc, &replacement);
//
//	OMState state;
//	save_om_state(mHackerDevice->GetPassThroughOrigContext1(), &state);
//	bool bound = false;
//	for (UINT i = 0; i < state.NumUAVs; i++)
//	{
//		if (state.uavs[i] == mOrigUnorderedAccessView)
//		{
//			bound = true;
//			state.uavs[i] = replacement;
//			break;
//		}
//	}
//	if (bound)
//		restore_om_state(mHackerDevice->GetPassThroughOrigContext1(), &state);
//
//	UINT ref = mOrigUnorderedAccessView->Release();
//	for (UINT i = 0; i < ref; i++) {
//		replacement->AddRef();
//		mOrigUnorderedAccessView->Release();
//	}
//	mOrigUnorderedAccessView = replacement;
//}

void HackerUnorderedAccessView::Delete()
{
	//if (!gLogDebug)
		//LogInfo("HackerUnorderedAccessView::Release counter=%d, this=%p\n", ulRef, this);
	//HackerView::Delete();
	LogInfo("HackerUnorderedAccessView::Delete this=%p\n", this);
	if (mRightWindow) {
		mRightWindow->Release();
		mHackerDevice->migotoResourceCount--;
	}
	if (mLeftWindow && mLeftWindow != mOrigUnorderedAccessView)
	{
		mLeftWindow->Release();
		mHackerDevice->migotoResourceCount--;
	}
	if (mHackerResource)
	{
		if (mHackerResource->m_init_deferred_views)
		{
			EnterCriticalSectionPretty(&mHackerResource->mUAVsCS);
			if (deferredViews)
			{
				auto it = std::find(mHackerResource->mUAVs.begin(), mHackerResource->mUAVs.end(), this);
				if (it != mHackerResource->mUAVs.end())
					mHackerResource->mUAVs.erase(it);
			}
			LeaveCriticalSection(&mHackerResource->mUAVsCS);
		}
		mHackerResource->wrappedRealResource->Release();
	}
	

	//LogInfo("  deleting self\n");
	delete this;
}

void HackerUnorderedAccessView::deferred_stereoize()
{
	LogDebug("deferred_stereoize uav = %p \n", this);
	mHackerResource->deferred_stereoize();
}

ID3D11UnorderedAccessView* HackerUnorderedAccessView::get(Eye eye, UAVAccess access)
{
	//if (!(access & UAVAccess::Read) && !is_stereo())
	//{
	//	if (eye == Eye::Right)
	//		return nullptr;
	//	else
	//		return mLeftUnorderedAccessView;
	//}
	//else
	//	return get(eye);
	//if (is_stereo())
	//	return get(eye);
	//else {
	//	if (!mHackerResource)
	//		return nullptr;
	//	if (!(access & UAVAccess::Read))
	//	{

//	if (!mHackerResource)

//		return nullptr;
//	else
	//{
	LogDebug("get eye - %i, uavaccess - %i \n", eye, access);
		if (is_stereo())
			return get(eye);
		else
		{
			if (!(access & UAVAccess::Read))
			{
				if (eye == Eye::Right)
					return nullptr;
				else
					return mLeftWindow;
			}else
				return mLeftWindow;
		}
//	}
			//
		//}
		//else
	//		return mLeftUnorderedAccessView;
	//}
}

ID3D11UnorderedAccessView * HackerUnorderedAccessView::get(Eye eye)
{
	if (eye == Eye::Right)
	{
		if (mRightWindow)
			return mRightWindow;
		else
		{
			if (mHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Duplication)
			{
				D3D11_UNORDERED_ACCESS_VIEW_DESC desc;
				mOrigUnorderedAccessView->GetDesc(&desc);
				HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateUnorderedAccessView(mHackerResource->rightResource, &desc, &mRightUnorderedAccessView);
				if (FAILED(hr))
					LogDebug("failed to create right uav - %i \n", hr);
				else
					mHackerDevice->migotoResourceCount++;
				mRightWindow = mRightUnorderedAccessView;
				rightView = mRightUnorderedAccessView;
				//mRight = mRightUnorderedAccessView;
				return mRightWindow;
			}else{
				D3D11_UNORDERED_ACCESS_VIEW_DESC right_desc;
				mLeftWindow->GetDesc(&right_desc);
				right_desc.Texture2DArray.FirstArraySlice = 1;// += mHackerTexture2D->orig_desc.ArraySize;
				HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateUnorderedAccessView(mHackerResource->origResource, &right_desc, &mRightWindow);
				if (FAILED(hr))
					LogDebug("failed to create right uav - %i \n", hr);
				else
					mHackerDevice->migotoResourceCount++;
				return mRightWindow;
			}
		}
	}
	else
		return mLeftWindow;
}

ID3D11UnorderedAccessView * HackerUnorderedAccessView::get_right()
{
	if (mRightUnorderedAccessView)
		return mRightUnorderedAccessView;
	else
	{
		D3D11_UNORDERED_ACCESS_VIEW_DESC desc;
		mOrigUnorderedAccessView->GetDesc(&desc);
		HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateUnorderedAccessView(mHackerResource->rightResource, &desc, &mRightUnorderedAccessView);
		if (FAILED(hr))
			LogDebug("failed to create right uav - %i \n", hr);
		else
			mHackerDevice->migotoResourceCount++;
		mRightWindow = mRightUnorderedAccessView;
		rightView = mRightUnorderedAccessView;
		return mRightUnorderedAccessView;
	}
	/*if (mHackerTexture2D->m_rt_stereo_mode == RenderTargetStereoMode::Array)
		return mOrigUnorderedAccessView;
	else if (mRightUnorderedAccessView)
		return mRightUnorderedAccessView;
	else
	{
		D3D11_UNORDERED_ACCESS_VIEW_DESC desc;
		mOrigUnorderedAccessView->GetDesc(&desc);
		HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateUnorderedAccessView(mHackerTexture2D->mRightTexture2D, &desc, &mRightUnorderedAccessView);
		if (FAILED(hr))
			LogDebug(" failed to create right uav %i", hr);
		else
			mHackerDevice->migotoResourceCount++;
		mRightView = mRightUnorderedAccessView;
		return mRightUnorderedAccessView;
	}*/
}

void HackerUnorderedAccessView::deferredStereoizeCreate()
{
	if (mRightUnorderedAccessView)
		return;
	//if (mHackerResource->rightResource)
	//{
		D3D11_UNORDERED_ACCESS_VIEW_DESC desc;
		mOrigUnorderedAccessView->GetDesc(&desc);
		HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateUnorderedAccessView(mHackerResource->rightResource, &desc, &mRightUnorderedAccessView);
		if (FAILED(hr))
			LogDebug("failed to create right uav - %i \n", hr);
		else
			mHackerDevice->migotoResourceCount++;
		mRightWindow = mRightUnorderedAccessView;
		rightView = mRightUnorderedAccessView;
		//mRight = mRightUnorderedAccessView;
	//}
	//else if (mHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Array){
	//	D3D11_UNORDERED_ACCESS_VIEW_DESC right_desc;
	//	mLeftUnorderedAccessView->GetDesc(&right_desc);
	//	right_desc.Texture2DArray.FirstArraySlice = 1;// += mHackerTexture2D->orig_desc.ArraySize;
	//	HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateUnorderedAccessView(mHackerResource->origResource, &right_desc, &mRight);
	//	if (FAILED(hr))
	//		LogDebug("failed to create right uav - %i \n", hr);
	//	else
	//		mHackerDevice->migotoResourceCount++;		
	//}
}

HackerUnorderedAccessView::HackerUnorderedAccessView(ID3D11UnorderedAccessView *pUnorderedAccessView, HackerDeviceDirectMode* pHackerDevice, HackerResource *pHackerResource, ID3D11UnorderedAccessView *pRightWindow, ID3D11UnorderedAccessView *pLeftWindow)//D3D11_UNORDERED_ACCESS_VIEW_DESC *pRightDesc)//StereoTexture2D *pStereoTexture2D, const D3D11_UNORDERED_ACCESS_VIEW_DESC *pDesc)
	: HackerView(pHackerDevice, pHackerResource, pUnorderedAccessView, (!pHackerResource || pHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Array) ? nullptr : pRightWindow), mOrigUnorderedAccessView(pUnorderedAccessView), mRightWindow(pRightWindow), mRightUnorderedAccessView((!pHackerResource || pHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Array) ? nullptr : pRightWindow), mLeftWindow(pLeftWindow)//right_desc(*pRightDesc), mRightUnorderedAccessView(pRightUnorderedAccessView)//, mEyeLastBoundAsInput(BoundEye::Unbound)
{
	if (pHackerResource) {
		pHackerResource->origResource->AddRef();
		if (deferredViews)
		{
			EnterCriticalSectionPretty(&pHackerResource->mUAVsCS);
			pHackerResource->mUAVs.emplace_back(this);
			LeaveCriticalSection(&pHackerResource->mUAVsCS);
		}
	}
	/*if (pHackerTexture2D && pHackerTexture2D->is_stereo())
	{
		HRESULT hr = pHackerDevice->GetPassThroughOrigDevice1()->CreateUnorderedAccessView(pHackerTexture2D->mOrigTexture2D, pRightDesc, &mRightUnorderedAccessView);
		if (FAILED(hr))
			LogDebug("failed to create right uav - %i \n", hr);
		mRightView = mRightUnorderedAccessView;
	}*/
}

HRESULT STDMETHODCALLTYPE HackerUnorderedAccessView::QueryInterface(
	/* [in] */ REFIID riid,
	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject)
{
	
	if (ppvObject && IsEqualIID(riid, IID_HackerView))
	{
		//migoto call
		*ppvObject = this;
		return S_OK;
	}

	LogDebug("HackerUnorderedAccessView::QueryInterface(%p) called with IID: %s\n", this, NameFromIID(riid).c_str());

	HRESULT hr = mOrigUnorderedAccessView->QueryInterface(riid, ppvObject);
	if (FAILED(hr))
	{
		LogInfo("  failed result = %x for %p\n", hr, ppvObject);
		return hr;
	}

	// No need for further checks of null ppvObject, as it could not have successfully
	// called the original in that case.

	if (riid == __uuidof(ID3D11UnorderedAccessView))
	{
		*ppvObject = this;
		LogDebug("  return HackerUnorderedAccessView(%p) wrapper of %p\n", this, mOrigUnorderedAccessView);
	}

	LogDebug("  returns result = %x for %p\n", hr, *ppvObject);
	return hr;
}
STDMETHODIMP_(ULONG) HackerUnorderedAccessView::AddRef(THIS)
{
	LogDebug("HackerUnorderedAccessView::AddRef this=%p\n", this);
	return mOrigUnorderedAccessView->AddRef();
		//HackerView::AddRef();// mOrigUnorderedAccessView->AddRef();
}

STDMETHODIMP_(ULONG) HackerUnorderedAccessView::Release(THIS)
{
	LogDebug("HackerUnorderedAccessView::Release this=%p\n", this);
	ULONG ulRef = mOrigUnorderedAccessView->Release();
	if (ulRef == 0)
	{
		Delete();
	}
	return ulRef;
	//return HackerView::Release();
	//ULONG ulRef = mOrigUnorderedAccessView->Release();
	//LogDebug("HackerUnorderedAccessView::Release counter=%d, this=%p\n", ulRef, this);

	//if (ulRef <= 0)
	//{
	//	if (!gLogDebug)
	//		LogInfo("HackerUnorderedAccessView::Release counter=%d, this=%p\n", ulRef, this);
	//	if (mRightUnorderedAccessView) {
	//		mRightUnorderedAccessView->Release();
	//		mHackerDevice->migotoResourceCount--;
	//	}
	//	LogInfo("  deleting self\n");
	//	delete this;
	//	return 0L;
	//}
	//return ulRef;
}
STDMETHODIMP_(void) HackerUnorderedAccessView::GetDevice(THIS_
	/* [annotation] */
	__out  ID3D11Device **ppDevice)
{
	LogDebug("HackerUnorderedAccessView::GetDevice(%p) returns %p\n", this, mHackerDevice);

	// Fix ref counting bug that slowly eats away at the device until we
	// crash. In FC4 this can happen after about 10 minutes, or when
	// running in windowed mode during launch.

	// Follow our rule of always calling the original call first to ensure that
	// any side-effects (including ref counting) are activated.
	mOrigUnorderedAccessView->GetDevice(ppDevice);

	// Return our wrapped device though.
	if (!(G->enable_hooks & EnableHooks::DEVICE))
		*ppDevice = mHackerDevice;
}

STDMETHODIMP HackerUnorderedAccessView::GetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__inout  UINT *pDataSize,
	/* [annotation] */
	__out_bcount_opt(*pDataSize)  void *pData)
{
	LogDebug("HackerUnorderedAccessView::GetPrivateData(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigUnorderedAccessView->GetPrivateData(guid, pDataSize, pData);
	LogDebug("  returns result = %x, DataSize = %d\n", hr, *pDataSize);

	return hr;
}

STDMETHODIMP HackerUnorderedAccessView::SetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in  UINT DataSize,
	/* [annotation] */
	__in_bcount_opt(DataSize)  const void *pData)
{
	LogInfo("HackerUnorderedAccessView::SetPrivateData(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());
	LogInfo("  DataSize = %d\n", DataSize);

	HRESULT hr = mOrigUnorderedAccessView->SetPrivateData(guid, DataSize, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

STDMETHODIMP HackerUnorderedAccessView::SetPrivateDataInterface(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in_opt  const IUnknown *pData)
{
	LogInfo("HackerUnorderedAccessView::SetPrivateDataInterface(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigUnorderedAccessView->SetPrivateDataInterface(guid, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}
void STDMETHODCALLTYPE HackerUnorderedAccessView::GetResource(THIS_
	/* [annotation] */
	_Outptr_  ID3D11Resource **ppResource)
{
	LogDebug("HackerUnorderedAccessView::GetResource(%p) \n", this);

	//mOrigUnorderedAccessView->GetResource(ppResource);
	if (mHackerResource) {
		mHackerResource->origResource->AddRef();
		*ppResource = mHackerResource->wrappedRealResource;
	}
	else
		mOrigUnorderedAccessView->GetResource(ppResource);
	LogInfo("  returns %p\n", ppResource ? *ppResource : NULL);
}
void STDMETHODCALLTYPE HackerUnorderedAccessView::GetDesc(THIS_
	/* [annotation] */
	_Out_  D3D11_UNORDERED_ACCESS_VIEW_DESC *pDesc)
{
	LogDebug("HackerUnorderedAccessView::GetDesc(%p) \n", this);
	mOrigUnorderedAccessView->GetDesc(pDesc);
	if (pDesc && mHackerResource && mHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Array)
	//{
		//if (pDesc->ViewDimension == D3D11_UAV_DIMENSION_TEXTURE2DMSARRAY)
		//	pDesc->ViewDimension = D3D11_UAV_DIMENSION_TEXTURE2DMS;
		//else
			pDesc->ViewDimension = D3D11_UAV_DIMENSION_TEXTURE2D;
	//}
}

//ID3D11View* HackerUnorderedAccessView::rightView()
//{
//	return mRightUnorderedAccessView;
//}
//
//ID3D11View* HackerUnorderedAccessView::origView()
//{
//	return mOrigUnorderedAccessView;
//}

//ID3D11UnorderedAccessView* HackerUnorderedAccessView::rightUAV()
//{
//	return mRightUnorderedAccessView;
//}
