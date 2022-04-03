#pragma once
#include "HackerContextDirectModeProxy.h"
#include "HackerContextDirectModeBufferEx.h"
class HackerContextDirectModeProxyBufferEx : public HackerContextDirectModeProxy
{
public:
	HackerContextDirectModeProxyBufferEx(ID3D11Device1* pDevice1, ID3D11DeviceContext1* pContext1, HackerContextDirectModeBufferEx* pHackerContext);
	HackerContextDirectModeBufferEx* mHackerContextDMEx;
	void STDMETHODCALLTYPE IASetVertexBuffers(
		/* [annotation] */
		_In_range_(0, D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
		/* [annotation] */
		_In_range_(0, D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumBuffers,
		/* [annotation] */
		_In_reads_opt_(NumBuffers)  ID3D11Buffer* const* ppVertexBuffers,
		/* [annotation] */
		_In_reads_opt_(NumBuffers)  const UINT* pStrides,
		/* [annotation] */
		_In_reads_opt_(NumBuffers)  const UINT* pOffsets);

	void STDMETHODCALLTYPE ExecuteCommandList(
		/* [annotation] */
		_In_  ID3D11CommandList* pCommandList,
		BOOL RestoreContextState);

	void STDMETHODCALLTYPE IAGetVertexBuffers(
		/* [annotation] */
		_In_range_(0, D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
		/* [annotation] */
		_In_range_(0, D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumBuffers,
		/* [annotation] */
		_Out_writes_opt_(NumBuffers)  ID3D11Buffer** ppVertexBuffers,
		/* [annotation] */
		_Out_writes_opt_(NumBuffers)  UINT* pStrides,
		/* [annotation] */
		_Out_writes_opt_(NumBuffers)  UINT* pOffsets);

	void STDMETHODCALLTYPE ClearState(void);

	HRESULT STDMETHODCALLTYPE FinishCommandList(
		BOOL RestoreDeferredContextState,
		/* [annotation] */
		_Out_opt_  ID3D11CommandList** ppCommandList);
};