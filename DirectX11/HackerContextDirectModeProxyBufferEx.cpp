#include "HackerContextDirectModeProxyBufferEx.h"
#include "HackerContextDirectModeBufferEx.h"
#include "HackerBuffer.h"
HackerContextDirectModeProxyBufferEx::HackerContextDirectModeProxyBufferEx(ID3D11Device1* pDevice1, ID3D11DeviceContext1* pContext1, HackerContextDirectModeBufferEx* pHackerContext)
	: HackerContextDirectModeProxy(pDevice1, pContext1, pHackerContext)
	, mHackerContextDMEx(pHackerContext)
{
}
void HackerContextDirectModeProxyBufferEx::BeforeDrawBufferEx()
{
	if (mHackerContextDMEx->mStereoVBSlots.size() > 0 && mHackerContextDMEx->VBsEye != mHackerContextDMEx->draw_eye)
	{
		if (mHackerContextDMEx->draw_eye == Eye::Left)
			mOrigContext1->IASetVertexBuffers(0, D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT, mHackerContextDMEx->mLeftVBs.data(), mHackerContextDMEx->strides.data(), mHackerContextDMEx->offsets.data());
		else
			mOrigContext1->IASetVertexBuffers(0, D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT, mHackerContextDMEx->mRightVBs.data(), mHackerContextDMEx->strides.data(), mHackerContextDMEx->offsets.data());
		mHackerContextDMEx->VBsEye = mHackerContextDMEx->draw_eye;
	}
	if (mHackerContextDMEx->mIndexBuffer && mHackerContextDMEx->mIndexBuffer->getBuffer() && mHackerContextDMEx->mIndexBuffer->getBuffer()->mRightBuffer && mHackerContextDMEx->IBEye != mHackerContextDMEx->draw_eye)
	{
		if (mHackerContextDMEx->draw_eye == Eye::Left)
			mOrigContext1->IASetIndexBuffer(mHackerContextDMEx->mIndexBuffer->getBuffer()->mOrigBuffer, mHackerContextDMEx->mIndexBufferFormat, mHackerContextDMEx->mIndexBufferOffset);
		else
			mOrigContext1->IASetIndexBuffer(mHackerContextDMEx->mIndexBuffer->getBuffer()->mRightBuffer, mHackerContextDMEx->mIndexBufferFormat, mHackerContextDMEx->mIndexBufferOffset);

		mHackerContextDMEx->IBEye = mHackerContextDMEx->draw_eye;
	}
	if (mHackerContextDMEx->StereoSOsBound && mHackerContextDMEx->SOsEye != mHackerContextDMEx->draw_eye)
	{
		if (mHackerContextDMEx->draw_eye == Eye::Left)
			mOrigContext1->SOSetTargets(mHackerContextDMEx->mSetSOs.size(), mHackerContextDMEx->mLeftSOs.data(), mHackerContextDMEx->SOOffsets.data());
		else
			mOrigContext1->SOSetTargets(mHackerContextDMEx->mSetSOs.size(), mHackerContextDMEx->mRightSOs.data(), mHackerContextDMEx->SOOffsets.data());
		mHackerContextDMEx->SOsEye = mHackerContextDMEx->draw_eye;
	}
}

void HackerContextDirectModeProxyBufferEx::SwitchResourcesBufferEx()
{
	if (mHackerContextDMEx->mStereoVBSlots.size() > 0)
	{
		if (mHackerContextDMEx->draw_eye == Eye::Left)
			mOrigContext1->IASetVertexBuffers(0, D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT, mHackerContextDMEx->mLeftVBs.data(), mHackerContextDMEx->strides.data(), mHackerContextDMEx->offsets.data());
		else
			mOrigContext1->IASetVertexBuffers(0, D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT, mHackerContextDMEx->mRightVBs.data(), mHackerContextDMEx->strides.data(), mHackerContextDMEx->offsets.data());
		mHackerContextDMEx->VBsEye = mHackerContextDMEx->draw_eye;
	}

	if (mHackerContextDMEx->mIndexBuffer && mHackerContextDMEx->mIndexBuffer->getBuffer() && mHackerContextDMEx->mIndexBuffer->getBuffer()->mRightBuffer)
	{
		if (mHackerContextDMEx->draw_eye == Eye::Left)
			mOrigContext1->IASetIndexBuffer(mHackerContextDMEx->mIndexBuffer->getBuffer()->mOrigBuffer, mHackerContextDMEx->mIndexBufferFormat, mHackerContextDMEx->mIndexBufferOffset);
		else
			mOrigContext1->IASetIndexBuffer(mHackerContextDMEx->mIndexBuffer->getBuffer()->mRightBuffer, mHackerContextDMEx->mIndexBufferFormat, mHackerContextDMEx->mIndexBufferOffset);

		mHackerContextDMEx->IBEye = mHackerContextDMEx->draw_eye;
	}

	if (mHackerContextDMEx->StereoSOsBound)
	{
		if (mHackerContextDMEx->draw_eye == Eye::Left)
			mOrigContext1->SOSetTargets(mHackerContextDMEx->mSetSOs.size(), mHackerContextDMEx->mLeftSOs.data(), mHackerContextDMEx->SOOffsets.data());
		else
			mOrigContext1->SOSetTargets(mHackerContextDMEx->mSetSOs.size(), mHackerContextDMEx->mRightSOs.data(), mHackerContextDMEx->SOOffsets.data());
		mHackerContextDMEx->SOsEye = mHackerContextDMEx->draw_eye;
	}
}
void __stdcall HackerContextDirectModeProxyBufferEx::IASetVertexBuffers(UINT StartSlot, UINT NumBuffers, ID3D11Buffer* const* ppVertexBuffers, const UINT* pStrides, const UINT* pOffsets)
{
	if (G->gEnableStereoVertexBuffers < 1 || !ppVertexBuffers)
	{
		mOrigContext1->IASetVertexBuffers(StartSlot, NumBuffers, ppVertexBuffers, pStrides, pOffsets);
		return;
	}
	HackerResource* pHackerRes = nullptr;
	ID3D11Buffer* pOrigBuf = nullptr;
	HRESULT hr;
	for (UINT i = 0; i < NumBuffers; i++)
	{
		pOrigBuf = ppVertexBuffers[i];
		if (pStrides)
			mHackerContextDMEx->strides[StartSlot + i] = pStrides[i];
		if (pOffsets)
			mHackerContextDMEx->offsets[StartSlot + i] = pOffsets[i];
		if (pOrigBuf)
		{
			hr = pOrigBuf->QueryInterface(IID_HackerResource, (void**)&pHackerRes);
			if (!FAILED(hr) && pHackerRes) {
				pOrigBuf = pHackerRes->wrappedBuffer->mOrigBuffer;
				mHackerContextDMEx->mSetVBs[StartSlot + i] = pHackerRes->wrappedBuffer->getBuffer();
				mHackerContextDMEx->mLeftVBs[StartSlot + i] = pOrigBuf;
				LogDebug(" set hacker vertex buffer %p \n", pHackerRes->wrappedBuffer);
				if (pHackerRes->wrappedBuffer->mRightBuffer)
				{
					LogDebug(" is_stereo \n");
					mHackerContextDMEx->mRightVBs[StartSlot + i] = pHackerRes->wrappedBuffer->mRightBuffer;
					mHackerContextDMEx->mStereoVBSlots.emplace(StartSlot + i);
				}
				else
				{
					mHackerContextDMEx->mRightVBs[StartSlot + i] = pOrigBuf;
					mHackerContextDMEx->mStereoVBSlots.erase(StartSlot + i);
				}
			}
			else {
				mHackerContextDMEx->mSetVBs[StartSlot + i] = nullptr;
				mHackerContextDMEx->mLeftVBs[StartSlot + i] = pOrigBuf;
				mHackerContextDMEx->mRightVBs[StartSlot + i] = pOrigBuf;
				mHackerContextDMEx->mStereoVBSlots.erase(StartSlot + i);
			}
		}
		else
		{
			mHackerContextDMEx->mSetVBs[StartSlot + i] = nullptr;
			mHackerContextDMEx->mLeftVBs[StartSlot + i] = pOrigBuf;
			mHackerContextDMEx->mRightVBs[StartSlot + i] = pOrigBuf;
			mHackerContextDMEx->mStereoVBSlots.erase(StartSlot + i);
		}
	}
	mHackerContextDMEx->VBsEye = mHackerContextDMEx->draw_eye;
	if (mHackerContextDMEx->draw_eye == Eye::Left)
		mOrigContext1->IASetVertexBuffers(StartSlot, NumBuffers, mHackerContextDMEx->mLeftVBs.data() + StartSlot, pStrides, pOffsets);
	else
		mOrigContext1->IASetVertexBuffers(StartSlot, NumBuffers, mHackerContextDMEx->mRightVBs.data() + StartSlot, pStrides, pOffsets);
}
void __stdcall HackerContextDirectModeProxyBufferEx::IASetIndexBuffer(ID3D11Buffer* pIndexBuffer, DXGI_FORMAT Format, UINT Offset)
{
	if (G->gEnableStereoIndexBuffers < 1)
	{
		mOrigContext1->IASetIndexBuffer(pIndexBuffer, Format, Offset);
		return;
	}
	ID3D11Buffer* pOrigBuf = pIndexBuffer;
	HackerResource* pHackerRes = nullptr;
	mHackerContextDMEx->mIndexBuffer = nullptr;
	mHackerContextDMEx->mIndexBufferFormat = Format;
	mHackerContextDMEx->mIndexBufferOffset = Offset;
	HRESULT hr;
	if (pOrigBuf)
	{
		hr = pOrigBuf->QueryInterface(IID_HackerResource, (void**)&pHackerRes);
		if (!FAILED(hr) && pHackerRes)
		{
			mHackerContextDMEx->mIndexBuffer = pHackerRes->wrappedBuffer->getBuffer();
			if (pHackerRes->wrappedBuffer->mRightBuffer)
			{
				mHackerContextDMEx->IBEye = mHackerContextDMEx->draw_eye;
				if (mHackerContextDMEx->draw_eye == Eye::Left)
					pOrigBuf = pHackerRes->wrappedBuffer->mOrigBuffer;
				else
					pOrigBuf = pHackerRes->wrappedBuffer->mRightBuffer;
			}
			else
			{
				mHackerContextDMEx->IBEye = Eye::Left;
				pOrigBuf = pHackerRes->wrappedBuffer->mOrigBuffer;
			}
		}
	}
	mOrigContext1->IASetIndexBuffer(pOrigBuf, Format, Offset);
}
void __stdcall HackerContextDirectModeProxyBufferEx::DrawIndexed(UINT IndexCount, UINT StartIndexLocation, INT BaseVertexLocation)
{
	DrawContextDM c = DrawContextDM(DrawCall::DrawIndexed, 0, IndexCount, 0, BaseVertexLocation, StartIndexLocation, 0, NULL, 0, mHackerContext->draw_eye, nullptr);
	BeforeDraw(c);
	BeforeDrawBufferEx();

	mOrigContext1->DrawIndexed(IndexCount, StartIndexLocation, BaseVertexLocation);
	if (c.call_info_dm.duplicate)
	{
		SwitchResources(&c.call_info_dm);
		SwitchResourcesBufferEx();
		mOrigContext1->DrawIndexed(IndexCount, StartIndexLocation, BaseVertexLocation);
	}
}
void __stdcall HackerContextDirectModeProxyBufferEx::Draw(UINT VertexCount, UINT StartVertexLocation)
{
	DrawContextDM c = DrawContextDM(DrawCall::Draw, VertexCount, 0, 0, StartVertexLocation, 0, 0, NULL, 0, mHackerContext->draw_eye, nullptr);
	BeforeDraw(c);
	BeforeDrawBufferEx();

	mOrigContext1->Draw(VertexCount, StartVertexLocation);
	if (c.call_info_dm.duplicate)
	{
		SwitchResources(&c.call_info_dm);
		SwitchResourcesBufferEx();
		mOrigContext1->Draw(VertexCount, StartVertexLocation);
	}
}
void __stdcall HackerContextDirectModeProxyBufferEx::DrawIndexedInstanced(UINT IndexCountPerInstance, UINT InstanceCount, UINT StartIndexLocation, INT BaseVertexLocation, UINT StartInstanceLocation)
{
	DrawContextDM c = DrawContextDM(DrawCall::DrawIndexedInstanced, 0, IndexCountPerInstance, InstanceCount, BaseVertexLocation, StartIndexLocation, StartInstanceLocation, NULL, 0, mHackerContext->draw_eye, nullptr);
	BeforeDraw(c);
	BeforeDrawBufferEx();

	mOrigContext1->DrawIndexedInstanced(IndexCountPerInstance, InstanceCount, StartIndexLocation,
		BaseVertexLocation, StartInstanceLocation);
	if (c.call_info_dm.duplicate)
	{
		SwitchResources(&c.call_info_dm);
		SwitchResourcesBufferEx();
		mOrigContext1->DrawIndexedInstanced(IndexCountPerInstance, InstanceCount, StartIndexLocation,
			BaseVertexLocation, StartInstanceLocation);
	}
}
void __stdcall HackerContextDirectModeProxyBufferEx::DrawInstanced(UINT VertexCountPerInstance, UINT InstanceCount, UINT StartVertexLocation, UINT StartInstanceLocation)
{
	DrawContextDM c = DrawContextDM(DrawCall::DrawInstanced, VertexCountPerInstance, 0, InstanceCount, StartVertexLocation, 0, StartInstanceLocation, NULL, 0, mHackerContext->draw_eye, nullptr);
	BeforeDraw(c);
	BeforeDrawBufferEx();

	mOrigContext1->DrawInstanced(VertexCountPerInstance, InstanceCount, StartVertexLocation, StartInstanceLocation);
	if (c.call_info_dm.duplicate)
	{
		SwitchResources(&c.call_info_dm);
		SwitchResourcesBufferEx();
		mOrigContext1->DrawInstanced(VertexCountPerInstance, InstanceCount, StartVertexLocation, StartInstanceLocation);
	}
}
void __stdcall HackerContextDirectModeProxyBufferEx::SOSetTargets(UINT NumBuffers, ID3D11Buffer* const* ppSOTargets, const UINT* pOffsets)
{
	if (G->gEnableStereoSOBuffers < 1 || !ppSOTargets)
	{
		mOrigContext1->SOSetTargets(NumBuffers, ppSOTargets, pOffsets);
		return;
	}
	HackerResource* pHackerRes = nullptr;
	ID3D11Buffer* pOrigBuf = nullptr;
	HRESULT hr;
	mHackerContextDMEx->mSetSOs.resize(NumBuffers);
	mHackerContextDMEx->StereoSOsBound = false;
	for (UINT i = 0; i < NumBuffers; i++)
	{
		pOrigBuf = ppSOTargets[i];
		if (pOffsets)
			mHackerContextDMEx->SOOffsets[i] = pOffsets[i];
		if (pOrigBuf)
		{
			hr = pOrigBuf->QueryInterface(IID_HackerResource, (void**)&pHackerRes);
			if (!FAILED(hr) && pHackerRes) {
				pOrigBuf = pHackerRes->wrappedBuffer->mOrigBuffer;
				mHackerContextDMEx->mSetSOs[i] = pHackerRes->wrappedBuffer->getBuffer();
				mHackerContextDMEx->mLeftSOs[i] = pOrigBuf;
				LogDebug(" set hacker index buffer %p \n", pHackerRes->wrappedBuffer);
				if (pHackerRes->wrappedBuffer->mRightBuffer)
				{
					LogDebug(" is_stereo \n");
					mHackerContextDMEx->mRightSOs[i] = pHackerRes->wrappedBuffer->mRightBuffer;
					mHackerContextDMEx->StereoSOsBound = true;
				}
				else
					mHackerContextDMEx->mRightSOs[i] = pOrigBuf;
			}
			else {
				mHackerContextDMEx->mSetSOs[i] = nullptr;
				mHackerContextDMEx->mLeftSOs[i] = pOrigBuf;
				mHackerContextDMEx->mRightSOs[i] = pOrigBuf;
			}
		}
		else
		{
			mHackerContextDMEx->mSetSOs[i] = nullptr;
			mHackerContextDMEx->mLeftSOs[i] = pOrigBuf;
			mHackerContextDMEx->mRightSOs[i] = pOrigBuf;
		}
	}
	mHackerContextDMEx->SOsEye = mHackerContextDMEx->draw_eye;
	if (mHackerContextDMEx->draw_eye == Eye::Left)
		mOrigContext1->SOSetTargets(NumBuffers, mHackerContextDMEx->mLeftSOs.data(), pOffsets);
	else
		mOrigContext1->SOSetTargets(NumBuffers, mHackerContextDMEx->mRightSOs.data(), pOffsets);
}
void __stdcall HackerContextDirectModeProxyBufferEx::DrawAuto(void)
{
	DrawContextDM c = DrawContextDM(DrawCall::DrawAuto, 0, 0, 0, 0, 0, 0, NULL, 0, mHackerContext->draw_eye, nullptr);
	BeforeDraw(c);
	BeforeDrawBufferEx();

	mOrigContext1->DrawAuto();
	if (c.call_info_dm.duplicate)
	{
		SwitchResources(&c.call_info_dm);
		SwitchResourcesBufferEx();
		mOrigContext1->DrawAuto();
	}
}
void __stdcall HackerContextDirectModeProxyBufferEx::DrawIndexedInstancedIndirect(ID3D11Buffer* pBufferForArgs, UINT AlignedByteOffsetForArgs)
{
	ID3D11Buffer* pCurrentBuffer = pBufferForArgs;
	ID3D11Buffer* pOtherBuffer = pBufferForArgs;
	HackerResource* pHackerRes = nullptr;
	HackerBuffer* pHackerBuffer = nullptr;
	if (!FAILED(pBufferForArgs->QueryInterface(IID_HackerResource, (void**)&pHackerRes)))
		pHackerBuffer = pHackerRes->wrappedBuffer;
	DrawContextDM c = DrawContextDM(DrawCall::DrawIndexedInstancedIndirect, 0, 0, 0, 0, 0, 0, &pBufferForArgs, AlignedByteOffsetForArgs, mHackerContext->draw_eye, pHackerBuffer);
	BeforeDraw(c);
	BeforeDrawBufferEx();
	if (pHackerBuffer)
	{
		if (pHackerBuffer->mRightBuffer)
		{
			if (mHackerContext->draw_eye == Eye::Left)
			{
				pCurrentBuffer = pHackerBuffer->mOrigBuffer;
				pOtherBuffer = pHackerBuffer->mRightBuffer;
			}
			else {
				pCurrentBuffer = pHackerBuffer->mRightBuffer;
				pOtherBuffer = pHackerBuffer->mOrigBuffer;
			}
		}
		else {
			pCurrentBuffer = pHackerBuffer->mOrigBuffer;
			pOtherBuffer = pCurrentBuffer;
		}
	}
	mOrigContext1->DrawIndexedInstancedIndirect(pCurrentBuffer, AlignedByteOffsetForArgs);
	if (c.call_info_dm.duplicate)
	{
		SwitchResources(&c.call_info_dm);
		SwitchResourcesBufferEx();
		mOrigContext1->DrawIndexedInstancedIndirect(pOtherBuffer, AlignedByteOffsetForArgs);
	}
}
void __stdcall HackerContextDirectModeProxyBufferEx::DrawInstancedIndirect(ID3D11Buffer* pBufferForArgs, UINT AlignedByteOffsetForArgs)
{
	ID3D11Buffer* pCurrentBuffer = pBufferForArgs;
	ID3D11Buffer* pOtherBuffer = pBufferForArgs;
	HackerResource* pHackerRes = nullptr;
	HackerBuffer* pHackerBuffer = nullptr;
	if (!FAILED(pBufferForArgs->QueryInterface(IID_HackerResource, (void**)&pHackerRes)))
		pHackerBuffer = pHackerRes->wrappedBuffer;
	DrawContextDM c = DrawContextDM(DrawCall::DrawInstancedIndirect, 0, 0, 0, 0, 0, 0, &pBufferForArgs, AlignedByteOffsetForArgs, mHackerContext->draw_eye, pHackerBuffer);
	BeforeDraw(c);
	BeforeDrawBufferEx();
	if (pHackerBuffer)
	{
		if (pHackerBuffer->mRightBuffer)
		{
			if (mHackerContext->draw_eye == Eye::Left)
			{
				pCurrentBuffer = pHackerBuffer->mOrigBuffer;
				pOtherBuffer = pHackerBuffer->mRightBuffer;
			}
			else {
				pCurrentBuffer = pHackerBuffer->mRightBuffer;
				pOtherBuffer = pHackerBuffer->mOrigBuffer;
			}
		}
		else {
			pCurrentBuffer = pHackerBuffer->mOrigBuffer;
			pOtherBuffer = pCurrentBuffer;
		}
	}
	mOrigContext1->DrawInstancedIndirect(pCurrentBuffer, AlignedByteOffsetForArgs);
	if (c.call_info_dm.duplicate)
	{
		SwitchResources(&c.call_info_dm);
		SwitchResourcesBufferEx();
		mOrigContext1->DrawInstancedIndirect(pOtherBuffer, AlignedByteOffsetForArgs);
	}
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
	if (G->gEnableStereoVertexBuffers > 0 && ppVertexBuffers)
	{
		for (UINT i = 0; i < NumBuffers; i++)
		{
			if (mHackerContextDMEx->mSetVBs[StartSlot + i])
			{
				HackerBuffer* pHackerBuffer = mHackerContextDMEx->mSetVBs[StartSlot + i]->getBuffer();
				if (ppVertexBuffers[i] && pHackerBuffer && pHackerBuffer->mRightBuffer)
				{
					pHackerBuffer->mOrigBuffer->AddRef();
					ppVertexBuffers[i]->Release();
				}
				ppVertexBuffers[i] = pHackerBuffer;
			}
		}
	}
}

void __stdcall HackerContextDirectModeProxyBufferEx::IAGetIndexBuffer(ID3D11Buffer** pIndexBuffer, DXGI_FORMAT* Format, UINT* Offset)
{
	mOrigContext1->IAGetIndexBuffer(pIndexBuffer, Format, Offset);
	if (G->gEnableStereoIndexBuffers > 0 && pIndexBuffer)
	{
		if (mHackerContextDMEx->mIndexBuffer)
		{
			HackerBuffer* pHackerBuffer = mHackerContextDMEx->mIndexBuffer->getBuffer();
			if (*pIndexBuffer && pHackerBuffer && pHackerBuffer->mRightBuffer)
			{
				pHackerBuffer->mOrigBuffer->AddRef();
				(*pIndexBuffer)->Release();
			}
			*pIndexBuffer = pHackerBuffer;
		}
	}
}

void __stdcall HackerContextDirectModeProxyBufferEx::SOGetTargets(UINT NumBuffers, ID3D11Buffer** ppSOTargets)
{
	mOrigContext1->SOGetTargets(NumBuffers, ppSOTargets);
	if (G->gEnableStereoSOBuffers > 0 && ppSOTargets)
	{
		for (UINT i = 0; i < mHackerContextDMEx->mSetSOs.size(); i++)
		{
			if (mHackerContextDMEx->mSetSOs[i])
			{
				HackerBuffer* pHackerBuffer = mHackerContextDMEx->mSetSOs[i]->getBuffer();
				if (ppSOTargets[i] && pHackerBuffer && pHackerBuffer->mRightBuffer)
				{
					pHackerBuffer->mOrigBuffer->AddRef();
					ppSOTargets[i]->Release();
				}
				ppSOTargets[i] = pHackerBuffer;
			}
		}
	}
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
