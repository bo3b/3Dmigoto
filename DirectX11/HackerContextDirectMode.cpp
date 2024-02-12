// Wrapper for the ID3D11DeviceContext1.
//
// Object				OS				D3D11 version	Feature level
// ID3D11DeviceContext	Win7			11.0			11.0
// ID3D11DeviceContext1	Platform update	11.1			11.1
// ID3D11DeviceContext2	Win8.1			11.2
// ID3D11DeviceContext3					11.3

// This gives us access to every D3D11 call for a Context, and override the pieces needed.
// Hierarchy:
//  HackerContextDirectMode <- ID3D11DeviceContext1 <- ID3D11DeviceContext <- ID3D11DeviceChild <- IUnknown
#include "ThreadPool.h"
#include "HackerContextDirectMode.h"

//#include "HookedContext.h"

#include "log.h"
#include "Globals.h"

#include "HackerDevice.h"
#include "D3D11Wrapper.h"
//#include "ResourceHash.h"
//#include "Override.h"
#include "ShaderRegex.h"
//#include "FrameAnalysis.h"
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
//#include "HackerTexture2D.h"
#include <algorithm>  
// -----------------------------------------------------------------------------------------------
//#include "HookedRenderTargetView.h"
#include "HackerDXGI.h"
#include <d3d11_4.h>

#include <DirectXMath.h>
HackerContextDirectMode::HackerContextDirectMode(ID3D11Device1 *pDevice1, ID3D11DeviceContext1 *pContext1, UINT UAVSlotCount) :
	HackerContext(pDevice1, pContext1, UAVSlotCount),
	stats(draw_stats()), start_clear_index(-1), start_clear_stats(draw_stats()), current_clear_stats(draw_stats()), depth_info(std::unordered_map<HackerTexture2D*, depth_source_info>()),
	draw_eye(Eye::Left),
	dispatch_eye(Eye::Left),
	num_uavs(0),
	num_rtvs(0),
	stereo_rt_bound(false),
	stereo_uav_bound(false),
	mono_rtvs_bound(0),
	mono_uavs_bound(0),
	render_targets(std::vector<HackerRenderTargetView*>(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, nullptr)),
	render_targets_array(std::vector<ID3D11RenderTargetView*>(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, nullptr)),
	render_targets_left(std::vector<ID3D11RenderTargetView*>(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, nullptr)),
	render_targets_right(std::vector<ID3D11RenderTargetView*>(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, nullptr)),
	render_target_arrays(false),
	unordered_access_views(std::vector<HackerUnorderedAccessView*>(UAVSlotCount, nullptr)),
	unordered_access_views_left(std::vector<ID3D11UnorderedAccessView*>(UAVSlotCount, nullptr)),
	unordered_access_views_right(std::vector<ID3D11UnorderedAccessView*>(UAVSlotCount, nullptr)),
	vs_shader_resources(std::vector<std::pair<HackerShaderResourceView*, Eye>>(D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT, std::make_pair(nullptr, Left))),
	ps_shader_resources(std::vector<std::pair<HackerShaderResourceView*, Eye>>(D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT, std::make_pair(nullptr, Left))),
	hs_shader_resources(std::vector<std::pair<HackerShaderResourceView*, Eye>>(D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT, std::make_pair(nullptr, Left))),
	gs_shader_resources(std::vector<std::pair<HackerShaderResourceView*, Eye>>(D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT, std::make_pair(nullptr, Left))),
	ds_shader_resources(std::vector<std::pair<HackerShaderResourceView*, Eye>>(D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT, std::make_pair(nullptr, Left))),
	cs_shader_resources(std::vector<std::pair<HackerShaderResourceView*, Eye>>(D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT, std::make_pair(nullptr, Left))),
	shader_resource_views_to_set(std::vector<ID3D11ShaderResourceView*>(D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT, nullptr)),
	cs_unordered_access_views(std::vector<SetUAV>(UAVSlotCount, SetUAV())),
	unordered_access_views_to_set(std::vector<ID3D11UnorderedAccessView*>(UAVSlotCount, nullptr)),
	transform_applied(false),
	mHackerRasterizerState(nullptr),
	mSetVertexClassInstances(std::vector<ID3D11ClassInstance*>(256, nullptr)),
	mSetPixelClassInstances(std::vector<ID3D11ClassInstance*>(256, nullptr)),
	mSetGeometryClassInstances(std::vector<ID3D11ClassInstance*>(256, nullptr)),
	mSetHullClassInstances(std::vector<ID3D11ClassInstance*>(256, nullptr)),
	mSetDomainClassInstances(std::vector<ID3D11ClassInstance*>(256, nullptr)),
	mNumClassInstancesVS(0),
	mNumClassInstancesPS(0),
	mNumClassInstancesGS(0),
	mNumClassInstancesDS(0),
	mNumClassInstancesHS(0),
	switch_before_draw(SwitchSRVsBatch()),
	switch_after_draw_vs(std::vector<SwitchSRVsBatch>(D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT, SwitchSRVsBatch())),
	switch_after_draw_ps(std::vector<SwitchSRVsBatch>(D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT, SwitchSRVsBatch())),
	switch_after_draw_gs(std::vector<SwitchSRVsBatch>(D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT, SwitchSRVsBatch())),
	switch_after_draw_ds(std::vector<SwitchSRVsBatch>(D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT, SwitchSRVsBatch())),
	switch_after_draw_hs(std::vector<SwitchSRVsBatch>(D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT, SwitchSRVsBatch())),
	switch_after_draw_cs(std::vector<SwitchSRVsBatch>(D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT, SwitchSRVsBatch())),
	switch_before_dispatch(SwitchUAVsBatch(UAVSlotCount)),
	switch_after_dispatch_cs(std::vector<SwitchUAVsBatch>(UAVSlotCount, SwitchUAVsBatch(UAVSlotCount))),
	NumBatchesVS(0),
	NumBatchesPS(0),
	NumBatchesGS(0),
	NumBatchesHS(0),
	NumBatchesDS(0),
	NumBatchesCS(0),
	NumBatchesUAVsCS(0),
	vsBoundPerEyeBuffer(nullptr)
	, psBoundPerEyeBuffer(nullptr)
	, dsBoundPerEyeBuffer(nullptr)
	, hsBoundPerEyeBuffer(nullptr)
	, gsBoundPerEyeBuffer(nullptr)
	, csBoundPerEyeBuffer(nullptr)
	, mCurrentEyeSwitch(std::vector<Eye*>(D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT, nullptr))
	, mOtherEyeSwitch(std::vector<Eye*>(D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT, nullptr))
	, mNumCurrentEyeSwitch(0)
	, mNumOtherEyeSwitch(0)
	, mStereoSRVsCS(std::vector<std::pair<UINT, std::pair<HackerShaderResourceView*, Eye>*>>(D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT, std::make_pair(0, nullptr)))
	, mNumStereoSRVsCS(0)
	, mFilteredUAVsCS(std::vector<std::pair<std::pair<UINT, UAVAccess>*, SetUAV*>>(UAVSlotCount, std::make_pair(nullptr, nullptr)))
	, mNumFilteredUAVsCS(0)
	, mMonoUAVWriteAccess(std::vector<int>(UAVSlotCount, 0))
	, setSep(FLT_MAX)
	, setConv(FLT_MAX)
	, cbParamUsed(false)
	, uav_initial_counts(std::vector<INT>(UAVSlotCount, -1))
	, depth_enabled(TRUE)
	, depth_func(D3D11_COMPARISON_LESS)
	, depth_write_mask(D3D11_DEPTH_WRITE_MASK_ALL)
	, game_res_viewport(false)
	, partial_scissor(false)
//	, hudInputCount(0)
	, pCurrentClearStats(nullptr)
	, pStartClearStats(nullptr)
	, pStartClearIndex(nullptr)
	, pStats(nullptr)
	//, hudInputs(std::vector<HackerTexture2D*>(D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT * 6, nullptr))
	//, copied_matrix(nullptr)
	//, computeShaderFixCreateParams(false)
{
	mContextProxy = new HackerContextDirectModeProxy(pDevice1, pContext1, this);
	mOrigContext1 = mContextProxy;
	//mActualOrigContext1 = pContext1;
	//mRealOrigContext1 = pContext1;

	defer_BindStereoVertex = true;
	defer_BindStereoPixel = true;
	defer_BindStereoHull = true;
	defer_BindStereoGeometry = true;
	defer_BindStereoDomain = true;
	defer_BindStereoCompute = true;

	mSetVertexShader = NULL;
	mSetPixelShader = NULL;
	mSetGeometryShader = NULL;
	mSetHullShader = NULL;
	mSetDomainShader = NULL;
	mSetComputeShader = NULL;

	mSetDepthStencilView = NULL;

	D3D11_BUFFER_DESC cbDesc;
	cbDesc.ByteWidth = 32;
	cbDesc.Usage = D3D11_USAGE_DYNAMIC;
	cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	cbDesc.MiscFlags = 0;
	cbDesc.StructureByteStride = 0;

	per_context_params per_context;
	per_context.scissor_rect_left = mMappedScissorRect.left;
	per_context.scissor_rect_top = mMappedScissorRect.top;
	per_context.scissor_rect_right = mMappedScissorRect.right;
	per_context.scissor_rect_bottom = mMappedScissorRect.bottom;
	per_context.vp_width = mMappedViewportWidth;
	per_context.vp_x = mMappedViewportX;

	// Fill in the subresource data.
	D3D11_SUBRESOURCE_DATA InitData;
	InitData.pSysMem = &per_context;
	InitData.SysMemPitch = 0;
	InitData.SysMemSlicePitch = 0;

	HRESULT hr = pDevice1->CreateBuffer(&cbDesc, &InitData,
		&per_context_buf);
	if (FAILED(hr)) {
		LogInfo("    per_context_buf call failed with result = %x.\n", hr);
		per_context_buf = NULL;
	}

	//if (G->dm_hud_detection > 0)
		//hudInputs = std::vector<HackerTexture2D*>(D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT * 5, nullptr);
	
	if (G->preserve_depth_buffers && G->repeat_command_list_depth_buffer_stats)
	{
		pCurrentClearStats = &current_clear_stats;
		pStartClearStats = &start_clear_stats;
		pStartClearIndex = &start_clear_index;
		pStats = &stats;
	}
	/*D3D11_BUFFER_DESC desc;
	desc.ByteWidth = 64;
	desc.MiscFlags = 0;
	desc.BindFlags = 0;
	desc.StructureByteStride = 0;
	desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
	desc.Usage = D3D11_USAGE_STAGING;
	D3DMATRIX matrix = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
	D3D11_SUBRESOURCE_DATA data;
	data.pSysMem = &matrix;
	data.SysMemPitch = 0;
	data.SysMemSlicePitch = 0;
	hr = GetPassThroughOrigDevice1()->CreateBuffer(&desc, &data, &copied_matrix);
	if (FAILED(hr)) {
		LogInfo("  Failed to create matrix buffer: %d\n", hr);
		copied_matrix = NULL;
	}*/
}
UINT vertex_count(DrawCallInfo& call_info)
{
	switch (call_info.type)
	{
	case DrawCall::Draw:
		return call_info.VertexCount;
	case DrawCall::DrawIndexed:
		return call_info.IndexCount;
	case DrawCall::DrawInstanced:
		return call_info.VertexCount * call_info.InstanceCount;
	case DrawCall::DrawIndexedInstanced:
		return call_info.IndexCount * call_info.InstanceCount;
	default:
		return 0;
	}
}
//template<class HackerShader>
//static void RasterizerShaderAfterRenderTargets(HackerContextDirectMode* context, DrawCallInfoDM* call_info, HackerShader* pShader)
//{
//	if (pShader->mVPosReg >= 0)
//	{
//		if (!call_info->transformShader) {
//			call_info->transformShader = pShader;
//			pShader->BindBuffers(context, call_info);
//			if (!pShader->mShaderFix)
//				pShader->DeferredSetTransformShader(context);
//		}
//		else {
//			if (pShader->mShaderFix)
//				pShader->BindMonoBuffers(context, call_info);
//			else
//				pShader->DeferredSetNonTransformShader(context);
//
//		}
//	}
//	else if (pShader->mShaderFix)
//		pShader->BindBuffers(context, call_info);
//}
//void HackerContextDirectMode::ShadersAfterRenderTargets(DrawContextDM* data)
//{
//	if (mSetPixelShader != nullptr)
//		mContextProxy->PixelShaderAfterRenderTargets(&data->call_info_dm);
//
//	if (mSetGeometryShader != nullptr)
//		mContextProxy->GeometryShaderAfterRenderTargets(&data->call_info_dm);
//		//RasterizerShaderAfterRenderTargets<HackerGeometryShader>(this, &data->call_info_dm, mSetGeometryShader);
//
//	if (mSetDomainShader != nullptr)
//		mContextProxy->DomainShaderAfterRenderTargets(&data->call_info_dm);
//		//RasterizerShaderAfterRenderTargets<HackerDomainShader>(this, &data->call_info_dm, mSetDomainShader);
//
//	if (mSetHullShader != nullptr)
//		mContextProxy->HullShaderAfterRenderTargets(&data->call_info_dm);
//		//RasterizerShaderAfterRenderTargets<HackerHullShader>(this, &data->call_info_dm, mSetHullShader);
//
//	if (mSetVertexShader != nullptr)
//	{
//		if (mSetVertexShader->mHudShader)
//		{
//			if (ShouldSetVSHudShader(game_res_viewport, data)) {
//				mSetVertexShader->DeferredSetHudShader(this);
//				mSetVertexShader->BindBuffers(this, &data->call_info_dm);
//				if (mSetVertexShader->mVPosReg >= 0 && !data->call_info_dm.transformShader)
//					data->call_info_dm.transformShader = mSetVertexShader;
//			}
//			else if (mSetVertexShader->mShaderFix)
//			{
//				if (defer_BindStereoVertex)
//				{
//					defer_BindStereoVertex = false;
//					mSetVertexShader->BindStereoResourcesForShaderFix(mActualOrigContext1);
//				}
//				if (mSetRealShaderVS != mSetVertexShader->mOrigShader) {
//					mSetRealShaderVS = mSetVertexShader->mOrigShader;
//					mActualOrigContext1->VSSetShader(mSetVertexShader->mOrigShader, mSetVertexClassInstances.data(), mNumClassInstancesVS);
//				}
//				mContextProxy->VertexShaderAfterRenderTargets(&data->call_info_dm);
//			}
//			else if (mSetVertexShader->replacement)
//			{
//				mContextProxy->VertexShaderAfterRenderTargets(&data->call_info_dm);
//			}
//			else if (mSetVertexShader->mVPosReg >= 0) {
//				if (!data->call_info_dm.transformShader) {
//					data->call_info_dm.transformShader = mSetVertexShader;
//					mSetVertexShader->DeferredSetTransformShader(this);
//					mSetVertexShader->BindBuffers(this, &data->call_info_dm);
//				}
//				else
//					mSetVertexShader->DeferredSetNonTransformShader(this);
//			}
//			else
//				mSetVertexShader->DeferredSetNonTransformShader(this);
//		}
//		else
//			mContextProxy->VertexShaderAfterRenderTargets(&data->call_info_dm);
//			//RasterizerShaderAfterRenderTargets<HackerVertexShader>(this, &data->call_info_dm, mSetVertexShader);
//			//mContextProxy->VertexShaderAfterRenderTargets(&data->call_info_dm);
//	}
//}
void HackerContextDirectMode::ShadersAfterRenderTargets(DrawContextDM* data)
{
	mContextProxy->ShadersAfterRenderTargets(data);
}
void HackerContextDirectMode::ShadersAfterRenderTargetsFixDisabled(DrawContextDM* data)
{
	mContextProxy->ShadersAfterRenderTargetsFixDisabled(&data->call_info_dm);
}
void HackerContextDirectMode::ShadersBeforeDraw(DrawContextDM* data)
{
	if (mSetVertexShader != nullptr)
	{
		if (mSetVertexShader->mShaderOverride) {
			data->post_commands[0] = &mSetVertexShader->mShaderOverride->post_command_list;
			ProcessShaderOverrideDM(mSetVertexShader->mShaderOverride, false, data);
		}
	}
	if (mSetPixelShader != nullptr) {
		if (mSetPixelShader->mShaderOverride) {
			data->post_commands[4] = &mSetPixelShader->mShaderOverride->post_command_list;
			ProcessShaderOverrideDM(mSetPixelShader->mShaderOverride, false, data);
		}
	}
	if (mSetHullShader != nullptr)
	{
		if (mSetHullShader->mShaderOverride) {
			data->post_commands[1] = &mSetHullShader->mShaderOverride->post_command_list;
			ProcessShaderOverrideDM(mSetHullShader->mShaderOverride, false, data);
		}
	}
	if (mSetDomainShader != nullptr)
	{
		if (mSetDomainShader->mShaderOverride) {
			data->post_commands[2] = &mSetDomainShader->mShaderOverride->post_command_list;
			ProcessShaderOverrideDM(mSetDomainShader->mShaderOverride, false, data);
		}
	}
	if (mSetGeometryShader != nullptr)
	{
		if (mSetGeometryShader->mShaderOverride) {
			data->post_commands[3] = &mSetGeometryShader->mShaderOverride->post_command_list;
			ProcessShaderOverrideDM(mSetGeometryShader->mShaderOverride, false, data);
		}
	}
	data->call_info_dm.other_eye = draw_eye == Eye::Left ? Eye::Right : Eye::Left;

	mContextProxy->ShadersBeforeDraw(&data->call_info_dm);
	/*mNumCurrentEyeSwitch = 0;
	mNumOtherEyeSwitch = 0;
	if (mSetVertexShader != nullptr)
		mContextProxy->VertexShaderBeforeDraw(&data->call_info_dm);
	else
		NumBatchesVS = 0;
	if (mSetPixelShader != nullptr)
		mContextProxy->PixelShaderBeforeDraw(&data->call_info_dm);
	else
		NumBatchesPS = 0;
	if (mSetHullShader != nullptr)
	{
		data->call_info_dm.rasterShaderCount++;
		mContextProxy->HullShaderBeforeDraw(&data->call_info_dm);
	}
	else
		NumBatchesHS = 0;
	if (mSetDomainShader != nullptr)
	{
		data->call_info_dm.rasterShaderCount++;
		mContextProxy->DomainShaderBeforeDraw(&data->call_info_dm);
	}
	else
		NumBatchesDS = 0;
	if (mSetGeometryShader != nullptr)
	{
		data->call_info_dm.rasterShaderCount++;
		mContextProxy->GeometryShaderBeforeDraw(&data->call_info_dm);
	}
	else
		NumBatchesGS = 0;*/

	//data->call_info_dm.stereo_inputs = (data->call_info_dm.stereo_inputs || (data->call_info_dm.mHackerBuffer && data->call_info_dm.mHackerBuffer->rightResource) || NumBatchesPS || NumBatchesVS || NumBatchesGS || NumBatchesDS || NumBatchesHS);
}
void HackerContextDirectMode::ShadersBeforeDrawAutoScissor(DrawContextDM* data, UINT* pAutoScissorCount)
{
	if (mSetVertexShader != nullptr)
	{
		if (mSetVertexShader->mShaderOverride) {
			data->post_commands[0] = &mSetVertexShader->mShaderOverride->post_command_list;
			ProcessShaderOverrideDM(mSetVertexShader->mShaderOverride, false, data);
		}
	}
	if (mSetPixelShader != nullptr)
	{
		if (mSetPixelShader->mShaderOverride) {
			data->post_commands[4] = &mSetPixelShader->mShaderOverride->post_command_list;
			ProcessShaderOverrideDM(mSetPixelShader->mShaderOverride, false, data);
		}
	}
	if (mSetHullShader != nullptr)
	{
		if (mSetHullShader->mShaderOverride) {
			data->post_commands[1] = &mSetHullShader->mShaderOverride->post_command_list;
			ProcessShaderOverrideDM(mSetHullShader->mShaderOverride, false, data);
		}
	}
	if (mSetDomainShader != nullptr)
	{
		if (mSetDomainShader->mShaderOverride) {
			data->post_commands[2] = &mSetDomainShader->mShaderOverride->post_command_list;
			ProcessShaderOverrideDM(mSetDomainShader->mShaderOverride, false, data);
		}
	}
	if (mSetGeometryShader != nullptr)
	{
		if (mSetGeometryShader->mShaderOverride) {
			data->post_commands[3] = &mSetGeometryShader->mShaderOverride->post_command_list;
			ProcessShaderOverrideDM(mSetGeometryShader->mShaderOverride, false, data);
		}
	}
	data->call_info_dm.other_eye = draw_eye == Eye::Left ? Eye::Right : Eye::Left;
	mNumCurrentEyeSwitch = 0;
	mNumOtherEyeSwitch = 0;
	if (mSetVertexShader != nullptr)
	{
		data->call_info_dm.rasterShaderCount++;
		mContextProxy->VertexShaderBeforeDraw(&data->call_info_dm);
		if (mSetVertexShader->mScissorRectShaderPermitted)
			(*pAutoScissorCount)++;
	}
	else
		NumBatchesVS = 0;
	if (mSetPixelShader != nullptr)
	{
		mContextProxy->PixelShaderBeforeDraw(&data->call_info_dm);
		if (mSetPixelShader->mScissorRectShaderPermitted)
			(*pAutoScissorCount)++;
	}
	else
		NumBatchesPS = 0;
	if (mSetHullShader != nullptr)
	{
		data->call_info_dm.rasterShaderCount++;
		mContextProxy->HullShaderBeforeDraw(&data->call_info_dm);
		if (mSetHullShader->mScissorRectShaderPermitted)
			(*pAutoScissorCount)++;
	}
	else
		NumBatchesHS = 0;
	if (mSetDomainShader != nullptr)
	{
		data->call_info_dm.rasterShaderCount++;
		mContextProxy->DomainShaderBeforeDraw(&data->call_info_dm);
		if (mSetDomainShader->mScissorRectShaderPermitted)
			(*pAutoScissorCount)++;
	}
	else
		NumBatchesDS = 0;
	if (mSetGeometryShader != nullptr)
	{
		data->call_info_dm.rasterShaderCount++;
		mContextProxy->GeometryShaderBeforeDraw(&data->call_info_dm);
		if (mSetGeometryShader->mScissorRectShaderPermitted)
			(*pAutoScissorCount)++;
	}
	else
		NumBatchesGS = 0;

	data->call_info_dm.stereo_inputs = (data->call_info_dm.stereo_inputs || NumBatchesPS || NumBatchesVS || NumBatchesGS || NumBatchesDS || NumBatchesHS);
}
void HackerContextDirectMode::ShadersAfterRenderTargetsAutoScissor(DrawContextDM* data, bool game_res_viewport, bool autoScissor)
{
	if (mSetPixelShader != nullptr)
	{
		if (autoScissor)
		{
			mSetPixelShader->DeferredSetAutoScissorShader(this);
			mSetPixelShader->BindBuffers(this, &data->call_info_dm);
		}else if (mSetPixelShader->mShaderFix)
			mSetPixelShader->BindBuffers(this, &data->call_info_dm);
	}
	if (mSetGeometryShader != nullptr)
	{
		data->call_info_dm.transformShader = mSetGeometryShader;
		mSetGeometryShader->BindBuffers(this, &data->call_info_dm);
		if (autoScissor) {
		//	mSetGeometryShader->BindBuffers(this, &data->call_info_dm);
			//if (mSetGeometryShader->mVPosReg >= 0) {
				//mSetGeometryShader->DeferredSetAutoScissorShader(this);
				//data->call_info_dm.transformShader = mSetGeometryShader;
			//}
		//	else
			mSetGeometryShader->DeferredSetAutoScissorShader(this);
		}
		//else if (mSetGeometryShader->mShaderFix)
		//{
			//mSetGeometryShader->BindBuffers(this, &data->call_info_dm);
			//if (mSetGeometryShader->mVPosReg >= 0)
				//data->call_info_dm.transformShader = mSetGeometryShader;
		//}
		else if (mSetGeometryShader->mScissorRectShaderPermitted)
		{
			//mSetGeometryShader->BindBuffers(this, &data->call_info_dm);
			mSetGeometryShader->DeferredSetOrigShader(this);
			/*if (mSetGeometryShader->mVPosReg >= 0) {
				data->call_info_dm.transformShader = mSetGeometryShader;
				mSetGeometryShader->DeferredSetTransformShader(this);
				mSetGeometryShader->BindBuffers(this, &data->call_info_dm);
			}
			else
				mSetGeometryShader->DeferredSetNonFixedShader(this);*/
		}
		//else if (mSetGeometryShader->mVPosReg >= 0) {
			//data->call_info_dm.transformShader = mSetGeometryShader;
			//mSetGeometryShader->BindBuffers(this, &data->call_info_dm);
		//}
	}
	if (mSetDomainShader != nullptr)
	{
		if (autoScissor) {
			if (!data->call_info_dm.transformShader && mSetDomainShader->mVPosReg >= 0) {
				mSetDomainShader->BindBuffers(this, &data->call_info_dm);
				mSetDomainShader->DeferredSetTransformAutoScissorShader(this);
				data->call_info_dm.transformShader = mSetDomainShader;
			}
			else {
				mSetDomainShader->BindMonoBuffers(this, &data->call_info_dm);
				mSetDomainShader->DeferredSetAutoScissorShader(this);
			}
		}
		else if (mSetDomainShader->mShaderFix)
		{
			if (!data->call_info_dm.transformShader && mSetDomainShader->mVPosReg >= 0) {
				mSetDomainShader->BindBuffers(this, &data->call_info_dm);
				data->call_info_dm.transformShader = mSetDomainShader;
			}
			else 
				mSetDomainShader->BindMonoBuffers(this, &data->call_info_dm);
		}
		else if (mSetDomainShader->mScissorRectShaderPermitted)
		{
			if (!data->call_info_dm.transformShader && mSetDomainShader->mVPosReg >= 0) {
				data->call_info_dm.transformShader = mSetDomainShader;
				mSetDomainShader->DeferredSetTransformShader(this);
				mSetDomainShader->BindBuffers(this, &data->call_info_dm);
			}
			else
				mSetDomainShader->DeferredSetNonTransformShader(this);
		}
		else if (mSetDomainShader->mVPosReg >= 0) {
			if (!data->call_info_dm.transformShader) {
				data->call_info_dm.transformShader = mSetDomainShader;
				mSetDomainShader->DeferredSetTransformShader(this);
				mSetDomainShader->BindBuffers(this, &data->call_info_dm);
			}
			else
				mSetDomainShader->DeferredSetNonTransformShader(this);
		}
	}
	if (mSetHullShader != nullptr)
	{
		if (autoScissor)
		{
			mSetHullShader->DeferredSetAutoScissorShader(this);
			mSetHullShader->BindBuffers(this, &data->call_info_dm);
		}
		else if (mSetHullShader->mShaderFix)
			mSetHullShader->BindBuffers(this, &data->call_info_dm);
	}
	/*if (mSetHullShader != nullptr)
	{
		if (autoScissor) {
			mSetHullShader->BindBuffers(this, &data->call_info_dm);
			if (!data->call_info_dm.transformShader && mSetHullShader->mVPosReg >= 0) {
				mSetHullShader->DeferredSetTransformAutoScissorShader(this);
				data->call_info_dm.transformShader = mSetHullShader;
			}
			else
				mSetHullShader->DeferredSetAutoScissorShader(this);
		}
		else if (mSetHullShader->mShaderFix)
		{
			mSetHullShader->BindBuffers(this, &data->call_info_dm);
			if (!data->call_info_dm.transformShader && mSetHullShader->mVPosReg >= 0)
				data->call_info_dm.transformShader = mSetHullShader;
		}
		else if (mSetHullShader->mScissorRectShaderPermitted)
		{
			if (!data->call_info_dm.transformShader && mSetHullShader->mVPosReg >= 0) {
				data->call_info_dm.transformShader = mSetHullShader;
				mSetHullShader->DeferredSetTransformShader(this);
				mSetHullShader->BindBuffers(this, &data->call_info_dm);
			}
			else
				mSetHullShader->DeferredSetNonFixedShader(this);
		}
		else if (mSetHullShader->mVPosReg >= 0) {
			if (!data->call_info_dm.transformShader) {
				data->call_info_dm.transformShader = mSetHullShader;
				mSetHullShader->DeferredSetTransformShader(this);
				mSetHullShader->BindBuffers(this, &data->call_info_dm);
			}
			else
				mSetHullShader->DeferredSetNonFixedShader(this);
		}
	}*/
	if (mSetVertexShader != nullptr)
	{
		if (autoScissor) {
			if (!data->call_info_dm.transformShader && mSetVertexShader->mVPosReg >= 0) {
				mSetVertexShader->BindBuffers(this, &data->call_info_dm);
				mSetVertexShader->DeferredSetTransformAutoScissorShader(this);
				data->call_info_dm.transformShader = mSetVertexShader;
			}
			else {
				mSetVertexShader->BindMonoBuffers(this, &data->call_info_dm);
				mSetVertexShader->DeferredSetAutoScissorShader(this);
			}
		}
		else if (mSetVertexShader->mShaderFix)
		{
			if (!data->call_info_dm.transformShader && mSetVertexShader->mVPosReg >= 0) {
				mSetVertexShader->BindBuffers(this, &data->call_info_dm);
				data->call_info_dm.transformShader = mSetVertexShader;
			}else
				mSetVertexShader->BindMonoBuffers(this, &data->call_info_dm);
		}
		else if (mSetVertexShader->mHudShader)
		{
			if (data->call_info_dm.rasterShaderCount == 1 && ShouldSetVSHudShader(data)) {
				mSetVertexShader->DeferredSetHudShader(this);
				mSetVertexShader->BindBuffers(this, &data->call_info_dm);
				if (!data->call_info_dm.transformShader && mSetVertexShader->mVPosReg >= 0)
					data->call_info_dm.transformShader = mSetVertexShader;
			}
			else if (!data->call_info_dm.transformShader && mSetVertexShader->mVPosReg >= 0) {
				data->call_info_dm.transformShader = mSetVertexShader;
				mSetVertexShader->DeferredSetTransformShader(this);
				mSetVertexShader->BindBuffers(this, &data->call_info_dm);
			}
			else
				mSetVertexShader->DeferredSetNonTransformShader(this);
		}
		else if (mSetVertexShader->mScissorRectShaderPermitted)
		{
			if (!data->call_info_dm.transformShader && mSetVertexShader->mVPosReg >= 0) {
				data->call_info_dm.transformShader = mSetVertexShader;
				mSetVertexShader->DeferredSetTransformShader(this);
				mSetVertexShader->BindBuffers(this, &data->call_info_dm);
			}
			else
				mSetVertexShader->DeferredSetNonTransformShader(this);
		}
		else if (mSetVertexShader->mVPosReg >= 0) {
			if (!data->call_info_dm.transformShader)
			{
				data->call_info_dm.transformShader = mSetVertexShader;
				mSetVertexShader->DeferredSetTransformShader(this);
				mSetVertexShader->BindBuffers(this, &data->call_info_dm);
			}
			else
				mSetVertexShader->DeferredSetNonTransformShader(this);
		}
	}
}
void HackerContextDirectMode::BeforeDraw(DrawContextDM &data)
{
	Profiling::State profiling_state;
	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::start(&profiling_state);

	//hudInputCount = 0;
	UINT num_vp = 1;
	UINT num_scissor = 1;
	mActualOrigContext1->RSGetViewports(&num_vp, &mViewport);
	mActualOrigContext1->RSGetScissorRects(&num_scissor, &mScissorRect);
	game_res_viewport = false;
	partial_scissor = false;
	if (num_vp)
	{
		if ((mViewport.Width == G->mResolutionInfo.width && mViewport.Height == G->mResolutionInfo.height))// || (mViewport.Width == mHackerDeviceDM->GetHackerSwapChain()->mHackerBackBuffers[0]->orig_desc.Width && mViewport.Height == mHackerDeviceDM->GetHackerSwapChain()->mHackerBackBuffers[0]->orig_desc.Height))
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
			mContextProxy->RenderTargetsBeforeDraw(&data.call_info_dm);
			dmPerEyeBuffers(draw_eye, &data.call_info_dm);
			ShadersAfterRenderTargetsFixDisabled(&data);
			goto out_profile;
		}
		//DeferredShaderReplacementBeforeDraw();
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
			mContextProxy->RenderTargetsBeforeDraw(&data.call_info_dm);
			dmPerEyeBuffers(draw_eye, &data.call_info_dm);
			ShadersAfterRenderTargetsFixDisabled(&data);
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
		//if (G->shader_regex_patch_mode == 0)
			//DeferredShaderReplacementBeforeDraw();
	}
	if (G->dm_auto_scissor_rect) 
	{	
		UINT scissorCount = 0;
		ShadersBeforeDrawAutoScissor(&data, &scissorCount);
		if (data.call_info.skip)
			goto out_profile;
		mContextProxy->RenderTargetsBeforeDraw(&data.call_info_dm);
		dmPerEyeBuffers(draw_eye, &data.call_info_dm);
		ShadersAfterRenderTargetsAutoScissor(&data, game_res_viewport,(scissorCount == (data.call_info_dm.rasterShaderCount + 1)));
		//CopyMatrix(game_res_viewport, partial_scissor, data);
	}
	else {
		ShadersBeforeDraw(&data);
		if (data.call_info.skip)
			goto out_profile;
		mContextProxy->RenderTargetsBeforeDraw(&data.call_info_dm);
		dmPerEyeBuffers(draw_eye, &data.call_info_dm);
		ShadersAfterRenderTargets(&data);
		//CopyMatrix(game_res_viewport, partial_scissor, data);
	}

out_profile:
	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::end(&profiling_state, &Profiling::draw_overhead);
}

void HackerContextDirectMode::DepthBufferDetection(DrawContextDM& data, bool game_res_viewport, bool partial_scissor)
{
	if (G->auto_detect_depth_buffer) {
		UINT _vertices = vertex_count(data.call_info);
		if (G->repeat_command_list_depth_buffer_stats)
		{
			stats.vertices_count += _vertices;
			stats.drawcall_count += 1;
		}
		else {
			EnterCriticalSectionPretty(&mHackerDeviceDM->stats_cs);
			pStats->drawcall_count += 1;
			pStats->vertices_count += _vertices;
			LeaveCriticalSection(&mHackerDeviceDM->stats_cs);
		}
		if (depth_enabled && mSetDepthStencilView != nullptr && mSetDepthStencilView->mHackerTexture2D && mSetDepthStencilView->mHackerTexture2D->possibleDepthBuffer && ((mViewport.Width / mViewport.Height == (FLOAT)mHackerDeviceDM->GetHackerSwapChain()->mHackerBackBuffers[0]->orig_desc.Width / (FLOAT)mHackerDeviceDM->GetHackerSwapChain()->mHackerBackBuffers[0]->orig_desc.Height) || ((FLOAT)mSetDepthStencilView->mHackerTexture2D->orig_desc.Width / (FLOAT)mSetDepthStencilView->mHackerTexture2D->orig_desc.Height == (FLOAT)mHackerDeviceDM->GetHackerSwapChain()->mHackerBackBuffers[0]->orig_desc.Width / (FLOAT)mHackerDeviceDM->GetHackerSwapChain()->mHackerBackBuffers[0]->orig_desc.Height)))
		{
			if (!G->detect_depth_buffer_draw_state_filter || (depth_write_mask == D3D11_DEPTH_WRITE_MASK_ALL && mHackerDeviceDM->depthFunc(depth_func) && (G->mResolutionInfo.from == GetResolutionFrom::DEPTH_BUFFER_DETECTION || game_res_viewport) && (!mScissorEnabled || !partial_scissor) && (!mHackerRasterizerState || mHackerRasterizerState->mOrigDesc.CullMode == D3D11_CULL_BACK)))
			{
				depth_source_info* info;
				//if (mHackerDeviceDM->GetHackerContext() == this || !G->repeat_command_list_depth_buffer_stats)
				//	info = &mSetDepthStencilView->mHackerTexture2D->depth_info;
				//else
				//	info = &depth_info[mSetDepthStencilView->mHackerTexture2D];
				if (G->repeat_command_list_depth_buffer_stats)
				{
					if (mHackerDeviceDM->GetHackerContext() == this)
						info = &mSetDepthStencilView->mHackerTexture2D->depth_info;
					else
						info = &depth_info[mSetDepthStencilView->mHackerTexture2D];
					if (mHackerDeviceDM->preserve_depth_buffers)
					{
						pCurrentClearStats->drawcall_count += 1;
						pCurrentClearStats->vertices_count += _vertices;
					}
				}
				else {
					info = &mSetDepthStencilView->mHackerTexture2D->depth_info;
					if (mHackerDeviceDM->preserve_depth_buffers)
					{
						EnterCriticalSectionPretty(&mHackerDeviceDM->preserve_clear_cs);
						pCurrentClearStats->drawcall_count += 1;
						pCurrentClearStats->vertices_count += _vertices;
						LeaveCriticalSection(&mHackerDeviceDM->preserve_clear_cs);
					}
				}
				info->stats.drawcall_count += 1;
				info->stats.vertices_count += _vertices;
				if (info->dirty_viewport.x1 > mViewport.TopLeftX)
					info->dirty_viewport.x1 = mViewport.TopLeftX;
				if (info->dirty_viewport.x2 < mViewport.TopLeftX + mViewport.Width)
					info->dirty_viewport.x2 = mViewport.TopLeftX + mViewport.Width;
				if (info->dirty_viewport.y1 > mViewport.TopLeftY)
					info->dirty_viewport.y1 = mViewport.TopLeftY;
				if (info->dirty_viewport.y2 < mViewport.TopLeftY + mViewport.Height)
					info->dirty_viewport.y2 = mViewport.TopLeftY + mViewport.Height;
				//info->viewports.emplace(std::make_pair(mViewport.Width, mViewport.Height));
				if (mHackerDeviceDM->depth_buffer == mSetDepthStencilView->mHackerTexture2D)
				{
					if (info->last_depth_func != depth_func)
						mSetDepthStencilView->mHackerTexture2D->multiple_depth_funcs = true;
					if (mSetDepthStencilView->mHackerTexture2D->multiple_depth_funcs_next_frame)
					{
						if (!G->repeat_command_list_depth_buffer_stats)
						{
							EnterCriticalSectionPretty(&mSetDepthStencilView->mHackerTexture2D->multiple_depth_funcs_cs);
							info->multiple_depth_funcs[depth_func].drawcall_count += 1;
							info->multiple_depth_funcs[depth_func].vertices_count += _vertices;
							LeaveCriticalSection(&mSetDepthStencilView->mHackerTexture2D->multiple_depth_funcs_cs);
						}
						else
						{
							info->multiple_depth_funcs[depth_func].drawcall_count += 1;
							info->multiple_depth_funcs[depth_func].vertices_count += _vertices;
						}
					}
					//if (mHackerDeviceDM->preserve_depth_buffers)
					//{
					//	current_clear_stats.drawcall_count += 1;
					//	current_clear_stats.vertices_count += _vertices;
					//}
					this->mHackerDeviceDM->depth_buffer->depth_buffer_copied_by_game_this_frame = false;
				}
				info->last_depth_func = depth_func;
			}
			else if (mHackerDeviceDM->depth_buffer == mSetDepthStencilView->mHackerTexture2D)
				this->mHackerDeviceDM->depth_buffer->depth_buffer_copied_by_game_this_frame = false;
		}
		if (game_res_viewport && (_vertices == 4 || _vertices == 6) && mHackerDeviceDM->preserve_depth_buffers && mSetDepthStencilView && mSetDepthStencilView->mHackerResource && mHackerDeviceDM->depth_buffer == mSetDepthStencilView->mHackerResource && mSetVertexShader && !mSetVertexShader->mVPosXYScaled && mSetPixelShader && ((mSetPixelShader->mDepthReg >= 0 && mSetPixelShader->mUniformDepth) || (mSetPixelShader->mDepthReg == -1 && mSetPixelShader->mUniformTargets && depth_enabled && depth_write_mask == D3D11_DEPTH_WRITE_MASK_ALL)))
		{
			LogInfo("db cleared in shader - %016I64x \n", mSetPixelShader->mHash);
			PreserveDepthBuffer();
		}
	}
}

void HackerContextDirectMode::MatrixAnalyzer(bool game_res_viewport, bool partial_scissor)
{
	if (!G->matrix_analyzer)
		return;
	if (mHackerDeviceDM->preserve_depth_buffers && mHackerDeviceDM->prev_clear_count != 0)
	{
		bool ret = false;
		EnterCriticalSectionPretty(&mHackerDeviceDM->preserve_clear_cs);
		if (mHackerDeviceDM->depth_clear_index_override == (std::numeric_limits<UINT>::max)())
		{
			if (mHackerDeviceDM->preserve_index == 0)
			{
				if (mHackerDeviceDM->preserve_index != mHackerDeviceDM->clear_index && mHackerDeviceDM->prev_clear_count != mHackerDeviceDM->clear_index)
					ret = true;
			}else if (mHackerDeviceDM->preserve_index != mHackerDeviceDM->clear_index)
				ret = true;
		}
		else
		{
			if (mHackerDeviceDM->depth_clear_index_override == 0)
			{
				if (mHackerDeviceDM->clear_index != 0 && mHackerDeviceDM->clear_index != mHackerDeviceDM->prev_clear_count)
					ret = true;
			}
			else if (mHackerDeviceDM->depth_clear_index_override != mHackerDeviceDM->clear_index)
				ret = true;
		}
		LeaveCriticalSection(&mHackerDeviceDM->preserve_clear_cs);
		if (ret)
			return;
	}
	EnterCriticalSectionPretty(&mHackerDeviceDM->copied_matrix_cs);
	if (mSetVertexShader && mHackerDeviceDM->afrSpecific && mSetVertexShader->mPosMatrixFound && mHackerDeviceDM->skip_next_copied_matrix_vs_hashes.count(mSetVertexShader->mHash) == 0)
	{
		if (!mHackerDeviceDM->matrix_buffer_copied_this_frame)
		{
			if (mHackerDeviceDM->copied_matrix_strictness < 2 || ((!mScissorEnabled || !partial_scissor) && (!mHackerRasterizerState || mHackerRasterizerState->mOrigDesc.CullMode == D3D11_CULL_MODE::D3D11_CULL_BACK)))//depth_func != D3D11_COMPARISON_FUNC::D3D11_COMPARISON_ALWAYS && depth_func != D3D11_COMPARISON_FUNC::D3D11_COMPARISON_NEVER)
			{
				if (mHackerDeviceDM->copied_matrix_strictness < 1 || (mSetVertexShader->mPosMatrixStandardPattern && (mHackerDeviceDM->m_most_used_matrix == "" || mHackerDeviceDM->m_most_used_matrix == mSetVertexShader->mPosMatrixInfo.def.name) && game_res_viewport))
				{
					bool _depth_write_mask = (depth_write_mask == D3D11_DEPTH_WRITE_MASK_ALL || mHackerDeviceDM->copied_matrix_strictness < 2);
					if ((mHackerDeviceDM->copied_matrix_strictness == 0 && mSetDepthStencilView == nullptr) || ((mSetDepthStencilView != nullptr && depth_enabled && _depth_write_mask && mHackerDeviceDM->depthFunc(depth_func) && (!G->auto_detect_depth_buffer || (mHackerDeviceDM->depth_buffer != nullptr && mSetDepthStencilView->mHackerTexture2D == mHackerDeviceDM->depth_buffer && mHackerDeviceDM->depth_buffer->last_calculated_depth_func == depth_func)))))// && !mHackerDeviceDM->depth_buffer->depth_buffer_preserved_this_frame))
					{
						mHackerDeviceDM->copy_matrix_buffer(&mSetVertexShader->mPosMatrix, mSetVertexShader->mPosMatrixDP4, this);
						LogInfo(" HackerContextDirectMode(%s@%p)::Copy Matrix Buffer from %p, %p - hash = %016I64x: %s - shader ref count - %i \n", type_name(this), this, mSetVertexShader, mSetVertexShader->mOrigShader, mSetVertexShader->mHash, mHackerDeviceDM->m_most_used_matrix.c_str(), mHackerDeviceDM->m_most_used_matrix_count);
					}
				}
			}
		}
	}
	LeaveCriticalSection(&mHackerDeviceDM->copied_matrix_cs);
}

// -----------------------------------------------------------------------------------------------

ULONG STDMETHODCALLTYPE HackerContextDirectMode::AddRef(void)
{
	return HackerContext::AddRef();
}


// Must set the reference that the HackerDevice uses to null, because otherwise
// we see that dead reference reused in GetImmediateContext, in FC4.

STDMETHODIMP_(ULONG) HackerContextDirectMode::Release(THIS)
{
	ULONG ulRef = mActualOrigContext1->Release();
	LogDebug("HackerContextDirectMode::Release counter=%d, this=%p\n", ulRef, this);

	if (ulRef <= 0)
	{
		LogInfo("  deleting self\n");
		HackerContext::Delete();
		ReleaseBoundResources();
		if (per_context_buf)
		{

			long result = per_context_buf->Release();
			per_context_buf = 0;
			LogInfo("  releasing per_context_buf, result = %d\n", result);
			mHackerDeviceDM->migotoResourceCount--;
		}
		for (auto it : copied_matrices)
			it.second->Release();
		/*if (copied_matrix)
		{

			long result = copied_matrix->Release();
			copied_matrix = 0;
			LogInfo("  releasing copied_matrix, result = %d\n", result);
			mHackerDeviceDM->migotoResourceCount--;
		}*/
		delete this;
		return 0L;
	}
	return ulRef;
}

// In a strange case, Mafia 3 calls this hacky interface with the request for
// the ID3D11DeviceContext.  That's right, it calls to get the exact
// same object that it is using to call.  I swear.

HRESULT STDMETHODCALLTYPE HackerContextDirectMode::QueryInterface(
	/* [in] */ REFIID riid,
	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject)
{
	//return HackerContext::QueryInterface(riid, ppvObject);
	LogDebug("HackerContext::QueryInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(riid).c_str());

	if (ppvObject && IsEqualIID(riid, IID_HackerContext)) {
		// This is a special case - only 3DMigoto itself should know
		// this IID, so this is us checking if it has a HackerContext.
		// There's no need to call through to DX for this one.
		AddRef();
		*ppvObject = this;
		return S_OK;
	}

	// To avoid letting the game bypass our hooked object, we need to return the 
	// HackerContext/this in this case.
	if (riid == __uuidof(ID3D11DeviceContext))
	{
		mActualOrigContext1->AddRef();
		*ppvObject = this;
		LogDebug("  return HackerContext(%s@%p) wrapper of %p\n", type_name(this), this, mActualOrigContext1);
		return S_OK;
	}
	else if (riid == __uuidof(ID3D11DeviceContext1))
	{
		if (!G->enable_platform_update)
		{
			LogInfo("***  returns E_NOINTERFACE as error for ID3D11DeviceContext1 (try allow_platform_update=1 if the game refuses to run).\n");
			*ppvObject = NULL;
			return E_NOINTERFACE;
		}

		// For Batman: TellTale games, they call this to fetch the DeviceContext1.
		// We need to return a hooked version as part of fleshing it out for games like this
		// that require the evil-update to run.

		// In this case, we are already an ID3D11DeviceContext1, so just return self.
		mActualOrigContext1->AddRef();
		*ppvObject = this;
		LogDebug("  return HackerContext(%s@%p) wrapper of %p\n", type_name(this), this, ppvObject);
		return S_OK;
	}
	else if (riid == __uuidof(ID3D11DeviceContext2) || riid == __uuidof(ID3D11DeviceContext3) || riid == __uuidof(ID3D11DeviceContext4))
	{
		if (G->enable_platform_update != 2)
		{
			LogInfo("***  returns E_NOINTERFACE as error for ID3D11DeviceContextX (try allow_platform_update=2 if the game refuses to run).\n");
			*ppvObject = NULL;
			return E_NOINTERFACE;
		}

		// For Batman: TellTale games, they call this to fetch the DeviceContext1.
		// We need to return a hooked version as part of fleshing it out for games like this
		// that require the evil-update to run.

		// In this case, we are already an ID3D11DeviceContext1, so just return self.
		mActualOrigContext1->AddRef();
		*ppvObject = this;
		LogDebug("  return HackerContext(%s@%p) wrapper of %p\n", type_name(this), this, ppvObject);
		return S_OK;
	}

	HRESULT hr = mActualOrigContext1->QueryInterface(riid, ppvObject);
	if (FAILED(hr))
	{
		LogDebug("  failed result = %x for %p\n", hr, ppvObject);
		return hr;
	}

	LogDebug("  returns result = %x for %p\n", hr, ppvObject);
	return hr;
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

STDMETHODIMP_(void) HackerContextDirectMode::GetDevice(THIS_
	/* [annotation] */
	__out  ID3D11Device **ppDevice)
{
	//HackerContext::GetDevice(ppDevice);
	mContextProxy->GetDevice(ppDevice);
}

STDMETHODIMP HackerContextDirectMode::GetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__inout  UINT *pDataSize,
	/* [annotation] */
	__out_bcount_opt(*pDataSize)  void *pData)
{
	return HackerContext::GetPrivateData(guid, pDataSize, pData);
}

STDMETHODIMP HackerContextDirectMode::SetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in  UINT DataSize,
	/* [annotation] */
	__in_bcount_opt(DataSize)  const void *pData)
{
	return HackerContext::SetPrivateData(guid, DataSize, pData);
}

STDMETHODIMP HackerContextDirectMode::SetPrivateDataInterface(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in_opt  const IUnknown *pData)
{
	return HackerContext::SetPrivateDataInterface(guid, pData);
}

// -----------------------------------------------------------------------------------------------

// ******************* ID3D11DeviceContext interface

// These first routines all the boilerplate ones that just pass through to the original context.
// They need to be here in order to pass along the calls, since there is no proper object where
// it would normally go to the superclass. 

STDMETHODIMP_(void) HackerContextDirectMode::VSSetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__in_ecount(NumBuffers) ID3D11Buffer *const *ppConstantBuffers)
{
	HackerContext::VSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}
STDMETHODIMP HackerContextDirectMode::Map(THIS_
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
	return HackerContext::Map(pResource, Subresource, MapType, MapFlags, pMappedResource);
}

STDMETHODIMP_(void) HackerContextDirectMode::Unmap(THIS_
	/* [annotation] */
	__in ID3D11Resource *pResource,
	/* [annotation] */
	__in  UINT Subresource)
{
	HackerContext::Unmap(pResource, Subresource);
}

STDMETHODIMP_(void) HackerContextDirectMode::PSSetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__in_ecount(NumBuffers) ID3D11Buffer *const *ppConstantBuffers)
{
	HackerContext::PSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContextDirectMode::IASetInputLayout(THIS_
	/* [annotation] */
	__in_opt ID3D11InputLayout *pInputLayout)
{
	HackerContext::IASetInputLayout(pInputLayout);
}

STDMETHODIMP_(void) HackerContextDirectMode::IASetVertexBuffers(THIS_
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
	HackerContext::IASetVertexBuffers(StartSlot, NumBuffers, ppVertexBuffers, pStrides, pOffsets);
}

STDMETHODIMP_(void) HackerContextDirectMode::GSSetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__in_ecount(NumBuffers) ID3D11Buffer *const *ppConstantBuffers)
{
	HackerContext::GSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContextDirectMode::GSSetShader(THIS_
	/* [annotation] */
	__in_opt ID3D11GeometryShader *pShader,
	/* [annotation] */
	__in_ecount_opt(NumClassInstances) ID3D11ClassInstance *const *ppClassInstances,
	UINT NumClassInstances)
{
	mContextProxy->GSSetShader(pShader, ppClassInstances, NumClassInstances);
	//HackerGeometryShader* pNewShader = reinterpret_cast<HackerGeometryShader*>(pShader);
	//if (pNewShader)
	//	pNewShader->mOrigShader->AddRef();
	//if (mSetGeometryShader)
	//	mSetGeometryShader->Release();
	//mSetGeometryShader = pNewShader;
	//ID3D11GeometryShader *pRealShader = SetShader<ID3D11GeometryShader, HackerGeometryShader, &ID3D11DeviceContext::GSSetShader>
	//	(mSetGeometryShader, ppClassInstances, NumClassInstances,
	//		&G->mVisitedGeometryShaders,
	//		G->mSelectedGeometryShader,
	//		&mCurrentGeometryShader);
	//if (mSetGeometryShader)
	//{
	//	if (mSetGeometryShader->mShaderFix) {
	//		if (defer_BindStereoGeometry)
	//		{
	//			defer_BindStereoGeometry = false;
	//			mSetGeometryShader->BindStereoResourcesForShaderFix(mActualOrigContext1);
	//		}
	//	}
	//}
	//mSetRealShaderGS = pRealShader;
	//mActualOrigContext1->GSSetShader(mSetRealShaderGS, ppClassInstances, NumClassInstances);
}

STDMETHODIMP_(void) HackerContextDirectMode::IASetPrimitiveTopology(THIS_
	/* [annotation] */
	__in D3D11_PRIMITIVE_TOPOLOGY Topology)
{
	 HackerContext::IASetPrimitiveTopology(Topology);
}

STDMETHODIMP_(void) HackerContextDirectMode::VSSetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__in_ecount(NumSamplers) ID3D11SamplerState *const *ppSamplers)
{
	HackerContext::VSSetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContextDirectMode::PSSetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__in_ecount(NumSamplers) ID3D11SamplerState *const *ppSamplers)
{
	HackerContext::PSSetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContextDirectMode::Begin(THIS_
	/* [annotation] */
	__in  ID3D11Asynchronous *pAsync)
{
	HackerContext::Begin(pAsync);
}

STDMETHODIMP_(void) HackerContextDirectMode::End(THIS_
	/* [annotation] */
	__in  ID3D11Asynchronous *pAsync)
{
	HackerContext::End(pAsync);
}

STDMETHODIMP HackerContextDirectMode::GetData(THIS_
	/* [annotation] */
	__in  ID3D11Asynchronous *pAsync,
	/* [annotation] */
	__out_bcount_opt(DataSize)  void *pData,
	/* [annotation] */
	__in  UINT DataSize,
	/* [annotation] */
	__in  UINT GetDataFlags)
{
	return HackerContext::GetData(pAsync, pData, DataSize, GetDataFlags);
}

STDMETHODIMP_(void) HackerContextDirectMode::SetPredication(THIS_
	/* [annotation] */
	__in_opt ID3D11Predicate *pPredicate,
	/* [annotation] */
	__in  BOOL PredicateValue)
{
	return HackerContext::SetPredication(pPredicate, PredicateValue);
}

STDMETHODIMP_(void) HackerContextDirectMode::GSSetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__in_ecount(NumViews) ID3D11ShaderResourceView *const *ppShaderResourceViews)
{
	SetShaderResources<&ID3D11DeviceContext1::GSSetShaderResources>(StartSlot, NumViews, ppShaderResourceViews, &gs_shader_resources, gsBoundPerEyeBuffer, draw_eye);
}

STDMETHODIMP_(void) HackerContextDirectMode::GSSetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__in_ecount(NumSamplers) ID3D11SamplerState *const *ppSamplers)
{
	HackerContext::GSSetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContextDirectMode::OMSetBlendState(THIS_
	/* [annotation] */
	__in_opt  ID3D11BlendState *pBlendState,
	/* [annotation] */
	__in_opt  const FLOAT BlendFactor[4],
	/* [annotation] */
	__in  UINT SampleMask)
{
	HackerContext::OMSetBlendState(pBlendState, BlendFactor, SampleMask);
}

STDMETHODIMP_(void) HackerContextDirectMode::OMSetDepthStencilState(THIS_
	/* [annotation] */
	__in_opt  ID3D11DepthStencilState *pDepthStencilState,
	/* [annotation] */
	__in  UINT StencilRef)
{
	if (pDepthStencilState) {
		D3D11_DEPTH_STENCIL_DESC depth_desc;
		pDepthStencilState->GetDesc(&depth_desc);
		depth_write_mask = depth_desc.DepthWriteMask;
		depth_enabled = depth_desc.DepthEnable;
		depth_func = depth_desc.DepthFunc;
	}
	HackerContext::OMSetDepthStencilState(pDepthStencilState, StencilRef);
}

STDMETHODIMP_(void) HackerContextDirectMode::SOSetTargets(THIS_
	/* [annotation] */
	__in_range(0, D3D11_SO_BUFFER_SLOT_COUNT)  UINT NumBuffers,
	/* [annotation] */
	__in_ecount_opt(NumBuffers)  ID3D11Buffer *const *ppSOTargets,
	/* [annotation] */
	__in_ecount_opt(NumBuffers)  const UINT *pOffsets)
{
	HackerContext::SOSetTargets(NumBuffers, ppSOTargets, pOffsets);
}

bool HackerContextDirectMode::BeforeDispatch(DispatchContextDM *data)
{
	if (G->hunting == HUNTING_MODE_ENABLED) {
		if (G->DumpUsage)
			RecordComputeShaderStats();
		if (mCurrentComputeShader == G->mSelectedComputeShader) {
			if (G->marking_mode == MarkingMode::SKIP)
				return false;
		}
		if (!G->fix_enabled) {
			mContextProxy->BeforeDispatch(&data->call_info_dm);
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
			mContextProxy->BeforeDispatch(&data->call_info_dm);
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
		//if (G->shader_regex_patch_mode == 0)
			//DeferredShaderReplacementBeforeDispatch();
	}
	// Override settings?
	if (mSetComputeShader)
	{
		if (mSetComputeShader->mShaderOverride) {
			//LogDebug("blah 5 \n");
			data->post_commands = &mSetComputeShader->mShaderOverride->post_command_list;
			// XXX: Not using ProcessShaderOverride() as a
			// lot of it's logic doesn't really apply to
			// compute shaders. The main thing we care
			// about is the command list, so just run that:
			RunCommandList(mHackerDeviceDM, this, &mSetComputeShader->mShaderOverride->command_list, &data->call_info, false);
			if (data->call_info.skip)
				return false;
		}
		data->call_info_dm.other_eye = dispatch_eye == Eye::Left ? Eye::Right : Eye::Left;
		mContextProxy->BeforeDispatch(&data->call_info_dm);
	}
	return true;
}

void HackerContextDirectMode::ShadersBeforeDrawFixDisabled(DrawContextDM* data)
{
	data->call_info_dm.other_eye = draw_eye == Eye::Left ? Eye::Right : Eye::Left;
	mNumCurrentEyeSwitch = 0;
	mNumOtherEyeSwitch = 0;
	if (mSetVertexShader != nullptr)
	{
		data->call_info_dm.rasterShaderCount++;
		mContextProxy->VertexShaderBeforeDraw(&data->call_info_dm);
	}
	else
		NumBatchesVS = 0;
	if (mSetPixelShader != nullptr) {
		mContextProxy->PixelShaderBeforeDraw(&data->call_info_dm);
	}
	else
		NumBatchesPS = 0;
	if (mSetHullShader != nullptr)
	{
		data->call_info_dm.rasterShaderCount++;
		mContextProxy->HullShaderBeforeDraw(&data->call_info_dm);
	}
	else
		NumBatchesHS = 0;
	if (mSetDomainShader != nullptr)
	{
		data->call_info_dm.rasterShaderCount++;
		mContextProxy->DomainShaderBeforeDraw(&data->call_info_dm);
	}
	else
		NumBatchesDS = 0;
	if (mSetGeometryShader != nullptr)
	{
		data->call_info_dm.rasterShaderCount++;
		mContextProxy->GeometryShaderBeforeDraw(&data->call_info_dm);
	}
	else
		NumBatchesGS = 0;

	data->call_info_dm.stereo_inputs = (data->call_info_dm.stereo_inputs || NumBatchesPS || NumBatchesVS || NumBatchesGS || NumBatchesDS || NumBatchesHS);

}

//void HackerContextDirectMode::AfterDispatch(DispatchContext *context)
//{
//	if (context->post_commands)
//		RunCommandList(mHackerDeviceDM, this, context->post_commands, &context->call_info, true);
//}

STDMETHODIMP_(void) HackerContextDirectMode::Dispatch(THIS_
	/* [annotation] */
	__in  UINT ThreadGroupCountX,
	/* [annotation] */
	__in  UINT ThreadGroupCountY,
	/* [annotation] */
	__in  UINT ThreadGroupCountZ)
{
	DispatchContextDM context = DispatchContextDM(ThreadGroupCountX, ThreadGroupCountY, ThreadGroupCountZ );
	if (BeforeDispatch(&context))
	{
		mActualOrigContext1->Dispatch(ThreadGroupCountX, ThreadGroupCountY, ThreadGroupCountZ);
		if (context.call_info_dm.duplicate)
		{
			LogDebug("duplicate dispatch \n");
			mContextProxy->SwitchResourcesAfterDispatch(&context.call_info_dm);
			mActualOrigContext1->Dispatch(ThreadGroupCountX, ThreadGroupCountY, ThreadGroupCountZ);
		}
	}
	else
		Profiling::skipped_draw_calls++;
	AfterDispatchDM(&context);
}

STDMETHODIMP_(void) HackerContextDirectMode::DispatchIndirect(THIS_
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
	DispatchContextDM context = DispatchContextDM(&pBufferForArgs, AlignedByteOffsetForArgs, pHackerBuffer);
	if (BeforeDispatch(&context)) {
		if (pHackerBuffer)
		{
			if (pHackerBuffer->mRightBuffer)
			{
				if (dispatch_eye == Eye::Left)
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
		mActualOrigContext1->DispatchIndirect(pCurrentBuffer, AlignedByteOffsetForArgs);
		if (context.call_info_dm.duplicate)
		{
			LogDebug("duplicate dispatch \n");
			mContextProxy->SwitchResourcesAfterDispatch(&context.call_info_dm);
			mActualOrigContext1->DispatchIndirect(pOtherBuffer, AlignedByteOffsetForArgs);
		}
	}
	else
		Profiling::skipped_draw_calls++;

	AfterDispatchDM(&context);
}

STDMETHODIMP_(void) HackerContextDirectMode::RSSetState(THIS_
	/* [annotation] */
	__in_opt  ID3D11RasterizerState *pRasterizerState)
{
	ID3D11RasterizerState* pOrigRasterizerState = pRasterizerState;
	HackerRasterizerState* pNewState = reinterpret_cast<HackerRasterizerState*>(pRasterizerState);
	if (pNewState) {
		pNewState->mOrigRasterizerState->AddRef();
		pOrigRasterizerState = pNewState->mOrigRasterizerState;
		mScissorEnabled = pNewState->mOrigScissorEnabled;
	}
	else
		mScissorEnabled = false;
	if (mHackerRasterizerState)
		mHackerRasterizerState->Release();
	mHackerRasterizerState = pNewState;
	mActualOrigContext1->RSSetState(pOrigRasterizerState);
}

STDMETHODIMP_(void) HackerContextDirectMode::RSSetViewports(THIS_
	/* [annotation] */
	__in_range(0, D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE)  UINT NumViewports,
	/* [annotation] */
	__in_ecount_opt(NumViewports)  const D3D11_VIEWPORT *pViewports)
{
	HackerContext::RSSetViewports(NumViewports, pViewports);
}

STDMETHODIMP_(void) HackerContextDirectMode::RSSetScissorRects(THIS_
	/* [annotation] */
	__in_range(0, D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE)  UINT NumRects,
	/* [annotation] */
	__in_ecount_opt(NumRects)  const D3D11_RECT *pRects)
{
	 HackerContext::RSSetScissorRects(NumRects, pRects);
}
STDMETHODIMP_(void) HackerContextDirectMode::CopySubresourceRegion(THIS_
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
	HackerContext::CopySubresourceRegion(pDstResource, DstSubresource, DstX, DstY, DstZ, pSrcResource, SrcSubresource, pSrcBox);
}

STDMETHODIMP_(void) HackerContextDirectMode::CopyResource(THIS_
	/* [annotation] */
	__in  ID3D11Resource *pDstResource,
	/* [annotation] */
	__in  ID3D11Resource *pSrcResource)
{
	if (G->hunting && G->track_texture_updates != 2) { // Any hunting mode - want to catch hash contamination even while soft disabled
		MarkResourceHashContaminated(pDstResource, 0, pSrcResource, 0, 'C', 0, 0, 0, NULL);
	}
	ID3D11Resource *pOrigResourceSrc = pSrcResource;
	ID3D11Resource *pOrigResourceDst = pDstResource;
	HackerResource *pHackerResSrc = nullptr;
	HackerResource* pHackerResDst = nullptr;
	HRESULT hr = pSrcResource->QueryInterface(IID_HackerResource, (void**)&pHackerResSrc);
	if (!FAILED(hr) && pHackerResSrc)
		pOrigResourceSrc = pHackerResSrc->origResource;
	hr = pDstResource->QueryInterface(IID_HackerResource, (void**)&pHackerResDst);
	if (!FAILED(hr) && pHackerResDst)
		pOrigResourceDst = pHackerResDst->origResource;

	mContextProxy->CopyResource(pHackerResDst, pHackerResSrc, pOrigResourceDst, pOrigResourceSrc);
	/*if (pHackerResSrc && pHackerResSrc->is_stereo())
	{
		if (pHackerResDst && pHackerResDst->stereoAllowed)
		{
			if (!pHackerResDst->is_stereo())
			{
				pHackerResDst->deferred_stereoize();
			}
			if (pHackerResSrc->m_rt_stereo_mode == RenderTargetStereoMode::Duplication)
			{
				mActualOrigContext1->CopyResource(pOrigResourceDst, pOrigResourceSrc);
				mActualOrigContext1->CopyResource(pHackerResDst->rightResource, pHackerResSrc->rightResource);
			}
			else
				mActualOrigContext1->CopyResource(pOrigResourceDst, pOrigResourceSrc);
		}
		else {
			if (pHackerResSrc->m_rt_stereo_mode == RenderTargetStereoMode::Duplication)
				mActualOrigContext1->CopyResource(pOrigResourceDst, pOrigResourceSrc);
			else
			{
				for (UINT mip = 0; mip < pHackerResSrc->mip_levels; mip++)
					mActualOrigContext1->CopySubresourceRegion(pOrigResourceDst, mip, 0, 0, 0, pOrigResourceSrc, mip, nullptr);
			}
		}
	}
	else {
		if (pHackerResDst)
		{
			if (pHackerResDst->is_stereo())
			{
				if (pHackerResDst->m_rt_stereo_mode == RenderTargetStereoMode::Duplication)
				{
					mActualOrigContext1->CopyResource(pOrigResourceDst, pOrigResourceSrc);
					mActualOrigContext1->CopyResource(pHackerResDst->rightResource, pOrigResourceSrc);
				}
				else {
					for (UINT mip = 0; mip < pHackerResDst->mip_levels; mip++) {
						mActualOrigContext1->CopySubresourceRegion(pOrigResourceDst, mip, 0, 0, 0, pOrigResourceSrc, mip, nullptr);
						mActualOrigContext1->CopySubresourceRegion(pOrigResourceDst, (mip + (pHackerResDst->array_size * pHackerResDst->mip_levels)), 0, 0, 0, pOrigResourceSrc, mip, nullptr);
					}
				}
			}
			else
			{
				if (pHackerResDst->m_rt_stereo_mode == RenderTargetStereoMode::Array)
				{
					for (UINT mip = 0; mip < pHackerResDst->mip_levels; mip++)
						mActualOrigContext1->CopySubresourceRegion(pOrigResourceDst, mip, 0, 0, 0, pOrigResourceSrc, mip, nullptr);
				}else
					mActualOrigContext1->CopyResource(pOrigResourceDst, pOrigResourceSrc);
			}
		}
		else
			mActualOrigContext1->CopyResource(pOrigResourceDst, pOrigResourceSrc);
	}*/

	if (mHackerDeviceDM->depth_buffer != nullptr && !(mHackerDeviceDM->depth_buffer->orig_desc.SampleDesc.Count > 1))
	{
		if (mHackerDeviceDM->depth_buffer->mOrigTexture2D == pOrigResourceSrc)
		{
			D3D11_TEXTURE2D_DESC desc;
			reinterpret_cast<ID3D11Texture2D*>(pOrigResourceDst)->GetDesc(&desc);
			if (desc.BindFlags & D3D11_BIND_SHADER_RESOURCE)
			{
				if (mHackerDeviceDM->depth_buffer->depth_buffer_copied_by_game)
					mHackerDeviceDM->depth_buffer->depth_buffer_copied_by_game->Release();
				mHackerDeviceDM->depth_buffer->depth_buffer_copied_this_frame = true;
				mHackerDeviceDM->depth_buffer->depth_buffer_copied_by_game = reinterpret_cast<ID3D11Texture2D*>(pOrigResourceDst);
				mHackerDeviceDM->depth_buffer->depth_buffer_copied_by_game->AddRef();
			}
		}
	}

	if (G->track_texture_updates == 1)
		PropagateResourceHash(pDstResource, pSrcResource);
}

STDMETHODIMP_(void) HackerContextDirectMode::UpdateSubresource(THIS_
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
	HackerContext::UpdateSubresource(pDstResource, DstSubresource, pDstBox, pSrcData, SrcRowPitch, SrcDepthPitch);
}

STDMETHODIMP_(void) HackerContextDirectMode::CopyStructureCount(THIS_
	/* [annotation] */
	__in  ID3D11Buffer *pDstBuffer,
	/* [annotation] */
	__in  UINT DstAlignedByteOffset,
	/* [annotation] */
	__in  ID3D11UnorderedAccessView *pSrcView)
{
	HackerContext::CopyStructureCount(pDstBuffer, DstAlignedByteOffset, pSrcView);
}

STDMETHODIMP_(void) HackerContextDirectMode::ClearUnorderedAccessViewUint(THIS_
	/* [annotation] */
	__in  ID3D11UnorderedAccessView *pUnorderedAccessView,
	/* [annotation] */
	__in  const UINT Values[4])
{
	RunViewCommandList(mHackerDeviceDM, this, &G->clear_uav_uint_command_list, pUnorderedAccessView, false);
	mContextProxy->ClearUnorderedAccessViewUint(pUnorderedAccessView, Values);
	RunViewCommandList(mHackerDeviceDM, this, &G->post_clear_uav_uint_command_list, pUnorderedAccessView, true);
}

STDMETHODIMP_(void) HackerContextDirectMode::ClearUnorderedAccessViewFloat(THIS_
	/* [annotation] */
	__in  ID3D11UnorderedAccessView *pUnorderedAccessView,
	/* [annotation] */
	__in  const FLOAT Values[4])
{
	RunViewCommandList(mHackerDeviceDM, this, &G->clear_uav_float_command_list, pUnorderedAccessView, false);
	mContextProxy->ClearUnorderedAccessViewFloat(pUnorderedAccessView, Values);
	RunViewCommandList(mHackerDeviceDM, this, &G->post_clear_uav_float_command_list, pUnorderedAccessView, true);
}

STDMETHODIMP_(void) HackerContextDirectMode::ClearDepthStencilView(THIS_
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
		if (mHackerDeviceDM->preserve_depth_buffers && pDepthStencilWrapper->mHackerResource && mHackerDeviceDM->depth_buffer == pDepthStencilWrapper->mHackerResource && (ClearFlags & D3D11_CLEAR_DEPTH))
		{
			PreserveDepthBuffer();
			//LogInfo("  Clear db \n");
			//EnterCriticalSectionPretty(&mHackerDeviceDM->preserve_clear_cs);
			//// Reset draw call stats for clears
			//auto current_stats = *pCurrentClearStats;
			//pCurrentClearStats->vertices_count = 0;
			//pCurrentClearStats->drawcall_count = 0;
			//bool preserve_depth_buffer = false;
			//if (*pStartClearIndex == -1)
			//{
			//	*pStartClearStats = current_stats;
			//	*pStartClearIndex = mHackerDeviceDM->clear_index;
			//}
			////// Reset draw call stats for clears
			////auto current_stats = current_clear_stats;
			////current_clear_stats.vertices_count = 0;
			////current_clear_stats.drawcall_count = 0;
			////bool preserve_depth_buffer = false;
			////EnterCriticalSectionPretty(&mHackerDeviceDM->preserve_clear_cs);
			////if (start_clear_index == -1)
			////{
			////	start_clear_stats = current_stats;
			////	start_clear_index = mHackerDeviceDM->clear_index;
			////}
			//if (mHackerDeviceDM->depth_clear_index_override == (std::numeric_limits<UINT>::max)())
			//{
			//	if (mHackerDeviceDM->preserve_index == mHackerDeviceDM->clear_index)
			//		preserve_depth_buffer = true;
			//	LogInfo("current_stats.vertices_count - %i, mHackerDeviceDM->best_clear_count - %i \n", current_stats.vertices_count, mHackerDeviceDM->best_clear_count);
			//	if (current_stats.vertices_count > mHackerDeviceDM->best_clear_count)
			//	{
			//		mHackerDeviceDM->best_clear_count = current_stats.vertices_count;
			//		mHackerDeviceDM->next_preserve_index = mHackerDeviceDM->clear_index;
			//	}
			//	LogInfo("mHackerDeviceDM->next_preserve_index - %i \n", mHackerDeviceDM->next_preserve_index);
			//}
			//else if (mHackerDeviceDM->clear_index == mHackerDeviceDM->depth_clear_index_override)
			//	preserve_depth_buffer = true;
			//++mHackerDeviceDM->clear_index;
			//LeaveCriticalSection(&mHackerDeviceDM->preserve_clear_cs);

			//if (preserve_depth_buffer)
			//{
			//	LogInfo("  Clear preserved \n");
			//	mHackerDeviceDM->depth_buffer->PreserveDepthBuffer(this);
			//}
		}
		if (pDepthStencilWrapper->mRightDepthStencilView)
			mActualOrigContext1->ClearDepthStencilView(pDepthStencilWrapper->mRightDepthStencilView, ClearFlags, Depth, Stencil);
	}
	RunViewCommandList(mHackerDeviceDM, this, &G->clear_dsv_command_list, pDepthStencilView, false);
	mActualOrigContext1->ClearDepthStencilView(pOrigDepthStencilView, ClearFlags, Depth, Stencil);
	RunViewCommandList(mHackerDeviceDM, this, &G->post_clear_dsv_command_list, pDepthStencilView, true);
}

STDMETHODIMP_(void) HackerContextDirectMode::GenerateMips(THIS_
	/* [annotation] */
	__in  ID3D11ShaderResourceView *pShaderResourceView)
{
	HackerContext::GenerateMips(pShaderResourceView);
}

STDMETHODIMP_(void) HackerContextDirectMode::SetResourceMinLOD(THIS_
	/* [annotation] */
	__in  ID3D11Resource *pResource,
	FLOAT MinLOD)
{
	HackerContext::SetResourceMinLOD(pResource, MinLOD);
}

STDMETHODIMP_(FLOAT) HackerContextDirectMode::GetResourceMinLOD(THIS_
	/* [annotation] */
	__in  ID3D11Resource *pResource)
{
	return HackerContext::GetResourceMinLOD(pResource);
}

STDMETHODIMP_(void) HackerContextDirectMode::ResolveSubresource(THIS_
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
	HackerContext::ResolveSubresource(pDstResource, DstSubresource, pSrcResource, SrcSubresource, Format);
}

STDMETHODIMP_(void) HackerContextDirectMode::ExecuteCommandList(THIS_
	/* [annotation] */
	__in  ID3D11CommandList *pCommandList,
	BOOL RestoreContextState)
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

STDMETHODIMP_(void) HackerContextDirectMode::HSSetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__in_ecount(NumViews)  ID3D11ShaderResourceView *const *ppShaderResourceViews)
{
	SetShaderResources<&ID3D11DeviceContext1::HSSetShaderResources>(StartSlot, NumViews, ppShaderResourceViews, &hs_shader_resources, hsBoundPerEyeBuffer, draw_eye);
}

STDMETHODIMP_(void) HackerContextDirectMode::HSSetShader(THIS_
	/* [annotation] */
	__in_opt  ID3D11HullShader *pHullShader,
	/* [annotation] */
	__in_ecount_opt(NumClassInstances)  ID3D11ClassInstance *const *ppClassInstances,
	UINT NumClassInstances)
{
	mContextProxy->HSSetShader(pHullShader, ppClassInstances, NumClassInstances);
	//HackerHullShader* pNewShader = reinterpret_cast<HackerHullShader*>(pHullShader);
	//if (pNewShader)
	//	pNewShader->mOrigShader->AddRef();
	//if (mSetHullShader)
	//	mSetHullShader->Release();
	//mSetHullShader = pNewShader;
	//ID3D11HullShader *pRealShader = SetShader<ID3D11HullShader, HackerHullShader, &ID3D11DeviceContext::HSSetShader>
	//	(mSetHullShader, ppClassInstances, NumClassInstances,
	//		&G->mVisitedHullShaders,
	//		G->mSelectedHullShader,
	//		&mCurrentHullShader);
	//if (mSetHullShader)
	//{
	//	if (mSetHullShader->mShaderFix) {
	//		if (defer_BindStereoHull)
	//		{
	//			defer_BindStereoHull = false;
	//			mSetHullShader->BindStereoResourcesForShaderFix(mActualOrigContext1);
	//		}
	//		//mSetRealShaderHS = pRealShader;
	//		//mActualOrigContext1->HSSetShader(mSetRealShaderHS, ppClassInstances, NumClassInstances);
	//	}
	//	/*else if (mSetHullShader->mVPosReg >= 0)
	//	{
	//		mNumClassInstancesHS = NumClassInstances;
	//		for (UINT i = 0; i < NumClassInstances; i++)
	//			mSetHullClassInstances[i] = ppClassInstances[i];
	//	}
	//	else {*/
	//		mSetRealShaderHS = pRealShader;
	//		mActualOrigContext1->HSSetShader(mSetRealShaderHS, ppClassInstances, NumClassInstances);
	//	//}
	//}
	//else {
	//	mSetRealShaderHS = pRealShader;
	//	mActualOrigContext1->HSSetShader(mSetRealShaderHS, ppClassInstances, NumClassInstances);
	//}
}

STDMETHODIMP_(void) HackerContextDirectMode::HSSetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__in_ecount(NumSamplers)  ID3D11SamplerState *const *ppSamplers)
{
	HackerContext::HSSetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContextDirectMode::HSSetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__in_ecount(NumBuffers)  ID3D11Buffer *const *ppConstantBuffers)
{
	 HackerContext::HSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContextDirectMode::DSSetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__in_ecount(NumViews)  ID3D11ShaderResourceView *const *ppShaderResourceViews)
{
	SetShaderResources<&ID3D11DeviceContext1::DSSetShaderResources>(StartSlot, NumViews, ppShaderResourceViews, &ds_shader_resources, dsBoundPerEyeBuffer, draw_eye);
}

STDMETHODIMP_(void) HackerContextDirectMode::DSSetShader(THIS_
	/* [annotation] */
	__in_opt  ID3D11DomainShader *pDomainShader,
	/* [annotation] */
	__in_ecount_opt(NumClassInstances)  ID3D11ClassInstance *const *ppClassInstances,
	UINT NumClassInstances)
{
	mContextProxy->DSSetShader(pDomainShader, ppClassInstances, NumClassInstances);
	/*HackerDomainShader* pNewShader = reinterpret_cast<HackerDomainShader*>(pDomainShader);
	if (pNewShader)
		pNewShader->mOrigShader->AddRef();
	if (mSetDomainShader)
		mSetDomainShader->Release();
	mSetDomainShader = pNewShader;
	ID3D11DomainShader *pRealShader = SetShader<ID3D11DomainShader, HackerDomainShader, &ID3D11DeviceContext::DSSetShader>
		(mSetDomainShader, ppClassInstances, NumClassInstances,
			&G->mVisitedDomainShaders,
			G->mSelectedDomainShader,
			&mCurrentDomainShader);
	if (mSetDomainShader)
	{
		if (mSetDomainShader->mShaderFix) {
			if (defer_BindStereoDomain)
			{
				defer_BindStereoDomain = false;
				mSetDomainShader->BindStereoResourcesForShaderFix(mActualOrigContext1);
			}
			mSetRealShaderDS = pRealShader;
			mActualOrigContext1->DSSetShader(mSetRealShaderDS, ppClassInstances, NumClassInstances);
		}
		else if (mSetDomainShader->mVPosReg >= 0)
		{
			mNumClassInstancesDS = NumClassInstances;
			for (UINT i = 0; i < NumClassInstances; i++)
				mSetDomainClassInstances[i] = ppClassInstances[i];
		}
		else {
			mSetRealShaderDS = pRealShader;
			mActualOrigContext1->DSSetShader(mSetRealShaderDS, ppClassInstances, NumClassInstances);

		}
	}
	else {
		mSetRealShaderDS = pRealShader;
		mActualOrigContext1->DSSetShader(mSetRealShaderDS, ppClassInstances, NumClassInstances);

	}*/
}

STDMETHODIMP_(void) HackerContextDirectMode::DSSetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__in_ecount(NumSamplers)  ID3D11SamplerState *const *ppSamplers)
{
	HackerContext::DSSetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContextDirectMode::DSSetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__in_ecount(NumBuffers)  ID3D11Buffer *const *ppConstantBuffers)
{
	HackerContext::DSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContextDirectMode::CSSetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__in_ecount(NumViews)  ID3D11ShaderResourceView *const *ppShaderResourceViews)
{
	mContextProxy->CSSetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
	//SetShaderResources<&ID3D11DeviceContext1::CSSetShaderResources>(StartSlot, NumViews, ppShaderResourceViews, &cs_shader_resources, csBoundPerEyeBuffer, draw_eye);
}

STDMETHODIMP_(void) HackerContextDirectMode::CSSetUnorderedAccessViews(THIS_
	/* [annotation] */
	__in_range(0, D3D11_PS_CS_UAV_REGISTER_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_PS_CS_UAV_REGISTER_COUNT - StartSlot)  UINT NumUAVs,
	/* [annotation] */
	__in_ecount(NumUAVs)  ID3D11UnorderedAccessView *const *ppUnorderedAccessViews,
	/* [annotation] */
	__in_ecount(NumUAVs)  const UINT *pUAVInitialCounts)
{
	HackerContext::CSSetUnorderedAccessViews(StartSlot, NumUAVs, ppUnorderedAccessViews, pUAVInitialCounts);
}

//
//// C++ function template of common code shared by all XXSetShader functions:
//template <class ID3D11Shader, class ID3D11ShaderWrapper,
//	 void (__stdcall ID3D11DeviceContext::*OrigSetShader)(THIS_
//			 ID3D11Shader *pShader,
//			 ID3D11ClassInstance *const *ppClassInstances,
//			 UINT NumClassInstances)
//	 >
//	ID3D11Shader* HackerContextDirectMode::SetShader(THIS_
//	/* [annotation] */
//	__in_opt ID3D11ShaderWrapper *pShaderWrapper,
//	/* [annotation] */
//	__in_ecount_opt(NumClassInstances) ID3D11ClassInstance *const *ppClassInstances,
//	UINT NumClassInstances,
//	std::set<UINT64> *visitedShaders,
//	UINT64 selectedShader,
//	UINT64 *currentShaderHash)//,
//	//ID3D11Shader **currentShaderHandle)
//{
//	ID3D11Shader *repl_shader = NULL;
//
//	// Always update the current shader handle no matter what so we can
//	// reliably check if a shader of a given type is bound and for certain
//	// types of old style filtering:
//	if (G->hunting == HUNTING_MODE_ENABLED) {
//		if (pShaderWrapper) 
//		{
//			repl_shader = pShaderWrapper->mOrigShader;
//			*currentShaderHash = pShaderWrapper->mHash;
//			LogDebug("  shader found: handle = %p, hash = %016I64x\n", pShaderWrapper->mOrigShader, *currentShaderHash);
//			EnterCriticalSectionPretty(&G->mCriticalSection);
//			visitedShaders->insert(pShaderWrapper->mHash);
//			LeaveCriticalSection(&G->mCriticalSection);
//			// If the shader has been live reloaded from ShaderFixes, use the new one
//			// No longer conditional on G->hunting now that hunting may be soft enabled via key binding
//			if (pShaderWrapper->replacement) {
//				LogDebug("  shader replaced by: %p\n", pShaderWrapper->replacement);
//
//				// It might make sense to Release() the original shader, to recover memory on GPU
//				//   -Bo3b
//				// No - we're already not incrementing the refcount since we don't bind it, and if we
//				// released the original it would mean the game has an invalid pointer and can crash.
//				// I wouldn't worry too much about GPU memory usage beyond leaks - the driver has a
//				// full virtual memory system and can swap rarely used resources out to system memory.
//				// If we did want to do better here we could return a wrapper object when the game
//				// creates the original shader, and manage original/replaced/reverted/etc from there.
//				//   -DSS
//				repl_shader = (ID3D11Shader*)pShaderWrapper->replacement;
//			}
//			// Replacement map.
//			if (G->marking_mode == MarkingMode::ORIGINAL || !G->fix_enabled) {
//				if ((selectedShader == *currentShaderHash || !G->fix_enabled) && pShaderWrapper->mNonFixedShader) {
//					repl_shader = (ID3D11Shader*)pShaderWrapper->mNonFixedShader;
//				}
//			}
//		}
//		else
//			*currentShaderHash = 0;
//	}
//	else {
//		if (pShaderWrapper) {
//			//ID3D11Shader *pShader = pShaderWrapper->mOrigShader;
//			repl_shader = pShaderWrapper->mOrigShader;
//			// If the shader has been live reloaded from ShaderFixes, use the new one
//			// No longer conditional on G->hunting now that hunting may be soft enabled via key binding
//			//ShaderReload::iterator it = lookup_reloaded_shader(pShaderWrapper);
//			//if (it != G->mReloadedShaders.end() && (*it)->replacement != NULL) {
//			if (pShaderWrapper->replacement) {
//				LogDebug("  shader replaced by: %p\n", pShaderWrapper->replacement);
//
//				// It might make sense to Release() the original shader, to recover memory on GPU
//				//   -Bo3b
//				// No - we're already not incrementing the refcount since we don't bind it, and if we
//				// released the original it would mean the game has an invalid pointer and can crash.
//				// I wouldn't worry too much about GPU memory usage beyond leaks - the driver has a
//				// full virtual memory system and can swap rarely used resources out to system memory.
//				// If we did want to do better here we could return a wrapper object when the game
//				// creates the original shader, and manage original/replaced/reverted/etc from there.
//				//   -DSS
//				repl_shader = (ID3D11Shader*)pShaderWrapper->replacement;
//			}
//		}
//	}
//	return repl_shader;
//	// Call through to original XXSetShader, but pShader may have been replaced.
//	//(mActualOrigContext1->*OrigSetShader)(repl_shader, ppClassInstances, NumClassInstances);
//}

STDMETHODIMP_(void) HackerContextDirectMode::CSSetShader(THIS_
	/* [annotation] */
	__in_opt  ID3D11ComputeShader *pComputeShader,
	/* [annotation] */
	__in_ecount_opt(NumClassInstances)  ID3D11ClassInstance *const *ppClassInstances,
	UINT NumClassInstances)
{
	mContextProxy->CSSetShader(pComputeShader, ppClassInstances, NumClassInstances);
	//HackerComputeShader* pNewShader = reinterpret_cast<HackerComputeShader*>(pComputeShader);
	//if (pNewShader)
	//	pNewShader->mOrigShader->AddRef();
	//if (mSetComputeShader)
	//	mSetComputeShader->Release();
	//mSetComputeShader = pNewShader;
	//mActualOrigContext1->CSSetShader(SetShader<ID3D11ComputeShader, HackerComputeShader, &ID3D11DeviceContext::CSSetShader>
	//	(mSetComputeShader, ppClassInstances, NumClassInstances,
	//		&G->mVisitedComputeShaders,
	//		G->mSelectedComputeShader,
	//		&mCurrentComputeShader), ppClassInstances, NumClassInstances);
	//if (defer_BindStereoCompute && mSetComputeShader && mSetComputeShader->mShaderFix) {
	//	defer_BindStereoCompute = false;
	//	mSetComputeShader->BindStereoResourcesForShaderFix(mActualOrigContext1);
	//}
}

STDMETHODIMP_(void) HackerContextDirectMode::CSSetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__in_ecount(NumSamplers)  ID3D11SamplerState *const *ppSamplers)
{
	HackerContext::CSSetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContextDirectMode::CSSetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__in_ecount(NumBuffers)  ID3D11Buffer *const *ppConstantBuffers)
{
	HackerContext::CSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContextDirectMode::VSGetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__out_ecount(NumBuffers)  ID3D11Buffer **ppConstantBuffers)
{
	HackerContext::VSGetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContextDirectMode::PSGetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__out_ecount(NumViews)  ID3D11ShaderResourceView **ppShaderResourceViews)
{
	HackerContext::PSGetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
}

STDMETHODIMP_(void) HackerContextDirectMode::PSGetShader(THIS_
	/* [annotation] */
	__out  ID3D11PixelShader **ppPixelShader,
	/* [annotation] */
	__out_ecount_opt(*pNumClassInstances)  ID3D11ClassInstance **ppClassInstances,
	/* [annotation] */
	__inout_opt  UINT *pNumClassInstances)
{
	mContextProxy->PSGetShader(ppPixelShader, ppClassInstances, pNumClassInstances);
	//if (mSetPixelShader && mSetPixelShader->mScissorRectShaderPermitted)
	//	GetShader<ID3D11PixelShader, HackerPixelShader, &ID3D11DeviceContext::PSGetShader>(ppPixelShader, ppClassInstances, pNumClassInstances, mSetPixelShader, &mSetPixelClassInstances, mNumClassInstancesPS);
	//else
	//	GetShader<ID3D11PixelShader, HackerPixelShader, &ID3D11DeviceContext::PSGetShader>(ppPixelShader, ppClassInstances, pNumClassInstances, mSetPixelShader);
}

STDMETHODIMP_(void) HackerContextDirectMode::PSGetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__out_ecount(NumSamplers)  ID3D11SamplerState **ppSamplers)
{
	HackerContext::PSGetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContextDirectMode::VSGetShader(THIS_
	/* [annotation] */
	__out  ID3D11VertexShader **ppVertexShader,
	/* [annotation] */
	__out_ecount_opt(*pNumClassInstances)  ID3D11ClassInstance **ppClassInstances,
	/* [annotation] */
	__inout_opt  UINT *pNumClassInstances)
{
	mContextProxy->VSGetShader(ppVertexShader, ppClassInstances, pNumClassInstances);
	//if (mSetVertexShader && !mSetVertexShader->mShaderFix && (mSetVertexShader->mScissorRectShaderPermitted || mSetVertexShader->mHudShader || mSetVertexShader->mVPosReg >= 0))
	//	GetShader<ID3D11VertexShader, HackerVertexShader, &ID3D11DeviceContext::VSGetShader>(ppVertexShader, ppClassInstances, pNumClassInstances, mSetVertexShader, &mSetVertexClassInstances, mNumClassInstancesVS);
	//else
	//	GetShader<ID3D11VertexShader, HackerVertexShader, &ID3D11DeviceContext::VSGetShader>(ppVertexShader, ppClassInstances, pNumClassInstances, mSetVertexShader);

	/*if ((mSetVertexShader && mSetVertexShader->mHudShader) || G->dm_auto_scissor_rect)
	{
		if (ppVertexShader) {
			*ppVertexShader = reinterpret_cast<ID3D11VertexShader*>(mSetVertexShader);
			if (mSetVertexShader)
				mSetVertexShader->mOrigShader->AddRef();
		}
		if (pNumClassInstances && ppClassInstances)
		{
			*pNumClassInstances = mNumClassInstancesVS;
			for (UINT i = 0; i < mNumClassInstancesVS; i++)
			{
				ID3D11ClassInstance *pInst = mSetVertexClassInstances[i];
				ppClassInstances[i] = pInst;
				if (pInst)
					pInst->AddRef();
			}
		}
	}
	else {
		ID3D11VertexShader *pShader;
		mActualOrigContext1->VSGetShader(&pShader, ppClassInstances, pNumClassInstances);
		if (mSetVertexShader) {
			if (pShader != mSetVertexShader->mOrigShader)
			{
				mSetVertexShader->mOrigShader->AddRef();
				pShader->Release();
			
			}
		}
		if (ppVertexShader) 
			*ppVertexShader = reinterpret_cast<ID3D11VertexShader*>(mSetVertexShader);
	}*/
	// Todo: At GetShader, we need to return the original shader if it's been reloaded.
}

STDMETHODIMP_(void) HackerContextDirectMode::PSGetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__out_ecount(NumBuffers)  ID3D11Buffer **ppConstantBuffers)
{
	HackerContext::PSGetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContextDirectMode::IAGetInputLayout(THIS_
	/* [annotation] */
	__out  ID3D11InputLayout **ppInputLayout)
{
	 HackerContext::IAGetInputLayout(ppInputLayout);
}

STDMETHODIMP_(void) HackerContextDirectMode::IAGetVertexBuffers(THIS_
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
	 HackerContext::IAGetVertexBuffers(StartSlot, NumBuffers, ppVertexBuffers, pStrides, pOffsets);
}

STDMETHODIMP_(void) HackerContextDirectMode::IAGetIndexBuffer(THIS_
	/* [annotation] */
	__out_opt  ID3D11Buffer **pIndexBuffer,
	/* [annotation] */
	__out_opt  DXGI_FORMAT *Format,
	/* [annotation] */
	__out_opt  UINT *Offset)
{
	 HackerContext::IAGetIndexBuffer(pIndexBuffer, Format, Offset);
}

STDMETHODIMP_(void) HackerContextDirectMode::GSGetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__out_ecount(NumBuffers)  ID3D11Buffer **ppConstantBuffers)
{
	HackerContext::GSGetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContextDirectMode::GSGetShader(THIS_
	/* [annotation] */
	__out  ID3D11GeometryShader **ppGeometryShader,
	/* [annotation] */
	__out_ecount_opt(*pNumClassInstances)  ID3D11ClassInstance **ppClassInstances,
	/* [annotation] */
	__inout_opt  UINT *pNumClassInstances)
{
	mContextProxy->GSGetShader(ppGeometryShader, ppClassInstances, pNumClassInstances);
	/*if (mSetGeometryShader && !mSetGeometryShader->mShaderFix && mSetGeometryShader->mScissorRectShaderPermitted)
		GetShader<ID3D11GeometryShader, HackerGeometryShader, &ID3D11DeviceContext::GSGetShader>(ppGeometryShader, ppClassInstances, pNumClassInstances, mSetGeometryShader, &mSetGeometryClassInstances, mNumClassInstancesGS);
	else
		GetShader<ID3D11GeometryShader, HackerGeometryShader, &ID3D11DeviceContext::GSGetShader>(ppGeometryShader, ppClassInstances, pNumClassInstances, mSetGeometryShader);*/
}

STDMETHODIMP_(void) HackerContextDirectMode::IAGetPrimitiveTopology(THIS_
	/* [annotation] */
	__out  D3D11_PRIMITIVE_TOPOLOGY *pTopology)
{
	HackerContext::IAGetPrimitiveTopology(pTopology);
}

STDMETHODIMP_(void) HackerContextDirectMode::VSGetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__out_ecount(NumViews)  ID3D11ShaderResourceView **ppShaderResourceViews)
{
	HackerContext::VSGetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
}

STDMETHODIMP_(void) HackerContextDirectMode::VSGetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__out_ecount(NumSamplers)  ID3D11SamplerState **ppSamplers)
{
	HackerContext::VSGetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContextDirectMode::GetPredication(THIS_
	/* [annotation] */
	__out_opt  ID3D11Predicate **ppPredicate,
	/* [annotation] */
	__out_opt  BOOL *pPredicateValue)
{
	 HackerContext::GetPredication(ppPredicate, pPredicateValue);
}

STDMETHODIMP_(void) HackerContextDirectMode::GSGetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__out_ecount(NumViews)  ID3D11ShaderResourceView **ppShaderResourceViews)
{
	HackerContext::GSGetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
}

STDMETHODIMP_(void) HackerContextDirectMode::GSGetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__out_ecount(NumSamplers)  ID3D11SamplerState **ppSamplers)
{
	HackerContext::GSGetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContextDirectMode::OMGetRenderTargets(THIS_
	/* [annotation] */
	__in_range(0, D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT)  UINT NumViews,
	/* [annotation] */
	__out_ecount_opt(NumViews)  ID3D11RenderTargetView **ppRenderTargetViews,
	/* [annotation] */
	__out_opt  ID3D11DepthStencilView **ppDepthStencilView)
{
	HackerContext::OMGetRenderTargets(NumViews, ppRenderTargetViews, ppDepthStencilView);
}

STDMETHODIMP_(void) HackerContextDirectMode::OMGetRenderTargetsAndUnorderedAccessViews(THIS_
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
	HackerContext::OMGetRenderTargetsAndUnorderedAccessViews(NumRTVs, ppRenderTargetViews, ppDepthStencilView, UAVStartSlot, NumUAVs, ppUnorderedAccessViews);
}

STDMETHODIMP_(void) HackerContextDirectMode::OMGetBlendState(THIS_
	/* [annotation] */
	__out_opt  ID3D11BlendState **ppBlendState,
	/* [annotation] */
	__out_opt  FLOAT BlendFactor[4],
	/* [annotation] */
	__out_opt  UINT *pSampleMask)
{
	 HackerContext::OMGetBlendState(ppBlendState, BlendFactor, pSampleMask);
}

STDMETHODIMP_(void) HackerContextDirectMode::OMGetDepthStencilState(THIS_
	/* [annotation] */
	__out_opt  ID3D11DepthStencilState **ppDepthStencilState,
	/* [annotation] */
	__out_opt  UINT *pStencilRef)
{
	 HackerContext::OMGetDepthStencilState(ppDepthStencilState, pStencilRef);
}

STDMETHODIMP_(void) HackerContextDirectMode::SOGetTargets(THIS_
	/* [annotation] */
	__in_range(0, D3D11_SO_BUFFER_SLOT_COUNT)  UINT NumBuffers,
	/* [annotation] */
	__out_ecount(NumBuffers)  ID3D11Buffer **ppSOTargets)
{
	HackerContext::SOGetTargets(NumBuffers, ppSOTargets);
}

STDMETHODIMP_(void) HackerContextDirectMode::RSGetState(THIS_
	/* [annotation] */
	__out  ID3D11RasterizerState **ppRasterizerState)
{
	HackerContext::RSGetState(ppRasterizerState);
}

STDMETHODIMP_(void) HackerContextDirectMode::RSGetViewports(THIS_
	/* [annotation] */
	__inout /*_range(0, D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE )*/   UINT *pNumViewports,
	/* [annotation] */
	__out_ecount_opt(*pNumViewports)  D3D11_VIEWPORT *pViewports)
{
	HackerContext::RSGetViewports(pNumViewports, pViewports);
}

STDMETHODIMP_(void) HackerContextDirectMode::RSGetScissorRects(THIS_
	/* [annotation] */
	__inout /*_range(0, D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE )*/   UINT *pNumRects,
	/* [annotation] */
	__out_ecount_opt(*pNumRects)  D3D11_RECT *pRects)
{
	HackerContext::RSGetScissorRects(pNumRects, pRects);
}

STDMETHODIMP_(void) HackerContextDirectMode::HSGetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__out_ecount(NumViews)  ID3D11ShaderResourceView **ppShaderResourceViews)
{
	HackerContext::HSGetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
}

STDMETHODIMP_(void) HackerContextDirectMode::HSGetShader(THIS_
	/* [annotation] */
	__out  ID3D11HullShader **ppHullShader,
	/* [annotation] */
	__out_ecount_opt(*pNumClassInstances)  ID3D11ClassInstance **ppClassInstances,
	/* [annotation] */
	__inout_opt  UINT *pNumClassInstances)
{
	mContextProxy->HSGetShader(ppHullShader, ppClassInstances, pNumClassInstances);
	/*if (mSetHullShader && mSetHullShader->mScissorRectShaderPermitted)
		GetShader<ID3D11HullShader, HackerHullShader, &ID3D11DeviceContext::HSGetShader>(ppHullShader, ppClassInstances, pNumClassInstances, mSetHullShader, &mSetHullClassInstances, mNumClassInstancesHS);
	else
		GetShader<ID3D11HullShader, HackerHullShader, &ID3D11DeviceContext::HSGetShader>(ppHullShader, ppClassInstances, pNumClassInstances, mSetHullShader);*/

	//GetRasterShader<ID3D11HullShader, HackerHullShader, &ID3D11DeviceContext::HSGetShader>(ppHullShader, ppClassInstances, pNumClassInstances, mSetHullShader, &mSetHullClassInstances, mNumClassInstancesHS);
}

STDMETHODIMP_(void) HackerContextDirectMode::HSGetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__out_ecount(NumSamplers)  ID3D11SamplerState **ppSamplers)
{
	HackerContext::HSGetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContextDirectMode::HSGetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__out_ecount(NumBuffers)  ID3D11Buffer **ppConstantBuffers)
{
	HackerContext::HSGetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContextDirectMode::DSGetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__out_ecount(NumViews)  ID3D11ShaderResourceView **ppShaderResourceViews)
{
	HackerContext::DSGetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
}

STDMETHODIMP_(void) HackerContextDirectMode::DSGetShader(THIS_
	/* [annotation] */
	__out  ID3D11DomainShader **ppDomainShader,
	/* [annotation] */
	__out_ecount_opt(*pNumClassInstances)  ID3D11ClassInstance **ppClassInstances,
	/* [annotation] */
	__inout_opt  UINT *pNumClassInstances)
{
	mContextProxy->DSGetShader(ppDomainShader, ppClassInstances, pNumClassInstances);
	//GetRasterShader<ID3D11DomainShader, HackerDomainShader, &ID3D11DeviceContext::DSGetShader>(ppDomainShader, ppClassInstances, pNumClassInstances, mSetDomainShader, &mSetDomainClassInstances, mNumClassInstancesDS);
}

STDMETHODIMP_(void) HackerContextDirectMode::DSGetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__out_ecount(NumSamplers)  ID3D11SamplerState **ppSamplers)
{
	HackerContext::DSGetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContextDirectMode::DSGetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__out_ecount(NumBuffers)  ID3D11Buffer **ppConstantBuffers)
{
	HackerContext::DSGetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContextDirectMode::CSGetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__out_ecount(NumViews)  ID3D11ShaderResourceView **ppShaderResourceViews)
{
	HackerContext::CSGetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
}

STDMETHODIMP_(void) HackerContextDirectMode::CSGetUnorderedAccessViews(THIS_
	/* [annotation] */
	__in_range(0, D3D11_PS_CS_UAV_REGISTER_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_PS_CS_UAV_REGISTER_COUNT - StartSlot)  UINT NumUAVs,
	/* [annotation] */
	__out_ecount(NumUAVs)  ID3D11UnorderedAccessView **ppUnorderedAccessViews)
{
	HackerContext::CSGetUnorderedAccessViews(StartSlot, NumUAVs, ppUnorderedAccessViews);
}

STDMETHODIMP_(void) HackerContextDirectMode::CSGetShader(THIS_
	/* [annotation] */
	__out  ID3D11ComputeShader **ppComputeShader,
	/* [annotation] */
	__out_ecount_opt(*pNumClassInstances)  ID3D11ClassInstance **ppClassInstances,
	/* [annotation] */
	__inout_opt  UINT *pNumClassInstances)
{
	mContextProxy->CSGetShader(ppComputeShader, ppClassInstances, pNumClassInstances);
	//GetShader<ID3D11ComputeShader, HackerComputeShader, &ID3D11DeviceContext::CSGetShader>(ppComputeShader, ppClassInstances, pNumClassInstances, mSetComputeShader);
}

STDMETHODIMP_(void) HackerContextDirectMode::CSGetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__out_ecount(NumSamplers)  ID3D11SamplerState **ppSamplers)
{
	HackerContext::CSGetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContextDirectMode::CSGetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__out_ecount(NumBuffers)  ID3D11Buffer **ppConstantBuffers)
{
	HackerContext::CSGetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContextDirectMode::ClearState(THIS)
{
	 HackerContext::ClearState();
}

STDMETHODIMP_(void) HackerContextDirectMode::Flush(THIS)
{
	 HackerContext::Flush();
}

STDMETHODIMP_(D3D11_DEVICE_CONTEXT_TYPE) HackerContextDirectMode::GetType(THIS)
{
	return HackerContext::GetType();
}

STDMETHODIMP_(UINT) HackerContextDirectMode::GetContextFlags(THIS)
{
	return HackerContext::GetContextFlags();
}

STDMETHODIMP HackerContextDirectMode::FinishCommandList(THIS_
	BOOL RestoreDeferredContextState,
	/* [annotation] */
	__out_opt  ID3D11CommandList **ppCommandList)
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
// -----------------------------------------------------------------------------------------------
// The rest of these methods are all the primary code for the tool, Direct3D calls that we override
// in order to replace or modify shaders.

STDMETHODIMP_(void) HackerContextDirectMode::VSSetShader(THIS_
	/* [annotation] */
	__in_opt ID3D11VertexShader *pVertexShader,
	/* [annotation] */
	__in_ecount_opt(NumClassInstances) ID3D11ClassInstance *const *ppClassInstances,
	UINT NumClassInstances)
{
	/*HackerVertexShader* pNewShader = reinterpret_cast<HackerVertexShader*>(pVertexShader);
	if (pNewShader)
		pNewShader->mOrigShader->AddRef();
	if (mSetVertexShader)
		mSetVertexShader->Release();
	mSetVertexShader = pNewShader;
	ID3D11VertexShader *pRealShader = SetShader<ID3D11VertexShader, HackerVertexShader, &ID3D11DeviceContext::VSSetShader>
		(mSetVertexShader, ppClassInstances, NumClassInstances,
			&G->mVisitedVertexShaders,
			G->mSelectedVertexShader,
			&mCurrentVertexShader);
	if (mSetVertexShader)
	{
		if (mSetVertexShader->mShaderFix)
		{
			if (defer_BindStereoVertex)
			{
				defer_BindStereoVertex = false;
				mSetVertexShader->BindStereoResourcesForShaderFix(mActualOrigContext1);
			}
			mSetRealShaderVS = pRealShader;
			mActualOrigContext1->VSSetShader(pRealShader, ppClassInstances, NumClassInstances);
		}
		else if (mSetVertexShader->mHudShader || mSetVertexShader->mAutoScissorShader || mSetVertexShader->mVPosReg >= 0)
		{
			mNumClassInstancesVS = NumClassInstances;
			for (UINT i = 0; i < NumClassInstances; i++)
				mSetVertexClassInstances[i] = ppClassInstances[i];
		}
		else {
			mSetRealShaderVS = pRealShader;
			mActualOrigContext1->VSSetShader(pRealShader, ppClassInstances, NumClassInstances);
		}
	}
	else {
		mSetRealShaderVS = pRealShader;
		mActualOrigContext1->VSSetShader(pRealShader, ppClassInstances, NumClassInstances);
	}*/
	mContextProxy->VSSetShader(pVertexShader, ppClassInstances, NumClassInstances);
}

STDMETHODIMP_(void) HackerContextDirectMode::PSSetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__in_ecount(NumViews) ID3D11ShaderResourceView *const *ppShaderResourceViews)
{
	SetShaderResources<&ID3D11DeviceContext1::PSSetShaderResources>(StartSlot, NumViews, ppShaderResourceViews, &ps_shader_resources, psBoundPerEyeBuffer, draw_eye);
}

STDMETHODIMP_(void) HackerContextDirectMode::PSSetShader(THIS_
	/* [annotation] */
	__in_opt ID3D11PixelShader *pPixelShader,
	/* [annotation] */
	__in_ecount_opt(NumClassInstances) ID3D11ClassInstance *const *ppClassInstances,
	UINT NumClassInstances)
{
	mContextProxy->PSSetShader(pPixelShader, ppClassInstances, NumClassInstances);
	/*HackerPixelShader* pNewShader = reinterpret_cast<HackerPixelShader*>(pPixelShader);
	if (pNewShader)
		pNewShader->mOrigShader->AddRef();
	if (mSetPixelShader)
		mSetPixelShader->Release();
	mSetPixelShader = pNewShader;
	ID3D11PixelShader *pRealShader = SetShader<ID3D11PixelShader, HackerPixelShader, &ID3D11DeviceContext::PSSetShader>
		(mSetPixelShader, ppClassInstances, NumClassInstances,
			&G->mVisitedPixelShaders,
			G->mSelectedPixelShader,
			&mCurrentPixelShader);
	if (mSetPixelShader)
	{
		if (mHackerDeviceDM->mZBufferResourceView)
		{
			LogDebug("  adding Z buffer to shader resources in slot 126.\n");

			mActualOrigContext1->PSSetShaderResources(126, 1, &mHackerDeviceDM->mZBufferResourceView);
		}
		if (mSetPixelShader->mShaderFix) {
			if (defer_BindStereoPixel)
			{
				defer_BindStereoPixel = false;
				mSetPixelShader->BindStereoResourcesForShaderFix(mActualOrigContext1);
			}
			mSetRealShaderPS = pRealShader;
			mActualOrigContext1->PSSetShader(mSetRealShaderPS, ppClassInstances, NumClassInstances);
		}else if (mSetPixelShader->mScissorRectShaderPermitted)
		{
			mNumClassInstancesPS = NumClassInstances;
			for (UINT i = 0; i < NumClassInstances; i++)
				mSetPixelClassInstances[i] = ppClassInstances[i];
		}
		else {
			mSetRealShaderPS = pRealShader;
			mActualOrigContext1->PSSetShader(mSetRealShaderPS, ppClassInstances, NumClassInstances);
		}
	}
	else {
		mSetRealShaderPS = pRealShader;
		mActualOrigContext1->PSSetShader(mSetRealShaderPS, ppClassInstances, NumClassInstances);
	}*/
}

STDMETHODIMP_(void) HackerContextDirectMode::DrawIndexed(THIS_
	/* [annotation] */
	__in  UINT IndexCount,
	/* [annotation] */
	__in  UINT StartIndexLocation,
	/* [annotation] */
	__in  INT BaseVertexLocation)
{
	DrawContextDM c = DrawContextDM(DrawCall::DrawIndexed, 0, IndexCount, 0, BaseVertexLocation, StartIndexLocation, 0, NULL, 0, nullptr);
	BeforeDraw(c);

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

STDMETHODIMP_(void) HackerContextDirectMode::Draw(THIS_
	/* [annotation] */
	__in  UINT VertexCount,
	/* [annotation] */
	__in  UINT StartVertexLocation)
{
	DrawContextDM c = DrawContextDM(DrawCall::Draw, VertexCount, 0, 0, StartVertexLocation, 0, 0, NULL, 0, nullptr);
	BeforeDraw(c);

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

STDMETHODIMP_(void) HackerContextDirectMode::IASetIndexBuffer(THIS_
	/* [annotation] */
	__in_opt ID3D11Buffer *pIndexBuffer,
	/* [annotation] */
	__in DXGI_FORMAT Format,
	/* [annotation] */
	__in  UINT Offset)
{
	HackerContext::IASetIndexBuffer(pIndexBuffer, Format, Offset);
}

STDMETHODIMP_(void) HackerContextDirectMode::DrawIndexedInstanced(THIS_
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
	DrawContextDM c = DrawContextDM(DrawCall::DrawIndexedInstanced, 0, IndexCountPerInstance, InstanceCount, BaseVertexLocation, StartIndexLocation, StartInstanceLocation, NULL, 0, nullptr);
	BeforeDraw(c);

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

STDMETHODIMP_(void) HackerContextDirectMode::DrawInstanced(THIS_
	/* [annotation] */
	__in  UINT VertexCountPerInstance,
	/* [annotation] */
	__in  UINT InstanceCount,
	/* [annotation] */
	__in  UINT StartVertexLocation,
	/* [annotation] */
	__in  UINT StartInstanceLocation)
{
	DrawContextDM c = DrawContextDM(DrawCall::DrawInstanced, VertexCountPerInstance, 0, InstanceCount, StartVertexLocation, 0, StartInstanceLocation, NULL, 0, nullptr);
	BeforeDraw(c);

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

STDMETHODIMP_(void) HackerContextDirectMode::VSSetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__in_ecount(NumViews) ID3D11ShaderResourceView *const *ppShaderResourceViews)
{
	SetShaderResources<&ID3D11DeviceContext1::VSSetShaderResources>(StartSlot, NumViews, ppShaderResourceViews, &vs_shader_resources, vsBoundPerEyeBuffer, draw_eye);
}
STDMETHODIMP_(void) HackerContextDirectMode::OMSetRenderTargets(THIS_
	/* [annotation] */
	__in_range(0, D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT)  UINT NumViews,
	/* [annotation] */
	__in_ecount_opt(NumViews) ID3D11RenderTargetView *const *ppRenderTargetViews,
	/* [annotation] */
	__in_opt ID3D11DepthStencilView *pDepthStencilView)
{
	HackerContext::OMSetRenderTargets(NumViews, ppRenderTargetViews, pDepthStencilView);
}

STDMETHODIMP_(void) HackerContextDirectMode::OMSetRenderTargetsAndUnorderedAccessViews(THIS_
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
	HackerContext::OMSetRenderTargetsAndUnorderedAccessViews(NumRTVs, ppRenderTargetViews, pDepthStencilView, UAVStartSlot, NumUAVs, ppUnorderedAccessViews, pUAVInitialCounts);
}

STDMETHODIMP_(void) HackerContextDirectMode::DrawAuto(THIS)
{
	DrawContextDM c = DrawContextDM(DrawCall::DrawAuto, 0, 0, 0, 0, 0, 0, NULL, 0, nullptr);
	BeforeDraw(c);

	if (!c.call_info.skip) {
		mActualOrigContext1->DrawAuto();
		if (c.call_info_dm.duplicate)
		{
			mContextProxy->SwitchResources(&c.call_info_dm);
			mActualOrigContext1->DrawAuto();
		}
	}
	AfterDraw(c);
}

STDMETHODIMP_(void) HackerContextDirectMode::DrawIndexedInstancedIndirect(THIS_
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
	DrawContextDM c = DrawContextDM(DrawCall::DrawIndexedInstancedIndirect, 0, 0, 0, 0, 0, 0, &pBufferForArgs, AlignedByteOffsetForArgs, pHackerBuffer);
	BeforeDraw(c);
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
			mActualOrigContext1->DrawIndexedInstancedIndirect(pOtherBuffer, AlignedByteOffsetForArgs);
		}
	}
	AfterDraw(c);
}

STDMETHODIMP_(void) HackerContextDirectMode::DrawInstancedIndirect(THIS_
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
	DrawContextDM c = DrawContextDM(DrawCall::DrawInstancedIndirect, 0, 0, 0, 0, 0, 0, &pBufferForArgs, AlignedByteOffsetForArgs, pHackerBuffer);
	BeforeDraw(c);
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
				pCurrentBuffer = pHackerBuffer->mRightBuffer;
				pOtherBuffer = pCurrentBuffer;
			}
		}
		mActualOrigContext1->DrawInstancedIndirect(pCurrentBuffer, AlignedByteOffsetForArgs);
		if (c.call_info_dm.duplicate)
		{
			mContextProxy->SwitchResources(&c.call_info_dm);
			mActualOrigContext1->DrawInstancedIndirect(pOtherBuffer, AlignedByteOffsetForArgs);
		}
	}
	AfterDraw(c);
}

STDMETHODIMP_(void) HackerContextDirectMode::ClearRenderTargetView(THIS_
	/* [annotation] */
	__in  ID3D11RenderTargetView *pRenderTargetView,
	/* [annotation] */
	__in  const FLOAT ColorRGBA[4])
{
	RunViewCommandList(mHackerDeviceDM, this, &G->clear_rtv_command_list, pRenderTargetView, false);
	mContextProxy->ClearRenderTargetView(pRenderTargetView, ColorRGBA);
	RunViewCommandList(mHackerDeviceDM, this, &G->post_clear_rtv_command_list, pRenderTargetView, true);
}


// -----------------------------------------------------------------------------
// Sort of HackerContextDirectMode1
//	Requires Win7 Platform Update

// Hierarchy:
//  HackerContextDirectMode <- ID3D11DeviceContext1 <- ID3D11DeviceContext <- ID3D11DeviceChild <- IUnknown


void STDMETHODCALLTYPE HackerContextDirectMode::CopySubresourceRegion1(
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
	HackerContext::CopySubresourceRegion1(pDstResource, DstSubresource, DstX, DstY, DstZ, pSrcResource, SrcSubresource, pSrcBox, CopyFlags);
}

void STDMETHODCALLTYPE HackerContextDirectMode::UpdateSubresource1(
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
	HackerContext::UpdateSubresource1(pDstResource, DstSubresource, pDstBox, pSrcData, SrcRowPitch, SrcDepthPitch, CopyFlags);
}


void STDMETHODCALLTYPE HackerContextDirectMode::DiscardResource(
	/* [annotation] */
	_In_  ID3D11Resource *pResource)
{
	HackerContext::DiscardResource(pResource);
}

void STDMETHODCALLTYPE HackerContextDirectMode::DiscardView(
	/* [annotation] */
	_In_  ID3D11View *pResourceView)
{
	HackerContext::DiscardView(pResourceView);
}


void STDMETHODCALLTYPE HackerContextDirectMode::VSSetConstantBuffers1(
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
	HackerContext::VSSetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}


void STDMETHODCALLTYPE HackerContextDirectMode::HSSetConstantBuffers1(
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
	HackerContext::HSSetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}


void STDMETHODCALLTYPE HackerContextDirectMode::DSSetConstantBuffers1(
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
	HackerContext::DSSetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}



void STDMETHODCALLTYPE HackerContextDirectMode::GSSetConstantBuffers1(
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
	HackerContext::GSSetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}



void STDMETHODCALLTYPE HackerContextDirectMode::PSSetConstantBuffers1(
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
	HackerContext::PSSetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}



void STDMETHODCALLTYPE HackerContextDirectMode::CSSetConstantBuffers1(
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
	HackerContext::CSSetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}



void STDMETHODCALLTYPE HackerContextDirectMode::VSGetConstantBuffers1(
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
	HackerContext::VSGetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}



void STDMETHODCALLTYPE HackerContextDirectMode::HSGetConstantBuffers1(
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
	HackerContext::HSGetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}



void STDMETHODCALLTYPE HackerContextDirectMode::DSGetConstantBuffers1(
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
	HackerContext::DSGetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}


void STDMETHODCALLTYPE HackerContextDirectMode::GSGetConstantBuffers1(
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
	HackerContext::GSGetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}


void STDMETHODCALLTYPE HackerContextDirectMode::PSGetConstantBuffers1(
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
	HackerContext::PSGetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}


void STDMETHODCALLTYPE HackerContextDirectMode::CSGetConstantBuffers1(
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
	HackerContext::CSGetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}


void STDMETHODCALLTYPE HackerContextDirectMode::SwapDeviceContextState(
	/* [annotation] */
	_In_  ID3DDeviceContextState *pState,
	/* [annotation] */
	_Out_opt_  ID3DDeviceContextState **ppPreviousState)
{
	HackerContext::SwapDeviceContextState(pState, ppPreviousState);
}


void STDMETHODCALLTYPE HackerContextDirectMode::ClearView(
	/* [annotation] */
	_In_  ID3D11View *pView,
	/* [annotation] */
	_In_  const FLOAT Color[4],
	/* [annotation] */
	_In_reads_opt_(NumRects)  const D3D11_RECT *pRect,
	UINT NumRects)
{
	ID3D11View *pOrigView = pView;
	if (pView)
	{
		HackerView* pHackerView = nullptr;
		HRESULT hr = pView->QueryInterface(IID_HackerView, (void**)&pHackerView);
		if (!FAILED(hr) && pHackerView)
		{
			pOrigView = pHackerView->origView;
			if (mHackerDeviceDM->preserve_depth_buffers && pHackerView->mHackerResource && mHackerDeviceDM->depth_buffer == pHackerView->mHackerResource)
			{
				PreserveDepthBuffer();
				//LogDebug("  Clear db \n");
				//EnterCriticalSectionPretty(&mHackerDeviceDM->preserve_clear_cs);
				//// Reset draw call stats for clears
				//auto current_stats = *pCurrentClearStats;
				//pCurrentClearStats->vertices_count = 0;
				//pCurrentClearStats->drawcall_count = 0;
				//bool preserve_depth_buffer = false;
				//if (*pStartClearIndex == -1)
				//{
				//	*pStartClearStats = current_stats;
				//	*pStartClearIndex = mHackerDeviceDM->clear_index;
				//}
				////// Reset draw call stats for clears
				////auto current_stats = current_clear_stats;
				////current_clear_stats.vertices_count = 0;
				////current_clear_stats.drawcall_count = 0;
				////bool preserve_depth_buffer = false;
				////EnterCriticalSectionPretty(&mHackerDeviceDM->preserve_clear_cs);
				////if (start_clear_index == -1)
				////{
				////	start_clear_stats = current_stats;
				////	start_clear_index = mHackerDeviceDM->clear_index;
				////}
				//if (mHackerDeviceDM->depth_clear_index_override == (std::numeric_limits<UINT>::max)())
				//{
				//	if (mHackerDeviceDM->preserve_index == mHackerDeviceDM->clear_index)
				//		preserve_depth_buffer = true;
				//	LogInfo("current_stats.vertices_count - %i, mHackerDeviceDM->best_clear_count - %i \n", current_stats.vertices_count, mHackerDeviceDM->best_clear_count);
				//	if (current_stats.vertices_count > mHackerDeviceDM->best_clear_count)
				//	{
				//		mHackerDeviceDM->best_clear_count = current_stats.vertices_count;
				//		mHackerDeviceDM->next_preserve_index = mHackerDeviceDM->clear_index;
				//	}
				//	LogInfo("mHackerDeviceDM->next_preserve_index - %i \n", mHackerDeviceDM->next_preserve_index);
				//}
				//else if (mHackerDeviceDM->clear_index == mHackerDeviceDM->depth_clear_index_override)
				//	preserve_depth_buffer = true;
				//++mHackerDeviceDM->clear_index;
				//LeaveCriticalSection(&mHackerDeviceDM->preserve_clear_cs);

				//if (preserve_depth_buffer)
				//{
				//	LogDebug("  Clear preserved \n");
				//	mHackerDeviceDM->depth_buffer->PreserveDepthBuffer(this);
				//}
			}
			if (pHackerView->rightView)
				mActualOrigContext1->ClearView(pHackerView->rightView, Color, pRect, NumRects);
		}
	}
	mActualOrigContext1->ClearView(pOrigView, Color, pRect, NumRects);
}


void STDMETHODCALLTYPE HackerContextDirectMode::DiscardView1(
	/* [annotation] */
	_In_  ID3D11View *pResourceView,
	/* [annotation] */
	_In_reads_opt_(NumRects)  const D3D11_RECT *pRects,
	UINT NumRects)
{
	HackerContext::DiscardView1(pResourceView, pRects, NumRects);
}
void HackerContextDirectMode::PreserveDepthBuffer()
{
	LogInfo("  Clear db \n");
	EnterCriticalSectionPretty(&mHackerDeviceDM->preserve_clear_cs);
	// Reset draw call stats for clears
	auto current_stats = *pCurrentClearStats;
	pCurrentClearStats->vertices_count = 0;
	pCurrentClearStats->drawcall_count = 0;
	bool preserve_depth_buffer = false;
	if (*pStartClearIndex == -1)
	{
		*pStartClearStats = current_stats;
		*pStartClearIndex = mHackerDeviceDM->clear_index;
	}
	//// Reset draw call stats for clears
	//auto current_stats = current_clear_stats;
	//current_clear_stats.vertices_count = 0;
	//current_clear_stats.drawcall_count = 0;
	//bool preserve_depth_buffer = false;
	//EnterCriticalSectionPretty(&mHackerDeviceDM->preserve_clear_cs);
	//if (start_clear_index == -1)
	//{
	//	start_clear_stats = current_stats;
	//	start_clear_index = mHackerDeviceDM->clear_index;
	//}
	if (mHackerDeviceDM->depth_clear_index_override == (std::numeric_limits<UINT>::max)())
	{
		if (mHackerDeviceDM->preserve_index == mHackerDeviceDM->clear_index)
			preserve_depth_buffer = true;
		LogInfo("current_stats.vertices_count - %i, mHackerDeviceDM->best_clear_count - %i \n", current_stats.vertices_count, mHackerDeviceDM->best_clear_count);
		if (current_stats.vertices_count > mHackerDeviceDM->best_clear_count)
		{
			mHackerDeviceDM->best_clear_count = current_stats.vertices_count;
			mHackerDeviceDM->next_preserve_index = mHackerDeviceDM->clear_index;
		}
		LogInfo("mHackerDeviceDM->next_preserve_index - %i \n", mHackerDeviceDM->next_preserve_index);
	}
	else if (mHackerDeviceDM->clear_index == mHackerDeviceDM->depth_clear_index_override)
		preserve_depth_buffer = true;
	++mHackerDeviceDM->clear_index;
	LeaveCriticalSection(&mHackerDeviceDM->preserve_clear_cs);

	if (preserve_depth_buffer)
	{
		LogInfo("  Clear preserved \n");
		mHackerDeviceDM->depth_buffer->PreserveDepthBuffer(this, &HackerContextDirectMode::ResolveTex2D);
	}
}
void HackerContextDirectMode::BeforeDrawHunting(DrawContext& data)
{
	UINT selectedVertexBufferPos;
	UINT selectedRenderTargetPos;
	UINT i;

	// In some cases stat collection can have a significant
	// performance impact or may result in a runaway memory leak,
	// so only do it if dump_usage is enabled.
	if (G->DumpUsage)
		RecordGraphicsShaderStats();

	EnterCriticalSectionPretty(&G->mCriticalSection);
	{
		// Selection
		for (selectedVertexBufferPos = 0; selectedVertexBufferPos < D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT; ++selectedVertexBufferPos) {
			if (mCurrentVertexBuffers[selectedVertexBufferPos] == G->mSelectedVertexBuffer)
				break;
		}
		for (selectedRenderTargetPos = 0; selectedRenderTargetPos < mCurrentRenderTargets.size(); ++selectedRenderTargetPos) {
			if (mCurrentRenderTargets[selectedRenderTargetPos] == G->mSelectedRenderTarget)
				break;
		}
		if (mCurrentIndexBuffer == G->mSelectedIndexBuffer ||
			mCurrentVertexShader == G->mSelectedVertexShader ||
			mCurrentPixelShader == G->mSelectedPixelShader ||
			mCurrentGeometryShader == G->mSelectedGeometryShader ||
			mCurrentDomainShader == G->mSelectedDomainShader ||
			mCurrentHullShader == G->mSelectedHullShader ||
			selectedVertexBufferPos < D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT ||
			selectedRenderTargetPos < mCurrentRenderTargets.size())
		{
			LogDebug("  Skipping selected operation. CurrentIndexBuffer = %08lx, CurrentVertexShader = %016I64x, CurrentPixelShader = %016I64x\n",
				mCurrentIndexBuffer, mCurrentVertexShader, mCurrentPixelShader);

			// Snapshot render target list.
			if (G->mSelectedRenderTargetSnapshot != G->mSelectedRenderTarget)
			{
				G->mSelectedRenderTargetSnapshotList.clear();
				G->mSelectedRenderTargetSnapshot = G->mSelectedRenderTarget;
			}
			G->mSelectedRenderTargetSnapshotList.insert(mCurrentRenderTargets.begin(), mCurrentRenderTargets.end());
			// Snapshot info.
			for (i = 0; i < D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT; i++) {
				if (mCurrentVertexBuffers[i] == G->mSelectedVertexBuffer) {
					G->mSelectedVertexBuffer_VertexShader.insert(mCurrentVertexShader);
					G->mSelectedVertexBuffer_PixelShader.insert(mCurrentPixelShader);
				}
			}
			if (mCurrentIndexBuffer == G->mSelectedIndexBuffer)
			{
				G->mSelectedIndexBuffer_VertexShader.insert(mCurrentVertexShader);
				G->mSelectedIndexBuffer_PixelShader.insert(mCurrentPixelShader);
			}
			if (mCurrentVertexShader == G->mSelectedVertexShader) {
				for (i = 0; i < D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT; i++) {
					if (mCurrentVertexBuffers[i])
						G->mSelectedVertexShader_VertexBuffer.insert(mCurrentVertexBuffers[i]);
				}
				if (mCurrentIndexBuffer)
					G->mSelectedVertexShader_IndexBuffer.insert(mCurrentIndexBuffer);
			}
			if (mCurrentPixelShader == G->mSelectedPixelShader) {
				for (i = 0; i < D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT; i++) {
					if (mCurrentVertexBuffers[i])
						G->mSelectedVertexShader_VertexBuffer.insert(mCurrentVertexBuffers[i]);
				}
				if (mCurrentIndexBuffer)
					G->mSelectedPixelShader_IndexBuffer.insert(mCurrentIndexBuffer);
			}
			if (G->marking_mode == MarkingMode::MONO)
			{
				LogDebug("  setting separation=0 for hunting\n");
				data.oldSeparation = G->dm_separation;
				SetSeparation(0.0f);
				
			}
			else if (G->marking_mode == MarkingMode::SKIP)
			{
				data.call_info.skip = true;

				// If we have transferred the draw call to a custom shader via "handling =
				// skip" and "draw = from_caller" we still want a way to skip it for hunting.
				// We can't reuse call_info.skip for that, as that is also set by
				// "handling=skip", which may happen before the "draw=from_caller", so we
				// use a second skip flag specifically for hunting:
				data.call_info.hunting_skip = true;
			}
			else if (G->marking_mode == MarkingMode::PINK)
			{
				if (G->mPinkingShader)
					data.oldPixelShader = SwitchPSShader(G->mPinkingShader);
			}
		}
	}
	LeaveCriticalSection(&G->mCriticalSection);
}
void HackerContextDirectMode::AfterDraw(DrawContextDM& data)
{
	int i;
	Profiling::State profiling_state;
	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::start(&profiling_state);

	if (data.call_info_dm.copied_matrix_rel_address)
		mActualOrigContext1->CopyResource(data.call_info_dm.copied_matrix_rel_address->mPosMatrixRelAddressStagingBuf, data.call_info_dm.copied_matrix_rel_address->copied_matrix_buffer);

	if (data.call_info.skip)
		Profiling::skipped_draw_calls++;

	for (i = 0; i < 5; i++) {
		if (data.post_commands[i]) {
			RunCommandList(mHackerDeviceDM, this, data.post_commands[i], &data.call_info, true);
		}
	}

	if (data.oldSeparation != FLT_MAX)
		SetSeparation(data.oldSeparation);

	if (data.oldVertexShader) {
		ID3D11VertexShader* ret;
		ret = SwitchVSShader(data.oldVertexShader);
		data.oldVertexShader->Release();
		if (ret)
			ret->Release();
	}
	if (data.oldPixelShader) {
		ID3D11PixelShader* ret;
		ret = SwitchPSShader(data.oldPixelShader);
		data.oldPixelShader->Release();
		if (ret)
			ret->Release();
	}

	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::end(&profiling_state, &Profiling::draw_overhead);
}
bool matrixIsOrthogonal(DirectX::XMFLOAT4X4* pMatrix, bool dp4, D3D11_COMPARISON_FUNC func)
{
	/*int m, n, p, i, j, k;
	float sum = 0.0f;
	float T[4][4], P[4][4];
	m = 4;
	n = 4;
	for (i = 0; i < m; i++)
		for (j = 0; j < n; j++)
			T[j][i] = pMatrix->m[i][j];

	for (i = 0; i < m; i++)
	{
		for (j = 0; j < n; j++)
		{
			for (k = 0; k < n; k++)
				sum = sum + pMatrix->m[i][k] * T[k][j];
			P[i][j] = sum;
			sum = 0.0f;
		}
	}
	for (i = 0; i < m; i++)
	{
		for (j = 0; j < n; j++)
		{
			if (i == j)
				if (P[i][j] != 1.0f)
					break;
				else
				{
					if (P[i][j] != 0.0f)
						break;
				}
		}
		if (j != m)
			break;
	}
	if (i != m)
		return false;
	else
		return true;*/

	Plane near_plane;
	Plane left_plane;
	Plane right_plane;
	Plane top_plane;
	float mag;

	DirectX::XMMATRIX matrix = XMLoadFloat4x4(pMatrix);
	matrix = DirectX::XMMatrixTranspose(matrix);

	DirectX::XMFLOAT4X4 _matrix;
	DirectX::XMStoreFloat4x4(&_matrix, matrix);
	if (dp4)
	{
		//Left clipping plane
		left_plane.a = _matrix._14 + _matrix._11;
		left_plane.b = _matrix._24 + _matrix._21;
		left_plane.c = _matrix._34 + _matrix._31;
		left_plane.d = _matrix._44 + _matrix._41;
		mag = sqrt(left_plane.a * left_plane.a + left_plane.b * left_plane.b + left_plane.c * left_plane.c);
		left_plane.a = left_plane.a / mag;
		left_plane.b = left_plane.b / mag;
		left_plane.c = left_plane.c / mag;
		left_plane.d = left_plane.d / mag;
		// Right clipping plane
		right_plane.a = _matrix._14 - _matrix._11;
		right_plane.b = _matrix._24 - _matrix._21;
		right_plane.c = _matrix._34 - _matrix._31;
		right_plane.d = _matrix._44 - _matrix._41;
		mag = sqrt(right_plane.a * right_plane.a + right_plane.b * right_plane.b + right_plane.c * right_plane.c);
		right_plane.a = right_plane.a / mag;
		right_plane.b = right_plane.b / mag;
		right_plane.c = right_plane.c / mag;
		right_plane.d = right_plane.d / mag;
		//Top clipping plane
		top_plane.a = _matrix._14 - _matrix._12;
		top_plane.b = _matrix._24 - _matrix._22;
		top_plane.c = _matrix._34 - _matrix._32;
		top_plane.d = _matrix._44 - _matrix._42;
		mag = sqrt(top_plane.a * top_plane.a + top_plane.b * top_plane.b + top_plane.c * top_plane.c);
		top_plane.a = top_plane.a / mag;
		top_plane.b = top_plane.b / mag;
		top_plane.c = top_plane.c / mag;
		top_plane.d = top_plane.d / mag;
	}
	else {
		//Left clipping plane
		left_plane.a = _matrix._41 + _matrix._11;
		left_plane.b = _matrix._42 + _matrix._12;
		left_plane.c = _matrix._43 + _matrix._13;
		left_plane.d = _matrix._44 + _matrix._14;
		mag = sqrt(left_plane.a * left_plane.a + left_plane.b * left_plane.b + left_plane.c * left_plane.c);
		left_plane.a = left_plane.a / mag;
		left_plane.b = left_plane.b / mag;
		left_plane.c = left_plane.c / mag;
		left_plane.d = left_plane.d / mag;
		// Right clipping plane
		right_plane.a = _matrix._41 - _matrix._11;
		right_plane.b = _matrix._42 - _matrix._12;
		right_plane.c = _matrix._43 - _matrix._13;
		right_plane.d = _matrix._44 - _matrix._14;
		mag = sqrt(right_plane.a * right_plane.a + right_plane.b * right_plane.b + right_plane.c * right_plane.c);
		right_plane.a = right_plane.a / mag;
		right_plane.b = right_plane.b / mag;
		right_plane.c = right_plane.c / mag;
		right_plane.d = right_plane.d / mag;
		//Top clipping plane
		top_plane.a = _matrix._41 - _matrix._21;
		top_plane.b = _matrix._42 - _matrix._22;
		top_plane.c = _matrix._43 - _matrix._23;
		top_plane.d = _matrix._44 - _matrix._24;
		mag = sqrt(top_plane.a * top_plane.a + top_plane.b * top_plane.b + top_plane.c * top_plane.c);
		top_plane.a = top_plane.a / mag;
		top_plane.b = top_plane.b / mag;
		top_plane.c = top_plane.c / mag;
		top_plane.d = top_plane.d / mag;
	}

	float a = left_plane.a;
	float b = left_plane.b;
	float c = left_plane.c;
	float d = left_plane.d;
	float e = right_plane.a;
	float f = right_plane.b;
	float g = right_plane.c;
	float h = right_plane.d;
	float i = top_plane.a;
	float j = top_plane.b;
	float k = top_plane.c;
	float l = top_plane.d;


	float X = -((b * (h * k - g * l) + c * (f * l - h * j) + d * (g * j - f * k)) / (a * (g * j - f * k) + b * (e * k - g * i) + c * (f * i - e * j)));
	float Y = -((((g * i - e * k) * X) + (g * l - h * k)) / (g * j - f * k));
	float Z = -(((j * Y) + (i * X) + l) / k);

	//DirectX::XMMATRIX matrix = XMLoadFloat4x4(pMatrix);
	DirectX::XMVECTOR determinant;
	DirectX::XMMATRIX inverse = DirectX::XMMatrixInverse(&determinant, matrix);

	DirectX::XMFLOAT4X4 _inverse;
	DirectX::XMStoreFloat4x4(&_inverse, inverse);
	float x, y, z, w = 0.0f;
	if (dp4)
	{
		if (func == D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER || func == D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER_EQUAL)
		{
			x = _inverse._31 + _inverse._41;
			y = _inverse._32 + _inverse._42;
			z = _inverse._33 + _inverse._43;
			w = _inverse._34 + _inverse._44;
		}
		else {
			x = _inverse._41;
			y = _inverse._42;
			z = _inverse._43;
			w = _inverse._44;
		}
	}
	else {
		if (func == D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER || func == D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER_EQUAL)
		{
			x = _inverse._13 + _inverse._14;
			y = _inverse._23 + _inverse._24;
			z = _inverse._33 + _inverse._34;
			w = _inverse._43 + _inverse._44;
		}
		else
		{
			x = _inverse._14;
			y = _inverse._24;
			z = _inverse._34;
			w = _inverse._44;
		}
	}

	x = x / w;
	y = y / w;
	z = z / w;

	DirectX::XMFLOAT3 dif;
	dif.x = X - x;
	dif.y = Y - y;
	dif.z = Z - z;
	float _dist1 = sqrt((dif.x * dif.x) + (dif.y * dif.y));
	float dist1 = sqrt((_dist1 * _dist1) + (dif.z * dif.z));
	return true;

	//	DirectX::XMMATRIX matrix = XMLoadFloat4x4(pMatrix);
	//	//DirectX::XMMATRIX transpose = DirectX::XMMatrixTranspose(matrix);
	//	DirectX::XMVECTOR determinant;
	//	DirectX::XMMATRIX inverse = DirectX::XMMatrixInverse(&determinant, matrix);
	//
	//	DirectX::XMFLOAT4X4 _inverse;
	//	DirectX::XMStoreFloat4x4(&_inverse, inverse);
	//
	//	DirectX::XMVECTOR pos1 = { 0.0, 0.0, 0.0, 1.0 };
	//
	////	DirectX::XMMATRIX matrix = XMLoadFloat4x4(pMatrix);
	//
	//	DirectX::XMVECTOR pos = DirectX::XMVector4Transform(pos1, inverse);
	//
	//	DirectX::XMFLOAT4 _pos;
	//	DirectX::XMStoreFloat4(&_pos, pos);
	//
	//	/*float x = _inverse._41;
	//	float y = _inverse._42;
	//	float z = _inverse._43;
	//	float w = _inverse._44;*/
	//
	//	/*x = x / w;
	//	y = y / w;
	//	z = z / w;*/
	//
	//	_pos.x /= _pos.w;
	//	_pos.y /= _pos.w;
	//	_pos.z /= _pos.w;
	//
	//	DirectX::XMFLOAT3 dif;
	//	dif.x = X - _pos.x;
	//	dif.y = Y - _pos.y;
	//	dif.z = Z - _pos.z;
	//	float _dist1 = sqrt((dif.x * dif.x) + (dif.y * dif.y));
	//	float dist1 = sqrt((_dist1 * _dist1) + (dif.z * dif.z));

		/*DirectX::XMVECTOR pos1 = { 0.0, 0.0, 0.0, 10.0 };
		DirectX::XMVECTOR pos2 = { 10.0, 0.0, 0.0, 10.0 };
		DirectX::XMVECTOR pos3 = { 0.0, 0.0, 10.0, 10.0 };
		DirectX::XMVECTOR pos4 = { 10.0, 0.0, 10.0, 10.0 };

		DirectX::XMMATRIX matrix = XMLoadFloat4x4(pMatrix);

		DirectX::XMVECTOR pos5 = DirectX::XMVector4Transform(pos1, matrix);
		DirectX::XMVECTOR pos6 = DirectX::XMVector4Transform(pos2, matrix);
		DirectX::XMVECTOR pos7 = DirectX::XMVector4Transform(pos3, matrix);
		DirectX::XMVECTOR pos8 = DirectX::XMVector4Transform(pos4, matrix);

		DirectX::XMFLOAT4 _pos5;
		DirectX::XMStoreFloat4(&_pos5, pos5);
		DirectX::XMFLOAT4 _pos6;
		DirectX::XMStoreFloat4(&_pos6, pos6);
		DirectX::XMFLOAT4 _pos7;
		DirectX::XMStoreFloat4(&_pos7, pos7);
		DirectX::XMFLOAT4 _pos8;
		DirectX::XMStoreFloat4(&_pos8, pos8);

		DirectX::XMFLOAT3 dif;
		dif.x = _pos5.x - _pos6.x;
		dif.y = _pos5.y - _pos6.y;
		dif.z = _pos5.z - _pos6.z;
		float _dist1 = sqrt((dif.x * dif.x) + (dif.y * dif.y));
		float dist1 = sqrt((_dist1 * _dist1) + (dif.z * dif.z));


		DirectX::XMFLOAT3 dif2;
		dif2.x = _pos7.x - _pos8.x;
		dif2.y = _pos7.y - _pos8.y;
		dif2.z = _pos7.z - _pos8.z;
		float _dist2 = sqrt((dif2.x * dif2.x) + (dif2.y * dif2.y));
		float dist2 = sqrt((_dist2 * _dist2) + (dif2.z * dif2.z));*/
		//matrix = XMLoadFloat4x4(pMatrixCopied);
		//matrix = DirectX::XMMatrixTranspose(matrix);
		//DirectX::XMStoreFloat4x4(&_matrix, matrix);
		//if (dp4)
		//{
		//	//Left clipping plane
		//	left_plane.a = _matrix._14 + _matrix._11;
		//	left_plane.b = _matrix._24 + _matrix._21;
		//	left_plane.c = _matrix._34 + _matrix._31;
		//	left_plane.d = _matrix._44 + _matrix._41;
		//	mag = sqrt(left_plane.a * left_plane.a + left_plane.b * left_plane.b + left_plane.c * left_plane.c);
		//	left_plane.a = left_plane.a / mag;
		//	left_plane.b = left_plane.b / mag;
		//	left_plane.c = left_plane.c / mag;
		//	left_plane.d = left_plane.d / mag;
		//	// Right clipping plane
		//	right_plane.a = _matrix._14 - _matrix._11;
		//	right_plane.b = _matrix._24 - _matrix._21;
		//	right_plane.c = _matrix._34 - _matrix._31;
		//	right_plane.d = _matrix._44 - _matrix._41;
		//	mag = sqrt(right_plane.a * right_plane.a + right_plane.b * right_plane.b + right_plane.c * right_plane.c);
		//	right_plane.a = right_plane.a / mag;
		//	right_plane.b = right_plane.b / mag;
		//	right_plane.c = right_plane.c / mag;
		//	right_plane.d = right_plane.d / mag;
		//	//Top clipping plane
		//	top_plane.a = _matrix._14 - _matrix._12;
		//	top_plane.b = _matrix._24 - _matrix._22;
		//	top_plane.c = _matrix._34 - _matrix._32;
		//	top_plane.d = _matrix._44 - _matrix._42;
		//	mag = sqrt(top_plane.a * top_plane.a + top_plane.b * top_plane.b + top_plane.c * top_plane.c);
		//	top_plane.a = top_plane.a / mag;
		//	top_plane.b = top_plane.b / mag;
		//	top_plane.c = top_plane.c / mag;
		//	top_plane.d = top_plane.d / mag;
		//}
		//	else {
		//		//Left clipping plane
		//		left_plane.a = _matrix._41 + _matrix._11;
		//		left_plane.b = _matrix._42 + _matrix._12;
		//		left_plane.c = _matrix._43 + _matrix._13;
		//		left_plane.d = _matrix._44 + _matrix._14;
		//		mag = sqrt(left_plane.a * left_plane.a + left_plane.b * left_plane.b + left_plane.c * left_plane.c);
		//		left_plane.a = left_plane.a / mag;
		//		left_plane.b = left_plane.b / mag;
		//		left_plane.c = left_plane.c / mag;
		//		left_plane.d = left_plane.d / mag;
		//		// Right clipping plane
		//		right_plane.a = _matrix._41 - _matrix._11;
		//		right_plane.b = _matrix._42 - _matrix._12;
		//		right_plane.c = _matrix._43 - _matrix._13;
		//		right_plane.d = _matrix._44 - _matrix._14;
		//		mag = sqrt(right_plane.a * right_plane.a + right_plane.b * right_plane.b + right_plane.c * right_plane.c);
		//		right_plane.a = right_plane.a / mag;
		//		right_plane.b = right_plane.b / mag;
		//		right_plane.c = right_plane.c / mag;
		//		right_plane.d = right_plane.d / mag;
		//		//Top clipping plane
		//		top_plane.a = _matrix._41 - _matrix._21;
		//		top_plane.b = _matrix._42 - _matrix._22;
		//		top_plane.c = _matrix._43 - _matrix._23;
		//		top_plane.d = _matrix._44 - _matrix._24;
		//		mag = sqrt(top_plane.a * top_plane.a + top_plane.b * top_plane.b + top_plane.c * top_plane.c);
		//		top_plane.a = top_plane.a / mag;
		//		top_plane.b = top_plane.b / mag;
		//		top_plane.c = top_plane.c / mag;
		//		top_plane.d = top_plane.d / mag;
		//}

		//a = left_plane.a;
		//b = left_plane.b;
		//c = left_plane.c;
		//d = left_plane.d;
		//e = right_plane.a;
		//f = right_plane.b;
		//g = right_plane.c;
		//h = right_plane.d;
		//i = top_plane.a;
		//j = top_plane.b;
		//k = top_plane.c;
		//l = top_plane.d;


		//float _X = -((b * (h * k - g * l) + c * (f * l - h * j) + d * (g * j - f * k)) / (a * (g * j - f * k) + b * (e * k - g * i) + c * (f * i - e * j)));
		//float _Y = -((((g * i - e * k) * X) + (g * l - h * k)) / (g * j - f * k));
		//float _Z = -(((j * Y) + (i * X) + l) / k);

		////matrix = XMLoadFloat4x4(pMatrixCopied);
		//inverse = DirectX::XMMatrixInverse(&determinant, matrix);
		//
		//DirectX::XMStoreFloat4x4(&_inverse, inverse);

		//if (dp4)
		//{
		//	if (func == D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER || func == D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER_EQUAL)
		//	{
		//		x = _inverse._31 + _inverse._41;
		//		y = _inverse._32 + _inverse._42;
		//		z = _inverse._33 + _inverse._43;
		//		w = _inverse._34 + _inverse._44;
		//	}
		//	else {
		//		x = _inverse._41;
		//		y = _inverse._42;
		//		z = _inverse._43;
		//		w = _inverse._44;
		//	}
		//}
		//else {
		//	if (func == D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER || func == D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER_EQUAL)
		//	{
		//		x = _inverse._13 + _inverse._14;
		//		y = _inverse._23 + _inverse._24;
		//		z = _inverse._33 + _inverse._34;
		//		w = _inverse._43 + _inverse._44;
		//	}
		//	else
		//	{
		//		x = _inverse._14;
		//		y = _inverse._24;
		//		z = _inverse._34;
		//		w = _inverse._44;
		//	}
		//}
		//
		//x = x / w;
		//y = y / w;
		//z = z / w;

		//dif.x = _X - x;
		//dif.y = _Y - y;
		//dif.z = _Z - z;
		//float ___dist1 = sqrt((dif.x * dif.x) + (dif.y * dif.y));
		//float __dist1 = sqrt((___dist1 * ___dist1) + (dif.z * dif.z));
	//	return true;
}
bool isOrthogonal(DirectX::XMFLOAT4X4 a)
{
	//if (m != n)
	//	return false;

	// Find transpose
	float trans[4][4];
	for (int i = 0; i < 4; i++)
		for (int j = 0; j < 4; j++)
			trans[i][j] = a.m[j][i];

	// Find product of a[][]
	// and its transpose
	float prod[4][4];
	for (int i = 0; i < 4; i++)
	{
		for (int j = 0; j < 4; j++)
		{

			float sum = 0;
			for (int k = 0; k < 4; k++)
			{

				// Since we are multiplying with
				// transpose of itself. We use
				sum = sum + (a.m[i][k] * a.m[j][k]);
			}

			prod[i][j] = sum;
		}
	}

	LogInfo("orthagonal test \n");
	LogInfo(" _11 - %f, _12 - %f, _13 - %f, _14 - %f \n", prod[0][0], prod[0][1], prod[0][2], prod[0][3]);
	LogInfo(" _21 - %f, _22 - %f, _23 - %f, _24 - %f \n", prod[1][0], prod[1][1], prod[1][2], prod[1][3]);
	LogInfo(" _31 - %f, _32 - %f, _33 - %f, _34 - %f \n", prod[2][0], prod[2][1], prod[2][2], prod[2][3]);
	LogInfo(" _41 - %f, _42 - %f, _43 - %f, _44 - %f \n", prod[3][0], prod[3][1], prod[3][2], prod[3][3]);

	// Check if product is identity matrix
	for (int i = 0; i < 4; i++)
	{
		for (int j = 0; j < 4; j++)
		{
			if (i != j && prod[i][j] != 0)
				return false;
			if (i == j && prod[i][j] != 1)
				return false;
		}
	}

	return true;
}
int matrixIsOrthogonal(DirectX::XMFLOAT4X4* pMatrix, bool dp4)
{
	Plane near_plane;
	Plane left_plane;
	Plane right_plane;
	Plane top_plane;
	Plane bottom_plane;
	float mag;

	//DirectX::XMMATRIX matrix = XMLoadFloat4x4(pMatrix);
	//matrix = DirectX::XMMatrixTranspose(matrix);

	DirectX::XMFLOAT4X4 _matrix = *pMatrix;
	//DirectX::XMStoreFloat4x4(&_matrix, matrix);

	if (!dp4)
	{
		//Left clipping plane
		left_plane.a = _matrix._14 + _matrix._11;
		left_plane.b = _matrix._24 + _matrix._21;
		left_plane.c = _matrix._34 + _matrix._31;
		left_plane.d = _matrix._44 + _matrix._41;
		mag = sqrt(left_plane.a * left_plane.a + left_plane.b * left_plane.b + left_plane.c * left_plane.c);
		left_plane.a = left_plane.a / mag;
		left_plane.b = left_plane.b / mag;
		left_plane.c = left_plane.c / mag;
		left_plane.d = left_plane.d / mag;
		// Right clipping plane
		right_plane.a = _matrix._14 - _matrix._11;
		right_plane.b = _matrix._24 - _matrix._21;
		right_plane.c = _matrix._34 - _matrix._31;
		right_plane.d = _matrix._44 - _matrix._41;
		mag = sqrt(right_plane.a * right_plane.a + right_plane.b * right_plane.b + right_plane.c * right_plane.c);
		right_plane.a = right_plane.a / mag;
		right_plane.b = right_plane.b / mag;
		right_plane.c = right_plane.c / mag;
		right_plane.d = right_plane.d / mag;
		//Top clipping plane
		top_plane.a = _matrix._14 - _matrix._12;
		top_plane.b = _matrix._24 - _matrix._22;
		top_plane.c = _matrix._34 - _matrix._32;
		top_plane.d = _matrix._44 - _matrix._42;
		mag = sqrt(top_plane.a * top_plane.a + top_plane.b * top_plane.b + top_plane.c * top_plane.c);
		top_plane.a = top_plane.a / mag;
		top_plane.b = top_plane.b / mag;
		top_plane.c = top_plane.c / mag;
		top_plane.d = top_plane.d / mag;

		bottom_plane.a = _matrix._14 + _matrix._12;
		bottom_plane.b = _matrix._24 + _matrix._22;
		bottom_plane.c = _matrix._34 + _matrix._32;
		bottom_plane.d = _matrix._44 + _matrix._42;
		mag = sqrt(bottom_plane.a * bottom_plane.a + bottom_plane.b * bottom_plane.b + bottom_plane.c * bottom_plane.c);
		bottom_plane.a = bottom_plane.a / mag;
		bottom_plane.b = bottom_plane.b / mag;
		bottom_plane.c = bottom_plane.c / mag;
		bottom_plane.d = bottom_plane.d / mag;
	}
	else {
		//Left clipping plane
		left_plane.a = _matrix._41 + _matrix._11;
		left_plane.b = _matrix._42 + _matrix._12;
		left_plane.c = _matrix._43 + _matrix._13;
		left_plane.d = _matrix._44 + _matrix._14;
		mag = sqrt(left_plane.a * left_plane.a + left_plane.b * left_plane.b + left_plane.c * left_plane.c);
		left_plane.a = left_plane.a / mag;
		left_plane.b = left_plane.b / mag;
		left_plane.c = left_plane.c / mag;
		left_plane.d = left_plane.d / mag;
		// Right clipping plane
		right_plane.a = _matrix._41 - _matrix._11;
		right_plane.b = _matrix._42 - _matrix._12;
		right_plane.c = _matrix._43 - _matrix._13;
		right_plane.d = _matrix._44 - _matrix._14;
		mag = sqrt(right_plane.a * right_plane.a + right_plane.b * right_plane.b + right_plane.c * right_plane.c);
		right_plane.a = right_plane.a / mag;
		right_plane.b = right_plane.b / mag;
		right_plane.c = right_plane.c / mag;
		right_plane.d = right_plane.d / mag;
		//Top clipping plane
		top_plane.a = _matrix._41 - _matrix._21;
		top_plane.b = _matrix._42 - _matrix._22;
		top_plane.c = _matrix._43 - _matrix._23;
		top_plane.d = _matrix._44 - _matrix._24;
		mag = sqrt(top_plane.a * top_plane.a + top_plane.b * top_plane.b + top_plane.c * top_plane.c);
		top_plane.a = top_plane.a / mag;
		top_plane.b = top_plane.b / mag;
		top_plane.c = top_plane.c / mag;
		top_plane.d = top_plane.d / mag;

		bottom_plane.a = _matrix._41 + _matrix._21;
		bottom_plane.b = _matrix._42 + _matrix._22;
		bottom_plane.c = _matrix._43 + _matrix._23;
		bottom_plane.d = _matrix._44 + _matrix._24;
		mag = sqrt(bottom_plane.a * bottom_plane.a + bottom_plane.b * bottom_plane.b + bottom_plane.c * bottom_plane.c);
		bottom_plane.a = bottom_plane.a / mag;
		bottom_plane.b = bottom_plane.b / mag;
		bottom_plane.c = bottom_plane.c / mag;
		bottom_plane.d = bottom_plane.d / mag;
	}

	float a = left_plane.a;
	float b = left_plane.b;
	float c = left_plane.c;
	float d = left_plane.d;
	float e = right_plane.a;
	float f = right_plane.b;
	float g = right_plane.c;
	float h = right_plane.d;
	float i = top_plane.a;
	float j = top_plane.b;
	float k = top_plane.c;
	float l = top_plane.d;

	float m = bottom_plane.a;
	float n = bottom_plane.b;
	float o = bottom_plane.c;
	float p = bottom_plane.d;

	LogInfo(" a - %f \n", a);
	LogInfo(" b - %f \n", b);
	LogInfo(" c - %f \n", c);
	LogInfo(" d - %f \n", d);
	LogInfo(" e - %f \n", e);
	LogInfo(" f - %f \n", f);
	LogInfo(" g - %f \n", g);
	LogInfo(" h - %f \n", h);

	LogInfo(" i - %f \n", i);
	LogInfo(" j - %f \n", j);
	LogInfo(" k - %f \n", k);
	LogInfo(" l - %f \n", l);

	LogInfo(" m - %f \n", m);
	LogInfo(" n - %f \n", n);
	LogInfo(" o - %f \n", o);
	LogInfo(" p - %f \n", p);

	float X = -((b * (h * k - g * l) + c * (f * l - h * j) + d * (g * j - f * k)) / (a * (g * j - f * k) + b * (e * k - g * i) + c * (f * i - e * j)));
	float Y = -((((g * i - e * k) * X) + (g * l - h * k)) / (g * j - f * k));
	float Z = -(((j * Y) + (i * X) + l) / k);
	//if (isnan(Z))
		//return 3;
	//if (a == -e && b == f)
	//	return 2;
	//if (i == -m && j == n)
	//	return 3;

	//if (c == 0.0f && g == 0.0f && i == 0.0f && m == 0.0f)
	//	return 2;
//	if (d == 0.0f && h == 0.0f && l == 0.0f && p == 0.0f)
	//	return 0;

	bool pass = true;
	bool leftRight = false;
	if (a == 0.0f && e == 0.0f)
	{
		leftRight = true;
		if (b == -f && abs(c) == abs(g))
			pass = true;
		if (c == -g && abs(b) == abs(f))
			pass = true;
		if (d == -h && abs(c) == abs(g))
			pass = true;
	}

	if (b == 0.0f && f == 0.0f)
	{
		leftRight = true;
		if (a == -e && abs(c) == abs(g))
			pass = true;
		if (c == -g && abs(a) == abs(e))
			pass = true;
	}

	if (c == 0.0f && g == 0.0f)
	{
		leftRight = true;
		if (a == -e && abs(b) == abs(f))
			pass = true;
		if (b == -f && abs(a) == abs(e))
			pass = true;
	}

	/*if (d == 0.0f && h == 0.0f)
	{
		leftRight = true;
		if (a == -e && abs(b) == abs(f))
			pass = true;
		if (b == -f && abs(a) == abs(e))
			pass = true;
	}*/

	///////
	bool topBottom = false;
	if (i == 0.0f && m == 0.0f)
	{
		topBottom = true;
		if (j == -n && abs(k) == abs(o))
			pass = true;
		if (k == -o && abs(j) == abs(n))
			pass = true;
	}

	if (j == 0.0f && n == 0.0f)
	{
		topBottom = true;
		if (i == -m && abs(k) == abs(o))
			pass = true;
		if (k == -o && abs(i) == abs(m))
			pass = true;
	}

	if (k == 0.0f && o == 0.0f)
	{
		topBottom = true;
		if (i == -m && abs(j) == abs(n))
			pass = true;
		if (j == -n && abs(i) == abs(m))
			pass = true;
	}

	//if (l == 0.0f && p == 0.0f)
	//{
	//	topBottom = true;
	//	if (i == -m && abs(j) == abs(n))
	//		pass = true;
	//	if (j == -n && abs(i) == abs(m))
	//		pass = true;
	//}

	if (leftRight && topBottom && pass)
		return 2;

	return 0;
	/*DirectX::XMVECTOR determinant;
	DirectX::XMMATRIX inverse = DirectX::XMMatrixInverse(&determinant, matrix);

	DirectX::XMFLOAT4X4 _inverse;
	DirectX::XMStoreFloat4x4(&_inverse, inverse);
	float x, y, z, w = 0.0f;
	if (dp4)
	{
		if (func == D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER || func == D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER_EQUAL)
		{
			x = _inverse._31 + _inverse._41;
			y = _inverse._32 + _inverse._42;
			z = _inverse._33 + _inverse._43;
			w = _inverse._34 + _inverse._44;
		}
		else {
			x = _inverse._41;
			y = _inverse._42;
			z = _inverse._43;
			w = _inverse._44;
		}
	}
	else {
		if (func == D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER || func == D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER_EQUAL)
		{
			x = _inverse._13 + _inverse._14;
			y = _inverse._23 + _inverse._24;
			z = _inverse._33 + _inverse._34;
			w = _inverse._43 + _inverse._44;
		}
		else
		{
			x = _inverse._14;
			y = _inverse._24;
			z = _inverse._34;
			w = _inverse._44;
		}
	}

	x = x / w;
	y = y / w;
	z = z / w;

	DirectX::XMFLOAT3 dif;
	dif.x = X - x;
	dif.y = Y - y;
	dif.z = Z - z;
	float _dist1 = sqrt((dif.x * dif.x) + (dif.y * dif.y));
	float dist1 = sqrt((_dist1 * _dist1) + (dif.z * dif.z));
	return true;*/
}
bool matrixIsHud(DirectX::XMFLOAT4X4* pMatrix, bool dp4, D3D11_COMPARISON_FUNC func, float near_plane_dist)
{
	Plane near_plane;
	Plane left_plane;
	Plane right_plane;
	Plane top_plane;
	float mag;

	//DirectX::XMMATRIX matrix = XMLoadFloat4x4(pMatrix);
	//matrix = DirectX::XMMatrixTranspose(matrix);

	DirectX::XMFLOAT4X4 _matrix = *pMatrix;
	//DirectX::XMStoreFloat4x4(&_matrix, matrix);

	if (!dp4)
	{
		//Left clipping plane
		left_plane.a = _matrix._14 + _matrix._11;
		left_plane.b = _matrix._24 + _matrix._21;
		left_plane.c = _matrix._34 + _matrix._31;
		left_plane.d = _matrix._44 + _matrix._41;
		mag = sqrt(left_plane.a * left_plane.a + left_plane.b * left_plane.b + left_plane.c * left_plane.c);
		left_plane.a = left_plane.a / mag;
		left_plane.b = left_plane.b / mag;
		left_plane.c = left_plane.c / mag;
		left_plane.d = left_plane.d / mag;
		// Right clipping plane
		right_plane.a = _matrix._14 - _matrix._11;
		right_plane.b = _matrix._24 - _matrix._21;
		right_plane.c = _matrix._34 - _matrix._31;
		right_plane.d = _matrix._44 - _matrix._41;
		mag = sqrt(right_plane.a * right_plane.a + right_plane.b * right_plane.b + right_plane.c * right_plane.c);
		right_plane.a = right_plane.a / mag;
		right_plane.b = right_plane.b / mag;
		right_plane.c = right_plane.c / mag;
		right_plane.d = right_plane.d / mag;
		//Top clipping plane
		top_plane.a = _matrix._14 - _matrix._12;
		top_plane.b = _matrix._24 - _matrix._22;
		top_plane.c = _matrix._34 - _matrix._32;
		top_plane.d = _matrix._44 - _matrix._42;
		mag = sqrt(top_plane.a * top_plane.a + top_plane.b * top_plane.b + top_plane.c * top_plane.c);
		top_plane.a = top_plane.a / mag;
		top_plane.b = top_plane.b / mag;
		top_plane.c = top_plane.c / mag;
		top_plane.d = top_plane.d / mag;
	}
	else {
		//Left clipping plane
		left_plane.a = _matrix._41 + _matrix._11;
		left_plane.b = _matrix._42 + _matrix._12;
		left_plane.c = _matrix._43 + _matrix._13;
		left_plane.d = _matrix._44 + _matrix._14;
		mag = sqrt(left_plane.a * left_plane.a + left_plane.b * left_plane.b + left_plane.c * left_plane.c);
		left_plane.a = left_plane.a / mag;
		left_plane.b = left_plane.b / mag;
		left_plane.c = left_plane.c / mag;
		left_plane.d = left_plane.d / mag;
		// Right clipping plane
		right_plane.a = _matrix._41 - _matrix._11;
		right_plane.b = _matrix._42 - _matrix._12;
		right_plane.c = _matrix._43 - _matrix._13;
		right_plane.d = _matrix._44 - _matrix._14;
		mag = sqrt(right_plane.a * right_plane.a + right_plane.b * right_plane.b + right_plane.c * right_plane.c);
		right_plane.a = right_plane.a / mag;
		right_plane.b = right_plane.b / mag;
		right_plane.c = right_plane.c / mag;
		right_plane.d = right_plane.d / mag;
		//Top clipping plane
		top_plane.a = _matrix._41 - _matrix._21;
		top_plane.b = _matrix._42 - _matrix._22;
		top_plane.c = _matrix._43 - _matrix._23;
		top_plane.d = _matrix._44 - _matrix._24;
		mag = sqrt(top_plane.a * top_plane.a + top_plane.b * top_plane.b + top_plane.c * top_plane.c);
		top_plane.a = top_plane.a / mag;
		top_plane.b = top_plane.b / mag;
		top_plane.c = top_plane.c / mag;
		top_plane.d = top_plane.d / mag;
	}

	float a = left_plane.a;
	float b = left_plane.b;
	float c = left_plane.c;
	float d = left_plane.d;
	float e = right_plane.a;
	float f = right_plane.b;
	float g = right_plane.c;
	float h = right_plane.d;
	float i = top_plane.a;
	float j = top_plane.b;
	float k = top_plane.c;
	float l = top_plane.d;

	float X = -((b * (h * k - g * l) + c * (f * l - h * j) + d * (g * j - f * k)) / (a * (g * j - f * k) + b * (e * k - g * i) + c * (f * i - e * j)));
	float Y = -((((g * i - e * k) * X) + (g * l - h * k)) / (g * j - f * k));
	float Z = -(((j * Y) + (i * X) + l) / k);
	if (isnan(Z))
		return true;

	DirectX::XMMATRIX matrix = XMLoadFloat4x4(pMatrix);

	DirectX::XMVECTOR determinant;
	DirectX::XMMATRIX inverse = DirectX::XMMatrixInverse(&determinant, matrix);

	DirectX::XMFLOAT4X4 _inverse;
	DirectX::XMStoreFloat4x4(&_inverse, inverse);
	float x, y, z, w = 0.0f;
	if (!dp4)
	{
		if (func == D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER || func == D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER_EQUAL)
		{
			x = _inverse._31 + _inverse._41;
			y = _inverse._32 + _inverse._42;
			z = _inverse._33 + _inverse._43;
			w = _inverse._34 + _inverse._44;
		}
		else {
			x = _inverse._41;
			y = _inverse._42;
			z = _inverse._43;
			w = _inverse._44;
		}
	}
	else {
		if (func == D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER || func == D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER_EQUAL)
		{
			x = _inverse._13 + _inverse._14;
			y = _inverse._23 + _inverse._24;
			z = _inverse._33 + _inverse._34;
			w = _inverse._43 + _inverse._44;
		}
		else
		{
			x = _inverse._14;
			y = _inverse._24;
			z = _inverse._34;
			w = _inverse._44;
		}
	}

	x = x / w;
	y = y / w;
	z = z / w;

	DirectX::XMFLOAT3 dif;
	dif.x = X - x;
	dif.y = Y - y;
	dif.z = Z - z;
	float _dist = sqrt((dif.x * dif.x) + (dif.y * dif.y));
	float dist = sqrt((_dist * _dist) + (dif.z * dif.z));
	return near_plane_dist * 1.01 < dist || near_plane_dist * 0.99 > dist;
}
void HackerContextDirectMode::_ExecuteCommandList(ID3D11CommandList* pCommandList, BOOL RestoreContextState)
{
	if (G->repeat_command_list_depth_buffer_stats)
	{
		HackerCommandListDepthStats* pHackerCommandList = reinterpret_cast<HackerCommandListDepthStats*>(pCommandList);
		if (pHackerCommandList)
		{
			stats.drawcall_count += pHackerCommandList->stats.drawcall_count;
			stats.vertices_count += pHackerCommandList->stats.vertices_count;

			if (mHackerDeviceDM->preserve_depth_buffers)
			{
				if (pHackerCommandList->start_clear_index == -1)
				{
					//no clears in command list, append end stats to current clear stats
					current_clear_stats.drawcall_count += pHackerCommandList->end_clear_stats.drawcall_count;
					current_clear_stats.vertices_count += pHackerCommandList->end_clear_stats.vertices_count;
				}
				else {
					//depth buffer is cleared within command list
					UINT combined_vertices_count = current_clear_stats.vertices_count;
					combined_vertices_count += pHackerCommandList->start_clear_stats.vertices_count;
					LogInfo("combined_vertices_count - %i, mHackerDeviceDM->best_clear_count - %i \n", combined_vertices_count, mHackerDeviceDM->best_clear_count);
					EnterCriticalSectionPretty(&mHackerDeviceDM->preserve_clear_cs);
					if (combined_vertices_count > mHackerDeviceDM->best_clear_count)
					{
						mHackerDeviceDM->best_clear_count = combined_vertices_count;
						mHackerDeviceDM->next_preserve_index = pHackerCommandList->start_clear_index;
					}
					LogInfo("next_preserve_index - %i \n", mHackerDeviceDM->next_preserve_index);
					LeaveCriticalSection(&mHackerDeviceDM->preserve_clear_cs);
					//depth buffer is cleared within command list, so current clear stats are now equal to end clear stats of the command list
					current_clear_stats = pHackerCommandList->end_clear_stats;
				}
			}
			for (std::unordered_map<HackerTexture2D*, depth_source_info>::iterator it = pHackerCommandList->depth_info.begin(); it != pHackerCommandList->depth_info.end(); ++it)
			{
				depth_source_info* info;
				if (mHackerDeviceDM->GetHackerContext() == this)
					info = &it->first->depth_info;
				else
					info = &depth_info[it->first];
				info->stats.drawcall_count += it->second.stats.drawcall_count;
				info->stats.vertices_count += it->second.stats.vertices_count;
				//for (auto v : it->second.viewports)
					//info->viewports.emplace(v);
				if (info->dirty_viewport.x1 > it->second.dirty_viewport.x1)
					info->dirty_viewport.x1 = it->second.dirty_viewport.x1;
				if (info->dirty_viewport.x2 < it->second.dirty_viewport.x2)
					info->dirty_viewport.x2 = it->second.dirty_viewport.x2;
				if (info->dirty_viewport.y1 > it->second.dirty_viewport.y1)
					info->dirty_viewport.y1 = it->second.dirty_viewport.y1;
				if (info->dirty_viewport.y2 < it->second.dirty_viewport.y2)
					info->dirty_viewport.y2 = it->second.dirty_viewport.y2;

				if (mHackerDeviceDM->depth_buffer == it->first)
				{
					if (info->last_depth_func != it->second.last_depth_func)
						it->first->multiple_depth_funcs = true;
					if (it->first->multiple_depth_funcs_next_frame)
					{
						info->multiple_depth_funcs[depth_func].drawcall_count += it->second.stats.drawcall_count;
						info->multiple_depth_funcs[depth_func].vertices_count += it->second.stats.vertices_count;
					}
					it->first->depth_buffer_copied_by_game_this_frame = false;
				}
				info->last_depth_func = it->second.last_depth_func;
			}
		}
		if (mHackerDeviceDM->GetHackerContext() == this) {
			for (auto it : pHackerCommandList->iniParams)
				G->iniParams[it.first.param].*(it.first.component) = it.second;
			if (pHackerCommandList->cbParamUsed && mHackerDeviceDM->mono_cb_dirty)
				mHackerDeviceDM->UpdateCBParams();
			if (pHackerCommandList->setConv != FLT_MAX || pHackerCommandList->setSep != FLT_MAX)
			{
				if (pHackerCommandList->setConv != FLT_MAX) {
					if (G->gDirectMode == DirectMode::Spatial_Labs) 
					{
						float delta = (G->osd_popout - G->osd_popout_base);
						G->dm_actual_convergence = pHackerCommandList->setConv * (delta == 0.0f ? 1.0f : (pow((delta > 0 ? G->popout_conv_step_up_multi : G->popout_conv_step_down_multi), abs(delta))));
					}
					else
						G->dm_actual_convergence = pHackerCommandList->setConv;
					G->dm_convergence = pHackerCommandList->setConv;
					mHackerDeviceDM->mDMMappedConvergence = G->dm_actual_convergence;
				}
				if (pHackerCommandList->setSep != FLT_MAX) {
					/*if (G->gDirectMode == DirectMode::Spatial_Labs) {
						G->separation_step = (pHackerCommandList->setSep / G->osd_depth_base);
						G->dm_actual_separation = pHackerCommandList->setSep + ((G->osd_depth - G->osd_depth_base) * G->separation_step);
					}
					else*/
					G->dm_actual_separation = pHackerCommandList->setSep;
					G->dm_separation = pHackerCommandList->setSep;
					G->dm_final_separation = G->dm_eye_separation * G->dm_actual_separation * 0.01f;
					if (G->dm_stereo_enabled)
						mHackerDeviceDM->mDMMappedSeparation = G->dm_actual_separation;
				}
				if (G->dm_stereo_enabled)
				{
					if (mHackerDeviceDM->lastUpdatedBuf == mHackerDeviceDM->buffers_staging) {
						mActualOrigContext1->CopyResource(mHackerDeviceDM->auto_convergence_uav_buf, mHackerDeviceDM->buffers_staging);
						mHackerDeviceDM->lastUpdatedBuf = mHackerDeviceDM->auto_convergence_uav_buf;
					}
					mHackerDeviceDM->mono_cb_dirty = true;
				}
			}
		}
		else {
			for (auto it : pHackerCommandList->iniParams)
				mIniParams[it.first] = it.second;
			if (pHackerCommandList->cbParamUsed)
				cbParamUsed = true;
			if (pHackerCommandList->setConv != FLT_MAX)
				setConv = pHackerCommandList->setConv;
			if (pHackerCommandList->setSep != FLT_MAX)
				setSep = pHackerCommandList->setSep;
		}
		mActualOrigContext1->ExecuteCommandList(pHackerCommandList->mOrigCommandList, RestoreContextState);
		if (mHackerDeviceDM->GetHackerContext() == this) {
			if (pHackerCommandList->copiedMatrices.size() > 0)
			{
				D3D11_MAPPED_SUBRESOURCE mapped;
				for (auto it : pHackerCommandList->copiedMatrices)
				{
					LogDebug("deferred matix map -  %016I64x\n", it.second->mHash);
					mActualOrigContext1->Map(it.first->copied_matrix_buffer, 0, D3D11_MAP::D3D11_MAP_READ, 0, &mapped);
					memcpy(&it.first->copied_matrix, mapped.pData, sizeof(DirectX::XMFLOAT4X4));
					mActualOrigContext1->Unmap(it.first->copied_matrix_buffer, 0);
					it.first->has_copied_matrix = true;
					//if (it->copied_matrix._44 == 1.0f)
					//	it->mPosMatrixHud = 2;
					//else
				//	if (it.first->copied_matrix._44 == 1.0f)
				//		it.first->mMatrixHud = 2;
					//else if (it.first->copied_matrix._44 == 0.0f)
					//	it.first->mMatrixHud = 0;
					//else
					if (isOrthogonal(it.first->copied_matrix))
						it.first->mMatrixHud = 2;
					else
						it.first->mMatrixHud = matrixIsOrthogonal(&it.first->copied_matrix, it.second->mPosMatrixDP4);

					LogInfo("mHash = %016I64x mPosMatrixHud = %i \n", it.second->mHash, it.first->mMatrixHud);
					//if (pCopiedMatrix->mMatrixHud > 1)
					//{
					LogInfo(" _11 - %f, _12 - %f, _13 - %f, _14 - %f \n", it.first->copied_matrix._11, it.first->copied_matrix._12, it.first->copied_matrix._13, it.first->copied_matrix._14);
					LogInfo(" _21 - %f, _22 - %f, _23 - %f, _24 - %f \n", it.first->copied_matrix._21, it.first->copied_matrix._22, it.first->copied_matrix._23, it.first->copied_matrix._14);
					LogInfo(" _31 - %f, _32 - %f, _33 - %f, _34 - %f \n", it.first->copied_matrix._31, it.first->copied_matrix._32, it.first->copied_matrix._33, it.first->copied_matrix._14);
					LogInfo(" _41 - %f, _42 - %f, _43 - %f, _44 - %f \n", it.first->copied_matrix._41, it.first->copied_matrix._42, it.first->copied_matrix._43, it.first->copied_matrix._44);

					//else if (mHackerDeviceDM->matrix_near_plane >= 0.0f)
					//	it->mPosMatrixHud = matrixIsOrthogonal(&it->copied_matrix, it->mPosMatrixDP4);
					//else if (matrixIsOrthogonal(&it->copied_matrix, it->mPosMatrixDP4))
						//it->mPosMatrixHud = 1;
					it.second->Release();
				}
				pHackerCommandList->copiedMatrices.clear();
			}
		}
		else
		{
			for (auto it : pHackerCommandList->copiedMatrices)
			{
				LogDebug("deferred merge matix map -  %016I64x\n", it.second->mHash);
				if (copied_matrices.find(it.first) == copied_matrices.end())
					copied_matrices.emplace(it);
				else
					it.second->Release();
			}
			pHackerCommandList->copiedMatrices.clear();
		}
	}
	else {
		HackerCommandList* pHackerCommandList = reinterpret_cast<HackerCommandList*>(pCommandList);
		if (mHackerDeviceDM->GetHackerContext() == this) {
			for (auto it : pHackerCommandList->iniParams)
				G->iniParams[it.first.param].*(it.first.component) = it.second;
			if (pHackerCommandList->cbParamUsed && mHackerDeviceDM->mono_cb_dirty)
				mHackerDeviceDM->UpdateCBParams();
			if (pHackerCommandList->setConv != FLT_MAX || pHackerCommandList->setSep != FLT_MAX)
			{
				if (pHackerCommandList->setConv != FLT_MAX) {
					if (G->gDirectMode == DirectMode::Spatial_Labs)
					{
						float delta = (G->osd_popout - G->osd_popout_base);
						G->dm_actual_convergence = pHackerCommandList->setConv * (delta == 0.0f ? 1.0f : (pow((delta > 0 ? G->popout_conv_step_up_multi : G->popout_conv_step_down_multi), abs(delta))));
					}
					else
						G->dm_actual_convergence = pHackerCommandList->setConv;
					G->dm_convergence = pHackerCommandList->setConv;
					mHackerDeviceDM->mDMMappedConvergence = G->dm_actual_convergence;
				}
				if (pHackerCommandList->setSep != FLT_MAX) {
					/*if (G->gDirectMode == DirectMode::Spatial_Labs) {
						G->separation_step = (pHackerCommandList->setSep / G->osd_depth_base);
						G->dm_actual_separation = pHackerCommandList->setSep + ((G->osd_depth - G->osd_depth_base) * G->separation_step);
					}
					else*/
					G->dm_actual_separation = pHackerCommandList->setSep;
					G->dm_separation = pHackerCommandList->setSep;
					G->dm_final_separation = G->dm_eye_separation * G->dm_actual_separation * 0.01f;
					if (G->dm_stereo_enabled)
						mHackerDeviceDM->mDMMappedSeparation = G->dm_actual_separation;
				}
				if (G->dm_stereo_enabled)
				{
					if (mHackerDeviceDM->lastUpdatedBuf == mHackerDeviceDM->buffers_staging) {
						mActualOrigContext1->CopyResource(mHackerDeviceDM->auto_convergence_uav_buf, mHackerDeviceDM->buffers_staging);
						mHackerDeviceDM->lastUpdatedBuf = mHackerDeviceDM->auto_convergence_uav_buf;
					}
					mHackerDeviceDM->mono_cb_dirty = true;
				}
			}
		}
		else {
			for (auto it : pHackerCommandList->iniParams)
				mIniParams[it.first] = it.second;
			if (pHackerCommandList->cbParamUsed)
				cbParamUsed = true;
			if (pHackerCommandList->setConv != FLT_MAX)
				setConv = pHackerCommandList->setConv;
			if (pHackerCommandList->setSep != FLT_MAX)
				setSep = pHackerCommandList->setSep;
		}
		mActualOrigContext1->ExecuteCommandList(pHackerCommandList->mOrigCommandList, RestoreContextState);
		if (mHackerDeviceDM->GetHackerContext() == this) {
			if (pHackerCommandList->copiedMatrices.size() > 0)
			{
				D3D11_MAPPED_SUBRESOURCE mapped;
				for (auto it : pHackerCommandList->copiedMatrices)
				{
					LogDebug("deferred matix map -  %016I64x\n", it.second->mHash);
					mActualOrigContext1->Map(it.first->copied_matrix_buffer, 0, D3D11_MAP::D3D11_MAP_READ, 0, &mapped);
					memcpy(&it.first->copied_matrix, mapped.pData, sizeof(DirectX::XMFLOAT4X4));
					mActualOrigContext1->Unmap(it.first->copied_matrix_buffer, 0);
					it.first->has_copied_matrix = true;
					//if (it->copied_matrix._44 == 1.0f)
					//	it->mPosMatrixHud = 2;
					//else
					//if (it.first->copied_matrix._44 == 1.0f)
					//	it.first->mMatrixHud = 2;
					//else if (it.first->copied_matrix._44 == 0.0f)
					//	it.first->mMatrixHud = 0;
					//else
					if (isOrthogonal(it.first->copied_matrix))
						it.first->mMatrixHud = 2;
					else
						it.first->mMatrixHud = matrixIsOrthogonal(&it.first->copied_matrix, it.second->mPosMatrixDP4);

					LogInfo("mHash = %016I64x mPosMatrixHud = %i \n", it.second->mHash, it.first->mMatrixHud);
					//if (pCopiedMatrix->mMatrixHud > 1)
					//{
					LogInfo(" _11 - %f, _12 - %f, _13 - %f, _14 - %f \n", it.first->copied_matrix._11, it.first->copied_matrix._12, it.first->copied_matrix._13, it.first->copied_matrix._14);
					LogInfo(" _21 - %f, _22 - %f, _23 - %f, _24 - %f \n", it.first->copied_matrix._21, it.first->copied_matrix._22, it.first->copied_matrix._23, it.first->copied_matrix._14);
					LogInfo(" _31 - %f, _32 - %f, _33 - %f, _34 - %f \n", it.first->copied_matrix._31, it.first->copied_matrix._32, it.first->copied_matrix._33, it.first->copied_matrix._14);
					LogInfo(" _41 - %f, _42 - %f, _43 - %f, _44 - %f \n", it.first->copied_matrix._41, it.first->copied_matrix._42, it.first->copied_matrix._43, it.first->copied_matrix._44);

					/*if (it->copied_matrix._44 == 1.0f)
						it->mPosMatrixHud = 1;
					else if (mHackerDeviceDM->matrix_near_plane >= 0.0f)
						it->mPosMatrixHud = matrixIsOrthogonal(&it->copied_matrix, it->mPosMatrixDP4);
					else if (matrixIsOrthogonal(&it->copied_matrix, it->mPosMatrixDP4))
						it->mPosMatrixHud = 1;*/
					it.second->Release();
				}
				pHackerCommandList->copiedMatrices.clear();
			}
		}
		else
		{
			for (auto it : pHackerCommandList->copiedMatrices)
			{
				LogDebug("deferred merge matix map -  %016I64x\n", it.second->mHash);
				if (copied_matrices.find(it.first) == copied_matrices.end())
					copied_matrices.emplace(it);
				else
					it.second->Release();
			}
			pHackerCommandList->copiedMatrices.clear();
		}
	}
}
HRESULT HackerContextDirectMode::_FinishCommandList(BOOL RestoreDeferredContextState, ID3D11CommandList** ppCommandList)
{
	HRESULT ret = mActualOrigContext1->FinishCommandList(RestoreDeferredContextState, ppCommandList);
	if (ppCommandList && *ppCommandList)
	{
		if (G->repeat_command_list_depth_buffer_stats)
		{
			*ppCommandList = new HackerCommandListDepthStats(mHackerDeviceDM, *ppCommandList, setSep, setConv, cbParamUsed, &mIniParams, &stats, start_clear_index, &start_clear_stats, &current_clear_stats, &depth_info, &copied_matrices);
			depth_info.clear();
			stats.drawcall_count = 0;
			stats.vertices_count = 0;
			start_clear_index = -1;
			start_clear_stats.drawcall_count = 0;
			start_clear_stats.vertices_count = 0;
			current_clear_stats.drawcall_count = 0;
			current_clear_stats.vertices_count = 0;
		}else
			*ppCommandList = new HackerCommandList(mHackerDeviceDM, *ppCommandList, setSep, setConv, cbParamUsed, &mIniParams, &copied_matrices);
	}
	return ret;
}
void HackerContextDirectMode::UpdateSeparationShader(float sep)
{
	update_sep_data sep_data = {};
	sep_data.final_separation = G->dm_eye_separation * sep * 0.01f;
	sep_data.raw_separation = sep * 0.01f;

	D3D11_MAPPED_SUBRESOURCE mapping;
	mActualOrigContext1->Map(mHackerDeviceDM->update_sep_buf, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapping);
	memcpy(mapping.pData, &sep_data, sizeof(update_sep_data));
	mActualOrigContext1->Unmap(mHackerDeviceDM->update_sep_buf, 0);

	//mActualOrigContext1->CopySubresourceRegion(mHackerDeviceDM->auto_convergence_buf, 0, 0, 0, 0, mHackerDeviceDM->left, 0, nullptr);
	//mActualOrigContext1->CopySubresourceRegion(mHackerDeviceDM->auto_convergence_buf, sizeof(stereoParams), 0, 0, 0, mHackerDeviceDM->right, 0, nullptr);
	//mActualOrigContext1->CopySubresourceRegion(mHackerDeviceDM->auto_convergence_buf, sizeof(stereoParams) * 2, 0, 0, 0, mHackerDeviceDM->mono_left, 0, nullptr);
	//mActualOrigContext1->CopySubresourceRegion(mHackerDeviceDM->auto_convergence_buf, sizeof(stereoParams) * 3, 0, 0, 0, mHackerDeviceDM->mono_right, 0, nullptr);

	ID3D11ClassInstance* instances[256];
	UINT numInstances = 0;
	ID3D11ComputeShader* pSavedCS = nullptr;
	ID3D11Buffer* pSavedCB = nullptr;
	ID3D11UnorderedAccessView* savedUAVs[2];
	ID3D11UnorderedAccessView* UAVs[2] = { mHackerDeviceDM->auto_convergence_uav_gpu_uav, mHackerDeviceDM->auto_convergence_uav };
	//UINT UAVInitialCounts = -1;

	mActualOrigContext1->CSGetShader(&pSavedCS, instances, &numInstances);
	mActualOrigContext1->CSGetConstantBuffers(13, 1, &pSavedCB);
	mActualOrigContext1->CSGetUnorderedAccessViews(6, 2, savedUAVs);

	mActualOrigContext1->CSSetShader(mHackerDeviceDM->mUpdateSep, nullptr, 0);
	mActualOrigContext1->CSSetConstantBuffers(13, 1, &mHackerDeviceDM->update_sep_buf);
	mActualOrigContext1->CSSetUnorderedAccessViews(6, 2, UAVs, nullptr);
	mActualOrigContext1->Dispatch(1, 1, 1);

	mActualOrigContext1->CSSetShader(pSavedCS, instances, numInstances);
	mActualOrigContext1->CSSetConstantBuffers(13, 1, &pSavedCB);
	mActualOrigContext1->CSSetUnorderedAccessViews(6, 2, savedUAVs, (UINT*)uav_initial_counts.data());

	for (UINT i = 0; i < numInstances; i++) {
		if (instances[i])
			instances[i]->Release();
	}
	if (pSavedCS)
		pSavedCS->Release();
	if (pSavedCB)
		pSavedCB->Release();
	if (savedUAVs[0])
		savedUAVs[0]->Release();
	if (savedUAVs[1])
		savedUAVs[1]->Release();
	D3D11_BOX src;
	src.left = 0;
	src.right = sizeof(stereoParams);
	src.top = 0;
	src.bottom = 1;
	src.front = 0;
	src.back = 1;
	mActualOrigContext1->CopySubresourceRegion(mHackerDeviceDM->left, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);
	src.left = src.right;
	src.right = sizeof(stereoParams) * 2;
	mActualOrigContext1->CopySubresourceRegion(mHackerDeviceDM->right, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);
	src.left = src.right;
	src.right = sizeof(stereoParams) * 3;
	mActualOrigContext1->CopySubresourceRegion(mHackerDeviceDM->mono_left, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);
	src.left = src.right;
	src.right = sizeof(stereoParams) * 4;
	mActualOrigContext1->CopySubresourceRegion(mHackerDeviceDM->mono_right, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);
}
void HackerContextDirectMode::UpdateConvergenceShader(float conv)
{
	update_conv_data conv_data = {};
	conv_data.convergence = conv;

	D3D11_MAPPED_SUBRESOURCE mapping;
	mActualOrigContext1->Map(mHackerDeviceDM->update_conv_buf, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapping);
	memcpy(mapping.pData, &conv_data, sizeof(update_conv_data));
	mActualOrigContext1->Unmap(mHackerDeviceDM->update_conv_buf, 0);

	ID3D11ClassInstance* instances[256];
	UINT numInstances = 0;
	ID3D11ComputeShader* pSavedCS = nullptr;
	ID3D11Buffer* pSavedCB = nullptr;
	ID3D11UnorderedAccessView* pSavedUAV = nullptr;
	//UINT UAVInitialCounts = -1;

	mActualOrigContext1->CSGetShader(&pSavedCS, instances, &numInstances);
	mActualOrigContext1->CSGetConstantBuffers(13, 1, &pSavedCB);
	mActualOrigContext1->CSGetUnorderedAccessViews(7, 1, &pSavedUAV);

	mActualOrigContext1->CSSetShader(mHackerDeviceDM->mUpdateConv, nullptr, 0);
	mActualOrigContext1->CSSetConstantBuffers(13, 1, &mHackerDeviceDM->update_conv_buf);
	mActualOrigContext1->CSSetUnorderedAccessViews(7, 1, &mHackerDeviceDM->auto_convergence_uav, nullptr);
	mActualOrigContext1->Dispatch(1, 1, 1);

	mActualOrigContext1->CSSetShader(pSavedCS, instances, numInstances);
	mActualOrigContext1->CSSetConstantBuffers(13, 1, &pSavedCB);
	mActualOrigContext1->CSSetUnorderedAccessViews(7, 1, &pSavedUAV, (UINT*)uav_initial_counts.data());

	for (UINT i = 0; i < numInstances; i++) {
		if (instances[i])
			instances[i]->Release();
	}
	if (pSavedCS)
		pSavedCS->Release();
	if (pSavedCB)
		pSavedCB->Release();
	if (pSavedUAV)
		pSavedUAV->Release();
	D3D11_BOX src;
	src.left = 0;
	src.right = sizeof(stereoParams);
	src.top = 0;
	src.bottom = 1;
	src.front = 0;
	src.back = 1;
	mActualOrigContext1->CopySubresourceRegion(mHackerDeviceDM->left, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);
	src.left = src.right;
	src.right = sizeof(stereoParams) * 2;
	mActualOrigContext1->CopySubresourceRegion(mHackerDeviceDM->right, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);
	src.left = src.right;
	src.right = sizeof(stereoParams) * 3;
	mActualOrigContext1->CopySubresourceRegion(mHackerDeviceDM->mono_left, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);
	src.left = src.right;
	src.right = sizeof(stereoParams) * 4;
	mActualOrigContext1->CopySubresourceRegion(mHackerDeviceDM->mono_right, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);

}
void HackerContextDirectMode::DeferredShaderReplacementSetVS(ID3D11VertexShader* patchedShader)
{
	//if (mSetVertexShader->mHudShader || mSetVertexShader->mAutoScissorShader || mSetVertexShader->mVPosReg >= 0)
	//	mActualOrigContext1->VSSetShader(patchedShader, mSetVertexClassInstances.data(), mNumClassInstancesVS);
	//else 
		DeferredShaderReplacementSet<ID3D11VertexShader, &ID3D11DeviceContext::VSGetShader, &ID3D11DeviceContext::VSSetShader>(patchedShader);
}
void HackerContextDirectMode::DeferredShaderReplacementSetPS(ID3D11PixelShader* patchedShader)
{
	if (mSetPixelShader->mScissorRectShaderPermitted)
		mActualOrigContext1->PSSetShader(patchedShader, mSetPixelClassInstances.data(), mNumClassInstancesPS);
	else
		DeferredShaderReplacementSet<ID3D11PixelShader, &ID3D11DeviceContext::PSGetShader, &ID3D11DeviceContext::PSSetShader>(patchedShader);
}
void HackerContextDirectMode::DeferredShaderReplacementSetHS(ID3D11HullShader* patchedShader)
{
	DeferredShaderReplacementSet<ID3D11HullShader, &ID3D11DeviceContext::HSGetShader, &ID3D11DeviceContext::HSSetShader>(mSetRealShaderHS);
}
void HackerContextDirectMode::DeferredShaderReplacementSetDS(ID3D11DomainShader* patchedShader)
{
	if (mSetDomainShader->mVPosReg >= 0)
		mActualOrigContext1->DSSetShader(patchedShader, mSetDomainClassInstances.data(), mNumClassInstancesDS);
	else
		DeferredShaderReplacementSet<ID3D11DomainShader, &ID3D11DeviceContext::DSGetShader, &ID3D11DeviceContext::DSSetShader>(mSetRealShaderDS);
}
void HackerContextDirectMode::DeferredShaderReplacementSetGS(ID3D11GeometryShader* patchedShader)
{
	DeferredShaderReplacementSet<ID3D11GeometryShader, &ID3D11DeviceContext::GSGetShader, &ID3D11DeviceContext::GSSetShader>(mSetRealShaderGS);
}
void HackerContextDirectMode::DeferredShaderReplacementSetCS(ID3D11ComputeShader* patchedShader)
{
	DeferredShaderReplacementSet<ID3D11ComputeShader, &ID3D11DeviceContext::CSGetShader, &ID3D11DeviceContext::CSSetShader>(patchedShader);
}
void HackerContextDirectMode::ReleaseBoundResources()
{
	HackerContext::ReleaseBoundResources();
	if (mSetDepthStencilView)
		mSetDepthStencilView->Release();
	if (mHackerRasterizerState)
		mHackerRasterizerState->Release();
	std::pair<HackerShaderResourceView*, Eye>* pSRV = nullptr;
	for (UINT i = 0; i < D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT; i++) {
		pSRV = &vs_shader_resources[i];
		if (pSRV->first)
			pSRV->first->Release();
		pSRV = &ps_shader_resources[i];
		if (pSRV->first)
			pSRV->first->Release();
		pSRV = &ds_shader_resources[i];
		if (pSRV->first)
			pSRV->first->Release();
		pSRV = &hs_shader_resources[i];
		if (pSRV->first)
			pSRV->first->Release();
		pSRV = &gs_shader_resources[i];
		if (pSRV->first)
			pSRV->first->Release();
		pSRV = &cs_shader_resources[i];
		if (pSRV->first)
			pSRV->first->Release();
	}
	SetUAV* pUAV = nullptr;
	for (UINT i = 0; i < UAVSlotCount; i++) {
		pUAV = &cs_unordered_access_views[i];
		if (pUAV->pHackerUAV)
			pUAV->pHackerUAV->Release();
	}
	HackerRenderTargetView* pExistingRTV = nullptr;
	for (UINT i = 0; i < num_rtvs; i++)
	{
		pExistingRTV = render_targets[i];
		if (pExistingRTV)
			pExistingRTV->Release();
	}
	HackerUnorderedAccessView* pExistingUAV = nullptr;
	for (UINT i = 0; i < num_uavs; i++)
	{
		pExistingUAV = unordered_access_views[i];
		if (pExistingUAV)
			pExistingUAV->Release();
	}
}
//void HackerContextDirectMode::CopyMatrix(bool game_res_viewport, bool partial_scissor, DrawContextDM& data)
//{
//	if (G->matrix_analyzer && !mHackerDeviceDM->matrix_buffer_copied_this_frame && mSetVertexShader && mSetVertexShader == data.call_info_dm.transformShader)
//	{
//		if (mHackerDeviceDM->afrSpecific && game_res_viewport && depth_enabled && mSetDepthStencilView != nullptr && (!mScissorEnabled || !partial_scissor) && mHackerDeviceDM->depthFunc(depth_func) && data.call_info_dm.duplicate && data.call_info_dm.rasterShaderCount == 1)//depth_func != D3D11_COMPARISON_FUNC::D3D11_COMPARISON_ALWAYS && depth_func != D3D11_COMPARISON_FUNC::D3D11_COMPARISON_NEVER)
//		{
//			if (!G->auto_detect_depth_buffer || (mHackerDeviceDM->depth_buffer != nullptr && mSetDepthStencilView->mHackerTexture2D == mHackerDeviceDM->depth_buffer && mHackerDeviceDM->depth_buffer->last_calculated_depth_func == depth_func))
//			{
//				if (mSetVertexShader->mPosMatrixFound && mSetVertexShader->mPosMatrixStandardPattern)
//				{
//					if (mHackerDeviceDM->m_most_used_matrix == "")
//					{
//						//mHackerDeviceDM->matrix_buffer_copied_this_frame = true;
//						mHackerDeviceDM->copy_matrix_buffer(&mSetVertexShader->mPosMatrix, mSetVertexShader->mPosMatrixDP4, this);
//						LogDebug(" HackerContextDirectMode(%s@%p)::Copy Matrix Buffer from %p, %p - hash = %016I64x: %s - shader ref count - %i \n", type_name(this), this, mSetVertexShader, mSetVertexShader->mOrigShader, mSetVertexShader->mHash, mHackerDeviceDM->m_most_used_matrix.c_str(), mHackerDeviceDM->m_most_used_matrix_count);
//					}
//					else if (mHackerDeviceDM->m_most_used_matrix == mSetVertexShader->mPosMatrixInfo.def.name)
//					{
//						//mHackerDeviceDM->matrix_buffer_copied_this_frame = true;
//						mHackerDeviceDM->copy_matrix_buffer(&mSetVertexShader->mPosMatrix, mSetVertexShader->mPosMatrixDP4, this);
//						LogDebug(" HackerContextDirectMode(%s@%p)::Copy Matrix Buffer from %p, %p - hash = %016I64x: %s - shader ref count - %i \n", type_name(this), this, mSetVertexShader, mSetVertexShader->mOrigShader, mSetVertexShader->mHash, mHackerDeviceDM->m_most_used_matrix.c_str(), mHackerDeviceDM->m_most_used_matrix_count);
//					}
//				}
//			}
//		}
//	}
//}
void HackerContextDirectMode::DeferredShaderReplacementBeforeDraw()
{
	Profiling::State profiling_state;

	if (shader_regex_groups.empty())
		return;

	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::start(&profiling_state);
	if (mSetVertexShader) {
		ID3D11VertexShader* pPatchedVS = DeferredShaderReplacement<ID3D11VertexShader, HackerVertexShader,
			&ID3D11Device::CreateVertexShader,
			&ID3D11DeviceContext::VSSetShaderResources>
			(mSetVertexShader, &defer_BindStereoVertex, &G->GP.GPVSShaderCache);
		if (pPatchedVS) {
			if (!mSetVertexShader->mHudShader && !mSetVertexShader->mAutoScissorShader && mSetVertexShader->mVPosReg < 0) {
				DeferredShaderReplacementSetVS(pPatchedVS);
				mSetRealShaderVS = pPatchedVS;
			}
		}
		else if (mSetVertexShader->mShaderFix && mSetVertexShader->replacement) {
			if (defer_BindStereoVertex) {
				defer_BindStereoVertex = false;
				mSetVertexShader->BindStereoResourcesForShaderFix(mActualOrigContext1);
			}
		}
	}
	if (mSetPixelShader) {
		ID3D11PixelShader* pPatchedPS = DeferredShaderReplacement<ID3D11PixelShader, HackerPixelShader,
			&ID3D11Device::CreatePixelShader,
			&ID3D11DeviceContext::PSSetShaderResources>
			(mSetPixelShader, &defer_BindStereoPixel, &G->GP.GPPSShaderCache);
		if (pPatchedPS){
			//mSetPixelShader->mShaderFix = true;
			DeferredShaderReplacementSetPS(pPatchedPS);
			mSetRealShaderPS = pPatchedPS;
		}
	}
	if (mSetGeometryShader) {
		ID3D11GeometryShader* pPatchedGS = DeferredShaderReplacement<ID3D11GeometryShader, HackerGeometryShader,
			&ID3D11Device::CreateGeometryShader,
			&ID3D11DeviceContext::GSSetShaderResources>
			(mSetGeometryShader, &defer_BindStereoGeometry, &G->GP.GPGSShaderCache);
		if (pPatchedGS){
			//mSetGeometryShader->mShaderFix = true;
			DeferredShaderReplacementSetGS(pPatchedGS);
			mSetRealShaderGS = pPatchedGS;
		}
	}
	if (mSetHullShader) {
		ID3D11HullShader* pPatchedHS = DeferredShaderReplacement<ID3D11HullShader, HackerHullShader,
			&ID3D11Device::CreateHullShader,
			&ID3D11DeviceContext::HSSetShaderResources>
			(mSetHullShader, &defer_BindStereoHull, &G->GP.GPHSShaderCache);
		if (pPatchedHS){
			//mSetHullShader->mShaderFix = true;
			DeferredShaderReplacementSetHS(pPatchedHS);
			mSetRealShaderHS = pPatchedHS;
		}
	}
	if (mSetDomainShader) {
		ID3D11DomainShader* pPatchedDS = DeferredShaderReplacement<ID3D11DomainShader, HackerDomainShader,
			&ID3D11Device::CreateDomainShader,
			&ID3D11DeviceContext::DSSetShaderResources>
			(mSetDomainShader, &defer_BindStereoDomain, &G->GP.GPDSShaderCache);
		if (pPatchedDS) {
			if (mSetDomainShader->mVPosReg < 0) {
				DeferredShaderReplacementSetDS(pPatchedDS);
				mSetRealShaderDS = pPatchedDS;
			}
		}
		else if (mSetDomainShader->mShaderFix && mSetDomainShader->replacement) {
			if (defer_BindStereoDomain) {
				defer_BindStereoDomain = false;
				mSetDomainShader->BindStereoResourcesForShaderFix(mActualOrigContext1);
			}
		}
	}

	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::end(&profiling_state, &Profiling::shaderregex_overhead);
}

void HackerContextDirectMode::DeferredShaderReplacementBeforeDrawAsync()
{
	Profiling::State profiling_state;

	if (shader_regex_groups.empty())
		return;

	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::start(&profiling_state);
	if (mSetVertexShader) {
		ID3D11VertexShader* pPatchedVS = DeferredShaderReplacementAsync<ID3D11VertexShader, HackerVertexShader,
			&ID3D11Device::CreateVertexShader,
			&ID3D11DeviceContext::VSSetShaderResources>
			(mSetVertexShader, &defer_BindStereoVertex, &G->vs_regex_in_process, &G->GP.GPVSShaderCache);
		if (pPatchedVS) {
			if (!mSetVertexShader->mHudShader && !mSetVertexShader->mAutoScissorShader && mSetVertexShader->mVPosReg < 0) {
				DeferredShaderReplacementSetVS(pPatchedVS);
				mSetRealShaderVS = pPatchedVS;
			}
		}
		else if (mSetVertexShader->mShaderFix && mSetVertexShader->replacement) {
			if (defer_BindStereoVertex) {
				defer_BindStereoVertex = false;
				mSetVertexShader->BindStereoResourcesForShaderFix(mActualOrigContext1);
			}
		}
	}
	if (mSetPixelShader) {
		ID3D11PixelShader* pPatchedPS = DeferredShaderReplacementAsync<ID3D11PixelShader, HackerPixelShader,
			&ID3D11Device::CreatePixelShader,
			&ID3D11DeviceContext::PSSetShaderResources>
			(mSetPixelShader, &defer_BindStereoPixel, &G->ps_regex_in_process, &G->GP.GPPSShaderCache);
		if (pPatchedPS) {
			//mSetPixelShader->mShaderFix = true;
			DeferredShaderReplacementSetPS(pPatchedPS);
			mSetRealShaderPS = pPatchedPS;
		}
	}
	if (mSetGeometryShader) {
		ID3D11GeometryShader* pPatchedGS = DeferredShaderReplacementAsync<ID3D11GeometryShader, HackerGeometryShader,
			&ID3D11Device::CreateGeometryShader,
			&ID3D11DeviceContext::GSSetShaderResources>
			(mSetGeometryShader, &defer_BindStereoGeometry, &G->gs_regex_in_process, &G->GP.GPGSShaderCache);
		if (pPatchedGS) {
			//mSetGeometryShader->mShaderFix = true;
			DeferredShaderReplacementSetGS(pPatchedGS);
			mSetRealShaderGS = pPatchedGS;
		}
	}
	if (mSetHullShader) {
		ID3D11HullShader* pPatchedHS = DeferredShaderReplacementAsync<ID3D11HullShader, HackerHullShader,
			&ID3D11Device::CreateHullShader,
			&ID3D11DeviceContext::HSSetShaderResources>
			(mSetHullShader, &defer_BindStereoHull, &G->hs_regex_in_process, &G->GP.GPHSShaderCache);
		if (pPatchedHS) {
			//mSetHullShader->mShaderFix = true;
			DeferredShaderReplacementSetHS(pPatchedHS);
			mSetRealShaderHS = pPatchedHS;
		}
	}
	if (mSetDomainShader) {
		ID3D11DomainShader* pPatchedDS = DeferredShaderReplacementAsync<ID3D11DomainShader, HackerDomainShader,
			&ID3D11Device::CreateDomainShader,
			&ID3D11DeviceContext::DSSetShaderResources>
			(mSetDomainShader, &defer_BindStereoDomain, &G->ds_regex_in_process, &G->GP.GPDSShaderCache);
		if (pPatchedDS) {
			if (mSetDomainShader->mVPosReg < 0) {
				DeferredShaderReplacementSetDS(pPatchedDS);
				mSetRealShaderDS = pPatchedDS;
			}
		}
		else if (mSetDomainShader->mShaderFix && mSetDomainShader->replacement) {
			if (defer_BindStereoDomain) {
				defer_BindStereoDomain = false;
				mSetDomainShader->BindStereoResourcesForShaderFix(mActualOrigContext1);
			}
		}
	}

	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::end(&profiling_state, &Profiling::shaderregex_overhead);
}
void HackerContextDirectMode::DeferredShaderReplacementBeforeDispatch()
{
	if (shader_regex_groups.empty())
		return;

	if (!mSetComputeShader)
		return;
	ID3D11ComputeShader* patchedShader = ShaderReplacementRegEx<ID3D11ComputeShader, HackerComputeShader, &ID3D11Device::CreateComputeShader>(mSetComputeShader, &G->GP.GPCSShaderCache);
	if (patchedShader)
	{
		//mSetComputeShader->mShaderFix = true;
		if (defer_BindStereoCompute) {
			defer_BindStereoCompute = false;
			mSetComputeShader->BindStereoResourcesForShaderFix(mActualOrigContext1);
		}
		DeferredShaderReplacementSetCS(patchedShader);
	}
}
void HackerContextDirectMode::DeferredShaderReplacementBeforeDispatchAsync()
{
	if (shader_regex_groups.empty())
		return;

	if (!mSetComputeShader)
		return;
	ID3D11ComputeShader* patchedShader = ShaderReplacementRegExAsync<ID3D11ComputeShader, HackerComputeShader, &ID3D11Device::CreateComputeShader>(mSetComputeShader, &G->cs_regex_in_process, &G->GP.GPCSShaderCache);
	if (patchedShader)
	{
		//mSetComputeShader->mShaderFix = true;
		if (defer_BindStereoCompute) {
			defer_BindStereoCompute = false;
			mSetComputeShader->BindStereoResourcesForShaderFix(mActualOrigContext1);
		}
		DeferredShaderReplacementSetCS(patchedShader);
	}
}
void HackerContextDirectMode::Bind3DMigotoResources()
{
	BindStereoResourcesDM<&ID3D11DeviceContext::VSSetShaderResources>();
	BindStereoResourcesDM<&ID3D11DeviceContext::HSSetShaderResources>();
	BindStereoResourcesDM<&ID3D11DeviceContext::DSSetShaderResources>();
	BindStereoResourcesDM<&ID3D11DeviceContext::GSSetShaderResources>();
	BindStereoResourcesDM<&ID3D11DeviceContext::PSSetShaderResources>();
	BindStereoResourcesDM<&ID3D11DeviceContext::CSSetShaderResources>();
	mContextProxy->Bind3DMigotoResources();
}
//template<class ID3D11Shader, class HackerShader, void(__stdcall ID3D11DeviceContext::* OrigGetShader)(ID3D11Shader** ppShader, ID3D11ClassInstance** ppClassInstances, UINT* pNumClassInstances)>
//void HackerContextDirectMode::GetRasterShader(ID3D11Shader** ppShader, ID3D11ClassInstance** ppClassInstances,
//	UINT* pNumClassInstances, HackerShader* pHackerShader, std::vector<ID3D11ClassInstance*>* pSetClassInstances, UINT NumInstances)
//{
//	if (pHackerShader && !pHackerShader->mShaderFix && (pHackerShader->mScissorRectShaderPermitted || pHackerShader->mVPosReg >= 0))
//		GetShader<ID3D11Shader, HackerShader, OrigGetShader>(ppShader, ppClassInstances, pNumClassInstances, pHackerShader, pSetClassInstances, NumInstances);
//	else
//		GetShader<ID3D11Shader, HackerShader, OrigGetShader>(ppShader, ppClassInstances, pNumClassInstances, pHackerShader);
//}
//template<class ID3D11Shader, class HackerShader, void(__stdcall ID3D11DeviceContext::* OrigGetShader)(ID3D11Shader** ppPixelShader, ID3D11ClassInstance** ppClassInstances, UINT* pNumClassInstances)>
//void HackerContextDirectMode::GetShader(ID3D11Shader** ppShader, ID3D11ClassInstance** ppClassInstances,
//	UINT* pNumClassInstances, HackerShader* pHackerShader, std::vector<ID3D11ClassInstance*>* pSetClassInstances, UINT NumInstances)
//{
//	if (pHackerShader->mScissorRectPermited)
//	{
//		if (ppShader) {
//			*ppShader = reinterpret_cast<ID3D11Shader*>(pHackerShader);
//			if (pHackerShader)
//				pHackerShader->mOrigShader->AddRef();
//		}
//		if (pNumClassInstances && ppClassInstances)
//		{
//			*pNumClassInstances = NumInstances;
//			for (UINT i = 0; i < NumInstances; i++)
//			{
//				ID3D11ClassInstance* pInst = (*pSetClassInstances)[i];
//				ppClassInstances[i] = pInst;
//				if (pInst)
//					pInst->AddRef();
//			}
//		}
//	}
//	else {
//		ID3D11Shader* pShader;
//		(mActualOrigContext1->*OrigGetShader)(&pShader, ppClassInstances, pNumClassInstances);
//		if (pHackerShader) {
//			if (pShader != pHackerShader->mOrigShader)
//			{
//				pHackerShader->mOrigShader->AddRef();
//				pShader->Release();
//
//			}
//		}
//		if (ppShader)
//			*ppShader = reinterpret_cast<ID3D11Shader*>(pHackerShader);
//	}
//}
//template<class ID3D11Shader, class HackerShader, void(__stdcall ID3D11DeviceContext::* OrigGetShader)(ID3D11Shader** ppPixelShader, ID3D11ClassInstance** ppClassInstances, UINT* pNumClassInstances)>
//void HackerContextDirectMode::GetShader(ID3D11Shader** ppShader, ID3D11ClassInstance** ppClassInstances,
//	UINT* pNumClassInstances, HackerShader* pHackerShader)
//{
//		ID3D11Shader* pShader;
//		(mActualOrigContext1->*OrigGetShader)(&pShader, ppClassInstances, pNumClassInstances);
//		if (pHackerShader) {
//			if (pShader != pHackerShader->mOrigShader)
//			{
//				pHackerShader->mOrigShader->AddRef();
//				pShader->Release();
//
//			}
//		}
//		if (ppShader)
//			*ppShader = reinterpret_cast<ID3D11Shader*>(pHackerShader);
//}
template <class ID3D11Shader, class HackerShader,
	//void(__stdcall ID3D11DeviceContext::*GetShaderVS2013BUGWORKAROUND)(ID3D11Shader**, ID3D11ClassInstance**, UINT*),
	//void(__stdcall ID3D11DeviceContext::*SetShaderVS2013BUGWORKAROUND)(ID3D11Shader*, ID3D11ClassInstance*const*, UINT),
	HRESULT(__stdcall ID3D11Device::* CreateShader)(THIS_
		__in const void* pShaderBytecode,
		__in SIZE_T BytecodeLength,
		__in_opt ID3D11ClassLinkage* pClassLinkage,
		__out_opt ID3D11Shader** ppShader),
	void(__stdcall ID3D11DeviceContext::* OrigSetShaderResources)(UINT StartSlot,
		UINT NumViews,
		ID3D11ShaderResourceView* const* ppShaderResourceViews)
>
ID3D11Shader* HackerContextDirectMode::DeferredShaderReplacement(HackerShader* shader, bool* pDefer_BindStereo, Geo11GPShaderCaches* pShaderCache)
{
	ID3D11Shader* patchedShader = ShaderReplacementRegEx<ID3D11Shader, HackerShader, CreateShader>(shader, pShaderCache);
	if (patchedShader)
	{
		shader->mScissorRectShaderPermitted = false;
		if (*pDefer_BindStereo) {
			*pDefer_BindStereo = false;
			shader->BindStereoResourcesForShaderFix(mActualOrigContext1);
		}
	}
	return patchedShader;
}
template<class ID3D11Shader, class HackerShader, HRESULT(__stdcall ID3D11Device::* CreateShader)(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11Shader** ppShader), void(__stdcall ID3D11DeviceContext::* OrigSetShaderResources)(UINT StartSlot, UINT NumViews, ID3D11ShaderResourceView* const* ppShaderResourceViews)>
ID3D11Shader* HackerContextDirectMode::DeferredShaderReplacementAsync(HackerShader* shader, bool* pDefer_BindStereo, std::vector<UINT64>* pInProcess,  Geo11GPShaderCaches* pShaderCache)
{
	ID3D11Shader* patchedShader = ShaderReplacementRegExAsync<ID3D11Shader, HackerShader, CreateShader>(shader, pInProcess,  pShaderCache);
	if (patchedShader)
	{
		shader->mScissorRectShaderPermitted = false;
		if (*pDefer_BindStereo) {
			*pDefer_BindStereo = false;
			shader->BindStereoResourcesForShaderFix(mActualOrigContext1);
		}
	}
	return patchedShader;
}
template<class ID3D11Shader, class HackerShader, HRESULT(__stdcall ID3D11Device::* CreateShader)(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11Shader** ppShader)>
ID3D11Shader* HackerContextDirectMode::ShaderReplacementRegEx(HackerShader* shader, Geo11GPShaderCaches *pShaderCache)
{
	//	ID3D11Shader *orig_shader = NULL, *patched_shader = NULL;
	ID3D11Shader* patched_shader = NULL;
	//ID3D11ClassInstance *class_instances[256];
	////ShaderReloadMap::iterator orig_info_i;
	////OriginalShaderInfo *orig_info = NULL;
	//UINT num_instances = 0;
	string asm_text;
	bool patch_regex = false;
	HRESULT hr;
	//unsigned i;
	wstring tagline(L"//");
	vector<::byte> patched_bytecode;
	vector<char> asm_vector;
	bool all_dm = true;

	EnterCriticalSectionPretty(&G->shader_regex_cs);

	//// Faster than catching an out_of_range exception from .at():
	//orig_info_i = lookup_reloaded_shader(shader);
	//if (orig_info_i == G->mReloadedShaders.end())
	//	goto out_drop;
	//orig_info = &orig_info_i->second;
	ShaderByteCode bytecodeOut;

	if (!shader->deferred_replacement_candidate || shader->deferred_replacement_processed)
		goto out_drop;

	// Remember that we have analysed this one so we don't check it again
	// (until config reload) regardless of whether we patch it or not:
	shader->deferred_replacement_processed = true;

	const void* bytecode = nullptr;
	SIZE_T bytecode_size = 0;


	switch (load_shader_regex_cache(shader, shader->mShaderType.c_str(), &patched_bytecode, &tagline, &shader->mShaderRegexReloadPending, G->SHADER_CACHE_PATH_DM, pShaderCache)) {
	case ShaderRegexCache::NO_MATCH:
		LogInfo("%S %016I64x has cached ShaderRegex miss\n", shader->mShaderType.c_str(), shader->mHash);
		goto out_drop;
	case ShaderRegexCache::MATCH:
		LogInfo("Loaded %S %016I64x command list from ShaderRegex cache\n", shader->mShaderType.c_str(), shader->mHash);
		goto out_drop;
	case ShaderRegexCache::PATCH:
		LogInfo("Loaded %S %016I64x bytecode from ShaderRegex cache\n", shader->mShaderType.c_str(), shader->mHash);
		if (shader->mShaderRegexReloadPending)
			goto out_drop;
		bytecode = patched_bytecode.data();
		bytecode_size = patched_bytecode.size();
		shader->mContains2DUAV = false;
		shader->mBoundTextures.clear();
		shader->mUAVs.clear();
		DMShaderReflection(patched_bytecode.data(), patched_bytecode.size(), &shader->mBoundTextures, &shader->mUAVs, &shader->mContains2DUAV, G->StereoParamsReg, G->IniParamsReg);
		if (shader->mContains2DUAV)
		{
			SIZE_T bytecodeSize;
			if (shader->PostShaderRegexDMPatching(true, &patched_bytecode, &bytecodeOut, &bytecodeSize))
			{
				bytecode = bytecodeOut.data();
				bytecode_size = bytecodeSize;
				if (G->GP.GP)
					save_shader_regex_cache_bin(shader->mHash, shader->mShaderType.c_str(), bytecode, bytecode_size, pShaderCache);
				else
					save_shader_regex_cache_bin(shader->mHash, shader->mShaderType.c_str(), bytecode, bytecode_size, G->SHADER_CACHE_PATH_DM);
			}
		}
		break;
	case ShaderRegexCache::NO_CACHE:
		LogInfo("Performing deferred shader analysis on %S %016I64x...\n", shader->mShaderType.c_str(), shader->mHash);

		ID3DBlob* byteCode = nullptr;
		if (shader->dm_pre_patched_bytecode)
			byteCode = shader->dm_pre_patched_bytecode;
		else
			byteCode = shader->byteCode;

		asm_text = BinaryToAsmText(byteCode->GetBufferPointer(),
			byteCode->GetBufferSize(),
			G->patch_cb_offsets,
			G->disassemble_undecipherable_custom_data);
		if (asm_text.empty())
			goto out_drop;

		try {
			patch_regex = apply_shader_regex_groups(&asm_text, shader->mShaderType.c_str(), &shader->shaderModel, shader, &tagline, G->SHADER_CACHE_PATH_DM, pShaderCache, &all_dm);
		}
		catch (...) {
			LogInfo("    *** Exception while patching shader\n");
			goto out_drop;
		}

		if (!patch_regex) {
			LogInfo("Patch did not apply\n");
			goto out_drop;
		}
		LogInfo("Patch applied\n");
		// No longer logging this since we can output to ShaderFixes
		// via hunting if marking_actions = regex, or it could be
		// disassembled from the regex cache with cmd_Decompiler
		// LogInfo("Patched Shader:\n%s\n", asm_text.c_str());

		asm_vector.assign(asm_text.begin(), asm_text.end());

		try {
			vector<AssemblerParseError> parse_errors;
			hr = AssembleFluganWithSignatureParsing(&asm_vector, &patched_bytecode, &parse_errors);
			if (FAILED(hr)) {
				LogInfo("    *** Assembling patched shader failed\n");
				goto out_drop;
			}
			// Parse errors are currently being treated as non-fatal on
			// creation time replacement and ShaderRegex for backwards
			// compatibility (live shader reload is fatal).
			for (auto& parse_error : parse_errors)
				LogOverlay(LOG_NOTICE, "%016I64x-%S %S: %s\n",
					shader->mHash, shader->mShaderType.c_str(), tagline.c_str(), parse_error.what());
		}
		catch (const exception& e) {
			LogOverlay(LOG_WARNING, "Error assembling ShaderRegex patched %016I64x-%S\n%S\n%s\n",
				shader->mHash, shader->mShaderType.c_str(), tagline.c_str(), e.what());
			goto out_drop;
		}
		shader->mContains2DUAV = false;
		shader->mBoundTextures.clear();
		shader->mUAVs.clear();
		DMShaderReflection(patched_bytecode.data(), patched_bytecode.size(), &shader->mBoundTextures, &shader->mUAVs, &shader->mContains2DUAV, G->StereoParamsReg, G->IniParamsReg);

		bytecode = patched_bytecode.data();
		bytecode_size = patched_bytecode.size();
		SIZE_T bytecodeSize;
		if (shader->PostShaderRegexDMPatching(all_dm, &patched_bytecode, &bytecodeOut, &bytecodeSize))
		{
			bytecode = bytecodeOut.data();
			bytecode_size = bytecodeSize;
		}
		if (G->GP.GP)
			save_shader_regex_cache_bin(shader->mHash, shader->mShaderType.c_str(), bytecode, bytecode_size, pShaderCache);
		else
			save_shader_regex_cache_bin(shader->mHash, shader->mShaderType.c_str(), bytecode, bytecode_size, G->SHADER_CACHE_PATH_DM);
	}

	hr = (mHackerDeviceDM->GetPassThroughOrigDevice1()->*CreateShader)(bytecode, bytecode_size,
		shader->linkage, &patched_shader);
	if (FAILED(hr)) {
		LogInfo("    *** Creating replacement shader failed\n");
		goto out_drop;
	}
	shader->mShaderFix = true;
	//if (!shader->mNonFixedShader)
	//	shader->mNonFixedShader = shader->mOrigShader;
	//	shader->mScissorRectShaderPermitted = false;
	// Update replacement map so we don't have to repeat this process.
	// Not updating the bytecode in the replaced shader map - we do that
	// elsewhere, but I think that is a bug. Need to untangle that first.
	if (shader->replacement)
		shader->replacement->Release();
	else
		mHackerDeviceDM->migotoResourceCount++;
	shader->replacement = patched_shader;
	shader->infoText = tagline;

	// Now that we've finished updating our data structures we can drop the
	// critical section before calling into DirectX to bind the replacement
	// shader. This was necessary to avoid a deadlock with the resource
	// release tracker, but that now uses a different lock.
	if (shader->mShaderRegexReloadPending)
		shader->mShaderRegexReloadPending = false;
	LeaveCriticalSection(&G->shader_regex_cs);

	return patched_shader;

out_drop:
	if (shader->mShaderRegexReloadPending)
		shader->mShaderRegexReloadPending = false;
	LeaveCriticalSection(&G->shader_regex_cs);
	return nullptr;
}
template<class ID3D11Shader, class HackerShader, HRESULT(__stdcall ID3D11Device::* CreateShader)(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11Shader** ppShader)>
ID3D11Shader* HackerContextDirectMode::ShaderReplacementRegExAsync(HackerShader* shader, std::vector<UINT64>* pInProcess,  Geo11GPShaderCaches* pShaderCache)
{
	ID3D11Shader* patched_shader = NULL;
	string asm_text;
	bool patch_regex = false;
	HRESULT hr;
	wstring tagline(L"//");
	vector<::byte> patched_bytecode;
	vector<char> asm_vector;
	bool all_dm = true;

	EnterCriticalSectionPretty(&G->shader_regex_cs);

	//// Faster than catching an out_of_range exception from .at():
	//orig_info_i = lookup_reloaded_shader(shader);
	//if (orig_info_i == G->mReloadedShaders.end())
	//	goto out_drop;
	//orig_info = &orig_info_i->second;
	ShaderByteCode bytecodeOut;

	if (!shader->deferred_replacement_candidate || shader->deferred_replacement_processed)
		goto out_drop;

	if (!shader->mShaderRegexReloadPending && std::find(pInProcess->begin(), pInProcess->end(), shader->mHash) != pInProcess->end())
	{
		shader->deferred_replacement_async_posted = true;
		goto out_drop;
	}

	// Remember that we have analysed this one so we don't check it again
	// (until config reload) regardless of whether we patch it or not:
	//shader->deferred_replacement_processed = true;

	const void* bytecode = nullptr;
	SIZE_T bytecode_size = 0;


	switch (load_shader_regex_cache(shader, shader->mShaderType.c_str(), &patched_bytecode, &tagline, &shader->mShaderRegexReloadPending, G->SHADER_CACHE_PATH_DM, pShaderCache)) {
	case ShaderRegexCache::NO_MATCH:
		LogInfo("%S %016I64x has cached ShaderRegex miss\n", shader->mShaderType.c_str(), shader->mHash);
		shader->deferred_replacement_processed = true;
		if (shader->mShaderRegexReloadPending && shader->mShaderFix)
			shader->RevertShader(mHackerDeviceDM);
		goto out_drop;
	case ShaderRegexCache::MATCH:
		LogInfo("Loaded %S %016I64x command list from ShaderRegex cache\n", shader->mShaderType.c_str(), shader->mHash);
		shader->deferred_replacement_processed = true;
		if (shader->mShaderRegexReloadPending && shader->mShaderFix)
			shader->RevertShader(mHackerDeviceDM);
		goto out_drop;
	case ShaderRegexCache::PATCH:
		LogInfo("Loaded %S %016I64x bytecode from ShaderRegex cache\n", shader->mShaderType.c_str(), shader->mHash);
		shader->deferred_replacement_processed = true;
		if (shader->mShaderRegexReloadPending)
			goto out_drop;
		bytecode = patched_bytecode.data();
		bytecode_size = patched_bytecode.size();
		shader->mBoundTexturesOrig = shader->mBoundTextures;
		shader->mContains2DUAV = false;
		shader->mBoundTextures.clear();
		shader->mUAVs.clear();
		DMShaderReflection(patched_bytecode.data(), patched_bytecode.size(), &shader->mBoundTextures, &shader->mUAVs, &shader->mContains2DUAV, G->StereoParamsReg, G->IniParamsReg);
		if (shader->mContains2DUAV)
		{
			SIZE_T bytecodeSize;
			if (shader->PostShaderRegexDMPatching(true, &patched_bytecode, &bytecodeOut, &bytecodeSize))
			{
				bytecode = bytecodeOut.data();
				bytecode_size = bytecodeSize;
				if (G->GP.GP)
					save_shader_regex_cache_bin(shader->mHash, shader->mShaderType.c_str(), bytecode, bytecode_size, pShaderCache);
				else
					save_shader_regex_cache_bin(shader->mHash, shader->mShaderType.c_str(), bytecode, bytecode_size, G->SHADER_CACHE_PATH_DM);
			}
		}
		break;
	case ShaderRegexCache::NO_CACHE:
		if (shader->mShaderRegexReloadPending)
		{
			if (shader->mShaderFix)
				shader->RevertShader(mHackerDeviceDM);
			shader->mShaderRegexReloadPending = false;
			if (std::find(pInProcess->begin(), pInProcess->end(), shader->mHash) != pInProcess->end())
			{
				shader->deferred_replacement_async_posted = true;
				goto out_drop;
			}
		}
		if (shader->deferred_replacement_async_posted)
		{
			LogInfo("Regex async no cache for %S %016I64x...\n", shader->mShaderType.c_str(), shader->mHash);
			shader->deferred_replacement_processed = true;
			goto out_drop;
		}
		LogInfo("Performing deferred shader analysis on %S %016I64x...\n", shader->mShaderType.c_str(), shader->mHash);
		pInProcess->emplace_back(shader->mHash);
		std::unique_lock<std::mutex> regex_lck(G->posted_async_regex_mutex);
		G->posted_async_regex++;
		regex_lck.unlock();
		boost::asio::post(*(get_regex_async_pool()), [shader, pInProcess,  this, pShaderCache]()
		{
				bool patch_regex = false;
				HRESULT hr;
				wstring tagline(L"//");
				bool all_dm = true;
				string shader_model = "bin";
				vector<char> asm_vector;
				vector<::byte> patched_bytecode;
				ShaderByteCode bytecodeOut;
				std::vector<UINT64>::iterator it;
				SIZE_T bytecode_size = 0;
				const void* bytecode = nullptr;
				ID3DBlob* byteCodeBlob = nullptr;
				if (shader->dm_pre_patched_bytecode)
					byteCodeBlob = shader->dm_pre_patched_bytecode;
				else
					byteCodeBlob = shader->byteCode;

				string asm_text = BinaryToAsmText(byteCodeBlob->GetBufferPointer(),
					byteCodeBlob->GetBufferSize(),
					G->patch_cb_offsets,
					G->disassemble_undecipherable_custom_data);
				if (asm_text.empty())
					goto out_drop;

				bool error = false;

				try {
					patch_regex = apply_shader_regex_groups(&asm_text, shader->mShaderType.c_str(), &shader_model, shader->mHash, nullptr, &tagline, G->SHADER_CACHE_PATH_DM, pShaderCache, &all_dm);
				}
				catch (...) {
					LogInfo("    *** Exception while patching shader\n");
					error = true;
					goto out_drop;
				}

				if (!patch_regex) {
					LogInfo("Patch did not apply\n");
					goto out_drop;
				}
				LogInfo("Patch applied\n");
				// No longer logging this since we can output to ShaderFixes
				// via hunting if marking_actions = regex, or it could be
				// disassembled from the regex cache with cmd_Decompiler
				// LogInfo("Patched Shader:\n%s\n", asm_text.c_str());

				asm_vector.assign(asm_text.begin(), asm_text.end());

				try {
					vector<AssemblerParseError> parse_errors;
					hr = AssembleFluganWithSignatureParsing(&asm_vector, &patched_bytecode, &parse_errors);
					if (FAILED(hr)) {
						LogInfo("    *** Assembling patched shader failed\n");
						error = true;
						goto out_drop;
					}
					// Parse errors are currently being treated as non-fatal on
					// creation time replacement and ShaderRegex for backwards
					// compatibility (live shader reload is fatal).
					for (auto& parse_error : parse_errors) {
						error = true;
						LogOverlay(LOG_NOTICE, "%016I64x-%S %S: %s\n",
							shader->mHash, shader->mShaderType.c_str(), tagline.c_str(), parse_error.what());
					}
				}
				catch (const exception& e) {
					error = true;
					LogOverlay(LOG_WARNING, "Error assembling ShaderRegex patched %016I64x-%S\n%S\n%s\n",
						shader->mHash, shader->mShaderType.c_str(), tagline.c_str(), e.what());
					goto out_drop;
				}
				shader->mContains2DUAV = false;
				DMShaderReflection(patched_bytecode.data(), patched_bytecode.size(), nullptr, nullptr, &shader->mContains2DUAV, G->StereoParamsReg, G->IniParamsReg);
				bytecode = patched_bytecode.data();
				bytecode_size = patched_bytecode.size();
				SIZE_T bytecodeSize;
				if (shader->PostShaderRegexDMPatching(all_dm, &patched_bytecode, &bytecodeOut, &bytecodeSize))
				{
					bytecode = bytecodeOut.data();
					bytecode_size = bytecodeSize;
				}
				if (G->GP.GP)
					save_shader_regex_cache_bin(shader->mHash, shader->mShaderType.c_str(), bytecode, bytecode_size, pShaderCache);
				else
					save_shader_regex_cache_bin(shader->mHash, shader->mShaderType.c_str(), bytecode, bytecode_size, G->SHADER_CACHE_PATH_DM);
			out_drop:
				if (error)
				{
					wchar_t fileName[MAX_PATH];
					swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_ShaderRegex.txt", shader->mHash, shader->mShaderType.c_str());
					mHackerDeviceDM->DMWritePatchFailure(&asm_text, fileName);
				}
				EnterCriticalSectionPretty(&G->shader_regex_cs);
				shader->deferred_replacement_async_posted = true;
				it = std::find(pInProcess->begin(), pInProcess->end(), shader->mHash);
				if (it != pInProcess->end())
					pInProcess->erase(it);
				LeaveCriticalSection(&G->shader_regex_cs);
				std::unique_lock<std::mutex> regex_lck(G->posted_async_regex_mutex);
				G->posted_async_regex--;
				regex_lck.unlock();
				if (G->posted_async_regex == 0)
					G->posted_async_regex_cv.notify_all();
		});
		goto out_drop;
	}

	hr = (mHackerDeviceDM->GetPassThroughOrigDevice1()->*CreateShader)(bytecode, bytecode_size,
		shader->linkage, &patched_shader);
	if (FAILED(hr)) {
		LogInfo("    *** Creating replacement shader failed\n");
		ID3DBlob* pBlobOrig;
		D3DCreateBlob(bytecode_size, &pBlobOrig);
		std::memcpy(pBlobOrig->GetBufferPointer(), bytecode, pBlobOrig->GetBufferSize());
		wchar_t origFileName[MAX_PATH];
		swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_ShaderRegex.txt", shader->mHash, shader->mShaderType.c_str());
		mHackerDeviceDM->DMWritePatchFailure(pBlobOrig, origFileName);
		goto out_drop;
	}
	shader->mShaderFix = true;
	//if (!shader->mNonFixedShader)
	//	shader->mNonFixedShader = shader->mOrigShader;
	//	shader->mScissorRectShaderPermitted = false;
	// Update replacement map so we don't have to repeat this process.
	// Not updating the bytecode in the replaced shader map - we do that
	// elsewhere, but I think that is a bug. Need to untangle that first.
	if (shader->replacement)
		shader->replacement->Release();
	else
		mHackerDeviceDM->migotoResourceCount++;
	shader->replacement = patched_shader;
	shader->infoText = tagline;

	// Now that we've finished updating our data structures we can drop the
	// critical section before calling into DirectX to bind the replacement
	// shader. This was necessary to avoid a deadlock with the resource
	// release tracker, but that now uses a different lock.
	if (shader->mShaderRegexReloadPending)
		shader->mShaderRegexReloadPending = false;
	LeaveCriticalSection(&G->shader_regex_cs);

	return patched_shader;

out_drop:
	if (shader->mShaderRegexReloadPending)
		shader->mShaderRegexReloadPending = false;
	LeaveCriticalSection(&G->shader_regex_cs);
	return nullptr;
}
void HackerContextDirectMode::StateCleared()
{
	StateClearedCommon();
	draw_eye = Eye::Left;
	dispatch_eye = Eye::Left;
		
}
void HackerContextDirectMode::StateClearedCommon()
{
	HackerContext::StateCleared();
	//depth_desc = D3D11_DEPTH_STENCIL_DESC();
	depth_enabled = TRUE;
	depth_write_mask = D3D11_DEPTH_WRITE_MASK_ALL;
	depth_func = D3D11_COMPARISON_LESS;
	defer_BindPerContextBufferVS = true;
	defer_BindPerContextBufferGS = true;
	defer_BindPerContextBufferHS = true;
	defer_BindPerContextBufferDS = true;
	mScissorEnabled = false;
	if (mSetDepthStencilView) {
		mSetDepthStencilView->Release();
		mSetDepthStencilView = nullptr;
	}
	if (mHackerRasterizerState)
	{
		mHackerRasterizerState->Release();
		mHackerRasterizerState = nullptr;
	}

	vsBoundPerEyeBuffer = nullptr;
	psBoundPerEyeBuffer = nullptr;
	gsBoundPerEyeBuffer = nullptr;
	hsBoundPerEyeBuffer = nullptr;
	dsBoundPerEyeBuffer = nullptr;
	csBoundPerEyeBuffer = nullptr;

	mSetRealShaderVS = nullptr;
	mSetRealShaderPS = nullptr;
	mSetRealShaderDS = nullptr;
	mSetRealShaderHS = nullptr;
	mSetRealShaderGS = nullptr;

	transform_applied = false;
	//stereo_render_target_duplication = false;

	std::pair<HackerShaderResourceView*, Eye>* pSRV = nullptr;
	for (UINT i = 0; i < D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT; i++) {
		pSRV = &vs_shader_resources[i];
		if (pSRV->first)
		{
			pSRV->first->Release();
			pSRV->first = nullptr;
		}
		pSRV = &ps_shader_resources[i];
		if (pSRV->first)
		{
			pSRV->first->Release();
			pSRV->first = nullptr;
		}
		pSRV = &ds_shader_resources[i];
		if (pSRV->first)
		{
			pSRV->first->Release();
			pSRV->first = nullptr;
		}
		pSRV = &hs_shader_resources[i];
		if (pSRV->first)
		{
			pSRV->first->Release();
			pSRV->first = nullptr;
		}
		pSRV = &gs_shader_resources[i];
		if (pSRV->first)
		{
			pSRV->first->Release();
			pSRV->first = nullptr;
		}
		pSRV = &cs_shader_resources[i];
		if (pSRV->first)
		{
			pSRV->first->Release();
			pSRV->first = nullptr;
		}
	}

	SetUAV* pUAV = nullptr;
	for (UINT i = 0; i < UAVSlotCount; i++) {
		pUAV = &cs_unordered_access_views[i];
		if (pUAV->pHackerUAV)
		{
			pUAV->pHackerUAV->Release();
			pUAV->pHackerUAV = nullptr;
			//pUAV->UAVInitialCount = -1;
		}
	}
	HackerRenderTargetView** pExistingRTV = nullptr;
	for (UINT i = 0; i < num_rtvs; i++)
	{
		pExistingRTV = &render_targets[i];
		if ((*pExistingRTV))
		{
			(*pExistingRTV)->Release();
			(*pExistingRTV) = nullptr;
		}
	}
	HackerUnorderedAccessView** pExistingUAV = nullptr;
	for (UINT i = 0; i < num_uavs; i++)
	{
		pExistingUAV = &unordered_access_views[i];
		if ((*pExistingUAV))
		{
			(*pExistingUAV)->Release();
			(*pExistingUAV) = nullptr;
		}
	}
	num_rtvs = 0;
	num_uavs = 0;

	stereo_rt_bound = false;
	stereo_uav_bound = false;
	mono_rtvs_bound = 0;
	mono_uavs_bound = 0;
}
void HackerContextDirectMode::InitIniParams()
{
	InitIniParamsDM();
}
void HackerContextDirectMode::SetConvergence(float conv)
{
	if (G->dm_auto_convergence > 0)
		return;
	if (mHackerDeviceDM->GetHackerContext() == this)
	{
		G->dm_actual_convergence = conv;
		if (G->gDirectMode == DirectMode::Spatial_Labs) {
			float delta = (G->osd_popout - G->osd_popout_base);
			G->dm_actual_convergence = conv * (delta == 0.0f ? 1.0f : (pow((delta > 0 ? G->popout_conv_step_up_multi : G->popout_conv_step_down_multi), abs(delta))));
		}
		//immediate context
		G->dm_convergence = conv;
		mHackerDeviceDM->mDMMappedConvergence = G->dm_actual_convergence;
		mHackerDeviceDM->mono_cb_dirty = true;
		if (G->dm_auto_convergence_uav_buffer_updates && (G->dm_auto_convergence > 0 || G->dm_nearest_w)) {
			if (mHackerDeviceDM->lastUpdatedBuf == mHackerDeviceDM->buffers_staging)
				mActualOrigContext1->CopyResource(mHackerDeviceDM->auto_convergence_uav_buf, mHackerDeviceDM->buffers_staging);
			UpdateConvergenceShader(G->dm_actual_convergence);
			mHackerDeviceDM->lastUpdatedBuf = mHackerDeviceDM->auto_convergence_uav_buf;
		}
		else {
			mHackerDeviceDM->lastUpdatedBuf = mHackerDeviceDM->buffers_staging;
			
			float hud_offset = max(min((G->dm_final_separation * (mHackerDeviceDM->nearest_w - G->dm_actual_convergence) / mHackerDeviceDM->nearest_w), G->dm_auto_hud_offset_max), G->dm_auto_hud_offset_min);

			mHackerDeviceDM->leftData.separation = -G->dm_final_separation;
			mHackerDeviceDM->leftData.convergence = G->dm_actual_convergence;
			mHackerDeviceDM->leftData.hud_offset = -hud_offset;
			mHackerDeviceDM->leftData.rawSeparation = -G->dm_actual_separation * 0.01;

			mHackerDeviceDM->rightData.separation = G->dm_final_separation;
			mHackerDeviceDM->rightData.convergence = G->dm_actual_convergence;
			mHackerDeviceDM->rightData.hud_offset = hud_offset;
			mHackerDeviceDM->rightData.rawSeparation = G->dm_actual_separation * 0.01;

			mHackerDeviceDM->leftMonoData.separation = -G->dm_final_separation;
			mHackerDeviceDM->leftMonoData.convergence = G->dm_actual_convergence;
			mHackerDeviceDM->leftMonoData.hud_offset = -hud_offset;
			mHackerDeviceDM->leftMonoData.rawSeparation = -G->dm_actual_separation * 0.01;

			mHackerDeviceDM->rightMonoData.separation = G->dm_final_separation;
			mHackerDeviceDM->rightMonoData.convergence = G->dm_actual_convergence;
			mHackerDeviceDM->rightMonoData.hud_offset = hud_offset;
			mHackerDeviceDM->rightMonoData.rawSeparation = G->dm_actual_separation * 0.01;

			stereoParams stagingData[4] = { mHackerDeviceDM->leftData, mHackerDeviceDM->rightData, mHackerDeviceDM->leftMonoData, mHackerDeviceDM->rightMonoData };
			D3D11_MAPPED_SUBRESOURCE mapping;
			mActualOrigContext1->Map(mHackerDeviceDM->buffers_staging, 0, D3D11_MAP_WRITE, 0, &mapping);
			memcpy(mapping.pData, &stagingData, (sizeof(stereoParams) * 4));
			mActualOrigContext1->Unmap(mHackerDeviceDM->buffers_staging, 0);
			D3D11_BOX src;
			src.left = 0;
			src.right = sizeof(stereoParams);
			src.top = 0;
			src.bottom = 1;
			src.front = 0;
			src.back = 1;
			mActualOrigContext1->CopySubresourceRegion(mHackerDeviceDM->left, 0, 0, 0, 0, mHackerDeviceDM->buffers_staging, 0, &src);
			src.left = src.right;
			src.right = sizeof(stereoParams) * 2;
			mActualOrigContext1->CopySubresourceRegion(mHackerDeviceDM->right, 0, 0, 0, 0, mHackerDeviceDM->buffers_staging, 0, &src);
			src.left = src.right;
			src.right = sizeof(stereoParams) * 3;
			mActualOrigContext1->CopySubresourceRegion(mHackerDeviceDM->mono_left, 0, 0, 0, 0, mHackerDeviceDM->buffers_staging, 0, &src);
			src.left = src.right;
			src.right = sizeof(stereoParams) * 4;
			mActualOrigContext1->CopySubresourceRegion(mHackerDeviceDM->mono_right, 0, 0, 0, 0, mHackerDeviceDM->buffers_staging, 0, &src);
		}
	}
	else {
		//deferred context
		setConv = conv;
		float actualConv = conv;
		if (G->gDirectMode == DirectMode::Spatial_Labs) {
			float delta = (G->osd_popout - G->osd_popout_base);
			actualConv = actualConv * (delta == 0.0f ? 1.0f : (pow((delta > 0 ? G->popout_conv_step_up_multi : G->popout_conv_step_down_multi), abs(delta))));
		}
		UpdateConvergenceShader(actualConv);
	}
}
void HackerContextDirectMode::SetSeparation(float sep)
{
	if (mHackerDeviceDM->GetHackerContext() == this)
	{
		//immediate context
		//float adjSep = max(sep, 0.0f);
		/*if (G->gDirectMode == DirectMode::Spatial_Labs) {
			G->separation_step = (adjSep / G->osd_depth_base);
			G->dm_actual_separation = adjSep + ((G->osd_depth - G->osd_depth_base) * G->separation_step);
		}
		else*/
		G->dm_actual_separation = sep;
		G->dm_final_separation = G->dm_eye_separation * G->dm_actual_separation * 0.01f;
		G->dm_separation = sep;
		if (!G->dm_stereo_enabled)
			return;
		mHackerDeviceDM->mDMMappedSeparation = G->dm_actual_separation;
		mHackerDeviceDM->mono_cb_dirty = true;
		if (G->dm_auto_convergence_uav_buffer_updates && (G->dm_auto_convergence > 0 || G->dm_nearest_w)) 
		{
			if (mHackerDeviceDM->lastUpdatedBuf == mHackerDeviceDM->buffers_staging)
				mActualOrigContext1->CopyResource(mHackerDeviceDM->auto_convergence_uav_buf, mHackerDeviceDM->buffers_staging);
			UpdateSeparationShader(G->dm_actual_separation);
			mHackerDeviceDM->lastUpdatedBuf = mHackerDeviceDM->auto_convergence_uav_buf;
		}
		else
		{
			mHackerDeviceDM->lastUpdatedBuf = mHackerDeviceDM->buffers_staging;
			float hud_offset = max(min((G->dm_final_separation * (mHackerDeviceDM->nearest_w - G->dm_actual_convergence) / mHackerDeviceDM->nearest_w), G->dm_auto_hud_offset_max), G->dm_auto_hud_offset_min);

			mHackerDeviceDM->leftData.separation = -G->dm_final_separation;
			mHackerDeviceDM->leftData.convergence = G->dm_actual_convergence;
			mHackerDeviceDM->leftData.hud_offset = -hud_offset;
			mHackerDeviceDM->leftData.rawSeparation = -G->dm_actual_separation * 0.01;

			mHackerDeviceDM->rightData.separation = G->dm_final_separation;
			mHackerDeviceDM->rightData.convergence = G->dm_actual_convergence;
			mHackerDeviceDM->rightData.hud_offset = hud_offset;
			mHackerDeviceDM->rightData.rawSeparation = G->dm_actual_separation * 0.01;

			mHackerDeviceDM->leftMonoData.separation = -G->dm_final_separation;
			mHackerDeviceDM->leftMonoData.convergence = G->dm_actual_convergence;
			mHackerDeviceDM->leftMonoData.hud_offset = -hud_offset;
			mHackerDeviceDM->leftMonoData.rawSeparation = -G->dm_actual_separation * 0.01;

			mHackerDeviceDM->rightMonoData.separation = G->dm_final_separation;
			mHackerDeviceDM->rightMonoData.convergence = G->dm_actual_convergence;
			mHackerDeviceDM->rightMonoData.hud_offset = hud_offset;
			mHackerDeviceDM->rightMonoData.rawSeparation = G->dm_actual_separation * 0.01;

			stereoParams stagingData[4] = { mHackerDeviceDM->leftData, mHackerDeviceDM->rightData, mHackerDeviceDM->leftMonoData, mHackerDeviceDM->rightMonoData };
			D3D11_MAPPED_SUBRESOURCE mapping;
			mActualOrigContext1->Map(mHackerDeviceDM->buffers_staging, 0, D3D11_MAP_WRITE, 0, &mapping);
			memcpy(mapping.pData, &stagingData, (sizeof(stereoParams) * 4));
			mActualOrigContext1->Unmap(mHackerDeviceDM->buffers_staging, 0);
			D3D11_BOX src;
			src.left = 0;
			src.right = sizeof(stereoParams);
			src.top = 0;
			src.bottom = 1;
			src.front = 0;
			src.back = 1;
			mActualOrigContext1->CopySubresourceRegion(mHackerDeviceDM->left, 0, 0, 0, 0, mHackerDeviceDM->buffers_staging, 0, &src);
			src.left = src.right;
			src.right = sizeof(stereoParams) * 2;
			mActualOrigContext1->CopySubresourceRegion(mHackerDeviceDM->right, 0, 0, 0, 0, mHackerDeviceDM->buffers_staging, 0, &src);
			src.left = src.right;
			src.right = sizeof(stereoParams) * 3;
			mActualOrigContext1->CopySubresourceRegion(mHackerDeviceDM->mono_left, 0, 0, 0, 0, mHackerDeviceDM->buffers_staging, 0, &src);
			src.left = src.right;
			src.right = sizeof(stereoParams) * 4;
			mActualOrigContext1->CopySubresourceRegion(mHackerDeviceDM->mono_right, 0, 0, 0, 0, mHackerDeviceDM->buffers_staging, 0, &src);
		}
	}
	else {
		//deferred context
		//float adjSep = max(sep, 0.0f);
		//float actualSep = sep;
		//if (G->gDirectMode == DirectMode::Spatial_Labs) {
		//	float sepStep = (actualSep / G->osd_depth_base);
		//	actualSep = actualSep + ((G->osd_depth - G->osd_depth_base) * G->separation_step);
		//}
		setSep = sep;
		if (G->dm_stereo_enabled)
			UpdateSeparationShader(sep);
	}
}
//void HackerContextDirectMode::UpdateDispatchBuffer()
//{
//
//	if (mHackerDeviceDM->mono_cb_dirty)
//	{
//		stereoParams left_data;
//		stereoParams right_data;
//		left_data.separation = -G->dm_final_separation;
//		left_data.convergence = G->dm_convergence;
//		left_data.eye = 0;
//		left_data.transform = 0.0f;
//		left_data.nearest_offset = 0.0f;
//		left_data.nearest_w = G->dm_convergence;
//		left_data.rawSeparation = -G->dm_separation * 0.01f;
//
//		right_data.separation = G->dm_final_separation;
//		right_data.convergence = G->dm_convergence;
//		right_data.eye = 1;
//		right_data.transform = 0.0f;
//		right_data.nearest_offset = 0.0f;
//		right_data.nearest_w = G->dm_convergence;
//		right_data.rawSeparation = G->dm_separation * 0.01f;
//
//		D3D11_MAPPED_SUBRESOURCE mapping;
//		mActualOrigContext1->Map(mHackerDeviceDM->mono_left_cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapping);
//		memcpy(mapping.pData, &left_data, sizeof(stereoParams));
//		mActualOrigContext1->Unmap(mHackerDeviceDM->mono_left_cb, 0);
//
//		mActualOrigContext1->Map(mHackerDeviceDM->mono_right_cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapping);
//		memcpy(mapping.pData, &right_data, sizeof(stereoParams));
//		mActualOrigContext1->Unmap(mHackerDeviceDM->mono_right_cb, 0);
//	}
//
//	////TO DO - temporary workaround for crash in God of War. Need to figure out why this is happening and find a more optimal solution.
//	//D3D11_BUFFER_DESC bufDesc;
//	//D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
//	//srvDesc.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
//	//bufDesc.ByteWidth = sizeof(stereoParams);
//	//bufDesc.MiscFlags = 0;
//	//bufDesc.StructureByteStride = 0;
//
//	//bufDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
//	//bufDesc.Usage = D3D11_USAGE_DEFAULT;
//	//bufDesc.CPUAccessFlags = 0;
//
//	//stereoParams right_mono_data;
//	//right_mono_data.separation = G->dm_final_separation;
//	//right_mono_data.convergence = G->dm_convergence;
//	//right_mono_data.eye = 1;
//	//right_mono_data.transform = 0.0f;
//	//right_mono_data.nearest_offset = 0.0f;
//	//right_mono_data.nearest_w = G->dm_convergence;
//	//right_mono_data.rawSeparation = G->dm_separation * 0.01f;
//
//	//// Fill in the subresource data.
//	//D3D11_SUBRESOURCE_DATA InitData;
//	//InitData.SysMemPitch = 0;
//	//InitData.SysMemSlicePitch = 0;
//
//	//srvDesc.ViewDimension = D3D11_SRV_DIMENSION::D3D11_SRV_DIMENSION_BUFFER;
//	//srvDesc.Buffer.FirstElement = 0;
//	//srvDesc.Buffer.NumElements = 1;
//
//	//HRESULT hr;
//	//stereoParams data;
//	//if (dispatch_eye == Eye::Left)
//	//{
//	//	data.separation = -G->dm_final_separation;
//	//	data.convergence = G->dm_convergence;
//	//	data.eye = 0;
//	//	data.transform = 0.0f;
//	//	data.nearest_offset = 0.0f;
//	//	data.nearest_w = G->dm_convergence;
//	//	data.rawSeparation = -G->dm_separation * 0.01f;
//	//}
//	//else {
//	//	data.separation = G->dm_final_separation;
//	//	data.convergence = G->dm_convergence;
//	//	data.eye = 1;
//	//	data.transform = 0.0f;
//	//	data.nearest_offset = 0.0f;
//	//	data.nearest_w = G->dm_convergence;
//	//	data.rawSeparation = G->dm_separation * 0.01f;
//	//}
//	//ID3D11Buffer* pBuf = nullptr;
//	//InitData.pSysMem = &data;
//	//hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateBuffer(&bufDesc, &InitData,
//	//	&pBuf);
//	//if (FAILED(hr))
//	//	LogInfo("    pBuf call failed with result = %x.\n", hr);
//
//	//ID3D11ShaderResourceView* pSRV = nullptr;
//	//hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateShaderResourceView(pBuf, &srvDesc,
//	//	&pSRV);
//	//if (FAILED(hr))
//	//	LogInfo("    pSRV call failed with result = %x.\n", hr);
//	//mActualOrigContext1->CSSetShaderResources(G->StereoParamsReg, 1, &pSRV);
//
//	//pBuf->Release();
//	//pSRV->Release();
//}
bool HackerContextDirectMode::findPatchSetDeferredAutoScissorShaders(HackerRasterizerShader* pShaderFeedingRasterizer)
{
	LogDebug("  findPatchSetDeferredAutoScissorShaders\n");
	ID3D11PixelShader* pAutoScissorPS = nullptr;
	//ID3D11HullShader *pAutoScissorHS = nullptr;
	//ID3D11DomainShader *pAutoScissorDS = nullptr;
	//ID3D11GeometryShader *pAutoScissorGS = nullptr;
	LogDebug(" shader feeding rasterizer - %016llx-%ls, m_auto_scissor_output_signature_hash - %i\n", pShaderFeedingRasterizer->mHash, pShaderFeedingRasterizer->mShaderType, pShaderFeedingRasterizer->m_auto_scissor_output_signature_hash);
	size_t compositHash = mSetPixelShader->mHash;
	hash_combine(compositHash, pShaderFeedingRasterizer->m_auto_scissor_output_signature_hash);
	LogDebug("pixel shader - %016llx, compositHash - %016llx\n", mSetPixelShader->mHash, compositHash);
	//if (compositHash == 0x68873bd302b5452c)
		//return false;
	//EnterCriticalSectionPretty(&mSetPixelShader->csAutoScissorPatch);
	EnterCriticalSectionPretty(&mHackerDeviceDM->csAutoScissorPS);
	auto it = mHackerDeviceDM->mAutoScissorPS.find(compositHash);
	if (it != mHackerDeviceDM->mAutoScissorPS.end()) {
		pAutoScissorPS = it->second;
		LeaveCriticalSection(&mHackerDeviceDM->csAutoScissorPS);
		//LeaveCriticalSection(&mSetPixelShader->csAutoScissorPatch);
	}
	else
	{
		LeaveCriticalSection(&mHackerDeviceDM->csAutoScissorPS);
		ShaderByteCode patchedPSShader;
		SIZE_T patchedPSShaderSize;
		if (AutoScissorPassthroughD3D11PS(mSetPixelShader->byteCode->GetBufferPointer(), mSetPixelShader->byteCode->GetBufferSize(), &patchedPSShader, &patchedPSShaderSize, pShaderFeedingRasterizer->mVPosReg, pShaderFeedingRasterizer->mVPosIndex, &pShaderFeedingRasterizer->m_output_signature, false)) {
			if (SUCCEEDED(mHackerDeviceDM->GetPassThroughOrigDevice1()->CreatePixelShader(patchedPSShader.data(), patchedPSShaderSize, nullptr, &pAutoScissorPS)))
			{
				EnterCriticalSectionPretty(&mHackerDeviceDM->csAutoScissorPS);
				mHackerDeviceDM->mAutoScissorPS[compositHash] = pAutoScissorPS;
				LeaveCriticalSection(&mHackerDeviceDM->csAutoScissorPS);
				//LeaveCriticalSection(&mSetPixelShader->csAutoScissorPatch);
				if (G->dm_cache_deferred_patched_shaders)
				{
					wchar_t fullpath[MAX_PATH];
					swprintf_s(fullpath, MAX_PATH, L"%ls\\%016llx-%ls_%016llx_AutoScissor.bin", G->DM_AUTO_PATCH_CACHE_AUTO_SCISSOR_PATH, mSetPixelShader->mHash, L"ps", pShaderFeedingRasterizer->m_auto_scissor_output_signature_hash);
					mHackerDeviceDM->cacheBytecode((char*)patchedPSShader.data(), patchedPSShaderSize, fullpath);
				}
				if (G->hunting)
				{
					ID3DBlob* autoScissorBytecode = nullptr;
					D3DCreateBlob(patchedPSShaderSize, &autoScissorBytecode);
					memcpy(autoScissorBytecode->GetBufferPointer(), patchedPSShader.data(), autoScissorBytecode->GetBufferSize());
					EnterCriticalSectionPretty(&mHackerDeviceDM->csAutoScissorBytecodePS);
					std::unordered_map<std::size_t, ID3DBlob*>* pPSBytecodeMap = &mHackerDeviceDM->mAutoScissorBytecodePS[mSetPixelShader->mHash];
					(*pPSBytecodeMap)[pShaderFeedingRasterizer->m_auto_scissor_output_signature_hash] = autoScissorBytecode;
					LeaveCriticalSection(&mHackerDeviceDM->csAutoScissorBytecodePS);
				}
			}
			else
			{
				LogDebug("failed to create auto scissor shader \n");
				mSetPixelShader->mScissorRectShaderPermitted = false;
				//LeaveCriticalSection(&mHackerDeviceDM->csAutoScissorPS);
				//LeaveCriticalSection(&mSetPixelShader->csAutoScissorPatch);
				ID3DBlob* autoScissorBytecode = nullptr;
				D3DCreateBlob(patchedPSShaderSize, &autoScissorBytecode);
				memcpy(autoScissorBytecode->GetBufferPointer(), patchedPSShader.data(), autoScissorBytecode->GetBufferSize());

				wchar_t origPSfileName[MAX_PATH];
				swprintf_s(origPSfileName, MAX_PATH, L"%016llx-%ls_%016llx_OrigAutoScissor.txt", mSetPixelShader->mHash, L"ps", pShaderFeedingRasterizer->m_auto_scissor_output_signature_hash);
				mHackerDeviceDM->DMWritePatchFailure(mSetPixelShader->byteCode, origPSfileName);

				wchar_t fileName[MAX_PATH];
				swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_%016llx_%016llx_AutoScissor.txt", mSetPixelShader->mHash, L"ps", pShaderFeedingRasterizer->mHash, pShaderFeedingRasterizer->m_auto_scissor_output_signature_hash);
				mHackerDeviceDM->DMWritePatchFailure(autoScissorBytecode, fileName);

				return false;
			}
		}
		else
		{
			LogDebug("failed to patch auto scissor shader \n");
			mSetPixelShader->mScissorRectShaderPermitted = false;
			//LeaveCriticalSection(&mHackerDeviceDM->csAutoScissorPS);
			//LeaveCriticalSection(&mSetPixelShader->csAutoScissorPatch);
			return false;
		}
	}

	//pShaderFeedingRasterizer->DeferredSetAutoScissorShader(this);




	//mActualOrigContext1->VSSetShader(mSetVertexShader->mAutoScissorShader, mSetVertexClassInstances.data(), mNumClassInstancesVS);
	mActualOrigContext1->PSSetShader(pAutoScissorPS, mSetPixelClassInstances.data(), mNumClassInstancesPS);
	////pShaderFeedingRasterizer->SetAutoScissorShader(this);
	//if (mSetGeometryShader)
	//	mActualOrigContext1->GSSetShader(mSetGeometryShader->mAutoScissorShader, mSetGeometryClassInstances.data(), mNumClassInstancesGS);
	//if (mSetDomainShader)
	//	mActualOrigContext1->DSSetShader(mSetDomainShader->mAutoScissorShader, mSetDomainClassInstances.data(), mNumClassInstancesDS);
	//if (mSetHullShader)
	//	mActualOrigContext1->HSSetShader(mSetHullShader->mAutoScissorShader, mSetHullClassInstances.data(), mNumClassInstancesHS);


	/*
	if (pAutoScissorGS)
		mActualOrigContext1->GSSetShader(pAutoScissorGS, mSetGeometryClassInstances.data(), mNumClassInstancesGS);
	if (pAutoScissorDS)
		mActualOrigContext1->DSSetShader(pAutoScissorDS, mSetDomainClassInstances.data(), mNumClassInstancesDS);
	if (pAutoScissorHS)
		mActualOrigContext1->HSSetShader(pAutoScissorHS, mSetHullClassInstances.data(), mNumClassInstancesHS);*/

	return true;
	//failed:
		//return false;
}
void HackerContextDirectMode::SetHackerDevice(HackerDeviceDirectMode* pDevice)
{
	HackerContext::SetHackerDevice(pDevice);
	mHackerDeviceDM = pDevice;
	if (mHackerDeviceDM)
	{
		if (per_context_buf)
			mHackerDeviceDM->migotoResourceCount++;

		if (G->preserve_depth_buffers && !G->repeat_command_list_depth_buffer_stats)
		{
			EnterCriticalSectionPretty(&mHackerDeviceDM->preserve_clear_cs);
			pCurrentClearStats = &mHackerDeviceDM->GetHackerContext()->current_clear_stats;
			pStartClearStats = &mHackerDeviceDM->GetHackerContext()->start_clear_stats;
			pStartClearIndex = &mHackerDeviceDM->GetHackerContext()->start_clear_index;
			LeaveCriticalSection(&mHackerDeviceDM->preserve_clear_cs);
			EnterCriticalSectionPretty(&mHackerDeviceDM->stats_cs);
			pStats = &mHackerDeviceDM->GetHackerContext()->stats;
			LeaveCriticalSection(&mHackerDeviceDM->stats_cs);
		}
		//if (copied_matrix)
			//mHackerDeviceDM->migotoResourceCount++;
	}
//	mContextProxy->SetHackerDevice(pDevice);
	mOrigDevice1 = pDevice->mDeviceProxy;
}
HackerDeviceDirectMode* HackerContextDirectMode::GetHackerDevice()
{
	return mHackerDeviceDM;
}
//ID3D11DeviceContext1* HackerContextDirectMode::GetPossiblyHookedOrigContext1()
//{
//	return mContextProxy->GetPossiblyHookedOrigContext1();
//}
//ID3D11DeviceContext1* HackerContextDirectMode::mActualOrigContext1
//{
//	return mContextProxy->mActualOrigContext1;
//}
void HackerContextDirectMode::HookContext()
{
	mActualOrigContext1 = hook_context(mActualOrigContext1, this);
	mContextProxy->mOrigContext1 = mActualOrigContext1;
}
void HackerContextDirectMode::ResolveTex2DAvg(D3D11_TEXTURE2D_DESC* pDesc, ID3D11ShaderResourceView* pMSAAResourceView, ID3D11UnorderedAccessView* pResolvedResourceView)
{
	ID3D11ComputeShader* pResolveShader = nullptr;
	int components = NumComponents(pDesc->Format);
	if (pDesc->ArraySize > 1)
	{
		switch (components)
		{
		case 3:
			pResolveShader = mHackerDeviceDM->mResolveShaderArrayAvg3;
			break;
		case 2:
			pResolveShader = mHackerDeviceDM->mResolveShaderArrayAvg2;
			break;
		case 1:
			pResolveShader = mHackerDeviceDM->mResolveShaderArrayAvg;
			break;
		default:
			pResolveShader = mHackerDeviceDM->mResolveShaderArrayAvg4;
			break;
		}
	}
	else {
		switch (components)
		{
		case 3:
			pResolveShader = mHackerDeviceDM->mResolveShaderAvg3;
			break;
		case 2:
			pResolveShader = mHackerDeviceDM->mResolveShaderAvg2;
			break;
		case 1:
			pResolveShader = mHackerDeviceDM->mResolveShaderAvg;
			break;
		default:
			pResolveShader = mHackerDeviceDM->mResolveShaderAvg4;
			break;
		}
	}
	ResolveTex2D(pResolveShader, pMSAAResourceView, pResolvedResourceView, pDesc->Width, pDesc->Height);
}
void HackerContextDirectMode::ResolveTex2D(ID3D11ComputeShader* pResolveShader, ID3D11ShaderResourceView* pMSAAResourceView, ID3D11UnorderedAccessView* pResolvedResourceView, int width, int height)
{
	LogDebug("  resolve resource width - %i, height - %i \n", width, height);
	ID3D11ClassInstance* instances[256];
	UINT num_instances = 0;
	ID3D11ComputeShader* saved_cs = nullptr;
	ID3D11ShaderResourceView* saved_input = nullptr;
	ID3D11UnorderedAccessView* saved_output = nullptr;
	//UINT UAVInitialCounts = -1;
	mActualOrigContext1->CSGetShader(&saved_cs, instances, &num_instances);
	mActualOrigContext1->CSGetShaderResources(127, 1, &saved_input);
	mActualOrigContext1->CSGetUnorderedAccessViews(7, 1, &saved_output);
	mActualOrigContext1->CSSetShader(pResolveShader, nullptr, 0);
	mActualOrigContext1->CSSetShaderResources(127, 1, &pMSAAResourceView);
	mActualOrigContext1->CSSetUnorderedAccessViews(7, 1, &pResolvedResourceView, nullptr);
	mActualOrigContext1->Dispatch((UINT)ceil((float)width / 16.0f), (UINT)ceil((float)height / 16.0f), 1);
	mActualOrigContext1->CSSetShader(saved_cs, instances, num_instances);
	mActualOrigContext1->CSSetShaderResources(127, 1, &saved_input);
	mActualOrigContext1->CSSetUnorderedAccessViews(7, 1, &saved_output, (UINT*)uav_initial_counts.data());
	if (saved_input)
		saved_input->Release();
	if (saved_output)
		saved_output->Release();
	if (saved_cs)
		saved_cs->Release();
	for (UINT i = 0; i < num_instances; i++) {
		if (instances[i])
			instances[i]->Release();
	}
}
void HackerContextDirectMode::ResolveTex2DIgnoreState(ID3D11ComputeShader* pResolveShader, ID3D11ShaderResourceView* pMSAAResourceView, ID3D11UnorderedAccessView* pResolvedResourceView, int width, int height)
{
	LogDebug("  resolve resource width - %i, height - %i \n", width, height);
	mActualOrigContext1->CSSetShader(pResolveShader, nullptr, 0);
	mActualOrigContext1->CSSetShaderResources(127, 1, &pMSAAResourceView);
	mActualOrigContext1->CSSetUnorderedAccessViews(7, 1, &pResolvedResourceView, nullptr);
	mActualOrigContext1->Dispatch((UINT)ceil((float)width / 16.0f), (UINT)ceil((float)height / 16.0f), 1);
	ID3D11UnorderedAccessView* uav = nullptr;
	mActualOrigContext1->CSSetUnorderedAccessViews(7, 1, &uav, nullptr);
}
int HackerContextDirectMode::ShouldSetVSHudShader(DrawContextDM* pData)
{
	bool drawType = false;
	D3D11_PRIMITIVE_TOPOLOGY topology;
	mActualOrigContext1->IAGetPrimitiveTopology(&topology);
	if (topology == D3D11_PRIMITIVE_TOPOLOGY::D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST)
	{
		switch (pData->call_info.type)
		{
		case DrawCall::DrawInstanced:
		case DrawCall::Draw:
			drawType = true;
			//if (pData->call_info.VertexCount == 6)
			//	fullscreenQuad = true;
			break;
		case DrawCall::DrawIndexedInstanced:
		case DrawCall::DrawIndexed:
			drawType = true;
			//if (pData->call_info.IndexCount == 6)
			//	fullscreenQuad = true;
			break;
		}
	}
	else if (topology == D3D11_PRIMITIVE_TOPOLOGY::D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP)
	{
		switch (pData->call_info.type)
		{
		case DrawCall::DrawInstanced:
		case DrawCall::Draw:
			drawType = true;
			//if (pData->call_info.VertexCount == 4)
			//	fullscreenQuad = true;
			break;
		case DrawCall::DrawIndexedInstanced:
		case DrawCall::DrawIndexed:
			drawType = true;
			//if (pData->call_info.IndexCount == 4)
			//	fullscreenQuad = true;
			break;
		}
	}
	int _num_rtvs = 0;
	for (int i = 0; i < num_rtvs; i++)
	{
		if (render_targets[i])
			_num_rtvs++;
	}
	int _num_uavs = 0;
	for (int i = 0; i < num_uavs; i++)
	{
		if (unordered_access_views[i])
			_num_uavs++;
	}

	bool rtv = (render_targets[0] && render_targets[0]->mHackerResource && render_targets[0]->mHackerResource->wrappedTex2D && render_targets[0]->mHackerResource->wrappedTex2D->orig_desc.ArraySize == 1 && render_targets[0]->mHackerResource->wrappedTex2D->orig_desc.SampleDesc.Count == 1) && ((render_targets[0]->mHackerResource->width == G->mResolutionInfo.width && render_targets[0]->mHackerResource->height == G->mResolutionInfo.height) || (mHackerDeviceDM->GetHackerSwapChain() && render_targets[0]->mHackerResource->width == mHackerDeviceDM->GetHackerSwapChain()->mHackerBackBuffers[0]->width && render_targets[0]->mHackerResource->height == mHackerDeviceDM->GetHackerSwapChain()->mHackerBackBuffers[0]->height)) && (game_res_viewport || (mHackerDeviceDM->GetHackerSwapChain() && mViewport.Width == mHackerDeviceDM->GetHackerSwapChain()->mHackerBackBuffers[0]->width && mViewport.Height == mHackerDeviceDM->GetHackerSwapChain()->mHackerBackBuffers[0]->height));
	int ret = mSetPixelShader && drawType && _num_rtvs == 1 && _num_uavs == 0 && rtv && (G->dm_hud_detection == 2 || (!mSetVertexShader->mShaderFix && !mSetVertexShader->replacement)) && pData->call_info_dm.rasterShaderCount == 1 && pData->call_info_dm.duplicate && pData->call_info_dm.possibly_hud && (pData->call_info_dm.resources_bound || mSetVertexShader->mVPosXYScaled);
	if (ret)
	{
		bool depth = (mSetDepthStencilView == nullptr || !depth_enabled || depth_func == D3D11_COMPARISON_ALWAYS);
		if (!depth)
		{
			if (!mHackerDeviceDM->depth_buffer || (mSetDepthStencilView->mHackerTexture2D == mHackerDeviceDM->depth_buffer && mHackerDeviceDM->depth_buffer->depth_buffer_preserved_this_frame))
				//ret = !depth_desc.StencilEnable || !mHackerRasterizerState || mHackerRasterizerState->mOrigDesc.CullMode == D3D11_CULL_NONE;
				ret = !mHackerRasterizerState || mHackerRasterizerState->mOrigDesc.CullMode == D3D11_CULL_NONE;
			else
				ret = depth_write_mask == D3D11_DEPTH_WRITE_MASK_ZERO;
			//bool depth_buffer = !mHackerDeviceDM->depth_buffer || (mSetDepthStencilView->mHackerTexture2D == mHackerDeviceDM->depth_buffer && mHackerDeviceDM->depth_buffer->depth_buffer_preserved_this_frame);
			//ret = depth_buffer || (depth_desc.DepthWriteMask == D3D11_DEPTH_WRITE_MASK_ZERO);// && !depth_desc.StencilEnable);
		}
	}
	if (ret)
	{
		bool matrix = false;
		if (mSetVertexShader->mPosMatrixFound)
		{
			EnterCriticalSectionPretty(&mSetVertexShader->mCopiedMatricesCS);
			if (mSetVertexShader->mCopiedMatrices.find(mSetPixelShader) == mSetVertexShader->mCopiedMatrices.end())
				mSetPixelShader->AddRefGeo11();
			CopiedMatrix* pCopiedMatrix = &mSetVertexShader->mCopiedMatrices[mSetPixelShader];
			if (pCopiedMatrix->mMatrixHud == -2)
			{
				LogDebug("mHash - %016I64x, mBufferBindPoint - %i \n", mSetVertexShader->mHash, mSetVertexShader->mPosMatrix.mBufferBindPoint);
				ID3D11Buffer* cbuffer = nullptr;
				mActualOrigContext1->VSGetConstantBuffers(mSetVertexShader->mPosMatrix.mBufferBindPoint, 1, &cbuffer);
				if (cbuffer)
				{
					pCopiedMatrix->mMatrixHud = -1;
					if (!pCopiedMatrix->copied_matrix_buffer)
					{
						D3D11_BOX src_box;
						src_box.front = 0;
						src_box.back = 1;
						src_box.top = 0;
						src_box.bottom = 1;
						src_box.left = mSetVertexShader->mPosMatrix.mMatrixOffset;
						src_box.right = mSetVertexShader->mPosMatrix.mMatrixOffset + 64;
						D3D11_BUFFER_DESC desc;
						desc.ByteWidth = 64;
						desc.MiscFlags = 0;
						desc.BindFlags = 0;
						desc.StructureByteStride = 0;
						desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
						desc.Usage = D3D11_USAGE_STAGING;
						DirectX::XMFLOAT4X4 matrix = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
						D3D11_SUBRESOURCE_DATA data;
						data.pSysMem = &matrix;
						data.SysMemPitch = 0;
						data.SysMemSlicePitch = 0;
						HRESULT hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateBuffer(&desc, &data, &pCopiedMatrix->copied_matrix_buffer);
						if (FAILED(hr) || !pCopiedMatrix->copied_matrix_buffer) {
							LogInfo("  Failed to create matrix buffer: %d\n", hr);
							pCopiedMatrix->copied_matrix_buffer = NULL;
						}
						else
							mHackerDeviceDM->migotoResourceCount++;
					}
					if (pCopiedMatrix->copied_matrix_buffer)
					{
						D3D11_BOX src_box;
						src_box.front = 0;
						src_box.back = 1;
						src_box.top = 0;
						src_box.bottom = 1;
						src_box.left = mSetVertexShader->mPosMatrix.mMatrixOffset;
						src_box.right = mSetVertexShader->mPosMatrix.mMatrixOffset + 64;
						if (mHackerDeviceDM->GetHackerContext() == this)
						{
							pCopiedMatrix->copied_matrix_depth_func = depth_func;
							mActualOrigContext1->CopySubresourceRegion(pCopiedMatrix->copied_matrix_buffer, 0, 0, 0, 0, cbuffer, 0, &src_box);
							D3D11_MAPPED_SUBRESOURCE mapped;
							mActualOrigContext1->Map(pCopiedMatrix->copied_matrix_buffer, 0, D3D11_MAP::D3D11_MAP_READ, 0, &mapped);
							memcpy(&pCopiedMatrix->copied_matrix, mapped.pData, sizeof(DirectX::XMFLOAT4X4));
							mActualOrigContext1->Unmap(pCopiedMatrix->copied_matrix_buffer, 0);
							pCopiedMatrix->has_copied_matrix = true;
							//if (pCopiedMatrix->copied_matrix._44 == 1.0f)
							//	pCopiedMatrix->mMatrixHud = 2;
							//else if (pCopiedMatrix->copied_matrix._44 == 0.0f)
							//	pCopiedMatrix->mMatrixHud = 0;
							//else
							if (isOrthogonal(pCopiedMatrix->copied_matrix))
								pCopiedMatrix->mMatrixHud = 2;
							else
								pCopiedMatrix->mMatrixHud = matrixIsOrthogonal(&pCopiedMatrix->copied_matrix, mSetVertexShader->mPosMatrixDP4);

							LogInfo("mHash = %016I64x mPosMatrixHud = %i \n", mSetVertexShader->mHash, pCopiedMatrix->mMatrixHud);

								LogInfo(" _11 - %f, _12 - %f, _13 - %f, _14 - %f \n", pCopiedMatrix->copied_matrix._11, pCopiedMatrix->copied_matrix._12, pCopiedMatrix->copied_matrix._13, pCopiedMatrix->copied_matrix._14);
								LogInfo(" _21 - %f, _22 - %f, _23 - %f, _24 - %f \n", pCopiedMatrix->copied_matrix._21, pCopiedMatrix->copied_matrix._22, pCopiedMatrix->copied_matrix._23, pCopiedMatrix->copied_matrix._14);
								LogInfo(" _31 - %f, _32 - %f, _33 - %f, _34 - %f \n", pCopiedMatrix->copied_matrix._31, pCopiedMatrix->copied_matrix._32, pCopiedMatrix->copied_matrix._33, pCopiedMatrix->copied_matrix._14);
								LogInfo(" _41 - %f, _42 - %f, _43 - %f, _44 - %f \n", pCopiedMatrix->copied_matrix._41, pCopiedMatrix->copied_matrix._42, pCopiedMatrix->copied_matrix._43, pCopiedMatrix->copied_matrix._44);
						}
						else {
							if (copied_matrices.find(pCopiedMatrix) == copied_matrices.end())
							{
								mSetVertexShader->AddRefGeo11();
								copied_matrices[pCopiedMatrix] = mSetVertexShader;
								pCopiedMatrix->copied_matrix_depth_func = depth_func;
								mActualOrigContext1->CopySubresourceRegion(pCopiedMatrix->copied_matrix_buffer, 0, 0, 0, 0, cbuffer, 0, &src_box);
							}
						}
					}
					cbuffer->Release();
				}
				else
					LogDebug("no cbuffer \n");
			}
			matrix = pCopiedMatrix->mMatrixHud > 0;
			LeaveCriticalSection(&mSetVertexShader->mCopiedMatricesCS);
		}
		else {
			LogDebug("pos matrix not found hash - %016I64x\n", mSetVertexShader->mHash);
			if (mSetVertexShader->mPosMatrixRelAddress.offsets.size() == 4)
			{
				EnterCriticalSectionPretty(&mSetVertexShader->mCopiedMatricesRelAddressCS);
				if (mSetVertexShader->mCopiedMatricesRelAddress.find(mSetPixelShader) == mSetVertexShader->mCopiedMatricesRelAddress.end())
					mSetPixelShader->AddRefGeo11();
				CopiedMatrixRelAddress* pCopiedMatrix = &mSetVertexShader->mCopiedMatricesRelAddress[mSetPixelShader];
				if (mHackerDeviceDM->GetHackerContext() == this)
				{
					if (pCopiedMatrix->mMatrixHud == -2)
					{
						D3D11_BUFFER_DESC buf_desc;
						buf_desc.ByteWidth = sizeof(RelativeMatrix);
						buf_desc.BindFlags = D3D11_BIND_UNORDERED_ACCESS;
						buf_desc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
						buf_desc.StructureByteStride = sizeof(RelativeMatrix);
						buf_desc.Usage = D3D11_USAGE_DEFAULT;
						buf_desc.CPUAccessFlags = 0;

						RelativeMatrix rel_matrix;
						rel_matrix.write = 1.0f;
						rel_matrix.offsets[0] = 0.0f;
						rel_matrix.offsets[1] = 0.0f;
						rel_matrix.offsets[2] = 0.0f;
						rel_matrix.offsets[3] = 0.0f;

						D3D11_SUBRESOURCE_DATA InitData;
						InitData.pSysMem = &rel_matrix;

						HRESULT hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateBuffer(&buf_desc, &InitData,
							&pCopiedMatrix->copied_matrix_buffer);
						if (FAILED(hr)) {
							LogInfo("    copied_matrix_buffer call failed with result = %x.\n", hr);
							pCopiedMatrix->copied_matrix_buffer = NULL;
						}
						else {
							mHackerDeviceDM->migotoResourceCount++;
							D3D11_UNORDERED_ACCESS_VIEW_DESC uav_desc;
							uav_desc.ViewDimension = D3D11_UAV_DIMENSION::D3D11_UAV_DIMENSION_BUFFER;
							uav_desc.Format = DXGI_FORMAT_UNKNOWN;
							uav_desc.Buffer.FirstElement = 0;
							uav_desc.Buffer.NumElements = 1;
							uav_desc.Buffer.Flags = 0;// D3D11_BUFFER_UAV_FLAG_COUNTER;
							hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateUnorderedAccessView(pCopiedMatrix->copied_matrix_buffer, &uav_desc,
								&pCopiedMatrix->mPosMatrixRelAddressUAV);
							if (FAILED(hr)) {
								LogInfo("    mPosMatrixRelAddressUAV call failed with result = %x.\n", hr);
								pCopiedMatrix->mPosMatrixRelAddressUAV = NULL;
							}
							else {
								mHackerDeviceDM->migotoResourceCount++;
								buf_desc.BindFlags = 0;
								buf_desc.MiscFlags = 0;
								buf_desc.Usage = D3D11_USAGE_STAGING;
								buf_desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
								hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateBuffer(&buf_desc, &InitData,
									&pCopiedMatrix->mPosMatrixRelAddressStagingBuf);
								if (FAILED(hr)) {
									LogInfo("    mPosMatrixRelAddressStagingBuf call failed with result = %x.\n", hr);
									pCopiedMatrix->mPosMatrixRelAddressStagingBuf = NULL;
								}
								else {
									mHackerDeviceDM->migotoResourceCount++;
									pCopiedMatrix->mMatrixHud = -1;
									mActualOrigContext1->OMSetRenderTargetsAndUnorderedAccessViews(D3D11_KEEP_RENDER_TARGETS_AND_DEPTH_STENCIL, nullptr, nullptr, 1, 1, &pCopiedMatrix->mPosMatrixRelAddressUAV, (UINT*)uav_initial_counts.data());
									pData->call_info_dm.copied_matrix_rel_address = pCopiedMatrix;
									LeaveCriticalSection(&mSetVertexShader->mCopiedMatricesRelAddressCS);
									return true;
								}
							}
						}
					}
					else if (pCopiedMatrix->mMatrixHud == -1) {

						D3D11_MAPPED_SUBRESOURCE mapped;
						mActualOrigContext1->Map(pCopiedMatrix->mPosMatrixRelAddressStagingBuf, 0, D3D11_MAP::D3D11_MAP_READ, 0, &mapped);
						memcpy(&pCopiedMatrix->copied_rel_address_matrix, mapped.pData, sizeof(RelativeMatrix));
						mActualOrigContext1->Unmap(pCopiedMatrix->mPosMatrixRelAddressStagingBuf, 0);
						std::map<int, std::array<float, 4>> offsets;
						for (int i = 0; i < 4; i++)
							offsets[pCopiedMatrix->copied_rel_address_matrix.offsets[i]] = pCopiedMatrix->copied_rel_address_matrix.matrix[i];
						if (offsets.size() == 4)
						{
							DirectX::XMFLOAT4X4 matrix;
							auto it = offsets.begin();
							for (int x = 0; x < 4; x++)
							{
								for (int y = 0; y < 4; y++)
									matrix.m[x][y] = offsets[offsets.begin()->first + x][y];
							}
							if (isOrthogonal(matrix))
								pCopiedMatrix->mMatrixHud = 2;
							else
								pCopiedMatrix->mMatrixHud = matrixIsOrthogonal(&matrix, true);

							LogInfo("mHash = %016I64x mPosMatrixHud = %i \n", mSetVertexShader->mHash, pCopiedMatrix->mMatrixHud);
								LogInfo(" _11 - %f, _12 - %f, _13 - %f, _14 - %f \n", matrix._11, matrix._12, matrix._13, matrix._14);
								LogInfo(" _21 - %f, _22 - %f, _23 - %f, _24 - %f \n", matrix._21, matrix._22, matrix._23, matrix._14);
								LogInfo(" _31 - %f, _32 - %f, _33 - %f, _34 - %f \n", matrix._31, matrix._32, matrix._33, matrix._14);
								LogInfo(" _41 - %f, _42 - %f, _43 - %f, _44 - %f \n", matrix._41, matrix._42, matrix._43, matrix._44);
						}
						else
							pCopiedMatrix->mMatrixHud = 1;
					}
				}
				matrix = pCopiedMatrix->mMatrixHud > 0;
				LeaveCriticalSection(&mSetVertexShader->mCopiedMatricesRelAddressCS);
			}
			else
				matrix = true;;
		}
		ret = matrix;
	}
	
	if (ret) {
		HudRTVDesc rtvDesc = HudRTVDesc(render_targets[0]->mHackerResource->wrappedTex2D->orig_desc.Format, render_targets[0]->mHackerResource->wrappedTex2D->orig_desc.Width, render_targets[0]->mHackerResource->wrappedTex2D->orig_desc.Height);
		EnterCriticalSectionPretty(&mHackerDeviceDM->mHudRTVDescsCS);
		UINT* count = &mHackerDeviceDM->mHudRTVDescs[rtvDesc];
		(*count)++;
		if (!mHackerDeviceDM->mHudMostUsedHudRTVDescCount || *count > *mHackerDeviceDM->mHudMostUsedHudRTVDescCount)
		{
			mHackerDeviceDM->mHudMostUsedHudRTVDescCount = count;
			mHackerDeviceDM->mHudMostUsedHudRTVDesc = rtvDesc;
		}
		if (*count >= 1000) {
			mHackerDeviceDM->mHudMostUsedHudRTVDescCount = nullptr;
			mHackerDeviceDM->mHudRTVDescs.clear();
		}
		if (!(mHackerDeviceDM->mHudMostUsedHudRTVDesc == rtvDesc))
			ret = false;
		LeaveCriticalSection(&mHackerDeviceDM->mHudRTVDescsCS);
	}
	if (ret)
	{
		//render_targets[0]->mHackerResource->wrappedTex2D->containsHud = true;
		/*for (int i = 0; i < hudInputCount; i++)
			hudInputs[i]->hudInput = true;*/
		
		LogInfo("%016I64x is hud shader \n", mSetVertexShader->mHash);
		if (G->dm_hud_detection_disable_scissor && !G->SCISSOR_DISABLE && mHackerRasterizerState && mHackerRasterizerState->mOrigScissorEnabled)
		{
			if (!mHackerRasterizerState->mOrigRasterizerStateScissorDisabled)
			{
				D3D11_RASTERIZER_DESC desc;
				mHackerRasterizerState->mOrigRasterizerState->GetDesc(&desc);
				desc.ScissorEnable = false;
				HRESULT hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateRasterizerState(&desc, &mHackerRasterizerState->mOrigRasterizerStateScissorDisabled);
				if (FAILED(hr))
					LogDebug("Failed to create mOrigRasterizerStateScissorDisabled - %i", hr);
				else
					mHackerDeviceDM->migotoResourceCount++;
			}
			mActualOrigContext1->RSSetState(mHackerRasterizerState->mOrigRasterizerStateScissorDisabled);
		}

		if (G->dm_hud_detection_stencil_tex && mHackerDeviceDM->mHudMostUsedHudRTVDescCount)
		{
			D3D11_TEXTURE2D_DESC desc2D;
			if (mHackerDeviceDM->mHudTex)
				mHackerDeviceDM->mHudTex->GetDesc(&desc2D);
			if (!mHackerDeviceDM->mHudTex || desc2D.Height != mHackerDeviceDM->mHudMostUsedHudRTVDesc.height || desc2D.Width != mHackerDeviceDM->mHudMostUsedHudRTVDesc.width || desc2D.Format != mHackerDeviceDM->mHudMostUsedHudRTVDesc.format)
				mHackerDeviceDM->mCreateHudTex = true;
			else {
				pData->call_info_dm.hud_duplicate = true;
				if (mSetDepthStencilView)
				{
					if (mSetDepthStencilView->is_stereo())
					{
						if (render_target_arrays)
							pData->call_info_dm.hud_orig_dsv = mSetDepthStencilView->mOrigDepthStencilView;
						else
						{
							if (draw_eye == Eye::Left)
								pData->call_info_dm.hud_orig_dsv = mSetDepthStencilView->mRightWindow;
							else
								pData->call_info_dm.hud_orig_dsv = mSetDepthStencilView->mLeftWindow;

						}
					}
					else
						pData->call_info_dm.hud_orig_dsv = mSetDepthStencilView->mLeftWindow;

				}else
					pData->call_info_dm.hud_orig_dsv = nullptr;
				mActualOrigContext1->OMGetBlendState(&pData->call_info_dm.hud_orig_bs, pData->call_info_dm.hud_orig_bf, &pData->call_info_dm.hud_orig_sm);
			}
		}
	}
	else {
		LogInfo("%016I64x is not hud shader, deferred context %i \n", mSetVertexShader->mHash, (mHackerDeviceDM->GetHackerContext() != this));
	}
	return ret;
}
void HackerContextDirectMode::BeforeDrawAutoScissor(bool partial_scissor, HackerRasterizerShader* pTransformShader)
{
//	///if (G->dm_auto_scissor_rect)
//	//{
//	if (partial_scissor && mScissorEnabled)
//	{
//		//UINT VSInputSigNum = 0;
//		if (mSetPixelShader->mAutoScissorShader) {
//			pTransformShader->DeferredSetAutoScissorShader(mContextProxy);
//			DeferredSetPSShader(mSetPixelShader->mAutoScissorShader);
//			/*mActualOrigContext1->VSSetShader(mSetVertexShader->mAutoScissorShader, mSetVertexClassInstances.data(), mNumClassInstancesVS);
//			mActualOrigContext1->PSSetShader(mSetPixelShader->mAutoScissorShader, mSetPixelClassInstances.data(), mNumClassInstancesPS);
//			if (mSetDomainShader)
//				mActualOrigContext1->DSSetShader(mSetDomainShader->mAutoScissorShader, mSetDomainClassInstances.data(), mNumClassInstancesDS);
//			if (mSetHullShader)
//				mActualOrigContext1->HSSetShader(mSetHullShader->mAutoScissorShader, mSetHullClassInstances.data(), mNumClassInstancesHS);
//			if (mSetGeometryShader)
//				mActualOrigContext1->GSSetShader(mSetGeometryShader->mAutoScissorShader, mSetGeometryClassInstances.data(), mNumClassInstancesGS);*/
//			UpdateScissorBuffer(pTransformShader);
//		}
//		else
//		{
//			if (!findPatchSetDeferredAutoScissorShaders(pTransformShader))
//			{
//				pTransformShader->DeferredSetRealShader(this);
//				DeferredSetPSShader(mSetRealPixelShader);
//			}
//			else
//				UpdateScissorBuffer(pTransformShader);
//			//DeferredSetVSShader(mSetRealVertexShader);
//		//DeferredSetRealShaders();
//
//		}
//		//	//findPatchSetDeferredAutoScissorShaders();
//
//	}
//	else {
//		pTransformShader->DeferredSetRealShader(this);
//		DeferredSetPSShader(mSetRealPixelShader);
//		//DeferredSetRasterizerShader();
//		//DeferredSetVSShader(mSetRealVertexShader);
//		//pShaderFeedingRasterizer();
//		//if (mSetRealVertexShader)
//			//mActualOrigContext1->VSSetShader(mSetRealVertexShader, mSetVertexClassInstances.data(), mNumClassInstancesVS);
//		/*if (mSetRealPixelShader)
//			mActualOrigContext1->PSSetShader(mSetRealPixelShader, mSetPixelClassInstances.data(), mNumClassInstancesPS);
//		if (mSetRealHullShader)
//			mActualOrigContext1->HSSetShader(mSetRealHullShader, mSetHullClassInstances.data(), mNumClassInstancesHS);
//		if (mSetRealDomainShader)
//			mActualOrigContext1->DSSetShader(mSetRealDomainShader, mSetDomainClassInstances.data(), mNumClassInstancesDS);
//		if (mSetRealGeometryShader)
//			mActualOrigContext1->GSSetShader(mSetRealGeometryShader, mSetGeometryClassInstances.data(), mNumClassInstancesGS);*/
//	}
//	//}
////	else
//	//	DeferredSetVSShader(mSetRealVertexShader);
}

void HackerContextDirectMode::UpdateScissorBuffer(HackerRasterizerShader* pTransformShader)
{
	if (mMappedViewportWidth != mViewport.Width || mMappedViewportX != mViewport.TopLeftX || mMappedScissorRect != mScissorRect)
	{
		D3D11_MAPPED_SUBRESOURCE mapping;
		per_context_params per_context;

		mMappedViewportWidth = mViewport.Width;
		mMappedViewportX = mViewport.TopLeftX;
		mMappedScissorRect = mScissorRect;

		per_context.scissor_rect_left = mMappedScissorRect.left;
		per_context.scissor_rect_top = mMappedScissorRect.top;
		per_context.scissor_rect_right = mMappedScissorRect.right;
		per_context.scissor_rect_bottom = mMappedScissorRect.bottom;
		per_context.vp_width = mMappedViewportWidth;
		per_context.vp_x = mMappedViewportX;

		mActualOrigContext1->Map(per_context_buf, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapping);
		memcpy(mapping.pData, &per_context, sizeof(per_context_params));
		mActualOrigContext1->Unmap(per_context_buf, 0);
	}


	//pTransformShader->SetPerContextBuffer(this);



	/*if (defer_BindPerContextBuffer) {
		mActualOrigContext1->VSSetConstantBuffers(G->DMPerContextReg, 1, &per_context_buf);
		defer_BindPerContextBuffer = false;
	}*/
}
template <void(__stdcall ID3D11DeviceContext::* OrigSetShaderResources)(THIS_
	UINT StartSlot,
	UINT NumViews,
	ID3D11ShaderResourceView* const* ppShaderResourceViews)>
	void HackerContextDirectMode::BindStereoResourcesDM()
{
	if (!mHackerDeviceDM) {
		LogInfo("  error querying device. Can't set NVidia stereo parameter texture.\n");
		return;
	}
	// Set constants from ini file if they exist
	if (mHackerDeviceDM->mHackerIniResourceView && G->IniParamsReg >= 0) {
		LogDebug("  adding ini constants as texture to shader resources in slot %i.\n", G->IniParamsReg);

		(mActualOrigContext1->*OrigSetShaderResources)(G->IniParamsReg, 1, &mHackerDeviceDM->mHackerIniResourceView->mOrigShaderResourceView);
	}
}
//template<class ID3D11Shader, class HackerShader, void(__stdcall ID3D11DeviceContext::* OrigGetShader)(ID3D11Shader** ppShader, ID3D11ClassInstance** ppClassInstances, UINT* pNumClassInstances)>
//void HackerContextDirectMode::GetShader(ID3D11Shader** ppShader, ID3D11ClassInstance** ppClassInstances,
//	UINT* pNumClassInstances, HackerShader* pHackerShader)
//{
//	ID3D11Shader* pShader;
//	(mActualOrigContext1->*OrigGetShader)(&pShader, ppClassInstances, pNumClassInstances);
//	if (pHackerShader) {
//		if (pShader != pHackerShader->mOrigShader)
//		{
//			pHackerShader->mOrigShader->AddRef();
//			pShader->Release();
//		}
//	}
//	if (ppShader)
//		*ppShader = reinterpret_cast<ID3D11Shader*>(pHackerShader);
//}
//template<class ID3D11Shader, class HackerShader, void(__stdcall ID3D11DeviceContext::* OrigGetShader)(ID3D11Shader** ppShader, ID3D11ClassInstance** ppClassInstances, UINT* pNumClassInstances)>
//void HackerContextDirectMode::GetShader(ID3D11Shader** ppShader, ID3D11ClassInstance** ppClassInstances,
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
void HackerContextDirectMode::dmPerEyeBuffers(Eye eye, DrawCallInfoDM *call_info)
{
	if (eye == Eye::Left)
	{
		if (transform_applied)
			call_info->eyeBufferPair = &GetHackerDevice()->left_right;
		else
			call_info->eyeBufferPair = &GetHackerDevice()->mono_left_right;

		call_info->monoEyeBufferPair = &GetHackerDevice()->mono_left_right;
	}
	else {
		if (transform_applied)
			call_info->eyeBufferPair = &GetHackerDevice()->right_left;
		else
			call_info->eyeBufferPair = &GetHackerDevice()->mono_right_left;

		call_info->monoEyeBufferPair = &GetHackerDevice()->mono_right_left;
	}
}
void HackerContextDirectMode::dmPerEyeBuffersDispatch(Eye eye, DispatchCallInfoDM* call_info)
{
	if (eye == Eye::Left)
		call_info->eyeBufferPair = &GetHackerDevice()->mono_left_right_cb;
	else
		call_info->eyeBufferPair = &GetHackerDevice()->mono_right_left_cb;

	
	if (mHackerDeviceDM->GetHackerContext() == this) {
		if (mHackerDeviceDM->mono_cb_dirty)
			mHackerDeviceDM->UpdateCBParams();
	}
	else
		cbParamUsed = true;
}
// This function makes sure that the StereoParams and IniParams resources
// remain pinned whenever the game assigns shader resources:
template <void(__stdcall ID3D11DeviceContext::* OrigSetShaderResources)(THIS_
	UINT StartSlot,
	UINT NumViews,
	ID3D11ShaderResourceView* const* ppShaderResourceViews)>
	void HackerContextDirectMode::SetShaderResources(UINT StartSlot, UINT NumViews,
		ID3D11ShaderResourceView* const* ppShaderResourceViews, std::vector<std::pair<HackerShaderResourceView*, Eye>>* shader_resources, ID3D11ShaderResourceView* pCurrentlyBoundBuffer, Eye eye)
{
	ID3D11ShaderResourceView** override_srvs = NULL;
	if (!mHackerDeviceDM)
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

	if (mHackerDeviceDM->mHackerIniResourceView && G->IniParamsReg >= 0) {
		if (NumViews > G->IniParamsReg - StartSlot) {
			LogDebug("  Game attempted to unbind IniParams, pinning in slot %i\n", G->IniParamsReg);
			if (!override_srvs) {
				override_srvs = new ID3D11ShaderResourceView * [NumViews];
				memcpy(override_srvs, ppOrigShaderResourceViews, sizeof(ID3D11ShaderResourceView*) * NumViews);
			}
			override_srvs[G->IniParamsReg - StartSlot] = mHackerDeviceDM->mHackerIniResourceView->mOrigShaderResourceView;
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