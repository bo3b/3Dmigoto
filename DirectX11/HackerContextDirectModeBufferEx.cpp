#include "HackerContextDirectModeBufferEx.h"
#include "HackerBuffer.h"
#include "HackerContextDirectModeProxyBufferEx.h"
HackerContextDirectModeBufferEx::HackerContextDirectModeBufferEx(ID3D11Device1* pDevice1, ID3D11DeviceContext1* pContext1, UINT UAVSlotCount)
	: HackerContextDirectMode(pDevice1, pContext1, UAVSlotCount)
	, mLeftVBs(std::vector<ID3D11Buffer*>(D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT, nullptr))
//	, mRightVBs(std::vector<ID3D11Buffer*>(D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT, nullptr))
	, mSetVBs(std::vector<ID3D11Buffer*>(D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT, nullptr))
//	, VBsEye(Eye::Left)
//	, StereoVBsBound(false)
//	, strides(std::vector<UINT>(D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT, 0))
//	, offsets(std::vector<UINT>(D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT, 0))
{
	mContextProxy = new HackerContextDirectModeProxyBufferEx(pDevice1, pContext1, this);
	mOrigContext1 = mContextProxy;
}

//void HackerContextDirectModeBufferEx::BeforeDrawBufferEx()
//{
//	if (StereoVBsBound)
//	{
//		mActualOrigContext1->IAGetVertexBuffers(0, D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT, nullptr, strides.data(), offsets.data());
//		if (VBsEye != draw_eye)
//		{
//			if (draw_eye == Eye::Left)
//				mActualOrigContext1->IASetVertexBuffers(0, D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT, mLeftVBs.data(), strides.data(), offsets.data());
//			else
//				mActualOrigContext1->IASetVertexBuffers(0, D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT, mRightVBs.data(), strides.data(), offsets.data());
//		}
//	}
//}
//
//void HackerContextDirectModeBufferEx::SwitchResourcesBufferEx()
//{
//	if (StereoVBsBound)
//	{
//		if (draw_eye == Eye::Left)
//			mActualOrigContext1->IASetVertexBuffers(0, D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT, mLeftVBs.data(), strides.data(), offsets.data());
//		else
//			mActualOrigContext1->IASetVertexBuffers(0, D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT, mRightVBs.data(), strides.data(), offsets.data());
//	}
//}

void HackerContextDirectModeBufferEx::StateCleared()
{
	HackerContextDirectMode::StateCleared();
	for (UINT i = 0; i < D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT; i++) 
	{
		mSetVBs[i] = nullptr;
		//mLeftVBs[i] = nullptr;
		//mRightVBs[i] = nullptr;
	}
}
//void __stdcall HackerContextDirectModeBufferEx::DrawIndexed(UINT IndexCount, UINT StartIndexLocation, INT BaseVertexLocation)
//{
//	DrawContextDM c = DrawContextDM(DrawCall::DrawIndexed, 0, IndexCount, 0, BaseVertexLocation, StartIndexLocation, 0, NULL, 0, draw_eye);
//	BeforeDraw(c);
//	BeforeDrawBufferEx();
//
//	if (!c.call_info.skip)
//	{
//		mActualOrigContext1->DrawIndexed(IndexCount, StartIndexLocation, BaseVertexLocation);
//		if (c.call_info_dm.duplicate)
//		{
//			mContextProxy->SwitchResources(&c.call_info_dm);
//			SwitchResourcesBufferEx();
//			mActualOrigContext1->DrawIndexed(IndexCount, StartIndexLocation, BaseVertexLocation);
//		}
//	}
//	AfterDrawDM(c);
//}
//void __stdcall HackerContextDirectModeBufferEx::Draw(UINT VertexCount, UINT StartVertexLocation)
//{
//	DrawContextDM c = DrawContextDM(DrawCall::Draw, VertexCount, 0, 0, StartVertexLocation, 0, 0, NULL, 0, draw_eye);
//	BeforeDraw(c);
//	BeforeDrawBufferEx();
//
//	if (!c.call_info.skip)
//	{
//		mActualOrigContext1->Draw(VertexCount, StartVertexLocation);
//		if (c.call_info_dm.duplicate)
//		{
//			mContextProxy->SwitchResources(&c.call_info_dm);
//			SwitchResourcesBufferEx();
//			mActualOrigContext1->Draw(VertexCount, StartVertexLocation);
//		}
//	}
//	AfterDrawDM(c);
//}
//void __stdcall HackerContextDirectModeBufferEx::DrawIndexedInstanced(UINT IndexCountPerInstance, UINT InstanceCount, UINT StartIndexLocation, INT BaseVertexLocation, UINT StartInstanceLocation)
//{
//	DrawContextDM c = DrawContextDM(DrawCall::DrawIndexedInstanced, 0, IndexCountPerInstance, InstanceCount, BaseVertexLocation, StartIndexLocation, StartInstanceLocation, NULL, 0, draw_eye);
//	BeforeDraw(c);
//	BeforeDrawBufferEx();
//
//	if (!c.call_info.skip) {
//		mActualOrigContext1->DrawIndexedInstanced(IndexCountPerInstance, InstanceCount, StartIndexLocation,
//			BaseVertexLocation, StartInstanceLocation);
//		if (c.call_info_dm.duplicate)
//		{
//			mContextProxy->SwitchResources(&c.call_info_dm);
//			SwitchResourcesBufferEx();
//			mActualOrigContext1->DrawIndexedInstanced(IndexCountPerInstance, InstanceCount, StartIndexLocation,
//				BaseVertexLocation, StartInstanceLocation);
//		}
//	}
//	AfterDrawDM(c);
//}
//void __stdcall HackerContextDirectModeBufferEx::DrawInstanced(UINT VertexCountPerInstance, UINT InstanceCount, UINT StartVertexLocation, UINT StartInstanceLocation)
//{
//	DrawContextDM c = DrawContextDM(DrawCall::DrawInstanced, VertexCountPerInstance, 0, InstanceCount, StartVertexLocation, 0, StartInstanceLocation, NULL, 0, draw_eye);
//	BeforeDraw(c);
//	BeforeDrawBufferEx();
//
//	if (!c.call_info.skip) {
//		mActualOrigContext1->DrawInstanced(VertexCountPerInstance, InstanceCount, StartVertexLocation, StartInstanceLocation);
//		if (c.call_info_dm.duplicate)
//		{
//			mContextProxy->SwitchResources(&c.call_info_dm);
//			SwitchResourcesBufferEx();
//			mActualOrigContext1->DrawInstanced(VertexCountPerInstance, InstanceCount, StartVertexLocation, StartInstanceLocation);
//		}
//	}
//	AfterDrawDM(c);
//}
//void __stdcall HackerContextDirectModeBufferEx::DrawAuto(void)
//{
//	DrawContextDM c = DrawContextDM(DrawCall::DrawAuto, 0, 0, 0, 0, 0, 0, NULL, 0, draw_eye);
//	BeforeDraw(c);
//	BeforeDrawBufferEx();
//
//	if (!c.call_info.skip) {
//		mActualOrigContext1->DrawAuto();
//		if (c.call_info_dm.duplicate)
//		{
//			mContextProxy->SwitchResources(&c.call_info_dm);
//			SwitchResourcesBufferEx();
//			mActualOrigContext1->DrawAuto();
//		}
//	}
//	AfterDrawDM(c);
//}
//void __stdcall HackerContextDirectModeBufferEx::DrawIndexedInstancedIndirect(ID3D11Buffer* pBufferForArgs, UINT AlignedByteOffsetForArgs)
//{
//	DrawContextDM c = DrawContextDM(DrawCall::DrawIndexedInstancedIndirect, 0, 0, 0, 0, 0, 0, &pBufferForArgs, AlignedByteOffsetForArgs, draw_eye);
//
//	ID3D11Buffer* pCurrentBuffer = pBufferForArgs;
//	ID3D11Buffer* pOtherBuffer = pBufferForArgs;
//	HackerResource* pHackerRes = nullptr;
//	if (!FAILED(pBufferForArgs->QueryInterface(IID_HackerResource, (void**)&pHackerRes)) && pHackerRes) {
//		if (pHackerRes->rightResource) {
//			c.call_info_dm.stereo_inputs = true;
//			if (draw_eye == Eye::Left)
//			{
//				pCurrentBuffer = reinterpret_cast<ID3D11Buffer*>(pHackerRes->origResource);
//				pOtherBuffer = reinterpret_cast<ID3D11Buffer*>(pHackerRes->rightResource);
//			}
//			else {
//				pCurrentBuffer = reinterpret_cast<ID3D11Buffer*>(pHackerRes->rightResource);
//				pOtherBuffer = reinterpret_cast<ID3D11Buffer*>(pHackerRes->origResource);
//			}
//		}
//		else {
//			pCurrentBuffer = reinterpret_cast<ID3D11Buffer*>(pHackerRes->origResource);
//			pOtherBuffer = pCurrentBuffer;
//		}
//	}
//
//	BeforeDraw(c);
//	BeforeDrawBufferEx();
//
//	if (!c.call_info.skip) {
//		mActualOrigContext1->DrawIndexedInstancedIndirect(pCurrentBuffer, AlignedByteOffsetForArgs);
//		if (c.call_info_dm.duplicate)
//		{
//			mContextProxy->SwitchResources(&c.call_info_dm);
//			SwitchResourcesBufferEx();
//			mActualOrigContext1->DrawIndexedInstancedIndirect(pOtherBuffer, AlignedByteOffsetForArgs);
//		}
//	}
//	AfterDrawDM(c);
//}
//void __stdcall HackerContextDirectModeBufferEx::DrawInstancedIndirect(ID3D11Buffer* pBufferForArgs, UINT AlignedByteOffsetForArgs)
//{
//	DrawContextDM c = DrawContextDM(DrawCall::DrawInstancedIndirect, 0, 0, 0, 0, 0, 0, &pBufferForArgs, AlignedByteOffsetForArgs, draw_eye);
//
//	ID3D11Buffer* pCurrentBuffer = pBufferForArgs;
//	ID3D11Buffer* pOtherBuffer = pBufferForArgs;
//	HackerResource* pHackerRes = nullptr;
//	if (!FAILED(pBufferForArgs->QueryInterface(IID_HackerResource, (void**)&pHackerRes)) && pHackerRes) {
//		if (pHackerRes->rightResource) {
//			c.call_info_dm.stereo_inputs = true;
//			if (draw_eye == Eye::Left)
//			{
//				pCurrentBuffer = reinterpret_cast<ID3D11Buffer*>(pHackerRes->origResource);
//				pOtherBuffer = reinterpret_cast<ID3D11Buffer*>(pHackerRes->rightResource);
//			}
//			else {
//				pCurrentBuffer = reinterpret_cast<ID3D11Buffer*>(pHackerRes->rightResource);
//				pOtherBuffer = reinterpret_cast<ID3D11Buffer*>(pHackerRes->origResource);
//			}
//		}
//		else {
//			pCurrentBuffer = reinterpret_cast<ID3D11Buffer*>(pHackerRes->origResource);
//			pOtherBuffer = pCurrentBuffer;
//		}
//	}
//
//	BeforeDraw(c);
//	BeforeDrawBufferEx();
//
//	if (!c.call_info.skip) {
//		mActualOrigContext1->DrawInstancedIndirect(pCurrentBuffer, AlignedByteOffsetForArgs);
//		if (c.call_info_dm.duplicate)
//		{
//			mContextProxy->SwitchResources(&c.call_info_dm);
//			SwitchResourcesBufferEx();
//			mActualOrigContext1->DrawInstancedIndirect(pOtherBuffer, AlignedByteOffsetForArgs);
//		}
//	}
//	AfterDrawDM(c);
//}
void __stdcall HackerContextDirectModeBufferEx::ExecuteCommandList(ID3D11CommandList* pCommandList, BOOL RestoreContextState)
{
	if (G->deferred_contexts_enabled) {
		
		mActualOrigContext1->ExecuteCommandList(pCommandList, RestoreContextState);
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
	HRESULT ret = mActualOrigContext1->FinishCommandList(RestoreDeferredContextState, ppCommandList);
	if (!RestoreDeferredContextState) {
		// This is equivalent to calling ClearState() afterwards, so we
		// need to rebind the 3DMigoto resources now. See also
		// ExecuteCommandList's RestoreContextState:
		StateCleared();
	}
	return ret;
}
