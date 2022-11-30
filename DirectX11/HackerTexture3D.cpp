//#include "HackerTexture3D.h"
//
////ID3D11Texture3D * HackerTexture3D::orig()
////{
////	return mOrigTexture3D;
////}
//
//HackerTexture3D::HackerTexture3D(ID3D11Texture3D * pOrigTexture3D, HackerDevice * pHackerDevice)
//	: mOrigTexture3D(pOrigTexture3D), HackerTexture(pOrigTexture3D, pHackerDevice, false)
//{
//
//}
//HRESULT STDMETHODCALLTYPE HackerTexture3D::QueryInterface(
//	/* [in] */ REFIID riid,
//	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject)
//{
//	if (riid == IID_HackerTexture)
//	{
//		//migoto call
//		*ppvObject = this;
//		return S_OK;
//	}
//	LogDebug("HackerTexture3D::QueryInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(riid).c_str());
//
//	HRESULT hr = mOrigTexture3D->QueryInterface(riid, ppvObject);
//	if (FAILED(hr))
//	{
//		LogInfo("  failed result = %x for %p\n", hr, ppvObject);
//		return hr;
//	}
//
//	// No need for further checks of null ppvObject, as it could not have successfully
//	// called the original in that case.
//
//	if (riid == __uuidof(ID3D11Texture3D))
//	{
//		*ppvObject = this;
//		LogDebug("  return HackerTexture3D(%s@%p) wrapper of %p\n", type_name(this), this, mOrigTexture3D);
//	}
//
//	LogDebug("  returns result = %x for %p\n", hr, *ppvObject);
//	return hr;
//}
//STDMETHODIMP_(ULONG) HackerTexture3D::AddRef(THIS)
//{
//	return mOrigTexture3D->AddRef();
//}
//
//STDMETHODIMP_(ULONG) HackerTexture3D::Release(THIS)
//{
//	ULONG ulRef = mOrigTexture3D->Release();
//	LogDebug("HackerTexture3D::Release counter=%d, this=%p\n", ulRef, this);
//
//	if (ulRef <= 0)
//	{
//		if (!gLogDebug)
//			LogInfo("HackerTexture3D::Release counter=%d, this=%p\n", ulRef, this);
//		LogInfo("  deleting self\n");
//		delete this;
//		return 0L;
//	}
//	return ulRef;
//}
//STDMETHODIMP_(void) HackerTexture3D::GetDevice(THIS_
//	/* [annotation] */
//	__out  ID3D11Device **ppDevice)
//{
//	LogDebug("HackerTexture3D::GetDevice(%s@%p) returns %p\n", type_name(this), this, mHackerDevice);
//
//	// Fix ref counting bug that slowly eats away at the device until we
//	// crash. In FC4 this can happen after about 10 minutes, or when
//	// running in windowed mode during launch.
//
//	// Follow our rule of always calling the original call first to ensure that
//	// any side-effects (including ref counting) are activated.
//	mOrigTexture3D->GetDevice(ppDevice);
//
//	// Return our wrapped device though.
//	if (!(G->enable_hooks & EnableHooks::DEVICE))
//		*ppDevice = mHackerDevice;
//}
//
//STDMETHODIMP HackerTexture3D::GetPrivateData(THIS_
//	/* [annotation] */
//	__in  REFGUID guid,
//	/* [annotation] */
//	__inout  UINT *pDataSize,
//	/* [annotation] */
//	__out_bcount_opt(*pDataSize)  void *pData)
//{
//	LogDebug("HackerTexture3D::GetPrivateData(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());
//
//	HRESULT hr = mOrigTexture3D->GetPrivateData(guid, pDataSize, pData);
//	LogDebug("  returns result = %x, DataSize = %d\n", hr, *pDataSize);
//
//	return hr;
//}
//
//STDMETHODIMP HackerTexture3D::SetPrivateData(THIS_
//	/* [annotation] */
//	__in  REFGUID guid,
//	/* [annotation] */
//	__in  UINT DataSize,
//	/* [annotation] */
//	__in_bcount_opt(DataSize)  const void *pData)
//{
//	LogInfo("HackerTexture3D::SetPrivateData(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());
//	LogInfo("  DataSize = %d\n", DataSize);
//
//	HRESULT hr = mOrigTexture3D->SetPrivateData(guid, DataSize, pData);
//	LogInfo("  returns result = %x\n", hr);
//
//	return hr;
//}
//
//STDMETHODIMP HackerTexture3D::SetPrivateDataInterface(THIS_
//	/* [annotation] */
//	__in  REFGUID guid,
//	/* [annotation] */
//	__in_opt  const IUnknown *pData)
//{
//	LogInfo("HackerTexture3D::SetPrivateDataInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());
//
//	HRESULT hr = mOrigTexture3D->SetPrivateDataInterface(guid, pData);
//	LogInfo("  returns result = %x\n", hr);
//
//	return hr;
//}
//
//void STDMETHODCALLTYPE HackerTexture3D::GetType(
//	/* [annotation] */
//	_Out_  D3D11_RESOURCE_DIMENSION *pResourceDimension)
//{
//	LogDebug("HackerTexture3D::GetType(%s@%p) \n", type_name(this), this);
//	mOrigTexture3D->GetType(pResourceDimension);
//}
//
//void STDMETHODCALLTYPE HackerTexture3D::SetEvictionPriority(
//	/* [annotation] */
//	_In_  UINT EvictionPriority)
//{
//	LogDebug("HackerTexture3D::SetEvictionPriority(%s@%p) \n", type_name(this), this);
//	mOrigTexture3D->SetEvictionPriority(EvictionPriority);
//}
//
//UINT STDMETHODCALLTYPE HackerTexture3D::GetEvictionPriority(void) {
//	LogDebug("HackerTexture3D::GetEvictionPriority(%s@%p) \n", type_name(this), this);
//	return mOrigTexture3D->GetEvictionPriority();
//}
//
//void HackerTexture3D::GetDesc(D3D11_TEXTURE3D_DESC * pDesc)
//{
//	LogDebug("HackerTexture3D::GetDesc(%s@%p) \n", type_name(this), this);
//	mOrigTexture3D->GetDesc(pDesc);
//}
#include "HackerTexture3D.h"
void HackerTexture3D::Delete()
{
	if (m_possibly_stereo)
	{
		EnterCriticalSectionPretty(&mHackerDevice->mCSPossiblyStereoResources);
		auto it = std::find(mHackerDevice->mPossiblyStereoResources.begin(), mHackerDevice->mPossiblyStereoResources.end(), this);
		if (it != mHackerDevice->mPossiblyStereoResources.end()) { mHackerDevice->mPossiblyStereoResources.erase(it); }
		LeaveCriticalSection(&mHackerDevice->mCSPossiblyStereoResources);
	}
	HackerResource::Delete();

	delete this;
}
HackerTexture3D::HackerTexture3D(ID3D11Texture3D* pOrigTexture3D, HackerDeviceDirectMode* pHackerDevice, const D3D11_TEXTURE3D_DESC* pOrigDesc, ID3D11Texture3D* pRightTex) :
	HackerResource(pHackerDevice, RenderTargetStereoMode::Duplication, pRightTex ? true : false, pOrigDesc->MipLevels, 1, pOrigDesc->Height, pOrigDesc->Width, pOrigTexture3D, pRightTex, true),
	mOrigTexture3D(pOrigTexture3D)
	, orig_desc(*pOrigDesc)
	, mRightTexture3D(pRightTex)
{
	orig_desc.MipLevels = mip_levels;
	wrappedResource = this;
	wrappedTex3D = this;
	/*if (pOrigDesc->MipLevels)
		mip_levels = pOrigDesc->MipLevels;
	else
		mip_levels = GetNumMipLevels(pOrigDesc->Width, pOrigDesc->Height);*/
}
void HackerTexture3D::deferred_stereoize(HackerContextDirectMode* pContext)
{
	LogDebug("deferred_stereoize texture3D = %p \n", this);
	m_is_stereo = true;
	//if (m_rt_stereo_mode == RenderTargetStereoMode::Duplication)
//	{
		D3D11_TEXTURE3D_DESC desc;
		mOrigTexture3D->GetDesc(&desc);
		desc.CPUAccessFlags = 0;
		desc.Usage = D3D11_USAGE_DEFAULT;
		HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateTexture3D(&desc, nullptr, &mRightTexture3D);
		if (FAILED(hr))
			LogDebug("failed to create right srv - %i \n", hr);
		else {
			pContext->GetActualPassThroughOrigContext1()->CopyResource(mRightTexture3D, mOrigTexture3D);
			mHackerDevice->migotoResourceCount++;
			rightResource = mRightTexture3D;
		}
		//mRightResource = mRightTexture3D;
	//}
	deferred_stereoize_create_views();
}
//ID3D11Resource* HackerTexture3D::origResource()
//{
//	return mOrigTexture3D;
//}
//ID3D11Resource* HackerTexture3D::rightResource()
//{
//	return mRightTexture3D;
//}
//ID3D11Resource* HackerTexture3D::wrappedRealResource()
//{
//	return this;
//}
//HackerResource* HackerTexture3D::hackerResourceDerived()
//{
//	return this;
//}
HRESULT STDMETHODCALLTYPE HackerTexture3D::QueryInterface(
	/* [in] */ REFIID riid,
	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR* __RPC_FAR* ppvObject)
{

	if (ppvObject && IsEqualIID(riid, IID_HackerResource))
	{
		//migoto call
		*ppvObject = hackerResource();
		return S_OK;
	}
	LogDebug("HackerTexture3D::QueryInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(riid).c_str());

	HRESULT hr = TrampolineQueryInterface(mOrigTexture3D, riid, ppvObject);
	if (FAILED(hr))
	{
		LogInfo("  failed result = %x for %p\n", hr, ppvObject);
		return hr;
	}

	// No need for further checks of null ppvObject, as it could not have successfully
	// called the original in that case.

	if (riid == __uuidof(ID3D11Texture3D))
	{
		*ppvObject = this;
		LogDebug("  __uuidof(ID3D11Texture3D) return HackerTexture3D(%s@%p) wrapper of %p\n", type_name(this), this, mOrigTexture3D);
	}
	LogDebug("  returns result = %x for %p\n", hr, *ppvObject);
	return hr;
}
STDMETHODIMP_(ULONG) HackerTexture3D::AddRef(THIS)
{
	ULONG ref = mOrigTexture3D->AddRef();
	INT adjusted = (INT)ref - geo11Ref;
	return adjusted >= 0 ? (ULONG)adjusted : 0;
}

STDMETHODIMP_(ULONG) HackerTexture3D::Release(THIS)
{
	ULONG ref = mOrigTexture3D->Release();
	INT adjusted = (INT)ref - geo11Ref;
	if (ref == 0 && geo11Ref == 0)
		Delete();
	return adjusted >= 0 ? (ULONG)adjusted : 0;
	/*UINT ref = mOrigTexture3D->Release();
	if (ref == 0)
		Delete();
	return ref;*/
}
STDMETHODIMP_(void) HackerTexture3D::GetDevice(THIS_
	/* [annotation] */
	__out  ID3D11Device** ppDevice)
{
	LogDebug("HackerTexture3D::GetDevice(%s@%p) returns %p\n", type_name(this), this, mHackerDevice);

	// Fix ref counting bug that slowly eats away at the device until we
	// crash. In FC4 this can happen after about 10 minutes, or when
	// running in windowed mode during launch.

	// Follow our rule of always calling the original call first to ensure that
	// any side-effects (including ref counting) are activated.
	mOrigTexture3D->GetDevice(ppDevice);

	// Return our wrapped device though.
	if (!(G->enable_hooks & EnableHooks::DEVICE))
		*ppDevice = mHackerDevice;
}

STDMETHODIMP HackerTexture3D::GetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__inout  UINT* pDataSize,
	/* [annotation] */
	__out_bcount_opt(*pDataSize)  void* pData)
{
	LogDebug("HackerTexture3D::GetPrivateData(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigTexture3D->GetPrivateData(guid, pDataSize, pData);
	LogDebug("  returns result = %x, DataSize = %d\n", hr, *pDataSize);

	return hr;
}

STDMETHODIMP HackerTexture3D::SetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in  UINT DataSize,
	/* [annotation] */
	__in_bcount_opt(DataSize)  const void* pData)
{
	LogInfo("HackerTexture3D::SetPrivateData(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());
	LogInfo("  DataSize = %d\n", DataSize);

	HRESULT hr = mOrigTexture3D->SetPrivateData(guid, DataSize, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

STDMETHODIMP HackerTexture3D::SetPrivateDataInterface(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in_opt  const IUnknown* pData)
{
	LogInfo("HackerTexture3D::SetPrivateDataInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigTexture3D->SetPrivateDataInterface(guid, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

void STDMETHODCALLTYPE HackerTexture3D::GetType(
	/* [annotation] */
	_Out_  D3D11_RESOURCE_DIMENSION* pResourceDimension)
{
	LogDebug("HackerTexture3D::GetType(%s@%p) \n", type_name(this), this);
	mOrigTexture3D->GetType(pResourceDimension);
}

void STDMETHODCALLTYPE HackerTexture3D::SetEvictionPriority(
	/* [annotation] */
	_In_  UINT EvictionPriority)
{
	LogDebug("HackerTexture3D::SetEvictionPriority(%s@%p) \n", type_name(this), this);
	mOrigTexture3D->SetEvictionPriority(EvictionPriority);
}

UINT STDMETHODCALLTYPE HackerTexture3D::GetEvictionPriority(void) {
	LogDebug("HackerTexture3D::GetEvictionPriority(%s@%p) \n", type_name(this), this);
	return mOrigTexture3D->GetEvictionPriority();
}

void HackerTexture3D::GetDesc(D3D11_TEXTURE3D_DESC* pDesc)
{
	LogDebug("HackerTexture3D::GetDesc(%s@%p) \n", type_name(this), this);
	*pDesc = orig_desc;
}