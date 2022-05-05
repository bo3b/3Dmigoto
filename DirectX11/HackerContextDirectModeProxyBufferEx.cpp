#include "HackerContextDirectModeProxyBufferEx.h"
#include "HackerBuffer.h"
HackerContextDirectModeProxyBufferEx::HackerContextDirectModeProxyBufferEx(ID3D11Device1* pDevice1, ID3D11DeviceContext1* pContext1, HackerContextDirectModeBufferEx* pHackerContext)
	: HackerContextDirectModeProxy(pDevice1, pContext1, pHackerContext)
	, mHackerContextDMEx(pHackerContext)
{
}

void __stdcall HackerContextDirectModeProxyBufferEx::IASetVertexBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer* const* ppVertexBuffers, const UINT* pStrides, const UINT* pOffsets)
{
	HackerResource* pHackerRes = nullptr;
	HackerBuffer *pHackerBuf =  nullptr;
	ID3D11Buffer* pOrigBuf = nullptr;
	HRESULT hr;
	for (UINT i = 0; i < NumBuffers; i++)
	{
		pOrigBuf = ppVertexBuffers[i];
		if (pOrigBuf)
		{
			hr = pOrigBuf->QueryInterface(IID_HackerResource, (void**)&pHackerRes);
			if (!FAILED(hr) && pHackerRes) {
				pHackerBuf = reinterpret_cast<HackerBuffer*>(pHackerRes->wrappedRealResource);
				pOrigBuf = pHackerBuf->mOrigBuffer;
				mHackerContextDMEx->mSetVBs[StartSlot + i] = pHackerBuf;
				LogDebug(" set hacker vertex buffer %p \n", pHackerBuf);
				if (pHackerBuf->is_stereo())
					LogDebug(" is_stereo \n");
				//mHackerContextDMEx->mLeftVBs[i] = pOrigBuf;
				//if (pHackerBuf->mRightBuffer)
				//	mHackerContextDMEx->mRightVBs[i] = pHackerBuf->mRightBuffer;
				//else
					//mHackerContextDMEx->mRightVBs[i] = pOrigBuf;
			}
			else //{
				mHackerContextDMEx->mSetVBs[StartSlot + i] = pOrigBuf;
				//mHackerContextDMEx->mLeftVBs[i] = pOrigBuf;
				//mHackerContextDMEx->mRightVBs[i] = pOrigBuf;
			//}
		}
		else //{
			mHackerContextDMEx->mSetVBs[StartSlot + i] = pOrigBuf;
			//mHackerContextDMEx->mLeftVBs[i] = pOrigBuf;
		///	mHackerContextDMEx->mRightVBs[i] = pOrigBuf;
	//	}
		mHackerContextDMEx->mLeftVBs[i] = pOrigBuf;
	}
	//if (mHackerContextDMEx->draw_eye == Eye::Left)
		mOrigContext1->IASetVertexBuffers(StartSlot, NumBuffers, mHackerContextDMEx->mLeftVBs.data(), pStrides, pOffsets);
	//else
		//mOrigContext1->IASetVertexBuffers(StartSlot, NumBuffers, mHackerContextDMEx->mRightVBs.data(), pStrides, pOffsets);
}

void __stdcall HackerContextDirectModeProxyBufferEx::ExecuteCommandList(ID3D11CommandList* pCommandList, BOOL RestoreContextState)
{
	mOrigContext1->ExecuteCommandList(pCommandList, RestoreContextState);
	if (!RestoreContextState) {
		// This is equivalent to calling ClearState() afterwards, so we
		// need to rebind the 3DMigoto resources now. See also
		// FinishCommandList's RestoreDeferredContextState:
		mHackerContextDMEx->StateCleared();
	}
}

void __stdcall HackerContextDirectModeProxyBufferEx::IAGetVertexBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer** ppVertexBuffers, UINT* pStrides, UINT* pOffsets)
{
	mOrigContext1->IAGetVertexBuffers(StartSlot, NumBuffers, ppVertexBuffers, pStrides, pOffsets);
	for (UINT i = 0; i < NumBuffers; i++)
		ppVertexBuffers[i] = mHackerContextDMEx->mSetVBs[StartSlot + i];
}

void __stdcall HackerContextDirectModeProxyBufferEx::ClearState(void)
{
	mOrigContext1->ClearState();
	mHackerContextDMEx->StateCleared();
}

HRESULT __stdcall HackerContextDirectModeProxyBufferEx::FinishCommandList(BOOL RestoreDeferredContextState, ID3D11CommandList** ppCommandList)
{
	HRESULT ret = mOrigContext1->FinishCommandList(RestoreDeferredContextState, ppCommandList);
	if (!RestoreDeferredContextState) {
		// This is equivalent to calling ClearState() afterwards, so we
		// need to rebind the 3DMigoto resources now. See also
		// ExecuteCommandList's RestoreContextState:
		mHackerContextDMEx->StateCleared();
	}
	return ret;
}
