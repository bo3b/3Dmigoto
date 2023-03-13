#include "HackerCommandList.h"
#include "HackerShader.h"
HackerCommandList::HackerCommandList(HackerDeviceDirectMode* pHackerDevice, ID3D11CommandList* pCommandList, float setSep, float setConv, bool cbParamUsed, std::unordered_map<iniParam, float>* pIniParams, std::unordered_map<CopiedMatrix*, HackerVertexShader*>* pCopiedMatrices)
	: mHackerDevice(pHackerDevice), mOrigCommandList(pCommandList), setSep(setSep), setConv(setConv), cbParamUsed(cbParamUsed), iniParams(*pIniParams)//, copiedMatrices(*pCopiedMatrices)
{
	for (auto it : *(pCopiedMatrices)) {
		it.second->AddRefGeo11();
		copiedMatrices.emplace(it);
	}
}

HRESULT STDMETHODCALLTYPE HackerCommandList::QueryInterface(
	/* [in] */ REFIID riid,
	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR* __RPC_FAR* ppvObject)
{
	LogDebug("HackerCommandList::QueryInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(riid).c_str());

	HRESULT hr = mOrigCommandList->QueryInterface(riid, ppvObject);
	if (FAILED(hr))
	{
		LogInfo("  failed result = %x for %p\n", hr, ppvObject);
		return hr;
	}

	// No need for further checks of null ppvObject, as it could not have successfully
	// called the original in that case.

	if (riid == __uuidof(ID3D11CommandList))
	{
		*ppvObject = this;
		LogDebug("  return HackerCommandList(%s@%p) wrapper of %p\n", type_name(this), this, mOrigCommandList);
	}

	LogDebug("  returns result = %x for %p\n", hr, *ppvObject);
	return hr;
}
STDMETHODIMP_(ULONG) HackerCommandList::AddRef(THIS)
{
	return mOrigCommandList->AddRef();
}

STDMETHODIMP_(ULONG) HackerCommandList::Release(THIS)
{
	ULONG ulRef = mOrigCommandList->Release();
	LogDebug("HackerCommandList::Release counter=%d, this=%p\n", ulRef, this);

	if (ulRef <= 0)
	{
		if (!gLogDebug)
			LogInfo("HackerCommandList::Release counter=%d, this=%p\n", ulRef, this);
		LogInfo("  deleting self\n");
		for (auto it : copiedMatrices)
			it.second->ReleaseGeo11();
		delete this;
		return 0L;
	}
	return ulRef;
}
STDMETHODIMP_(void) HackerCommandList::GetDevice(THIS_
	/* [annotation] */
	__out  ID3D11Device** ppDevice)
{
	LogDebug("HackerCommandList::GetDevice(%s@%p) returns %p\n", type_name(this), this, mHackerDevice);

	// Fix ref counting bug that slowly eats away at the device until we
	// crash. In FC4 this can happen after about 10 minutes, or when
	// running in windowed mode during launch.

	// Follow our rule of always calling the original call first to ensure that
	// any side-effects (including ref counting) are activated.
	mOrigCommandList->GetDevice(ppDevice);

	// Return our wrapped device though.
	if (!(G->enable_hooks & EnableHooks::DEVICE))
		*ppDevice = mHackerDevice;
}

STDMETHODIMP HackerCommandList::GetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__inout  UINT* pDataSize,
	/* [annotation] */
	__out_bcount_opt(*pDataSize)  void* pData)
{
	LogDebug("HackerCommandList::GetPrivateData(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigCommandList->GetPrivateData(guid, pDataSize, pData);
	LogDebug("  returns result = %x, DataSize = %d\n", hr, *pDataSize);

	return hr;
}

STDMETHODIMP HackerCommandList::SetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in  UINT DataSize,
	/* [annotation] */
	__in_bcount_opt(DataSize)  const void* pData)
{
	LogInfo("HackerCommandList::SetPrivateData(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());
	LogInfo("  DataSize = %d\n", DataSize);

	HRESULT hr = mOrigCommandList->SetPrivateData(guid, DataSize, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

STDMETHODIMP HackerCommandList::SetPrivateDataInterface(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in_opt  const IUnknown* pData)
{
	LogInfo("HackerCommandList::SetPrivateDataInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigCommandList->SetPrivateDataInterface(guid, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

UINT STDMETHODCALLTYPE HackerCommandList::GetContextFlags(THIS_)
{
	LogInfo("HackerCommandList::GetContextFlags(%s@%p)\n", type_name(this), this);

	UINT ret = mOrigCommandList->GetContextFlags();
	LogInfo("  returns result = %u\n", ret);

	return ret;
}
HackerCommandListDepthStats::HackerCommandListDepthStats(HackerDeviceDirectMode* pHackerDevice, ID3D11CommandList * pCommandList, float setSep, float setConv, bool cbParamUsed, std::unordered_map<iniParam, float>* pIniParams, draw_stats *pStats, int start_clear_index, draw_stats *pStart_clear_stats, draw_stats *pEnd_clear_stats, std::unordered_map<HackerTexture2D*, depth_source_info> *pDepth_info, std::unordered_map<CopiedMatrix*, HackerVertexShader*>* pCopiedMatrices)// , std::vector<draw_stats> *pDepth_buffer_clears)
	: HackerCommandList(pHackerDevice, pCommandList, setSep, setConv, cbParamUsed, pIniParams, pCopiedMatrices), stats(*pStats), start_clear_index(start_clear_index), start_clear_stats(*pStart_clear_stats), end_clear_stats(*pEnd_clear_stats), depth_info(*pDepth_info)//, depth_buffer_clears(*pDepth_buffer_clears)
{
}

HRESULT __stdcall HackerCommandListDepthStats::QueryInterface(REFIID riid, void** ppvObject)
{
	LogDebug("HackerCommandListDepthStats::QueryInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(riid).c_str());

	HRESULT hr = mOrigCommandList->QueryInterface(riid, ppvObject);
	if (FAILED(hr))
	{
		LogInfo("  failed result = %x for %p\n", hr, ppvObject);
		return hr;
	}

	// No need for further checks of null ppvObject, as it could not have successfully
	// called the original in that case.

	if (riid == __uuidof(ID3D11CommandList))
	{
		*ppvObject = this;
		LogDebug("  return HackerCommandListDepthStats(%s@%p) wrapper of %p\n", type_name(this), this, mOrigCommandList);
	}

	LogDebug("  returns result = %x for %p\n", hr, *ppvObject);
	return hr;
}

ULONG __stdcall HackerCommandListDepthStats::Release(void)
{
	ULONG ulRef = mOrigCommandList->Release();
	LogDebug("HackerCommandListDepthStats::Release counter=%d, this=%p\n", ulRef, this);

	if (ulRef <= 0)
	{
		if (!gLogDebug)
			LogInfo("HackerCommandListDepthStats::Release counter=%d, this=%p\n", ulRef, this);
		LogInfo("  deleting self\n");
		for (auto it : copiedMatrices)
			it.second->ReleaseGeo11();
		delete this;
		return 0L;
	}
	return ulRef;
}
