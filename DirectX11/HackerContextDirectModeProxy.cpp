#include "HackerContextDirectModeProxy.h"

//#include "HookedContext.h"

#include "log.h"
#include "Globals.h"

#include "HackerDevice.h"
#include "D3D11Wrapper.h"
//#include "ResourceHash.h"
//#include "Override.h"
#include "ShaderRegex.h"
#include "FrameAnalysis.h"
#include "profiling.h"
#include "HackerShader.h"
#include "HackerDepthStencilView.h"
#include "HackerRenderTargetView.h"
#include "HackerUnorderedAccessView.h"
#include "HackerShaderResourceView.h"
#include "HackerCommandList.h"
#include "HackerSamplerState.h"
#include "HackerRasterizerState.h"
//#include "StereoTexture2D.h"
#include "HackerBuffer.h"
#include <algorithm>  
// -----------------------------------------------------------------------------------------------
//#include "HookedRenderTargetView.h"
#include "HackerContextDirectMode.h"
#include "HackerDeviceDirectMode.h"
#include "HackerTexture1D.h"
#include "HackerTexture3D.h"
HackerContextDirectModeProxy::HackerContextDirectModeProxy(ID3D11Device1 *pDevice1, ID3D11DeviceContext1 *pContext1, HackerContextDirectMode *pHackerContext) :
	mHackerContext(pHackerContext)
{
//	mOrigDevice1 = pDevice1;
	mOrigContext1 = pContext1;
	//mRealOrigContext1 = pContext1;
	//mHackerDevice = NULL;
}
//bool HackerContextDirectModeProxy::findPatchSetDeferredAutoScissorShaders(HackerRasterizerShader* pShaderFeedingRasterizer)
//{
//	LogDebug("  findPatchSetDeferredAutoScissorShaders\n");
//	ID3D11PixelShader* pAutoScissorPS = nullptr;
//	//ID3D11HullShader *pAutoScissorHS = nullptr;
//	//ID3D11DomainShader *pAutoScissorDS = nullptr;
//	//ID3D11GeometryShader *pAutoScissorGS = nullptr;
//	LogDebug(" shader feeding rasterizer - %016llx-%ls, m_auto_scissor_output_signature_hash - %i\n", pShaderFeedingRasterizer->mHash, pShaderFeedingRasterizer->mShaderType, pShaderFeedingRasterizer->m_auto_scissor_output_signature_hash);
//	size_t compositHash = mHackerContext->mSetPixelShader->mHash;
//	hash_combine(compositHash, pShaderFeedingRasterizer->m_auto_scissor_output_signature_hash);
//	LogDebug("pixel shader - %016llx, compositHash - %016llx\n", mHackerContext->mSetPixelShader->mHash, compositHash);
//	//if (compositHash == 0x68873bd302b5452c)
//		//return false;
//	//EnterCriticalSectionPretty(&mHackerContext->mSetPixelShader->csAutoScissorPatch);
//	EnterCriticalSectionPretty(&mHackerContext->GetHackerDevice()->csAutoScissorPS);
//	auto it = mHackerContext->GetHackerDevice()->mAutoScissorPS.find(compositHash);
//	if (it != mHackerContext->GetHackerDevice()->mAutoScissorPS.end()) {
//		pAutoScissorPS = it->second;
//		LeaveCriticalSection(&mHackerContext->GetHackerDevice()->csAutoScissorPS);
//		//LeaveCriticalSection(&mHackerContext->mSetPixelShader->csAutoScissorPatch);
//	}
//	else
//	{
//		LeaveCriticalSection(&mHackerContext->GetHackerDevice()->csAutoScissorPS);
//		ShaderByteCode patchedPSShader;
//		SIZE_T patchedPSShaderSize;
//		if (AutoScissorPassthroughD3D11PS(mHackerContext->mSetPixelShader->byteCode->GetBufferPointer(), mHackerContext->mSetPixelShader->byteCode->GetBufferSize(), &patchedPSShader, &patchedPSShaderSize, pShaderFeedingRasterizer->mVPosReg, pShaderFeedingRasterizer->mVPosIndex, &pShaderFeedingRasterizer->m_output_signature, false)) {
//			if (SUCCEEDED(mHackerContext->GetHackerDevice()->GetPassThroughOrigDevice1()->CreatePixelShader(patchedPSShader.data(), patchedPSShaderSize, nullptr, &pAutoScissorPS)))
//			{
//				EnterCriticalSectionPretty(&mHackerContext->GetHackerDevice()->csAutoScissorPS);
//				mHackerContext->GetHackerDevice()->mAutoScissorPS[compositHash] = pAutoScissorPS;
//				LeaveCriticalSection(&mHackerContext->GetHackerDevice()->csAutoScissorPS);
//				//LeaveCriticalSection(&mHackerContext->mSetPixelShader->csAutoScissorPatch);
//				if (G->dm_cache_deferred_patched_shaders)
//				{
//					wchar_t fullpath[MAX_PATH];
//					swprintf_s(fullpath, MAX_PATH, L"%ls\\%016llx-%ls_%016llx_AutoScissor.bin", G->DM_AUTO_PATCH_CACHE_AUTO_SCISSOR_PATH, mHackerContext->mSetPixelShader->mHash, L"ps", pShaderFeedingRasterizer->m_auto_scissor_output_signature_hash);
//					mHackerContext->GetHackerDevice()->cacheBytecode((char*)patchedPSShader.data(), patchedPSShaderSize, fullpath);
//				}
//				if (G->hunting)
//				{
//					ID3DBlob* autoScissorBytecode = nullptr;
//					D3DCreateBlob(patchedPSShaderSize, &autoScissorBytecode);
//					memcpy(autoScissorBytecode->GetBufferPointer(), patchedPSShader.data(), autoScissorBytecode->GetBufferSize());
//					EnterCriticalSectionPretty(&mHackerContext->GetHackerDevice()->csAutoScissorBytecodePS);
//					std::unordered_map<std::size_t, ID3DBlob*>* pPSBytecodeMap = &mHackerContext->GetHackerDevice()->mAutoScissorBytecodePS[mHackerContext->mSetPixelShader->mHash];
//					(*pPSBytecodeMap)[pShaderFeedingRasterizer->m_auto_scissor_output_signature_hash] = autoScissorBytecode;
//					LeaveCriticalSection(&mHackerContext->GetHackerDevice()->csAutoScissorBytecodePS);
//				}
//			}
//			else
//			{
//				LogDebug("failed to create auto scissor shader \n");
//				mHackerContext->mSetPixelShader->mScissorRectShaderPermitted = false;
//				//LeaveCriticalSection(&mHackerContext->GetHackerDevice()->csAutoScissorPS);
//				//LeaveCriticalSection(&mHackerContext->mSetPixelShader->csAutoScissorPatch);
//				ID3DBlob* autoScissorBytecode = nullptr;
//				D3DCreateBlob(patchedPSShaderSize, &autoScissorBytecode);
//				memcpy(autoScissorBytecode->GetBufferPointer(), patchedPSShader.data(), autoScissorBytecode->GetBufferSize());
//
//				wchar_t fileName[MAX_PATH];
//				swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_%016llx_%016llx_AutoScissor.txt", mHackerContext->mSetPixelShader->mHash, L"ps", pShaderFeedingRasterizer->mHash, pShaderFeedingRasterizer->m_auto_scissor_output_signature_hash);
//				mHackerContext->GetHackerDevice()->DMWritePatchFailure(autoScissorBytecode, fileName);
//
//
//				wchar_t origPSfileName[MAX_PATH];
//				swprintf_s(origPSfileName, MAX_PATH, L"%016llx-%ls_%016llx_OrigAutoScissor.txt", mHackerContext->mSetPixelShader->mHash, L"ps", pShaderFeedingRasterizer->m_auto_scissor_output_signature_hash);
//				mHackerContext->GetHackerDevice()->DMWritePatchFailure(mHackerContext->mSetPixelShader->byteCode, origPSfileName);
//				return false;
//			}
//		}
//		else
//		{
//			LogDebug("failed to patch auto scissor shader \n");
//			mHackerContext->mSetPixelShader->mScissorRectShaderPermitted = false;
//			//LeaveCriticalSection(&mHackerContext->GetHackerDevice()->csAutoScissorPS);
//			//LeaveCriticalSection(&mHackerContext->mSetPixelShader->csAutoScissorPatch);
//			return false;
//		}
//	}
//	
//	pShaderFeedingRasterizer->DeferredSetAutoScissorShader(this);
//	//mOrigContext1->VSSetShader(mHackerContext->mSetVertexShader->mAutoScissorShader, mSetVertexClassInstances.data(), mNumClassInstancesVS);
//	mOrigContext1->PSSetShader(pAutoScissorPS, mSetPixelClassInstances.data(), mNumClassInstancesPS);
//	////pShaderFeedingRasterizer->SetAutoScissorShader(this);
//	//if (mHackerContext->mSetGeometryShader)
//	//	mOrigContext1->GSSetShader(mHackerContext->mSetGeometryShader->mAutoScissorShader, mHackerContext->mSetGeometryClassInstances.data(), mHackerContext->mNumClassInstancesGS);
//	//if (mHackerContext->mSetDomainShader)
//	//	mOrigContext1->DSSetShader(mHackerContext->mSetDomainShader->mAutoScissorShader, mHackerContext->mSetDomainClassInstances.data(), mHackerContext->mNumClassInstancesDS);
//	//if (mHackerContext->mSetHullShader)
//	//	mOrigContext1->HSSetShader(mHackerContext->mSetHullShader->mAutoScissorShader, mHackerContext->mSetHullClassInstances.data(), mHackerContext->mNumClassInstancesHS);
//
//	
//	/*
//	if (pAutoScissorGS)
//		mOrigContext1->GSSetShader(pAutoScissorGS, mHackerContext->mSetGeometryClassInstances.data(), mHackerContext->mNumClassInstancesGS);
//	if (pAutoScissorDS)
//		mOrigContext1->DSSetShader(pAutoScissorDS, mHackerContext->mSetDomainClassInstances.data(), mHackerContext->mNumClassInstancesDS);
//	if (pAutoScissorHS)
//		mOrigContext1->HSSetShader(pAutoScissorHS, mHackerContext->mSetHullClassInstances.data(), mHackerContext->mNumClassInstancesHS);*/
//
//	return true;
////failed:
//	//return false;
//}

void HackerContextDirectModeProxy::SwitchUAVsBeforeDispatchDuplicate(DispatchCallInfoDM* call_info)
{
	mHackerContext->switch_before_dispatch.startSlot = 0;
	mHackerContext->switch_before_dispatch.numViews = 0;
	int last_emplaced_reg = -2;
	//UINT reg = 0;
	UINT i;
	int oe_last_emplaced_reg = -2;
	SwitchUAVsBatch *pCurrentBatch = nullptr;
	mHackerContext->NumBatchesUAVsCS = 0;
	//UINT UAVInitialCounts = -1;
	for (i = 0; i < mHackerContext->mNumFilteredUAVsCS; i++) {
		//std::pair<UINT, std::pair<std::pair<HackerUnorderedAccessView*, ID3D11UnorderedAccessView*>*, UAVAccess>> *pUAV = &mPotentiallyStereoUAVsCS[i];
		//std::pair<UINT, UAVAccess>* pUAVBinding = &mHackerContext->mSetComputeShader->mUAVs[i];
		std::pair<std::pair<UINT, UAVAccess>*, SetUAV*> *pUAV = &mHackerContext->mFilteredUAVsCS[i];
		LogDebug("mHackerContext->mSetComputeShader->mUAVs bind - %i \n", pUAV->first->first);
		//std::pair<HackerUnorderedAccessView*, ID3D11UnorderedAccessView*>* pSetUAV = &mHackerContext->cs_unordered_access_views[pUAVBinding->first];
		if (!pUAV->second->pHackerUAV->is_stereo())
		{
			if (G->deferred_stereo_enable == 3 && (pUAV->first->second & UAVAccess::Write) && (call_info->stereo_inputs || (pUAV->first->second & UAVAccess::Read)) && pUAV->second->pHackerUAV->mHackerResource && pUAV->second->pHackerUAV->mHackerResource->stereoAllowed)
				pUAV->second->pHackerUAV->deferred_stereoize(mHackerContext);
		}
		LogDebug("SwitchUAVsBeforeDispatchDuplicate - %i \n", i);
		if (last_emplaced_reg + 1 != pUAV->first->first)
		{
			if (mHackerContext->switch_before_dispatch.numViews) {
				mOrigContext1->CSSetUnorderedAccessViews(mHackerContext->switch_before_dispatch.startSlot, mHackerContext->switch_before_dispatch.numViews, mHackerContext->switch_before_dispatch.uavs.data(), (UINT*)mHackerContext->switch_before_dispatch.initialCounts.data());
				mHackerContext->switch_before_dispatch.numViews = 0;
			}
			last_emplaced_reg = -2;
		}
		if (oe_last_emplaced_reg + 1 != pUAV->first->first)
		{
			pCurrentBatch = nullptr;
			oe_last_emplaced_reg = -2;
		}
		ID3D11UnorderedAccessView *pCurrentUAV = pUAV->second->pHackerUAV->get(mHackerContext->dispatch_eye, pUAV->first->second);
		if (pUAV->second->pRealUAV != pCurrentUAV)
		{
			if (!call_info->duplicate)
				pUAV->second->pRealUAV = pCurrentUAV;
			else
				pUAV->second->pRealUAV = pUAV->second->pHackerUAV->get(call_info->other_eye, pUAV->first->second);
			if (mHackerContext->switch_before_dispatch.numViews == 0)
				mHackerContext->switch_before_dispatch.startSlot = pUAV->first->first;
			mHackerContext->switch_before_dispatch.uavs[mHackerContext->switch_before_dispatch.numViews] = pCurrentUAV;// pUAV->second->first->get(mHackerContext->dispatch_eye);
			mHackerContext->switch_before_dispatch.initialCounts[mHackerContext->switch_before_dispatch.numViews] = pUAV->second->UAVInitialCount;
			mHackerContext->switch_before_dispatch.numViews++;
			last_emplaced_reg = pUAV->first->first;
		}
		else {
			if (call_info->duplicate)
				pUAV->second->pRealUAV = pUAV->second->pHackerUAV->get(call_info->other_eye, pUAV->first->second);// call_info->other_eye;
			if (mHackerContext->switch_before_dispatch.numViews)
			{
				mOrigContext1->CSSetUnorderedAccessViews(mHackerContext->switch_before_dispatch.startSlot, mHackerContext->switch_before_dispatch.numViews, mHackerContext->switch_before_dispatch.uavs.data(), (UINT*)mHackerContext->switch_before_dispatch.initialCounts.data());
				mHackerContext->switch_before_dispatch.numViews = 0;
			}
			last_emplaced_reg = -2;
		}
		if (!pCurrentBatch) {
			pCurrentBatch = &mHackerContext->switch_after_dispatch_cs[mHackerContext->NumBatchesUAVsCS];
			mHackerContext->NumBatchesUAVsCS++;
			pCurrentBatch->startSlot = pUAV->first->first;
			pCurrentBatch->numViews = 0;
		}
		pCurrentBatch->uavs[pCurrentBatch->numViews] = pUAV->second->pHackerUAV->get(call_info->other_eye, pUAV->first->second);
		pCurrentBatch->initialCounts[pCurrentBatch->numViews] = pUAV->second->UAVInitialCount;
		pCurrentBatch->numViews++;
		oe_last_emplaced_reg = pUAV->first->first;
	}
	if (mHackerContext->switch_before_dispatch.numViews)
		mOrigContext1->CSSetUnorderedAccessViews(mHackerContext->switch_before_dispatch.startSlot, mHackerContext->switch_before_dispatch.numViews, mHackerContext->switch_before_dispatch.uavs.data(), (UINT*)mHackerContext->switch_before_dispatch.initialCounts.data());
}
void HackerContextDirectModeProxy::SwitchUAVsBeforeDispatch(DispatchCallInfoDM* call_info)
{
	//if (!call_info->stereo_uavs)
		//return;
	mHackerContext->switch_before_dispatch.startSlot = 0;
	mHackerContext->switch_before_dispatch.numViews = 0;
	int last_emplaced_reg = -2;
//	UINT reg = 0;
	UINT i;
	for (i = 0; i < mHackerContext->mNumFilteredUAVsCS; i++) {
		//std::pair<UINT, UAVAccess>* pUAVBinding = &mHackerContext->mSetComputeShader->mUAVs[i];
		//std::pair<HackerUnorderedAccessView*, ID3D11UnorderedAccessView*>* pSetUAV = &mHackerContext->cs_unordered_access_views[pUAVBinding->first];
		std::pair<std::pair<UINT, UAVAccess>*, SetUAV*>* pUAV = &mHackerContext->mFilteredUAVsCS[i];
		if (last_emplaced_reg + 1 != pUAV->first->first)
		{
			if (mHackerContext->switch_before_dispatch.numViews) {
				mOrigContext1->CSSetUnorderedAccessViews(mHackerContext->switch_before_dispatch.startSlot, mHackerContext->switch_before_dispatch.numViews, mHackerContext->switch_before_dispatch.uavs.data(), (UINT*)mHackerContext->switch_before_dispatch.initialCounts.data());
				mHackerContext->switch_before_dispatch.numViews = 0;
			}
			last_emplaced_reg = -2;
		}
		if (pUAV->second->pRealUAV != pUAV->second->pHackerUAV->mOrigUnorderedAccessView)//pSetUAV->first->get(mHackerContext->dispatch_eye, pUAVBinding->second))
		{
			pUAV->second->pRealUAV = pUAV->second->pHackerUAV->mOrigUnorderedAccessView;// pSetUAV->first->get(mHackerContext->dispatch_eye, pUAVBinding->second);
			if (mHackerContext->switch_before_dispatch.numViews == 0)
				mHackerContext->switch_before_dispatch.startSlot = pUAV->first->first;
			mHackerContext->switch_before_dispatch.uavs[mHackerContext->switch_before_dispatch.numViews] = pUAV->second->pHackerUAV->mOrigUnorderedAccessView;// pSetUAV->first->get(mHackerContext->dispatch_eye, pUAVBinding->second);
			mHackerContext->switch_before_dispatch.initialCounts[mHackerContext->switch_before_dispatch.numViews] = pUAV->second->UAVInitialCount;
			mHackerContext->switch_before_dispatch.numViews++;
			last_emplaced_reg = pUAV->first->first;
		}
		else {
			if (mHackerContext->switch_before_dispatch.numViews)
			{
				mOrigContext1->CSSetUnorderedAccessViews(mHackerContext->switch_before_dispatch.startSlot, mHackerContext->switch_before_dispatch.numViews, mHackerContext->switch_before_dispatch.uavs.data(), (UINT*)mHackerContext->switch_before_dispatch.initialCounts.data());
				mHackerContext->switch_before_dispatch.numViews = 0;
			}
			last_emplaced_reg = -2;
		}
	}
	if (mHackerContext->switch_before_dispatch.numViews)
		mOrigContext1->CSSetUnorderedAccessViews(mHackerContext->switch_before_dispatch.startSlot, mHackerContext->switch_before_dispatch.numViews, mHackerContext->switch_before_dispatch.uavs.data(), (UINT*)mHackerContext->switch_before_dispatch.initialCounts.data());
}
void HackerContextDirectModeProxy::BindBuffersVS(ID3D11ShaderResourceView** ppCurrentlyBound, EyeBufferPair* pEyeBufferPair, DrawCallInfoDM* call_info)
{
	BindBuffers<&ID3D11DeviceContext::VSSetShaderResources>(ppCurrentlyBound, pEyeBufferPair, call_info);
}

void HackerContextDirectModeProxy::BindBuffersPS(ID3D11ShaderResourceView** ppCurrentlyBound, EyeBufferPair* pEyeBufferPair, DrawCallInfoDM* call_info)
{
	BindBuffers<&ID3D11DeviceContext::PSSetShaderResources>(ppCurrentlyBound, pEyeBufferPair, call_info);
}

void HackerContextDirectModeProxy::BindBuffersDS(ID3D11ShaderResourceView** ppCurrentlyBound, EyeBufferPair* pEyeBufferPair, DrawCallInfoDM* call_info)
{
	BindBuffers<&ID3D11DeviceContext::DSSetShaderResources>(ppCurrentlyBound, pEyeBufferPair, call_info);
}

void HackerContextDirectModeProxy::BindBuffersGS(ID3D11ShaderResourceView** ppCurrentlyBound, EyeBufferPair* pEyeBufferPair, DrawCallInfoDM* call_info)
{
	BindBuffers<&ID3D11DeviceContext::GSSetShaderResources>(ppCurrentlyBound, pEyeBufferPair, call_info);
}

void HackerContextDirectModeProxy::BindBuffersHS(ID3D11ShaderResourceView** ppCurrentlyBound, EyeBufferPair* pEyeBufferPair, DrawCallInfoDM* call_info)
{
	BindBuffers<&ID3D11DeviceContext::HSSetShaderResources>(ppCurrentlyBound, pEyeBufferPair, call_info);
}

void HackerContextDirectModeProxy::BindBuffersCS(ID3D11ShaderResourceView** ppCurrentlyBound, EyeBufferPair* pEyeBufferPair, DrawCallInfoDM* call_info)
{
	BindBuffers<&ID3D11DeviceContext::CSSetShaderResources>(ppCurrentlyBound, pEyeBufferPair, call_info);
}

void HackerContextDirectModeProxy::SwitchUAVs()
{
	for (UINT i = 0; i < mHackerContext->NumBatchesUAVsCS; i++) {
		SwitchUAVsBatch *pBatch = &mHackerContext->switch_after_dispatch_cs[i];
		mOrigContext1->CSSetUnorderedAccessViews(pBatch->startSlot, pBatch->numViews, pBatch->uavs.data(), (UINT*)pBatch->initialCounts.data());
	}
}

//void HackerContextDirectModeProxy::SetHackerDevice(HackerDeviceDirectMode*pDevice)
//{
//	mHackerDevice = pDevice;
//}
//
//HackerDeviceDirectMode* HackerContextDirectModeProxy::GetHackerDevice()
//{
//	return mHackerDevice;
//}
void HackerContextDirectModeProxy::Bind3DMigotoResources()
{
	mOrigContext1->VSSetShaderResources(G->StereoParamsReg, 1, &mHackerContext->GetHackerDevice()->monoLeftSRV);
	mOrigContext1->PSSetShaderResources(G->StereoParamsReg, 1, &mHackerContext->GetHackerDevice()->monoLeftSRV);
	mOrigContext1->GSSetShaderResources(G->StereoParamsReg, 1, &mHackerContext->GetHackerDevice()->monoLeftSRV);
	mOrigContext1->DSSetShaderResources(G->StereoParamsReg, 1, &mHackerContext->GetHackerDevice()->monoLeftSRV);
	mOrigContext1->HSSetShaderResources(G->StereoParamsReg, 1, &mHackerContext->GetHackerDevice()->monoLeftSRV);
	//mOrigContext1->CSSetConstantBuffers(G->StereoParamsCBReg, 1, &mHackerContext->GetHackerDevice()->mono_left_cb);

	mHackerContext->vsBoundPerEyeBuffer = mHackerContext->GetHackerDevice()->monoLeftSRV;
	mHackerContext->psBoundPerEyeBuffer = mHackerContext->GetHackerDevice()->monoLeftSRV;
	mHackerContext->gsBoundPerEyeBuffer = mHackerContext->GetHackerDevice()->monoLeftSRV;
	mHackerContext->hsBoundPerEyeBuffer = mHackerContext->GetHackerDevice()->monoLeftSRV;
	mHackerContext->dsBoundPerEyeBuffer = mHackerContext->GetHackerDevice()->monoLeftSRV;
	mHackerContext->csBoundPerEyeBuffer = nullptr;
}

// Returns the "real" DirectX object. Note that if hooking is enabled calls
// through this object will go back into 3DMigoto, which would then subject
// them to extra logging and any processing 3DMigoto applies, which may be
// undesirable in some cases. This used to cause a crash if a command list
// issued a draw call, since that would then trigger the command list and
// recurse until the stack ran out:
//ID3D11DeviceContext1* HackerContextDirectModeProxy::GetPossiblyHookedOrigContext1(void)
//{
//	return mRealOrigContext1;
//}

// Use this one when you specifically don't want calls through this object to
// ever go back into 3DMigoto. If hooking is disabled this is identical to the
// above, but when hooking this will be the trampoline object instead:
//ID3D11DeviceContext1* HackerContextDirectModeProxy::GetPassThroughOrigContext1(void)
//{
//	return mOrigContext1;
//}

//void HackerContextDirectModeProxy::HookContext()
//{
//	// This will install hooks in the original context (if they have not
//	// already been installed from a prior context) which will call the
//	// equivalent function in this HackerContextDirectModeProxy. It returns a trampoline
//	// interface which we use in place of mOrigContext1 to call the real
//	// original context, thereby side stepping the problem that calling the
//	// old mOrigContext1 would be hooked and call back into us endlessly:
//	mOrigContext1 = hook_context(mOrigContext1, this);
//}

void HackerContextDirectModeProxy::CopyResource(HackerResource* pHackerResDst, HackerResource* pHackerResSrc, ID3D11Resource* pOrigResourceDst, ID3D11Resource* pOrigResourceSrc)
{
	if (pHackerResSrc && pHackerResSrc->is_stereo() && pHackerResDst && pHackerResDst->stereoAllowed && !pHackerResDst->is_stereo())
		pHackerResDst->deferred_stereoize(mHackerContext);
	bool srcArray = false;
	bool dstArray = false;
	if (pHackerResSrc && pHackerResSrc->m_rt_stereo_mode == RenderTargetStereoMode::Array)
		srcArray = true;
	if (pHackerResDst && pHackerResDst->m_rt_stereo_mode == RenderTargetStereoMode::Array)
		dstArray = true;

	if (pHackerResSrc && pHackerResSrc->is_stereo())
	{
		if (pHackerResDst && pHackerResDst->is_stereo())
		{
			if (srcArray)
			{
				if (dstArray)
				{
					mOrigContext1->CopyResource(pOrigResourceDst, pOrigResourceSrc);
				}
				else {
					for (UINT mip = 0; mip < pHackerResSrc->mip_levels; mip++) {
						mOrigContext1->CopySubresourceRegion(pOrigResourceDst, mip, 0, 0, 0, pOrigResourceSrc, mip, nullptr);
						mOrigContext1->CopySubresourceRegion(pHackerResDst->rightResource, mip, 0, 0, 0, pOrigResourceSrc, mip + pHackerResSrc->mip_levels, nullptr);
					}
				}
			}
			else {
				if (dstArray)
				{
					for (UINT mip = 0; mip < pHackerResDst->mip_levels; mip++) {
						mOrigContext1->CopySubresourceRegion(pOrigResourceDst, mip, 0, 0, 0, pOrigResourceSrc, mip, nullptr);
						mOrigContext1->CopySubresourceRegion(pOrigResourceDst, mip + pHackerResDst->mip_levels, 0, 0, 0, pHackerResSrc->rightResource, mip, nullptr);
					}
				}
				else {
					mOrigContext1->CopyResource(pOrigResourceDst, pOrigResourceSrc);
					mOrigContext1->CopyResource(pHackerResDst->rightResource, pHackerResSrc->rightResource);
				}
			}
		}
		else {
			if (srcArray)
			{
				if (dstArray)
				{
					for (UINT mip = 0; mip < pHackerResDst->mip_levels; mip++)
						mOrigContext1->CopySubresourceRegion(pOrigResourceDst, mip, 0, 0, 0, pOrigResourceSrc, mip, nullptr);
				}
				else {
					for (UINT mip = 0; mip < pHackerResSrc->mip_levels; mip++)
						mOrigContext1->CopySubresourceRegion(pOrigResourceDst, mip, 0, 0, 0, pOrigResourceSrc, mip, nullptr);
				}
			}
			else {
				if (dstArray)
				{
					for (UINT mip = 0; mip < pHackerResDst->mip_levels; mip++)
						mOrigContext1->CopySubresourceRegion(pOrigResourceDst, mip, 0, 0, 0, pOrigResourceSrc, mip, nullptr);
				}
				else {
					mOrigContext1->CopyResource(pOrigResourceDst, pOrigResourceSrc);
				}
			}
		}
	}
	else {
		if (pHackerResDst && pHackerResDst->is_stereo())
		{
			if (srcArray)
			{
				if (dstArray)
				{
					for (UINT mip = 0; mip < pHackerResDst->mip_levels; mip++) {
						mOrigContext1->CopySubresourceRegion(pOrigResourceDst, mip, 0, 0, 0, pOrigResourceSrc, mip, nullptr);
						mOrigContext1->CopySubresourceRegion(pOrigResourceDst, mip + pHackerResDst->mip_levels, 0, 0, 0, pOrigResourceSrc, mip, nullptr);
					}
				}
				else {
					for (UINT mip = 0; mip < pHackerResSrc->mip_levels; mip++) {
						mOrigContext1->CopySubresourceRegion(pOrigResourceDst, mip, 0, 0, 0, pOrigResourceSrc, mip, nullptr);
						mOrigContext1->CopySubresourceRegion(pHackerResDst->rightResource, mip, 0, 0, 0, pOrigResourceSrc, mip, nullptr);
					}
				}
			}
			else {
				if (dstArray)
				{
					for (UINT mip = 0; mip < pHackerResDst->mip_levels; mip++) {
						mOrigContext1->CopySubresourceRegion(pOrigResourceDst, mip, 0, 0, 0, pOrigResourceSrc, mip, nullptr);
						mOrigContext1->CopySubresourceRegion(pOrigResourceDst, mip + pHackerResDst->mip_levels, 0, 0, 0, pOrigResourceSrc, mip, nullptr);
					}
				}
				else {
					mOrigContext1->CopyResource(pOrigResourceDst, pOrigResourceSrc);
					mOrigContext1->CopyResource(pHackerResDst->rightResource, pOrigResourceSrc);
				}
			}
		}
		else {
			if (srcArray)
			{
				if (dstArray)
				{
					for (UINT mip = 0; mip < pHackerResDst->mip_levels; mip++)
						mOrigContext1->CopySubresourceRegion(pOrigResourceDst, mip, 0, 0, 0, pOrigResourceSrc, mip, nullptr);
				}
				else {
					for (UINT mip = 0; mip < pHackerResSrc->mip_levels; mip++)
						mOrigContext1->CopySubresourceRegion(pOrigResourceDst, mip, 0, 0, 0, pOrigResourceSrc, mip, nullptr);
				}
			}
			else {
				if (dstArray)
				{
					for (UINT mip = 0; mip < pHackerResDst->mip_levels; mip++)
						mOrigContext1->CopySubresourceRegion(pOrigResourceDst, mip, 0, 0, 0, pOrigResourceSrc, mip, nullptr);
				}
				else {
					mOrigContext1->CopyResource(pOrigResourceDst, pOrigResourceSrc);
				}
			}
		}
	}
}

// -----------------------------------------------------------------------------
// This function will run the ShaderRegex engine to automatically patch shaders
// on the fly and/or insert command lists on the fly. This may seem like a
// slightly unusual place to run this, but the reason is because of another
// upcoming feature that may decide to patch shaders at the last possible
// moment once the pipeline state is known, and this is the best point to do
// that. Later we can look into running the ShaderRegex engine earlier (at
// least on initial load when not hunting), but for now to keep things simpler
// we will do all the auto patching from one place.
//
// We do want to avoid replacing a shader that has already been replaced from
// ShaderFixes, either at shader creation time, or dynamically by the
// mReloadedShaders map - user replaced shaders should always take priority
// over automatically replaced shaders.
//template <class ID3D11Shader,
//	//void(__stdcall ID3D11DeviceContext::*GetShaderVS2013BUGWORKAROUND)(ID3D11Shader**, ID3D11ClassInstance**, UINT*),
//	//void(__stdcall ID3D11DeviceContext::*SetShaderVS2013BUGWORKAROUND)(ID3D11Shader*, ID3D11ClassInstance*const*, UINT),
//	HRESULT(__stdcall ID3D11Device::*CreateShader)(THIS_
//		__in const void *pShaderBytecode,
//		__in SIZE_T BytecodeLength,
//		__in_opt ID3D11ClassLinkage *pClassLinkage,
//		__out_opt ID3D11Shader **ppShader),
//	void(__stdcall ID3D11DeviceContext::*OrigSetShaderResources)(UINT StartSlot,
//		UINT NumViews,
//		ID3D11ShaderResourceView *const *ppShaderResourceViews)
//>
//bool HackerContextDirectModeProxy::DeferredShaderReplacement(HackerOutputMergerShader *shader, bool *pDefer_BindStereo, ID3D11Shader **ppSetRealShader)
//{
//	ID3D11Shader *patchedShader = ShaderReplacementRegEx<ID3D11Shader, CreateShader>(shader);
//		(shader);
//	if (patchedShader)
//	{
//		shader->mScissorRectShaderPermitted = false;
//		//shader->mShaderFix = true;
//		if (*pDefer_BindStereo) {
//			*pDefer_BindStereo = false;
//			shader->BindStereoResourcesForShaderFix(this);
//			//ftr_BindStereoVertex = new std::future<void> (std::async([this]() { this->BindStereoResources<&ID3D11DeviceContext::VSSetShaderResources>(); }));
//			//BindStereoResources<OrigSetShaderResources>();
//		}
//		*ppSetRealShader = patchedShader;
////		mShaderVariants = false;
//		return true;
//	}
//	return false;
//}
//template <class ID3D11Shader,
//	void(__stdcall ID3D11DeviceContext::*GetShaderVS2013BUGWORKAROUND)(ID3D11Shader**, ID3D11ClassInstance**, UINT*),
//	void(__stdcall ID3D11DeviceContext::*SetShaderVS2013BUGWORKAROUND)(ID3D11Shader*, ID3D11ClassInstance*const*, UINT)>
//	void HackerContextDirectModeProxy::DeferredShaderReplacementSet(ID3D11Shader *patchedShader)
//{
//	ID3D11ClassInstance * class_instances[256];
//	UINT num_instances = 0;
//	ID3D11Shader *orig_shader = NULL;
//	unsigned i;
//	(mOrigContext1->*GetShaderVS2013BUGWORKAROUND)(&orig_shader, class_instances, &num_instances);
//	(mOrigContext1->*SetShaderVS2013BUGWORKAROUND)(patchedShader, class_instances, num_instances);
//	if (orig_shader)
//		orig_shader->Release();
//	for (i = 0; i < num_instances; i++) {
//		if (class_instances[i])
//			class_instances[i]->Release();
//	}
//}
//void HackerContextDirectModeProxy::DeferredShaderReplacementBeforeDraw()
//{
//	Profiling::State profiling_state;
//
//	if (shader_regex_groups.empty())
//		return;
//
//	if (Profiling::mode == Profiling::Mode::SUMMARY)
//		Profiling::start(&profiling_state);
//
//	if (mHackerContext->mSetVertexShader) {
//		if (DeferredShaderReplacement<ID3D11VertexShader,
//			//&ID3D11DeviceContext::VSGetShader,
//			//&ID3D11DeviceContext::VSSetShader,
//			&ID3D11Device::CreateVertexShader,
//			&ID3D11DeviceContext::VSSetShaderResources>
//			(mHackerContext->mSetVertexShader, &mHackerContext->defer_BindStereoVertex, &mSetRealVertexShader))
//			DeferredShaderReplacementSet<ID3D11VertexShader, &ID3D11DeviceContext::VSGetShader, &ID3D11DeviceContext::VSSetShader>(mSetRealVertexShader);
//	}
//	if (mHackerContext->mSetPixelShader) {
//		if (DeferredShaderReplacement<ID3D11PixelShader,
//			//&ID3D11DeviceContext::VSGetShader,
//			//&ID3D11DeviceContext::VSSetShader,
//			&ID3D11Device::CreatePixelShader,
//			&ID3D11DeviceContext::PSSetShaderResources>
//			(mHackerContext->mSetPixelShader, &mHackerContext->defer_BindStereoPixel, &mSetRealPixelShader))
//			DeferredShaderReplacementSet<ID3D11PixelShader, &ID3D11DeviceContext::PSGetShader, &ID3D11DeviceContext::PSSetShader>(mSetRealPixelShader);
//	}
//	if (mHackerContext->mSetGeometryShader) {
//		if (DeferredShaderReplacement<ID3D11GeometryShader,
//			//&ID3D11DeviceContext::VSGetShader,
//			//&ID3D11DeviceContext::VSSetShader,
//			&ID3D11Device::CreateGeometryShader,
//			&ID3D11DeviceContext::GSSetShaderResources>
//			(mHackerContext->mSetGeometryShader, &mHackerContext->defer_BindStereoGeometry, &mSetRealGeometryShader))
//			DeferredShaderReplacementSet<ID3D11GeometryShader, &ID3D11DeviceContext::GSGetShader, &ID3D11DeviceContext::GSSetShader>(mSetRealGeometryShader);
//	}
//	if (mHackerContext->mSetHullShader) {
//		if (DeferredShaderReplacement<ID3D11HullShader,
//			//&ID3D11DeviceContext::VSGetShader,
//			//&ID3D11DeviceContext::VSSetShader,
//			&ID3D11Device::CreateHullShader,
//			&ID3D11DeviceContext::HSSetShaderResources>
//			(mHackerContext->mSetHullShader, &mHackerContext->defer_BindStereoHull, &mSetRealHullShader))
//			DeferredShaderReplacementSet<ID3D11HullShader, &ID3D11DeviceContext::HSGetShader, &ID3D11DeviceContext::HSSetShader>(mSetRealHullShader);
//	}
//	if (mHackerContext->mSetDomainShader) {
//		if (DeferredShaderReplacement<ID3D11DomainShader,
//			//&ID3D11DeviceContext::VSGetShader,
//			//&ID3D11DeviceContext::VSSetShader,
//			&ID3D11Device::CreateDomainShader,
//			&ID3D11DeviceContext::DSSetShaderResources>
//			(mHackerContext->mSetDomainShader, &mHackerContext->defer_BindStereoDomain, &mSetRealDomainShader))
//			DeferredShaderReplacementSet<ID3D11DomainShader, &ID3D11DeviceContext::DSGetShader, &ID3D11DeviceContext::DSSetShader>(mSetRealDomainShader);
//	}
//	if (Profiling::mode == Profiling::Mode::SUMMARY)
//		Profiling::end(&profiling_state, &Profiling::shaderregex_overhead);
//}
//
//void HackerContextDirectModeProxy::DeferredShaderReplacementBeforeDispatch()
//{
//	if (shader_regex_groups.empty())
//		return;
//
//	if (!mHackerContext->mSetComputeShader)
//		return;
//	ID3D11ComputeShader *patchedShader = ShaderReplacementRegEx<ID3D11ComputeShader, &ID3D11Device::CreateComputeShader>(mHackerContext->mSetComputeShader);
//	(mHackerContext->mSetComputeShader);
//	if (patchedShader)
//	{
//		mHackerContext->mSetComputeShader->mShaderFix = true;
//		if (mHackerContext->defer_BindStereoCompute) {
//			mHackerContext->defer_BindStereoCompute = false;
//			mHackerContext->mSetComputeShader->BindStereoResourcesForShaderFix(this);
//			//BindStereoResources<&ID3D11DeviceContext::CSSetShaderResources>();
//		}
//		DeferredShaderReplacementSet<ID3D11ComputeShader, &ID3D11DeviceContext::CSGetShader, &ID3D11DeviceContext::CSSetShader>(patchedShader);
//	}
//
//}
//static UINT vertex_count(DrawCallInfo &call_info)
//{
//	switch (call_info.type)
//	{
//		case DrawCall::Draw:
//			return call_info.VertexCount;
//		case DrawCall::DrawIndexed:
//			return call_info.IndexCount;
//		case DrawCall::DrawInstanced:
//			return call_info.VertexCount * call_info.InstanceCount;
//		case DrawCall::DrawIndexedInstanced:
//			return call_info.IndexCount * call_info.InstanceCount;
//		default:
//			return 0;
//	}
//}
void HackerContextDirectModeProxy::SwitchResources(DrawCallInfoDM *call_info)
{
	for (UINT i = 0; i < call_info->dmPerDrawBufferSwitchCount; i++)
		(mOrigContext1->*(mHackerContext->dmPerDrawBufferSwitch[i]))(G->StereoParamsReg, 1, &call_info->eyeBufferPair->pOtherEye);
	for (UINT i = 0; i < call_info->dmPerDrawMonoBufferSwitchCount; i++)
		(mOrigContext1->*(mHackerContext->dmPerDrawMonoBufferSwitch[i]))(G->StereoParamsReg, 1, &call_info->monoEyeBufferPair->pOtherEye);
	bool omSwitch = !mHackerContext->render_target_arrays || mHackerContext->mono_rtvs_bound || call_info->mono_uav_outputs || mHackerContext->stereo_uav_bound;
	if (mHackerContext->draw_eye == Eye::Left)
	{
		mHackerContext->draw_eye = Eye::Right;
		if (omSwitch)
		{
			if ((!mHackerContext->render_target_arrays || mHackerContext->mono_rtvs_bound) && mHackerContext->num_uavs)
				SwitchDMOutputMergerRight();
			else if (!mHackerContext->render_target_arrays || mHackerContext->mono_rtvs_bound)
				SwitchDMRenderTargetsRight();
			else if (call_info->mono_uav_outputs || mHackerContext->stereo_uav_bound)
				SwitchDMUAVsRight();
		}
	}
	else {
		mHackerContext->draw_eye = Eye::Left;
		if (omSwitch)
		{
			if ((!mHackerContext->render_target_arrays || mHackerContext->mono_rtvs_bound) && mHackerContext->num_uavs)
				SwitchDMOutputMergerLeft();
			else if (!mHackerContext->render_target_arrays || mHackerContext->mono_rtvs_bound)
				SwitchDMRenderTargetsLeft();
			else if (call_info->mono_uav_outputs || mHackerContext->stereo_uav_bound)
				SwitchDMUAVsLeft();
		}
	}
	SwitchShaderResources(call_info);
}
void HackerContextDirectModeProxy::SwitchResourcesAfterDispatch(DispatchCallInfoDM * call_info)
{
	SwitchShaderResources<&ID3D11DeviceContext::CSSetShaderResources>(&mHackerContext->switch_after_draw_cs, mHackerContext->NumBatchesCS);
	SwitchUAVs();
	if (call_info->eyeBufferPair)
		mOrigContext1->CSSetConstantBuffers(G->StereoParamsCBReg, 1, &call_info->eyeBufferPair->pOtherEye);
	mHackerContext->dispatch_eye = call_info->other_eye;
}
void HackerContextDirectModeProxy::SwitchDMOutputMergerLeft()
{
	LogDebug("SwitchDMOutputMergerLeft \n");
	//UINT UAVInitialCounts = -1;
	mOrigContext1->OMSetRenderTargetsAndUnorderedAccessViews(mHackerContext->num_rtvs, mHackerContext->render_targets_left.data(), mHackerContext->mSetDepthStencilView != nullptr ? mHackerContext->mSetDepthStencilView->mLeftWindow : nullptr, mHackerContext->uav_start_slot, mHackerContext->num_uavs, mHackerContext->unordered_access_views_left.data(), (UINT*)mHackerContext->uav_initial_counts.data());
}
void HackerContextDirectModeProxy::SwitchDMOutputMergerRight()
{
	LogDebug("SwitchDMOutputMergerRight \n");
	//UINT UAVInitialCounts = -1;
	mOrigContext1->OMSetRenderTargetsAndUnorderedAccessViews(mHackerContext->num_rtvs, mHackerContext->render_targets_right.data(), mHackerContext->mSetDepthStencilView != nullptr ? mHackerContext->mSetDepthStencilView->mRightWindow : nullptr, mHackerContext->uav_start_slot, mHackerContext->num_uavs, mHackerContext->unordered_access_views_right.data(), (UINT*)mHackerContext->uav_initial_counts.data());
}
void HackerContextDirectModeProxy::SwitchDMRenderTargetsLeft()
{
	LogDebug("SwitchDMRenderTargetsLeft \n");
	//mOrigContext1->OMSetRenderTargetsAndUnorderedAccessViews((UINT)mHackerContext->render_targets_left.size(), mHackerContext->render_targets_left.data(), mHackerContext->mSetDepthStencilView != nullptr ? mHackerContext->mSetDepthStencilView->mOrigDepthStencilView : nullptr, 0, D3D11_KEEP_UNORDERED_ACCESS_VIEWS, nullptr, nullptr);
	mOrigContext1->OMSetRenderTargets(mHackerContext->num_rtvs, mHackerContext->render_targets_left.data(), mHackerContext->mSetDepthStencilView != nullptr ? mHackerContext->mSetDepthStencilView->mLeftWindow : nullptr);
}
void HackerContextDirectModeProxy::SwitchDMRenderTargetsRight()
{
	LogDebug("SwitchDMRenderTargetsRight \n");
	//mOrigContext1->OMSetRenderTargetsAndUnorderedAccessViews((UINT)mHackerContext->render_targets_right.size(), mHackerContext->render_targets_right.data(), mHackerContext->mSetDepthStencilView != nullptr ? mHackerContext->mSetDepthStencilView->get_right() : nullptr, 0, D3D11_KEEP_UNORDERED_ACCESS_VIEWS, nullptr, nullptr);
	mOrigContext1->OMSetRenderTargets(mHackerContext->num_rtvs, mHackerContext->render_targets_right.data(), mHackerContext->mSetDepthStencilView != nullptr ? mHackerContext->mSetDepthStencilView->mRightWindow : nullptr);
}
void HackerContextDirectModeProxy::SwitchDMUAVsLeft()
{
	LogDebug("SwitchDMUAVsLeft \n");
	//UINT UAVInitialCounts = -1;
	mOrigContext1->OMSetRenderTargetsAndUnorderedAccessViews(D3D11_KEEP_RENDER_TARGETS_AND_DEPTH_STENCIL, nullptr, nullptr, mHackerContext->uav_start_slot, mHackerContext->num_uavs, mHackerContext->unordered_access_views_left.data(), (UINT*)mHackerContext->uav_initial_counts.data());
}
void HackerContextDirectModeProxy::SwitchDMUAVsRight()
{
	LogDebug("SwitchDMUAVsRight \n");
	//UINT UAVInitialCounts = -1;
	mOrigContext1->OMSetRenderTargetsAndUnorderedAccessViews(D3D11_KEEP_RENDER_TARGETS_AND_DEPTH_STENCIL, nullptr, nullptr, mHackerContext->uav_start_slot, mHackerContext->num_uavs, mHackerContext->unordered_access_views_right.data(), (UINT*)mHackerContext->uav_initial_counts.data());
}
//void HackerContextDirectModeProxy::SwitchDMDepthStencilRight()
//{
//	mOrigContext1->OMSetRenderTargets(mHackerContext->num_rtvs, mHackerContext->render_targets_left.data(), mHackerContext->mSetDepthStencilView->mRightWindow);
//}
//void HackerContextDirectModeProxy::SwitchDMOutputMergerDepthStencilRight()
//{
//	mOrigContext1->OMSetRenderTargetsAndUnorderedAccessViews(mHackerContext->num_rtvs, mHackerContext->render_targets_left.data(), mHackerContext->mSetDepthStencilView->mRightWindow, mHackerContext->uav_start_slot, mHackerContext->num_uavs, mHackerContext->unordered_access_views_right.data(), (UINT*)&mHackerContext->uav_initial_counts);
//}
void HackerContextDirectModeProxy::RenderTargetsBeforeDraw(DrawCallInfoDM* call_info)
{
	if (G->deferred_stereo_enable >= 2 && !call_info->forced_mono_read_write_uavs && (!mHackerContext->mSetDepthStencilView || (mHackerContext->mSetDepthStencilView->mHackerResource && mHackerContext->mSetDepthStencilView->mHackerResource->stereoAllowed)))
	{
		if (call_info->stereo_inputs)
		{
			if (mHackerContext->mSetDepthStencilView && !mHackerContext->mSetDepthStencilView->mHackerResource->is_stereo()) {
				LogDebug("  deferred stereoize dsv - %p \n", mHackerContext->mSetDepthStencilView);
				mHackerContext->mSetDepthStencilView->deferred_stereoize(mHackerContext);
				if (mHackerContext->mSetDepthStencilView->mHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Duplication)
					mHackerContext->render_target_arrays = false;
			}
			if (mHackerContext->mono_rtvs_bound)
			{
				LogDebug("  deferred stereoize rtvs \n");
				for (UINT i = 0; i < mHackerContext->num_rtvs; i++) {
					HackerRenderTargetView* render_target = mHackerContext->render_targets[i];
					if (render_target && render_target->mHackerResource && render_target->mHackerResource->stereoAllowed && !render_target->mHackerResource->is_stereo())
					{
						mHackerContext->mono_rtvs_bound--;
						LogDebug("  deferred stereoize rtv - %p \n", render_target);
						render_target->deferred_stereoize(mHackerContext);
						if (render_target->mHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Duplication) {
							mHackerContext->render_targets_right[i] = render_target->get_right();
							mHackerContext->render_target_arrays = false;
						}
						else
							mHackerContext->render_targets_right[i] = render_target->mRightWindow;
						mHackerContext->stereo_rt_bound = true;
					}
				}
				//mono_rt_bound = false;
			}
			if (call_info->mono_uav_outputs)
			{
				LogDebug("  deferred stereoize uavs \n");
				for (UINT i = 0; i < mHackerContext->num_uavs; i++) {
					HackerUnorderedAccessView* uav = mHackerContext->unordered_access_views[i];
					if (uav && uav->mHackerResource && uav->mHackerResource->stereoAllowed && !uav->mHackerResource->is_stereo() && (mHackerContext->mMonoUAVWriteAccess[i] & (int)UAVAccess::Write)) {
						LogDebug("  deferred stereoize uav - %p \n", uav);
						uav->deferred_stereoize(mHackerContext);
						mHackerContext->mono_uavs_bound--;
						call_info->mono_uav_outputs--;
						call_info->stereo_uav_outputs = true;
						mHackerContext->unordered_access_views_right[i] = uav->get_right();
						mHackerContext->render_target_arrays = false;
						mHackerContext->stereo_uav_bound = true;
					}
					mHackerContext->mMonoUAVWriteAccess[i] = 0;
				}
			}
		}
		else if (call_info->mono_read_write_uavs && (((call_info->stereo_uav_outputs || mHackerContext->stereo_rt_bound) && !mHackerContext->mSetDepthStencilView) || (mHackerContext->mSetDepthStencilView && mHackerContext->mSetDepthStencilView->is_stereo())))
		{
			LogDebug("  deferred stereoize uavs \n");
			for (UINT i = 0; i < mHackerContext->num_uavs; i++) {
				HackerUnorderedAccessView* uav = mHackerContext->unordered_access_views[i];
				if (uav && uav->mHackerResource && uav->mHackerResource->stereoAllowed && !uav->mHackerResource->is_stereo() && ((mHackerContext->mMonoUAVWriteAccess[i] & (UAVAccess::Read | UAVAccess::Write)) == (UAVAccess::Read | UAVAccess::Write))) {
					LogDebug("  deferred stereoize uav - %p \n", uav);
					uav->deferred_stereoize(mHackerContext);
					mHackerContext->mono_uavs_bound--;
					call_info->mono_uav_outputs--;
					call_info->stereo_uav_outputs = true;
					mHackerContext->unordered_access_views_right[i] = uav->get_right();
					mHackerContext->render_target_arrays = false;
					mHackerContext->stereo_uav_bound = true;
				}
				mHackerContext->mMonoUAVWriteAccess[i] = 0;
			}
		}
		else if (call_info->mono_uav_outputs)
		{
			for (UINT i = 0; i < mHackerContext->num_uavs; i++)
				mHackerContext->mMonoUAVWriteAccess[i] = 0;
		}
	}
	else if (call_info->mono_uav_outputs)
	{
		for (UINT i = 0; i < mHackerContext->num_uavs; i++)
			mHackerContext->mMonoUAVWriteAccess[i] = 0;
	}
	if (((call_info->stereo_uav_outputs || mHackerContext->stereo_rt_bound) && !mHackerContext->mSetDepthStencilView) || (mHackerContext->mSetDepthStencilView && mHackerContext->mSetDepthStencilView->is_stereo())) {
		//something stereo, duplicate draw
		call_info->duplicate = true;
		LogDebug("duplicate draw \n");
		for (UINT i = 0; i < mHackerContext->mNumCurrentEyeSwitch; i++)
			(*(mHackerContext->mCurrentEyeSwitch[i])) = call_info->other_eye;
		if (!call_info->mono_uav_outputs && !mHackerContext->mono_rtvs_bound && mHackerContext->mSetDepthStencilView && (G->gApplyTransformWithStereoDSVOnly || (mHackerContext->stereo_rt_bound || call_info->stereo_uav_outputs)))
		{
			//a depth buffer and everything stereo, enable transform
			LogDebug("transform applied \n");
			mHackerContext->transform_applied = true;
		}
		else // duplicating draw, but some mono outputs or no depth buffer, disable transform
		{
			LogDebug("transform disabled, mono_uav_outputs - %i, mHackerContext->mono_rtvs_bound - %i, mHackerContext->mSetDepthStencilView - %i,  mHackerContext->mSetDepthStencilView->is_stereo() - %i \n", call_info->mono_uav_outputs, mHackerContext->mono_rtvs_bound, mHackerContext->mSetDepthStencilView, mHackerContext->mSetDepthStencilView ? mHackerContext->mSetDepthStencilView->is_stereo() : -1);
			mHackerContext->transform_applied = false;
		}
	}
	else {
		LogDebug("single draw \n");
		for (UINT i = 0; i < mHackerContext->mNumOtherEyeSwitch; i++)
			(*(mHackerContext->mOtherEyeSwitch[i])) = mHackerContext->draw_eye;
		mHackerContext->transform_applied = false;
	}
}
//void HackerContextDirectModeProxy::DMBeforeDraw(DrawContext* data)
//{
//	ShadersBeforeDraw(&data->call_info);
//	RenderTargetsBeforeDraw(data);
//}
//void HackerContextDirectModeProxy::mHackerContext->StateCleared()
//{
//	mHackerContext->mSetDepthStencilView = nullptr;
//
//	mHackerContext->mSetVertexShader = nullptr;
//	mHackerContext->mSetPixelShader = nullptr;
//	mHackerContext->mSetHullShader = nullptr;
//	mHackerContext->mSetGeometryShader = nullptr;
//	mHackerContext->mSetComputeShader = nullptr;
//	mHackerContext->mSetDomainShader = nullptr;
//	
//	mHackerContext->defer_BindStereoVertex = true;
//	mHackerContext->defer_BindStereoPixel = true;
//	mHackerContext->defer_BindStereoHull = true;
//	mHackerContext->defer_BindStereoGeometry = true;
//	mHackerContext->defer_BindStereoDomain = true;
//	mHackerContext->defer_BindStereoCompute = true;
//
//	mHackerContext->draw_eye = Eye::Left;
//	mHackerContext->dispatch_eye = Eye::Left;
//
//	mHackerContext->vsBoundPerEyeBuffer = nullptr;
//	mHackerContext->psBoundPerEyeBuffer = nullptr;
//	mHackerContext->gsBoundPerEyeBuffer = nullptr;
//	mHackerContext->hsBoundPerEyeBuffer = nullptr;
//	mHackerContext->dsBoundPerEyeBuffer = nullptr;
//	mHackerContext->csBoundPerEyeBuffer = nullptr;
//	mHackerContext->transform_applied = false;
//	mHackerContext->mHackerRasterizerState = nullptr;
//	mHackerContext->stereo_render_target_duplication = false;
//	for (UINT i = 0; i < D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT; i++) {
//		std::pair<HackerShaderResourceView*, Eye> *pSRV = &mHackerContext->vs_shader_resources[i];
//		//if (pSRV->first) {
//			//pSRV->first->Unbound();
//			pSRV->first = nullptr;
//		//}
//	}
//	for (UINT i = 0; i < D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT; i++) {
//		std::pair<HackerShaderResourceView*, Eye> *pSRV = &mHackerContext->ps_shader_resources[i];
//		//if (pSRV->first) {
//			//pSRV->first->Unbound();
//			pSRV->first = nullptr;
//		//}
//	}
//	for (UINT i = 0; i < D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT; i++) {
//		std::pair<HackerShaderResourceView*, Eye> *pSRV = &mHackerContext->hs_shader_resources[i];
//		//if (pSRV->first) {
//			//pSRV->first->Unbound();
//			pSRV->first = nullptr;
//		//}
//	}
//	for (UINT i = 0; i < D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT; i++) {
//		std::pair<HackerShaderResourceView*, Eye> *pSRV = &mHackerContext->gs_shader_resources[i];
//		//if (pSRV->first) {
//			//pSRV->first->Unbound();
//			pSRV->first = nullptr;
//		//}
//	}
//	for (UINT i = 0; i < D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT; i++) {
//		std::pair<HackerShaderResourceView*, Eye> *pSRV = &mHackerContext->ds_shader_resources[i];
//		//if (pSRV->first) {
//			//pSRV->first->Unbound();
//			pSRV->first = nullptr;
//		//}
//	}
//	for (UINT i = 0; i < D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT; i++) {
//		std::pair<HackerShaderResourceView*, Eye> *pSRV = &mHackerContext->cs_shader_resources[i];
//		//if (pSRV->first) {
//			//pSRV->first->Unbound();
//			pSRV->first = nullptr;
//		//}
//	}
//
//	for (UINT i = 0; i < D3D11_PS_CS_UAV_REGISTER_COUNT; i++) {
//		std::pair<HackerUnorderedAccessView*, ID3D11UnorderedAccessView*>* pUAV = &mHackerContext->cs_unordered_access_views[i];
//		//if (pSRV->first) {
//			//pSRV->first->Unbound();
//		pUAV->first = nullptr;
//		//}
//	}
//
//	mHackerContext->stereo_rt_bound = false;
//	mHackerContext->stereo_uav_bound = false;
//	mHackerContext->mono_rtvs_bound = 0;
//	mHackerContext->mono_uavs_bound = 0;
//
//	mHackerContext->num_rtvs = 0;
//	mHackerContext->num_uavs = 0;
//}
template<void(__stdcall ID3D11DeviceContext::* OrigSetShaderResources)(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView * const *ppShaderResourceViews)>
void HackerContextDirectModeProxy::SwitchShaderResources(DrawCallInfoDM * call_info, HackerShader * pShader, std::vector<std::pair<HackerShaderResourceView*, Eye>>* pshader_resources, std::vector<SwitchSRVsBatch> *pswitch_after_draw, UINT *pNumBatches, Eye eye)
{
	mHackerContext->switch_before_draw.startSlot = 0;
	mHackerContext->switch_before_draw.numViews = 0;
	int last_emplaced_reg = -2;

	UINT reg = 0;
	UINT i;
	int oe_last_emplaced_reg = -2;
	SwitchSRVsBatch *pCurrentBatch = nullptr;
	*pNumBatches = 0;

	for (i = 0; i < pShader->mBoundTextures.size(); i++) {
		reg = pShader->mBoundTextures[i];
		if (last_emplaced_reg + 1 != reg)
		{
			if (mHackerContext->switch_before_draw.numViews) {
				(mOrigContext1->*OrigSetShaderResources)(mHackerContext->switch_before_draw.startSlot, mHackerContext->switch_before_draw.numViews, mHackerContext->switch_before_draw.srvs.data());
				mHackerContext->switch_before_draw.numViews = 0;
			}
			last_emplaced_reg = -2;
		}
		if (oe_last_emplaced_reg + 1 != reg)
		{
			pCurrentBatch = nullptr;
			oe_last_emplaced_reg = -2;
		}
		std::pair<HackerShaderResourceView*, Eye> *pshaderResource = &(*pshader_resources)[reg];
//		if (G->dm_hud_detection > 0 && pshaderResource->first) {
//			//if (pshaderResource->first->hud_render_target)
//			//	call_info->hud_render_target = true;
//			//if (pshaderResource->first->hud_aspect_ratio)
//			//	call_info->hud_aspect_ratio = true;
//			if (pshaderResource->first && pshaderResource->first->mHackerResource && pshaderResource->first->mHackerResource->wrappedTex2D)
//			{
//				mHackerContext->hudInputs[mHackerContext->hudInputCount] = pshaderResource->first->mHackerResource->wrappedTex2D;
//				mHackerContext->hudInputCount++;
//			}
//
////			if (pshaderResource->first->hud_render_target_only)
//			//	call_info->hud_render_target_only = true;
//		//	if (pshaderResource->first->hud_aspect_ratio_only)
//				//call_info->hud_aspect_ratio_only = true;
//		}
		if (pshaderResource->first && pshaderResource->first->is_stereo())
		{
			if (G->dm_hud_detection > 0 && mHackerContext->mSetVertexShader && mHackerContext->mSetVertexShader->mHudShader)
			{
				//if (pshaderResource->first->mHackerResource->wrappedTex2D && pshaderResource->first->mHackerResource->wrappedTex2D->containsHud)
				//	call_info->possibly_hud = false;
				//else 
				if (!pshaderResource->first->mHackerResource->dm_game_3dvision_fix_stereo_sig)
				{
					if (G->dm_hud_detection == 2)
					{
						if (find(pShader->mBoundTexturesOrig.begin(), pShader->mBoundTexturesOrig.end(), reg) != pShader->mBoundTexturesOrig.end())
							call_info->possibly_hud = false;
					}
					else
						call_info->possibly_hud = false;
				}
			}
			if (pshaderResource->second != eye)
			{
				if (mHackerContext->switch_before_draw.numViews == 0)
					mHackerContext->switch_before_draw.startSlot = reg;
				mHackerContext->switch_before_draw.srvs[mHackerContext->switch_before_draw.numViews] = pshaderResource->first->get(eye);
				mHackerContext->mOtherEyeSwitch[mHackerContext->mNumOtherEyeSwitch] = &pshaderResource->second;
				mHackerContext->mNumOtherEyeSwitch++;
				//mHackerContext->switch_before_draw.wrapperEyes[mHackerContext->switch_before_draw.numViews] = &pshaderResource->second;
				mHackerContext->switch_before_draw.numViews++;

				last_emplaced_reg = reg;
			}
			else {
				mHackerContext->mCurrentEyeSwitch[mHackerContext->mNumCurrentEyeSwitch] = &pshaderResource->second;
				mHackerContext->mNumCurrentEyeSwitch++;
				//pshaderResource->second = call_info->other_eye;
				if (mHackerContext->switch_before_draw.numViews) 
				{
					(mOrigContext1->*OrigSetShaderResources)(mHackerContext->switch_before_draw.startSlot, mHackerContext->switch_before_draw.numViews, mHackerContext->switch_before_draw.srvs.data());
					mHackerContext->switch_before_draw.numViews = 0;
				}

				last_emplaced_reg = -2;
			}

			if (!pCurrentBatch) {
				pCurrentBatch = &(*pswitch_after_draw)[*pNumBatches];
				(*pNumBatches)++;
				pCurrentBatch->startSlot = reg;
				pCurrentBatch->numViews = 0;
			}
			pCurrentBatch->srvs[pCurrentBatch->numViews] = pshaderResource->first->get(call_info->other_eye);
			pCurrentBatch->numViews++;

			oe_last_emplaced_reg = reg;
		}
		else {
			if (mHackerContext->switch_before_draw.numViews)
			{
				(mOrigContext1->*OrigSetShaderResources)(mHackerContext->switch_before_draw.startSlot, mHackerContext->switch_before_draw.numViews, mHackerContext->switch_before_draw.srvs.data());
				mHackerContext->switch_before_draw.numViews = 0;
			}
			last_emplaced_reg = -2;

			pCurrentBatch = nullptr;
			oe_last_emplaced_reg = -2;
		}
	}
	if (mHackerContext->switch_before_draw.numViews)
		(mOrigContext1->*OrigSetShaderResources)(mHackerContext->switch_before_draw.startSlot, mHackerContext->switch_before_draw.numViews, mHackerContext->switch_before_draw.srvs.data());
}
void HackerContextDirectModeProxy::SwitchSRVsBeforeDispatch(DispatchCallInfoDM* call_info)
{
	mHackerContext->switch_before_draw.startSlot = 0;
	mHackerContext->switch_before_draw.numViews = 0;
	int last_emplaced_reg = -2;
	UINT i;
	mHackerContext->NumBatchesCS = 0;

	for (i = 0; i < mHackerContext->mNumStereoSRVsCS; i++) {
		std::pair<UINT, std::pair<HackerShaderResourceView*, Eye>*>* pStereoSRV = &mHackerContext->mStereoSRVsCS[i];
		if (last_emplaced_reg + 1 != pStereoSRV->first)
		{
			if (mHackerContext->switch_before_draw.numViews) {
				mOrigContext1->CSSetShaderResources(mHackerContext->switch_before_draw.startSlot, mHackerContext->switch_before_draw.numViews, mHackerContext->switch_before_draw.srvs.data());
				mHackerContext->switch_before_draw.numViews = 0;
			}
			last_emplaced_reg = -2;
		}
		if (pStereoSRV->second->second != mHackerContext->dispatch_eye)
		{
			if (mHackerContext->switch_before_draw.numViews == 0)
				mHackerContext->switch_before_draw.startSlot = pStereoSRV->first;
			mHackerContext->switch_before_draw.srvs[mHackerContext->switch_before_draw.numViews] = pStereoSRV->second->first->get(mHackerContext->dispatch_eye);
			mHackerContext->switch_before_draw.numViews++;
			last_emplaced_reg = pStereoSRV->first;
			pStereoSRV->second->second = mHackerContext->dispatch_eye;
		}
		else {
			if (mHackerContext->switch_before_draw.numViews)
			{
				mOrigContext1->CSSetShaderResources(mHackerContext->switch_before_draw.startSlot, mHackerContext->switch_before_draw.numViews, mHackerContext->switch_before_draw.srvs.data());
				mHackerContext->switch_before_draw.numViews = 0;
			}
			last_emplaced_reg = -2;
		}
	}
	if (mHackerContext->switch_before_draw.numViews)
		mOrigContext1->CSSetShaderResources(mHackerContext->switch_before_draw.startSlot, mHackerContext->switch_before_draw.numViews, mHackerContext->switch_before_draw.srvs.data());
}
void HackerContextDirectModeProxy::SwitchSRVsBeforeDispatchDuplicate(DispatchCallInfoDM* call_info)
{
	mHackerContext->switch_before_draw.startSlot = 0;
	mHackerContext->switch_before_draw.numViews = 0;
	int last_emplaced_reg = -2;
	UINT i;
	int oe_last_emplaced_reg = -2;
	SwitchSRVsBatch* pCurrentBatch = nullptr;
	mHackerContext->NumBatchesCS = 0;

	for (i = 0; i < mHackerContext->mNumStereoSRVsCS; i++) {
		std::pair<UINT, std::pair<HackerShaderResourceView*, Eye>*>* pStereoSRV = &mHackerContext->mStereoSRVsCS[i];
		if (last_emplaced_reg + 1 != pStereoSRV->first)
		{
			if (mHackerContext->switch_before_draw.numViews) {
				mOrigContext1->CSSetShaderResources(mHackerContext->switch_before_draw.startSlot, mHackerContext->switch_before_draw.numViews, mHackerContext->switch_before_draw.srvs.data());
				mHackerContext->switch_before_draw.numViews = 0;
			}
			last_emplaced_reg = -2;
		}
		if (oe_last_emplaced_reg + 1 != pStereoSRV->first)
		{
			pCurrentBatch = nullptr;
			oe_last_emplaced_reg = -2;
		}
		if (pStereoSRV->second->second != mHackerContext->dispatch_eye)
		{
			if (mHackerContext->switch_before_draw.numViews == 0)
				mHackerContext->switch_before_draw.startSlot = pStereoSRV->first;
			mHackerContext->switch_before_draw.srvs[mHackerContext->switch_before_draw.numViews] = pStereoSRV->second->first->get(mHackerContext->dispatch_eye);
			mHackerContext->switch_before_draw.numViews++;
			last_emplaced_reg = pStereoSRV->first;

			if (!pCurrentBatch) {
				pCurrentBatch = &mHackerContext->switch_after_draw_cs[mHackerContext->NumBatchesCS];
				mHackerContext->NumBatchesCS++;
				pCurrentBatch->startSlot = pStereoSRV->first;
				pCurrentBatch->numViews = 0;
			}
			pCurrentBatch->srvs[pCurrentBatch->numViews] = pStereoSRV->second->first->get(call_info->other_eye);
			pCurrentBatch->numViews++;
			oe_last_emplaced_reg = pStereoSRV->first;
		}
		else
		{
			if (mHackerContext->switch_before_draw.numViews)
			{
				mOrigContext1->CSSetShaderResources(mHackerContext->switch_before_draw.startSlot, mHackerContext->switch_before_draw.numViews, mHackerContext->switch_before_draw.srvs.data());
				mHackerContext->switch_before_draw.numViews = 0;
			}
			last_emplaced_reg = -2;

			if (!pCurrentBatch) {
				pCurrentBatch = &mHackerContext->switch_after_draw_cs[mHackerContext->NumBatchesCS];
				mHackerContext->NumBatchesCS++;
				pCurrentBatch->startSlot = pStereoSRV->first;
				pCurrentBatch->numViews = 0;
			}
			pCurrentBatch->srvs[pCurrentBatch->numViews] = pStereoSRV->second->first->get(call_info->other_eye);
			pCurrentBatch->numViews++;
			oe_last_emplaced_reg = pStereoSRV->first;

			pStereoSRV->second->second = call_info->other_eye;
		}
	}
	if (mHackerContext->switch_before_draw.numViews)
		mOrigContext1->CSSetShaderResources(mHackerContext->switch_before_draw.startSlot, mHackerContext->switch_before_draw.numViews, mHackerContext->switch_before_draw.srvs.data());
}
//template<class ID3D11Shader, class HackerShader, void(__stdcall ID3D11DeviceContext::* OrigGetShader)(ID3D11Shader** ppShader, ID3D11ClassInstance** ppClassInstances, UINT* pNumClassInstances)>
//void HackerContextDirectModeProxy::GetRasterShader(ID3D11Shader** ppShader, ID3D11ClassInstance** ppClassInstances,
//	UINT* pNumClassInstances, HackerShader* pHackerShader, std::vector<ID3D11ClassInstance*>* pSetClassInstances, UINT NumInstances)
//{
//	if (pHackerShader && !pHackerShader->mShaderFix && pHackerShader->mVPosReg >= 0)
//		GetShader<ID3D11Shader, HackerShader, OrigGetShader>(ppShader, ppClassInstances, pNumClassInstances, pHackerShader, pSetClassInstances, NumInstances);
//	else
//		GetShader<ID3D11Shader, HackerShader, OrigGetShader>(ppShader, ppClassInstances, pNumClassInstances, pHackerShader);
//}
//template<class ID3D11Shader, class HackerShader, void(__stdcall ID3D11DeviceContext::* OrigGetShader)(ID3D11Shader **ppShader, ID3D11ClassInstance **ppClassInstances, UINT *pNumClassInstances)>
//void HackerContextDirectModeProxy::GetShader(ID3D11Shader **ppShader, ID3D11ClassInstance **ppClassInstances,
// UINT *pNumClassInstances, HackerShader *pHackerShader)
//{
//	ID3D11Shader *pShader;
//	(mOrigContext1->*OrigGetShader)(&pShader, ppClassInstances, pNumClassInstances);
//	if (ppShader)
//		*ppShader = reinterpret_cast<ID3D11Shader*>(pHackerShader);
//}
//template<class ID3D11Shader, class HackerShader, void(__stdcall ID3D11DeviceContext::* OrigGetShader)(ID3D11Shader** ppShader, ID3D11ClassInstance** ppClassInstances, UINT* pNumClassInstances)>
//void HackerContextDirectModeProxy::GetShader(ID3D11Shader** ppShader, ID3D11ClassInstance** ppClassInstances,
//	UINT* pNumClassInstances, HackerShader* pHackerShader, std::vector<ID3D11ClassInstance*>* pSetClassInstances, UINT NumInstances)
//{
//	if (ppShader) {
//		*ppShader = reinterpret_cast<ID3D11Shader*>(pHackerShader);
//		if (pHackerShader)
//			pHackerShader->mOrigShader->AddRef();
//	}
//	if (pNumClassInstances && ppClassInstances)
//	{
//		*pNumClassInstances = NumInstances;
//		for (UINT i = 0; i < NumInstances; i++)
//		{
//			ID3D11ClassInstance* pInst = (*pSetClassInstances)[i];
//			ppClassInstances[i] = pInst;
//			if (pInst)
//				pInst->AddRef();
//		}
//	}
//}
//template<class ID3D11Shader, class HackerShader, void(__stdcall ID3D11DeviceContext::* OrigGetShader)(ID3D11Shader** ppPixelShader, ID3D11ClassInstance** ppClassInstances, UINT* pNumClassInstances)>
//void HackerContextDirectModeProxy::GetHackerShader(ID3D11Shader** ppShader, ID3D11ClassInstance** ppClassInstances,
//	UINT* pNumClassInstances, HackerShader* pHackerShader, std::vector<ID3D11ClassInstance*>* pSetClassInstances, UINT NumInstances)
//{
//	if (ppShader) {
//		*ppShader = reinterpret_cast<ID3D11Shader*>(pHackerShader);
//		if (pHackerShader)
//			pHackerShader->mOrigShader->AddRef();
//	}
//	if (pNumClassInstances && ppClassInstances)
//	{
//		*pNumClassInstances = NumInstances;
//		for (UINT i = 0; i < NumInstances; i++)
//		{
//			ID3D11ClassInstance* pInst = (*pSetClassInstances)[i];
//			ppClassInstances[i] = pInst;
//			if (pInst)
//				pInst->AddRef();
//		}
//	}
//}
template<void(__stdcall ID3D11DeviceContext::* OrigSetShaderResources)(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView * const *ppShaderResourceViews)>
void HackerContextDirectModeProxy::SwitchShaderResources(std::vector<ID3D11ShaderResourceView*>* pStereoSRVs, std::vector<UINT> *pStereoSRVsStartSlots, std::vector<UINT> *pStereoSRVsNum)//Eye eye, std::unordered_map<UINT, std::vector<ID3D11ShaderResourceView*>> * pother_eye_shader_resources)//ShaderResources * pother_eye_shader_resources)
{
	for (UINT i = 0; i < pStereoSRVsNum->size(); i++)
	{
		UINT num = (*pStereoSRVsNum)[i];
		if (num == 0)
			break;
		UINT startSlot = (*pStereoSRVsStartSlots)[i];
		(mOrigContext1->*OrigSetShaderResources)(startSlot, num, pStereoSRVs->data() + startSlot);
	}
}
//template<class ID3D11Shader, HRESULT(__stdcall ID3D11Device::* CreateShader)(const void *pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage *pClassLinkage, ID3D11Shader **ppShader)>
//ID3D11Shader * HackerContextDirectModeProxy::ShaderReplacementRegEx(HackerShader * shader)
//{
////	ID3D11Shader *orig_shader = NULL, *patched_shader = NULL;
//	ID3D11Shader *patched_shader = NULL;
//	//ID3D11ClassInstance *class_instances[256];
//	////ShaderReloadMap::iterator orig_info_i;
//	////OriginalShaderInfo *orig_info = NULL;
//	//UINT num_instances = 0;
//	string asm_text;
//	bool patch_regex = false;
//	HRESULT hr;
//	//unsigned i;
//	wstring tagline(L"//");
//	vector<::byte> patched_bytecode;
//	vector<char> asm_vector;
//	bool all_dm = true;
//
//	EnterCriticalSectionPretty(&G->mCriticalSection);
//
//	//if (shader->mHash == 0x0577672c7d940424)
//	//{
//	//	LogDebug("blah /n");
//	//}
//	//// Faster than catching an out_of_range exception from .at():
//	//orig_info_i = lookup_reloaded_shader(shader);
//	//if (orig_info_i == G->mReloadedShaders.end())
//	//	goto out_drop;
//	//orig_info = &orig_info_i->second;
//	ShaderByteCode bytecodeOut;
//
//	if (!shader->deferred_replacement_candidate || shader->deferred_replacement_processed)
//		goto out_drop;
//
//	// Remember that we have analysed this one so we don't check it again
//	// (until config reload) regardless of whether we patch it or not:
//	shader->deferred_replacement_processed = true;
//
//	const void* bytecode = nullptr;
//	SIZE_T bytecode_size = 0;
//
//
//	switch (load_shader_regex_cache(shader, shader->mShaderType.c_str(), &patched_bytecode, &tagline, G->gForceStereo == 2 ? G->SHADER_CACHE_PATH_DM : G->SHADER_CACHE_PATH)) {
//	case ShaderRegexCache::NO_MATCH:
//		LogInfo("%S %016I64x has cached ShaderRegex miss\n", shader->mShaderType.c_str(), shader->mHash);
//		goto out_drop;
//	case ShaderRegexCache::MATCH:
//		LogInfo("Loaded %S %016I64x command list from ShaderRegex cache\n", shader->mShaderType.c_str(), shader->mHash);
//		goto out_drop;
//	case ShaderRegexCache::PATCH:
//		LogInfo("Loaded %S %016I64x bytecode from ShaderRegex cache\n", shader->mShaderType.c_str(), shader->mHash);
//		bytecode = patched_bytecode.data();
//		bytecode_size = patched_bytecode.size();
//		break;
//	case ShaderRegexCache::NO_CACHE:
//		LogInfo("Performing deferred shader analysis on %S %016I64x...\n", shader->mShaderType.c_str(), shader->mHash);
//
//		ID3DBlob *byteCode = nullptr;
//		if (G->gForceStereo == 2 && shader->dm_pre_patched_bytecode)
//			byteCode = shader->dm_pre_patched_bytecode;
//		else
//			byteCode = shader->byteCode;
//
//		asm_text = BinaryToAsmText(byteCode->GetBufferPointer(),
//			byteCode->GetBufferSize(),
//			G->patch_cb_offsets,
//			G->disassemble_undecipherable_custom_data);
//		if (asm_text.empty())
//			goto out_drop;
//
//		try {
//			patch_regex = apply_shader_regex_groups(&asm_text, shader->mShaderType.c_str(), &shader->shaderModel, shader, &tagline, G->gForceStereo == 2 ? G->SHADER_CACHE_PATH_DM : G->SHADER_CACHE_PATH, &all_dm);
//		}
//		catch (...) {
//			LogInfo("    *** Exception while patching shader\n");
//			goto out_drop;
//		}
//
//		if (!patch_regex) {
//			LogInfo("Patch did not apply\n");
//			goto out_drop;
//		}
//		LogInfo("Patch applied\n");
//		// No longer logging this since we can output to ShaderFixes
//		// via hunting if marking_actions = regex, or it could be
//		// disassembled from the regex cache with cmd_Decompiler
//		// LogInfo("Patched Shader:\n%s\n", asm_text.c_str());
//
//		asm_vector.assign(asm_text.begin(), asm_text.end());
//
//		try {
//			vector<AssemblerParseError> parse_errors;
//			hr = AssembleFluganWithSignatureParsing(&asm_vector, &patched_bytecode, &parse_errors);
//			if (FAILED(hr)) {
//				LogInfo("    *** Assembling patched shader failed\n");
//				goto out_drop;
//			}
//			// Parse errors are currently being treated as non-fatal on
//			// creation time replacement and ShaderRegex for backwards
//			// compatibility (live shader reload is fatal).
//			for (auto &parse_error : parse_errors)
//				LogOverlay(LOG_NOTICE, "%016I64x-%S %S: %s\n",
//					shader->mHash, shader->mShaderType.c_str(), tagline.c_str(), parse_error.what());
//		}
//		catch (const exception &e) {
//			LogOverlay(LOG_WARNING, "Error assembling ShaderRegex patched %016I64x-%S\n%S\n%s\n",
//				shader->mHash, shader->mShaderType.c_str(), tagline.c_str(), e.what());
//			goto out_drop;
//		}
//
//		bytecode = patched_bytecode.data();
//		bytecode_size = patched_bytecode.size();
//		SIZE_T bytecodeSize;
//		if (G->gForceStereo == 2)// && (!all_dm))// || mHackerContext->GetHackerDevice()->VPAndRTArrayIndexFromAnyShaderFeedingRasterizer))
//		{
//			if (shader->PostShaderRegexDMPatching(all_dm, &patched_bytecode, &bytecodeOut, &bytecodeSize))
//			{
//				bytecode = bytecodeOut.data();
//				bytecode_size = bytecodeSize;
//			}
//			/*if (!all_dm)
//			{
//				if (PatchD3D11ShaderReplacementDirectMode(patched_bytecode.data(), patched_bytecode.size(), G->StereoParamsReg, &bytecodeOut, &bytecodeSize, shader->shaderType.c_str(), VPAndRTArrayIndexFromAnyShaderFeedingRasterizer, nullptr))
//				{
//					bytecode = bytecodeOut.data();
//					bytecode_size = bytecodeSize;
//				}
//			}
//			else {
//				if (PatchD3D11ShaderReplacementDirectMode(patched_bytecode.data(), patched_bytecode.size(), &bytecodeOut, &bytecodeSize, shader->shaderType.c_str(), nullptr))
//				{
//					bytecode = bytecodeOut.data();
//					bytecode_size = bytecodeSize;
//				}
//			}*/
//			save_shader_regex_cache_bin(shader->mHash, shader->mShaderType.c_str(), bytecode, bytecode_size, G->SHADER_CACHE_PATH_DM);
//		}
//		else
//			save_shader_regex_cache_bin(shader->mHash, shader->mShaderType.c_str(), bytecode, bytecode_size, G->SHADER_CACHE_PATH);
//	}
//
//	hr = (mOrigDevice1->*CreateShader)(bytecode, bytecode_size,
//		shader->linkage, &patched_shader);
//	//	CleanupShaderMaps(patched_shader);
//	if (FAILED(hr)) {
//		LogInfo("    *** Creating replacement shader failed\n");
//		goto out_drop;
//	}
//
//
//	//ID3DBlob* pBlob;
//	//D3DCreateBlob(bytecode_size, &pBlob);
//	//memcpy(pBlob->GetBufferPointer(), bytecode, pBlob->GetBufferSize());
//	//wchar_t fileName[MAX_PATH];
//	//swprintf_s(fileName, MAX_PATH, L"%016llx-%ls.txt", shader->mHash, L"ps");
//	//mHackerContext->GetHackerDevice()->DMWritePatchFailure(pBlob, fileName);
//
//	shader->mShaderFix = true;
////	shader->mScissorRectShaderPermitted = false;
//
//	// Update replacement map so we don't have to repeat this process.
//	// Not updating the bytecode in the replaced shader map - we do that
//	// elsewhere, but I think that is a bug. Need to untangle that first.
//	if (shader->replacement)
//		shader->replacement->Release();
//	else
//		mHackerContext->GetHackerDevice()->migotoResourceCount++;
//	shader->replacement = patched_shader;
//	shader->infoText = tagline;
//
//	// Now that we've finished updating our data structures we can drop the
//	// critical section before calling into DirectX to bind the replacement
//	// shader. This was necessary to avoid a deadlock with the resource
//	// release tracker, but that now uses a different lock.
//	LeaveCriticalSection(&G->mCriticalSection);
//
//	// And bind the replaced shader in time for this draw call:
//	// VSBUGWORKAROUND: VS2013 toolchain has a bug that mistakes a member
//	// pointer called "SetShader" for the SetShader we have in
//	// HackerContextDirectModeProxy, even though the member pointer we were passed very
//	// clearly points to a member function of ID3D11DeviceContext. VS2015
//	// toolchain does not suffer from this bug.
//	/*(mOrigContext1->*GetShaderVS2013BUGWORKAROUND)(&orig_shader, class_instances, &num_instances);
//	(mOrigContext1->*SetShaderVS2013BUGWORKAROUND)(patched_shader, class_instances, num_instances);
//	if (orig_shader)
//		orig_shader->Release();
//	for (i = 0; i < num_instances; i++) {
//		if (class_instances[i])
//			class_instances[i]->Release();
//	}*/
//	return patched_shader;
//
//out_drop:
//	LeaveCriticalSection(&G->mCriticalSection);
//	return nullptr;
//}
void HackerContextDirectModeProxy::ShaderUAVsBeforeDraw(DrawCallInfoDM* call_info, HackerShader* pShader)
{
	for (UINT i = 0; i < pShader->mUAVs.size(); i++)
	{
		std::pair<UINT, UAVAccess>* pUAV = &pShader->mUAVs[i];
		UINT relativeOffset = pUAV->first - mHackerContext->uav_start_slot;
		HackerUnorderedAccessView* pHackerUAV = mHackerContext->unordered_access_views[relativeOffset];
		if (!pHackerUAV)
			continue;
		if (pHackerUAV->is_stereo())
		{
			if (pUAV->second & UAVAccess::Write)
				call_info->stereo_uav_outputs = true;
			if (pUAV->second & UAVAccess::Read)
				call_info->stereo_inputs = true;
		}
		else {
			if ((pUAV->second & UAVAccess::Read) && (pUAV->second & UAVAccess::Write))
			{
				call_info->mono_read_write_uavs = true;
				if (!pHackerUAV->mHackerResource || !pHackerUAV->mHackerResource->stereoAllowed)
					call_info->forced_mono_read_write_uavs = true;
				mHackerContext->unordered_access_views_right[relativeOffset] = mHackerContext->unordered_access_views_left[relativeOffset];
				call_info->mono_uav_outputs++;
				mHackerContext->mMonoUAVWriteAccess[relativeOffset] = (UAVAccess::Read | UAVAccess::Write);
			}else if (pUAV->second & UAVAccess::Read)
			{
				//mono uav read
				mHackerContext->unordered_access_views_right[relativeOffset] = mHackerContext->unordered_access_views_left[relativeOffset];
			}else if (pUAV->second & UAVAccess::Write)
			{
				call_info->mono_uav_outputs++;
				mHackerContext->mMonoUAVWriteAccess[relativeOffset] = (int)UAVAccess::Write;
			}
			
		}
	}
}
void HackerContextDirectModeProxy::VertexShaderBeforeDraw(DrawCallInfoDM* call_info)
{
	call_info->rasterShaderCount++;
	if (mHackerContext->mSetVertexShader->mBoundTextures.size() > 0)
	{
		call_info->resources_bound = true;
		SwitchShaderResources<&ID3D11DeviceContext::VSSetShaderResources>(call_info, mHackerContext->mSetVertexShader, &mHackerContext->vs_shader_resources, &mHackerContext->switch_after_draw_vs, &mHackerContext->NumBatchesVS, mHackerContext->draw_eye);
	}
	else
		mHackerContext->NumBatchesVS = 0;
	ShaderUAVsBeforeDraw(call_info, mHackerContext->mSetVertexShader);
	/*if (mHackerContext->mSetVertexShader->mVPosReg >= 0) {
		call_info->transformShader = mHackerContext->mSetVertexShader;
		mHackerContext->mSetVertexShader->BindBuffers(mHackerContext, call_info);
	}
	else if (mHackerContext->mSetVertexShader->mShaderFix)
		mHackerContext->mSetVertexShader->BindBuffers(mHackerContext, call_info);*/
}
void HackerContextDirectModeProxy::PixelShaderBeforeDraw(DrawCallInfoDM* call_info)
{
	if (mHackerContext->mSetPixelShader->mBoundTextures.size() > 0)
	{
		call_info->resources_bound = true;
		SwitchShaderResources<&ID3D11DeviceContext::PSSetShaderResources>(call_info, mHackerContext->mSetPixelShader, &mHackerContext->ps_shader_resources, &mHackerContext->switch_after_draw_ps, &mHackerContext->NumBatchesPS, mHackerContext->draw_eye);
	}
	else
		mHackerContext->NumBatchesPS = 0;
	ShaderUAVsBeforeDraw(call_info, mHackerContext->mSetPixelShader);

	//if (mHackerContext->mSetPixelShader->mShaderFix)
	//	mHackerContext->mSetPixelShader->BindBuffers(mHackerContext, call_info);
}
template<class ID3D11Shader, class HackerShader, void(__stdcall ID3D11DeviceContext::* OrigSetShaderResources)(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView* const* ppShaderResourceViews)>
static void RasterizerShaderBeforeDraw(HackerContextDirectModeProxy *context, DrawCallInfoDM* call_info, HackerShader* pShader, std::vector<std::pair<HackerShaderResourceView*, Eye>> *pShaderResources, std::vector<SwitchSRVsBatch> *pSwitchAfterDraw, UINT *pNumBatches)
{
	call_info->rasterShaderCount++;
	if (pShader->mBoundTextures.size() > 0)
	{
		call_info->resources_bound = true;
		context->SwitchShaderResources<OrigSetShaderResources>(call_info, pShader, pShaderResources, pSwitchAfterDraw, pNumBatches, context->mHackerContext->draw_eye);
	}
	else
		(*pNumBatches) = 0;
	context->ShaderUAVsBeforeDraw(call_info, pShader);
	//if (pShader->mVPosReg >= 0)
	//{
	//	if (!call_info->transformShader) {
	//		call_info->transformShader = pShader;
	//		pShader->BindBuffers(context, call_info);
	//		pShader->DeferredSetNonFixedShader(context->mHackerContext);
	//	}
	//	else {
	//		pShader->DeferredSetTransformShader(context->mHackerContext);
	//		if (pShader->mShaderFix)
	//			pShader->BindBuffers(context, call_info);
	//	}
	//}
	//else if (pShader->mShaderFix)
	//	pShader->BindBuffers(context, call_info);
}
template<class HackerShader>
static void RasterizerShaderAfterRenderTargets(HackerContextDirectMode* context, DrawCallInfoDM* call_info, HackerShader* pShader)
{
	/*if (pShader->mVPosReg >= 0)
	{
		if (!call_info->transformShader) {
			pShader->BindBuffers(context, call_info);
			call_info->transformShader = pShader;
			pShader->DeferredSetTransformShader(context);
		}
		else {
			if (pShader->mNonTransformShader)
				pShader->DeferredSetNonTransformShader(context);
			else {
				pShader->BindMonoBuffers(context, call_info);
				pShader->DeferredSetTransformShader(context);
			}
		}
	}*/
	if (pShader->mVPosReg >= 0)
	{
		if (!call_info->transformShader) {
			call_info->transformShader = pShader;
			pShader->BindBuffers(context, call_info);
			if (pShader->replacement)
				pShader->DeferredSetReplacementShader(context);
			else if (!pShader->mShaderFix)
				pShader->DeferredSetTransformShader(context);
		}
		else {
			if (pShader->replacement) {
				pShader->DeferredSetReplacementShader(context);
				pShader->BindMonoBuffers(context, call_info);
			}else if (pShader->mShaderFix)
				pShader->BindMonoBuffers(context, call_info);
			else
				pShader->DeferredSetNonTransformShader(context);

		}
	}
	else if (pShader->mShaderFix)
		pShader->BindBuffers(context, call_info);
}
void HackerContextDirectModeProxy::HullShaderBeforeDraw(DrawCallInfoDM* call_info)
{
	call_info->rasterShaderCount++;
	if (mHackerContext->mSetHullShader->mBoundTextures.size() > 0)
	{
		call_info->resources_bound = true;
		SwitchShaderResources<&ID3D11DeviceContext::HSSetShaderResources>(call_info, mHackerContext->mSetHullShader, &mHackerContext->hs_shader_resources, &mHackerContext->switch_after_draw_hs, &mHackerContext->NumBatchesHS, mHackerContext->draw_eye);
	}
	else
		mHackerContext->NumBatchesHS = 0;
	ShaderUAVsBeforeDraw(call_info, mHackerContext->mSetHullShader);
	//RasterizerShaderBeforeDraw<ID3D11HullShader, HackerHullShader, &ID3D11DeviceContext::HSSetShaderResources>(this, call_info, mHackerContext->mSetHullShader, &mHackerContext->hs_shader_resources, &mHackerContext->switch_after_draw_hs, &mHackerContext->NumBatchesHS);
}
void HackerContextDirectModeProxy::DomainShaderBeforeDraw(DrawCallInfoDM* call_info)
{
	RasterizerShaderBeforeDraw<ID3D11DomainShader, HackerDomainShader, &ID3D11DeviceContext::DSSetShaderResources>(this, call_info, mHackerContext->mSetDomainShader, &mHackerContext->ds_shader_resources, &mHackerContext->switch_after_draw_ds, &mHackerContext->NumBatchesDS);
}
void HackerContextDirectModeProxy::GeometryShaderBeforeDraw(DrawCallInfoDM* call_info)
{
	RasterizerShaderBeforeDraw<ID3D11GeometryShader, HackerGeometryShader, &ID3D11DeviceContext::GSSetShaderResources>(this, call_info, mHackerContext->mSetGeometryShader, &mHackerContext->gs_shader_resources, &mHackerContext->switch_after_draw_gs, &mHackerContext->NumBatchesGS);
}
void HackerContextDirectModeProxy::ShadersBeforeDraw(DrawCallInfoDM * call_info)
{
	mHackerContext->mNumCurrentEyeSwitch = 0;
	mHackerContext->mNumOtherEyeSwitch = 0;
	if (mHackerContext->mSetVertexShader != nullptr)
		VertexShaderBeforeDraw(call_info);
	else
		mHackerContext->NumBatchesVS = 0;
	if (mHackerContext->mSetPixelShader != nullptr)
		PixelShaderBeforeDraw(call_info);
	else
		mHackerContext->NumBatchesPS = 0;
	if (mHackerContext->mSetHullShader != nullptr)
		HullShaderBeforeDraw(call_info);
	else
		mHackerContext->NumBatchesHS = 0;
	if (mHackerContext->mSetDomainShader != nullptr)
		DomainShaderBeforeDraw(call_info);
	else
		mHackerContext->NumBatchesDS = 0;
	if (mHackerContext->mSetGeometryShader != nullptr)
		GeometryShaderBeforeDraw(call_info);
	else
		mHackerContext->NumBatchesGS = 0;
	call_info->stereo_inputs = (call_info->stereo_inputs || (call_info->mHackerBuffer && call_info->mHackerBuffer->rightResource) || mHackerContext->NumBatchesPS || mHackerContext->NumBatchesVS || mHackerContext->NumBatchesGS || mHackerContext->NumBatchesDS || mHackerContext->NumBatchesHS);
}
void HackerContextDirectModeProxy::VertexShaderAfterRenderTargets(DrawCallInfoDM* call_info)
{
	//if (mHackerContext->mSetVertexShader->mVPosReg >= 0) {
	//	call_info->transformShader = mHackerContext->mSetVertexShader;
	//	mHackerContext->mSetVertexShader->BindBuffers(mHackerContext, call_info);
	//}
	//else if (mHackerContext->mSetVertexShader->mShaderFix)
	//	mHackerContext->mSetVertexShader->BindBuffers(mHackerContext, call_info);

	RasterizerShaderAfterRenderTargets<HackerVertexShader>(mHackerContext, call_info, mHackerContext->mSetVertexShader);
}
void HackerContextDirectModeProxy::PixelShaderAfterRenderTargets(DrawCallInfoDM* call_info)
{
	if (mHackerContext->mSetPixelShader->mShaderFix)
		mHackerContext->mSetPixelShader->BindBuffers(mHackerContext, call_info);
}
void HackerContextDirectModeProxy::HullShaderAfterRenderTargets(DrawCallInfoDM* call_info)
{
	if (mHackerContext->mSetHullShader->mShaderFix)
		mHackerContext->mSetHullShader->BindBuffers(mHackerContext, call_info);
	//RasterizerShaderAfterRenderTargets<HackerHullShader>(mHackerContext, call_info, mHackerContext->mSetHullShader);
}
void HackerContextDirectModeProxy::DomainShaderAfterRenderTargets(DrawCallInfoDM* call_info)
{
	RasterizerShaderAfterRenderTargets<HackerDomainShader>(mHackerContext, call_info, mHackerContext->mSetDomainShader);
}
void HackerContextDirectModeProxy::GeometryShaderAfterRenderTargets(DrawCallInfoDM* call_info)
{
	//RasterizerShaderAfterRenderTargets<HackerGeometryShader>(mHackerContext, call_info, mHackerContext->mSetGeometryShader);
	if (mHackerContext->mSetGeometryShader->mVPosReg >= 0) {
		call_info->transformShader = mHackerContext->mSetGeometryShader;
		mHackerContext->mSetGeometryShader->BindBuffers(mHackerContext, call_info);
	}
	else if (mHackerContext->mSetGeometryShader->mShaderFix)
		mHackerContext->mSetGeometryShader->BindBuffers(mHackerContext, call_info);
}
void HackerContextDirectModeProxy::VertexShaderAfterRenderTargetsFixDisabled(DrawCallInfoDM* call_info)
{
	if (mHackerContext->mSetVertexShader->replacement && (mHackerContext->mSetVertexShader->mHudShader || mHackerContext->mSetVertexShader->mAutoScissorShader || mHackerContext->mSetVertexShader->mVPosReg >= 0))
		mHackerContext->mSetVertexShader->DeferredSetNonFixedShader(mHackerContext);
	RasterizerShaderAfterRenderTargets<HackerVertexShader>(mHackerContext, call_info, mHackerContext->mSetVertexShader);
}
void HackerContextDirectModeProxy::DomainShaderAfterRenderTargetsFixDisabled(DrawCallInfoDM* call_info)
{
	if (mHackerContext->mSetDomainShader->replacement && mHackerContext->mSetDomainShader->mVPosReg >= 0)
		mHackerContext->mSetDomainShader->DeferredSetNonFixedShader(mHackerContext);
	RasterizerShaderAfterRenderTargets<HackerDomainShader>(mHackerContext, call_info, mHackerContext->mSetDomainShader);
}
void HackerContextDirectModeProxy::ShadersAfterRenderTargets(DrawContextDM* call_info)
{
	//if (mHackerContext->mSetPixelShader != nullptr)
	//	PixelShaderAfterRenderTargets(call_info);
	//if (mHackerContext->mSetGeometryShader != nullptr)
	//	GeometryShaderAfterRenderTargets(call_info);
	//if (mHackerContext->mSetDomainShader != nullptr)
	//	DomainShaderAfterRenderTargets(call_info);
	//if (mHackerContext->mSetHullShader != nullptr)
	//	HullShaderAfterRenderTargets(call_info);
	//if (mHackerContext->mSetVertexShader != nullptr)
	//	VertexShaderAfterRenderTargets(call_info);
	if (mHackerContext->mSetPixelShader != nullptr)
		PixelShaderAfterRenderTargets(&call_info->call_info_dm);

	if (mHackerContext->mSetGeometryShader != nullptr)
		GeometryShaderAfterRenderTargets(&call_info->call_info_dm);

	if (mHackerContext->mSetDomainShader != nullptr)
		DomainShaderAfterRenderTargets(&call_info->call_info_dm);

	if (mHackerContext->mSetHullShader != nullptr)
		HullShaderAfterRenderTargets(&call_info->call_info_dm);

	if (mHackerContext->mSetVertexShader != nullptr)
	{
		if (mHackerContext->mSetVertexShader->mHudShader)
		{
			int ret = mHackerContext->ShouldSetVSHudShader(call_info);
			if (ret == 1) {
				mHackerContext->mSetVertexShader->DeferredSetHudShader(mHackerContext);
				//mOrigContext1->PSSetShader(mHackerContext->mSetPixelShader->mNonFixedShader, nullptr, 0);
				mHackerContext->mSetVertexShader->BindBuffers(mHackerContext, &call_info->call_info_dm);
				if (mHackerContext->mSetVertexShader->mVPosReg >= 0 && !call_info->call_info_dm.transformShader)
					call_info->call_info_dm.transformShader = mHackerContext->mSetVertexShader;
			}
			//else if (ret == -1)
			//{
			//	mHackerContext->mSetVertexShader->DeferredSetTransformShader(mHackerContext);
			//	//mOrigContext1->PSSetShader(mHackerContext->mSetPixelShader->mNonFixedShader, nullptr, 0);
			//	//mHackerContext->mSetPixelShader->DeferredSetAutoScissorShader(mHackerContext);
			//	mHackerContext->mSetVertexShader->BindBuffers(mHackerContext, &call_info->call_info_dm);
			//	if (mHackerContext->mSetVertexShader->mVPosReg >= 0) {
			//		if (!call_info->call_info_dm.transformShader) {
			//			call_info->call_info_dm.transformShader = mHackerContext->mSetVertexShader;
			//		}
			//	}
			//}
			else if (mHackerContext->mSetVertexShader->mShaderFix)
			{
				if (mHackerContext->defer_BindStereoVertex)
				{
					mHackerContext->defer_BindStereoVertex = false;
					mHackerContext->mSetVertexShader->BindStereoResourcesForShaderFix(mOrigContext1);
				}
				if (mHackerContext->mSetRealShaderVS != mHackerContext->mSetVertexShader->mOrigShader) {
					mHackerContext->mSetRealShaderVS = mHackerContext->mSetVertexShader->mOrigShader;
					mOrigContext1->VSSetShader(mHackerContext->mSetVertexShader->mOrigShader, mHackerContext->mSetVertexClassInstances.data(), mHackerContext->mNumClassInstancesVS);
				}
				VertexShaderAfterRenderTargets(&call_info->call_info_dm);
			}
			else if (mHackerContext->mSetVertexShader->replacement)
			{
				VertexShaderAfterRenderTargets(&call_info->call_info_dm);
			}
			else if (mHackerContext->mSetVertexShader->mVPosReg >= 0) {
				if (!call_info->call_info_dm.transformShader) {
					call_info->call_info_dm.transformShader = mHackerContext->mSetVertexShader;
					mHackerContext->mSetVertexShader->DeferredSetTransformShader(mHackerContext);
					mHackerContext->mSetVertexShader->BindBuffers(mHackerContext, &call_info->call_info_dm);
				}
				else
					mHackerContext->mSetVertexShader->DeferredSetNonTransformShader(mHackerContext);
			}
			else
				mHackerContext->mSetVertexShader->DeferredSetNonTransformShader(mHackerContext);
		}
		else
			VertexShaderAfterRenderTargets(&call_info->call_info_dm);
	}
}
void HackerContextDirectModeProxy::ShadersAfterRenderTargetsFixDisabled(DrawCallInfoDM* call_info)
{
	if (mHackerContext->mSetDomainShader != nullptr)
		DomainShaderAfterRenderTargetsFixDisabled(call_info);
	if (mHackerContext->mSetVertexShader != nullptr)
		VertexShaderAfterRenderTargetsFixDisabled(call_info);

	if (mHackerContext->mSetPixelShader != nullptr)
		PixelShaderAfterRenderTargets(call_info);
	if (mHackerContext->mSetGeometryShader != nullptr)
		GeometryShaderAfterRenderTargets(call_info);
	if (mHackerContext->mSetHullShader != nullptr)
		HullShaderAfterRenderTargets(call_info);
}
void HackerContextDirectModeProxy::StereoResourcesBeforeDispatch(DispatchCallInfoDM* call_info)
{
	mHackerContext->mNumStereoSRVsCS = 0;
	mHackerContext->mNumFilteredUAVsCS = 0;
	//mNumPotentiallyStereoUAVsCS = 0;
	if (mHackerContext->mSetComputeShader) {
		StereoSRVsBeforeDispatch(&mHackerContext->mStereoSRVsCS, &mHackerContext->mNumStereoSRVsCS, mHackerContext->mSetComputeShader, &mHackerContext->cs_shader_resources);
		call_info->stereo_inputs = mHackerContext->mNumStereoSRVsCS || (call_info->mHackerBuffer && call_info->mHackerBuffer->rightResource);
		bool potentiallyStereoOutputs = false;
		bool monoReadWrite = false;
		for (UINT i = 0; i < mHackerContext->mSetComputeShader->mUAVs.size(); i++) {
			std::pair<UINT, UAVAccess> *pUAVBound = &mHackerContext->mSetComputeShader->mUAVs[i];
			SetUAV* pUAV = &(mHackerContext->cs_unordered_access_views)[pUAVBound->first];
			if (pUAV->pHackerUAV)
			{
				if (pUAV->pHackerUAV->is_stereo()) {
					std::pair<std::pair<UINT, UAVAccess>*, SetUAV*>* pFilteredUAV = &mHackerContext->mFilteredUAVsCS[mHackerContext->mNumFilteredUAVsCS];
					pFilteredUAV->first = pUAVBound;
					pFilteredUAV->second = pUAV;
					mHackerContext->mNumFilteredUAVsCS++;

					if (pUAVBound->second & UAVAccess::Read)
						call_info->stereo_inputs = true;
					if (pUAVBound->second & UAVAccess::Write)
						call_info->duplicate = true;
				}
				else if (pUAVBound->second & UAVAccess::Write)
				{
					if (pUAV->pHackerUAV->mHackerResource && pUAV->pHackerUAV->mHackerResource->stereoAllowed && G->deferred_stereo_enable == 3)
						potentiallyStereoOutputs = true;
					else if (pUAVBound->second & UAVAccess::Read)
						monoReadWrite = true;

					std::pair<std::pair<UINT, UAVAccess>*, SetUAV*>* pFilteredUAV = &mHackerContext->mFilteredUAVsCS[mHackerContext->mNumFilteredUAVsCS];
					pFilteredUAV->first = pUAVBound;
					pFilteredUAV->second = pUAV;
					mHackerContext->mNumFilteredUAVsCS++;
				}
			}
		}
		if (call_info->stereo_inputs && potentiallyStereoOutputs)
			call_info->duplicate = true;
		if (monoReadWrite)
			call_info->duplicate = false;
	}
}
void HackerContextDirectModeProxy::SwitchResourcesBeforeDispatch(DispatchCallInfoDM* call_info)
{
	if (call_info->duplicate)
	{
		SwitchSRVsBeforeDispatchDuplicate(call_info);
		SwitchUAVsBeforeDispatchDuplicate(call_info);
	}
	else {
		LogDebug("Single Dispatch \n");
		mHackerContext->dispatch_eye = Eye::Left;
		SwitchSRVsBeforeDispatch(call_info);
		SwitchUAVsBeforeDispatch(call_info);
	}
}
void HackerContextDirectModeProxy::StereoSRVsBeforeDispatch(std::vector<std::pair<UINT, std::pair<HackerShaderResourceView*, Eye>*>>* pStereoSRVs, UINT *pNumStereoSRVs, HackerShader* pShader, std::vector<std::pair<HackerShaderResourceView*, Eye>>* pshader_resources)
{
	for (UINT i = 0; i < pShader->mBoundTextures.size(); i++) {
		UINT reg = pShader->mBoundTextures[i];
		std::pair<HackerShaderResourceView*, Eye>* pshaderResource = &(*pshader_resources)[reg];
		if (pshaderResource->first && pshaderResource->first->is_stereo()) {
			std::pair<UINT, std::pair<HackerShaderResourceView*, Eye>*> *pPair = &(*pStereoSRVs)[*pNumStereoSRVs];
			pPair->first = reg;
			pPair->second = pshaderResource;
			//(*pStereoSRVs)[*pNumStereoSRVs] = std::make_pair(reg, pshaderResource);
			(*pNumStereoSRVs)++;
		}
	}
}
void HackerContextDirectModeProxy::SwitchShaderResources(DrawCallInfoDM * call_info)
{
	SwitchShaderResources<&ID3D11DeviceContext::VSSetShaderResources>(&mHackerContext->switch_after_draw_vs, mHackerContext->NumBatchesVS);
	SwitchShaderResources<&ID3D11DeviceContext::PSSetShaderResources>(&mHackerContext->switch_after_draw_ps, mHackerContext->NumBatchesPS);
	SwitchShaderResources<&ID3D11DeviceContext::GSSetShaderResources>(&mHackerContext->switch_after_draw_hs, mHackerContext->NumBatchesHS);
	SwitchShaderResources<&ID3D11DeviceContext::HSSetShaderResources>(&mHackerContext->switch_after_draw_ds, mHackerContext->NumBatchesDS);
	SwitchShaderResources<&ID3D11DeviceContext::DSSetShaderResources>(&mHackerContext->switch_after_draw_gs, mHackerContext->NumBatchesGS);
}
void HackerContextDirectModeProxy::BeforeDraw(DrawContextDM& data)
{
	Profiling::State profiling_state;
	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::start(&profiling_state);
	ShadersBeforeDraw(&data.call_info_dm);
	RenderTargetsBeforeDraw(&data.call_info_dm);
	mHackerContext->dmPerEyeBuffers(mHackerContext->draw_eye, &data.call_info_dm);
	ShadersAfterRenderTargets(&data);
out_profile:
	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::end(&profiling_state, &Profiling::draw_overhead);
}

//void HackerContextDirectModeProxy::AfterDraw(DrawContext &data)
//{
//	int i;
//	Profiling::State profiling_state;
//	if (Profiling::mode == Profiling::Mode::SUMMARY)
//		Profiling::start(&profiling_state);
//
//	if (data.call_info.skip)
//		Profiling::skipped_draw_calls++;
//
//	for (i = 0; i < 5; i++) {
//		if (data.post_commands[i]) {
//			RunCommandList(mHackerDevice, this, data.post_commands[i], &data.call_info, true);
//		}
//	}
//
//	if (mHackerContext->GetHackerDevice()->mStereoHandle && data.oldSeparation != FLT_MAX) {
//		NvAPIOverride();
//		if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSeparation(mHackerContext->GetHackerDevice()->mStereoHandle, data.oldSeparation))
//			LogDebug("    Stereo_SetSeparation failed.\n");
//	}
//
//	if (data.oldVertexShader) {
//		ID3D11VertexShader *ret;
//		ret = SwitchVSShader(data.oldVertexShader);
//		data.oldVertexShader->Release();
//		if (ret)
//			ret->Release();
//	}
//	if (data.oldPixelShader) {
//		ID3D11PixelShader *ret;
//		ret = SwitchPSShader(data.oldPixelShader);
//		data.oldPixelShader->Release();
//		if (ret)
//			ret->Release();
//	}
//
//	if (Profiling::mode == Profiling::Mode::SUMMARY)
//		Profiling::end(&profiling_state, &Profiling::draw_overhead);
//
//}

//bool HackerContextDirectModeProxy::ShouldSetVSHudShader(bool game_res_viewport, DrawContext *pData)
//{
//	return (!mHackerContext->mSetVertexShader->mShaderFix || G->dm_hud_detection > 1) && game_res_viewport && pData->call_info.dm_call_info.duplicate && !pData->call_info.dm_call_info.stereo_inputs && pData->call_info.dm_call_info.resources_bound && (!depth_enabled || mHackerContext->mSetDepthStencilView == nullptr || !mHackerContext->GetHackerDevice()->depthFunc(depth_func));// depth_func == D3D11_COMPARISON_ALWAYS || depth_func == D3D11_COMPARISON_NEVER);
//}
//void HackerContextDirectModeProxy::DeferredSetVSShader(ID3D11VertexShader *pVShader)
//{
//	mOrigContext1->VSSetShader(pVShader, mSetVertexClassInstances.data(), mNumClassInstancesVS);
//	//mSetVertexClassInstances.clear();
//}
//void HackerContextDirectModeProxy::DeferredSetPSShader(ID3D11PixelShader* pVShader)
//{
//	mOrigContext1->PSSetShader(pVShader, mSetPixelClassInstances.data(), mNumClassInstancesPS);
//	//mSetVertexClassInstances.clear();
//}
//void HackerContextDirectModeProxy::DeferredSetShaders(bool game_res_viewport, bool partial_scissor, DrawContext *pData, UINT deferredScissorRectShaders)
//{
//	LogDebug("DeferredSetShaders \n");
//	if (!mHackerContext->mSetVertexShader || !mHackerContext->mSetPixelShader || !pData->call_info.dm_call_info.transformShader)
//	{
//		if (mHackerContext->mSetVertexShader && (mHackerContext->mSetVertexShader->mHudShader || mHackerContext->mSetVertexShader->mScissorRectShaderPermitted))
//			DeferredSetVSShader(mSetRealVertexShader);
//		if (mHackerContext->mSetPixelShader && mHackerContext->mSetPixelShader->mScissorRectShaderPermitted)
//			DeferredSetPSShader(mSetRealPixelShader);
//		if (pData->call_info.dm_call_info.transformShader && pData->call_info.dm_call_info.transformShader != mHackerContext->mSetVertexShader && pData->call_info.dm_call_info.transformShader->mScissorRectShaderPermitted)
//			pData->call_info.dm_call_info.transformShader->DeferredSetRealShader(this);
//
//
//		return;
//	}
//	if (deferredScissorRectShaders == 0)
//	{
//		//neither pixel or rasterizer shader permit auto scissor
//		if (mHackerContext->mSetVertexShader->mHudShader)
//		{
//			//if vertex shader has hud variant, needs to be set
//			if (ShouldSetVSHudShader(game_res_viewport, pData))
//				DeferredSetVSShader(mHackerContext->mSetVertexShader->mHudShader);
//			else
//				DeferredSetVSShader(mSetRealVertexShader);
//		}
//
//		if (mHackerContext->mSetHullShader && mHackerContext->mSetHullShader->mVPosReg >= 0)
//		{
//			if (pData->call_info.dm_call_info.transformShader == mHackerContext->mSetHullShader)
//				mOrigContext1->HSSetShader(mHackerContext->mSetHullShader->mOrigShader, mHackerContext->mSetHullClassInstances.data(), mHackerContext->mNumClassInstancesHS);
//			else
//				mOrigContext1->HSSetShader(mHackerContext->mSetHullShader->mNonFixedShader, mHackerContext->mSetHullClassInstances.data(), mHackerContext->mNumClassInstancesHS);
//		}
//		if (mHackerContext->mSetDomainShader && mHackerContext->mSetDomainShader->mVPosReg >= 0)
//		{
//			if (pData->call_info.dm_call_info.transformShader == mHackerContext->mSetDomainShader)
//				mOrigContext1->DSSetShader(mHackerContext->mSetDomainShader->mOrigShader, mHackerContext->mSetDomainClassInstances.data(), mHackerContext->mNumClassInstancesDS);
//			else
//				mOrigContext1->DSSetShader(mHackerContext->mSetDomainShader->mNonFixedShader, mHackerContext->mSetDomainClassInstances.data(), mHackerContext->mNumClassInstancesDS);
//		}
//		if (mHackerContext->mSetGeometryShader && mHackerContext->mSetGeometryShader->mVPosReg >= 0)
//		{
//			if (pData->call_info.dm_call_info.transformShader == mHackerContext->mSetGeometryShader)
//				mOrigContext1->GSSetShader(mHackerContext->mSetGeometryShader->mOrigShader, mHackerContext->mSetGeometryClassInstances.data(), mHackerContext->mNumClassInstancesGS);
//			else
//				mOrigContext1->GSSetShader(mHackerContext->mSetGeometryShader->mNonFixedShader, mHackerContext->mSetGeometryClassInstances.data(), mHackerContext->mNumClassInstancesGS);
//		}
//
//
//		return;
//	}
//	if (deferredScissorRectShaders == 1)
//	{
//		//a scissor rect shader was deferred
//		if (mHackerContext->mSetVertexShader->mHudShader)
//		{
//			if (pData->call_info.dm_call_info.transformShader == mHackerContext->mSetVertexShader)
//			{
//				if (ShouldSetVSHudShader(game_res_viewport, pData))
//					DeferredSetVSShader(mHackerContext->mSetVertexShader->mHudShader);
//				else
//					DeferredSetVSShader(mSetRealVertexShader);
//
//				if (mHackerContext->mSetPixelShader->mScissorRectShaderPermitted)
//					DeferredSetPSShader(mSetRealPixelShader);
//			}
//			else {
//				DeferredSetVSShader(mSetRealVertexShader);
//				if (mHackerContext->mSetPixelShader->mScissorRectShaderPermitted)
//					DeferredSetPSShader(mSetRealPixelShader);
//				else
//					pData->call_info.dm_call_info.transformShader->DeferredSetRealShader(this);
//			}
//		}
//		else {
//			if (mHackerContext->mSetPixelShader->mScissorRectShaderPermitted)
//				DeferredSetPSShader(mSetRealPixelShader);
//			else
//				pData->call_info.dm_call_info.transformShader->DeferredSetRealShader(this);
//		}	
//		return;
//	}
//	if (mHackerContext->mSetVertexShader->mHudShader)
//	{
//		if (pData->call_info.dm_call_info.transformShader == mHackerContext->mSetVertexShader)
//		{
//			if (ShouldSetVSHudShader(game_res_viewport, pData)) {
//				DeferredSetVSShader(mHackerContext->mSetVertexShader->mHudShader);
//				DeferredSetPSShader(mSetRealPixelShader);
//			}
//			else
//				BeforeDrawAutoScissor(partial_scissor, pData->call_info.dm_call_info.transformShader);
//		}
//		else {
//			DeferredSetVSShader(mSetRealVertexShader);
//			BeforeDrawAutoScissor(partial_scissor, pData->call_info.dm_call_info.transformShader);
//		}
//	}
//	else
//		BeforeDrawAutoScissor(partial_scissor, pData->call_info.dm_call_info.transformShader);
//}

//void HackerContextDirectModeProxy::BeforeDrawAutoScissor(bool partial_scissor, HackerRasterizerShader* pTransformShader)
//{
//	///if (G->dm_auto_scissor_rect)
//	//{
//		if (partial_scissor && mScissorEnabled)
//		{
//			//UINT VSInputSigNum = 0;
//			if (mHackerContext->mSetPixelShader->mAutoScissorShader) {
//				pTransformShader->DeferredSetAutoScissorShader(this);
//				DeferredSetPSShader(mHackerContext->mSetPixelShader->mAutoScissorShader);
//				/*mOrigContext1->VSSetShader(mHackerContext->mSetVertexShader->mAutoScissorShader, mSetVertexClassInstances.data(), mNumClassInstancesVS);
//				mOrigContext1->PSSetShader(mHackerContext->mSetPixelShader->mAutoScissorShader, mSetPixelClassInstances.data(), mNumClassInstancesPS);
//				if (mHackerContext->mSetDomainShader)
//					mOrigContext1->DSSetShader(mHackerContext->mSetDomainShader->mAutoScissorShader, mHackerContext->mSetDomainClassInstances.data(), mHackerContext->mNumClassInstancesDS);
//				if (mHackerContext->mSetHullShader)
//					mOrigContext1->HSSetShader(mHackerContext->mSetHullShader->mAutoScissorShader, mHackerContext->mSetHullClassInstances.data(), mHackerContext->mNumClassInstancesHS);
//				if (mHackerContext->mSetGeometryShader)
//					mOrigContext1->GSSetShader(mHackerContext->mSetGeometryShader->mAutoScissorShader, mHackerContext->mSetGeometryClassInstances.data(), mHackerContext->mNumClassInstancesGS);*/
//				UpdateScissorBuffer(pTransformShader);
//			}
//			else
//			{
//				if (!findPatchSetDeferredAutoScissorShaders(pTransformShader))
//				{
//					pTransformShader->DeferredSetRealShader(this);
//					DeferredSetPSShader(mSetRealPixelShader);
//				}
//				else
//					UpdateScissorBuffer(pTransformShader);
//					//DeferredSetVSShader(mSetRealVertexShader);
//				//DeferredSetRealShaders();
//					
//			}
//			//	//findPatchSetDeferredAutoScissorShaders();
//			
//		}
//		else {
//			pTransformShader->DeferredSetRealShader(this);
//			DeferredSetPSShader(mSetRealPixelShader);
//			//DeferredSetRasterizerShader();
//			//DeferredSetVSShader(mSetRealVertexShader);
//			//pShaderFeedingRasterizer();
//			//if (mSetRealVertexShader)
//				//mOrigContext1->VSSetShader(mSetRealVertexShader, mSetVertexClassInstances.data(), mNumClassInstancesVS);
//			/*if (mSetRealPixelShader)
//				mOrigContext1->PSSetShader(mSetRealPixelShader, mSetPixelClassInstances.data(), mNumClassInstancesPS);
//			if (mSetRealHullShader)
//				mOrigContext1->HSSetShader(mSetRealHullShader, mHackerContext->mSetHullClassInstances.data(), mHackerContext->mNumClassInstancesHS);
//			if (mSetRealDomainShader)
//				mOrigContext1->DSSetShader(mSetRealDomainShader, mHackerContext->mSetDomainClassInstances.data(), mHackerContext->mNumClassInstancesDS);
//			if (mSetRealGeometryShader)
//				mOrigContext1->GSSetShader(mSetRealGeometryShader, mHackerContext->mSetGeometryClassInstances.data(), mHackerContext->mNumClassInstancesGS);*/
//		}
//	//}
////	else
//	//	DeferredSetVSShader(mSetRealVertexShader);
//}
//
//void HackerContextDirectModeProxy::UpdateScissorBuffer(HackerRasterizerShader* pTransformShader)
//{
//	if (mMappedViewportWidth != mViewport.Width || mMappedViewportX != mViewport.TopLeftX || mMappedScissorRect != mScissorRect)
//	{
//		D3D11_MAPPED_SUBRESOURCE mapping;
//		per_context_params per_context;
//
//		mMappedViewportWidth = mViewport.Width;
//		mMappedViewportX = mViewport.TopLeftX;
//		mMappedScissorRect = mScissorRect;
//
//		per_context.scissor_rect_left = mMappedScissorRect.left;
//		per_context.scissor_rect_top = mMappedScissorRect.top;
//		per_context.scissor_rect_right = mMappedScissorRect.right;
//		per_context.scissor_rect_bottom = mMappedScissorRect.bottom;
//		per_context.vp_width = mMappedViewportWidth;
//		per_context.vp_x = mMappedViewportX;
//
//		mOrigContext1->Map(per_context_buf, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapping);
//		memcpy(mapping.pData, &per_context, sizeof(per_context_params));
//		mOrigContext1->Unmap(per_context_buf, 0);
//	}
//	pTransformShader->SetPerContextBuffer(this);
//	/*if (defer_BindPerContextBuffer) {
//		mOrigContext1->VSSetConstantBuffers(G->DMPerContextReg, 1, &per_context_buf);
//		defer_BindPerContextBuffer = false;
//	}*/
//}
// -----------------------------------------------------------------------------------------------

ULONG STDMETHODCALLTYPE HackerContextDirectModeProxy::AddRef(void)
{
	return mOrigContext1->AddRef();
}


// Must set the reference that the HackerDevice uses to null, because otherwise
// we see that dead reference reused in GetImmediateContext, in FC4.

STDMETHODIMP_(ULONG) HackerContextDirectModeProxy::Release(THIS)
{
	return mOrigContext1->Release();
}

// In a strange case, Mafia 3 calls this hacky interface with the request for
// the ID3D11DeviceContext.  That's right, it calls to get the exact
// same object that it is using to call.  I swear.

HRESULT STDMETHODCALLTYPE HackerContextDirectModeProxy::QueryInterface(
	/* [in] */ REFIID riid,
	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject)
{
	LogDebug("HackerContextDirectModeProxy::QueryInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(riid).c_str());

	return mOrigContext1->QueryInterface(riid, ppvObject);
}

// -----------------------------------------------------------------------------------------------

// ******************* ID3D11DeviceChild interface

// Returns our subclassed version of the Device.
// But the method signature cannot be altered.
// Since we can't alter what the object has stored, this returns just
// the superclass call.  If the object was created correctly, that should
// be a HackerDevice object.
// The previous version of this call would fetch the HackerDevice from a list
// and thus this new approach may be broken.

STDMETHODIMP_(void) HackerContextDirectModeProxy::GetDevice(THIS_
	/* [annotation] */
	__out  ID3D11Device **ppDevice)
{
	LogDebug("HackerContextDirectModeProxy::GetDevice(%s@%p) returns %p\n", type_name(this), this, mHackerContext->GetHackerDevice());

	// Fix ref counting bug that slowly eats away at the device until we
	// crash. In FC4 this can happen after about 10 minutes, or when
	// running in windowed mode during launch.
	
	// Follow our rule of always calling the original call first to ensure that
	// any side-effects (including ref counting) are activated.
	mOrigContext1->GetDevice(ppDevice);

	// Return our wrapped device though.
	if (!(G->enable_hooks & EnableHooks::DEVICE))
		*ppDevice = mHackerContext->GetHackerDevice();
}

STDMETHODIMP HackerContextDirectModeProxy::GetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__inout  UINT *pDataSize,
	/* [annotation] */
	__out_bcount_opt(*pDataSize)  void *pData)
{
	LogDebug("HackerContextDirectModeProxy::GetPrivateData(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigContext1->GetPrivateData(guid, pDataSize, pData);
	LogDebug("  returns result = %x, DataSize = %d\n", hr, *pDataSize);

	return hr;
}

STDMETHODIMP HackerContextDirectModeProxy::SetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in  UINT DataSize,
	/* [annotation] */
	__in_bcount_opt(DataSize)  const void *pData)
{
	LogInfo("HackerContextDirectModeProxy::SetPrivateData(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());
	LogInfo("  DataSize = %d\n", DataSize);

	HRESULT hr = mOrigContext1->SetPrivateData(guid, DataSize, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

STDMETHODIMP HackerContextDirectModeProxy::SetPrivateDataInterface(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in_opt  const IUnknown *pData)
{
	LogInfo("HackerContextDirectModeProxy::SetPrivateDataInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigContext1->SetPrivateDataInterface(guid, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

// -----------------------------------------------------------------------------------------------

// ******************* ID3D11DeviceContext interface

// These first routines all the boilerplate ones that just pass through to the original context.
// They need to be here in order to pass along the calls, since there is no proper object where
// it would normally go to the superclass. 

STDMETHODIMP_(void) HackerContextDirectModeProxy::VSSetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__in_ecount(NumBuffers) ID3D11Buffer *const *ppConstantBuffers)
{
	mOrigContext1->VSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}
STDMETHODIMP HackerContextDirectModeProxy::Map(THIS_
	/* [annotation] */
	__in  ID3D11Resource *pResource,
	/* [annotation] */
	__in  UINT Subresource,
	/* [annotation] */
	__in  D3D11_MAP MapType,
	/* [annotation] */
	__in  UINT MapFlags,
	/* [annotation] */
	__out D3D11_MAPPED_SUBRESOURCE *pMappedResource)
{
	HRESULT hr;
	ID3D11Resource *pOrigResource = pResource;
	HackerResource *pHackerResource = nullptr;
	hr = pResource->QueryInterface(IID_HackerResource, (void**)&pHackerResource);
	if (!FAILED(hr) && pHackerResource)
	{
		LogDebug("  Map HackerTex \n");
		pOrigResource = pHackerResource->origResource;
	//	hr = mOrigContext1->Map(pOrigResource, Subresource, MapType, MapFlags, pMappedResource);
		if (MapType != D3D11_MAP_READ && pHackerResource->is_stereo())
		{
			//if (pHackerResource->is_stereo())
			//{
				LogDebug("  Map stereo \n");
				std::set<UINT>* pSet;
				pSet = &mHackerContext->mMapped_stereo_writes[pHackerResource];
				pSet->emplace(Subresource);
				/*UINT right_subresource = Subresource;
				ID3D11Resource *right_resource = pOrigResource;
				if (pHackerResource->rightResource)
					right_resource = pHackerResource->rightResource;
				else
					right_subresource = (Subresource + (pHackerResource->array_size * pHackerResource->mip_levels));
				D3D11_MAPPED_SUBRESOURCE right_mapped_resource;
				hr = mOrigContext1->Map(right_resource, right_subresource, MapType, MapFlags, &right_mapped_resource);
				mHackerContext->mMapped_stereo_resources.emplace(std::make_pair(pHackerResource, Subresource), mapped_stereo_resource{ right_mapped_resource,  pMappedResource->pData });*/
			//}
		}	
	}
	return mOrigContext1->Map(pOrigResource, Subresource, MapType, MapFlags, pMappedResource);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::Unmap(THIS_
	/* [annotation] */
	__in ID3D11Resource *pResource,
	/* [annotation] */
	__in  UINT Subresource)
{
	ID3D11Resource *pOrigResource = pResource;
	HackerResource *pHackerRes = nullptr;
	//LogDebug("blah");
	HRESULT hr = pResource->QueryInterface(IID_HackerResource, (void**)&pHackerRes);
	//LogDebug("blah1");
	//if (Profiling::mode == Profiling::Mode::SUMMARY)
		//Profiling::end(&profiling_state_query_interface, &Profiling::dm_query_hackertex_overhead);
	if (!FAILED(hr) && pHackerRes) {
		pOrigResource = pHackerRes->origResource;
		mOrigContext1->Unmap(pOrigResource, Subresource);
		if (pHackerRes->is_stereo())
		{
			std::unordered_map<HackerResource*, std::set<UINT>>::iterator i = mHackerContext->mMapped_stereo_writes.find(pHackerRes);
			if (i != mHackerContext->mMapped_stereo_writes.end() && i->second.find(Subresource) != i->second.end()) {
				if (pHackerRes->rightResource)
					mOrigContext1->CopySubresourceRegion(pHackerRes->rightResource, Subresource, 0, 0, 0, pHackerRes->origResource, Subresource, nullptr);
				else
					mOrigContext1->CopySubresourceRegion(pHackerRes->origResource, Subresource + pHackerRes->mip_levels, 0, 0, 0, pHackerRes->origResource, Subresource, nullptr);
			
				i->second.erase(Subresource);
				if (i->second.empty())
					mHackerContext->mMapped_stereo_writes.erase(i);
			}
			//::byte* dptr = nullptr;
			//::byte* sptr = nullptr;
		//	LogDebug("is_stereo");
			//std::pair<HackerResource*, UINT> key = std::make_pair(pHackerRes, Subresource);
			//std::unordered_map<std::pair<HackerResource*, UINT>, mapped_stereo_resource>::iterator i = mHackerContext->mMapped_stereo_resources.find(key);
			//if (i != mHackerContext->mMapped_stereo_resources.end()) {
			//	ID3D11Resource *right_resource = pOrigResource;
			//	UINT right_subresource = Subresource;
			//	if (pHackerRes->rightResource)
			//		right_resource = pHackerRes->rightResource;
			//	else
			//		right_subresource = (Subresource + (pHackerRes->array_size * pHackerRes->mip_levels));
			//	UINT size;
			//	D3D11_RESOURCE_DIMENSION dim;
			//	pResource->GetType(&dim);
			//	switch (dim)
			//	{
			//	case D3D11_RESOURCE_DIMENSION::D3D11_RESOURCE_DIMENSION_BUFFER:
			//		size = pHackerRes->width;
			//		break;
			//	case D3D11_RESOURCE_DIMENSION::D3D11_RESOURCE_DIMENSION_TEXTURE1D:
			//		size = dxgi_format_size(reinterpret_cast<HackerTexture1D*>(pHackerRes->wrappedRealResource)->orig_desc.Format) * max(1, (reinterpret_cast<HackerTexture1D*>(pHackerRes->wrappedRealResource)->orig_desc.Width >> (right_subresource % pHackerRes->mip_levels)));
			//		break;
			//	case D3D11_RESOURCE_DIMENSION::D3D11_RESOURCE_DIMENSION_TEXTURE2D:
			//		dptr = reinterpret_cast<::::byte*>(i->second.mapped_resource.pData);
			//		sptr = reinterpret_cast<::::byte*>(i->second.pDataSrc);
			//		for (int x = 0; x < max(1, (pHackerRes->height >> (right_subresource % pHackerRes->mip_levels))); x++)
			//		{
			//			memcpy(dptr + i->second.mapped_resource.RowPitch * x, sptr + i->second.mapped_resource.RowPitch * x, i->second.mapped_resource.RowPitch);
			//		}
			//		//size = i->second.mapped_resource.RowPitch * c);
			//		break;
			//	case D3D11_RESOURCE_DIMENSION::D3D11_RESOURCE_DIMENSION_TEXTURE3D:
			//		size = i->second.mapped_resource.DepthPitch * max(1, (reinterpret_cast<HackerTexture3D*>(pHackerRes->wrappedRealResource)->orig_desc.Depth >> (right_subresource % pHackerRes->mip_levels)));
			//		break;
			//	}
			//	LogDebug("  unmap memcpy \n");
			//	memcpy(i->second.mapped_resource.pData, i->second.pDataSrc, size);
			//	LogDebug("  unmap memcpy complete \n");
			//	mOrigContext1->Unmap(right_resource, right_subresource);
			//	mHackerContext->mMapped_stereo_resources.erase(key);
			//}
		}
	}else
		mOrigContext1->Unmap(pOrigResource, Subresource);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::PSSetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__in_ecount(NumBuffers) ID3D11Buffer *const *ppConstantBuffers)
{
	mOrigContext1->PSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::IASetInputLayout(THIS_
	/* [annotation] */
	__in_opt ID3D11InputLayout *pInputLayout)
{
	 mOrigContext1->IASetInputLayout(pInputLayout);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::IASetVertexBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__in_ecount(NumBuffers)  ID3D11Buffer *const *ppVertexBuffers,
	/* [annotation] */
	__in_ecount(NumBuffers)  const UINT *pStrides,
	/* [annotation] */
	__in_ecount(NumBuffers)  const UINT *pOffsets)
{
	 mOrigContext1->IASetVertexBuffers(StartSlot, NumBuffers, ppVertexBuffers, pStrides, pOffsets);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::GSSetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__in_ecount(NumBuffers) ID3D11Buffer *const *ppConstantBuffers)
{
	 mOrigContext1->GSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::GSSetShader(THIS_
	/* [annotation] */
	__in_opt ID3D11GeometryShader *pShader,
	/* [annotation] */
	__in_ecount_opt(NumClassInstances) ID3D11ClassInstance *const *ppClassInstances,
	UINT NumClassInstances)
{
	/*HackerGeometryShader* pNewShader = reinterpret_cast<HackerGeometryShader*>(pShader);
	if (pNewShader)
		pNewShader->mOrigShader->AddRef();
	if (mHackerContext->mSetGeometryShader)
		mHackerContext->mSetGeometryShader->Release();
	mHackerContext->mSetGeometryShader = pNewShader;
	if (mHackerContext->mSetGeometryShader) {
		if (mHackerContext->mSetGeometryShader->mShaderFix) {
			if (mHackerContext->defer_BindStereoGeometry)
			{
				mHackerContext->defer_BindStereoGeometry = false;
				mHackerContext->mSetGeometryShader->BindStereoResourcesForShaderFix(mOrigContext1);
			}
		}
		mHackerContext->mSetRealShaderGS = mHackerContext->mSetGeometryShader->mOrigShader;
	}
	else
		mHackerContext->mSetRealShaderGS = nullptr;
	mOrigContext1->GSSetShader(mHackerContext->mSetRealShaderGS, ppClassInstances, NumClassInstances);*/
	HackerGeometryShader* pNewShader = reinterpret_cast<HackerGeometryShader*>(pShader);
	if (pNewShader)
		pNewShader->AddRefGeo11();
	if (mHackerContext->mSetGeometryShader)
		mHackerContext->mSetGeometryShader->ReleaseGeo11();
	mHackerContext->mSetGeometryShader = pNewShader;
	ID3D11GeometryShader* pRealShader = mHackerContext->SetShader<ID3D11GeometryShader, HackerGeometryShader, &ID3D11DeviceContext::GSSetShader>
		(mHackerContext->mSetGeometryShader, ppClassInstances, NumClassInstances,
			&G->mVisitedGeometryShaders,
			G->mSelectedGeometryShader,
			&mHackerContext->mCurrentGeometryShader);
	if (mHackerContext->mSetGeometryShader)
	{
		if (mHackerContext->mSetGeometryShader->mShaderFix) {
			if (mHackerContext->defer_BindStereoGeometry)
			{
				mHackerContext->defer_BindStereoGeometry = false;
				mHackerContext->mSetGeometryShader->BindStereoResourcesForShaderFix(mOrigContext1);
			}
		}
	}
	mHackerContext->mSetRealShaderGS = pRealShader;
	mOrigContext1->GSSetShader(mHackerContext->mSetRealShaderGS, ppClassInstances, NumClassInstances);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::IASetPrimitiveTopology(THIS_
	/* [annotation] */
	__in D3D11_PRIMITIVE_TOPOLOGY Topology)
{
	 mOrigContext1->IASetPrimitiveTopology(Topology);
	 //current_topology = Topology;
	 //LogDebug("topology - %i \n", Topology);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::VSSetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__in_ecount(NumSamplers) ID3D11SamplerState *const *ppSamplers)
{
	mOrigContext1->VSSetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::PSSetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__in_ecount(NumSamplers) ID3D11SamplerState *const *ppSamplers)
{
	mOrigContext1->PSSetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::Begin(THIS_
	/* [annotation] */
	__in  ID3D11Asynchronous *pAsync)
{
	mOrigContext1->Begin(pAsync);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::End(THIS_
	/* [annotation] */
	__in  ID3D11Asynchronous *pAsync)
{
	 mOrigContext1->End(pAsync);
}

STDMETHODIMP HackerContextDirectModeProxy::GetData(THIS_
	/* [annotation] */
	__in  ID3D11Asynchronous *pAsync,
	/* [annotation] */
	__out_bcount_opt(DataSize)  void *pData,
	/* [annotation] */
	__in  UINT DataSize,
	/* [annotation] */
	__in  UINT GetDataFlags)
{
	return mOrigContext1->GetData(pAsync, pData, DataSize, GetDataFlags);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::SetPredication(THIS_
	/* [annotation] */
	__in_opt ID3D11Predicate *pPredicate,
	/* [annotation] */
	__in  BOOL PredicateValue)
{
	return mOrigContext1->SetPredication(pPredicate, PredicateValue);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::GSSetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__in_ecount(NumViews) ID3D11ShaderResourceView *const *ppShaderResourceViews)
{
	SetShaderResources<&ID3D11DeviceContext::GSSetShaderResources>(StartSlot, NumViews, ppShaderResourceViews, &mHackerContext->gs_shader_resources, mHackerContext->gsBoundPerEyeBuffer, mHackerContext->draw_eye);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::GSSetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__in_ecount(NumSamplers) ID3D11SamplerState *const *ppSamplers)
{
	mOrigContext1->GSSetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::OMSetBlendState(THIS_
	/* [annotation] */
	__in_opt  ID3D11BlendState *pBlendState,
	/* [annotation] */
	__in_opt  const FLOAT BlendFactor[4],
	/* [annotation] */
	__in  UINT SampleMask)
{
	 mOrigContext1->OMSetBlendState(pBlendState, BlendFactor, SampleMask);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::OMSetDepthStencilState(THIS_
	/* [annotation] */
	__in_opt  ID3D11DepthStencilState *pDepthStencilState,
	/* [annotation] */
	__in  UINT StencilRef)
{
	mOrigContext1->OMSetDepthStencilState(pDepthStencilState, StencilRef);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::SOSetTargets(THIS_
	/* [annotation] */
	__in_range(0, D3D11_SO_BUFFER_SLOT_COUNT)  UINT NumBuffers,
	/* [annotation] */
	__in_ecount_opt(NumBuffers)  ID3D11Buffer *const *ppSOTargets,
	/* [annotation] */
	__in_ecount_opt(NumBuffers)  const UINT *pOffsets)
{
	 mOrigContext1->SOSetTargets(NumBuffers, ppSOTargets, pOffsets);
}

void HackerContextDirectModeProxy::BeforeDispatch(DispatchCallInfoDM* data)
{
	StereoResourcesBeforeDispatch(data);
	SwitchResourcesBeforeDispatch(data);
	if (mHackerContext->mSetComputeShader->mShaderFix) {
		mHackerContext->dmPerEyeBuffersDispatch(mHackerContext->dispatch_eye, data);
		mHackerContext->mSetComputeShader->BindBuffers(mHackerContext, data);
	}
}

//void HackerContextDirectModeProxy::AfterDispatch(DispatchContext *context)
//{
//	if (context->post_commands)
//		RunCommandList(mHackerDevice, this, context->post_commands, &context->call_info, true);
//}

STDMETHODIMP_(void) HackerContextDirectModeProxy::Dispatch(THIS_
	/* [annotation] */
	__in  UINT ThreadGroupCountX,
	/* [annotation] */
	__in  UINT ThreadGroupCountY,
	/* [annotation] */
	__in  UINT ThreadGroupCountZ)
{
	DispatchCallInfoDM data = DispatchCallInfoDM( mHackerContext->dispatch_eye, nullptr);
	if (mHackerContext->mSetComputeShader)
		BeforeDispatch(&data);
	mOrigContext1->Dispatch(ThreadGroupCountX, ThreadGroupCountY, ThreadGroupCountZ);
	if (data.duplicate)
	{
		LogDebug("duplicate dispatch \n");
		SwitchResourcesAfterDispatch(&data);
		mOrigContext1->Dispatch(ThreadGroupCountX, ThreadGroupCountY, ThreadGroupCountZ);
	}
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::DispatchIndirect(THIS_
	/* [annotation] */
	__in  ID3D11Buffer* pBufferForArgs,
	/* [annotation] */
	__in  UINT AlignedByteOffsetForArgs)
{
	ID3D11Buffer* pCurrentBuffer = pBufferForArgs;
	ID3D11Buffer* pOtherBuffer = pBufferForArgs;
	HackerResource* pHackerRes = nullptr;
	HackerBuffer* pHackerBuffer = nullptr;
	if (!FAILED(pBufferForArgs->QueryInterface(IID_HackerResource, (void**)&pHackerRes))) 
	{
		pHackerBuffer = pHackerRes->wrappedBuffer;
		if (pHackerBuffer->mRightBuffer)
		{
			if (mHackerContext->dispatch_eye == Eye::Left)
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
	DispatchCallInfoDM data = DispatchCallInfoDM(mHackerContext->dispatch_eye, pHackerBuffer);
	if (mHackerContext->mSetComputeShader)
		BeforeDispatch(&data);
	mOrigContext1->DispatchIndirect(pCurrentBuffer, AlignedByteOffsetForArgs);
	if (data.duplicate)
	{
		LogDebug("duplicate dispatch \n");
		SwitchResourcesAfterDispatch(&data);
		mOrigContext1->DispatchIndirect(pOtherBuffer, AlignedByteOffsetForArgs);
	}
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::RSSetState(THIS_
	/* [annotation] */
	__in_opt  ID3D11RasterizerState *pRasterizerState)
{
	ID3D11RasterizerState* pOrigRasterizerState = pRasterizerState;
	HackerRasterizerState* pNewState = reinterpret_cast<HackerRasterizerState*>(pRasterizerState);
	if (pNewState) {
		pNewState->mOrigRasterizerState->AddRef();
		pOrigRasterizerState = pNewState->mOrigRasterizerState;
	}
	if (mHackerContext->mHackerRasterizerState)
		mHackerContext->mHackerRasterizerState->Release();
	mHackerContext->mHackerRasterizerState = pNewState;	
	mOrigContext1->RSSetState(pOrigRasterizerState);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::RSSetViewports(THIS_
	/* [annotation] */
	__in_range(0, D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE)  UINT NumViewports,
	/* [annotation] */
	__in_ecount_opt(NumViewports)  const D3D11_VIEWPORT *pViewports)
{
	mOrigContext1->RSSetViewports(NumViewports, pViewports);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::RSSetScissorRects(THIS_
	/* [annotation] */
	__in_range(0, D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE)  UINT NumRects,
	/* [annotation] */
	__in_ecount_opt(NumRects)  const D3D11_RECT *pRects)
{
	 mOrigContext1->RSSetScissorRects(NumRects, pRects);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::CopySubresourceRegion(THIS_
	/* [annotation] */
	__in  ID3D11Resource *pDstResource,
	/* [annotation] */
	__in  UINT DstSubresource,
	/* [annotation] */
	__in  UINT DstX,
	/* [annotation] */
	__in  UINT DstY,
	/* [annotation] */
	__in  UINT DstZ,
	/* [annotation] */
	__in  ID3D11Resource *pSrcResource,
	/* [annotation] */
	__in  UINT SrcSubresource,
	/* [annotation] */
	__in_opt  const D3D11_BOX *pSrcBox)
{
	ID3D11Resource *pOrigResourceSrc = pSrcResource;
	ID3D11Resource *pOrigResourceDst = pDstResource;
	HackerResource *pHackerResSrc = nullptr;
	HackerResource *pHackerResDst = nullptr;
	UINT src_offset = 0;
	HRESULT hr = pSrcResource->QueryInterface(IID_HackerResource, (void**)&pHackerResSrc);
	UINT src_right_subresource = SrcSubresource;
	bool src_is_stereo = false;
	ID3D11Resource *pRightResourceSrc = nullptr;
	if (!FAILED(hr) && pHackerResSrc)
	{
		pOrigResourceSrc = pHackerResSrc->origResource;
		pRightResourceSrc = pHackerResSrc->origResource;
		if (pHackerResSrc->is_stereo())
		{
			src_is_stereo = true;
			if (pHackerResSrc->rightResource)
				pRightResourceSrc = pHackerResSrc->rightResource;
			else
				src_right_subresource += (pHackerResSrc->array_size * pHackerResSrc->mip_levels);
		}
	}
	hr = pDstResource->QueryInterface(IID_HackerResource, (void**)&pHackerResDst);
	if (!FAILED(hr) && pHackerResDst) {
		pOrigResourceDst = pHackerResDst->origResource;
		if (pHackerResDst->is_stereo())
		{
			if (pHackerResDst->dm_game_3dvision_fix_stereo_sig && DstX == 0 && DstSubresource == 0 && pSrcBox && pSrcBox->left == 0 && pSrcBox->right == pHackerResDst->wrappedTex2D->orig_desc.Width)
			{
				LogDebug("3DVision fix stereo param is dst \n");
				D3D11_BOX rightBox = *pSrcBox;
				rightBox.left = pSrcBox->right;
				rightBox.right = pSrcBox->right * 2;
				mOrigContext1->CopySubresourceRegion(pHackerResDst->rightResource, DstSubresource, DstX, DstY, DstZ, pOrigResourceSrc, 0, &rightBox);
			}
			else {
				if (pHackerResDst->rightResource)
					mOrigContext1->CopySubresourceRegion(pHackerResDst->rightResource, DstSubresource, DstX, DstY, DstZ, pRightResourceSrc, src_right_subresource, pSrcBox);
				else
					mOrigContext1->CopySubresourceRegion(pOrigResourceDst, (DstSubresource + (pHackerResDst->array_size * pHackerResDst->mip_levels)), DstX, DstY, DstZ, pRightResourceSrc, src_right_subresource, pSrcBox);
			}	
		}
		else if (src_is_stereo && pHackerResDst->stereoAllowed)
		{
			pHackerResDst->deferred_stereoize(mHackerContext);
			if (pHackerResDst->rightResource)
				mOrigContext1->CopySubresourceRegion(pHackerResDst->rightResource, DstSubresource, DstX, DstY, DstZ, pRightResourceSrc, src_right_subresource, pSrcBox);
			else
				mOrigContext1->CopySubresourceRegion(pOrigResourceDst, (DstSubresource + (pHackerResDst->array_size * pHackerResDst->mip_levels)), DstX, DstY, DstZ, pRightResourceSrc, src_right_subresource, pSrcBox);
		}
	}
	 mOrigContext1->CopySubresourceRegion(pOrigResourceDst, DstSubresource, DstX, DstY, DstZ,
		 pOrigResourceSrc, SrcSubresource, pSrcBox);

}

STDMETHODIMP_(void) HackerContextDirectModeProxy::CopyResource(THIS_
	/* [annotation] */
	__in  ID3D11Resource *pDstResource,
	/* [annotation] */
	__in  ID3D11Resource *pSrcResource)
{
	ID3D11Resource *pOrigResourceSrc = pSrcResource;
	ID3D11Resource *pOrigResourceDst = pDstResource;
		HackerResource *pHackerResSrc = nullptr;
		HackerResource* pHackerResDst = nullptr;
		//Profiling::State profiling_state_query_interface;
		//if (Profiling::mode == Profiling::Mode::SUMMARY)
			//Profiling::start(&profiling_state_query_interface);
		HRESULT hr = pSrcResource->QueryInterface(IID_HackerResource, (void**)&pHackerResSrc);
		//if (Profiling::mode == Profiling::Mode::SUMMARY)
			//Profiling::end(&profiling_state_query_interface, &Profiling::dm_query_hackertex_overhead);
		if (!FAILED(hr) && pHackerResSrc)
			pOrigResourceSrc = pHackerResSrc->origResource;
		//if (Profiling::mode == Profiling::Mode::SUMMARY)
			//Profiling::start(&profiling_state_query_interface);
		hr = pDstResource->QueryInterface(IID_HackerResource, (void**)&pHackerResDst);
		//if (Profiling::mode == Profiling::Mode::SUMMARY)
			//Profiling::end(&profiling_state_query_interface, &Profiling::dm_query_hackertex_overhead);
		if (!FAILED(hr) && pHackerResDst)
			pOrigResourceDst = pHackerResDst->origResource;

		CopyResource(pHackerResDst, pHackerResSrc, pOrigResourceDst, pOrigResourceSrc);

		//if (pHackerResSrc && pHackerResSrc->is_stereo())
		//{
		//	if (pHackerResDst && pHackerResDst->stereoAllowed)
		//	{
		//		if (!pHackerResDst->is_stereo())
		//		{
		//			//pHackerTexDst->dirty = false;
		//			pHackerResDst->deferred_stereoize();
		//		}
		//		//else
		//			//pHackerTexDst->dirty = true;
		//		if (pHackerResSrc->m_rt_stereo_mode == RenderTargetStereoMode::Duplication)
		//		{
		//			mOrigContext1->CopyResource(pOrigResourceDst, pOrigResourceSrc);
		//			mOrigContext1->CopyResource(pHackerResDst->rightResource, pHackerResSrc->rightResource);
		//		}
		//		else
		//			mOrigContext1->CopyResource(pOrigResourceDst, pOrigResourceSrc);
		//	}
		//	else {
		//		if (pHackerResSrc->m_rt_stereo_mode == RenderTargetStereoMode::Duplication)
		//			mOrigContext1->CopyResource(pOrigResourceDst, pOrigResourceSrc);
		//		else
		//		{
		//			for (UINT mip = 0; mip < pHackerResSrc->mip_levels; mip++)
		//				mOrigContext1->CopySubresourceRegion(pOrigResourceDst, mip, 0, 0, 0, pOrigResourceSrc, mip, nullptr);
		//		}
		//	}
		//}
		//else {
		//	if (pHackerResDst)
		//	{
		//		if (pHackerResDst->is_stereo())
		//		{
		//			if (pHackerResDst->m_rt_stereo_mode == RenderTargetStereoMode::Duplication)
		//			{
		//				mOrigContext1->CopyResource(pOrigResourceDst, pOrigResourceSrc);
		//				mOrigContext1->CopyResource(pHackerResDst->rightResource, pOrigResourceSrc);
		//			}
		//			else {
		//				for (UINT mip = 0; mip < pHackerResDst->mip_levels; mip++) {
		//					mOrigContext1->CopySubresourceRegion(pOrigResourceDst, mip, 0, 0, 0, pOrigResourceSrc, mip, nullptr);
		//					mOrigContext1->CopySubresourceRegion(pOrigResourceDst, (mip + (pHackerResDst->array_size * pHackerResDst->mip_levels)), 0, 0, 0, pOrigResourceSrc, mip, nullptr);
		//				}
		//			}
		//		}
		//		else
		//		{
		//			if (pHackerResDst->m_rt_stereo_mode == RenderTargetStereoMode::Array)
		//			{
		//				for (UINT mip = 0; mip < pHackerResDst->mip_levels; mip++)
		//					mOrigContext1->CopySubresourceRegion(pOrigResourceDst, mip, 0, 0, 0, pOrigResourceSrc, mip, nullptr);
		//			}else
		//				mOrigContext1->CopyResource(pOrigResourceDst, pOrigResourceSrc);
		//			//pHackerTexDst->dirty = true;
		//		}
		//	}
		//	else
		//		mOrigContext1->CopyResource(pOrigResourceDst, pOrigResourceSrc);
		//}
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::UpdateSubresource(THIS_
	/* [annotation] */
	__in  ID3D11Resource *pDstResource,
	/* [annotation] */
	__in  UINT DstSubresource,
	/* [annotation] */
	__in_opt  const D3D11_BOX *pDstBox,
	/* [annotation] */
	__in  const void *pSrcData,
	/* [annotation] */
	__in  UINT SrcRowPitch,
	/* [annotation] */
	__in  UINT SrcDepthPitch)
{
	ID3D11Resource *pOrigResourceDst = pDstResource;
		HackerResource *pHackerResDst = nullptr;
	//	Profiling::State profiling_state_query_interface;
		//if (Profiling::mode == Profiling::Mode::SUMMARY)
			//Profiling::start(&profiling_state_query_interface);
		HRESULT hr = pDstResource->QueryInterface(IID_HackerResource, (void**)&pHackerResDst);
	//	if (Profiling::mode == Profiling::Mode::SUMMARY)
			//Profiling::end(&profiling_state_query_interface, &Profiling::dm_query_hackertex_overhead);
		if (!FAILED(hr) && pHackerResDst)
		{
			LogDebug("  UpdateSubresource stereo \n");
			pOrigResourceDst = pHackerResDst->origResource;
			if (pHackerResDst->is_stereo())
			{
				if (pHackerResDst->rightResource)
					mOrigContext1->UpdateSubresource(pHackerResDst->rightResource, DstSubresource, pDstBox, pSrcData, SrcRowPitch, SrcDepthPitch);
				else
					mOrigContext1->UpdateSubresource(pOrigResourceDst, (DstSubresource + (pHackerResDst->array_size * pHackerResDst->mip_levels)), pDstBox, pSrcData, SrcRowPitch, SrcDepthPitch);
			}
			//else
				//pHackerTexDst->dirty = true;
		}
	 mOrigContext1->UpdateSubresource(pOrigResourceDst, DstSubresource, pDstBox, pSrcData, SrcRowPitch,
		SrcDepthPitch);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::CopyStructureCount(THIS_
	/* [annotation] */
	__in  ID3D11Buffer *pDstBuffer,
	/* [annotation] */
	__in  UINT DstAlignedByteOffset,
	/* [annotation] */
	__in  ID3D11UnorderedAccessView *pSrcView)
{
	ID3D11Buffer* pRealDstBuffer = pDstBuffer;
	HackerUnorderedAccessView* pHackerSrcView = reinterpret_cast<HackerUnorderedAccessView*>(pSrcView);
	ID3D11UnorderedAccessView* pRealSrcView = pHackerSrcView->mOrigUnorderedAccessView;
	HackerResource* pHackerResDst = nullptr;
	HRESULT hr = pDstBuffer->QueryInterface(IID_HackerResource, (void**)&pHackerResDst);
	if (!FAILED(hr) && pHackerResDst)
	{
		LogDebug("  CopyStructureCount hacker buffer \n");
		pRealDstBuffer = pHackerResDst->wrappedBuffer->mOrigBuffer;
		if (pHackerResDst->wrappedBuffer->is_stereo() || (pHackerSrcView->is_stereo() && pHackerResDst->wrappedBuffer->stereoAllowed))
		{
			LogDebug("  Duplicate CopyStructureCount \n");

			if (!pHackerResDst->wrappedBuffer->is_stereo())
				pHackerResDst->wrappedBuffer->deferred_stereoize(mHackerContext);

			mOrigContext1->CopyStructureCount(pHackerResDst->wrappedBuffer->mRightBuffer, DstAlignedByteOffset, pHackerSrcView->is_stereo() ? pHackerSrcView->get(Eye::Right) : pRealSrcView);
		}
	}
	mOrigContext1->CopyStructureCount(pRealDstBuffer, DstAlignedByteOffset, pRealSrcView);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::ClearUnorderedAccessViewUint(THIS_
	/* [annotation] */
	__in  ID3D11UnorderedAccessView *pUnorderedAccessView,
	/* [annotation] */
	__in  const UINT Values[4])
{
	ID3D11UnorderedAccessView *pOrigView = pUnorderedAccessView;
	HackerUnorderedAccessView *pHackerUnorderedAccessView = reinterpret_cast<HackerUnorderedAccessView*>(pUnorderedAccessView);
	if (pHackerUnorderedAccessView)
	{
		pOrigView = pHackerUnorderedAccessView->mOrigUnorderedAccessView;
		if (pHackerUnorderedAccessView->mRightUnorderedAccessView)
			mOrigContext1->ClearUnorderedAccessViewUint(pHackerUnorderedAccessView->mRightUnorderedAccessView, Values);
	}
	mOrigContext1->ClearUnorderedAccessViewUint(pOrigView, Values);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::ClearUnorderedAccessViewFloat(THIS_
	/* [annotation] */
	__in  ID3D11UnorderedAccessView *pUnorderedAccessView,
	/* [annotation] */
	__in  const FLOAT Values[4])
{
	ID3D11UnorderedAccessView *pOrigView = pUnorderedAccessView;
	HackerUnorderedAccessView *pHackerUnorderedAccessView = reinterpret_cast<HackerUnorderedAccessView*>(pUnorderedAccessView);
	if (pHackerUnorderedAccessView)
	{
		pOrigView = pHackerUnorderedAccessView->mOrigUnorderedAccessView;
		if (pHackerUnorderedAccessView->mRightUnorderedAccessView)
			mOrigContext1->ClearUnorderedAccessViewFloat(pHackerUnorderedAccessView->mRightUnorderedAccessView, Values);
	}
	mOrigContext1->ClearUnorderedAccessViewFloat(pOrigView, Values);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::ClearDepthStencilView(THIS_
	/* [annotation] */
	__in  ID3D11DepthStencilView *pDepthStencilView,
	/* [annotation] */
	__in  UINT ClearFlags,
	/* [annotation] */
	__in  FLOAT Depth,
	/* [annotation] */
	__in  UINT8 Stencil)
{
	ID3D11DepthStencilView* pOrigDepthStencilView = pDepthStencilView;
	HackerDepthStencilView *pDepthStencilWrapper = reinterpret_cast<HackerDepthStencilView*>(pDepthStencilView);
	if (pDepthStencilWrapper)
	{
		pOrigDepthStencilView = pDepthStencilWrapper->mOrigDepthStencilView;
		if (pDepthStencilWrapper->mRightDepthStencilView)
			mOrigContext1->ClearDepthStencilView(pDepthStencilWrapper->mRightDepthStencilView, ClearFlags, Depth, Stencil);
	}
	mOrigContext1->ClearDepthStencilView(pOrigDepthStencilView, ClearFlags, Depth, Stencil);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::GenerateMips(THIS_
	/* [annotation] */
	__in  ID3D11ShaderResourceView *pShaderResourceView)
{
	ID3D11ShaderResourceView *pOrigShaderResourceView = pShaderResourceView;
	HackerShaderResourceView *pHackerView = reinterpret_cast<HackerShaderResourceView*>(pShaderResourceView);
		pOrigShaderResourceView = pHackerView->mOrigShaderResourceView;
		if (pHackerView->is_stereo())
			mOrigContext1->GenerateMips(pHackerView->mRightShaderResourceView);

	mOrigContext1->GenerateMips(pOrigShaderResourceView);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::SetResourceMinLOD(THIS_
	/* [annotation] */
	__in  ID3D11Resource *pResource,
	FLOAT MinLOD)
{
	ID3D11Resource *pOrigResource = pResource;
		HackerResource *pHackerRes = nullptr;
	//	Profiling::State profiling_state_query_interface;
		//if (Profiling::mode == Profiling::Mode::SUMMARY)
			//Profiling::start(&profiling_state_query_interface);
		HRESULT hr = pResource->QueryInterface(IID_HackerResource, (void**)&pHackerRes);
		//if (Profiling::mode == Profiling::Mode::SUMMARY)
			//Profiling::end(&profiling_state_query_interface, &Profiling::dm_query_hackertex_overhead);
		if (!FAILED(hr) && pHackerRes)
		{
			pOrigResource = pHackerRes->origResource;
			if (pHackerRes->rightResource)
				mOrigContext1->SetResourceMinLOD(pHackerRes->rightResource, MinLOD);
		}
	mOrigContext1->SetResourceMinLOD(pOrigResource, MinLOD);
}

STDMETHODIMP_(FLOAT) HackerContextDirectModeProxy::GetResourceMinLOD(THIS_
	/* [annotation] */
	__in  ID3D11Resource *pResource)
{
	ID3D11Resource *pOrigResource = pResource;
		HackerResource *pHackerRes = nullptr;
	//	Profiling::State profiling_state_query_interface;
		//if (Profiling::mode == Profiling::Mode::SUMMARY)
		//	Profiling::start(&profiling_state_query_interface);
		HRESULT hr = pResource->QueryInterface(IID_HackerResource, (void**)&pHackerRes);
		//if (Profiling::mode == Profiling::Mode::SUMMARY)
			//Profiling::end(&profiling_state_query_interface, &Profiling::dm_query_hackertex_overhead);
		if (!FAILED(hr) && pHackerRes)
			pOrigResource = pHackerRes->origResource;

	return mOrigContext1->GetResourceMinLOD(pOrigResource);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::ResolveSubresource(THIS_
	/* [annotation] */
	__in  ID3D11Resource *pDstResource,
	/* [annotation] */
	__in  UINT DstSubresource,
	/* [annotation] */
	__in  ID3D11Resource *pSrcResource,
	/* [annotation] */
	__in  UINT SrcSubresource,
	/* [annotation] */
	__in  DXGI_FORMAT Format)
{

	ID3D11Resource *pOrigResourceSrc = pSrcResource;
	ID3D11Resource *pOrigResourceDst = pDstResource;
	HackerResource *pHackerResSrc = nullptr;
	HackerResource *pHackerResDst = nullptr;
	HRESULT hr = pSrcResource->QueryInterface(IID_HackerResource, (void**)&pHackerResSrc);
	UINT src_right_subresource = SrcSubresource;
	bool src_is_stereo = false;
	ID3D11Resource *pRightResourceSrc = nullptr;
	if (!FAILED(hr) && pHackerResSrc)
	{
		pOrigResourceSrc = pHackerResSrc->origResource;
		pRightResourceSrc = pHackerResSrc->origResource;
		if (pHackerResSrc->is_stereo())
		{
			src_is_stereo = true;
			if (pHackerResSrc->rightResource)
				pRightResourceSrc = pHackerResSrc->rightResource;
			else
				src_right_subresource += (pHackerResSrc->array_size * pHackerResSrc->mip_levels);
		}
	}
	hr = pDstResource->QueryInterface(IID_HackerResource, (void**)&pHackerResDst);
	if (!FAILED(hr) && pHackerResDst) {
		pOrigResourceDst = pHackerResDst->origResource;
		if (pHackerResDst->is_stereo())
		{
			if (pHackerResDst->rightResource)
				mOrigContext1->ResolveSubresource(pHackerResDst->rightResource, DstSubresource, pRightResourceSrc, src_right_subresource, Format);
			else
				mOrigContext1->ResolveSubresource(pOrigResourceDst, (DstSubresource + (pHackerResDst->array_size * pHackerResDst->mip_levels)), pRightResourceSrc, src_right_subresource, Format);
		}
		else if (src_is_stereo && pHackerResDst->stereoAllowed)
		{
			pHackerResDst->deferred_stereoize(mHackerContext);
			if (pHackerResDst->rightResource)
				mOrigContext1->ResolveSubresource(pHackerResDst->rightResource, DstSubresource, pRightResourceSrc, src_right_subresource, Format);
			else
				mOrigContext1->ResolveSubresource(pOrigResourceDst, (DstSubresource + (pHackerResDst->array_size * pHackerResDst->mip_levels)), pRightResourceSrc, src_right_subresource, Format);
		}
	}		
	mOrigContext1->ResolveSubresource(pOrigResourceDst, DstSubresource, pOrigResourceSrc, SrcSubresource,
				Format);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::ExecuteCommandList(THIS_
	/* [annotation] */
	__in  ID3D11CommandList *pCommandList,
	BOOL RestoreContextState)
{
	mOrigContext1->ExecuteCommandList(pCommandList, RestoreContextState);
	
	if (!RestoreContextState) {
		// This is equivalent to calling ClearState() afterwards, so we
		// need to rebind the 3DMigoto resources now. See also
		// FinishCommandList's RestoreDeferredContextState:
		mHackerContext->StateCleared();
	}
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::HSSetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__in_ecount(NumViews)  ID3D11ShaderResourceView *const *ppShaderResourceViews)
{
	SetShaderResources<&ID3D11DeviceContext::HSSetShaderResources>(StartSlot, NumViews, ppShaderResourceViews, &mHackerContext->hs_shader_resources, mHackerContext->hsBoundPerEyeBuffer, mHackerContext->draw_eye);// , &hs_stereo_shader_resources);// , &hs_last_bound_stereo_tex);//, &critical_section_mHackerContext->hs_shader_resources);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::HSSetShader(THIS_
	/* [annotation] */
	__in_opt  ID3D11HullShader *pHullShader,
	/* [annotation] */
	__in_ecount_opt(NumClassInstances)  ID3D11ClassInstance *const *ppClassInstances,
	UINT NumClassInstances)
{
	HackerHullShader* pNewShader = reinterpret_cast<HackerHullShader*>(pHullShader);
	if (pNewShader)
		pNewShader->AddRefGeo11();
	if (mHackerContext->mSetHullShader)
		mHackerContext->mSetHullShader->ReleaseGeo11();
	mHackerContext->mSetHullShader = pNewShader;
	ID3D11HullShader* pRealShader = mHackerContext->SetShader<ID3D11HullShader, HackerHullShader, &ID3D11DeviceContext::HSSetShader>
		(mHackerContext->mSetHullShader, ppClassInstances, NumClassInstances,
			&G->mVisitedHullShaders,
			G->mSelectedHullShader,
			&mHackerContext->mCurrentHullShader);
	if (mHackerContext->mSetHullShader)
	{
		if (mHackerContext->mSetHullShader->mShaderFix) {
			if (mHackerContext->defer_BindStereoHull)
			{
				mHackerContext->defer_BindStereoHull = false;
				mHackerContext->mSetHullShader->BindStereoResourcesForShaderFix(mOrigContext1);
			}
		}
		mHackerContext->mSetRealShaderHS = pRealShader;
		mOrigContext1->HSSetShader(mHackerContext->mSetRealShaderHS, ppClassInstances, NumClassInstances);
	}
	else {
		mHackerContext->mSetRealShaderHS = pRealShader;
		mOrigContext1->HSSetShader(mHackerContext->mSetRealShaderHS, ppClassInstances, NumClassInstances);
	}
	//HackerHullShader* pNewShader = reinterpret_cast<HackerHullShader*>(pHullShader);
	//if (pNewShader)
	//	pNewShader->mOrigShader->AddRef();
	//if (mHackerContext->mSetHullShader)
	//	mHackerContext->mSetHullShader->Release();
	//mHackerContext->mSetHullShader = pNewShader;
	//if (mHackerContext->mSetHullShader) {
	//	if (mHackerContext->mSetHullShader->mShaderFix) {
	//		if (mHackerContext->defer_BindStereoHull)
	//		{
	//			mHackerContext->defer_BindStereoHull = false;
	//			mHackerContext->mSetHullShader->BindStereoResourcesForShaderFix(mOrigContext1);
	//		}
	//	}
	//	/*if (mHackerContext->mSetHullShader->mVPosReg >= 0)
	//	{
	//		mHackerContext->mNumClassInstancesHS = NumClassInstances;
	//		for (UINT i = 0; i < NumClassInstances; i++)
	//			mHackerContext->mSetHullClassInstances[i] = ppClassInstances[i];
	//	}
	//	else*/
	//	//{
	//		mHackerContext->mSetRealShaderHS = mHackerContext->mSetHullShader->mOrigShader;
	//		mOrigContext1->HSSetShader(mHackerContext->mSetRealShaderHS, ppClassInstances, NumClassInstances);
	//	//}
	//}
	//else {
	//	mHackerContext->mSetRealShaderHS = nullptr;
	//	mOrigContext1->HSSetShader(mHackerContext->mSetRealShaderHS, ppClassInstances, NumClassInstances);
	//}
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::HSSetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__in_ecount(NumSamplers)  ID3D11SamplerState *const *ppSamplers)
{
	mOrigContext1->HSSetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::HSSetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__in_ecount(NumBuffers)  ID3D11Buffer *const *ppConstantBuffers)
{
	 mOrigContext1->HSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::DSSetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__in_ecount(NumViews)  ID3D11ShaderResourceView *const *ppShaderResourceViews)
{
	SetShaderResources<&ID3D11DeviceContext::DSSetShaderResources>(StartSlot, NumViews, ppShaderResourceViews, &mHackerContext->ds_shader_resources, mHackerContext->dsBoundPerEyeBuffer, mHackerContext->draw_eye);// , &ds_stereo_shader_resources);// , &ds_last_bound_stereo_tex);//, &critical_section_mHackerContext->ds_shader_resources);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::DSSetShader(THIS_
	/* [annotation] */
	__in_opt  ID3D11DomainShader *pDomainShader,
	/* [annotation] */
	__in_ecount_opt(NumClassInstances)  ID3D11ClassInstance *const *ppClassInstances,
	UINT NumClassInstances)
{
	HackerDomainShader* pNewShader = reinterpret_cast<HackerDomainShader*>(pDomainShader);
	if (pNewShader)
		pNewShader->AddRefGeo11();
	if (mHackerContext->mSetDomainShader)
		mHackerContext->mSetDomainShader->ReleaseGeo11();
	mHackerContext->mSetDomainShader = pNewShader;
	ID3D11DomainShader* pRealShader = mHackerContext->SetShader<ID3D11DomainShader, HackerDomainShader, &ID3D11DeviceContext::DSSetShader>
		(mHackerContext->mSetDomainShader, ppClassInstances, NumClassInstances,
			&G->mVisitedDomainShaders,
			G->mSelectedDomainShader,
			&mHackerContext->mCurrentDomainShader);
	if (mHackerContext->mSetDomainShader)
	{
		if (mHackerContext->mSetDomainShader->mShaderFix) {
			if (mHackerContext->defer_BindStereoDomain)
			{
				mHackerContext->defer_BindStereoDomain = false;
				mHackerContext->mSetDomainShader->BindStereoResourcesForShaderFix(mOrigContext1);
			}
			mHackerContext->mSetRealShaderDS = pRealShader;
			mOrigContext1->DSSetShader(mHackerContext->mSetRealShaderDS, ppClassInstances, NumClassInstances);
		}
		else if (mHackerContext->mSetDomainShader->mVPosReg >= 0)
		{
			mHackerContext->mNumClassInstancesDS = NumClassInstances;
			for (UINT i = 0; i < NumClassInstances; i++)
				mHackerContext->mSetDomainClassInstances[i] = ppClassInstances[i];
		}
		else {
			mHackerContext->mSetRealShaderDS = pRealShader;
			mOrigContext1->DSSetShader(mHackerContext->mSetRealShaderDS, ppClassInstances, NumClassInstances);
		}
	}
	else {
		mHackerContext->mSetRealShaderDS = pRealShader;
		mOrigContext1->DSSetShader(mHackerContext->mSetRealShaderDS, ppClassInstances, NumClassInstances);
	}
	//HackerDomainShader* pNewShader = reinterpret_cast<HackerDomainShader*>(pDomainShader);
	//if (pNewShader)
	//	pNewShader->mOrigShader->AddRef();
	//if (mHackerContext->mSetDomainShader)
	//	mHackerContext->mSetDomainShader->Release();
	//mHackerContext->mSetDomainShader = pNewShader;
	//if (mHackerContext->mSetDomainShader) {
	//	if (mHackerContext->mSetDomainShader->mShaderFix) {
	//		if (mHackerContext->defer_BindStereoDomain)
	//		{
	//			mHackerContext->defer_BindStereoDomain = false;
	//			mHackerContext->mSetDomainShader->BindStereoResourcesForShaderFix(mOrigContext1);
	//		}
	//		mHackerContext->mSetRealShaderDS = mHackerContext->mSetDomainShader->mOrigShader;
	//		mOrigContext1->DSSetShader(mHackerContext->mSetRealShaderDS, ppClassInstances, NumClassInstances);
	//	}
	//	else if (mHackerContext->mSetDomainShader->mVPosReg >= 0)
	//	{
	//		mHackerContext->mNumClassInstancesDS = NumClassInstances;
	//		for (UINT i = 0; i < NumClassInstances; i++)
	//			mHackerContext->mSetDomainClassInstances[i] = ppClassInstances[i];
	//	}
	//	else
	//	{
	//		mHackerContext->mSetRealShaderDS = mHackerContext->mSetDomainShader->mOrigShader;
	//		mOrigContext1->DSSetShader(mHackerContext->mSetRealShaderDS, ppClassInstances, NumClassInstances);
	//	}
	//}
	//else {
	//	mHackerContext->mSetRealShaderDS = nullptr;
	//	mOrigContext1->DSSetShader(mHackerContext->mSetRealShaderDS, ppClassInstances, NumClassInstances);
	//}
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::DSSetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__in_ecount(NumSamplers)  ID3D11SamplerState *const *ppSamplers)
{
	 mOrigContext1->DSSetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::DSSetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__in_ecount(NumBuffers)  ID3D11Buffer *const *ppConstantBuffers)
{
	mOrigContext1->DSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::CSSetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__in_ecount(NumViews)  ID3D11ShaderResourceView *const *ppShaderResourceViews)
{
	if (!mHackerContext->GetHackerDevice())
		return;
	ID3D11ShaderResourceView* const* ppOrigShaderResourceViews = ppShaderResourceViews;
	HackerShaderResourceView* const* ppHackerShaderResourceViews = reinterpret_cast<HackerShaderResourceView* const*>(ppShaderResourceViews);
	if (NumViews > 0 && ppHackerShaderResourceViews)
	{
		for (UINT i = 0; i < NumViews; i++)
		{
			HackerShaderResourceView* newSRV = ppHackerShaderResourceViews[i];
			std::pair<HackerShaderResourceView*, Eye>* existingSRV = &mHackerContext->cs_shader_resources[StartSlot + i];
			if (newSRV)
			{
				newSRV->mOrigShaderResourceView->AddRef();
				if (existingSRV->first)
					existingSRV->first->Release();
				LogDebug(" set shader resource %p \n", newSRV);
				if (newSRV->is_stereo()) {
					LogDebug(" is_stereo \n");
					mHackerContext->shader_resource_views_to_set[i] = newSRV->get(mHackerContext->dispatch_eye);
					existingSRV->second = mHackerContext->dispatch_eye;
				}
				else
					mHackerContext->shader_resource_views_to_set[i] = newSRV->mOrigShaderResourceView;
				existingSRV->first = newSRV;
			}
			else {
				if (existingSRV->first)
					existingSRV->first->Release();
				LogDebug(" null srv \n");
				mHackerContext->shader_resource_views_to_set[i] = nullptr;
				existingSRV->first = nullptr;
			}
		}
		ppOrigShaderResourceViews = mHackerContext->shader_resource_views_to_set.data();
	}
	mOrigContext1->CSSetShaderResources(StartSlot, NumViews, ppOrigShaderResourceViews);
	//<&ID3D11DeviceContext::CSSetShaderResources>(StartSlot, NumViews, ppShaderResourceViews, &mHackerContext->cs_shader_resources, mHackerContext->csBoundPerEyeBuffer, mHackerContext->dispatch_eye);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::CSSetUnorderedAccessViews(THIS_
	/* [annotation] */
	__in_range(0, D3D11_PS_CS_UAV_REGISTER_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_PS_CS_UAV_REGISTER_COUNT - StartSlot)  UINT NumUAVs,
	/* [annotation] */
	__in_ecount(NumUAVs)  ID3D11UnorderedAccessView *const *ppUnorderedAccessViews,
	/* [annotation] */
	__in_ecount(NumUAVs)  const UINT *pUAVInitialCounts)
{
	ID3D11UnorderedAccessView *const*ppOrigUnorderedAccessViews = ppUnorderedAccessViews;
	HackerUnorderedAccessView *const*ppHackerUnorderedAccessViews = reinterpret_cast<HackerUnorderedAccessView*const*>(ppUnorderedAccessViews);
		if (NumUAVs > 0 && ppHackerUnorderedAccessViews)
		{
			for (UINT i = 0; i < NumUAVs; i++)
			{
				HackerUnorderedAccessView *newUAV = ppHackerUnorderedAccessViews[i];
				ID3D11UnorderedAccessView* toSet = nullptr;
				SetUAV *existingUAV = &(mHackerContext->cs_unordered_access_views[StartSlot + i]);
				if (newUAV)
				{
					newUAV->mOrigUnorderedAccessView->AddRef();
					if (existingUAV->pHackerUAV)
						existingUAV->pHackerUAV->Release();
					LogDebug(" set unordered access view %p \n", newUAV);
					if (newUAV->is_stereo()) {
						LogDebug(" is_stereo \n");
						toSet = newUAV->get(mHackerContext->dispatch_eye);
					}
					else 
						toSet = newUAV->mOrigUnorderedAccessView;
					if (pUAVInitialCounts && newUAV->appendConsume)
						existingUAV->UAVInitialCount = pUAVInitialCounts[i];
					else
						existingUAV->UAVInitialCount = -1;
				}
				else {
					if (existingUAV->pHackerUAV)
						existingUAV->pHackerUAV->Release();
					toSet = nullptr;
					existingUAV->UAVInitialCount = -1;
				}

				mHackerContext->unordered_access_views_to_set[i] = toSet;
				existingUAV->pHackerUAV = newUAV;
				existingUAV->pRealUAV = toSet;
			}
			ppOrigUnorderedAccessViews = mHackerContext->unordered_access_views_to_set.data();
		}
	mOrigContext1->CSSetUnorderedAccessViews(StartSlot, NumUAVs, ppOrigUnorderedAccessViews, pUAVInitialCounts);
}
STDMETHODIMP_(void) HackerContextDirectModeProxy::CSSetShader(THIS_
	/* [annotation] */
	__in_opt  ID3D11ComputeShader *pComputeShader,
	/* [annotation] */
	__in_ecount_opt(NumClassInstances)  ID3D11ClassInstance *const *ppClassInstances,
	UINT NumClassInstances)
{
	/*HackerComputeShader* pNewShader = reinterpret_cast<HackerComputeShader*>(pComputeShader);
	if (pNewShader)
		pNewShader->mOrigShader->AddRef();
	if (mHackerContext->mSetComputeShader)
		mHackerContext->mSetComputeShader->Release();
	mHackerContext->mSetComputeShader = pNewShader;
	if (mHackerContext->mSetComputeShader) {
		if (mHackerContext->mSetComputeShader->mShaderFix) {
			if (mHackerContext->defer_BindStereoCompute)
			{
				mHackerContext->defer_BindStereoCompute = false;
				mHackerContext->mSetComputeShader->BindStereoResourcesForShaderFix(mOrigContext1);
			}
		}
		mOrigContext1->CSSetShader(mHackerContext->mSetComputeShader->mOrigShader, ppClassInstances, NumClassInstances);
	}
	else
		mOrigContext1->CSSetShader(pComputeShader, ppClassInstances, NumClassInstances);*/
	HackerComputeShader* pNewShader = reinterpret_cast<HackerComputeShader*>(pComputeShader);
	if (pNewShader)
		pNewShader->AddRefGeo11();
	if (mHackerContext->mSetComputeShader)
		mHackerContext->mSetComputeShader->ReleaseGeo11();
	mHackerContext->mSetComputeShader = pNewShader;
	mOrigContext1->CSSetShader(mHackerContext->SetShader<ID3D11ComputeShader, HackerComputeShader, &ID3D11DeviceContext::CSSetShader>
		(mHackerContext->mSetComputeShader, ppClassInstances, NumClassInstances,
			&G->mVisitedComputeShaders,
			G->mSelectedComputeShader,
			&mHackerContext->mCurrentComputeShader), ppClassInstances, NumClassInstances);
	if (mHackerContext->defer_BindStereoCompute && mHackerContext->mSetComputeShader && mHackerContext->mSetComputeShader->mShaderFix) {
		mHackerContext->defer_BindStereoCompute = false;
		mHackerContext->mSetComputeShader->BindStereoResourcesForShaderFix(mOrigContext1);
	}
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::CSSetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__in_ecount(NumSamplers)  ID3D11SamplerState *const *ppSamplers)
{
	mOrigContext1->CSSetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::CSSetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__in_ecount(NumBuffers)  ID3D11Buffer *const *ppConstantBuffers)
{
	ID3D11Buffer** override_cbs = NULL;

	if (mHackerContext->csBoundPerEyeBuffer && G->StereoParamsCBReg >= 0) {
		if (NumBuffers > G->StereoParamsCBReg - StartSlot) {
			LogDebug("  Game attempted to unbind StereoParams, pinning in slot %i\n", G->StereoParamsCBReg);
			override_cbs = new ID3D11Buffer * [NumBuffers];
			memcpy(override_cbs, ppConstantBuffers, sizeof(ID3D11Buffer*) * NumBuffers);
			override_cbs[G->StereoParamsCBReg - StartSlot] = mHackerContext->csBoundPerEyeBuffer;
			if (ppConstantBuffers[G->StereoParamsCBReg - StartSlot])
				LogDebug("  Game was binding non null cb \n");
		}
	}

	if (override_cbs) {
		mOrigContext1->CSSetConstantBuffers(StartSlot, NumBuffers, override_cbs);
		delete[] override_cbs;
	}
	else {
		mOrigContext1->CSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
	}
	
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::VSGetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__out_ecount(NumBuffers)  ID3D11Buffer **ppConstantBuffers)
{
	mOrigContext1->VSGetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::PSGetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__out_ecount(NumViews)  ID3D11ShaderResourceView **ppShaderResourceViews)
{
		if (NumViews > 0 && ppShaderResourceViews)
		{
			//EnterCriticalSectionPretty(&critical_section_mHackerContext->ps_shader_resources);
			/*UINT i = 0;
			for (auto it = begin(mHackerContext->ps_shader_resources) + StartSlot; it != (begin(mHackerContext->ps_shader_resources) + StartSlot + NumViews); ++it) {
				if ((*it).first)
					(*it).first->AddRef();
				ppShaderResourceViews[i] = reinterpret_cast<ID3D11ShaderResourceView*>((*it).first);
				i++;
			}*/
			UINT x = 0;
			for (UINT i = StartSlot; x < NumViews; i++)
			{
				std::pair<HackerShaderResourceView*, Eye> *pSRV = &mHackerContext->ps_shader_resources[i];
				if (pSRV->first)
					pSRV->first->AddRef();
				ppShaderResourceViews[x] = reinterpret_cast<ID3D11ShaderResourceView*>(pSRV->first);
				x++;
			}
			//ppShaderResourceViews = reinterpret_cast<ID3D11ShaderResourceView**>((mHackerContext->ps_shader_resources.begin() + StartSlot)._Ptr);
			//LeaveCriticalSection(&critical_section_mHackerContext->ps_shader_resources);
		}
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::PSGetShader(THIS_
	/* [annotation] */
	__out  ID3D11PixelShader **ppPixelShader,
	/* [annotation] */
	__out_ecount_opt(*pNumClassInstances)  ID3D11ClassInstance **ppClassInstances,
	/* [annotation] */
	__inout_opt  UINT *pNumClassInstances)
{
	if (mHackerContext->mSetPixelShader && mHackerContext->mSetPixelShader->mScissorRectShaderPermitted)
		GetShader<ID3D11PixelShader, HackerPixelShader, &ID3D11DeviceContext::PSGetShader>(ppPixelShader, ppClassInstances, pNumClassInstances, mHackerContext->mSetPixelShader, &mHackerContext->mSetPixelClassInstances, mHackerContext->mNumClassInstancesPS);
	else
		GetShader<ID3D11PixelShader, HackerPixelShader, &ID3D11DeviceContext::PSGetShader>(ppPixelShader, ppClassInstances, pNumClassInstances, mHackerContext->mSetPixelShader);
	//GetShader<ID3D11PixelShader, HackerPixelShader, &ID3D11DeviceContext::PSGetShader>(ppPixelShader, ppClassInstances, pNumClassInstances, mHackerContext->mSetPixelShader);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::PSGetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__out_ecount(NumSamplers)  ID3D11SamplerState **ppSamplers)
{
	mOrigContext1->PSGetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::VSGetShader(THIS_
	/* [annotation] */
	__out  ID3D11VertexShader **ppVertexShader,
	/* [annotation] */
	__out_ecount_opt(*pNumClassInstances)  ID3D11ClassInstance **ppClassInstances,
	/* [annotation] */
	__inout_opt  UINT *pNumClassInstances)
{
	if (mHackerContext->mSetVertexShader && ((G->dm_hud_detection == 2 && mHackerContext->mSetVertexShader->mHudShader) || (!mHackerContext->mSetVertexShader->mShaderFix && (mHackerContext->mSetVertexShader->mScissorRectShaderPermitted || mHackerContext->mSetVertexShader->mHudShader || mHackerContext->mSetVertexShader->mVPosReg >= 0))))
		GetShader<ID3D11VertexShader, HackerVertexShader, &ID3D11DeviceContext::VSGetShader>(ppVertexShader, ppClassInstances, pNumClassInstances, mHackerContext->mSetVertexShader, &mHackerContext->mSetVertexClassInstances, mHackerContext->mNumClassInstancesVS);
	else
		GetShader<ID3D11VertexShader, HackerVertexShader, &ID3D11DeviceContext::VSGetShader>(ppVertexShader, ppClassInstances, pNumClassInstances, mHackerContext->mSetVertexShader);

	//GetRasterShader<ID3D11VertexShader, HackerVertexShader, &ID3D11DeviceContext::VSGetShader>(ppVertexShader, ppClassInstances, pNumClassInstances, mHackerContext->mSetVertexShader, &mHackerContext->mSetVertexClassInstances, mHackerContext->mNumClassInstancesVS);
	//GetShader<ID3D11VertexShader, HackerVertexShader, &ID3D11DeviceContext::VSGetShader>(ppVertexShader, ppClassInstances, pNumClassInstances, mHackerContext->mSetVertexShader);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::PSGetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__out_ecount(NumBuffers)  ID3D11Buffer **ppConstantBuffers)
{
	mOrigContext1->PSGetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::IAGetInputLayout(THIS_
	/* [annotation] */
	__out  ID3D11InputLayout **ppInputLayout)
{
	 mOrigContext1->IAGetInputLayout(ppInputLayout);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::IAGetVertexBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__out_ecount_opt(NumBuffers)  ID3D11Buffer **ppVertexBuffers,
	/* [annotation] */
	__out_ecount_opt(NumBuffers)  UINT *pStrides,
	/* [annotation] */
	__out_ecount_opt(NumBuffers)  UINT *pOffsets)
{
	 mOrigContext1->IAGetVertexBuffers(StartSlot, NumBuffers, ppVertexBuffers, pStrides, pOffsets);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::IAGetIndexBuffer(THIS_
	/* [annotation] */
	__out_opt  ID3D11Buffer **pIndexBuffer,
	/* [annotation] */
	__out_opt  DXGI_FORMAT *Format,
	/* [annotation] */
	__out_opt  UINT *Offset)
{
	 mOrigContext1->IAGetIndexBuffer(pIndexBuffer, Format, Offset);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::GSGetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__out_ecount(NumBuffers)  ID3D11Buffer **ppConstantBuffers)
{
	mOrigContext1->GSGetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::GSGetShader(THIS_
	/* [annotation] */
	__out  ID3D11GeometryShader **ppGeometryShader,
	/* [annotation] */
	__out_ecount_opt(*pNumClassInstances)  ID3D11ClassInstance **ppClassInstances,
	/* [annotation] */
	__inout_opt  UINT *pNumClassInstances)
{
	if (mHackerContext->mSetGeometryShader && !mHackerContext->mSetGeometryShader->mShaderFix && mHackerContext->mSetGeometryShader->mScissorRectShaderPermitted)
		GetShader<ID3D11GeometryShader, HackerGeometryShader, &ID3D11DeviceContext::GSGetShader>(ppGeometryShader, ppClassInstances, pNumClassInstances, mHackerContext->mSetGeometryShader, &mHackerContext->mSetGeometryClassInstances, mHackerContext->mNumClassInstancesGS);
	else
		GetShader<ID3D11GeometryShader, HackerGeometryShader, &ID3D11DeviceContext::GSGetShader>(ppGeometryShader, ppClassInstances, pNumClassInstances, mHackerContext->mSetGeometryShader);

	//GetShader<ID3D11GeometryShader, HackerGeometryShader, &ID3D11DeviceContext::GSGetShader>(ppGeometryShader, ppClassInstances, pNumClassInstances, mHackerContext->mSetGeometryShader);
	//GetRasterShader<ID3D11GeometryShader, HackerGeometryShader, &ID3D11DeviceContext::GSGetShader>(ppGeometryShader, ppClassInstances, pNumClassInstances, mHackerContext->mSetGeometryShader, &mHackerContext->mSetGeometryClassInstances, mHackerContext->mNumClassInstancesGS);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::IAGetPrimitiveTopology(THIS_
	/* [annotation] */
	__out  D3D11_PRIMITIVE_TOPOLOGY *pTopology)
{
	 mOrigContext1->IAGetPrimitiveTopology(pTopology);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::VSGetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__out_ecount(NumViews)  ID3D11ShaderResourceView **ppShaderResourceViews)
{
		if (NumViews > 0 && ppShaderResourceViews)
		{
			//EnterCriticalSectionPretty(&critical_section_mHackerContext->vs_shader_resources);
			/*UINT i = 0;
			for (auto it = begin(mHackerContext->vs_shader_resources) + StartSlot; it != (begin(mHackerContext->vs_shader_resources) + StartSlot + NumViews); ++it) {
				if ((*it).first)
					(*it).first->AddRef();
				ppShaderResourceViews[i] = reinterpret_cast<ID3D11ShaderResourceView*>((*it).first);
				i++;
			}*/
			UINT x = 0;
			for (UINT i = StartSlot; x < NumViews; i++)
			{
				std::pair<HackerShaderResourceView*, Eye> *pSRV = &mHackerContext->vs_shader_resources[i];
				if (pSRV->first)
					pSRV->first->AddRef();
				ppShaderResourceViews[x] = reinterpret_cast<ID3D11ShaderResourceView*>(pSRV->first);
				x++;
			}
			//ppShaderResourceViews = reinterpret_cast<ID3D11ShaderResourceView**>((mHackerContext->vs_shader_resources.begin() + StartSlot)._Ptr);
			//LeaveCriticalSection(&critical_section_mHackerContext->vs_shader_resources);
		}
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::VSGetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__out_ecount(NumSamplers)  ID3D11SamplerState **ppSamplers)
{
	mOrigContext1->VSGetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::GetPredication(THIS_
	/* [annotation] */
	__out_opt  ID3D11Predicate **ppPredicate,
	/* [annotation] */
	__out_opt  BOOL *pPredicateValue)
{
	 mOrigContext1->GetPredication(ppPredicate, pPredicateValue);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::GSGetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__out_ecount(NumViews)  ID3D11ShaderResourceView **ppShaderResourceViews)
{
		if (NumViews > 0 && ppShaderResourceViews)
		{
			//EnterCriticalSectionPretty(&critical_section_mHackerContext->gs_shader_resources);
			/*UINT i = 0;
			for (auto it = begin(mHackerContext->gs_shader_resources) + StartSlot; it != (begin(mHackerContext->gs_shader_resources) + StartSlot + NumViews); ++it) {
				if ((*it).first)
					(*it).first->AddRef();
				ppShaderResourceViews[i] = reinterpret_cast<ID3D11ShaderResourceView*>((*it).first);
				i++;
			}*/
			UINT x = 0;
			for (UINT i = StartSlot; x < NumViews; i++)
			{
				std::pair<HackerShaderResourceView*, Eye> *pSRV = &mHackerContext->gs_shader_resources[i];
				if (pSRV->first)
					pSRV->first->AddRef();
				ppShaderResourceViews[x] = reinterpret_cast<ID3D11ShaderResourceView*>(pSRV->first);
				x++;
			}
			//ppShaderResourceViews = reinterpret_cast<ID3D11ShaderResourceView**>((mHackerContext->gs_shader_resources.begin() + StartSlot)._Ptr);
			//LeaveCriticalSection(&critical_section_mHackerContext->gs_shader_resources);
		}
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::GSGetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__out_ecount(NumSamplers)  ID3D11SamplerState **ppSamplers)
{
	mOrigContext1->GSGetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::OMGetRenderTargets(THIS_
	/* [annotation] */
	__in_range(0, D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT)  UINT NumViews,
	/* [annotation] */
	__out_ecount_opt(NumViews)  ID3D11RenderTargetView **ppRenderTargetViews,
	/* [annotation] */
	__out_opt  ID3D11DepthStencilView **ppDepthStencilView)
{
		UINT _num_rtvs = D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT;
		if (NumViews > 0)
			_num_rtvs = NumViews;
		if (ppRenderTargetViews)
		{
			//EnterCriticalSectionPretty(&critical_section_mHackerContext->render_targets);
			//UINT i = 0;
			//for (auto it = begin(mHackerContext->render_targets); it != (begin(mHackerContext->render_targets) + _num_rtvs); ++it) {
			//	if (i >= mHackerContext->num_rtvs)
			//		ppRenderTargetViews[i] = nullptr;
			//	else
			//	{
			//		if ((*it))
			//			(*it)->AddRef();
			//		ppRenderTargetViews[i] = reinterpret_cast<ID3D11RenderTargetView*>((*it));
			//	}
			////for (UINT i = 0; i < D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT; i++) {
			//	
			//	i++;
			//}
			for (UINT i = 0; i < _num_rtvs; i++)
			{
				if (i >= mHackerContext->num_rtvs)
					ppRenderTargetViews[i] = nullptr;
				else
				{
					HackerRenderTargetView *pRTV = mHackerContext->render_targets[i];
					if (pRTV)
						pRTV->AddRef();
					ppRenderTargetViews[i] = reinterpret_cast<ID3D11RenderTargetView*>(pRTV);
				}
			}

			//ppRenderTargetViews = reinterpret_cast<ID3D11RenderTargetView**>(mHackerContext->render_targets.begin()._Ptr);
			//LeaveCriticalSection(&critical_section_mHackerContext->render_targets);
		}
		if (ppDepthStencilView) {
			*ppDepthStencilView = reinterpret_cast<ID3D11DepthStencilView*>(mHackerContext->mSetDepthStencilView);
			if (mHackerContext->mSetDepthStencilView)
				mHackerContext->mSetDepthStencilView->AddRef();
		}
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::OMGetRenderTargetsAndUnorderedAccessViews(THIS_
	/* [annotation] */
	__in_range(0, D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT)  UINT NumRTVs,
	/* [annotation] */
	__out_ecount_opt(NumRTVs)  ID3D11RenderTargetView **ppRenderTargetViews,
	/* [annotation] */
	__out_opt  ID3D11DepthStencilView **ppDepthStencilView,
	/* [annotation] */
	__in_range(0, D3D11_PS_CS_UAV_REGISTER_COUNT - 1)  UINT UAVStartSlot,
	/* [annotation] */
	__in_range(0, D3D11_PS_CS_UAV_REGISTER_COUNT - UAVStartSlot)  UINT NumUAVs,
	/* [annotation] */
	__out_ecount_opt(NumUAVs)  ID3D11UnorderedAccessView **ppUnorderedAccessViews)
{
		UINT _num_rtvs = D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT;
		if (NumRTVs > 0)
			_num_rtvs = NumRTVs;
		if (ppRenderTargetViews)
		{
			for (UINT i = 0; i < _num_rtvs; i++)
			{
				if (i >= mHackerContext->num_rtvs)
					ppRenderTargetViews[i] = nullptr;
				else
				{
					HackerRenderTargetView *pRTV = mHackerContext->render_targets[i];
					if (pRTV)
						pRTV->AddRef();
					ppRenderTargetViews[i] = reinterpret_cast<ID3D11RenderTargetView*>(pRTV);
				}
			}
		}
		UINT _num_uavs = mHackerContext->UAVSlotCount;
		if (NumUAVs > 0)
			_num_uavs = NumUAVs;
		if (ppUnorderedAccessViews)
		{
			for (UINT i = 0; i < _num_uavs; i++)
			{
				if (i >= mHackerContext->num_uavs)
					ppUnorderedAccessViews[i] = nullptr;
				else
				{
					HackerUnorderedAccessView *pUAV = mHackerContext->unordered_access_views[i];
					if (pUAV)
						pUAV->AddRef();
					ppUnorderedAccessViews[i] = reinterpret_cast<ID3D11UnorderedAccessView*>(pUAV);
				}
			}
		}
		if (ppDepthStencilView) {
			*ppDepthStencilView = reinterpret_cast<ID3D11DepthStencilView*>(mHackerContext->mSetDepthStencilView);
			if (mHackerContext->mSetDepthStencilView)
				mHackerContext->mSetDepthStencilView->AddRef();
		}
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::OMGetBlendState(THIS_
	/* [annotation] */
	__out_opt  ID3D11BlendState **ppBlendState,
	/* [annotation] */
	__out_opt  FLOAT BlendFactor[4],
	/* [annotation] */
	__out_opt  UINT *pSampleMask)
{
	 mOrigContext1->OMGetBlendState(ppBlendState, BlendFactor, pSampleMask);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::OMGetDepthStencilState(THIS_
	/* [annotation] */
	__out_opt  ID3D11DepthStencilState **ppDepthStencilState,
	/* [annotation] */
	__out_opt  UINT *pStencilRef)
{
	 mOrigContext1->OMGetDepthStencilState(ppDepthStencilState, pStencilRef);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::SOGetTargets(THIS_
	/* [annotation] */
	__in_range(0, D3D11_SO_BUFFER_SLOT_COUNT)  UINT NumBuffers,
	/* [annotation] */
	__out_ecount(NumBuffers)  ID3D11Buffer **ppSOTargets)
{
	 mOrigContext1->SOGetTargets(NumBuffers, ppSOTargets);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::RSGetState(THIS_
	/* [annotation] */
	__out  ID3D11RasterizerState **ppRasterizerState)
{
	if (ppRasterizerState) {
		*ppRasterizerState = mHackerContext->mHackerRasterizerState;
		if (mHackerContext->mHackerRasterizerState)
			mHackerContext->mHackerRasterizerState->mOrigRasterizerState->AddRef();
	}
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::RSGetViewports(THIS_
	/* [annotation] */
	__inout /*_range(0, D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE )*/   UINT *pNumViewports,
	/* [annotation] */
	__out_ecount_opt(*pNumViewports)  D3D11_VIEWPORT *pViewports)
{
		mOrigContext1->RSGetViewports(pNumViewports, pViewports);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::RSGetScissorRects(THIS_
	/* [annotation] */
	__inout /*_range(0, D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE )*/   UINT *pNumRects,
	/* [annotation] */
	__out_ecount_opt(*pNumRects)  D3D11_RECT *pRects)
{
		mOrigContext1->RSGetScissorRects(pNumRects, pRects);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::HSGetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__out_ecount(NumViews)  ID3D11ShaderResourceView **ppShaderResourceViews)
{
		if (NumViews > 0 && ppShaderResourceViews)
		{
			UINT x = 0;
			for (UINT i = StartSlot; x < NumViews; i++)
			{
				std::pair<HackerShaderResourceView*, Eye> *pSRV = &mHackerContext->hs_shader_resources[i];
				if (pSRV->first)
					pSRV->first->AddRef();
				ppShaderResourceViews[x] = reinterpret_cast<ID3D11ShaderResourceView*>(pSRV->first);
				x++;
			}
		}
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::HSGetShader(THIS_
	/* [annotation] */
	__out  ID3D11HullShader **ppHullShader,
	/* [annotation] */
	__out_ecount_opt(*pNumClassInstances)  ID3D11ClassInstance **ppClassInstances,
	/* [annotation] */
	__inout_opt  UINT *pNumClassInstances)
{
	if (mHackerContext->mSetHullShader && mHackerContext->mSetHullShader->mScissorRectShaderPermitted)
		GetShader<ID3D11HullShader, HackerHullShader, &ID3D11DeviceContext::HSGetShader>(ppHullShader, ppClassInstances, pNumClassInstances, mHackerContext->mSetHullShader, &mHackerContext->mSetHullClassInstances, mHackerContext->mNumClassInstancesHS);
	else
		GetShader<ID3D11HullShader, HackerHullShader, &ID3D11DeviceContext::HSGetShader>(ppHullShader, ppClassInstances, pNumClassInstances, mHackerContext->mSetHullShader);
	//GetShader<ID3D11HullShader, HackerHullShader, &ID3D11DeviceContext::HSGetShader>(ppHullShader, ppClassInstances, pNumClassInstances, mHackerContext->mSetHullShader);
	//GetRasterShader<ID3D11HullShader, HackerHullShader, &ID3D11DeviceContext::HSGetShader>(ppHullShader, ppClassInstances, pNumClassInstances, mHackerContext->mSetHullShader, &mHackerContext->mSetHullClassInstances, mHackerContext->mNumClassInstancesHS);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::HSGetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__out_ecount(NumSamplers)  ID3D11SamplerState **ppSamplers)
{
	mOrigContext1->HSGetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::HSGetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__out_ecount(NumBuffers)  ID3D11Buffer **ppConstantBuffers)
{
	mOrigContext1->HSGetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::DSGetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__out_ecount(NumViews)  ID3D11ShaderResourceView **ppShaderResourceViews)
{
		if (NumViews > 0 && ppShaderResourceViews)
		{
			UINT x = 0;
			for (UINT i = StartSlot; x < NumViews; i++)
			{
				std::pair<HackerShaderResourceView*, Eye> *pSRV = &mHackerContext->ds_shader_resources[i];
				if (pSRV->first)
					pSRV->first->AddRef();
				ppShaderResourceViews[x] = reinterpret_cast<ID3D11ShaderResourceView*>(pSRV->first);
				x++;
			}
		}
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::DSGetShader(THIS_
	/* [annotation] */
	__out  ID3D11DomainShader **ppDomainShader,
	/* [annotation] */
	__out_ecount_opt(*pNumClassInstances)  ID3D11ClassInstance **ppClassInstances,
	/* [annotation] */
	__inout_opt  UINT *pNumClassInstances)
{
	GetRasterShader<ID3D11DomainShader, HackerDomainShader, &ID3D11DeviceContext::DSGetShader>(ppDomainShader, ppClassInstances, pNumClassInstances, mHackerContext->mSetDomainShader, &mHackerContext->mSetDomainClassInstances, mHackerContext->mNumClassInstancesDS);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::DSGetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__out_ecount(NumSamplers)  ID3D11SamplerState **ppSamplers)
{
	mOrigContext1->DSGetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::DSGetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__out_ecount(NumBuffers)  ID3D11Buffer **ppConstantBuffers)
{
	mOrigContext1->DSGetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::CSGetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__out_ecount(NumViews)  ID3D11ShaderResourceView **ppShaderResourceViews)
{
		if (NumViews > 0 && ppShaderResourceViews)
		{
			UINT x = 0;
			for (UINT i = StartSlot; x < NumViews; i++)
			{
				std::pair<HackerShaderResourceView*, Eye> *pSRV = &mHackerContext->cs_shader_resources[i];
				if (pSRV->first)
					pSRV->first->AddRef();
				ppShaderResourceViews[x] = reinterpret_cast<ID3D11ShaderResourceView*>(pSRV->first);
				x++;
			}
		}
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::CSGetUnorderedAccessViews(THIS_
	/* [annotation] */
	__in_range(0, D3D11_PS_CS_UAV_REGISTER_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_PS_CS_UAV_REGISTER_COUNT - StartSlot)  UINT NumUAVs,
	/* [annotation] */
	__out_ecount(NumUAVs)  ID3D11UnorderedAccessView **ppUnorderedAccessViews)
{
		if (NumUAVs > 0 && ppUnorderedAccessViews)
		{
			UINT x = 0;
			for (UINT i = StartSlot; x < NumUAVs; i++)
			{
				if (i >= mHackerContext->cs_unordered_access_views.size())
					ppUnorderedAccessViews[x] = nullptr;
				else
				{
					SetUAV* pUAVs = &mHackerContext->cs_unordered_access_views[i];
					if (pUAVs->pHackerUAV)
						pUAVs->pHackerUAV->AddRef();
					ppUnorderedAccessViews[x] = reinterpret_cast<ID3D11UnorderedAccessView*>(pUAVs->pHackerUAV);
				}
				x++;
			}
		}
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::CSGetShader(THIS_
	/* [annotation] */
	__out  ID3D11ComputeShader **ppComputeShader,
	/* [annotation] */
	__out_ecount_opt(*pNumClassInstances)  ID3D11ClassInstance **ppClassInstances,
	/* [annotation] */
	__inout_opt  UINT *pNumClassInstances)
{
	GetShader<ID3D11ComputeShader, HackerComputeShader, &ID3D11DeviceContext::CSGetShader>(ppComputeShader, ppClassInstances, pNumClassInstances, mHackerContext->mSetComputeShader);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::CSGetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__out_ecount(NumSamplers)  ID3D11SamplerState **ppSamplers)
{
	mOrigContext1->CSGetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::CSGetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__out_ecount(NumBuffers)  ID3D11Buffer **ppConstantBuffers)
{
	mOrigContext1->CSGetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::ClearState(THIS)
{
	 mOrigContext1->ClearState();
	 mHackerContext->StateCleared();
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::Flush(THIS)
{
	 mOrigContext1->Flush();
}

STDMETHODIMP_(D3D11_DEVICE_CONTEXT_TYPE) HackerContextDirectModeProxy::GetType(THIS)
{
	return mOrigContext1->GetType();
}

STDMETHODIMP_(UINT) HackerContextDirectModeProxy::GetContextFlags(THIS)
{
	return mOrigContext1->GetContextFlags();
}

STDMETHODIMP HackerContextDirectModeProxy::FinishCommandList(THIS_
	BOOL RestoreDeferredContextState,
	/* [annotation] */
	__out_opt  ID3D11CommandList **ppCommandList)
{
	HRESULT ret = mOrigContext1->FinishCommandList(RestoreDeferredContextState, ppCommandList);
	if (!RestoreDeferredContextState) {
		// This is equivalent to calling ClearState() afterwards, so we
		// need to rebind the 3DMigoto resources now. See also
		// ExecuteCommandList's RestoreContextState:
		mHackerContext->StateCleared();
	}
	return ret;
}

template<void(__stdcall ID3D11DeviceContext::* OrigSetShaderResources)(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView * const *ppShaderResourceViews)>
void HackerContextDirectModeProxy::SwitchShaderResources(std::unordered_map<UINT, std::vector<ID3D11ShaderResourceView*>> * pother_eye_shader_resources)//Eye eye, std::unordered_map<UINT, std::vector<ID3D11ShaderResourceView*>> * pother_eye_shader_resources)//ShaderResources * pother_eye_shader_resources)
{
	for (auto& it : (*pother_eye_shader_resources))
		(mOrigContext1->*OrigSetShaderResources)(it.first, it.second.size(), it.second.data());
}
template<void(__stdcall ID3D11DeviceContext::* OrigSetShaderResources)(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView * const *ppShaderResourceViews)>
void HackerContextDirectModeProxy::SwitchShaderResources(std::vector<std::pair<UINT, std::vector<ID3D11ShaderResourceView*>*>> *pother_eye_shader_resources)//Eye eye, std::unordered_map<UINT, std::vector<ID3D11ShaderResourceView*>> * pother_eye_shader_resources)//ShaderResources * pother_eye_shader_resources)
{
	for (auto& it : (*pother_eye_shader_resources))
		(mOrigContext1->*OrigSetShaderResources)(it.first, it.second->size(), it.second->data());
}
template<void(__stdcall ID3D11DeviceContext::* OrigSetShaderResources)(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView * const *ppShaderResourceViews)>
void HackerContextDirectModeProxy::SwitchShaderResources(std::vector<SwitchSRVsBatch>* pShaderBatches, UINT NumBatches)
{
	for (UINT i = 0; i < NumBatches; i++) {
		SwitchSRVsBatch *pBatch = &(*pShaderBatches)[i];
		(mOrigContext1->*OrigSetShaderResources)(pBatch->startSlot, pBatch->numViews, pBatch->srvs.data());
	}
}
// -----------------------------------------------------------------------------------------------
template <void(__stdcall ID3D11DeviceContext::* OrigSetShaderResources)(THIS_
	UINT StartSlot,
	UINT NumViews,
	ID3D11ShaderResourceView* const* ppShaderResourceViews)>
	void HackerContextDirectModeProxy::BindStereoResources()
{
	if (!mHackerDevice) {
		LogInfo("  error querying device. Can't set NVidia stereo parameter texture.\n");
		return;
	}

	if (G->gForceStereo != 2)
	{
		// Set NVidia stereo texture.
		if (mHackerContext->GetHackerDevice()->mStereoResourceView && G->StereoParamsReg >= 0) {
			LogDebug("  adding NVidia stereo parameter texture to shader resources in slot %i.\n", G->StereoParamsReg);

			(mOrigContext1->*OrigSetShaderResources)(G->StereoParamsReg, 1, &mHackerContext->GetHackerDevice()->mStereoResourceView);
		}
	}
	/*else {
		(mOrigContext1->*OrigSetConstantBuffers)(G->DMEyeAgnosticReg, 1, &mHackerContext->GetHackerDevice()->eye_agnostic_buf);
		if (rendering_eye == Eye::Left)
		(mOrigContext1->*OrigSetConstantBuffers)(G->DMPerEyeReg, 1, &mHackerContext->GetHackerDevice()->mono_left_buf);
		*pBound = BoundBuffers::MonoLeftBound;
	}*/
	// Set constants from ini file if they exist
	if (mHackerContext->GetHackerDevice()->mHackerIniResourceView && G->IniParamsReg >= 0) {
		LogDebug("  adding ini constants as texture to shader resources in slot %i.\n", G->IniParamsReg);

		(mOrigContext1->*OrigSetShaderResources)(G->IniParamsReg, 1, &mHackerContext->GetHackerDevice()->mHackerIniResourceView->mOrigShaderResourceView);
	}
}
template<void(__stdcall ID3D11DeviceContext::* OrigSetSRVs)(UINT StartSlot, UINT NumSRVs, ID3D11ShaderResourceView* const* ppSRVs)>
void HackerContextDirectModeProxy::BindBuffers(ID3D11ShaderResourceView** ppCurrentlyBound, EyeBufferPair* pEyeBufferPair, DrawCallInfoDM* call_info)//, DrawCallInfo* call_info)
{
	if (*ppCurrentlyBound == nullptr)
	{
		(mOrigContext1->*OrigSetSRVs)(G->StereoParamsReg, 1, &pEyeBufferPair->pCurrent);
//		(mOrigContext1->*OrigSetSRVs)(G->DMEyeAgnosticReg, 1, &mHackerContext->GetHackerDevice()->eyeAgnosticSRV);
	}
	else if (*ppCurrentlyBound != pEyeBufferPair->pCurrent)
		(mOrigContext1->*OrigSetSRVs)(G->StereoParamsReg, 1, &pEyeBufferPair->pCurrent);

	if (call_info)
	{
		if (call_info->duplicate)
		{
			mHackerContext->dmPerDrawBufferSwitch[call_info->dmPerDrawBufferSwitchCount] = OrigSetSRVs;
			call_info->dmPerDrawBufferSwitchCount++;
			*ppCurrentlyBound = pEyeBufferPair->pOtherEye;
		}else
			*ppCurrentlyBound = pEyeBufferPair->pCurrent;
	}
	else
		*ppCurrentlyBound = pEyeBufferPair->pCurrent;
}
// This function makes sure that the StereoParams and IniParams resources
// remain pinned whenever the game assigns shader resources:
template <void (__stdcall ID3D11DeviceContext::*OrigSetShaderResources)(THIS_
		UINT StartSlot,
		UINT NumViews,
		ID3D11ShaderResourceView *const *ppShaderResourceViews)>
void HackerContextDirectModeProxy::SetShaderResources(UINT StartSlot, UINT NumViews,
		ID3D11ShaderResourceView *const *ppShaderResourceViews, std::vector<std::pair<HackerShaderResourceView*, Eye>> *shader_resources, ID3D11ShaderResourceView *pCurrentlyBoundBuffer, Eye eye)
{
	if (!mHackerContext->GetHackerDevice())
		return;
	ID3D11ShaderResourceView *const*ppOrigShaderResourceViews = ppShaderResourceViews;
	HackerShaderResourceView *const*ppHackerShaderResourceViews = reinterpret_cast<HackerShaderResourceView*const*>(ppShaderResourceViews);
	if (NumViews > 0 && ppHackerShaderResourceViews)
	{
		for (UINT i = 0; i < NumViews; i++)
		{
			HackerShaderResourceView *newSRV = ppHackerShaderResourceViews[i];
			std::pair<HackerShaderResourceView*, Eye> *existingSRV = &((*shader_resources)[StartSlot + i]);
			if (newSRV)
			{
				newSRV->mOrigShaderResourceView->AddRef();
				if (existingSRV->first)
					existingSRV->first->Release();
				LogDebug(" set shader resource %p \n", newSRV);
				if (newSRV->is_stereo()) {
					LogDebug(" is_stereo \n");
					mHackerContext->shader_resource_views_to_set[i] = newSRV->get(eye);
					existingSRV->second = eye;
				}
				else 
					mHackerContext->shader_resource_views_to_set[i] = newSRV->mOrigShaderResourceView;
				existingSRV->first = newSRV;
			}
			else {
				if (existingSRV->first)
					existingSRV->first->Release();
				LogDebug(" null srv \n");
				mHackerContext->shader_resource_views_to_set[i] = nullptr;
				existingSRV->first = nullptr;
			}
		}
		ppOrigShaderResourceViews = mHackerContext->shader_resource_views_to_set.data();
	}
	(mOrigContext1->*OrigSetShaderResources)(StartSlot, NumViews, ppOrigShaderResourceViews);
}
template<class ID3D11Shader, class HackerShader, void(__stdcall ID3D11DeviceContext::* OrigGetShader)(ID3D11Shader** ppPixelShader, ID3D11ClassInstance** ppClassInstances, UINT* pNumClassInstances)>
void HackerContextDirectModeProxy::GetShader(ID3D11Shader** ppShader, ID3D11ClassInstance** ppClassInstances, UINT* pNumClassInstances, HackerShader* pHackerShader)
{
	ID3D11Shader* pShader;
	(mOrigContext1->*OrigGetShader)(&pShader, ppClassInstances, pNumClassInstances);
	if (pHackerShader) {
		if (pShader != pHackerShader->mOrigShader)
		{
			pHackerShader->mOrigShader->AddRef();
			pShader->Release();
		}
	}
	if (ppShader)
		*ppShader = reinterpret_cast<ID3D11Shader*>(pHackerShader);
}
template<class ID3D11Shader, class HackerShader, void(__stdcall ID3D11DeviceContext::* OrigGetShader)(ID3D11Shader** ppShader, ID3D11ClassInstance** ppClassInstances, UINT* pNumClassInstances)>
void HackerContextDirectModeProxy::GetShader(ID3D11Shader** ppShader, ID3D11ClassInstance** ppClassInstances, UINT* pNumClassInstances, HackerShader* pHackerShader, std::vector<ID3D11ClassInstance*>* pSetClassInstances, UINT NumInstances)
{
	if (ppShader) {
		*ppShader = reinterpret_cast<ID3D11Shader*>(pHackerShader);
		if (pHackerShader)
			pHackerShader->mOrigShader->AddRef();
	}
	if (pNumClassInstances && ppClassInstances)
	{
		*pNumClassInstances = NumInstances;
		for (UINT i = 0; i < NumInstances; i++)
		{
			ID3D11ClassInstance* pInst = (*pSetClassInstances)[i];
			ppClassInstances[i] = pInst;
			if (pInst)
				pInst->AddRef();
		}
	}
}
template<class ID3D11Shader, class HackerShader, void(__stdcall ID3D11DeviceContext::* OrigGetShader)(ID3D11Shader** ppShader, ID3D11ClassInstance** ppClassInstances, UINT* pNumClassInstances)>
void HackerContextDirectModeProxy::GetRasterShader(ID3D11Shader** ppShader, ID3D11ClassInstance** ppClassInstances, UINT* pNumClassInstances, HackerShader* pHackerShader, std::vector<ID3D11ClassInstance*>* pSetClassInstances, UINT NumInstances)
{
	if (pHackerShader && !pHackerShader->mShaderFix && (pHackerShader->mScissorRectShaderPermitted || pHackerShader->mVPosReg >= 0))
		GetShader<ID3D11Shader, HackerShader, OrigGetShader>(ppShader, ppClassInstances, pNumClassInstances, pHackerShader, pSetClassInstances, NumInstances);
	else
		GetShader<ID3D11Shader, HackerShader, OrigGetShader>(ppShader, ppClassInstances, pNumClassInstances, pHackerShader);
}
// The rest of these methods are all the primary code for the tool, Direct3D calls that we override
// in order to replace or modify shaders.

STDMETHODIMP_(void) HackerContextDirectModeProxy::VSSetShader(THIS_
	/* [annotation] */
	__in_opt ID3D11VertexShader *pVertexShader,
	/* [annotation] */
	__in_ecount_opt(NumClassInstances) ID3D11ClassInstance *const *ppClassInstances,
	UINT NumClassInstances)
{
	HackerVertexShader* pNewShader = reinterpret_cast<HackerVertexShader*>(pVertexShader);
	if (pNewShader)
		pNewShader->AddRefGeo11();
	if (mHackerContext->mSetVertexShader)
		mHackerContext->mSetVertexShader->ReleaseGeo11();
	mHackerContext->mSetVertexShader = pNewShader;
	ID3D11VertexShader* pRealShader = mHackerContext->SetShader<ID3D11VertexShader, HackerVertexShader, &ID3D11DeviceContext::VSSetShader>
		(mHackerContext->mSetVertexShader, ppClassInstances, NumClassInstances,
			&G->mVisitedVertexShaders,
			G->mSelectedVertexShader,
			&mHackerContext->mCurrentVertexShader);
	if (mHackerContext->mSetVertexShader)
	{
		if ((mHackerContext->mSetVertexShader->mHudShader && (!mHackerContext->mSetVertexShader->mShaderFix || G->dm_hud_detection == 2)) || (!mHackerContext->mSetVertexShader->mShaderFix && (mHackerContext->mSetVertexShader->mAutoScissorShader || mHackerContext->mSetVertexShader->mVPosReg >= 0)))
		{
			mHackerContext->mNumClassInstancesVS = NumClassInstances;
			for (UINT i = 0; i < NumClassInstances; i++)
				mHackerContext->mSetVertexClassInstances[i] = ppClassInstances[i];
		}else if (mHackerContext->mSetVertexShader->mShaderFix)
		{
			if (mHackerContext->defer_BindStereoVertex)
			{
				mHackerContext->defer_BindStereoVertex = false;
				mHackerContext->mSetVertexShader->BindStereoResourcesForShaderFix(mOrigContext1);
			}
			mHackerContext->mSetRealShaderVS = pRealShader;
			mOrigContext1->VSSetShader(pRealShader, ppClassInstances, NumClassInstances);
		}
		else {
			mHackerContext->mSetRealShaderVS = pRealShader;
			mOrigContext1->VSSetShader(pRealShader, ppClassInstances, NumClassInstances);
		}
	}
	else {
		mHackerContext->mSetRealShaderVS = pRealShader;
		mOrigContext1->VSSetShader(pRealShader, ppClassInstances, NumClassInstances);
	}
	//HackerVertexShader *pNewShader = reinterpret_cast<HackerVertexShader*>(pVertexShader);
	//if (pNewShader)
	//	pNewShader->mOrigShader->AddRef();
	//if (mHackerContext->mSetVertexShader)
	//	mHackerContext->mSetVertexShader->Release();
	//mHackerContext->mSetVertexShader = pNewShader;
	//if (mHackerContext->mSetVertexShader) {
	//	if (mHackerContext->mSetVertexShader->mShaderFix) {
	//		if (mHackerContext->defer_BindStereoVertex)
	//		{
	//			mHackerContext->defer_BindStereoVertex = false;
	//			mHackerContext->mSetVertexShader->BindStereoResourcesForShaderFix(mOrigContext1);
	//		}
	//		mHackerContext->mSetRealShaderVS = mHackerContext->mSetVertexShader->mOrigShader;
	//		mOrigContext1->VSSetShader(mHackerContext->mSetRealShaderVS, ppClassInstances, NumClassInstances);
	//	}else if (mHackerContext->mSetVertexShader->mVPosReg >= 0)
	//	{
	//		mHackerContext->mNumClassInstancesVS = NumClassInstances;
	//		for (UINT i = 0; i < NumClassInstances; i++)
	//			mHackerContext->mSetVertexClassInstances[i] = ppClassInstances[i];
	//	}
	//	else
	//	{
	//		mHackerContext->mSetRealShaderVS = mHackerContext->mSetVertexShader->mOrigShader;
	//		mOrigContext1->VSSetShader(mHackerContext->mSetRealShaderVS, ppClassInstances, NumClassInstances);
	//	}
	//	//mHackerContext->mSetRealShaderVS = mHackerContext->mSetVertexShader->mOrigShader;
	//}
	//else {
	//	mHackerContext->mSetRealShaderVS = nullptr;
	//	mOrigContext1->VSSetShader(mHackerContext->mSetRealShaderVS, ppClassInstances, NumClassInstances);
	//}
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::PSSetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__in_ecount(NumViews) ID3D11ShaderResourceView *const *ppShaderResourceViews)
{
	SetShaderResources<&ID3D11DeviceContext::PSSetShaderResources>(StartSlot, NumViews, ppShaderResourceViews, &mHackerContext->ps_shader_resources, mHackerContext->psBoundPerEyeBuffer, mHackerContext->draw_eye);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::PSSetShader(THIS_
	/* [annotation] */
	__in_opt ID3D11PixelShader *pPixelShader,
	/* [annotation] */
	__in_ecount_opt(NumClassInstances) ID3D11ClassInstance *const *ppClassInstances,
	UINT NumClassInstances)
{
	/*HackerPixelShader* pNewShader = reinterpret_cast<HackerPixelShader*>(pPixelShader);
	if (pNewShader)
		pNewShader->mOrigShader->AddRef();
	if (mHackerContext->mSetPixelShader)
		mHackerContext->mSetPixelShader->Release();
	mHackerContext->mSetPixelShader = pNewShader;
	if (mHackerContext->mSetPixelShader) {
		if (mHackerContext->mSetPixelShader->mShaderFix) {
			if (mHackerContext->defer_BindStereoPixel)
			{
				mHackerContext->defer_BindStereoPixel = false;
				mHackerContext->mSetPixelShader->BindStereoResourcesForShaderFix(mOrigContext1);
			}
		}
		mHackerContext->mSetRealShaderPS = mHackerContext->mSetPixelShader->mOrigShader;
	}
	else
		mHackerContext->mSetRealShaderPS = nullptr;

	mOrigContext1->PSSetShader(mHackerContext->mSetRealShaderPS, ppClassInstances, NumClassInstances);*/
	HackerPixelShader* pNewShader = reinterpret_cast<HackerPixelShader*>(pPixelShader);
	if (pNewShader)
		pNewShader->AddRefGeo11();
	if (mHackerContext->mSetPixelShader)
		mHackerContext->mSetPixelShader->ReleaseGeo11();
	mHackerContext->mSetPixelShader = pNewShader;
	ID3D11PixelShader* pRealShader = mHackerContext->SetShader<ID3D11PixelShader, HackerPixelShader, &ID3D11DeviceContext::PSSetShader>
		(mHackerContext->mSetPixelShader, ppClassInstances, NumClassInstances,
			&G->mVisitedPixelShaders,
			G->mSelectedPixelShader,
			&mHackerContext->mCurrentPixelShader);
	if (mHackerContext->mSetPixelShader)
	{
		if (mHackerContext->GetHackerDevice()->mZBufferResourceView)
		{
			LogDebug("  adding Z buffer to shader resources in slot 126.\n");

			mOrigContext1->PSSetShaderResources(126, 1, &mHackerContext->GetHackerDevice()->mZBufferResourceView);
		}
		if (mHackerContext->mSetPixelShader->mShaderFix) {
			if (mHackerContext->defer_BindStereoPixel)
			{
				mHackerContext->defer_BindStereoPixel = false;
				mHackerContext->mSetPixelShader->BindStereoResourcesForShaderFix(mOrigContext1);
			}
			mHackerContext->mSetRealShaderPS = pRealShader;
			mOrigContext1->PSSetShader(mHackerContext->mSetRealShaderPS, ppClassInstances, NumClassInstances);
		}
		else if (mHackerContext->mSetPixelShader->mScissorRectShaderPermitted)
		{
			mHackerContext->mNumClassInstancesPS = NumClassInstances;
			for (UINT i = 0; i < NumClassInstances; i++)
				mHackerContext->mSetPixelClassInstances[i] = ppClassInstances[i];
		}
		else {
			mHackerContext->mSetRealShaderPS = pRealShader;
			mOrigContext1->PSSetShader(mHackerContext->mSetRealShaderPS, ppClassInstances, NumClassInstances);
		}
	}
	else {
		mHackerContext->mSetRealShaderPS = pRealShader;
		mOrigContext1->PSSetShader(mHackerContext->mSetRealShaderPS, ppClassInstances, NumClassInstances);
	}
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::DrawIndexed(THIS_
	/* [annotation] */
	__in  UINT IndexCount,
	/* [annotation] */
	__in  UINT StartIndexLocation,
	/* [annotation] */
	__in  INT BaseVertexLocation)
{
	DrawContextDM c = DrawContextDM(DrawCall::DrawIndexed, 0, IndexCount, 0, BaseVertexLocation, StartIndexLocation, 0, NULL, 0, mHackerContext->draw_eye, nullptr);
	BeforeDraw(c);

	mOrigContext1->DrawIndexed(IndexCount, StartIndexLocation, BaseVertexLocation);
	if (c.call_info_dm.duplicate)
	{
		SwitchResources(&c.call_info_dm);
		mOrigContext1->DrawIndexed(IndexCount, StartIndexLocation, BaseVertexLocation);
	}		
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::Draw(THIS_
	/* [annotation] */
	__in  UINT VertexCount,
	/* [annotation] */
	__in  UINT StartVertexLocation)
{
	DrawContextDM c = DrawContextDM(DrawCall::Draw, VertexCount, 0, 0, StartVertexLocation, 0, 0, NULL, 0, mHackerContext->draw_eye, nullptr);
	BeforeDraw(c);

	mOrigContext1->Draw(VertexCount, StartVertexLocation);
	if (c.call_info_dm.duplicate)
	{
		SwitchResources(&c.call_info_dm);
		mOrigContext1->Draw(VertexCount, StartVertexLocation);
	}
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::IASetIndexBuffer(THIS_
	/* [annotation] */
	__in_opt ID3D11Buffer *pIndexBuffer,
	/* [annotation] */
	__in DXGI_FORMAT Format,
	/* [annotation] */
	__in  UINT Offset)
{
	mOrigContext1->IASetIndexBuffer(pIndexBuffer, Format, Offset);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::DrawIndexedInstanced(THIS_
	/* [annotation] */
	__in  UINT IndexCountPerInstance,
	/* [annotation] */
	__in  UINT InstanceCount,
	/* [annotation] */
	__in  UINT StartIndexLocation,
	/* [annotation] */
	__in  INT BaseVertexLocation,
	/* [annotation] */
	__in  UINT StartInstanceLocation)
{
	DrawContextDM c = DrawContextDM(DrawCall::DrawIndexedInstanced, 0, IndexCountPerInstance, InstanceCount, BaseVertexLocation, StartIndexLocation, StartInstanceLocation, NULL, 0, mHackerContext->draw_eye, nullptr);
	BeforeDraw(c);

	mOrigContext1->DrawIndexedInstanced(IndexCountPerInstance, InstanceCount, StartIndexLocation,
			BaseVertexLocation, StartInstanceLocation);
	if (c.call_info_dm.duplicate)
	{
		SwitchResources(&c.call_info_dm);
		mOrigContext1->DrawIndexedInstanced(IndexCountPerInstance, InstanceCount, StartIndexLocation,
				BaseVertexLocation, StartInstanceLocation);
	}
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::DrawInstanced(THIS_
	/* [annotation] */
	__in  UINT VertexCountPerInstance,
	/* [annotation] */
	__in  UINT InstanceCount,
	/* [annotation] */
	__in  UINT StartVertexLocation,
	/* [annotation] */
	__in  UINT StartInstanceLocation)
{
	DrawContextDM c = DrawContextDM(DrawCall::DrawInstanced, VertexCountPerInstance, 0, InstanceCount, StartVertexLocation, 0, StartInstanceLocation, NULL, 0, mHackerContext->draw_eye, nullptr);
	BeforeDraw(c);

	mOrigContext1->DrawInstanced(VertexCountPerInstance, InstanceCount, StartVertexLocation, StartInstanceLocation);
	if (c.call_info_dm.duplicate)
	{
		SwitchResources(&c.call_info_dm);
		mOrigContext1->DrawInstanced(VertexCountPerInstance, InstanceCount, StartVertexLocation, StartInstanceLocation);
	}
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::VSSetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__in_ecount(NumViews) ID3D11ShaderResourceView *const *ppShaderResourceViews)
{
	SetShaderResources<&ID3D11DeviceContext::VSSetShaderResources>(StartSlot, NumViews, ppShaderResourceViews, &mHackerContext->vs_shader_resources, mHackerContext->vsBoundPerEyeBuffer, mHackerContext->draw_eye);// , &vs_stereo_shader_resources);// , &vs_last_bound_stereo_tex);//, &critical_section_mHackerContext->render_targets);
}
STDMETHODIMP_(void) HackerContextDirectModeProxy::OMSetRenderTargets(THIS_
	/* [annotation] */
	__in_range(0, D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT)  UINT NumViews,
	/* [annotation] */
	__in_ecount_opt(NumViews) ID3D11RenderTargetView *const *ppRenderTargetViews,
	/* [annotation] */
	__in_opt ID3D11DepthStencilView *pDepthStencilView)
{
	Profiling::State profiling_state;
	ID3D11DepthStencilView *pOrigDepthStencilView = NULL;
	HackerDepthStencilView *pHackerDepthStencilView = reinterpret_cast<HackerDepthStencilView*>(pDepthStencilView);
	if (pHackerDepthStencilView)
		pHackerDepthStencilView->mOrigDepthStencilView->AddRef();
	if (mHackerContext->mSetDepthStencilView)
		mHackerContext->mSetDepthStencilView->Release();
	mHackerContext->mSetDepthStencilView = pHackerDepthStencilView;
	ID3D11RenderTargetView *const*ppOrigRenderTargetViews = ppRenderTargetViews;
	HackerUnorderedAccessView** pExistingUAV = nullptr;
	for (UINT i = 0; i < mHackerContext->num_uavs; i++)
	{
		pExistingUAV = &mHackerContext->unordered_access_views[i];
		if ((*pExistingUAV)) {
			(*pExistingUAV)->Release();
			*pExistingUAV = nullptr;
		}
	}
	mHackerContext->num_uavs = 0;
	mHackerContext->stereo_uav_bound = false;
	mHackerContext->mono_uavs_bound = 0;
	//mHackerContext->num_rtvs = NumViews;
	mHackerContext->stereo_rt_bound = false;
	mHackerContext->mono_rtvs_bound = 0;
	mHackerContext->render_target_arrays = true;
	HackerRenderTargetView *const*ppHackerRenderTargetViews = reinterpret_cast<HackerRenderTargetView*const*>(ppRenderTargetViews);
	HackerRenderTargetView** ppExistingRTV = nullptr;
	HackerRenderTargetView* pRTV = nullptr;
	if (NumViews > 0 && ppHackerRenderTargetViews)
	{
		for (UINT i = 0; i < NumViews; i++)
		{
			pRTV = ppHackerRenderTargetViews[i];
			ppExistingRTV = &mHackerContext->render_targets[i];
			if (pRTV)
			{
				pRTV->mOrigRenderTargetView->AddRef();
				if (*ppExistingRTV)
					(*ppExistingRTV)->Release();
				LogDebug(" set render targets %p \n", pRTV);
				mHackerContext->render_targets_left[i] = pRTV->mLeftWindow;
				if (pRTV->mHackerResource)
				{
					if (pRTV->mHackerResource->is_stereo()) {
						if (pRTV->mHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Duplication) {
							mHackerContext->render_target_arrays = false;
							mHackerContext->render_targets_right[i] = pRTV->get_right();
						}
						else {
							mHackerContext->render_targets_array[i] = pRTV->mOrigRenderTargetView;
							mHackerContext->render_targets_right[i] = pRTV->mRightWindow;
						}
						mHackerContext->stereo_rt_bound = true;
					}
					else
					{
						if (pRTV->mHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Duplication)
							mHackerContext->render_target_arrays = false;
						else
							mHackerContext->render_targets_array[i] = pRTV->mOrigRenderTargetView;
						mHackerContext->mono_rtvs_bound++;
						mHackerContext->render_targets_right[i] = nullptr;
					}
				}
				else {
					mHackerContext->render_target_arrays = false;
					mHackerContext->mono_rtvs_bound++;
					mHackerContext->render_targets_right[i] = nullptr;
				}
				*ppExistingRTV = pRTV;
			}
			else {
				if (*ppExistingRTV)
					(*ppExistingRTV)->Release();
				mHackerContext->render_targets_array[i] = nullptr;
				mHackerContext->render_targets_left[i] = nullptr;
				mHackerContext->render_targets_right[i] = nullptr;
				*ppExistingRTV = nullptr;
			}
		}
		for (UINT i = NumViews; i < mHackerContext->num_rtvs; i++)
		{
			ppExistingRTV = &mHackerContext->render_targets[i];
			if ((*ppExistingRTV)) {
				(*ppExistingRTV)->Release();
				*ppExistingRTV = nullptr;
			}
		}
	}
	else
	{
		for (UINT i = 0; i < mHackerContext->num_rtvs; i++)
		{
			ppExistingRTV = &mHackerContext->render_targets[i];
			if ((*ppExistingRTV)) {
				(*ppExistingRTV)->Release();
				*ppExistingRTV = nullptr;
			}
		}
	}
	mHackerContext->num_rtvs = NumViews;
	if (mHackerContext->mono_rtvs_bound || (mHackerContext->mSetDepthStencilView && (!mHackerContext->mSetDepthStencilView->mHackerResource || !mHackerContext->mSetDepthStencilView->mHackerResource->stereoAllowed || (!mHackerContext->mSetDepthStencilView->mHackerResource->is_stereo() && G->deferred_stereo_enable < 2))))
	{
		mHackerContext->draw_eye = Eye::Left;
		if (mHackerContext->mSetDepthStencilView)
		{
			if (!mHackerContext->mSetDepthStencilView->mHackerResource || mHackerContext->mSetDepthStencilView->mHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Duplication)
				mHackerContext->render_target_arrays = false;
			if (mHackerContext->render_target_arrays)
				pOrigDepthStencilView = mHackerContext->mSetDepthStencilView->mOrigDepthStencilView;
			else
				pOrigDepthStencilView = mHackerContext->mSetDepthStencilView->mLeftWindow;
		}
		if (mHackerContext->render_target_arrays)
			ppOrigRenderTargetViews = mHackerContext->render_targets_array.data();
		else
			ppOrigRenderTargetViews = mHackerContext->render_targets_left.data();
	}
	else if (mHackerContext->stereo_rt_bound){
		if (mHackerContext->mSetDepthStencilView)
		{
			if (!mHackerContext->mSetDepthStencilView->mHackerResource->is_stereo())
				mHackerContext->mSetDepthStencilView->deferred_stereoize(mHackerContext);
			if (mHackerContext->mSetDepthStencilView->mHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Duplication)
				mHackerContext->render_target_arrays = false;
			if (mHackerContext->render_target_arrays)
				pOrigDepthStencilView = mHackerContext->mSetDepthStencilView->mOrigDepthStencilView;
			else {
				if (mHackerContext->draw_eye == Eye::Right)
					pOrigDepthStencilView = mHackerContext->mSetDepthStencilView->mRightWindow;
				else
					pOrigDepthStencilView = mHackerContext->mSetDepthStencilView->mLeftWindow;
			}			
		}
		if (mHackerContext->render_target_arrays)
			ppOrigRenderTargetViews = mHackerContext->render_targets_array.data();
		else{
			if (mHackerContext->draw_eye == Eye::Right)
				ppOrigRenderTargetViews = mHackerContext->render_targets_right.data();
			else
				ppOrigRenderTargetViews = mHackerContext->render_targets_left.data();
		}		
	}
	else if (mHackerContext->mSetDepthStencilView){
		if (!mHackerContext->mSetDepthStencilView->is_stereo())
		{
			mHackerContext->draw_eye = Eye::Left;
			if (!mHackerContext->mSetDepthStencilView->mHackerResource || mHackerContext->mSetDepthStencilView->mHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Duplication)
				mHackerContext->render_target_arrays = false;
			if (mHackerContext->render_target_arrays)
				pOrigDepthStencilView = mHackerContext->mSetDepthStencilView->mOrigDepthStencilView;
			else
				pOrigDepthStencilView = mHackerContext->mSetDepthStencilView->mLeftWindow;
		}
		else {
			if (mHackerContext->mSetDepthStencilView->mHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Duplication)
				mHackerContext->render_target_arrays = false;
			if (mHackerContext->render_target_arrays)
				pOrigDepthStencilView = mHackerContext->mSetDepthStencilView->mOrigDepthStencilView;
			else {
				if (mHackerContext->draw_eye == Eye::Right)
					pOrigDepthStencilView = mHackerContext->mSetDepthStencilView->mRightWindow;
				else
					pOrigDepthStencilView = mHackerContext->mSetDepthStencilView->mLeftWindow;
			}
		}
	}
	mOrigContext1->OMSetRenderTargets(NumViews, ppOrigRenderTargetViews, pOrigDepthStencilView);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::OMSetRenderTargetsAndUnorderedAccessViews(THIS_
	/* [annotation] */
	__in  UINT NumRTVs,
	/* [annotation] */
	__in_ecount_opt(NumRTVs) ID3D11RenderTargetView *const *ppRenderTargetViews,
	/* [annotation] */
	__in_opt ID3D11DepthStencilView *pDepthStencilView,
	/* [annotation] */
	__in_range(0, D3D11_PS_CS_UAV_REGISTER_COUNT - 1)  UINT UAVStartSlot,
	/* [annotation] */
	__in  UINT NumUAVs,
	/* [annotation] */
	__in_ecount_opt(NumUAVs) ID3D11UnorderedAccessView *const *ppUnorderedAccessViews,
	/* [annotation] */
	__in_ecount_opt(NumUAVs)  const UINT *pUAVInitialCounts)
{
	Profiling::State profiling_state;
	HackerDepthStencilView *pHackerDepthStencilView = reinterpret_cast<HackerDepthStencilView*>(pDepthStencilView);
	ID3D11DepthStencilView *pOrigDepthStencilView = NULL;
	ID3D11RenderTargetView *const*ppOrigRenderTargetViews = ppRenderTargetViews;
	ID3D11UnorderedAccessView *const*ppOrigUnorderedAccessViews = ppUnorderedAccessViews;
	UINT _NumRTVs = NumRTVs;
	UINT _NumUAVs = NumUAVs;
	bool prev_mono_rt_bound = mHackerContext->mono_rtvs_bound;
	bool prev_render_target_arrays = mHackerContext->render_target_arrays;
	bool prev_uav_bound = (mHackerContext->mono_uavs_bound || mHackerContext->stereo_uav_bound);
	HackerRenderTargetView** ppExistingRTV = nullptr;
	if (NumRTVs != D3D11_KEEP_RENDER_TARGETS_AND_DEPTH_STENCIL)
	{
		mHackerContext->render_target_arrays = true;
		//mHackerContext->num_rtvs = NumRTVs;
		if (pHackerDepthStencilView)
			pHackerDepthStencilView->mOrigDepthStencilView->AddRef();
		if (mHackerContext->mSetDepthStencilView)
			mHackerContext->mSetDepthStencilView->Release();
		mHackerContext->mSetDepthStencilView = pHackerDepthStencilView;
		HackerRenderTargetView *const*ppHackerRenderTargetViews = reinterpret_cast<HackerRenderTargetView*const*>(ppRenderTargetViews);
		mHackerContext->stereo_rt_bound = false;
		mHackerContext->mono_rtvs_bound = 0;
		HackerRenderTargetView* pRTV = nullptr;
		if (NumRTVs > 0 && ppHackerRenderTargetViews)
		{
			for (UINT i = 0; i < NumRTVs; i++)
			{
				pRTV = ppHackerRenderTargetViews[i];
				ppExistingRTV = &mHackerContext->render_targets[i];
				if (pRTV)
				{
					pRTV->mOrigRenderTargetView->AddRef();
					if (*ppExistingRTV)
						(*ppExistingRTV)->Release();
					LogDebug(" set render targets %p \n", pRTV);
					mHackerContext->render_targets_left[i] = pRTV->mLeftWindow;
					if (pRTV->mHackerResource)
					{
						if (pRTV->mHackerResource->is_stereo()) {
							if (pRTV->mHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Duplication) {
								mHackerContext->render_target_arrays = false;
								mHackerContext->render_targets_right[i] = pRTV->get_right();
							}
							else {
								mHackerContext->render_targets_array[i] = pRTV->mOrigRenderTargetView;
								mHackerContext->render_targets_right[i] = pRTV->mRightWindow;
							}
							mHackerContext->stereo_rt_bound = true;
						}
						else
						{
							if (pRTV->mHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Duplication)
								mHackerContext->render_target_arrays = false;
							else
								mHackerContext->render_targets_array[i] = pRTV->mOrigRenderTargetView;
							mHackerContext->mono_rtvs_bound++;
							mHackerContext->render_targets_right[i] = nullptr;
						}
					}
					else {
						mHackerContext->render_target_arrays = false;
						mHackerContext->mono_rtvs_bound++;
						mHackerContext->render_targets_right[i] = nullptr;
					}
					*ppExistingRTV = pRTV;
				}
				else {
					if (*ppExistingRTV)
						(*ppExistingRTV)->Release();
					mHackerContext->render_targets_array[i] = nullptr;
					mHackerContext->render_targets_left[i] = nullptr;
					mHackerContext->render_targets_right[i] = nullptr;
					*ppExistingRTV = nullptr;
				}
			}
			for (UINT i = NumRTVs; i < mHackerContext->num_rtvs; i++)
			{
				ppExistingRTV = &mHackerContext->render_targets[i];
				if ((*ppExistingRTV)) {
					(*ppExistingRTV)->Release();
					*ppExistingRTV = nullptr;
				}
			}
		}
		else
		{
			for (UINT i = 0; i < mHackerContext->num_rtvs; i++)
			{
				ppExistingRTV = &mHackerContext->render_targets[i];
				if ((*ppExistingRTV)) {
					(*ppExistingRTV)->Release();
					*ppExistingRTV = nullptr;
				}
			}
		}
		mHackerContext->num_rtvs = NumRTVs;
	}
	else {
		if (mHackerContext->num_rtvs > UAVStartSlot)
		{
			for (UINT i = UAVStartSlot; i < mHackerContext->num_rtvs; i++)
			{
				ppExistingRTV = &mHackerContext->render_targets[i];
				if ((*ppExistingRTV)) {
					(*ppExistingRTV)->Release();
					*ppExistingRTV = nullptr;
				}
			}
			mHackerContext->num_rtvs = UAVStartSlot;
		}
	}
	HackerUnorderedAccessView** ppExistingUAV = nullptr;
	if (NumUAVs != D3D11_KEEP_UNORDERED_ACCESS_VIEWS)
	{
		//mHackerContext->num_uavs = NumUAVs;
		mHackerContext->uav_start_slot = UAVStartSlot;
		//if (pUAVInitialCounts)
		//	mHackerContext->uav_initial_counts = *pUAVInitialCounts;
		//else
		//	mHackerContext->uav_initial_counts = -1;
		mHackerContext->stereo_uav_bound = false;
		mHackerContext->mono_uavs_bound = 0;
		HackerUnorderedAccessView *const*ppHackerUnorderedAccessViews = reinterpret_cast<HackerUnorderedAccessView*const*>(ppUnorderedAccessViews);
		HackerUnorderedAccessView* pUAV = nullptr;
		if (NumUAVs > 0 && ppHackerUnorderedAccessViews)
		{
			for (UINT i = 0; i < NumUAVs; i++)
			{
				pUAV = ppHackerUnorderedAccessViews[i];
				ppExistingUAV = &mHackerContext->unordered_access_views[i];
				if (pUAV)
				{
					pUAV->mOrigUnorderedAccessView->AddRef();
					if (*ppExistingUAV)
						(*ppExistingUAV)->Release();
					LogDebug(" set unordered access view %p \n", pUAV);
					mHackerContext->unordered_access_views_left[i] = pUAV->mOrigUnorderedAccessView;
					if (pUAV->mHackerResource)
					{
						if (pUAV->mHackerResource->is_stereo()) {
							//if (pUAV->mHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Duplication) {
								//mHackerContext->render_target_arrays = false;
								mHackerContext->unordered_access_views_right[i] = pUAV->get_right();
							//}
							//else {
							//	mHackerContext->unordered_access_views_array[i] = pUAV->mOrigUnorderedAccessView;
							//	mHackerContext->unordered_access_views_right[i] = pUAV->mRightWindow;
							//}
							mHackerContext->stereo_uav_bound = true;
						}
						else
						{
							//if (pUAV->mHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Duplication)
						//		mHackerContext->render_target_arrays = false;
						//	else
							//	mHackerContext->unordered_access_views_array[i] = pUAV->mOrigUnorderedAccessView;
							mHackerContext->mono_uavs_bound++;
							mHackerContext->unordered_access_views_right[i] = nullptr;
						}
					}
					else {
						//mHackerContext->render_target_arrays = false;
						mHackerContext->mono_uavs_bound++;
						mHackerContext->unordered_access_views_right[i] = nullptr;
					}
					*ppExistingUAV = pUAV;
					if (pUAVInitialCounts && pUAV->appendConsume)
						mHackerContext->uav_initial_counts[i] = pUAVInitialCounts[i];
					else
						mHackerContext->uav_initial_counts[i] = -1;
				}
				else {
					if (*ppExistingUAV)
						(*ppExistingUAV)->Release();
					//mHackerContext->unordered_access_views_array[i] = nullptr;
					mHackerContext->unordered_access_views_left[i] = nullptr;
					mHackerContext->unordered_access_views_right[i] = nullptr;
					*ppExistingUAV = nullptr;
					mHackerContext->uav_initial_counts[i] = -1;
				}
			}
			for (UINT i = NumUAVs; i < mHackerContext->num_uavs; i++)
			{
				ppExistingUAV = &mHackerContext->unordered_access_views[i];
				if ((*ppExistingUAV)) {
					(*ppExistingUAV)->Release();
					*ppExistingUAV = nullptr;
				}
			}
		}
		else
		{
			for (UINT i = 0; i < mHackerContext->num_uavs; i++)
			{
				ppExistingUAV = &mHackerContext->unordered_access_views[i];
				if ((*ppExistingUAV)) {
					(*ppExistingUAV)->Release();
					*ppExistingUAV = nullptr;
				}
			}
		}
		mHackerContext->num_uavs = NumUAVs;
	}
	else {
		if (mHackerContext->num_rtvs > UAVStartSlot && mHackerContext->num_uavs > 0)
		{
			for (UINT i = UAVStartSlot; i < min(UAVStartSlot + mHackerContext->num_uavs, mHackerContext->num_rtvs); i++)
			{
				ppExistingUAV = &mHackerContext->unordered_access_views[i];
				if ((*ppExistingUAV)) {
					(*ppExistingUAV)->Release();
					*ppExistingUAV = nullptr;
				}
			}
			mHackerContext->num_uavs -= min(mHackerContext->num_uavs, (mHackerContext->num_rtvs - UAVStartSlot));
			mHackerContext->uav_start_slot = mHackerContext->num_rtvs;
		}
	}
	if ((mHackerContext->mono_rtvs_bound || mHackerContext->mono_uavs_bound) || (mHackerContext->mSetDepthStencilView && (!mHackerContext->mSetDepthStencilView->mHackerResource || !mHackerContext->mSetDepthStencilView->mHackerResource->stereoAllowed || (!mHackerContext->mSetDepthStencilView->mHackerResource->is_stereo() && G->deferred_stereo_enable < 2))))
	{
		mHackerContext->draw_eye = Eye::Left;
		if (_NumRTVs == D3D11_KEEP_RENDER_TARGETS_AND_DEPTH_STENCIL)
		{
			if (mHackerContext->draw_eye == Eye::Right)
			{
				if (!prev_render_target_arrays || prev_mono_rt_bound)
				{
					_NumRTVs = mHackerContext->num_rtvs;
					if (mHackerContext->render_target_arrays)
					{
						if (mHackerContext->mSetDepthStencilView)
							pOrigDepthStencilView = mHackerContext->mSetDepthStencilView->mOrigDepthStencilView;
						ppOrigRenderTargetViews = mHackerContext->render_targets_array.data();
					}
					else {
						if (mHackerContext->mSetDepthStencilView)
							pOrigDepthStencilView = mHackerContext->mSetDepthStencilView->mLeftWindow;
						ppOrigRenderTargetViews = mHackerContext->render_targets_left.data();
					}
				}	
			}
		}
		else {
			if (mHackerContext->mSetDepthStencilView)
			{
				if (!mHackerContext->mSetDepthStencilView->mHackerResource || mHackerContext->mSetDepthStencilView->mHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Duplication)
					mHackerContext->render_target_arrays = false;
				if (mHackerContext->render_target_arrays)
					pOrigDepthStencilView = mHackerContext->mSetDepthStencilView->mOrigDepthStencilView;
				else
					pOrigDepthStencilView = mHackerContext->mSetDepthStencilView->mLeftWindow;
			}
			if (mHackerContext->render_target_arrays)
				ppOrigRenderTargetViews = mHackerContext->render_targets_array.data();
			else
				ppOrigRenderTargetViews = mHackerContext->render_targets_left.data();
		}
		if (_NumUAVs == D3D11_KEEP_UNORDERED_ACCESS_VIEWS)
		{
			if (mHackerContext->draw_eye == Eye::Right)
			{
				if (prev_uav_bound)
				{
					_NumUAVs = mHackerContext->num_uavs;
					ppOrigUnorderedAccessViews = mHackerContext->unordered_access_views_left.data();
				}
			}
		}
		else
			ppOrigUnorderedAccessViews = mHackerContext->unordered_access_views_left.data();
	}
	else if (mHackerContext->stereo_rt_bound || mHackerContext->stereo_uav_bound)
	{
		if (_NumRTVs != D3D11_KEEP_RENDER_TARGETS_AND_DEPTH_STENCIL)
		{
			if (mHackerContext->mSetDepthStencilView)
			{
				if (!mHackerContext->mSetDepthStencilView->mHackerResource->is_stereo())
					mHackerContext->mSetDepthStencilView->deferred_stereoize(mHackerContext);
				if (mHackerContext->mSetDepthStencilView->mHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Duplication)
					mHackerContext->render_target_arrays = false;
				if (mHackerContext->render_target_arrays)
					pOrigDepthStencilView = mHackerContext->mSetDepthStencilView->mOrigDepthStencilView;
				else {
					if (mHackerContext->draw_eye == Eye::Right)
						pOrigDepthStencilView = mHackerContext->mSetDepthStencilView->mRightWindow;
					else
						pOrigDepthStencilView = mHackerContext->mSetDepthStencilView->mLeftWindow;
				}
			}
			if (mHackerContext->render_target_arrays)
				ppOrigRenderTargetViews = mHackerContext->render_targets_array.data();
			else {
				if (mHackerContext->draw_eye == Eye::Right)
					ppOrigRenderTargetViews = mHackerContext->render_targets_right.data();
				else
					ppOrigRenderTargetViews = mHackerContext->render_targets_left.data();
			}
		}
		if (_NumUAVs != D3D11_KEEP_UNORDERED_ACCESS_VIEWS)
		{
			if (mHackerContext->draw_eye == Eye::Right)
				ppOrigUnorderedAccessViews = mHackerContext->unordered_access_views_right.data();
			else
				ppOrigUnorderedAccessViews = mHackerContext->unordered_access_views_left.data();
		}
	}
	else if (mHackerContext->mSetDepthStencilView) {
		if (!mHackerContext->mSetDepthStencilView->is_stereo())
		{
			mHackerContext->draw_eye = Eye::Left;
			if (!mHackerContext->mSetDepthStencilView->mHackerResource || mHackerContext->mSetDepthStencilView->mHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Duplication)
				mHackerContext->render_target_arrays = false;
			if (mHackerContext->render_target_arrays)
				pOrigDepthStencilView = mHackerContext->mSetDepthStencilView->mOrigDepthStencilView;
			else
				pOrigDepthStencilView = mHackerContext->mSetDepthStencilView->mLeftWindow;
		}
		else {
			if (mHackerContext->mSetDepthStencilView->mHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Duplication)
				mHackerContext->render_target_arrays = false;
			if (mHackerContext->render_target_arrays)
				pOrigDepthStencilView = mHackerContext->mSetDepthStencilView->mOrigDepthStencilView;
			else {
				if (mHackerContext->draw_eye == Eye::Right)
					pOrigDepthStencilView = mHackerContext->mSetDepthStencilView->mRightWindow;
				else
					pOrigDepthStencilView = mHackerContext->mSetDepthStencilView->mLeftWindow;
			}
		}
	}
	mOrigContext1->OMSetRenderTargetsAndUnorderedAccessViews(_NumRTVs, ppOrigRenderTargetViews, pOrigDepthStencilView,
		UAVStartSlot, _NumUAVs, ppOrigUnorderedAccessViews, pUAVInitialCounts);
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::DrawAuto(THIS)
{
	DrawContextDM c = DrawContextDM(DrawCall::DrawAuto, 0, 0, 0, 0, 0, 0, NULL, 0, mHackerContext->draw_eye, nullptr);
	BeforeDraw(c);

	mOrigContext1->DrawAuto();
	if (c.call_info_dm.duplicate)
	{
		SwitchResources(&c.call_info_dm);
		mOrigContext1->DrawAuto();
	}
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::DrawIndexedInstancedIndirect(THIS_
	/* [annotation] */
	__in  ID3D11Buffer *pBufferForArgs,
	/* [annotation] */
	__in  UINT AlignedByteOffsetForArgs)
{
	ID3D11Buffer* pCurrentBuffer = pBufferForArgs;
	ID3D11Buffer* pOtherBuffer = pBufferForArgs;
	HackerResource* pHackerRes = nullptr;
	HackerBuffer* pHackerBuffer = nullptr;
	if (!FAILED(pBufferForArgs->QueryInterface(IID_HackerResource, (void**)&pHackerRes)))
		pHackerBuffer = pHackerRes->wrappedBuffer;
	DrawContextDM c = DrawContextDM(DrawCall::DrawIndexedInstancedIndirect, 0, 0, 0, 0, 0, 0, &pBufferForArgs, AlignedByteOffsetForArgs, mHackerContext->draw_eye, pHackerBuffer);
	BeforeDraw(c);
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
		mOrigContext1->DrawIndexedInstancedIndirect(pOtherBuffer, AlignedByteOffsetForArgs);
	}
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::DrawInstancedIndirect(THIS_
	/* [annotation] */
	__in  ID3D11Buffer *pBufferForArgs,
	/* [annotation] */
	__in  UINT AlignedByteOffsetForArgs)
{
	ID3D11Buffer* pCurrentBuffer = pBufferForArgs;
	ID3D11Buffer* pOtherBuffer = pBufferForArgs;
	HackerResource* pHackerRes = nullptr;
	HackerBuffer* pHackerBuffer = nullptr;
	if (!FAILED(pBufferForArgs->QueryInterface(IID_HackerResource, (void**)&pHackerRes)))
		pHackerBuffer = pHackerRes->wrappedBuffer;
	DrawContextDM c = DrawContextDM(DrawCall::DrawInstancedIndirect, 0, 0, 0, 0, 0, 0, &pBufferForArgs, AlignedByteOffsetForArgs, mHackerContext->draw_eye, pHackerBuffer);
	BeforeDraw(c);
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
		mOrigContext1->DrawInstancedIndirect(pOtherBuffer, AlignedByteOffsetForArgs);
	}
}

STDMETHODIMP_(void) HackerContextDirectModeProxy::ClearRenderTargetView(THIS_
	/* [annotation] */
	__in  ID3D11RenderTargetView *pRenderTargetView,
	/* [annotation] */
	__in  const FLOAT ColorRGBA[4])
{
	ID3D11RenderTargetView *pOrigRenderTargetView = pRenderTargetView;
	HackerRenderTargetView *pHackerRenderTargetView = reinterpret_cast<HackerRenderTargetView*>(pRenderTargetView);
	if (pHackerRenderTargetView)
	{
		pOrigRenderTargetView = pHackerRenderTargetView->mOrigRenderTargetView;
		if (pHackerRenderTargetView->mRightRenderTargetView)
			mOrigContext1->ClearRenderTargetView(pHackerRenderTargetView->mRightRenderTargetView, ColorRGBA);
		mOrigContext1->ClearRenderTargetView(pOrigRenderTargetView, ColorRGBA);
	}
}


// -----------------------------------------------------------------------------
// Sort of HackerContextDirectModeProxy1
//	Requires Win7 Platform Update

// Hierarchy:
//  HackerContextDirectModeProxy <- ID3D11DeviceContext1 <- ID3D11DeviceContext <- ID3D11DeviceChild <- IUnknown


void STDMETHODCALLTYPE HackerContextDirectModeProxy::CopySubresourceRegion1(
	/* [annotation] */
	_In_  ID3D11Resource *pDstResource,
	/* [annotation] */
	_In_  UINT DstSubresource,
	/* [annotation] */
	_In_  UINT DstX,
	/* [annotation] */
	_In_  UINT DstY,
	/* [annotation] */
	_In_  UINT DstZ,
	/* [annotation] */
	_In_  ID3D11Resource *pSrcResource,
	/* [annotation] */
	_In_  UINT SrcSubresource,
	/* [annotation] */
	_In_opt_  const D3D11_BOX *pSrcBox,
	/* [annotation] */
	_In_  UINT CopyFlags)
{
	ID3D11Resource *pOrigResourceSrc = pSrcResource;
	ID3D11Resource *pOrigResourceDst = pDstResource;
	HackerResource *pHackerResSrc = nullptr;
	HackerResource *pHackerResDst = nullptr;
	HRESULT hr = pSrcResource->QueryInterface(IID_HackerResource, (void**)&pHackerResSrc);
	UINT src_right_subresource = SrcSubresource;
	bool src_is_stereo = false;
	ID3D11Resource *pRightResourceSrc = nullptr;
	if (!FAILED(hr) && pHackerResSrc)
	{
		pOrigResourceSrc = pHackerResSrc->origResource;
		pRightResourceSrc = pHackerResSrc->origResource;
		if (pHackerResSrc->is_stereo())
		{
			src_is_stereo = true;
			if (pHackerResSrc->rightResource)
				pRightResourceSrc = pHackerResSrc->rightResource;
			else
				src_right_subresource += (pHackerResSrc->array_size * pHackerResSrc->mip_levels);
		}
	}
	hr = pDstResource->QueryInterface(IID_HackerResource, (void**)&pHackerResDst);
	if (!FAILED(hr) && pHackerResDst) {
		pOrigResourceDst = pHackerResDst->origResource;
		if (pHackerResDst->is_stereo())
		{
			if (pHackerResDst->rightResource)
				mOrigContext1->CopySubresourceRegion1(pHackerResDst->rightResource, DstSubresource, DstX, DstY, DstZ, pRightResourceSrc, src_right_subresource, pSrcBox, CopyFlags);
			else
				mOrigContext1->CopySubresourceRegion1(pOrigResourceDst, (DstSubresource + (pHackerResDst->array_size * pHackerResDst->mip_levels)), DstX, DstY, DstZ, pRightResourceSrc, src_right_subresource, pSrcBox, CopyFlags);
		}
		else if (src_is_stereo && pHackerResDst->stereoAllowed)
		{
			pHackerResDst->deferred_stereoize(mHackerContext);
			if (pHackerResDst->rightResource)
				mOrigContext1->CopySubresourceRegion1(pHackerResDst->rightResource, DstSubresource, DstX, DstY, DstZ, pRightResourceSrc, src_right_subresource, pSrcBox, CopyFlags);
			else
				mOrigContext1->CopySubresourceRegion1(pOrigResourceDst, (DstSubresource + (pHackerResDst->array_size * pHackerResDst->mip_levels)), DstX, DstY, DstZ, pRightResourceSrc, src_right_subresource, pSrcBox, CopyFlags);
		}
	}

	mOrigContext1->CopySubresourceRegion1(pOrigResourceDst, DstSubresource, DstX, DstY, DstZ, pOrigResourceSrc, SrcSubresource, pSrcBox, CopyFlags);
}

void STDMETHODCALLTYPE HackerContextDirectModeProxy::UpdateSubresource1(
	/* [annotation] */
	_In_  ID3D11Resource *pDstResource,
	/* [annotation] */
	_In_  UINT DstSubresource,
	/* [annotation] */
	_In_opt_  const D3D11_BOX *pDstBox,
	/* [annotation] */
	_In_  const void *pSrcData,
	/* [annotation] */
	_In_  UINT SrcRowPitch,
	/* [annotation] */
	_In_  UINT SrcDepthPitch,
	/* [annotation] */
	_In_  UINT CopyFlags)
{
	ID3D11Resource *pOrigResourceDst = pDstResource;
		HackerResource *pHackerResDst = nullptr;
		//Profiling::State profiling_state_query_interface;
		//if (Profiling::mode == Profiling::Mode::SUMMARY)
		//	Profiling::start(&profiling_state_query_interface);
		HRESULT hr = pDstResource->QueryInterface(IID_HackerResource, (void**)&pHackerResDst);
		//if (Profiling::mode == Profiling::Mode::SUMMARY)
			//Profiling::end(&profiling_state_query_interface, &Profiling::dm_query_hackertex_overhead);
		if (!FAILED(hr) && pHackerResDst)
		{
			LogDebug("  UpdateSubresource1 stereo \n");
			pOrigResourceDst = pHackerResDst->origResource;
			if (pHackerResDst->is_stereo())
			{
				if (pHackerResDst->rightResource)
					mOrigContext1->UpdateSubresource1(pHackerResDst->rightResource, DstSubresource, pDstBox, pSrcData, SrcRowPitch, SrcDepthPitch, CopyFlags);
				else
					mOrigContext1->UpdateSubresource1(pOrigResourceDst, (DstSubresource + (pHackerResDst->array_size * pHackerResDst->mip_levels)), pDstBox, pSrcData, SrcRowPitch, SrcDepthPitch, CopyFlags);
			}
			//else
				//pHackerTexDst->dirty = true;
		}
	mOrigContext1->UpdateSubresource1(pOrigResourceDst, DstSubresource, pDstBox, pSrcData, SrcRowPitch, SrcDepthPitch, CopyFlags);

	// TODO: Track resource hash updates
}


void STDMETHODCALLTYPE HackerContextDirectModeProxy::DiscardResource(
	/* [annotation] */
	_In_  ID3D11Resource *pResource)
{
	ID3D11Resource *pOrigResource = pResource;
	HackerResource *pHackerRes = nullptr;
	HRESULT hr = pResource->QueryInterface(IID_HackerResource, (void**)&pHackerRes);
	if (!FAILED(hr) && pHackerRes) {
		pOrigResource = pHackerRes->origResource;
		if (pHackerRes->rightResource)
			mOrigContext1->DiscardResource(pHackerRes->rightResource);
	}
	mOrigContext1->DiscardResource(pOrigResource);
}

void STDMETHODCALLTYPE HackerContextDirectModeProxy::DiscardView(
	/* [annotation] */
	_In_  ID3D11View *pResourceView)
{
	ID3D11View *pOrigResourceView = pResourceView;
	HackerView *pHackerView = nullptr;
	HRESULT hr = pResourceView->QueryInterface(IID_HackerView, (void**)&pHackerView);
	if (!FAILED(hr) && pHackerView)
	{
		pOrigResourceView = pHackerView->origView;
		if (pHackerView->rightView)
			mOrigContext1->DiscardView(pHackerView->rightView);
	}
	mOrigContext1->DiscardView(pOrigResourceView);
}


void STDMETHODCALLTYPE HackerContextDirectModeProxy::VSSetConstantBuffers1(
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  ID3D11Buffer *const *ppConstantBuffers,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  const UINT *pFirstConstant,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  const UINT *pNumConstants)
{
	mOrigContext1->VSSetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}


void STDMETHODCALLTYPE HackerContextDirectModeProxy::HSSetConstantBuffers1(
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  ID3D11Buffer *const *ppConstantBuffers,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  const UINT *pFirstConstant,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  const UINT *pNumConstants)
{
	mOrigContext1->HSSetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}


void STDMETHODCALLTYPE HackerContextDirectModeProxy::DSSetConstantBuffers1(
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  ID3D11Buffer *const *ppConstantBuffers,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  const UINT *pFirstConstant,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  const UINT *pNumConstants)
{
	mOrigContext1->DSSetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}



void STDMETHODCALLTYPE HackerContextDirectModeProxy::GSSetConstantBuffers1(
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  ID3D11Buffer *const *ppConstantBuffers,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  const UINT *pFirstConstant,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  const UINT *pNumConstants)
{
	mOrigContext1->GSSetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}



void STDMETHODCALLTYPE HackerContextDirectModeProxy::PSSetConstantBuffers1(
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  ID3D11Buffer *const *ppConstantBuffers,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  const UINT *pFirstConstant,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  const UINT *pNumConstants)
{
	mOrigContext1->PSSetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}



void STDMETHODCALLTYPE HackerContextDirectModeProxy::CSSetConstantBuffers1(
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  ID3D11Buffer *const *ppConstantBuffers,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  const UINT *pFirstConstant,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  const UINT *pNumConstants)
{
	//mOrigContext1->CSSetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
	ID3D11Buffer** override_cbs = NULL;

	if (mHackerContext->csBoundPerEyeBuffer && G->StereoParamsCBReg >= 0) {
		if (NumBuffers > G->StereoParamsCBReg - StartSlot) {
			LogDebug("  Game attempted to unbind StereoParams, pinning in slot %i\n", G->StereoParamsCBReg);
			override_cbs = new ID3D11Buffer * [NumBuffers];
			memcpy(override_cbs, ppConstantBuffers, sizeof(ID3D11Buffer*) * NumBuffers);
			override_cbs[G->StereoParamsCBReg - StartSlot] = mHackerContext->csBoundPerEyeBuffer;
			if (ppConstantBuffers[G->StereoParamsCBReg - StartSlot])
				LogDebug("  Game was binding non null cb \n");
		}
	}

	if (override_cbs) {
		mOrigContext1->CSSetConstantBuffers1(StartSlot, NumBuffers, override_cbs, pFirstConstant, pNumConstants);
		delete[] override_cbs;
	}
	else {
		mOrigContext1->CSSetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
	}

}



void STDMETHODCALLTYPE HackerContextDirectModeProxy::VSGetConstantBuffers1(
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  ID3D11Buffer **ppConstantBuffers,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  UINT *pFirstConstant,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  UINT *pNumConstants)
{
	mOrigContext1->VSGetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}



void STDMETHODCALLTYPE HackerContextDirectModeProxy::HSGetConstantBuffers1(
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  ID3D11Buffer **ppConstantBuffers,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  UINT *pFirstConstant,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  UINT *pNumConstants)
{
	mOrigContext1->HSGetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}



void STDMETHODCALLTYPE HackerContextDirectModeProxy::DSGetConstantBuffers1(
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  ID3D11Buffer **ppConstantBuffers,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  UINT *pFirstConstant,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  UINT *pNumConstants)
{
	mOrigContext1->DSGetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}


void STDMETHODCALLTYPE HackerContextDirectModeProxy::GSGetConstantBuffers1(
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  ID3D11Buffer **ppConstantBuffers,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  UINT *pFirstConstant,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  UINT *pNumConstants)
{
	mOrigContext1->GSGetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}


void STDMETHODCALLTYPE HackerContextDirectModeProxy::PSGetConstantBuffers1(
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  ID3D11Buffer **ppConstantBuffers,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  UINT *pFirstConstant,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  UINT *pNumConstants)
{
	mOrigContext1->PSGetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}


void STDMETHODCALLTYPE HackerContextDirectModeProxy::CSGetConstantBuffers1(
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  ID3D11Buffer **ppConstantBuffers,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  UINT *pFirstConstant,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  UINT *pNumConstants)
{
	mOrigContext1->CSGetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}


void STDMETHODCALLTYPE HackerContextDirectModeProxy::SwapDeviceContextState(
	/* [annotation] */
	_In_  ID3DDeviceContextState *pState,
	/* [annotation] */
	_Out_opt_  ID3DDeviceContextState **ppPreviousState)
{
	mOrigContext1->SwapDeviceContextState(pState, ppPreviousState);

	// If a game or overlay creates separate context state objects we won't
	// have had a chance to bind the 3DMigoto resources when it was
	// first created, so do so now:
	//Bind3DMigotoResources();
	//mHackerContext->mSetDepthStencilView = nullptr;
		mHackerContext->draw_eye = Eye::Left;
		mHackerContext->dispatch_eye = Eye::Left;
		Bind3DMigotoResources();
	mHackerContext->defer_BindStereoVertex = true;
	mHackerContext->defer_BindStereoPixel = true;
	mHackerContext->defer_BindStereoHull = true;
	mHackerContext->defer_BindStereoGeometry = true;
	mHackerContext->defer_BindStereoDomain = true;
	mHackerContext->defer_BindStereoCompute = true;
}


void STDMETHODCALLTYPE HackerContextDirectModeProxy::ClearView(
	/* [annotation] */
	_In_  ID3D11View *pView,
	/* [annotation] */
	_In_  const FLOAT Color[4],
	/* [annotation] */
	_In_reads_opt_(NumRects)  const D3D11_RECT *pRect,
	UINT NumRects)
{
	ID3D11View* pOrigResourceView = pView;
	HackerView* pHackerView = nullptr;
	HRESULT hr = pView->QueryInterface(IID_HackerView, (void**)&pHackerView);
	if (!FAILED(hr) && pHackerView)
	{
		pOrigResourceView = pHackerView->origView;
		if (pHackerView->rightView)
			mOrigContext1->ClearView(pHackerView->rightView, Color, pRect, NumRects);
	}
	mOrigContext1->ClearView(pOrigResourceView, Color, pRect, NumRects);
}


void STDMETHODCALLTYPE HackerContextDirectModeProxy::DiscardView1(
	/* [annotation] */
	_In_  ID3D11View *pResourceView,
	/* [annotation] */
	_In_reads_opt_(NumRects)  const D3D11_RECT *pRects,
	UINT NumRects)
{
	ID3D11View* pOrigResourceView = pResourceView;
	HackerView* pHackerView = nullptr;
	HRESULT hr = pResourceView->QueryInterface(IID_HackerView, (void**)&pHackerView);
	if (!FAILED(hr) && pHackerView)
	{
		pOrigResourceView = pHackerView->origView;
		if (pHackerView->rightView)
			mOrigContext1->DiscardView1(pHackerView->rightView, pRects, NumRects);
	}
	mOrigContext1->DiscardView1(pOrigResourceView, pRects, NumRects);
}
//void HackerContext::Bind3DMigotoResources()
//{
//	// Third generation of binding the stereo resources. We used to do this
//	// in the SetShader calls, but that was problematic in certain games
//	// like Akiba's Trip that would unbind all resources between then and
//	// the following draw call. We then did this in the draw/dispatch
//	// calls, which was very succesful, but cost a few percent CPU time
//	// which can add up to a significant drop in framerate in CPU bound
//	// games.
//	//
//	// Our new strategy is to bind them when the context is created, then
//	// make sure that they stay bound in the SetShaderResource() calls. We
//	// do this after the SetHackerDevice call because we need mHackerDevice
//	BindStereoResources<&ID3D11DeviceContext::VSSetShaderResources>();
//	BindStereoResources<&ID3D11DeviceContext::HSSetShaderResources>();
//	BindStereoResources<&ID3D11DeviceContext::DSSetShaderResources>();
//	BindStereoResources<&ID3D11DeviceContext::GSSetShaderResources>();
//	BindStereoResources<&ID3D11DeviceContext::PSSetShaderResources>();
//	BindStereoResources<&ID3D11DeviceContext::CSSetShaderResources>();
//}