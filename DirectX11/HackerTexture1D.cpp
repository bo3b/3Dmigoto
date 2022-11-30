//#include "HackerTexture1D.h"
//
////ID3D11Texture1D * HackerTexture1D::orig()
////{
////	return mOrigTexture1D;
////}
//
//HackerTexture1D::HackerTexture1D(ID3D11Texture1D * pOrigTexture1D, HackerDevice * pHackerDevice)
//	: mOrigTexture1D(pOrigTexture1D), HackerTexture(pOrigTexture1D, pHackerDevice, false)
//{
//
//}
//HRESULT STDMETHODCALLTYPE HackerTexture1D::QueryInterface(
//	/* [in] */ REFIID riid,
//	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject)
//{
//	if (riid == IID_HackerTexture)
//	{
//		//migoto call
//		*ppvObject = this;
//		return S_OK;
//	}
//	LogDebug("HackerTexture1D::QueryInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(riid).c_str());
//
//	HRESULT hr = mOrigTexture1D->QueryInterface(riid, ppvObject);
//	if (FAILED(hr))
//	{
//		LogInfo("  failed result = %x for %p\n", hr, ppvObject);
//		return hr;
//	}
//
//	// No need for further checks of null ppvObject, as it could not have successfully
//	// called the original in that case.
//
//	if (riid == __uuidof(ID3D11Texture1D))
//	{
//		*ppvObject = this;
//		LogDebug("  return HackerTexture1D(%s@%p) wrapper of %p\n", type_name(this), this, mOrigTexture1D);
//	}
//
//	LogDebug("  returns result = %x for %p\n", hr, *ppvObject);
//	return hr;
//}
//STDMETHODIMP_(ULONG) HackerTexture1D::AddRef(THIS)
//{
//	return mOrigTexture1D->AddRef();
//}
//
//STDMETHODIMP_(ULONG) HackerTexture1D::Release(THIS)
//{
//	ULONG ulRef = mOrigTexture1D->Release();
//	LogDebug("HackerTexture1D::Release counter=%d, this=%p\n", ulRef, this);
//
//	if (ulRef <= 0)
//	{
//		if (!gLogDebug)
//			LogInfo("HackerTexture1D::Release counter=%d, this=%p\n", ulRef, this);
//		LogInfo("  deleting self\n");
//		delete this;
//		return 0L;
//	}
//	return ulRef;
//}
//STDMETHODIMP_(void) HackerTexture1D::GetDevice(THIS_
//	/* [annotation] */
//	__out  ID3D11Device **ppDevice)
//{
//	LogDebug("HackerTexture1D::GetDevice(%s@%p) returns %p\n", type_name(this), this, mHackerDevice);
//
//	// Fix ref counting bug that slowly eats away at the device until we
//	// crash. In FC4 this can happen after about 10 minutes, or when
//	// running in windowed mode during launch.
//
//	// Follow our rule of always calling the original call first to ensure that
//	// any side-effects (including ref counting) are activated.
//	mOrigTexture1D->GetDevice(ppDevice);
//
//	// Return our wrapped device though.
//	if (!(G->enable_hooks & EnableHooks::DEVICE))
//		*ppDevice = mHackerDevice;
//}
//
//STDMETHODIMP HackerTexture1D::GetPrivateData(THIS_
//	/* [annotation] */
//	__in  REFGUID guid,
//	/* [annotation] */
//	__inout  UINT *pDataSize,
//	/* [annotation] */
//	__out_bcount_opt(*pDataSize)  void *pData)
//{
//	LogDebug("HackerTexture1D::GetPrivateData(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());
//
//	HRESULT hr = mOrigTexture1D->GetPrivateData(guid, pDataSize, pData);
//	LogDebug("  returns result = %x, DataSize = %d\n", hr, *pDataSize);
//
//	return hr;
//}
//
//STDMETHODIMP HackerTexture1D::SetPrivateData(THIS_
//	/* [annotation] */
//	__in  REFGUID guid,
//	/* [annotation] */
//	__in  UINT DataSize,
//	/* [annotation] */
//	__in_bcount_opt(DataSize)  const void *pData)
//{
//	LogInfo("HackerTexture1D::SetPrivateData(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());
//	LogInfo("  DataSize = %d\n", DataSize);
//
//	HRESULT hr = mOrigTexture1D->SetPrivateData(guid, DataSize, pData);
//	LogInfo("  returns result = %x\n", hr);
//
//	return hr;
//}
//
//STDMETHODIMP HackerTexture1D::SetPrivateDataInterface(THIS_
//	/* [annotation] */
//	__in  REFGUID guid,
//	/* [annotation] */
//	__in_opt  const IUnknown *pData)
//{
//	LogInfo("HackerTexture1D::SetPrivateDataInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());
//
//	HRESULT hr = mOrigTexture1D->SetPrivateDataInterface(guid, pData);
//	LogInfo("  returns result = %x\n", hr);
//
//	return hr;
//}
//
//void STDMETHODCALLTYPE HackerTexture1D::GetType(
//	/* [annotation] */
//	_Out_  D3D11_RESOURCE_DIMENSION *pResourceDimension)
//{
//	LogDebug("HackerTexture1D::GetType(%s@%p) \n", type_name(this), this);
//	mOrigTexture1D->GetType(pResourceDimension);
//}
//
//void STDMETHODCALLTYPE HackerTexture1D::SetEvictionPriority(
//	/* [annotation] */
//	_In_  UINT EvictionPriority)
//{
//	LogDebug("HackerTexture1D::SetEvictionPriority(%s@%p) \n", type_name(this), this);
//	mOrigTexture1D->SetEvictionPriority(EvictionPriority);
//}
//
//UINT STDMETHODCALLTYPE HackerTexture1D::GetEvictionPriority(void) {
//	LogDebug("HackerTexture1D::GetEvictionPriority(%s@%p) \n", type_name(this), this);
//	return mOrigTexture1D->GetEvictionPriority();
//}
//
//void HackerTexture1D::GetDesc(D3D11_TEXTURE1D_DESC * pDesc)
//{
//	LogDebug("HackerTexture1D::GetDesc(%s@%p) \n", type_name(this), this);
//	mOrigTexture1D->GetDesc(pDesc);
//}
#include "HackerTexture1D.h"
void HackerTexture1D::Delete()
{
	HackerResource::Delete();

	delete this;
}
HackerTexture1D::HackerTexture1D(ID3D11Texture1D* pOrigTexture1D, HackerDeviceDirectMode* pHackerDevice, const D3D11_TEXTURE1D_DESC* pOrigDesc, ID3D11Texture1D* pRightTex)
	: HackerResource(pHackerDevice, RenderTargetStereoMode::Duplication, pRightTex ? true : false, pOrigDesc->MipLevels, pOrigDesc->ArraySize, 1, pOrigDesc->Width, pOrigTexture1D, pRightTex, true),
	mOrigTexture1D(pOrigTexture1D)
	, orig_desc(*pOrigDesc)
	, mRightTexture1D(pRightTex)
{
	orig_desc.MipLevels = mip_levels;
	wrappedResource = this;
	wrappedTex1D = this;
}
void HackerTexture1D::deferred_stereoize(HackerContextDirectMode* pContext)
{
	LogDebug("deferred_stereoize texture1D = %p \n", this);
	m_is_stereo = true;
	//if (m_rt_stereo_mode == RenderTargetStereoMode::Duplication)
	//{
		D3D11_TEXTURE1D_DESC desc;
		mOrigTexture1D->GetDesc(&desc);
		desc.CPUAccessFlags = 0;
		desc.Usage = D3D11_USAGE_DEFAULT;
		HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateTexture1D(&desc, nullptr, &mRightTexture1D);
		if (FAILED(hr))
			LogDebug("failed to create right srv - %i \n", hr);
		else {
			pContext->GetActualPassThroughOrigContext1()->CopyResource(mRightTexture1D, mOrigTexture1D);
			mHackerDevice->migotoResourceCount++;
			rightResource = mRightTexture1D;
		}
		//mRightResource = mRightTexture1D;
	//}
	deferred_stereoize_create_views();
}
//ID3D11Resource* HackerTexture1D::origResource()
//{
//	return mOrigTexture1D;
//}
//ID3D11Resource* HackerTexture1D::rightResource()
//{
//	return mRightTexture1D;
//}
//ID3D11Resource* HackerTexture1D::wrappedRealResource()
//{
//	return this;
//}
//HackerResource* HackerTexture1D::hackerResourceDerived()
//{
//	return this;
//}
HRESULT STDMETHODCALLTYPE HackerTexture1D::QueryInterface(
	/* [in] */ REFIID riid,
	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR* __RPC_FAR* ppvObject)
{

	if (ppvObject && IsEqualIID(riid, IID_HackerResource))
	{
		//migoto call
		*ppvObject = hackerResource();
		return S_OK;
	}
	LogDebug("HackerTexture1D::QueryInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(riid).c_str());

	HRESULT hr = TrampolineQueryInterface(mOrigTexture1D, riid, ppvObject);
	if (FAILED(hr))
	{
		LogInfo("  failed result = %x for %p\n", hr, ppvObject);
		return hr;
	}

	// No need for further checks of null ppvObject, as it could not have successfully
	// called the original in that case.

	if (riid == __uuidof(ID3D11Texture1D))
	{
		*ppvObject = this;
		LogDebug("  __uuidof(ID3D11Texture1D) return HackerTexture1D(%s@%p) wrapper of %p\n", type_name(this), this, mOrigTexture1D);
	}
	LogDebug("  returns result = %x for %p\n", hr, *ppvObject);
	return hr;
}
STDMETHODIMP_(ULONG) HackerTexture1D::AddRef(THIS)
{
	ULONG ref = mOrigTexture1D->AddRef();
	INT adjusted = (INT)ref - geo11Ref;
	return adjusted >= 0 ? (ULONG)adjusted : 0;
}

STDMETHODIMP_(ULONG) HackerTexture1D::Release(THIS)
{
	ULONG ref = mOrigTexture1D->Release();
	INT adjusted = (INT)ref - geo11Ref;
	if (ref == 0 && geo11Ref == 0)
		Delete();
	return adjusted >= 0 ? (ULONG)adjusted : 0;
	//UINT ref = mOrigTexture1D->Release();
	//if (ref == 0)
	//	Delete();
	//return ref;
}
STDMETHODIMP_(void) HackerTexture1D::GetDevice(THIS_
	/* [annotation] */
	__out  ID3D11Device** ppDevice)
{
	LogDebug("HackerTexture1D::GetDevice(%s@%p) returns %p\n", type_name(this), this, mHackerDevice);

	// Fix ref counting bug that slowly eats away at the device until we
	// crash. In FC4 this can happen after about 10 minutes, or when
	// running in windowed mode during launch.

	// Follow our rule of always calling the original call first to ensure that
	// any side-effects (including ref counting) are activated.
	mOrigTexture1D->GetDevice(ppDevice);

	// Return our wrapped device though.
	if (!(G->enable_hooks & EnableHooks::DEVICE))
		*ppDevice = mHackerDevice;
}

STDMETHODIMP HackerTexture1D::GetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__inout  UINT* pDataSize,
	/* [annotation] */
	__out_bcount_opt(*pDataSize)  void* pData)
{
	LogDebug("HackerTexture1D::GetPrivateData(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigTexture1D->GetPrivateData(guid, pDataSize, pData);
	LogDebug("  returns result = %x, DataSize = %d\n", hr, *pDataSize);

	return hr;
}

STDMETHODIMP HackerTexture1D::SetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in  UINT DataSize,
	/* [annotation] */
	__in_bcount_opt(DataSize)  const void* pData)
{
	LogInfo("HackerTexture1D::SetPrivateData(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());
	LogInfo("  DataSize = %d\n", DataSize);

	HRESULT hr = mOrigTexture1D->SetPrivateData(guid, DataSize, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

STDMETHODIMP HackerTexture1D::SetPrivateDataInterface(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in_opt  const IUnknown* pData)
{
	LogInfo("HackerTexture1D::SetPrivateDataInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigTexture1D->SetPrivateDataInterface(guid, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

void STDMETHODCALLTYPE HackerTexture1D::GetType(
	/* [annotation] */
	_Out_  D3D11_RESOURCE_DIMENSION* pResourceDimension)
{
	LogDebug("HackerTexture1D::GetType(%s@%p) \n", type_name(this), this);
	mOrigTexture1D->GetType(pResourceDimension);
}

void STDMETHODCALLTYPE HackerTexture1D::SetEvictionPriority(
	/* [annotation] */
	_In_  UINT EvictionPriority)
{
	LogDebug("HackerTexture1D::SetEvictionPriority(%s@%p) \n", type_name(this), this);
	mOrigTexture1D->SetEvictionPriority(EvictionPriority);
}

UINT STDMETHODCALLTYPE HackerTexture1D::GetEvictionPriority(void) {
	LogDebug("HackerTexture1D::GetEvictionPriority(%s@%p) \n", type_name(this), this);
	return mOrigTexture1D->GetEvictionPriority();
}

void HackerTexture1D::GetDesc(D3D11_TEXTURE1D_DESC* pDesc)
{
	LogDebug("HackerTexture1D::GetDesc(%s@%p) \n", type_name(this), this);
	*pDesc = orig_desc;
}