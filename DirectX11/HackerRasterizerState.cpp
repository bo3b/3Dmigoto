#include "HackerRasterizerState.h"
//
HackerRasterizerState::HackerRasterizerState(HackerDeviceDirectMode* pHackerDevice, ID3D11RasterizerState * pRasterizerState, D3D11_RASTERIZER_DESC *pOrigDesc)
	: mHackerDevice(pHackerDevice), mOrigRasterizerState(pRasterizerState), mOrigRasterizerState1(nullptr), mOrigDesc(*pOrigDesc), mOrigScissorEnabled(pOrigDesc->ScissorEnable), mOrigRasterizerStateScissorDisabled(nullptr)//, mState1(false)
{
}
HackerRasterizerState::HackerRasterizerState(HackerDeviceDirectMode* pHackerDevice, ID3D11RasterizerState1 * pRasterizerState, D3D11_RASTERIZER_DESC1 *pOrigDesc)
	: mHackerDevice(pHackerDevice), mOrigRasterizerState(pRasterizerState), mOrigRasterizerState1(pRasterizerState), mOrigDesc1(*pOrigDesc), mOrigScissorEnabled(pOrigDesc->ScissorEnable), mOrigRasterizerStateScissorDisabled(nullptr)//, mState1(true)
{
	mOrigDesc.AntialiasedLineEnable = mOrigDesc1.AntialiasedLineEnable;
	mOrigDesc.CullMode = mOrigDesc1.CullMode;
	mOrigDesc.DepthBias = mOrigDesc1.DepthBias;
	mOrigDesc.DepthBiasClamp = mOrigDesc1.DepthBiasClamp;
	mOrigDesc.DepthClipEnable = mOrigDesc1.DepthClipEnable;
	mOrigDesc.FillMode = mOrigDesc1.FillMode;
	mOrigDesc.FrontCounterClockwise = mOrigDesc1.FrontCounterClockwise;
	mOrigDesc.MultisampleEnable = mOrigDesc1.MultisampleEnable;
	mOrigDesc.ScissorEnable = mOrigDesc1.ScissorEnable;
	mOrigDesc.SlopeScaledDepthBias = mOrigDesc1.SlopeScaledDepthBias;
}
HRESULT STDMETHODCALLTYPE HackerRasterizerState::QueryInterface(
	/* [in] */ REFIID riid,
	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject)
{
	LogDebug("HackerRasterizerState::QueryInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(riid).c_str());

	HRESULT hr = mOrigRasterizerState->QueryInterface(riid, ppvObject);
	if (FAILED(hr))
	{
		LogInfo("  failed result = %x for %p\n", hr, ppvObject);
		return hr;
	}

	// No need for further checks of null ppvObject, as it could not have successfully
	// called the original in that case.

	if (riid == __uuidof(ID3D11RasterizerState) || riid == __uuidof(ID3D11RasterizerState1))
	{
		*ppvObject = this;
		LogDebug("  return HackerRasterizerState(%s@%p) wrapper of %p\n", type_name(this), this, mOrigRasterizerState);
	}
	LogDebug("  returns result = %x for %p\n", hr, *ppvObject);
	return hr;
}
STDMETHODIMP_(ULONG) HackerRasterizerState::AddRef(THIS)
{
	LogDebug("HackerRasterizerState::AddRef \n");
	return mOrigRasterizerState->AddRef();
}

STDMETHODIMP_(ULONG) HackerRasterizerState::Release(THIS)
{
	CRITICAL_SECTION* cs = nullptr;
	if (mOrigRasterizerState1)
		cs = &mHackerDevice->mRasterStatesCS1;
	else
		cs = &mHackerDevice->mRasterStatesCS;
	EnterCriticalSection(cs);
	ULONG ulRef = mOrigRasterizerState->Release();
	LogDebug("HackerRasterizerState::Release counter=%d, this=%p\n", ulRef, this);

	if (ulRef <= 0)
	{
		for (auto& it : mMergedRasterStates)
			it.second->Release();
		mHackerDevice->migotoResourceCount -= (UINT)mMergedRasterStates.size();
		mMergedRasterStates.clear();
		if (mOrigRasterizerStateScissorDisabled)
		{
			mHackerDevice->migotoResourceCount--;
			mOrigRasterizerStateScissorDisabled->Release();
		}

		if (mOrigRasterizerState1)
			mHackerDevice->mRasterStates1.erase(mOrigRasterizerState1);
		else
			mHackerDevice->mRasterStates.erase(mOrigRasterizerState);

		LeaveCriticalSection(cs);
		if (!gLogDebug)
			LogInfo("HackerRasterizerState::Release counter=%d, this=%p\n", ulRef, this);
		LogInfo("  deleting self\n");
		delete this;
		return 0L;
	}
	LeaveCriticalSection(cs);
	return ulRef;
}
STDMETHODIMP_(void) HackerRasterizerState::GetDevice(THIS_
	/* [annotation] */
	__out  ID3D11Device **ppDevice)
{
	LogDebug("HackerRasterizerState::GetDevice(%s@%p) returns %p\n", type_name(this), this, mHackerDevice);

	// Fix ref counting bug that slowly eats away at the device until we
	// crash. In FC4 this can happen after about 10 minutes, or when
	// running in windowed mode during launch.

	// Follow our rule of always calling the original call first to ensure that
	// any side-effects (including ref counting) are activated.
	mOrigRasterizerState->GetDevice(ppDevice);

	// Return our wrapped device though.
	if (!(G->enable_hooks & EnableHooks::DEVICE))
		*ppDevice = mHackerDevice;
}

STDMETHODIMP HackerRasterizerState::GetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__inout  UINT *pDataSize,
	/* [annotation] */
	__out_bcount_opt(*pDataSize)  void *pData)
{
	LogDebug("HackerRasterizerState::GetPrivateData(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigRasterizerState->GetPrivateData(guid, pDataSize, pData);
	LogDebug("  returns result = %x, DataSize = %d\n", hr, *pDataSize);

	return hr;
}

STDMETHODIMP HackerRasterizerState::SetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in  UINT DataSize,
	/* [annotation] */
	__in_bcount_opt(DataSize)  const void *pData)
{
	LogInfo("HackerRasterizerState::SetPrivateData(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());
	LogInfo("  DataSize = %d\n", DataSize);

	HRESULT hr = mOrigRasterizerState->SetPrivateData(guid, DataSize, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

STDMETHODIMP HackerRasterizerState::SetPrivateDataInterface(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in_opt  const IUnknown *pData)
{
	LogInfo("HackerRasterizerState::SetPrivateDataInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigRasterizerState->SetPrivateDataInterface(guid, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}
void HackerRasterizerState::GetDesc(D3D11_RASTERIZER_DESC * pDesc)
{
	LogDebug("HackerRasterizerState::GetDesc(%s@%p) \n", type_name(this), this);
	*pDesc = mOrigDesc;
}
void HackerRasterizerState::GetDesc1(D3D11_RASTERIZER_DESC1 * pDesc)
{
	LogDebug("HackerRasterizerState::GetDesc1(%s@%p) \n", type_name(this), this);
	*pDesc = mOrigDesc1;
}