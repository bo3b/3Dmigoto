//#include "StereoTexture2D.h"
//static ID3D11Texture2D *create_right(HackerDevice *pHackerDevice, const D3D11_TEXTURE2D_DESC * pDesc, const D3D11_SUBRESOURCE_DATA *pInitialData)
//{
//	ID3D11Texture2D* right = nullptr;
//	HRESULT hr = pHackerDevice->GetPassThroughOrigDevice1()->CreateTexture2D(pDesc, pInitialData, &right);
//	if (FAILED(hr))
//		LogDebug("Failed to create stereo right eye - %i \n", hr);
//	return right;
//}
//void StereoTexture2D::Delete()
//{
//	mRightTexture2D->Release();
//	LogInfo("  deleting self\n");
//	delete this;
//}
//ID3D11Texture2D * StereoTexture2D::get(Eye eye)
//{
//	if (eye == Eye::Right)
//		return mRightTexture2D;
//	else
//		return mOrigTexture2D;
//}
//ID3D11Texture2D * StereoTexture2D::left_eye()
//{
//	return mOrigTexture2D;
//}
//ID3D11Texture2D * StereoTexture2D::right_eye()
//{
//	return mRightTexture2D;
//}
//StereoTexture2D::StereoTexture2D(ID3D11Texture2D * pOrigTexture2D, HackerDevice * pHackerDevice, const D3D11_TEXTURE2D_DESC * pDesc, const D3D11_SUBRESOURCE_DATA *pInitialData)
//	: mOrigTexture2D(pOrigTexture2D), mHackerDevice(pHackerDevice), mRightTexture2D(create_right(pHackerDevice, pDesc, pInitialData)), height(pDesc->Height), width(pDesc->Width)
//{
//
//}
//HRESULT STDMETHODCALLTYPE StereoTexture2D::QueryInterface(
//	/* [in] */ REFIID riid,
//	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject)
//{
//	if (riid == IID_StereoTexture2D)
//	{
//		//migoto call
//		*ppvObject = this;
//		return S_OK;
//	}
//	LogDebug("StereoTexture2D::QueryInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(riid).c_str());
//
//	HRESULT hr = mOrigTexture2D->QueryInterface(riid, ppvObject);
//	if (FAILED(hr))
//	{
//		LogInfo("  failed result = %x for %p\n", hr, ppvObject);
//		return hr;
//	}
//
//	// No need for further checks of null ppvObject, as it could not have successfully
//	// called the original in that case.
//
//	if (riid == __uuidof(ID3D11Texture2D))
//	{
//		*ppvObject = this;
//		LogDebug("  return StereoTexture2D(%s@%p) wrapper of %p\n", type_name(this), this, mOrigTexture2D);
//	}
//
//	LogDebug("  returns result = %x for %p\n", hr, *ppvObject);
//	return hr;
//}
//STDMETHODIMP_(ULONG) StereoTexture2D::AddRef(THIS)
//{
//	return mOrigTexture2D->AddRef();
//}
//
//STDMETHODIMP_(ULONG) StereoTexture2D::Release(THIS)
//{
//	ULONG ulRef = mOrigTexture2D->Release();
//	LogDebug("StereoTexture2D::Release counter=%d, this=%p\n", ulRef, this);
//
//	if (ulRef <= 0)
//	{
//		if (!gLogDebug)
//			LogInfo("StereoTexture2D::Release counter=%d, this=%p\n", ulRef, this);
//		Delete();
//		return 0L;
//	}
//	return ulRef;
//}
//STDMETHODIMP_(void) StereoTexture2D::GetDevice(THIS_
//	/* [annotation] */
//	__out  ID3D11Device **ppDevice)
//{
//	LogDebug("StereoTexture2D::GetDevice(%s@%p) returns %p\n", type_name(this), this, mHackerDevice);
//
//	// Fix ref counting bug that slowly eats away at the device until we
//	// crash. In FC4 this can happen after about 10 minutes, or when
//	// running in windowed mode during launch.
//
//	// Follow our rule of always calling the original call first to ensure that
//	// any side-effects (including ref counting) are activated.
//	mOrigTexture2D->GetDevice(ppDevice);
//
//	// Return our wrapped device though.
//	if (!(G->enable_hooks & EnableHooks::DEVICE))
//		*ppDevice = mHackerDevice;
//}
//
//STDMETHODIMP StereoTexture2D::GetPrivateData(THIS_
//	/* [annotation] */
//	__in  REFGUID guid,
//	/* [annotation] */
//	__inout  UINT *pDataSize,
//	/* [annotation] */
//	__out_bcount_opt(*pDataSize)  void *pData)
//{
//	LogDebug("StereoTexture2D::GetPrivateData(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());
//
//	HRESULT hr = mOrigTexture2D->GetPrivateData(guid, pDataSize, pData);
//	LogDebug("  returns result = %x, DataSize = %d\n", hr, *pDataSize);
//
//	return hr;
//}
//
//STDMETHODIMP StereoTexture2D::SetPrivateData(THIS_
//	/* [annotation] */
//	__in  REFGUID guid,
//	/* [annotation] */
//	__in  UINT DataSize,
//	/* [annotation] */
//	__in_bcount_opt(DataSize)  const void *pData)
//{
//	LogInfo("StereoTexture2D::SetPrivateData(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());
//	LogInfo("  DataSize = %d\n", DataSize);
//
//	HRESULT hr = mOrigTexture2D->SetPrivateData(guid, DataSize, pData);
//	LogInfo("  returns result = %x\n", hr);
//
//	return hr;
//}
//
//STDMETHODIMP StereoTexture2D::SetPrivateDataInterface(THIS_
//	/* [annotation] */
//	__in  REFGUID guid,
//	/* [annotation] */
//	__in_opt  const IUnknown *pData)
//{
//	LogInfo("StereoTexture2D::SetPrivateDataInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());
//
//	HRESULT hr = mOrigTexture2D->SetPrivateDataInterface(guid, pData);
//	LogInfo("  returns result = %x\n", hr);
//
//	return hr;
//}
//
//void STDMETHODCALLTYPE StereoTexture2D::GetType(
//	/* [annotation] */
//	_Out_  D3D11_RESOURCE_DIMENSION *pResourceDimension)
//{
//	LogDebug("StereoTexture2D::GetType(%s@%p) \n", type_name(this), this);
//	mOrigTexture2D->GetType(pResourceDimension);
//}
//
//void STDMETHODCALLTYPE StereoTexture2D::SetEvictionPriority(
//	/* [annotation] */
//	_In_  UINT EvictionPriority)
//{
//	LogDebug("StereoTexture2D::SetEvictionPriority(%s@%p) \n", type_name(this), this);
//	mOrigTexture2D->SetEvictionPriority(EvictionPriority);
//	if (mRightTexture2D)
//		mRightTexture2D->SetEvictionPriority(EvictionPriority);
//}
//
//UINT STDMETHODCALLTYPE StereoTexture2D::GetEvictionPriority(void) {
//	LogDebug("StereoTexture2D::GetEvictionPriority(%s@%p) \n", type_name(this), this);
//	return mOrigTexture2D->GetEvictionPriority();
//}
//
//void StereoTexture2D::GetDesc(D3D11_TEXTURE2D_DESC * pDesc)
//{
//	LogDebug("StereoTexture2D::GetDesc(%s@%p) \n", type_name(this), this);
//	mOrigTexture2D->GetDesc(pDesc);
//}
