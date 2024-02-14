//#include "HackerBuffer.h"
////ID3D11Buffer * HackerBuffer::orig()
////{
////	return mOrigBuffer;
////}
//HackerBuffer::HackerBuffer(ID3D11Buffer *pOrigBuffer, HackerDevice *pHackerDevice)
//	: mOrigBuffer(pOrigBuffer), HackerResource(pOrigBuffer, pHackerDevice, nullptr)
//{
//
//}
//HRESULT STDMETHODCALLTYPE HackerBuffer::QueryInterface(
//	/* [in] */ REFIID riid,
//	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject)
//{
//	LogDebug("HackerBuffer::QueryInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(riid).c_str());
//
//	HRESULT hr = mOrigBuffer->QueryInterface(riid, ppvObject);
//	if (FAILED(hr))
//	{
//		LogInfo("  failed result = %x for %p\n", hr, ppvObject);
//		return hr;
//	}
//
//	// No need for further checks of null ppvObject, as it could not have successfully
//	// called the original in that case.
//
//	if (riid == __uuidof(ID3D11Buffer))
//	{
//		*ppvObject = this;
//		LogDebug("  return HackerBuffer(%s@%p) wrapper of %p\n", type_name(this), this, mOrigBuffer);
//	}
//
//	LogDebug("  returns result = %x for %p\n", hr, *ppvObject);
//	return hr;
//}
//STDMETHODIMP_(ULONG) HackerBuffer::AddRef(THIS)
//{
//	return mOrigBuffer->AddRef();
//}
//
//STDMETHODIMP_(ULONG) HackerBuffer::Release(THIS)
//{
//	ULONG ulRef = mOrigBuffer->Release();
//	LogDebug("HackerBuffer::Release counter=%d, this=%p\n", ulRef, this);
//
//	if (ulRef <= 0)
//	{
//		if (!gLogDebug)
//			LogInfo("HackerBuffer::Release counter=%d, this=%p\n", ulRef, this);
//		LogInfo("  deleting self\n");
//		delete this;
//		return 0L;
//	}
//	return ulRef;
//}
//STDMETHODIMP_(void) HackerBuffer::GetDevice(THIS_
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
//	mOrigBuffer->GetDevice(ppDevice);
//
//	// Return our wrapped device though.
//	if (!(G->enable_hooks & EnableHooks::DEVICE))
//		*ppDevice = mHackerDevice;
//}
//
//STDMETHODIMP HackerBuffer::GetPrivateData(THIS_
//	/* [annotation] */
//	__in  REFGUID guid,
//	/* [annotation] */
//	__inout  UINT *pDataSize,
//	/* [annotation] */
//	__out_bcount_opt(*pDataSize)  void *pData)
//{
//	LogDebug("HackerBuffer::GetPrivateData(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());
//
//	HRESULT hr = mOrigBuffer->GetPrivateData(guid, pDataSize, pData);
//	LogDebug("  returns result = %x, DataSize = %d\n", hr, *pDataSize);
//
//	return hr;
//}
//
//STDMETHODIMP HackerBuffer::SetPrivateData(THIS_
//	/* [annotation] */
//	__in  REFGUID guid,
//	/* [annotation] */
//	__in  UINT DataSize,
//	/* [annotation] */
//	__in_bcount_opt(DataSize)  const void *pData)
//{
//	LogInfo("HackerBuffer::SetPrivateData(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());
//	LogInfo("  DataSize = %d\n", DataSize);
//
//	HRESULT hr = mOrigBuffer->SetPrivateData(guid, DataSize, pData);
//	LogInfo("  returns result = %x\n", hr);
//
//	return hr;
//}
//
//STDMETHODIMP HackerBuffer::SetPrivateDataInterface(THIS_
//	/* [annotation] */
//	__in  REFGUID guid,
//	/* [annotation] */
//	__in_opt  const IUnknown *pData)
//{
//	LogInfo("HackerBuffer::SetPrivateDataInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());
//
//	HRESULT hr = mOrigBuffer->SetPrivateDataInterface(guid, pData);
//	LogInfo("  returns result = %x\n", hr);
//
//	return hr;
//}
//
//void STDMETHODCALLTYPE HackerBuffer::GetType(
//	/* [annotation] */
//	_Out_  D3D11_RESOURCE_DIMENSION *pResourceDimension)
//{
//	LogDebug("HackerBuffer::GetType(%s@%p) \n", type_name(this), this);
//	mOrigBuffer->GetType(pResourceDimension);
//}
//
//void STDMETHODCALLTYPE HackerBuffer::SetEvictionPriority(
//	/* [annotation] */
//	_In_  UINT EvictionPriority)
//{
//	LogDebug("HackerTexture3D::SetEvictionPriority(%s@%p) \n", type_name(this), this);
//	mOrigBuffer->SetEvictionPriority(EvictionPriority);
//}
//
//UINT STDMETHODCALLTYPE HackerBuffer::GetEvictionPriority(void) {
//	LogDebug("HackerTexture3D::GetEvictionPriority(%s@%p) \n", type_name(this), this);
//	return mOrigBuffer->GetEvictionPriority();
//}
//
//void HackerBuffer::GetDesc(D3D11_BUFFER_DESC * pDesc)
//{
//	LogDebug("HackerTexture3D::GetDesc(%s@%p) \n", type_name(this), this);
//	mOrigBuffer->GetDesc(pDesc);
//}
#include "HackerBuffer.h"
void HackerBuffer::Delete()
{
	/*if (mRightBuffer) {
		mRightBuffer->Release();
		mHackerDevice->migotoResourceCount--;
	}*/
	HackerResource::Delete();
	boundBuffer->setBuffer(nullptr);
	delete this;
}
HackerBuffer::HackerBuffer(ID3D11Buffer* pOrigBuffer, HackerDeviceDirectMode* pHackerDevice, const D3D11_BUFFER_DESC* pOrigDesc, ID3D11Buffer *pRightBuffer)
	: HackerResource(pHackerDevice, RenderTargetStereoMode::Duplication, pRightBuffer ? true : false, 1, 1, 1, pOrigDesc->ByteWidth, pOrigBuffer, pRightBuffer, true),
	mOrigBuffer(pOrigBuffer)
	, orig_desc(*pOrigDesc)
	, mRightBuffer(pRightBuffer)
{
	wrappedResource = this;
	wrappedBuffer = this;
	boundBuffer.Attach(new BoundHackerBuffer(this));

	new HackerBufferReleaseTracker(this);
}
void HackerBuffer::deferred_stereoize(HackerContextDirectMode* pContext)
{
	LogDebug("deferred_stereoize buffer = %p \n", this);
	m_is_stereo = true;
	//if (m_rt_stereo_mode == RenderTargetStereoMode::Duplication)
	//{
		D3D11_BUFFER_DESC desc;
		mOrigBuffer->GetDesc(&desc);
		desc.CPUAccessFlags = 0;
		desc.Usage = D3D11_USAGE_DEFAULT;
		HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateBuffer(&desc, nullptr, &mRightBuffer);
		if (FAILED(hr))
			LogDebug("failed to create right buffer - %i \n", hr);
		else {
			pContext->GetActualPassThroughOrigContext1()->CopyResource(mRightBuffer, mOrigBuffer);
			mHackerDevice->migotoResourceCount++;
			rightResource = mRightBuffer;
		}
		//mRightResource = mRightBuffer;
	//}
	deferred_stereoize_create_views();
}
//ID3D11Resource* HackerBuffer::origResource()
//{
//	return mOrigBuffer;
//}
//ID3D11Resource* HackerBuffer::rightResource()
//{
//	return mRightBuffer;
//}
//ID3D11Resource* HackerBuffer::wrappedRealResource()
//{
//	return this;
//}
//HackerResource* HackerBuffer::hackerResourceDerived()
//{
//	return this;
//}
HRESULT STDMETHODCALLTYPE HackerBuffer::QueryInterface(
	/* [in] */ REFIID riid,
	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR* __RPC_FAR* ppvObject)
{

	if (ppvObject && IsEqualIID(riid, IID_HackerResource))
	{
		//migoto call
		*ppvObject = hackerResource();
		return S_OK;
	}
	LogDebug("HackerBuffer::QueryInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(riid).c_str());

	HRESULT hr = TrampolineQueryInterface(mOrigBuffer, riid, ppvObject);
	if (FAILED(hr))
	{
		LogInfo("  failed result = %x for %p\n", hr, ppvObject);
		return hr;
	}

	// No need for further checks of null ppvObject, as it could not have successfully
	// called the original in that case.

	if (riid == __uuidof(ID3D11Buffer))
	{
		*ppvObject = this;
		LogDebug("  __uuidof(ID3D11Buffer) return HackerBuffer(%s@%p) wrapper of %p\n", type_name(this), this, mOrigBuffer);
	}
	LogDebug("  returns result = %x for %p\n", hr, *ppvObject);
	return hr;
}
STDMETHODIMP_(ULONG) HackerBuffer::AddRef(THIS)
{
	ULONG ref = mOrigBuffer->AddRef();
	INT adjusted = (INT)ref - geo11Ref;
	return adjusted >= 0 ? (ULONG)adjusted : 0;
}

STDMETHODIMP_(ULONG) HackerBuffer::Release(THIS)
{
	INT _geo11Ref = geo11Ref;
	ULONG ref = mOrigBuffer->Release();
	INT adjusted = (INT)ref - _geo11Ref;
	//if (ref == 0 && geo11Ref == 0)
		//Delete();
	return adjusted >= 0 ? (ULONG)adjusted : 0;
	//UINT ref = mOrigBuffer->Release();
	////if (ref == 0)
	//	//Delete();
	//return ref;
}
STDMETHODIMP_(void) HackerBuffer::GetDevice(THIS_
	/* [annotation] */
	__out  ID3D11Device** ppDevice)
{
	LogDebug("HackerBuffer::GetDevice(%s@%p) returns %p\n", type_name(this), this, mHackerDevice);

	// Fix ref counting bug that slowly eats away at the device until we
	// crash. In FC4 this can happen after about 10 minutes, or when
	// running in windowed mode during launch.

	// Follow our rule of always calling the original call first to ensure that
	// any side-effects (including ref counting) are activated.
	mOrigBuffer->GetDevice(ppDevice);

	// Return our wrapped device though.
	if (!(G->enable_hooks & EnableHooks::DEVICE))
		*ppDevice = mHackerDevice;
}

STDMETHODIMP HackerBuffer::GetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__inout  UINT* pDataSize,
	/* [annotation] */
	__out_bcount_opt(*pDataSize)  void* pData)
{
	LogDebug("HackerBuffer::GetPrivateData(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigBuffer->GetPrivateData(guid, pDataSize, pData);
	LogDebug("  returns result = %x, DataSize = %d\n", hr, *pDataSize);

	return hr;
}

STDMETHODIMP HackerBuffer::SetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in  UINT DataSize,
	/* [annotation] */
	__in_bcount_opt(DataSize)  const void* pData)
{
	LogDebug("HackerBuffer::SetPrivateData(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());
	LogDebug("  DataSize = %d\n", DataSize);

	HRESULT hr = mOrigBuffer->SetPrivateData(guid, DataSize, pData);
	LogDebug("  returns result = %x\n", hr);

	return hr;
}

STDMETHODIMP HackerBuffer::SetPrivateDataInterface(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in_opt  const IUnknown* pData)
{
	LogInfo("HackerBuffer::SetPrivateDataInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigBuffer->SetPrivateDataInterface(guid, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

void STDMETHODCALLTYPE HackerBuffer::GetType(
	/* [annotation] */
	_Out_  D3D11_RESOURCE_DIMENSION* pResourceDimension)
{
	LogDebug("HackerBuffer::GetType(%s@%p) \n", type_name(this), this);
	mOrigBuffer->GetType(pResourceDimension);
}

void STDMETHODCALLTYPE HackerBuffer::SetEvictionPriority(
	/* [annotation] */
	_In_  UINT EvictionPriority)
{
	LogDebug("HackerBuffer::SetEvictionPriority(%s@%p) \n", type_name(this), this);
	mOrigBuffer->SetEvictionPriority(EvictionPriority);
}

UINT STDMETHODCALLTYPE HackerBuffer::GetEvictionPriority(void) {
	LogDebug("HackerBuffer::GetEvictionPriority(%s@%p) \n", type_name(this), this);
	return mOrigBuffer->GetEvictionPriority();
}

void HackerBuffer::GetDesc(D3D11_BUFFER_DESC* pDesc)
{
	LogDebug("HackerBuffer::GetDesc(%s@%p) \n", type_name(this), this);
	*pDesc = orig_desc;
}

DEFINE_GUID(HackerBufferReleaseTrackerGuid,
	0x6ac9a4ee, 0xb2ce, 0x11ec, 0xb9, 0x09, 0x02, 0x42, 0xac, 0x12, 0x00, 0x02);

HackerBufferReleaseTracker::HackerBufferReleaseTracker(HackerBuffer* buffer) :
	buffer(buffer)
{
	ref = 0;
	HRESULT hr = buffer->mOrigBuffer->SetPrivateDataInterface(HackerBufferReleaseTrackerGuid, this);
}

HRESULT STDMETHODCALLTYPE HackerBufferReleaseTracker::QueryInterface(REFIID riid, _COM_Outptr_ void** ppvObject)
{
	LogInfo("ResourceReleaseTracker::QueryInterface(%p:%p) called with IID: %s\n", this, buffer, NameFromIID(riid).c_str());

	// The only interface we support is IUnknown
	if (ppvObject && IsEqualIID(riid, IID_IUnknown)) {
		AddRef();
		*ppvObject = this;
		return S_OK;
	}

	return E_NOINTERFACE;
}

ULONG STDMETHODCALLTYPE HackerBufferReleaseTracker::AddRef(void)
{
	ULONG ret = ++ref;
	return ret;
}

ULONG STDMETHODCALLTYPE HackerBufferReleaseTracker::Release(void)
{
	ULONG ret = --ref;
	if (ret == 0) {
		buffer->Delete();
		delete this;
	}
	return ret;
}