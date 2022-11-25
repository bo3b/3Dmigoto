#include "HackerContextDirectMode3DV.h"
#include "HackerShader.h"
#include "HackerDepthStencilView.h"
#include "HackerUnorderedAccessView.h"
#include "HackerRenderTargetView.h"
#include "HackerBuffer.h"
#include "HackerShaderResourceView.h"
void HackerContextDirectMode3DV::BeforeDraw(DrawContextDM& data)
{
	Profiling::State profiling_state;
	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::start(&profiling_state);

	if (mHackerDeviceDM3DV->nvapi_set_eye != draw_eye && (stereo_rt_bound || stereo_uav_bound || (mSetDepthStencilView && mSetDepthStencilView->is_stereo())))
	{
		draw_eye = mHackerDeviceDM3DV->nvapi_set_eye;
		if ((stereo_rt_bound || (mSetDepthStencilView && mSetDepthStencilView->is_stereo())) && stereo_uav_bound) {
			if (draw_eye == Eye::Left)
				mActualOrigContext1->OMSetRenderTargetsAndUnorderedAccessViews(num_rtvs, render_targets_left.data(), mLeftDSV, uav_start_slot, num_uavs, unordered_access_views_left.data(), (UINT*)uav_initial_counts.data());
			else
				mActualOrigContext1->OMSetRenderTargetsAndUnorderedAccessViews(num_rtvs, render_targets_right.data(), mRightDSV, uav_start_slot, num_uavs, unordered_access_views_right.data(), (UINT*)uav_initial_counts.data());

		}
		else if ((stereo_rt_bound || (mSetDepthStencilView && mSetDepthStencilView->is_stereo())))
		{
			if (draw_eye == Eye::Left)
				mActualOrigContext1->OMSetRenderTargets(num_rtvs, render_targets_left.data(), mLeftDSV);
			else
				mActualOrigContext1->OMSetRenderTargets(num_rtvs, render_targets_right.data(), mRightDSV);
		}
		else if (stereo_uav_bound)
		{
			if (draw_eye == Eye::Left)
				mActualOrigContext1->OMSetRenderTargetsAndUnorderedAccessViews(D3D11_KEEP_RENDER_TARGETS_AND_DEPTH_STENCIL, nullptr, nullptr, uav_start_slot, num_uavs, unordered_access_views_left.data(), (UINT*)uav_initial_counts.data());
			else
				mActualOrigContext1->OMSetRenderTargetsAndUnorderedAccessViews(D3D11_KEEP_RENDER_TARGETS_AND_DEPTH_STENCIL, nullptr, nullptr, uav_start_slot, num_uavs, unordered_access_views_right.data(), (UINT*)uav_initial_counts.data());
		}
	}

	UINT num_vp = 1;
	UINT num_scissor = 1;
	mActualOrigContext1->RSGetViewports(&num_vp, &mViewport);
	mActualOrigContext1->RSGetScissorRects(&num_scissor, &mScissorRect);
	bool game_res_viewport = false;
	bool partial_scissor = false;
	if (num_vp)
	{
		if (mViewport.Width == G->mResolutionInfo.width && mViewport.Height == G->mResolutionInfo.height)
			game_res_viewport = true;
		if (num_scissor)
		{
			if ((mScissorRect.right - mScissorRect.left) != mViewport.Width || (mScissorRect.bottom - mScissorRect.top) != mViewport.Height || mScissorRect.left != mViewport.TopLeftX || mScissorRect.top != mViewport.TopLeftY)
				partial_scissor = true;
		}
	}
	DepthBufferDetection(data, game_res_viewport, partial_scissor);
	MatrixAnalyzer(game_res_viewport, partial_scissor);
	if (G->hunting == HUNTING_MODE_ENABLED)
	{
		BeforeDrawHunting(data);
		if (!G->fix_enabled) {
			ShadersBeforeDrawFixDisabled(&data);
			goto out_profile;
		}
		switch (G->shader_regex_patch_mode)
		{
		case 2:
		case 3:
		case 4:
		case 5:
			DeferredShaderReplacementBeforeDrawAsync();
			break;
		default:
			DeferredShaderReplacementBeforeDraw();
			break;
		}
	}
	else {
		if (!G->fix_enabled) {
			ShadersBeforeDrawFixDisabled(&data);
			goto out_profile;
		}
		switch (G->shader_regex_patch_mode)
		{
		case 0:
			DeferredShaderReplacementBeforeDraw();
			break;
		case 2:
		case 3:
		case 4:
		case 5:
			DeferredShaderReplacementBeforeDrawAsync();
			break;
		}
	}
	//if (G->dm_auto_scissor_rect)
	//{
	//	UINT scissorCount = 0;
	//	ShadersBeforeDrawAutoScissor(&data, &scissorCount);
	//	if (data.call_info.skip)
	//		goto out_profile;
	//	mContextProxy->RenderTargetsBeforeDraw(&data.call_info_dm);
	//	dmPerEyeBuffers(draw_eye, &data.call_info_dm);
	//	ShadersAfterRenderTargetsAutoScissor(&data, game_res_viewport, (scissorCount == (data.call_info_dm.rasterShaderCount + 1)));
	//}
	//else {
		ShadersBeforeDraw(&data);
		if (data.call_info.skip)
			goto out_profile;
	//}

out_profile:
	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::end(&profiling_state, &Profiling::draw_overhead);
}
void HackerContextDirectMode3DV::ShadersBeforeDrawFixDisabled(DrawContextDM* data)
{
	if (stereo_srv_bound_vs && mSetVertexShader != nullptr && mSetVertexShader->mBoundTextures.size() > 0)
		SwitchShaderResources<&ID3D11DeviceContext::VSSetShaderResources>(&data->call_info_dm, mSetVertexShader, &vs_shader_resources, draw_eye);

	if (stereo_srv_bound_ps && mSetPixelShader != nullptr && mSetPixelShader->mBoundTextures.size() > 0)
		SwitchShaderResources<&ID3D11DeviceContext::PSSetShaderResources>(&data->call_info_dm, mSetPixelShader, &ps_shader_resources, draw_eye);

	if (stereo_srv_bound_hs && mSetHullShader != nullptr && mSetHullShader->mBoundTextures.size() > 0)
		SwitchShaderResources<&ID3D11DeviceContext::HSSetShaderResources>(&data->call_info_dm, mSetHullShader, &hs_shader_resources, draw_eye);

	if (stereo_srv_bound_ds && mSetDomainShader != nullptr && mSetDomainShader->mBoundTextures.size() > 0)
		SwitchShaderResources<&ID3D11DeviceContext::DSSetShaderResources>(&data->call_info_dm, mSetDomainShader, &ds_shader_resources, draw_eye);

	if (stereo_srv_bound_gs && mSetGeometryShader != nullptr && mSetGeometryShader->mBoundTextures.size() > 0)
		SwitchShaderResources<&ID3D11DeviceContext::GSSetShaderResources>(&data->call_info_dm, mSetGeometryShader, &gs_shader_resources, draw_eye);
}
template<void(__stdcall ID3D11DeviceContext::* OrigSetSRVs)(UINT StartSlot, UINT NumSRVs, ID3D11ShaderResourceView* const* ppSRVs)>
static void BindBuffers(HackerContextDirectMode* pContext, ID3D11ShaderResourceView** ppBuffer, ID3D11ShaderResourceView** ppCurrentlyBound)
{
	if (!(*ppBuffer))
	{
		if (pContext->draw_eye == Eye::Left)
			*ppBuffer = pContext->GetHackerDevice()->leftSRV;
		else
			*ppBuffer = pContext->GetHackerDevice()->rightSRV;
	}
	if (*ppCurrentlyBound == nullptr)
		(pContext->GetActualPassThroughOrigContext1()->*OrigSetSRVs)(G->StereoParamsReg, 1, ppBuffer);
	else if (*ppCurrentlyBound != *ppBuffer)
		(pContext->GetActualPassThroughOrigContext1()->*OrigSetSRVs)(G->StereoParamsReg, 1, ppBuffer);

	*ppCurrentlyBound = *ppBuffer;
}
void HackerContextDirectMode3DV::ShadersBeforeDraw(DrawContextDM* data)
{
	ID3D11ShaderResourceView* buffer = nullptr;
	if (mSetVertexShader != nullptr)
	{
		if (mSetVertexShader->mShaderOverride) {
			data->post_commands[0] = &mSetVertexShader->mShaderOverride->post_command_list;
			ProcessShaderOverrideDM(mSetVertexShader->mShaderOverride, false, data);
		}
		if (stereo_srv_bound_vs && mSetVertexShader->mBoundTextures.size() > 0)
			SwitchShaderResources<&ID3D11DeviceContext::VSSetShaderResources>(&data->call_info_dm, mSetVertexShader, &vs_shader_resources, draw_eye);
		if (mSetVertexShader->mShaderFix)
			BindBuffers<&ID3D11DeviceContext::VSSetShaderResources>(this, &buffer, &vsBoundPerEyeBuffer);
	}
	if (mSetPixelShader != nullptr) {
		if (mSetPixelShader->mShaderOverride) {
			data->post_commands[4] = &mSetPixelShader->mShaderOverride->post_command_list;
			ProcessShaderOverrideDM(mSetPixelShader->mShaderOverride, false, data);
		}
		if (stereo_srv_bound_ps && mSetPixelShader->mBoundTextures.size() > 0)
			SwitchShaderResources<&ID3D11DeviceContext::PSSetShaderResources>(&data->call_info_dm, mSetPixelShader, &ps_shader_resources, draw_eye);
		if (mSetPixelShader->mShaderFix)
			BindBuffers<&ID3D11DeviceContext::PSSetShaderResources>(this, &buffer, &psBoundPerEyeBuffer);
	}
	if (mSetHullShader != nullptr)
	{
		if (mSetHullShader->mShaderOverride) {
			data->post_commands[1] = &mSetHullShader->mShaderOverride->post_command_list;
			ProcessShaderOverrideDM(mSetHullShader->mShaderOverride, false, data);
		}
		if (stereo_srv_bound_hs && mSetHullShader->mBoundTextures.size() > 0)
			SwitchShaderResources<&ID3D11DeviceContext::HSSetShaderResources>(&data->call_info_dm, mSetHullShader, &hs_shader_resources, draw_eye);
		if (mSetHullShader->mShaderFix)
			BindBuffers<&ID3D11DeviceContext::HSSetShaderResources>(this, &buffer, &hsBoundPerEyeBuffer);
	}
	if (mSetDomainShader != nullptr)
	{
		if (mSetDomainShader->mShaderOverride) {
			data->post_commands[2] = &mSetDomainShader->mShaderOverride->post_command_list;
			ProcessShaderOverrideDM(mSetDomainShader->mShaderOverride, false, data);
		}
		if (stereo_srv_bound_ds && mSetDomainShader->mBoundTextures.size() > 0)
			SwitchShaderResources<&ID3D11DeviceContext::DSSetShaderResources>(&data->call_info_dm, mSetDomainShader, &ds_shader_resources, draw_eye);
		
		if (mSetDomainShader->mShaderFix)
			BindBuffers<&ID3D11DeviceContext::DSSetShaderResources>(this, &buffer, &dsBoundPerEyeBuffer);
	}
	if (mSetGeometryShader != nullptr)
	{
		if (mSetGeometryShader->mShaderOverride) {
			data->post_commands[3] = &mSetGeometryShader->mShaderOverride->post_command_list;
			ProcessShaderOverrideDM(mSetGeometryShader->mShaderOverride, false, data);
		}
		if (stereo_srv_bound_gs && mSetGeometryShader->mBoundTextures.size() > 0)
			SwitchShaderResources<&ID3D11DeviceContext::GSSetShaderResources>(&data->call_info_dm, mSetGeometryShader, &gs_shader_resources, draw_eye);
		
		if (mSetGeometryShader->mShaderFix)
			BindBuffers<&ID3D11DeviceContext::GSSetShaderResources>(this, &buffer, &gsBoundPerEyeBuffer);
	}
}
bool HackerContextDirectMode3DV::BeforeDispatch(DispatchContextDM* data)
{
	if (mHackerDeviceDM3DV->nvapi_set_eye != dispatch_eye)
		dispatch_eye = mHackerDeviceDM3DV->nvapi_set_eye;
	if (G->hunting == HUNTING_MODE_ENABLED) {
		if (G->DumpUsage)
			RecordComputeShaderStats();
		if (mCurrentComputeShader == G->mSelectedComputeShader) {
			if (G->marking_mode == MarkingMode::SKIP)
				return false;
		}
		if (!G->fix_enabled) {
			if (mSetComputeShader)
			{
				if (stereo_srv_bound_cs && mSetComputeShader->mBoundTextures.size() > 0)
					SwitchSRVsBeforeDispatch();
				if (stereo_uav_bound_cs && mSetComputeShader->mUAVs.size() > 0)
					SwitchUAVsBeforeDispatch();
			}
			return true;
		}
		switch (G->shader_regex_patch_mode)
		{
		case 2:
		case 3:
		case 4:
		case 5:
			DeferredShaderReplacementBeforeDispatchAsync();
			break;
		default:
			DeferredShaderReplacementBeforeDispatch();
			break;
		}
	}
	else {
		if (!G->fix_enabled) {
			if (mSetComputeShader)
			{
				if (stereo_srv_bound_cs && mSetComputeShader->mBoundTextures.size() > 0)
					SwitchSRVsBeforeDispatch();
				if (stereo_uav_bound_cs && mSetComputeShader->mUAVs.size() > 0)
					SwitchUAVsBeforeDispatch();
			}
			return true;
		}
		switch (G->shader_regex_patch_mode)
		{
		case 0:
			DeferredShaderReplacementBeforeDispatch();
			break;
		case 2:
		case 3:
		case 4:
		case 5:
			DeferredShaderReplacementBeforeDispatchAsync();
			break;
		}
	}
	// Override settings?
	if (mSetComputeShader)
	{
		if (mSetComputeShader->mShaderOverride) {
			data->post_commands = &mSetComputeShader->mShaderOverride->post_command_list;
			// XXX: Not using ProcessShaderOverride() as a
			// lot of it's logic doesn't really apply to
			// compute shaders. The main thing we care
			// about is the command list, so just run that:
			RunCommandList(mHackerDeviceDM3DV, this, &mSetComputeShader->mShaderOverride->command_list, &data->call_info, false);
			if (data->call_info.skip)
				return false;
		}
		if (stereo_srv_bound_cs && mSetComputeShader->mBoundTextures.size() > 0)
			SwitchSRVsBeforeDispatch();
		if (stereo_uav_bound_cs && mSetComputeShader->mUAVs.size() > 0)
			SwitchUAVsBeforeDispatch();
		if (mSetComputeShader->mShaderFix)
		{
			ID3D11Buffer* pBuffer = nullptr;
			if (dispatch_eye == Eye::Left)
				pBuffer = mHackerDeviceDM3DV->mono_left_cb;
			else
				pBuffer = mHackerDeviceDM3DV->mono_right_cb;

			if (mHackerDeviceDM3DV->GetHackerContext() == (HackerContextDirectMode*)this) 
			{
				if (mHackerDeviceDM3DV->mono_cb_dirty)
					mHackerDeviceDM3DV->UpdateCBParams();
			}
			else
				cbParamUsed = true;

			if (csBoundPerEyeBuffer == nullptr || csBoundPerEyeBuffer != pBuffer)
				mActualOrigContext1->CSSetConstantBuffers(G->StereoParamsCBReg, 1, &pBuffer);

			csBoundPerEyeBuffer = pBuffer;
		}
	}
	return true;
}
void HackerContextDirectMode3DV::SwitchSRVsBeforeDispatch()
{
	switch_before_draw.startSlot = 0;
	switch_before_draw.numViews = 0;
	int last_emplaced_reg = -2;
	UINT reg = 0;
	UINT i;
	for (i = 0; i < mSetComputeShader->mBoundTextures.size(); i++) {
		reg = mSetComputeShader->mBoundTextures[i];
		if (last_emplaced_reg + 1 != reg)
		{
			if (switch_before_draw.numViews) {
				mActualOrigContext1->CSSetShaderResources(switch_before_draw.startSlot, switch_before_draw.numViews, switch_before_draw.srvs.data());
				switch_before_draw.numViews = 0;
			}
			last_emplaced_reg = -2;
		}
		std::pair<HackerShaderResourceView*, Eye>* pshaderResource = &cs_shader_resources[reg];
		if (pshaderResource->first && pshaderResource->first->is_stereo())
		{
			if (pshaderResource->second != dispatch_eye)
			{
				if (switch_before_draw.numViews == 0)
					switch_before_draw.startSlot = reg;
				switch_before_draw.srvs[switch_before_draw.numViews] = pshaderResource->first->get(dispatch_eye);
				switch_before_draw.numViews++;

				last_emplaced_reg = reg;
			}
			else {
				if (switch_before_draw.numViews)
				{
					mActualOrigContext1->CSSetShaderResources(switch_before_draw.startSlot, switch_before_draw.numViews, switch_before_draw.srvs.data());
					switch_before_draw.numViews = 0;
				}

				last_emplaced_reg = -2;
			}
		}
		else {
			if (switch_before_draw.numViews)
			{
				mActualOrigContext1->CSSetShaderResources(switch_before_draw.startSlot, switch_before_draw.numViews, switch_before_draw.srvs.data());
				switch_before_draw.numViews = 0;
			}
			last_emplaced_reg = -2;
		}
	}
	if (switch_before_draw.numViews)
		mActualOrigContext1->CSSetShaderResources(switch_before_draw.startSlot, switch_before_draw.numViews, switch_before_draw.srvs.data());
}
void HackerContextDirectMode3DV::SwitchUAVsBeforeDispatch()
{
	switch_before_dispatch.startSlot = 0;
	switch_before_dispatch.numViews = 0;
	int last_emplaced_reg = -2;
	UINT i;
	for (i = 0; i < mSetComputeShader->mUAVs.size(); i++) {
		std::pair<UINT, UAVAccess>* pCSUAV = &mSetComputeShader->mUAVs[i];
		if (last_emplaced_reg + 1 != pCSUAV->first)
		{
			if (switch_before_dispatch.numViews) {
				mActualOrigContext1->CSSetUnorderedAccessViews(switch_before_dispatch.startSlot, switch_before_dispatch.numViews, switch_before_dispatch.uavs.data(), (UINT*)switch_before_dispatch.initialCounts.data());
				switch_before_dispatch.numViews = 0;
			}
			last_emplaced_reg = -2;
		}
		SetUAV* pUAV = &cs_unordered_access_views[pCSUAV->first];
		if (pUAV->pHackerUAV && pUAV->pHackerUAV->is_stereo())
		{
			ID3D11UnorderedAccessView* pCurrentUAV = pUAV->pHackerUAV->get(dispatch_eye);
			if (pUAV->pRealUAV != pCurrentUAV)
			{
				pUAV->pRealUAV = pCurrentUAV;
				if (switch_before_dispatch.numViews == 0)
					switch_before_dispatch.startSlot = pCSUAV->first;
				switch_before_dispatch.uavs[switch_before_draw.numViews] = pCurrentUAV;
				switch_before_dispatch.numViews++;

				last_emplaced_reg = pCSUAV->first;
			}
			else {
				if (switch_before_dispatch.numViews)
				{
					mActualOrigContext1->CSSetUnorderedAccessViews(switch_before_dispatch.startSlot, switch_before_dispatch.numViews, switch_before_dispatch.uavs.data(), (UINT*)switch_before_dispatch.initialCounts.data());
					switch_before_dispatch.numViews = 0;
				}

				last_emplaced_reg = -2;
			}
		}
		else {
			if (switch_before_dispatch.numViews)
			{
				mActualOrigContext1->CSSetUnorderedAccessViews(switch_before_dispatch.startSlot, switch_before_dispatch.numViews, switch_before_dispatch.uavs.data(), (UINT*)switch_before_dispatch.initialCounts.data());
				switch_before_dispatch.numViews = 0;
			}
			last_emplaced_reg = -2;
		}
	}
	if (switch_before_dispatch.numViews)
		mActualOrigContext1->CSSetUnorderedAccessViews(switch_before_dispatch.startSlot, switch_before_dispatch.numViews, switch_before_dispatch.uavs.data(), (UINT*)switch_before_dispatch.initialCounts.data());
}
//void HackerContextDirectMode3DV::ShaderUAVsBeforeDraw(DrawCallInfoDM* call_info, HackerShader* pShader)
//{
//	for (UINT i = 0; i < pShader->mUAVs.size(); i++)
//	{
//		std::pair<UINT, UAVAccess>* pUAV = &pShader->mUAVs[i];
//		UINT relativeOffset = pUAV->first - uav_start_slot;
//		HackerUnorderedAccessView* pHackerUAV = unordered_access_views[relativeOffset];
//		if (!pHackerUAV->is_stereo())
//		{
//			if ((pUAV->second & UAVAccess::Read) && (pUAV->second & UAVAccess::Write))
//			{
//				unordered_access_views_right[relativeOffset] = unordered_access_views_left[relativeOffset];
//				//call_info->mono_uav_outputs++;
//				//mMonoUAVWriteAccess[relativeOffset] = (UAVAccess::Read | UAVAccess::Write);
//			}
//			else if (pUAV->second & UAVAccess::Read)
//			{
//				//mono uav read
//				unordered_access_views_right[relativeOffset] = unordered_access_views_left[relativeOffset];
//			}
//			else if (pUAV->second & UAVAccess::Write)
//			{
//				//call_info->mono_uav_outputs++;
//				mMonoUAVWriteAccess[relativeOffset] = (int)UAVAccess::Write;
//			}
//
//		}
//	}
//}
template<void(__stdcall ID3D11DeviceContext::* OrigSetShaderResources)(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView* const* ppShaderResourceViews)>
void HackerContextDirectMode3DV::SwitchShaderResources(DrawCallInfoDM* call_info, HackerShader* pShader, std::vector<std::pair<HackerShaderResourceView*, Eye>>* pshader_resources, Eye eye)
{
	switch_before_draw.startSlot = 0;
	switch_before_draw.numViews = 0;
	int last_emplaced_reg = -2;
	UINT reg = 0;
	UINT i;
	for (i = 0; i < pShader->mBoundTextures.size(); i++) {
		reg = pShader->mBoundTextures[i];
		if (last_emplaced_reg + 1 != reg)
		{
			if (switch_before_draw.numViews) {
				(mActualOrigContext1->*OrigSetShaderResources)(switch_before_draw.startSlot, switch_before_draw.numViews, switch_before_draw.srvs.data());
				switch_before_draw.numViews = 0;
			}
			last_emplaced_reg = -2;
		}
		std::pair<HackerShaderResourceView*, Eye>* pshaderResource = &(*pshader_resources)[reg];
		if (pshaderResource->first && pshaderResource->first->is_stereo())
		{
			if (pshaderResource->second != eye)
			{
				if (switch_before_draw.numViews == 0)
					switch_before_draw.startSlot = reg;
				switch_before_draw.srvs[switch_before_draw.numViews] = pshaderResource->first->get(eye);
				switch_before_draw.numViews++;

				last_emplaced_reg = reg;
			}
			else {
				if (switch_before_draw.numViews)
				{
					(mActualOrigContext1->*OrigSetShaderResources)(switch_before_draw.startSlot, switch_before_draw.numViews, switch_before_draw.srvs.data());
					switch_before_draw.numViews = 0;
				}

				last_emplaced_reg = -2;
			}
		}
		else {
			if (switch_before_draw.numViews)
			{
				(mActualOrigContext1->*OrigSetShaderResources)(switch_before_draw.startSlot, switch_before_draw.numViews, switch_before_draw.srvs.data());
				switch_before_draw.numViews = 0;
			}
			last_emplaced_reg = -2;
		}
	}
	if (switch_before_draw.numViews)
		(mActualOrigContext1->*OrigSetShaderResources)(switch_before_draw.startSlot, switch_before_draw.numViews, switch_before_draw.srvs.data());
}

template<void(__stdcall ID3D11DeviceContext::* OrigSetShaderResources)(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView* const* ppShaderResourceViews)>
void HackerContextDirectMode3DV::SetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView* const* ppShaderResourceViews, std::vector<std::pair<HackerShaderResourceView*, Eye>>* shader_resources, ID3D11ShaderResourceView* pCurrentlyBoundBuffer, Eye eye, bool *pStereoSRVBound)
{
	ID3D11ShaderResourceView** override_srvs = NULL;
	if (!GetHackerDevice())
		return;
	ID3D11ShaderResourceView* const* ppOrigShaderResourceViews = ppShaderResourceViews;
	HackerShaderResourceView* const* ppHackerShaderResourceViews = reinterpret_cast<HackerShaderResourceView* const*>(ppShaderResourceViews);
	if (NumViews > 0 && ppHackerShaderResourceViews)
	{
		for (UINT i = 0; i < NumViews; i++)
		{
			HackerShaderResourceView* newSRV = ppHackerShaderResourceViews[i];
			std::pair<HackerShaderResourceView*, Eye>* existingSRV = &((*shader_resources)[StartSlot + i]);
			if (newSRV)
			{
				newSRV->mOrigShaderResourceView->AddRef();
				if (existingSRV->first)
					existingSRV->first->Release();
				LogDebug(" set shader resource %p \n", newSRV);
				if (newSRV->is_stereo()) {
					LogDebug(" is_stereo \n");
					*pStereoSRVBound = true;
					shader_resource_views_to_set[i] = newSRV->get(eye);
					existingSRV->second = eye;
				}
				else
					shader_resource_views_to_set[i] = newSRV->mOrigShaderResourceView;
				existingSRV->first = newSRV;
			}
			else {
				if (existingSRV->first)
					existingSRV->first->Release();
				LogDebug(" null srv \n");
				shader_resource_views_to_set[i] = nullptr;
				existingSRV->first = nullptr;
			}
		}
		ppOrigShaderResourceViews = shader_resource_views_to_set.data();
	}
	if (G->StereoParamsReg >= 0)
	{
		if ((NumViews > G->StereoParamsReg - StartSlot))
		{
			LogDebug("  Game attempted to unbind StereoParams, pinning in slot %i\n", G->StereoParamsReg);
			override_srvs = new ID3D11ShaderResourceView * [NumViews];
			memcpy(override_srvs, ppOrigShaderResourceViews, sizeof(ID3D11ShaderResourceView*) * NumViews);
			override_srvs[G->StereoParamsReg - StartSlot] = pCurrentlyBoundBuffer;
			if (ppOrigShaderResourceViews[G->StereoParamsReg - StartSlot])
				LogDebug("  Game was binding non null srv \n");
		}
	}

	if (GetHackerDevice()->mHackerIniResourceView && G->IniParamsReg >= 0) {
		if (NumViews > G->IniParamsReg - StartSlot) {
			LogDebug("  Game attempted to unbind IniParams, pinning in slot %i\n", G->IniParamsReg);
			if (!override_srvs) {
				override_srvs = new ID3D11ShaderResourceView * [NumViews];
				memcpy(override_srvs, ppOrigShaderResourceViews, sizeof(ID3D11ShaderResourceView*) * NumViews);
			}
			override_srvs[G->IniParamsReg - StartSlot] = GetHackerDevice()->mHackerIniResourceView->mOrigShaderResourceView;
			if (ppOrigShaderResourceViews[G->IniParamsReg - StartSlot])
				LogDebug("  Game was binding non null srv \n");
		}
	}
	if (override_srvs) {
		(mActualOrigContext1->*OrigSetShaderResources)(StartSlot, NumViews, override_srvs);
		delete[] override_srvs;
	}
	else {
		(mActualOrigContext1->*OrigSetShaderResources)(StartSlot, NumViews, ppOrigShaderResourceViews);
	}
}

void HackerContextDirectMode3DV::StateCleared()
{
	StateClearedCommon();
	stereo_srv_bound_vs = false;
	stereo_srv_bound_ps = false;
	stereo_srv_bound_ds = false;
	stereo_srv_bound_hs = false;
	stereo_srv_bound_gs = false;
	stereo_srv_bound_cs = false;
	stereo_uav_bound_cs = false;
}

HackerContextDirectMode3DV::HackerContextDirectMode3DV(ID3D11Device1* pDevice1, ID3D11DeviceContext1* pContext1, UINT UAVSlotCount) : HackerContextDirectMode(pDevice1, pContext1, UAVSlotCount),
	stereo_srv_bound_vs(false),
	stereo_srv_bound_ps(false),
	stereo_srv_bound_ds(false),
	stereo_srv_bound_hs(false),
	stereo_srv_bound_gs(false),
	stereo_srv_bound_cs(false),
	stereo_uav_bound_cs(false), 
	mLeftDSV(nullptr),
	mRightDSV(nullptr)
{
}

void HackerContextDirectMode3DV::SetHackerDevice(HackerDeviceDirectMode3DV* pDevice)
{
	HackerContextDirectMode::SetHackerDevice(pDevice);
	mHackerDeviceDM3DV = pDevice;
}

void __stdcall HackerContextDirectMode3DV::PSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView* const* ppShaderResourceViews)
{
	SetShaderResources<&ID3D11DeviceContext1::PSSetShaderResources>(StartSlot, NumViews, ppShaderResourceViews, &ps_shader_resources, psBoundPerEyeBuffer, draw_eye, &stereo_srv_bound_ps);
}

void __stdcall HackerContextDirectMode3DV::DrawIndexed(UINT IndexCount, UINT StartIndexLocation, INT BaseVertexLocation)
{
	DrawContextDM c = DrawContextDM(DrawCall::DrawIndexed, 0, IndexCount, 0, BaseVertexLocation, StartIndexLocation, 0, NULL, 0, nullptr);
	BeforeDraw(c);

	if (!c.call_info.skip)
		mActualOrigContext1->DrawIndexed(IndexCount, StartIndexLocation, BaseVertexLocation);
	AfterDraw(c);
}

void __stdcall HackerContextDirectMode3DV::Draw(UINT VertexCount, UINT StartVertexLocation)
{
	DrawContextDM c = DrawContextDM(DrawCall::Draw, VertexCount, 0, 0, StartVertexLocation, 0, 0, NULL, 0, nullptr);
	BeforeDraw(c);

	if (!c.call_info.skip)
		mActualOrigContext1->Draw(VertexCount, StartVertexLocation);
	AfterDraw(c);
}

void __stdcall HackerContextDirectMode3DV::DrawIndexedInstanced(UINT IndexCountPerInstance, UINT InstanceCount, UINT StartIndexLocation, INT BaseVertexLocation, UINT StartInstanceLocation)
{
	DrawContextDM c = DrawContextDM(DrawCall::DrawIndexedInstanced, 0, IndexCountPerInstance, InstanceCount, BaseVertexLocation, StartIndexLocation, StartInstanceLocation, NULL, 0, nullptr);
	BeforeDraw(c);

	if (!c.call_info.skip)
		mActualOrigContext1->DrawIndexedInstanced(IndexCountPerInstance, InstanceCount, StartIndexLocation,
			BaseVertexLocation, StartInstanceLocation);

	AfterDraw(c);
}

void __stdcall HackerContextDirectMode3DV::DrawInstanced(UINT VertexCountPerInstance, UINT InstanceCount, UINT StartVertexLocation, UINT StartInstanceLocation)
{
	DrawContextDM c = DrawContextDM(DrawCall::DrawInstanced, VertexCountPerInstance, 0, InstanceCount, StartVertexLocation, 0, StartInstanceLocation, NULL, 0, nullptr);
	BeforeDraw(c);

	if (!c.call_info.skip)
		mActualOrigContext1->DrawInstanced(VertexCountPerInstance, InstanceCount, StartVertexLocation, StartInstanceLocation);
	
	AfterDraw(c);
}

void __stdcall HackerContextDirectMode3DV::VSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView* const* ppShaderResourceViews)
{
	SetShaderResources<&ID3D11DeviceContext1::VSSetShaderResources>(StartSlot, NumViews, ppShaderResourceViews, &vs_shader_resources, vsBoundPerEyeBuffer, draw_eye, &stereo_srv_bound_vs);
}

void __stdcall HackerContextDirectMode3DV::GSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView* const* ppShaderResourceViews)
{
	SetShaderResources<&ID3D11DeviceContext1::GSSetShaderResources>(StartSlot, NumViews, ppShaderResourceViews, &gs_shader_resources, gsBoundPerEyeBuffer, draw_eye, &stereo_srv_bound_gs);
}

void __stdcall HackerContextDirectMode3DV::OMSetRenderTargets(UINT NumViews, ID3D11RenderTargetView* const* ppRenderTargetViews, ID3D11DepthStencilView* pDepthStencilView)
{
	Profiling::State profiling_state;
	ID3D11DepthStencilView* pOrigDepthStencilView = NULL;
	HackerDepthStencilView* pHackerDepthStencilView = reinterpret_cast<HackerDepthStencilView*>(pDepthStencilView);
	if (pHackerDepthStencilView)
		pHackerDepthStencilView->mOrigDepthStencilView->AddRef();
	if (mSetDepthStencilView)
		mSetDepthStencilView->Release();
	mSetDepthStencilView = pHackerDepthStencilView;
	ID3D11RenderTargetView* const* ppOrigRenderTargetViews = ppRenderTargetViews;
	HackerUnorderedAccessView** pExistingUAV = nullptr;
	for (UINT i = 0; i < num_uavs; i++)
	{
		pExistingUAV = &unordered_access_views[i];
		if ((*pExistingUAV)) {
			(*pExistingUAV)->Release();
			*pExistingUAV = nullptr;
		}
	}
	num_uavs = 0;
	stereo_uav_bound = false;
	mono_uavs_bound = 0;
	stereo_rt_bound = false;
	mono_rtvs_bound = 0;
	HackerRenderTargetView* const* ppHackerRenderTargetViews = reinterpret_cast<HackerRenderTargetView* const*>(ppRenderTargetViews);
	HackerRenderTargetView** ppExistingRTV = nullptr;
	HackerRenderTargetView* pRTV = nullptr;
	if (NumViews > 0 && ppHackerRenderTargetViews)
	{
		for (UINT i = 0; i < NumViews; i++)
		{
			pRTV = ppHackerRenderTargetViews[i];
			ppExistingRTV = &render_targets[i];
			if (pRTV)
			{
				pRTV->mOrigRenderTargetView->AddRef();
				if (*ppExistingRTV)
					(*ppExistingRTV)->Release();
				LogDebug(" set render targets %p \n", pRTV);
				render_targets_left[i] = pRTV->mLeftWindow;
				if (pRTV->mHackerResource)
				{
					if (pRTV->mHackerResource->is_stereo()) {
						render_targets_right[i] = pRTV->get_right();
						stereo_rt_bound = true;
					}
					else 
					{
						mono_rtvs_bound++;
						render_targets_right[i] = pRTV->mLeftWindow;
					}
				}
				else
				{
					mono_rtvs_bound++;
					render_targets_right[i] = pRTV->mLeftWindow;
				}
				*ppExistingRTV = pRTV;
			}
			else {
				if (*ppExistingRTV)
					(*ppExistingRTV)->Release();
				render_targets_left[i] = nullptr;
				render_targets_right[i] = nullptr;
				*ppExistingRTV = nullptr;
			}
		}
		for (UINT i = NumViews; i < num_rtvs; i++)
		{
			ppExistingRTV = &render_targets[i];
			if ((*ppExistingRTV)) {
				(*ppExistingRTV)->Release();
				*ppExistingRTV = nullptr;
			}
		}
	}
	else
	{
		for (UINT i = 0; i < num_rtvs; i++)
		{
			ppExistingRTV = &render_targets[i];
			if ((*ppExistingRTV)) {
				(*ppExistingRTV)->Release();
				*ppExistingRTV = nullptr;
			}
		}
	}
	num_rtvs = NumViews;
	if (mSetDepthStencilView)
	{
		if (mSetDepthStencilView->mHackerResource && mSetDepthStencilView->mHackerResource->is_stereo())
		{
			mLeftDSV = mSetDepthStencilView->mLeftWindow;
			mRightDSV = mSetDepthStencilView->mRightWindow;
		}
		else 
		{
			mLeftDSV = mSetDepthStencilView->mLeftWindow;
			mRightDSV = mSetDepthStencilView->mLeftWindow;
		}
	}
	else {
		mLeftDSV = nullptr;
		mRightDSV = nullptr;
	}

	if (draw_eye == Eye::Left) {
		ppOrigRenderTargetViews = render_targets_left.data();
		pOrigDepthStencilView = mLeftDSV;
	}
	else {
		ppOrigRenderTargetViews = render_targets_right.data();
		pOrigDepthStencilView = mRightDSV;
	}
	mActualOrigContext1->OMSetRenderTargets(NumViews, ppOrigRenderTargetViews, pOrigDepthStencilView);
}

void __stdcall HackerContextDirectMode3DV::OMSetRenderTargetsAndUnorderedAccessViews(UINT NumRTVs, ID3D11RenderTargetView* const* ppRenderTargetViews, ID3D11DepthStencilView* pDepthStencilView, UINT UAVStartSlot, UINT NumUAVs, ID3D11UnorderedAccessView* const* ppUnorderedAccessViews, const UINT* pUAVInitialCounts)
{
	Profiling::State profiling_state;
	HackerDepthStencilView* pHackerDepthStencilView = reinterpret_cast<HackerDepthStencilView*>(pDepthStencilView);
	ID3D11DepthStencilView* pOrigDepthStencilView = NULL;
	ID3D11RenderTargetView* const* ppOrigRenderTargetViews = ppRenderTargetViews;
	ID3D11UnorderedAccessView* const* ppOrigUnorderedAccessViews = ppUnorderedAccessViews;
	UINT _NumRTVs = NumRTVs;
	UINT _NumUAVs = NumUAVs;
	bool prev_rt_bound = num_rtvs;
	bool prev_uav_bound = num_uavs;
	if (NumRTVs != D3D11_KEEP_RENDER_TARGETS_AND_DEPTH_STENCIL)
	{
		if (pHackerDepthStencilView)
			pHackerDepthStencilView->mOrigDepthStencilView->AddRef();
		if (mSetDepthStencilView)
			mSetDepthStencilView->Release();
		mSetDepthStencilView = pHackerDepthStencilView;
		HackerRenderTargetView* const* ppHackerRenderTargetViews = reinterpret_cast<HackerRenderTargetView* const*>(ppRenderTargetViews);
		stereo_rt_bound = false;
		mono_rtvs_bound = 0;
		HackerRenderTargetView** ppExistingRTV = nullptr;
		HackerRenderTargetView* pRTV = nullptr;
		if (NumRTVs > 0 && ppHackerRenderTargetViews)
		{
			for (UINT i = 0; i < NumRTVs; i++)
			{
				pRTV = ppHackerRenderTargetViews[i];
				ppExistingRTV = &render_targets[i];
				if (pRTV)
				{
					pRTV->mOrigRenderTargetView->AddRef();
					if (*ppExistingRTV)
						(*ppExistingRTV)->Release();
					LogDebug(" set render targets %p \n", pRTV);
					render_targets_left[i] = pRTV->mLeftWindow;
					if (pRTV->mHackerResource)
					{
						if (pRTV->mHackerResource->is_stereo()) 
						{
							render_targets_right[i] = pRTV->get_right();
							stereo_rt_bound = true;
						}
						else
						{
							mono_rtvs_bound++;
							render_targets_right[i] = pRTV->mLeftWindow;
						}
					}
					else
					{
						mono_rtvs_bound++;
						render_targets_right[i] = pRTV->mLeftWindow;
					}
					*ppExistingRTV = pRTV;
				}
				else {
					if (*ppExistingRTV)
						(*ppExistingRTV)->Release();
					render_targets_left[i] = nullptr;
					render_targets_right[i] = nullptr;
					*ppExistingRTV = nullptr;
				}
			}
			for (UINT i = NumRTVs; i < num_rtvs; i++)
			{
				ppExistingRTV = &render_targets[i];
				if ((*ppExistingRTV)) {
					(*ppExistingRTV)->Release();
					*ppExistingRTV = nullptr;
				}
			}
		}
		else
		{
			for (UINT i = 0; i < num_rtvs; i++)
			{
				ppExistingRTV = &render_targets[i];
				if ((*ppExistingRTV)) {
					(*ppExistingRTV)->Release();
					*ppExistingRTV = nullptr;
				}
			}
		}
		num_rtvs = NumRTVs;
	}
	if (NumUAVs != D3D11_KEEP_UNORDERED_ACCESS_VIEWS)
	{
		uav_start_slot = UAVStartSlot;
		stereo_uav_bound = false;
		mono_uavs_bound = 0;
		HackerUnorderedAccessView* const* ppHackerUnorderedAccessViews = reinterpret_cast<HackerUnorderedAccessView* const*>(ppUnorderedAccessViews);
		HackerUnorderedAccessView** ppExistingUAV = nullptr;
		HackerUnorderedAccessView* pUAV = nullptr;
		if (NumUAVs > 0 && ppHackerUnorderedAccessViews)
		{
			for (UINT i = 0; i < NumUAVs; i++)
			{
				pUAV = ppHackerUnorderedAccessViews[i];
				ppExistingUAV = &unordered_access_views[i];
				if (pUAV)
				{
					pUAV->mOrigUnorderedAccessView->AddRef();
					if (*ppExistingUAV)
						(*ppExistingUAV)->Release();
					LogDebug(" set unordered access view %p \n", pUAV);
					unordered_access_views_left[i] = pUAV->mOrigUnorderedAccessView;
					if (pUAV->mHackerResource)
					{
						if (pUAV->mHackerResource->is_stereo()) {
							unordered_access_views_right[i] = pUAV->get_right();
							stereo_uav_bound = true;
						}
						else
						{
							mono_uavs_bound++;
							unordered_access_views_right[i] = pUAV->mOrigUnorderedAccessView;
						}
					}
					else {
						mono_uavs_bound++;
						unordered_access_views_right[i] = pUAV->mOrigUnorderedAccessView;
					}
					*ppExistingUAV = pUAV;
					if (pUAVInitialCounts && pUAV->appendConsume)
						uav_initial_counts[i] = pUAVInitialCounts[i];
					else
						uav_initial_counts[i] = -1;
				}
				else {
					if (*ppExistingUAV)
						(*ppExistingUAV)->Release();
					unordered_access_views_left[i] = nullptr;
					unordered_access_views_right[i] = nullptr;
					*ppExistingUAV = nullptr;
					uav_initial_counts[i] = -1;
				}
			}
			for (UINT i = NumUAVs; i < num_uavs; i++)
			{
				ppExistingUAV = &unordered_access_views[i];
				if ((*ppExistingUAV)) {
					(*ppExistingUAV)->Release();
					*ppExistingUAV = nullptr;
				}
			}
		}
		else
		{
			for (UINT i = 0; i < num_uavs; i++)
			{
				ppExistingUAV = &unordered_access_views[i];
				if ((*ppExistingUAV)) {
					(*ppExistingUAV)->Release();
					*ppExistingUAV = nullptr;
				}
			}
		}
		num_uavs = NumUAVs;
	}
	
	/*if (!stereo_rt_bound && !stereo_uav_bound && (!mSetDepthStencilView || !mSetDepthStencilView->mHackerResource || !mSetDepthStencilView->mHackerResource->is_stereo()))
	{
		if (_NumRTVs == D3D11_KEEP_RENDER_TARGETS_AND_DEPTH_STENCIL && draw_eye == Eye::Right && prev_rt_bound)
			_NumRTVs = num_rtvs;
		if (_NumUAVs == D3D11_KEEP_UNORDERED_ACCESS_VIEWS && draw_eye == Eye::Right && prev_uav_bound)
			_NumUAVs = num_uavs;
		if (mSetDepthStencilView)
			pOrigDepthStencilView = mSetDepthStencilView->mLeftWindow;
		ppOrigRenderTargetViews = render_targets_left.data();
		ppOrigUnorderedAccessViews = unordered_access_views_left.data();
		draw_eye = Eye::Left;
	}
	else if (stereo_rt_bound || stereo_uav_bound)
	{
		if (_NumRTVs != D3D11_KEEP_RENDER_TARGETS_AND_DEPTH_STENCIL)
		{
			if (mSetDepthStencilView)
			{
				if (!mSetDepthStencilView->mHackerResource || !mSetDepthStencilView->mHackerResource->is_stereo())
					pOrigDepthStencilView = mSetDepthStencilView->mLeftWindow;
				else
				{
					if (draw_eye == Eye::Right)
						pOrigDepthStencilView = mSetDepthStencilView->mRightWindow;
					else
						pOrigDepthStencilView = mSetDepthStencilView->mLeftWindow;
				}
			}
			if (draw_eye == Eye::Right)
				ppOrigRenderTargetViews = render_targets_right.data();
			else
				ppOrigRenderTargetViews = render_targets_left.data();
		}
		if (_NumUAVs != D3D11_KEEP_UNORDERED_ACCESS_VIEWS)
		{
			if (draw_eye == Eye::Right)
				ppOrigUnorderedAccessViews = unordered_access_views_right.data();
			else
				ppOrigUnorderedAccessViews = unordered_access_views_left.data();
		}
	}
	else if (mSetDepthStencilView) 
	{
		if (draw_eye == Eye::Right)
		{
			pOrigDepthStencilView = mSetDepthStencilView->mRightWindow;
			ppOrigRenderTargetViews = render_targets_right.data();
			ppOrigUnorderedAccessViews = unordered_access_views_right.data();
		}
		else
		{
			pOrigDepthStencilView = mSetDepthStencilView->mLeftWindow;
			ppOrigRenderTargetViews = render_targets_left.data();
			ppOrigUnorderedAccessViews = unordered_access_views_left.data();
		}
	}*/
	if (mSetDepthStencilView)
	{
		if (mSetDepthStencilView->mHackerResource && mSetDepthStencilView->mHackerResource->is_stereo())
		{
			mLeftDSV = mSetDepthStencilView->mLeftWindow;
			mRightDSV = mSetDepthStencilView->mRightWindow;
		}
		else
		{
			mLeftDSV = mSetDepthStencilView->mLeftWindow;
			mRightDSV = mSetDepthStencilView->mLeftWindow;
		}
	}
	else {
		mLeftDSV = nullptr;
		mRightDSV = nullptr;
	}

	if (draw_eye == Eye::Left) {
		ppOrigRenderTargetViews = render_targets_left.data();
		pOrigDepthStencilView = mLeftDSV;
		ppOrigUnorderedAccessViews = unordered_access_views_left.data();
	}
	else {
		ppOrigRenderTargetViews = render_targets_right.data();
		pOrigDepthStencilView = mRightDSV;
		ppOrigUnorderedAccessViews = unordered_access_views_right.data();
	}
	mActualOrigContext1->OMSetRenderTargetsAndUnorderedAccessViews(_NumRTVs, ppOrigRenderTargetViews, pOrigDepthStencilView,
		UAVStartSlot, _NumUAVs, ppOrigUnorderedAccessViews, pUAVInitialCounts);
}

void __stdcall HackerContextDirectMode3DV::DrawAuto(void)
{
	DrawContextDM c = DrawContextDM(DrawCall::DrawAuto, 0, 0, 0, 0, 0, 0, NULL, 0, nullptr);
	BeforeDraw(c);

	if (!c.call_info.skip)
		mActualOrigContext1->DrawAuto();

	AfterDraw(c);
}

void __stdcall HackerContextDirectMode3DV::DrawIndexedInstancedIndirect(ID3D11Buffer* pBufferForArgs, UINT AlignedByteOffsetForArgs)
{
	ID3D11Buffer* pCurrentBuffer = pBufferForArgs;
	HackerResource* pHackerRes = nullptr;
	HackerBuffer* pHackerBuffer = nullptr;
	if (!FAILED(pBufferForArgs->QueryInterface(IID_HackerResource, (void**)&pHackerRes)))
		pHackerBuffer = pHackerRes->wrappedBuffer;
	DrawContextDM c = DrawContextDM(DrawCall::DrawIndexedInstancedIndirect, 0, 0, 0, 0, 0, 0, &pBufferForArgs, AlignedByteOffsetForArgs, pHackerBuffer);
	BeforeDraw(c);
	if (!c.call_info.skip) {
		if (pHackerBuffer)
		{
			if (pHackerBuffer->mRightBuffer)
			{
				if (draw_eye == Eye::Left)
					pCurrentBuffer = pHackerBuffer->mOrigBuffer;
				else 
					pCurrentBuffer = pHackerBuffer->mRightBuffer;
			}
			else
				pCurrentBuffer = pHackerBuffer->mOrigBuffer;
		}
		mActualOrigContext1->DrawIndexedInstancedIndirect(pCurrentBuffer, AlignedByteOffsetForArgs);
	}
	AfterDraw(c);
}

void __stdcall HackerContextDirectMode3DV::DrawInstancedIndirect(ID3D11Buffer* pBufferForArgs, UINT AlignedByteOffsetForArgs)
{
	ID3D11Buffer* pCurrentBuffer = pBufferForArgs;
	HackerResource* pHackerRes = nullptr;
	HackerBuffer* pHackerBuffer = nullptr;
	if (!FAILED(pBufferForArgs->QueryInterface(IID_HackerResource, (void**)&pHackerRes)))
		pHackerBuffer = pHackerRes->wrappedBuffer;
	DrawContextDM c = DrawContextDM(DrawCall::DrawInstancedIndirect, 0, 0, 0, 0, 0, 0, &pBufferForArgs, AlignedByteOffsetForArgs, pHackerBuffer);
	BeforeDraw(c);
	if (!c.call_info.skip) {
		if (pHackerBuffer)
		{
			if (pHackerBuffer->mRightBuffer)
			{
				if (draw_eye == Eye::Left)
					pCurrentBuffer = pHackerBuffer->mOrigBuffer;
				else 
					pCurrentBuffer = pHackerBuffer->mRightBuffer;
			}
			else
				pCurrentBuffer = pHackerBuffer->mRightBuffer;
		}
		mActualOrigContext1->DrawInstancedIndirect(pCurrentBuffer, AlignedByteOffsetForArgs);
	}
	AfterDraw(c);
}

void __stdcall HackerContextDirectMode3DV::Dispatch(UINT ThreadGroupCountX, UINT ThreadGroupCountY, UINT ThreadGroupCountZ)
{
	DispatchContextDM context = DispatchContextDM(ThreadGroupCountX, ThreadGroupCountY, ThreadGroupCountZ);
	if (BeforeDispatch(&context))
		mActualOrigContext1->Dispatch(ThreadGroupCountX, ThreadGroupCountY, ThreadGroupCountZ);
	else
		Profiling::skipped_draw_calls++;
	AfterDispatchDM(&context);
}

void __stdcall HackerContextDirectMode3DV::DispatchIndirect(ID3D11Buffer* pBufferForArgs, UINT AlignedByteOffsetForArgs)
{
	ID3D11Buffer* pCurrentBuffer = pBufferForArgs;
	HackerResource* pHackerRes = nullptr;
	HackerBuffer* pHackerBuffer = nullptr;
	if (!FAILED(pBufferForArgs->QueryInterface(IID_HackerResource, (void**)&pHackerRes)))
		pHackerBuffer = pHackerRes->wrappedBuffer;
	DispatchContextDM context = DispatchContextDM(&pBufferForArgs, AlignedByteOffsetForArgs, pHackerBuffer);
	if (BeforeDispatch(&context)) {
		if (pHackerBuffer)
		{
			if (pHackerBuffer->mRightBuffer)
			{
				if (dispatch_eye == Eye::Left)
					pCurrentBuffer = pHackerBuffer->mOrigBuffer;
				else
					pCurrentBuffer = pHackerBuffer->mRightBuffer;
			}
			else 
				pCurrentBuffer = pHackerBuffer->mOrigBuffer;
		}
		mActualOrigContext1->DispatchIndirect(pCurrentBuffer, AlignedByteOffsetForArgs);
	}
	else
		Profiling::skipped_draw_calls++;

	AfterDispatchDM(&context);
}

void __stdcall HackerContextDirectMode3DV::ExecuteCommandList(ID3D11CommandList* pCommandList, BOOL RestoreContextState)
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

void __stdcall HackerContextDirectMode3DV::HSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView* const* ppShaderResourceViews)
{
	SetShaderResources<&ID3D11DeviceContext1::HSSetShaderResources>(StartSlot, NumViews, ppShaderResourceViews, &hs_shader_resources, hsBoundPerEyeBuffer, draw_eye, &stereo_srv_bound_hs);
}

void __stdcall HackerContextDirectMode3DV::DSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView* const* ppShaderResourceViews)
{
	SetShaderResources<&ID3D11DeviceContext1::DSSetShaderResources>(StartSlot, NumViews, ppShaderResourceViews, &ds_shader_resources, dsBoundPerEyeBuffer, draw_eye, &stereo_srv_bound_ds);
}

void __stdcall HackerContextDirectMode3DV::CSSetShaderResources(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView* const* ppShaderResourceViews)
{
	if (!GetHackerDevice())
		return;
	ID3D11ShaderResourceView* const* ppOrigShaderResourceViews = ppShaderResourceViews;
	HackerShaderResourceView* const* ppHackerShaderResourceViews = reinterpret_cast<HackerShaderResourceView* const*>(ppShaderResourceViews);
	if (NumViews > 0 && ppHackerShaderResourceViews)
	{
		for (UINT i = 0; i < NumViews; i++)
		{
			HackerShaderResourceView* newSRV = ppHackerShaderResourceViews[i];
			std::pair<HackerShaderResourceView*, Eye>* existingSRV = &cs_shader_resources[StartSlot + i];
			if (newSRV)
			{
				newSRV->mOrigShaderResourceView->AddRef();
				if (existingSRV->first)
					existingSRV->first->Release();
				LogDebug(" set shader resource %p \n", newSRV);
				if (newSRV->is_stereo()) {
					LogDebug(" is_stereo \n");
					stereo_srv_bound_cs = true;
					shader_resource_views_to_set[i] = newSRV->get(dispatch_eye);
					existingSRV->second = dispatch_eye;
				}
				else
					shader_resource_views_to_set[i] = newSRV->mOrigShaderResourceView;
				existingSRV->first = newSRV;
			}
			else {
				if (existingSRV->first)
					existingSRV->first->Release();
				LogDebug(" null srv \n");
				shader_resource_views_to_set[i] = nullptr;
				existingSRV->first = nullptr;
			}
		}
		ppOrigShaderResourceViews = shader_resource_views_to_set.data();
	}
	mActualOrigContext1->CSSetShaderResources(StartSlot, NumViews, ppOrigShaderResourceViews);
}

void __stdcall HackerContextDirectMode3DV::CSSetUnorderedAccessViews(UINT StartSlot, UINT NumUAVs, ID3D11UnorderedAccessView* const* ppUnorderedAccessViews, const UINT* pUAVInitialCounts)
{
	ID3D11UnorderedAccessView* const* ppOrigUnorderedAccessViews = ppUnorderedAccessViews;
	HackerUnorderedAccessView* const* ppHackerUnorderedAccessViews = reinterpret_cast<HackerUnorderedAccessView* const*>(ppUnorderedAccessViews);
	if (NumUAVs > 0 && ppHackerUnorderedAccessViews)
	{
		for (UINT i = 0; i < NumUAVs; i++)
		{
			HackerUnorderedAccessView* newUAV = ppHackerUnorderedAccessViews[i];
			ID3D11UnorderedAccessView* toSet = nullptr;
			SetUAV* existingUAV = &(cs_unordered_access_views[StartSlot + i]);
			if (newUAV)
			{
				newUAV->mOrigUnorderedAccessView->AddRef();
				if (existingUAV->pHackerUAV)
					existingUAV->pHackerUAV->Release();
				LogDebug(" set unordered access view %p \n", newUAV);
				if (newUAV->is_stereo()) {
					LogDebug(" is_stereo \n");
					stereo_uav_bound_cs = true;
					toSet = newUAV->get(dispatch_eye);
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

			unordered_access_views_to_set[i] = toSet;
			existingUAV->pHackerUAV = newUAV;
			existingUAV->pRealUAV = toSet;
		}
		ppOrigUnorderedAccessViews = unordered_access_views_to_set.data();
	}
	mActualOrigContext1->CSSetUnorderedAccessViews(StartSlot, NumUAVs, ppOrigUnorderedAccessViews, pUAVInitialCounts);
}

void __stdcall HackerContextDirectMode3DV::ClearState(void)
{
	mActualOrigContext1->ClearState();
	StateCleared();
}

HRESULT __stdcall HackerContextDirectMode3DV::FinishCommandList(BOOL RestoreDeferredContextState, ID3D11CommandList** ppCommandList)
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
