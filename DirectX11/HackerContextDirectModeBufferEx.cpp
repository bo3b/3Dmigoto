#include "HackerContextDirectModeBufferEx.h"
#include "HackerBuffer.h"
#include "HackerContextDirectModeProxyBufferEx.h"
#include "HackerRenderTargetView.h"
HackerContextDirectModeBufferEx::HackerContextDirectModeBufferEx(ID3D11Device1* pDevice1, ID3D11DeviceContext1* pContext1, UINT UAVSlotCount)
	: HackerContextDirectMode(pDevice1, pContext1, UAVSlotCount)
	, mLeftVBs(std::vector<ID3D11Buffer*>(D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT, nullptr))
	, mRightVBs(std::vector<ID3D11Buffer*>(D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT, nullptr))
	, mSetVBs(std::vector<CComPtr<BoundHackerBuffer>>(D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT, nullptr))
	, VBsEye(Eye::Left)
	, strides(std::vector<UINT>(D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT, 0))
	, offsets(std::vector<UINT>(D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT, 0))
	, mLeftSOs(std::vector<ID3D11Buffer*>(D3D11_SO_BUFFER_SLOT_COUNT, nullptr))
	, mRightSOs(std::vector<ID3D11Buffer*>(D3D11_SO_BUFFER_SLOT_COUNT, nullptr))
	, SOsEye(Eye::Left)
	, StereoSOsBound(false)
	, SOOffsets(std::vector<UINT>(D3D11_SO_BUFFER_SLOT_COUNT, 0))
	, mIndexBuffer(nullptr)
	, mIndexBufferFormat(DXGI_FORMAT_UNKNOWN)
	, mIndexBufferOffset(0)
	, IBEye(Eye::Left)
{
	mContextProxyBufferEx = new HackerContextDirectModeProxyBufferEx(pDevice1, pContext1, this);
	mContextProxy = mContextProxyBufferEx;
	mOrigContext1 = mContextProxy;

	mSetSOs.reserve(D3D11_SO_BUFFER_SLOT_COUNT);
}

void HackerContextDirectModeBufferEx::BeforeDrawBufferEx(DrawContextDM& data)
{
	//defer stereoize?
	if (mStereoVBSlots.size() > 0)
		data.call_info_dm.stereo_inputs = true;
	if (StereoSOsBound)
		data.call_info_dm.stereo_inputs = true;
	if (mIndexBuffer && mIndexBuffer->getBuffer() && mIndexBuffer->getBuffer()->mRightBuffer)
		data.call_info_dm.stereo_inputs = true;
}

void HackerContextDirectModeBufferEx::SwitchResourcesBufferEx()
{
	mContextProxyBufferEx->SwitchResourcesBufferEx();
}

void HackerContextDirectModeBufferEx::StateCleared()
{
	HackerContextDirectMode::StateCleared();
	VBsEye = Eye::Left;
	mStereoVBSlots.clear();
	for (int i = 0; i < D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT; i++)
	{
		mLeftVBs[i] = nullptr;
		mRightVBs[i] = nullptr;
		mSetVBs[i] = nullptr;
	}
	
	SOsEye = Eye::Left;
	StereoSOsBound = false;
	mSetSOs.resize(0);

	mIndexBuffer = nullptr;
	mIndexBufferFormat = DXGI_FORMAT_UNKNOWN;
	mIndexBufferOffset = 0;
	IBEye = Eye::Left;
}
void __stdcall HackerContextDirectModeBufferEx::DrawIndexed(UINT IndexCount, UINT StartIndexLocation, INT BaseVertexLocation)
{
	DrawContextDM c = DrawContextDM(DrawCall::DrawIndexed, 0, IndexCount, 0, BaseVertexLocation, StartIndexLocation, 0, NULL, 0, nullptr);
	BeforeDrawBufferEx(c);
	BeforeDraw(c);
	mContextProxyBufferEx->BeforeDrawBufferEx();

	if (!c.call_info.skip)
	{
		mActualOrigContext1->DrawIndexed(IndexCount, StartIndexLocation, BaseVertexLocation);
		if (c.call_info_dm.duplicate)
		{
			if (c.call_info_dm.hud_duplicate)
			{
				mActualOrigContext1->OMSetRenderTargets(1, &mHackerDeviceDM->mHudRTV, nullptr);
				mActualOrigContext1->OMSetBlendState(mHackerDeviceDM->mHudBS, nullptr, 0xffffffff);
				mActualOrigContext1->DrawIndexed(IndexCount, StartIndexLocation, BaseVertexLocation);
			}
			mContextProxy->SwitchResources(&c.call_info_dm);
			SwitchResourcesBufferEx();
			if (c.call_info_dm.hud_duplicate)
			{
				mActualOrigContext1->DrawIndexed(IndexCount, StartIndexLocation, BaseVertexLocation);
				mActualOrigContext1->OMSetRenderTargets(1, &render_targets[0]->mOrigRenderTargetView, c.call_info_dm.hud_orig_dsv);
				mActualOrigContext1->OMSetBlendState(c.call_info_dm.hud_orig_bs, c.call_info_dm.hud_orig_bf, c.call_info_dm.hud_orig_sm);
				if (c.call_info_dm.hud_orig_bs)
					c.call_info_dm.hud_orig_bs->Release();
			}
			mActualOrigContext1->DrawIndexed(IndexCount, StartIndexLocation, BaseVertexLocation);
		}
	}
	AfterDraw(c);
}
void __stdcall HackerContextDirectModeBufferEx::Draw(UINT VertexCount, UINT StartVertexLocation)
{
	DrawContextDM c = DrawContextDM(DrawCall::Draw, VertexCount, 0, 0, StartVertexLocation, 0, 0, NULL, 0, nullptr);
	BeforeDrawBufferEx(c);
	BeforeDraw(c);
	mContextProxyBufferEx->BeforeDrawBufferEx();

	if (!c.call_info.skip)
	{
		mActualOrigContext1->Draw(VertexCount, StartVertexLocation);
		if (c.call_info_dm.duplicate)
		{
			if (c.call_info_dm.hud_duplicate)
			{
				mActualOrigContext1->OMSetRenderTargets(1, &mHackerDeviceDM->mHudRTV, nullptr);
				mActualOrigContext1->OMSetBlendState(mHackerDeviceDM->mHudBS, nullptr, 0xffffffff);
				mActualOrigContext1->Draw(VertexCount, StartVertexLocation);
			}
			mContextProxy->SwitchResources(&c.call_info_dm);
			SwitchResourcesBufferEx();
			if (c.call_info_dm.hud_duplicate)
			{
				mActualOrigContext1->Draw(VertexCount, StartVertexLocation);
				mActualOrigContext1->OMSetRenderTargets(1, &render_targets[0]->mOrigRenderTargetView, c.call_info_dm.hud_orig_dsv);
				mActualOrigContext1->OMSetBlendState(c.call_info_dm.hud_orig_bs, c.call_info_dm.hud_orig_bf, c.call_info_dm.hud_orig_sm);
				if (c.call_info_dm.hud_orig_bs)
					c.call_info_dm.hud_orig_bs->Release();
			}
			mActualOrigContext1->Draw(VertexCount, StartVertexLocation);
		}
	}
	AfterDraw(c);
}
void __stdcall HackerContextDirectModeBufferEx::DrawIndexedInstanced(UINT IndexCountPerInstance, UINT InstanceCount, UINT StartIndexLocation, INT BaseVertexLocation, UINT StartInstanceLocation)
{
	DrawContextDM c = DrawContextDM(DrawCall::DrawIndexedInstanced, 0, IndexCountPerInstance, InstanceCount, BaseVertexLocation, StartIndexLocation, StartInstanceLocation, NULL, 0, nullptr);
	BeforeDrawBufferEx(c);
	BeforeDraw(c);
	mContextProxyBufferEx->BeforeDrawBufferEx();

	if (!c.call_info.skip) {
		mActualOrigContext1->DrawIndexedInstanced(IndexCountPerInstance, InstanceCount, StartIndexLocation,
			BaseVertexLocation, StartInstanceLocation);
		if (c.call_info_dm.duplicate)
		{
			if (c.call_info_dm.hud_duplicate)
			{
				mActualOrigContext1->OMSetRenderTargets(1, &mHackerDeviceDM->mHudRTV, nullptr);
				mActualOrigContext1->OMSetBlendState(mHackerDeviceDM->mHudBS, nullptr, 0xffffffff);
				mActualOrigContext1->DrawIndexedInstanced(IndexCountPerInstance, InstanceCount, StartIndexLocation,
					BaseVertexLocation, StartInstanceLocation);
			}
			mContextProxy->SwitchResources(&c.call_info_dm);
			SwitchResourcesBufferEx();
			if (c.call_info_dm.hud_duplicate)
			{
				mActualOrigContext1->DrawIndexedInstanced(IndexCountPerInstance, InstanceCount, StartIndexLocation,
					BaseVertexLocation, StartInstanceLocation);
				mActualOrigContext1->OMSetRenderTargets(1, &render_targets[0]->mOrigRenderTargetView, c.call_info_dm.hud_orig_dsv);
				mActualOrigContext1->OMSetBlendState(c.call_info_dm.hud_orig_bs, c.call_info_dm.hud_orig_bf, c.call_info_dm.hud_orig_sm);
				if (c.call_info_dm.hud_orig_bs)
					c.call_info_dm.hud_orig_bs->Release();
			}
			mActualOrigContext1->DrawIndexedInstanced(IndexCountPerInstance, InstanceCount, StartIndexLocation,
				BaseVertexLocation, StartInstanceLocation);
		}
	}
	AfterDraw(c);
}
void __stdcall HackerContextDirectModeBufferEx::DrawInstanced(UINT VertexCountPerInstance, UINT InstanceCount, UINT StartVertexLocation, UINT StartInstanceLocation)
{
	DrawContextDM c = DrawContextDM(DrawCall::DrawInstanced, VertexCountPerInstance, 0, InstanceCount, StartVertexLocation, 0, StartInstanceLocation, NULL, 0, nullptr);
	BeforeDrawBufferEx(c);
	BeforeDraw(c);
	mContextProxyBufferEx->BeforeDrawBufferEx();

	if (!c.call_info.skip) {
		mActualOrigContext1->DrawInstanced(VertexCountPerInstance, InstanceCount, StartVertexLocation, StartInstanceLocation);
		if (c.call_info_dm.duplicate)
		{
			if (c.call_info_dm.hud_duplicate)
			{
				mActualOrigContext1->OMSetRenderTargets(1, &mHackerDeviceDM->mHudRTV, nullptr);
				mActualOrigContext1->OMSetBlendState(mHackerDeviceDM->mHudBS, nullptr, 0xffffffff);
				mActualOrigContext1->DrawInstanced(VertexCountPerInstance, InstanceCount, StartVertexLocation, StartInstanceLocation);
			}
			mContextProxy->SwitchResources(&c.call_info_dm);
			SwitchResourcesBufferEx();
			if (c.call_info_dm.hud_duplicate)
			{
				mActualOrigContext1->DrawInstanced(VertexCountPerInstance, InstanceCount, StartVertexLocation, StartInstanceLocation);
				mActualOrigContext1->OMSetRenderTargets(1, &render_targets[0]->mOrigRenderTargetView, c.call_info_dm.hud_orig_dsv);
				mActualOrigContext1->OMSetBlendState(c.call_info_dm.hud_orig_bs, c.call_info_dm.hud_orig_bf, c.call_info_dm.hud_orig_sm);
				if (c.call_info_dm.hud_orig_bs)
					c.call_info_dm.hud_orig_bs->Release();
			}
			mActualOrigContext1->DrawInstanced(VertexCountPerInstance, InstanceCount, StartVertexLocation, StartInstanceLocation);
		}
	}
	AfterDraw(c);
}
void __stdcall HackerContextDirectModeBufferEx::DrawAuto(void)
{
	DrawContextDM c = DrawContextDM(DrawCall::DrawAuto, 0, 0, 0, 0, 0, 0, NULL, 0, nullptr);
	BeforeDrawBufferEx(c);
	BeforeDraw(c);
	mContextProxyBufferEx->BeforeDrawBufferEx();

	if (!c.call_info.skip) {
		mActualOrigContext1->DrawAuto();
		if (c.call_info_dm.duplicate)
		{
			mContextProxy->SwitchResources(&c.call_info_dm);
			SwitchResourcesBufferEx();
			mActualOrigContext1->DrawAuto();
		}
	}
	AfterDraw(c);
}
void __stdcall HackerContextDirectModeBufferEx::DrawIndexedInstancedIndirect(ID3D11Buffer* pBufferForArgs, UINT AlignedByteOffsetForArgs)
{
	ID3D11Buffer* pCurrentBuffer = pBufferForArgs;
	ID3D11Buffer* pOtherBuffer = pBufferForArgs;
	HackerResource* pHackerRes = nullptr;
	HackerBuffer* pHackerBuffer = nullptr;
	if (!FAILED(pBufferForArgs->QueryInterface(IID_HackerResource, (void**)&pHackerRes)))
		pHackerBuffer = pHackerRes->wrappedBuffer;
	DrawContextDM c = DrawContextDM(DrawCall::DrawIndexedInstancedIndirect, 0, 0, 0, 0, 0, 0, &pBufferForArgs, AlignedByteOffsetForArgs, pHackerBuffer);
	BeforeDrawBufferEx(c);
	BeforeDraw(c);
	mContextProxyBufferEx->BeforeDrawBufferEx();

	if (!c.call_info.skip) {
		if (pHackerBuffer)
		{
			if (pHackerBuffer->mRightBuffer)
			{
				if (draw_eye == Eye::Left)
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
		mActualOrigContext1->DrawIndexedInstancedIndirect(pCurrentBuffer, AlignedByteOffsetForArgs);
		if (c.call_info_dm.duplicate)
		{
			mContextProxy->SwitchResources(&c.call_info_dm);
			SwitchResourcesBufferEx();
			mActualOrigContext1->DrawIndexedInstancedIndirect(pOtherBuffer, AlignedByteOffsetForArgs);
		}
	}
	AfterDraw(c);
}
void __stdcall HackerContextDirectModeBufferEx::DrawInstancedIndirect(ID3D11Buffer* pBufferForArgs, UINT AlignedByteOffsetForArgs)
{
	ID3D11Buffer* pCurrentBuffer = pBufferForArgs;
	ID3D11Buffer* pOtherBuffer = pBufferForArgs;
	HackerResource* pHackerRes = nullptr;
	HackerBuffer* pHackerBuffer = nullptr;
	if (!FAILED(pBufferForArgs->QueryInterface(IID_HackerResource, (void**)&pHackerRes)))
		pHackerBuffer = pHackerRes->wrappedBuffer;
	DrawContextDM c = DrawContextDM(DrawCall::DrawInstancedIndirect, 0, 0, 0, 0, 0, 0, &pBufferForArgs, AlignedByteOffsetForArgs, pHackerBuffer);
	BeforeDrawBufferEx(c);
	BeforeDraw(c);
	mContextProxyBufferEx->BeforeDrawBufferEx();

	if (!c.call_info.skip) {
		if (pHackerBuffer)
		{
			if (pHackerBuffer->mRightBuffer)
			{
				if (draw_eye == Eye::Left)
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
		mActualOrigContext1->DrawInstancedIndirect(pCurrentBuffer, AlignedByteOffsetForArgs);
		if (c.call_info_dm.duplicate)
		{
			mContextProxy->SwitchResources(&c.call_info_dm);
			SwitchResourcesBufferEx();
			mActualOrigContext1->DrawInstancedIndirect(pOtherBuffer, AlignedByteOffsetForArgs);
		}
	}
	AfterDraw(c);
}
void __stdcall HackerContextDirectModeBufferEx::ExecuteCommandList(ID3D11CommandList* pCommandList, BOOL RestoreContextState)
{
	if (G->deferred_contexts_enabled) {
		
		_ExecuteCommandList(pCommandList, RestoreContextState);
		if (!RestoreContextState) {
			// This is equivalent to calling ClearState() afterwards, so we
			// need to rebind the 3DMigoto resources now. See also
			// FinishCommandList's RestoreDeferredContextState:
			StateCleared();
		}
	}
}
HRESULT __stdcall HackerContextDirectModeBufferEx::FinishCommandList(BOOL RestoreDeferredContextState, ID3D11CommandList** ppCommandList)
{
	HRESULT ret = _FinishCommandList(RestoreDeferredContextState, ppCommandList);
	if (!RestoreDeferredContextState) {
		// This is equivalent to calling ClearState() afterwards, so we
		// need to rebind the 3DMigoto resources now. See also
		// ExecuteCommandList's RestoreContextState:
		StateCleared();
	}
	return ret;
}
