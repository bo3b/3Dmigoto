#include "HackerSamplerState.h"

HackerSamplerState::HackerSamplerState(HackerDevice * pHackerDevice, ID3D11SamplerState * pSamplerState, const D3D11_SAMPLER_DESC * pSamplerDesc)
	: mHackerDevice(pHackerDevice), mOrigSamplerState(pSamplerState)
{
	switch (pSamplerDesc->AddressV)
	{
	case D3D11_TEXTURE_ADDRESS_MIRROR:
	case D3D11_TEXTURE_ADDRESS_MIRROR_ONCE:
		v_address_mode = Mirror;
		break;
	default:
		v_address_mode = ClampBorderWrap;
	}
	LogDebug("create sampler state with v_address_mode - %i \n", v_address_mode);
}


HRESULT STDMETHODCALLTYPE HackerSamplerState::QueryInterface(
	/* [in] */ REFIID riid,
	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject)
{
	LogDebug("HackerSamplerState::QueryInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(riid).c_str());

	//if (ppvObject && IsEqualIID(riid, IID_PixelShader)) {
	//	// This is a special case - only 3DMigoto itself should know
	//	// this IID, so this is us checking if it has a HackerDevice.
	//	// There's no need to call through to DX for this one.
	//	AddRef();
	//	*ppvObject = this;
	//	return S_OK;
	//}

	HRESULT hr = mOrigSamplerState->QueryInterface(riid, ppvObject);
	if (FAILED(hr))
	{
		LogInfo("  failed result = %x for %p\n", hr, ppvObject);
		return hr;
	}

	// No need for further checks of null ppvObject, as it could not have successfully
	// called the original in that case.

	if (riid == __uuidof(ID3D11PixelShader))
	{
		*ppvObject = this;
		LogDebug("  return HackerSamplerState(%s@%p) wrapper of %p\n", type_name(this), this, mRealOrigSamplerState);
	}

	LogDebug("  returns result = %x for %p\n", hr, *ppvObject);
	return hr;
}

STDMETHODIMP_(ULONG) HackerSamplerState::AddRef(THIS)
{
	return mOrigSamplerState->AddRef();
}

STDMETHODIMP_(ULONG) HackerSamplerState::Release(THIS)
{
	ULONG ulRef = mOrigSamplerState->Release();
	LogDebug("HackerSamplerState::Release counter=%d, this=%p\n", ulRef, this);

	if (ulRef <= 0)
	{
		if (!gLogDebug)
			LogInfo("HackerSamplerState::Release counter=%d, this=%p\n", ulRef, this);
		LogInfo("  deleting self\n");
		delete this;
		return 0L;
	}
	return ulRef;
}
STDMETHODIMP_(void) HackerSamplerState::GetDevice(THIS_
	/* [annotation] */
	__out  ID3D11Device **ppDevice)
{
	LogDebug("HackerSamplerState::GetDevice(%s@%p) returns %p\n", type_name(this), this, mHackerDevice);

	// Fix ref counting bug that slowly eats away at the device until we
	// crash. In FC4 this can happen after about 10 minutes, or when
	// running in windowed mode during launch.

	// Follow our rule of always calling the original call first to ensure that
	// any side-effects (including ref counting) are activated.
	mOrigSamplerState->GetDevice(ppDevice);

	// Return our wrapped device though.
	if (!(G->enable_hooks & EnableHooks::DEVICE))
		*ppDevice = mHackerDevice;
}

STDMETHODIMP HackerSamplerState::GetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__inout  UINT *pDataSize,
	/* [annotation] */
	__out_bcount_opt(*pDataSize)  void *pData)
{
	LogDebug("HackerSamplerState::GetPrivateData(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigSamplerState->GetPrivateData(guid, pDataSize, pData);
	LogDebug("  returns result = %x, DataSize = %d\n", hr, *pDataSize);

	return hr;
}

STDMETHODIMP HackerSamplerState::SetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in  UINT DataSize,
	/* [annotation] */
	__in_bcount_opt(DataSize)  const void *pData)
{
	LogInfo("HackerSamplerState::SetPrivateData(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());
	LogInfo("  DataSize = %d\n", DataSize);

	HRESULT hr = mOrigSamplerState->SetPrivateData(guid, DataSize, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

STDMETHODIMP HackerSamplerState::SetPrivateDataInterface(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in_opt  const IUnknown *pData)
{
	LogInfo("HackerSamplerState::SetPrivateDataInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigSamplerState->SetPrivateDataInterface(guid, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

void STDMETHODCALLTYPE HackerSamplerState::GetDesc(
	/* [annotation] */
	_Out_  D3D11_SAMPLER_DESC *pDesc)
{
	mOrigSamplerState->GetDesc(pDesc);
}