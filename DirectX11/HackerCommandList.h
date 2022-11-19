#pragma once
#include <d3d11.h>
#include "HackerContextDirectMode.h"
class HackerCommandList : public ID3D11CommandList
{
public:
	HackerDeviceDirectMode* mHackerDevice;
	ID3D11CommandList* mOrigCommandList;
	float setSep;
	float setConv;
	bool cbParamUsed;
	std::unordered_map<iniParam, float> iniParams;
	std::unordered_map<CopiedMatrix*, HackerVertexShader*> copiedMatrices;
	HackerCommandList(HackerDeviceDirectMode* pHackerDevice, ID3D11CommandList* pCommandList, float setSep, float setConv, bool cbParamUsed, std::unordered_map<iniParam, float>*pIniParams, std::unordered_map<CopiedMatrix*, HackerVertexShader*> *pCopiedMatrices);

	HRESULT STDMETHODCALLTYPE QueryInterface(
		/* [in] */ REFIID riid,
		/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR* __RPC_FAR* ppvObject);

	ULONG STDMETHODCALLTYPE AddRef(void);

	ULONG STDMETHODCALLTYPE Release(void);

	void STDMETHODCALLTYPE GetDevice(
		/* [annotation] */
		_Outptr_  ID3D11Device** ppDevice);

	HRESULT STDMETHODCALLTYPE GetPrivateData(
		/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_Inout_  UINT* pDataSize,
		/* [annotation] */
		_Out_writes_bytes_opt_(*pDataSize)  void* pData);

	HRESULT STDMETHODCALLTYPE SetPrivateData(
		/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_In_  UINT DataSize,
		/* [annotation] */
		_In_reads_bytes_opt_(DataSize)  const void* pData);

	HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(
		/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_In_opt_  const IUnknown* pData);

	UINT STDMETHODCALLTYPE GetContextFlags(void);
};
class HackerCommandListDepthStats : public HackerCommandList
{
public:
	
	HackerCommandListDepthStats(HackerDeviceDirectMode* pHackerDevice, ID3D11CommandList* pCommandList, float setSep, float setConv, bool cbParamUpdate, std::unordered_map<iniParam, float>* pIniParams, draw_stats* pStats, int start_clear_index, draw_stats* pStart_clear_stats, draw_stats* pEnd_clear_stats, std::unordered_map<HackerTexture2D*, depth_source_info>* pDepth_info, std::unordered_map<CopiedMatrix*, HackerVertexShader*>* pCopiedMatrices);
	draw_stats stats;
	int start_clear_index;
	draw_stats start_clear_stats;
	draw_stats end_clear_stats;
	std::unordered_map<HackerTexture2D*, depth_source_info> depth_info;

	HRESULT STDMETHODCALLTYPE QueryInterface(
		/* [in] */ REFIID riid,
		/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR* __RPC_FAR* ppvObject) override;

	ULONG STDMETHODCALLTYPE Release(void) override;

};