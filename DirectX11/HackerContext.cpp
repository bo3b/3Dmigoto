// Wrapper for the ID3D11DeviceContext1.
//
// Object				OS				D3D11 version	Feature level
// ID3D11DeviceContext	Win7			11.0			11.0
// ID3D11DeviceContext1	Platform update	11.1			11.1
// ID3D11DeviceContext2	Win8.1			11.2
// ID3D11DeviceContext3					11.3

// This gives us access to every D3D11 call for a Context, and override the pieces needed.
// Hierarchy:
//  HackerContext <- ID3D11DeviceContext1 <- ID3D11DeviceContext <- ID3D11DeviceChild <- IUnknown

#include "HackerContext.h"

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
#include <algorithm>  
// -----------------------------------------------------------------------------------------------
//#include "HookedRenderTargetView.h"

#include "HackerContextDirectMode.h"
#include "HackerDXGI.h"
HackerContext::HackerContext(ID3D11Device1 *pDevice1, ID3D11DeviceContext1 *pContext1, UINT UAVSlotCount)
	: UAVSlotCount(UAVSlotCount)
{
	mOrigDevice1 = pDevice1;
//	mActualOrigDevice1 = pDevice1;
	mOrigContext1 = pContext1;
	mActualOrigContext1 = pContext1;
	mRealOrigContext1 = pContext1;
	mHackerDevice = NULL;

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

	memset(mCurrentVertexBuffers, 0, sizeof(mCurrentVertexBuffers));
	mCurrentIndexBuffer = 0;
	mCurrentVertexShader = 0;
	//mCurrentVertexShaderHandle = NULL;
	mCurrentPixelShader = 0;
	//mCurrentPixelShaderHandle = NULL;
	mCurrentComputeShader = 0;
	//mCurrentComputeShaderHandle = NULL;
	mCurrentGeometryShader = 0;
	//mCurrentGeometryShaderHandle = NULL;
	mCurrentDomainShader = 0;
	//mCurrentDomainShaderHandle = NULL;
	mCurrentHullShader = 0;
	//mCurrentHullShaderHandle = NULL;
	mCurrentDepthTarget = NULL;
	mCurrentPSUAVStartSlot = 0;
	mCurrentPSNumUAVs = 0;
}


// Save the corresponding HackerDevice, as we need to use it periodically to get
// access to the StereoParams.
void HackerContext::SetHackerDevice(HackerDevice *pDevice)
{
	mHackerDevice = pDevice;
}

HackerDevice* HackerContext::GetHackerDevice()
{
	return mHackerDevice;
}
// Returns the "real" DirectX object. Note that if hooking is enabled calls
// through this object will go back into 3DMigoto, which would then subject
// them to extra logging and any processing 3DMigoto applies, which may be
// undesirable in some cases. This used to cause a crash if a command list
// issued a draw call, since that would then trigger the command list and
// recurse until the stack ran out:
ID3D11DeviceContext1* HackerContext::GetPossiblyHookedOrigContext1(void)
{
	return mRealOrigContext1;
}

// Use this one when you specifically don't want calls through this object to
// ever go back into 3DMigoto. If hooking is disabled this is identical to the
// above, but when hooking this will be the trampoline object instead:
ID3D11DeviceContext1* HackerContext::GetPassThroughOrigContext1(void)
{
	return mOrigContext1;
}
ID3D11DeviceContext1* HackerContext::GetActualPassThroughOrigContext1()
{
	return mActualOrigContext1;
}
ID3D11Device1* HackerContext::GetPassThroughOrigDevice1(void)
{
	return mOrigDevice1;
}
//ID3D11Device1* HackerContext::GetActualPassThroughOrigDevice1()
//{
//	return mActualOrigDevice1;
//}
void HackerContext::HookContext()
{
	// This will install hooks in the original context (if they have not
	// already been installed from a prior context) which will call the
	// equivalent function in this HackerContext. It returns a trampoline
	// interface which we use in place of mOrigContext1 to call the real
	// original context, thereby side stepping the problem that calling the
	// old mOrigContext1 would be hooked and call back into us endlessly:
	mOrigContext1 = hook_context(mOrigContext1, this);
}

// -----------------------------------------------------------------------------


// Records the hash of this shader resource view for later lookup. Returns the
// handle to the resource, but be aware that it no longer has a reference and
// should only be used for map lookups.
ID3D11Resource* HackerContext::RecordResourceViewStats(ID3D11View *view, std::set<uint32_t> *resource_info)
{
	ID3D11Resource *resource = NULL;
	uint32_t orig_hash = 0;

	if (!view)
		return NULL;

	view->GetResource(&resource);
	if (!resource)
		return NULL;

	EnterCriticalSectionPretty(&G->mCriticalSection);

		// We are using the original resource hash for stat collection - things
		// get tricky otherwise
		orig_hash = GetOrigResourceHash(resource);

		resource->Release();

		if (orig_hash)
			resource_info->insert(orig_hash);

	LeaveCriticalSection(&G->mCriticalSection);

	return resource;
}

static ResourceSnapshot SnapshotResource(ID3D11Resource *handle)
{
	uint32_t hash = 0, orig_hash = 0;

	ResourceHandleInfo *info = GetResourceHandleInfo(handle);
	if (info) {
		hash = info->hash;
		orig_hash = info->orig_hash;
	}

	return ResourceSnapshot(handle, hash, orig_hash);
}

void HackerContext::_RecordShaderResourceUsage(ShaderInfoData *shader_info, ID3D11ShaderResourceView *views[D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT])
{
	ID3D11Resource *resource;
	int i;

	for (i = 0; i < D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT; i++) {
		if (views[i]) {
			resource = RecordResourceViewStats(views[i], &G->mShaderResourceInfo);
			if (resource)
				shader_info->ResourceRegisters[i].insert(SnapshotResource(resource));
			views[i]->Release();
		}
	}
}

void HackerContext::RecordPeerShaders(std::set<UINT64> *PeerShaders, UINT64 this_shader_hash)
{
	if (mCurrentVertexShader && mCurrentVertexShader != this_shader_hash)
		PeerShaders->insert(mCurrentVertexShader);

	if (mCurrentHullShader && mCurrentHullShader != this_shader_hash)
		PeerShaders->insert(mCurrentHullShader);

	if (mCurrentDomainShader && mCurrentDomainShader != this_shader_hash)
		PeerShaders->insert(mCurrentDomainShader);

	if (mCurrentGeometryShader && mCurrentGeometryShader != this_shader_hash)
		PeerShaders->insert(mCurrentGeometryShader);

	if (mCurrentPixelShader && mCurrentPixelShader != this_shader_hash)
		PeerShaders->insert(mCurrentPixelShader);
}

ID3D11PixelShader* HackerContext::SwitchPSShader(ID3D11PixelShader* shader)
{
	ID3D11PixelShader* pPixelShader;
	ID3D11ClassInstance* pClassInstances;
	UINT NumClassInstances = 0, i;

	// We can possibly save the need to get the current shader by saving the ClassInstances
	mActualOrigContext1->PSGetShader(&pPixelShader, &pClassInstances, &NumClassInstances);
	mActualOrigContext1->PSSetShader(shader, &pClassInstances, NumClassInstances);

	for (i = 0; i < NumClassInstances; i++)
		pClassInstances[i].Release();

	return pPixelShader;
}

ID3D11VertexShader* HackerContext::SwitchVSShader(ID3D11VertexShader* shader)
{
	ID3D11VertexShader* pVertexShader;
	ID3D11ClassInstance* pClassInstances;
	UINT NumClassInstances = 0, i;

	// We can possibly save the need to get the current shader by saving the ClassInstances
	mActualOrigContext1->VSGetShader(&pVertexShader, &pClassInstances, &NumClassInstances);
	mActualOrigContext1->VSSetShader(shader, &pClassInstances, NumClassInstances);

	for (i = 0; i < NumClassInstances; i++)
		pClassInstances[i].Release();

	return pVertexShader;
}

template <void (__stdcall ID3D11DeviceContext::*GetShaderResources)(THIS_
		UINT StartSlot,
		UINT NumViews,
		ID3D11ShaderResourceView **ppShaderResourceViews)>
void HackerContext::RecordShaderResourceUsage(std::map<UINT64, ShaderInfoData> &ShaderInfo, UINT64 currentShader)
{
	ID3D11ShaderResourceView *views[D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT];
	ShaderInfoData *info;

	(mOrigContext1->*GetShaderResources)(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT, views);

	EnterCriticalSectionPretty(&G->mCriticalSection);

		info = &ShaderInfo[currentShader];
		_RecordShaderResourceUsage(info, views);
		RecordPeerShaders(&info->PeerShaders, currentShader);

	LeaveCriticalSection(&G->mCriticalSection);
}

void HackerContext::RecordGraphicsShaderStats()
{
	ID3D11UnorderedAccessView *uavs[D3D11_1_UAV_SLOT_COUNT]; // DX11: 8, DX11.1: 64
	UINT selectedRenderTargetPos;
	ShaderInfoData *info;
	ID3D11Resource *resource;
	UINT i;
	Profiling::State profiling_state;

	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::start(&profiling_state);

	if (mCurrentVertexShader) {
		RecordShaderResourceUsage<&ID3D11DeviceContext::VSGetShaderResources>
			(G->mVertexShaderInfo, mCurrentVertexShader);
	}

	if (mCurrentHullShader) {
		RecordShaderResourceUsage<&ID3D11DeviceContext::HSGetShaderResources>
			(G->mHullShaderInfo, mCurrentHullShader);
	}

	if (mCurrentDomainShader) {
		RecordShaderResourceUsage<&ID3D11DeviceContext::DSGetShaderResources>
			(G->mDomainShaderInfo, mCurrentDomainShader);
	}

	if (mCurrentGeometryShader) {
		RecordShaderResourceUsage<&ID3D11DeviceContext::GSGetShaderResources>
			(G->mGeometryShaderInfo, mCurrentGeometryShader);
	}

	if (mCurrentPixelShader) {
		// This API is poorly designed, because we have to know the
		// current UAV start slot.
		OMGetRenderTargetsAndUnorderedAccessViews(0, NULL, NULL, mCurrentPSUAVStartSlot, mCurrentPSNumUAVs, uavs);

		RecordShaderResourceUsage<&ID3D11DeviceContext::PSGetShaderResources>
			(G->mPixelShaderInfo, mCurrentPixelShader);

		EnterCriticalSectionPretty(&G->mCriticalSection);
			info = &G->mPixelShaderInfo[mCurrentPixelShader];

			for (selectedRenderTargetPos = 0; selectedRenderTargetPos < mCurrentRenderTargets.size(); ++selectedRenderTargetPos) {
				if (selectedRenderTargetPos >= info->RenderTargets.size())
					info->RenderTargets.push_back(std::set<ResourceSnapshot>());

				info->RenderTargets[selectedRenderTargetPos].insert(SnapshotResource(mCurrentRenderTargets[selectedRenderTargetPos]));
			}

			if (mCurrentDepthTarget)
				info->DepthTargets.insert(SnapshotResource(mCurrentDepthTarget));

			if (mCurrentPSNumUAVs) {
				for (i = 0; i < mCurrentPSNumUAVs; i++) {
					if (uavs[i]) {
						resource = RecordResourceViewStats(uavs[i], &G->mUnorderedAccessInfo);
						if (resource)
							info->UAVs[i + mCurrentPSUAVStartSlot].insert(SnapshotResource(resource));

						uavs[i]->Release();
					}
				}
			}
		LeaveCriticalSection(&G->mCriticalSection);
	}

	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::end(&profiling_state, &Profiling::stat_overhead);
}

void HackerContext::RecordComputeShaderStats()
{
	ID3D11ShaderResourceView *srvs[D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT];
	ID3D11UnorderedAccessView *uavs[D3D11_1_UAV_SLOT_COUNT]; // DX11: 8, DX11.1: 64
	ShaderInfoData *info;
	D3D_FEATURE_LEVEL level = mOrigDevice1->GetFeatureLevel();
	UINT num_uavs = (level >= D3D_FEATURE_LEVEL_11_1 ? D3D11_1_UAV_SLOT_COUNT : D3D11_PS_CS_UAV_REGISTER_COUNT);
	ID3D11Resource *resource;
	UINT i;
	Profiling::State profiling_state;

	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::start(&profiling_state);

	mOrigContext1->CSGetShaderResources(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT, srvs);
	mOrigContext1->CSGetUnorderedAccessViews(0, num_uavs, uavs);

	EnterCriticalSectionPretty(&G->mCriticalSection);

		info = &G->mComputeShaderInfo[mCurrentComputeShader];
		_RecordShaderResourceUsage(info, srvs);

		for (i = 0; i < num_uavs; i++) {
			if (uavs[i]) {
				resource = RecordResourceViewStats(uavs[i], &G->mUnorderedAccessInfo);
				if (resource)
					info->UAVs[i].insert(SnapshotResource(resource));

				uavs[i]->Release();
			}
		}

		if (Profiling::mode == Profiling::Mode::SUMMARY)
			Profiling::end(&profiling_state, &Profiling::stat_overhead);

	LeaveCriticalSection(&G->mCriticalSection);
}

void HackerContext::Delete()
{
	if (mHackerDevice != nullptr) {
		if (mHackerDevice->GetHackerContext() == this) {
			LogInfo("  clearing mHackerDevice->mHackerContext\n");
			mHackerDevice->SetHackerContext(nullptr);
		}
	}
	else
		LogInfo("HackerContext::Release - mHackerDevice is NULL\n");
}

//void HackerContext::BeforeDrawHunting(DrawContext& data)
//{
//	// If we are not hunting shaders, we should skip all of this shader management for a performance bump.
//	//if (G->hunting == HUNTING_MODE_ENABLED)
//	//{
//		
//
//		//if (!G->fix_enabled)
//			//return false;
//
//		//DeferredShaderReplacementBeforeDraw();
//	//}
//
//	//return true;
//}
void HackerContext::ProcessShaderOverride(ShaderOverride* shaderOverride, bool isPixelShader, DrawContext* data)
{
	_ProcessShaderOverride<HackerDevice, HackerContext>(shaderOverride, isPixelShader, data);
}
void HackerContext::ProcessShaderOverrideDM(ShaderOverride* shaderOverride, bool isPixelShader, DrawContext* data)
{
	_ProcessShaderOverride<HackerDeviceDirectMode, HackerContextDirectMode>(shaderOverride, isPixelShader, data);
}
void HackerContext::RecordRenderTargetInfo(ID3D11RenderTargetView *target, UINT view_num)
{
	D3D11_RENDER_TARGET_VIEW_DESC desc;
	ID3D11Resource *resource = NULL;
	uint32_t orig_hash = 0;

	target->GetDesc(&desc);

	LogDebug("  View #%d, Format = %d, Is2D = %d\n",
		view_num, desc.Format, D3D11_RTV_DIMENSION_TEXTURE2D == desc.ViewDimension);

	target->GetResource(&resource);
	if (!resource)
		return;

	EnterCriticalSectionPretty(&G->mCriticalSection);

		// We are using the original resource hash for stat collection - things
		// get tricky otherwise
		orig_hash = GetOrigResourceHash((ID3D11Texture2D *)resource);

		resource->Release();

		if (!resource)
			goto out_unlock;

		mCurrentRenderTargets.push_back(resource);
		G->mVisitedRenderTargets.insert(resource);
		G->mRenderTargetInfo.insert(orig_hash);

out_unlock:
	LeaveCriticalSection(&G->mCriticalSection);
}

void HackerContext::RecordDepthStencil(ID3D11DepthStencilView *target)
{
	D3D11_DEPTH_STENCIL_VIEW_DESC desc;
	ID3D11Resource *resource = NULL;
	uint32_t orig_hash = 0;

	if (!target)
		return;

	target->GetResource(&resource);
	if (!resource)
		return;

	target->GetDesc(&desc);

	EnterCriticalSectionPretty(&G->mCriticalSection);

		// We are using the original resource hash for stat collection - things
		// get tricky otherwise
		orig_hash = GetOrigResourceHash(resource);

		resource->Release();

		mCurrentDepthTarget = resource;
		G->mDepthTargetInfo.insert(orig_hash);

	LeaveCriticalSection(&G->mCriticalSection);
}

//ID3D11VertexShader* HackerContext::SwitchVSShader(ID3D11VertexShader *shader)
//{
//	return _SwitchVSShader<HackerContext>(shader);
//	//ID3D11VertexShader *pVertexShader;
//	//ID3D11ClassInstance *pClassInstances;
//	//UINT NumClassInstances = 0, i;
//
//	//// We can possibly save the need to get the current shader by saving the ClassInstances
//	//mOrigContext1->VSGetShader(&pVertexShader, &pClassInstances, &NumClassInstances);
//	//mOrigContext1->VSSetShader(shader, &pClassInstances, NumClassInstances);
//
//	//for (i = 0; i < NumClassInstances; i++)
//	//	pClassInstances[i].Release();
//
//	//return pVertexShader;
//}
//
//ID3D11PixelShader* HackerContext::SwitchPSShaderDM(ID3D11PixelShader* shader)
//{
//	return _SwitchPSShader<HackerContextDirectMode>(shader);
//}
//
//ID3D11VertexShader* HackerContext::SwitchVSShaderDM(ID3D11VertexShader* shader)
//{
//	return _SwitchVSShader<HackerContextDirectMode>(shader);
//}
//
//ID3D11PixelShader* HackerContext::SwitchPSShader(ID3D11PixelShader *shader)
//{
//	return _SwitchPSShader<HackerContext>(shader);
//	//ID3D11PixelShader *pPixelShader;
//	//ID3D11ClassInstance *pClassInstances;
//	//UINT NumClassInstances = 0, i;
//
//	//// We can possibly save the need to get the current shader by saving the ClassInstances
//	//mOrigContext1->PSGetShader(&pPixelShader, &pClassInstances, &NumClassInstances);
//	//mOrigContext1->PSSetShader(shader, &pClassInstances, NumClassInstances);
//
//	//for (i = 0; i < NumClassInstances; i++)
//	//	pClassInstances[i].Release();
//
//	//return pPixelShader;
//}
void HackerContext::BeforeDrawHunting(DrawContext& data)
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
			if (G->marking_mode == MarkingMode::MONO && mHackerDevice->mStereoHandle)
			{
				LogDebug("  setting separation=0 for hunting\n");

				if (NVAPI_OK != Profiling::NvAPI_Stereo_GetSeparation(mHackerDevice->mStereoHandle, &data.oldSeparation))
					LogDebug("    Stereo_GetSeparation failed.\n");

				NvAPIOverride();
				if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSeparation(mHackerDevice->mStereoHandle, 0))
					LogDebug("    Stereo_SetSeparation failed.\n");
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
#define ENABLE_LEGACY_FILTERS 1
template <class Device, class Context>
void HackerContext::_ProcessShaderOverride(ShaderOverride *shaderOverride, bool isPixelShader, DrawContext *data)
{
	bool use_orig = false;

	LogDebug("  override found for shader\n");

	// We really want to start deprecating all the old filters and switch
	// to using the command list for much greater flexibility. This if()
	// will be optimised out by the compiler, but is here to remind anyone
	// looking at this that we don't want to extend this code further.
	if (ENABLE_LEGACY_FILTERS) {
		// Deprecated: The texture filtering support in the command
		// list can match oD for the depth buffer, which will return
		// negative zero -0.0 if no depth buffer is assigned.
		if (shaderOverride->depth_filter != DepthBufferFilter::NONE) {
			ID3D11DepthStencilView *pDepthStencilView = NULL;

			mOrigContext1->OMGetRenderTargets(0, NULL, &pDepthStencilView);

			// Remember - we are NOT switching to the original shader when the condition is true
			if (shaderOverride->depth_filter == DepthBufferFilter::DEPTH_ACTIVE && !pDepthStencilView) {
				use_orig = true;
			}
			else if (shaderOverride->depth_filter == DepthBufferFilter::DEPTH_INACTIVE && pDepthStencilView) {
				use_orig = true;
			}

			if (pDepthStencilView)
				pDepthStencilView->Release();

			// TODO: Add alternate filter type where the depth
			// buffer state is passed as an input to the shader
		}

		// Deprecated: Partner filtering can already be achieved with
		// the command list with far more flexibility than this allows
		if (shaderOverride->partner_hash) {
			if (isPixelShader) {
				if (mCurrentVertexShader != shaderOverride->partner_hash)
					use_orig = true;
			}
			else {
				if (mCurrentPixelShader != shaderOverride->partner_hash)
					use_orig = true;
			}
		}
	}

	RunCommandList(reinterpret_cast<Device*>(mHackerDevice), reinterpret_cast<Context*>(this), &shaderOverride->command_list, &data->call_info, false);

	if (ENABLE_LEGACY_FILTERS) {
		// Deprecated since the logic can be moved into the shaders with far more flexibility
		if (use_orig) {
			if (isPixelShader) {
				//ShaderReplacementMap::iterator i = lookup_original_shader(mCurrentPixelShaderHandle);
				//if (i != G->mOriginalShaders.end())
				if (mSetPixelShader && mSetPixelShader->mNonFixedShader)
					data->oldPixelShader = SwitchPSShader((ID3D11PixelShader*)mSetPixelShader->mNonFixedShader);
			}
			else {
				//ShaderReplacementMap::iterator i = lookup_original_shader(mCurrentVertexShaderHandle);
				//if (i != G->mOriginalShaders.end())
				if (mSetVertexShader && mSetVertexShader->mNonFixedShader)
					data->oldVertexShader = SwitchVSShader((ID3D11VertexShader*)mSetVertexShader->mNonFixedShader);
			}
		}
	}
}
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
template <class ID3D11Shader, class HackerShader,
	//void(__stdcall ID3D11DeviceContext::*GetShaderVS2013BUGWORKAROUND)(ID3D11Shader**, ID3D11ClassInstance**, UINT*),
	//void(__stdcall ID3D11DeviceContext::*SetShaderVS2013BUGWORKAROUND)(ID3D11Shader*, ID3D11ClassInstance*const*, UINT),
	HRESULT(__stdcall ID3D11Device::*CreateShader)(THIS_
		__in const void *pShaderBytecode,
		__in SIZE_T BytecodeLength,
		__in_opt ID3D11ClassLinkage *pClassLinkage,
		__out_opt ID3D11Shader **ppShader),
	void(__stdcall ID3D11DeviceContext::*OrigSetShaderResources)(UINT StartSlot,
		UINT NumViews,
		ID3D11ShaderResourceView *const *ppShaderResourceViews)
>
ID3D11Shader* HackerContext::DeferredShaderReplacement(HackerShader *shader, bool *pDefer_BindStereo)
{
	ID3D11Shader *patchedShader = ShaderReplacementRegEx<ID3D11Shader, CreateShader>(shader);
	if (patchedShader)
	{
		if (*pDefer_BindStereo) {
			*pDefer_BindStereo = false;
			shader->BindStereoResourcesForShaderFix(mOrigContext1);
		}
	}
	return patchedShader;
}
template <class ID3D11Shader,
	void(__stdcall ID3D11DeviceContext::*GetShaderVS2013BUGWORKAROUND)(ID3D11Shader**, ID3D11ClassInstance**, UINT*),
	void(__stdcall ID3D11DeviceContext::*SetShaderVS2013BUGWORKAROUND)(ID3D11Shader*, ID3D11ClassInstance*const*, UINT)>
	void HackerContext::DeferredShaderReplacementSet(ID3D11Shader *patchedShader)
{
	ID3D11ClassInstance * class_instances[256];
	UINT num_instances = 0;
	ID3D11Shader *orig_shader = NULL;
	unsigned i;
	(mActualOrigContext1->*GetShaderVS2013BUGWORKAROUND)(&orig_shader, class_instances, &num_instances);
	(mActualOrigContext1->*SetShaderVS2013BUGWORKAROUND)(patchedShader, class_instances, num_instances);
	if (orig_shader)
		orig_shader->Release();
	for (i = 0; i < num_instances; i++) {
		if (class_instances[i])
			class_instances[i]->Release();
	}
}
void HackerContext::DeferredShaderReplacementBeforeDraw()
{
	Profiling::State profiling_state;

	if (shader_regex_groups.empty())
		return;

	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::start(&profiling_state);

	if (mSetVertexShader) {
		ID3D11VertexShader* pVertex = DeferredShaderReplacement<ID3D11VertexShader, HackerVertexShader,
			&ID3D11Device::CreateVertexShader,
			&ID3D11DeviceContext::VSSetShaderResources>
			(mSetVertexShader, &defer_BindStereoVertex);
		if (pVertex)
			DeferredShaderReplacementSet<ID3D11VertexShader, &ID3D11DeviceContext::VSGetShader, &ID3D11DeviceContext::VSSetShader>(pVertex);
	}
	if (mSetPixelShader) {
		ID3D11PixelShader* pPixel = DeferredShaderReplacement<ID3D11PixelShader, HackerPixelShader,
			&ID3D11Device::CreatePixelShader,
			&ID3D11DeviceContext::PSSetShaderResources>
			(mSetPixelShader, &defer_BindStereoPixel);
		if (pPixel)
			DeferredShaderReplacementSet<ID3D11PixelShader, &ID3D11DeviceContext::PSGetShader, &ID3D11DeviceContext::PSSetShader>(pPixel);
	}
	if (mSetGeometryShader) {
		ID3D11GeometryShader* pShader = DeferredShaderReplacement<ID3D11GeometryShader, HackerGeometryShader,
			&ID3D11Device::CreateGeometryShader,
			&ID3D11DeviceContext::GSSetShaderResources>
			(mSetGeometryShader, &defer_BindStereoGeometry);
		if (pShader)
			DeferredShaderReplacementSet<ID3D11GeometryShader, &ID3D11DeviceContext::GSGetShader, &ID3D11DeviceContext::GSSetShader>(pShader);
	}
	if (mSetHullShader) {
		ID3D11HullShader* pHullShader = DeferredShaderReplacement<ID3D11HullShader, HackerHullShader,
			&ID3D11Device::CreateHullShader,
			&ID3D11DeviceContext::HSSetShaderResources>
			(mSetHullShader, &defer_BindStereoHull);
		if (pHullShader)
			DeferredShaderReplacementSet<ID3D11HullShader, &ID3D11DeviceContext::HSGetShader, &ID3D11DeviceContext::HSSetShader>(pHullShader);
	}
	if (mSetDomainShader) {
		ID3D11DomainShader* pShader = DeferredShaderReplacement<ID3D11DomainShader, HackerDomainShader,
			&ID3D11Device::CreateDomainShader,
			&ID3D11DeviceContext::DSSetShaderResources>
			(mSetDomainShader, &defer_BindStereoDomain);
		if (pShader)
			DeferredShaderReplacementSet<ID3D11DomainShader, &ID3D11DeviceContext::DSGetShader, &ID3D11DeviceContext::DSSetShader>(pShader);
	}
	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::end(&profiling_state, &Profiling::shaderregex_overhead);
}

void HackerContext::DeferredShaderReplacementBeforeDispatch()
{
	if (shader_regex_groups.empty())
		return;

	if (!mSetComputeShader)
		return;
	ID3D11ComputeShader *patchedShader = ShaderReplacementRegEx<ID3D11ComputeShader, &ID3D11Device::CreateComputeShader>(mSetComputeShader);
	if (patchedShader)
	{
		if (defer_BindStereoCompute) {
			defer_BindStereoCompute = false;
			mSetComputeShader->BindStereoResourcesForShaderFix(mOrigContext1);
		}
		DeferredShaderReplacementSet<ID3D11ComputeShader, &ID3D11DeviceContext::CSGetShader, &ID3D11DeviceContext::CSSetShader>(patchedShader);
	}
}
void HackerContext::StateCleared()
{
	if (mSetVertexShader) {
		mSetVertexShader->ReleaseGeo11();
		mSetVertexShader = nullptr;
	}
	if (mSetPixelShader) {
		mSetPixelShader->ReleaseGeo11();
		mSetPixelShader = nullptr;
	}
	if (mSetGeometryShader) {
		mSetGeometryShader->ReleaseGeo11();
		mSetGeometryShader = nullptr;
	}
	if (mSetDomainShader) {
		mSetDomainShader->ReleaseGeo11();
		mSetDomainShader = nullptr;
	}
	if (mSetHullShader) {
		mSetHullShader->ReleaseGeo11();
		mSetHullShader = nullptr;
	}
	if (mSetComputeShader) {
		mSetComputeShader->ReleaseGeo11();
		mSetComputeShader = nullptr;
	}	
	defer_BindStereoVertex = true;
	defer_BindStereoPixel = true;
	defer_BindStereoHull = true;
	defer_BindStereoGeometry = true;
	defer_BindStereoDomain = true;
	defer_BindStereoCompute = true;
}
void HackerContext::ReleaseBoundResources()
{
	if (mSetVertexShader)
		mSetVertexShader->ReleaseGeo11();
	if (mSetPixelShader)
		mSetPixelShader->ReleaseGeo11();
	if (mSetGeometryShader)
		mSetGeometryShader->ReleaseGeo11();
	if (mSetDomainShader)
		mSetDomainShader->ReleaseGeo11();
	if (mSetHullShader)
		mSetHullShader->ReleaseGeo11();
	if (mSetComputeShader)
		mSetComputeShader->ReleaseGeo11();
}
template<class ID3D11Shader, class HackerShader, void(__stdcall ID3D11DeviceContext::* OrigGetShader)(ID3D11Shader** ppShader, ID3D11ClassInstance** ppClassInstances, UINT* pNumClassInstances)>
void HackerContext::GetShader(ID3D11Shader** ppShader, ID3D11ClassInstance** ppClassInstances,
	UINT* pNumClassInstances, HackerShader* pHackerShader)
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
template<class ID3D11Shader, HRESULT(__stdcall ID3D11Device::* CreateShader)(const void *pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage *pClassLinkage, ID3D11Shader **ppShader)>
ID3D11Shader * HackerContext::ShaderReplacementRegEx(HackerShader * shader)
{
	ID3D11Shader *patched_shader = NULL;
	string asm_text;
	bool patch_regex = false;
	HRESULT hr;
	wstring tagline(L"//");
	vector<::byte> patched_bytecode;
	vector<char> asm_vector;
	bool all_dm = true;

	EnterCriticalSectionPretty(&G->mCriticalSection);

	if (!shader->deferred_replacement_candidate || shader->deferred_replacement_processed)
		goto out_drop;

	// Remember that we have analysed this one so we don't check it again
	// (until config reload) regardless of whether we patch it or not:
	shader->deferred_replacement_processed = true;

	const void* bytecode = nullptr;
	SIZE_T bytecode_size = 0;


	switch (load_shader_regex_cache(shader, shader->mShaderType.c_str(), &patched_bytecode, &tagline, &shader->mShaderRegexReloadPending, G->SHADER_CACHE_PATH, nullptr)) {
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
		break;
	case ShaderRegexCache::NO_CACHE:
		LogInfo("Performing deferred shader analysis on %S %016I64x...\n", shader->mShaderType.c_str(), shader->mHash);

		ID3DBlob *byteCode = shader->byteCode;

		asm_text = BinaryToAsmText(byteCode->GetBufferPointer(),
			byteCode->GetBufferSize(),
			G->patch_cb_offsets,
			G->disassemble_undecipherable_custom_data);
		if (asm_text.empty())
			goto out_drop;

		try {
			patch_regex = apply_shader_regex_groups(&asm_text, shader->mShaderType.c_str(), &shader->shaderModel, shader, &tagline, G->SHADER_CACHE_PATH, nullptr, &all_dm);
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
			for (auto &parse_error : parse_errors)
				LogOverlay(LOG_NOTICE, "%016I64x-%S %S: %s\n",
					shader->mHash, shader->mShaderType.c_str(), tagline.c_str(), parse_error.what());
		}
		catch (const exception &e) {
			LogOverlay(LOG_WARNING, "Error assembling ShaderRegex patched %016I64x-%S\n%S\n%s\n",
				shader->mHash, shader->mShaderType.c_str(), tagline.c_str(), e.what());
			goto out_drop;
		}

		bytecode = patched_bytecode.data();
		bytecode_size = patched_bytecode.size();
		save_shader_regex_cache_bin(shader->mHash, shader->mShaderType.c_str(), bytecode, bytecode_size, G->SHADER_CACHE_PATH);
	}

	hr = (mOrigDevice1->*CreateShader)(bytecode, bytecode_size,
		shader->linkage, &patched_shader);
	if (FAILED(hr)) {
		LogInfo("    *** Creating replacement shader failed\n");
		goto out_drop;
	}
	shader->mShaderFix = true;
	//shader->mNonFixedShader = shader->mOrigShader;
	// Update replacement map so we don't have to repeat this process.
	// Not updating the bytecode in the replaced shader map - we do that
	// elsewhere, but I think that is a bug. Need to untangle that first.
	if (shader->replacement)
		shader->replacement->Release();
	else
		mHackerDevice->migotoResourceCount++;
	shader->replacement = patched_shader;
	shader->infoText = tagline;


	if (shader->mShaderRegexReloadPending)
		shader->mShaderRegexReloadPending = false;
	// Now that we've finished updating our data structures we can drop the
	// critical section before calling into DirectX to bind the replacement
	// shader. This was necessary to avoid a deadlock with the resource
	// release tracker, but that now uses a different lock.
	LeaveCriticalSection(&G->mCriticalSection);

	// And bind the replaced shader in time for this draw call:
	// VSBUGWORKAROUND: VS2013 toolchain has a bug that mistakes a member
	// pointer called "SetShader" for the SetShader we have in
	// HackerContext, even though the member pointer we were passed very
	// clearly points to a member function of ID3D11DeviceContext. VS2015
	// toolchain does not suffer from this bug.
	/*(mOrigContext1->*GetShaderVS2013BUGWORKAROUND)(&orig_shader, class_instances, &num_instances);
	(mOrigContext1->*SetShaderVS2013BUGWORKAROUND)(patched_shader, class_instances, num_instances);
	if (orig_shader)
		orig_shader->Release();
	for (i = 0; i < num_instances; i++) {
		if (class_instances[i])
			class_instances[i]->Release();
	}*/
	return patched_shader;

out_drop:
	if (shader->mShaderRegexReloadPending)
		shader->mShaderRegexReloadPending = false;
	LeaveCriticalSection(&G->mCriticalSection);
	return nullptr;
}
void HackerContext::BeforeDraw(DrawContext &data)
{
	Profiling::State profiling_state;
	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::start(&profiling_state);
	if (G->hunting == HUNTING_MODE_ENABLED)
	{
		BeforeDrawHunting(data);
		if (!G->fix_enabled)
			goto out_profile;

		DeferredShaderReplacementBeforeDraw();
	}
	else
	{
		if (!G->fix_enabled)
			goto out_profile;
		if (G->shader_regex_patch_mode == 0)
			DeferredShaderReplacementBeforeDraw();
	}
	if(mSetVertexShader){
		if (mSetVertexShader->mShaderOverride) {
			data.post_commands[0] = &mSetVertexShader->mShaderOverride->post_command_list;
			ProcessShaderOverride(mSetVertexShader->mShaderOverride, false, &data);
		}
	}

	if (mSetHullShader)
	{
		if (mSetHullShader->mShaderOverride) {
			data.post_commands[1] = &mSetHullShader->mShaderOverride->post_command_list;
			ProcessShaderOverride(mSetHullShader->mShaderOverride, false, &data);
		}
	}
	if (mSetDomainShader)
	{
		if (mSetDomainShader->mShaderOverride) {
			data.post_commands[2] = &mSetDomainShader->mShaderOverride->post_command_list;
			ProcessShaderOverride(mSetDomainShader->mShaderOverride, false, &data);
		}
	}
		
	if (mSetGeometryShader)
	{
		if (mSetGeometryShader->mShaderOverride) {
			data.post_commands[3] = &mSetGeometryShader->mShaderOverride->post_command_list;
			ProcessShaderOverride(mSetGeometryShader->mShaderOverride, false, &data);
		}
	}
	if (mSetPixelShader)
	{
		if (mSetPixelShader->mShaderOverride) {
			data.post_commands[4] = &mSetPixelShader->mShaderOverride->post_command_list;
			ProcessShaderOverride(mSetPixelShader->mShaderOverride, false, &data);
		}
	}
out_profile:
	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::end(&profiling_state, &Profiling::draw_overhead);
}
void HackerContext::AfterDraw(DrawContext &data)
{
	int i;
	Profiling::State profiling_state;
	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::start(&profiling_state);

	if (data.call_info.skip)
		Profiling::skipped_draw_calls++;

	for (i = 0; i < 5; i++) {
		if (data.post_commands[i]) {
			RunCommandList(mHackerDevice, this, data.post_commands[i], &data.call_info, true);
		}
	}

	if (mHackerDevice->mStereoHandle && data.oldSeparation != FLT_MAX) {
		NvAPIOverride();
		if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSeparation(mHackerDevice->mStereoHandle, data.oldSeparation))
			LogDebug("    Stereo_SetSeparation failed.\n");
	}

	if (data.oldVertexShader) {
		ID3D11VertexShader *ret;
		ret = SwitchVSShader(data.oldVertexShader);
		data.oldVertexShader->Release();
		if (ret)
			ret->Release();
	}
	if (data.oldPixelShader) {
		ID3D11PixelShader *ret;
		ret = SwitchPSShader(data.oldPixelShader);
		data.oldPixelShader->Release();
		if (ret)
			ret->Release();
	}

	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::end(&profiling_state, &Profiling::draw_overhead);
}
// -----------------------------------------------------------------------------------------------

ULONG STDMETHODCALLTYPE HackerContext::AddRef(void)
{
	return mOrigContext1->AddRef();
}


// Must set the reference that the HackerDevice uses to null, because otherwise
// we see that dead reference reused in GetImmediateContext, in FC4.

STDMETHODIMP_(ULONG) HackerContext::Release(THIS)
{
	ULONG ulRef = mOrigContext1->Release();
	LogDebug("HackerContext::Release counter=%d, this=%p\n", ulRef, this);

	if (ulRef <= 0)
	{
		LogInfo("  deleting self\n");

		Delete();
		delete this;
		return 0L;
	}
	return ulRef;
}

// In a strange case, Mafia 3 calls this hacky interface with the request for
// the ID3D11DeviceContext.  That's right, it calls to get the exact
// same object that it is using to call.  I swear.

HRESULT STDMETHODCALLTYPE HackerContext::QueryInterface(
	/* [in] */ REFIID riid,
	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject)
{
	LogDebug("HackerContext::QueryInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(riid).c_str());

	if (ppvObject && IsEqualIID(riid, IID_HackerContext)) {
		// This is a special case - only 3DMigoto itself should know
		// this IID, so this is us checking if it has a HackerContext.
		// There's no need to call through to DX for this one.
		AddRef();
		*ppvObject = this;
		return S_OK;
	}

	HRESULT hr = mOrigContext1->QueryInterface(riid, ppvObject);
	if (FAILED(hr))
	{
		LogDebug("  failed result = %x for %p\n", hr, ppvObject);
		return hr;
	}

	// To avoid letting the game bypass our hooked object, we need to return the 
	// HackerContext/this in this case.
	if (riid == __uuidof(ID3D11DeviceContext))
	{
		*ppvObject = this;
		LogDebug("  return HackerContext(%s@%p) wrapper of %p\n", type_name(this), this, mOrigContext1);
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
		*ppvObject = this;
		LogDebug("  return HackerContext(%s@%p) wrapper of %p\n", type_name(this), this, ppvObject);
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

STDMETHODIMP_(void) HackerContext::GetDevice(THIS_
	/* [annotation] */
	__out  ID3D11Device **ppDevice)
{
	LogDebug("HackerContext::GetDevice(%s@%p) returns %p\n", type_name(this), this, mHackerDevice);

	// Fix ref counting bug that slowly eats away at the device until we
	// crash. In FC4 this can happen after about 10 minutes, or when
	// running in windowed mode during launch.
	
	// Follow our rule of always calling the original call first to ensure that
	// any side-effects (including ref counting) are activated.
	mOrigContext1->GetDevice(ppDevice);

	// Return our wrapped device though.
	if (!(G->enable_hooks & EnableHooks::DEVICE))
		*ppDevice = mHackerDevice;
}

STDMETHODIMP HackerContext::GetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__inout  UINT *pDataSize,
	/* [annotation] */
	__out_bcount_opt(*pDataSize)  void *pData)
{
	LogDebug("HackerContext::GetPrivateData(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigContext1->GetPrivateData(guid, pDataSize, pData);
	LogDebug("  returns result = %x, DataSize = %d\n", hr, *pDataSize);

	return hr;
}

STDMETHODIMP HackerContext::SetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in  UINT DataSize,
	/* [annotation] */
	__in_bcount_opt(DataSize)  const void *pData)
{
	LogInfo("HackerContext::SetPrivateData(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());
	LogInfo("  DataSize = %d\n", DataSize);

	HRESULT hr = mOrigContext1->SetPrivateData(guid, DataSize, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

STDMETHODIMP HackerContext::SetPrivateDataInterface(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in_opt  const IUnknown *pData)
{
	LogInfo("HackerContext::SetPrivateDataInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigContext1->SetPrivateDataInterface(guid, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

// -----------------------------------------------------------------------------------------------

// ******************* ID3D11DeviceContext interface

// These first routines all the boilerplate ones that just pass through to the original context.
// They need to be here in order to pass along the calls, since there is no proper object where
// it would normally go to the superclass. 

STDMETHODIMP_(void) HackerContext::VSSetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__in_ecount(NumBuffers) ID3D11Buffer *const *ppConstantBuffers)
{
		mOrigContext1->VSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

bool HackerContext::MapDenyCPURead(
	ID3D11Resource *pResource,
	UINT Subresource,
	D3D11_MAP MapType,
	UINT MapFlags,
	D3D11_MAPPED_SUBRESOURCE *pMappedResource)
{
	uint32_t hash;
	TextureOverrideMap::iterator i;

	// Currently only replacing first subresource to simplify map type, and
	// only on read access as it is unclear how to handle a read/write access.
	if (Subresource != 0)
		return false;

	if (G->mTextureOverrideMap.empty())
		return false;

	EnterCriticalSectionPretty(&G->mCriticalSection);
		hash = GetResourceHash(pResource);
	LeaveCriticalSection(&G->mCriticalSection);

	i = lookup_textureoverride(hash);
	if (i == G->mTextureOverrideMap.end())
		return false;

	return i->second.begin()->deny_cpu_read;
}

void HackerContext::TrackAndDivertMap(HRESULT map_hr, ID3D11Resource *pResource,
		UINT Subresource, D3D11_MAP MapType, UINT MapFlags,
		D3D11_MAPPED_SUBRESOURCE *pMappedResource)
{
	D3D11_RESOURCE_DIMENSION dim;
	ID3D11Buffer *buf = NULL;
	ID3D11Texture1D *tex1d = NULL;
	ID3D11Texture2D *tex2d = NULL;
	ID3D11Texture3D *tex3d = NULL;
	D3D11_BUFFER_DESC buf_desc;
	D3D11_TEXTURE1D_DESC tex1d_desc;
	D3D11_TEXTURE2D_DESC tex2d_desc;
	D3D11_TEXTURE3D_DESC tex3d_desc;
	MappedResourceInfo *map_info = NULL;
	void *replace = NULL;
	bool divertable = false, divert = false, track = false;
	bool write = false, read = false, deny = false;
	Profiling::State profiling_state;

	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::start(&profiling_state);

	if (FAILED(map_hr) || !pResource || !pMappedResource || !pMappedResource->pData)
		goto out_profile;

	switch (MapType) {
		case D3D11_MAP_READ_WRITE:
			read = true;
			// Fall through
		case D3D11_MAP_WRITE_DISCARD:
			divertable = true;
			// Fall through
		case D3D11_MAP_WRITE:
		case D3D11_MAP_WRITE_NO_OVERWRITE:
			write = true;
			// We can't divert these last two since we have no way
			// to know which addresses the application wrote to,
			// and trying anyway crashes FC4. We still need the
			// hash tracking code to run on these though (necessary
			// for FC4), so we still go ahead and track the
			// mapping. We might actually be able to get rid of
			// diverting altogether for all these and only use
			// tracking - seems like it might be safe to read from
			// all these IO mapped addresses, but not sure about
			// performance or if there might be any unintended
			// consequences like uninitialised data:
			divert = track = MapTrackResourceHashUpdate(pResource, Subresource);
			break;

		case D3D11_MAP_READ:
			read = divertable = true;
			divert = deny = MapDenyCPURead(pResource, Subresource, MapType, MapFlags, pMappedResource);
			break;
	}

	if (!track && !divert)
		goto out_profile;

	map_info = &mMappedResources[pResource];
	map_info->mapped_writable = write;
	memcpy(&map_info->map, pMappedResource, sizeof(D3D11_MAPPED_SUBRESOURCE));

	if (!divertable || !divert)
		goto out_profile;

	pResource->GetType(&dim);
	switch (dim) {
		case D3D11_RESOURCE_DIMENSION_BUFFER:
			buf = (ID3D11Buffer*)pResource;
			buf->GetDesc(&buf_desc);
			map_info->size = buf_desc.ByteWidth;
			break;
		case D3D11_RESOURCE_DIMENSION_TEXTURE1D:
			tex1d = (ID3D11Texture1D*)pResource;
			tex1d->GetDesc(&tex1d_desc);
			map_info->size = dxgi_format_size(tex1d_desc.Format) * tex1d_desc.Width;
			break;
		case D3D11_RESOURCE_DIMENSION_TEXTURE2D:
			tex2d = (ID3D11Texture2D*)pResource;
			tex2d->GetDesc(&tex2d_desc);
			map_info->size = pMappedResource->RowPitch * tex2d_desc.Height;
			break;
		case D3D11_RESOURCE_DIMENSION_TEXTURE3D:
			tex3d = (ID3D11Texture3D*)pResource;
			tex3d->GetDesc(&tex3d_desc);
			map_info->size = pMappedResource->DepthPitch * tex3d_desc.Depth;
			break;
		default:
			goto out_profile;
	}

	replace = malloc(map_info->size);
	if (!replace) {
		LogInfo("TrackAndDivertMap out of memory\n");
		goto out_profile;
	}

	if (read && !deny)
		memcpy(replace, pMappedResource->pData, map_info->size);
	else
		memset(replace, 0, map_info->size);

	map_info->orig_pData = pMappedResource->pData;
	map_info->map.pData = replace;
	pMappedResource->pData = replace;

out_profile:
	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::end(&profiling_state, &Profiling::map_overhead);
}

void HackerContext::TrackAndDivertUnmap(ID3D11Resource *pResource, UINT Subresource)
{
	MappedResources::iterator i;
	MappedResourceInfo *map_info = NULL;
	Profiling::State profiling_state;

	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::start(&profiling_state);

	if (mMappedResources.empty())
		goto out_profile;

	i = mMappedResources.find(pResource);
	if (i == mMappedResources.end())
		goto out_profile;
	map_info = &i->second;

	if (G->track_texture_updates == 1 && Subresource == 0 && map_info->mapped_writable)
		UpdateResourceHashFromCPU(pResource, map_info->map.pData, map_info->map.RowPitch, map_info->map.DepthPitch);

	if (map_info->orig_pData) {
		// TODO: Measure performance vs. not diverting:
		if (map_info->mapped_writable)
			memcpy(map_info->orig_pData, map_info->map.pData, map_info->size);

		free(map_info->map.pData);
	}

	mMappedResources.erase(i);

out_profile:
	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::end(&profiling_state, &Profiling::map_overhead);
}

STDMETHODIMP HackerContext::Map(THIS_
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
	HRESULT	hr = mOrigContext1->Map(pResource, Subresource, MapType, MapFlags, pMappedResource);
	TrackAndDivertMap(hr, pResource, Subresource, MapType, MapFlags, pMappedResource);
	return hr;
}

STDMETHODIMP_(void) HackerContext::Unmap(THIS_
	/* [annotation] */
	__in ID3D11Resource *pResource,
	/* [annotation] */
	__in  UINT Subresource)
{
	TrackAndDivertUnmap(pResource, Subresource);
	mOrigContext1->Unmap(pResource, Subresource);
}

STDMETHODIMP_(void) HackerContext::PSSetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__in_ecount(NumBuffers) ID3D11Buffer *const *ppConstantBuffers)
{
	mOrigContext1->PSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContext::IASetInputLayout(THIS_
	/* [annotation] */
	__in_opt ID3D11InputLayout *pInputLayout)
{
	 mOrigContext1->IASetInputLayout(pInputLayout);
}

STDMETHODIMP_(void) HackerContext::IASetVertexBuffers(THIS_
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

	 if (G->hunting == HUNTING_MODE_ENABLED) {
		EnterCriticalSectionPretty(&G->mCriticalSection);
		for (UINT i = StartSlot; (i < StartSlot + NumBuffers) && (i < D3D11_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT); i++) {
			if (ppVertexBuffers && ppVertexBuffers[i]) {
				mCurrentVertexBuffers[i] = GetResourceHash(ppVertexBuffers[i]);
				G->mVisitedVertexBuffers.insert(mCurrentVertexBuffers[i]);
			} else
				mCurrentVertexBuffers[i] = 0;
		}
		LeaveCriticalSection(&G->mCriticalSection);
	 }
}

STDMETHODIMP_(void) HackerContext::GSSetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__in_ecount(NumBuffers) ID3D11Buffer *const *ppConstantBuffers)
{
	 mOrigContext1->GSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContext::GSSetShader(THIS_
	/* [annotation] */
	__in_opt ID3D11GeometryShader *pShader,
	/* [annotation] */
	__in_ecount_opt(NumClassInstances) ID3D11ClassInstance *const *ppClassInstances,
	UINT NumClassInstances)
{
	HackerGeometryShader* pNewShader = reinterpret_cast<HackerGeometryShader*>(pShader);
	if (pNewShader)
		pNewShader->AddRefGeo11();
	if (mSetGeometryShader)
		mSetGeometryShader->ReleaseGeo11();
	mSetGeometryShader = pNewShader;
	mOrigContext1->GSSetShader(SetShader<ID3D11GeometryShader, HackerGeometryShader, &ID3D11DeviceContext::GSSetShader>
		(mSetGeometryShader, ppClassInstances, NumClassInstances,
			&G->mVisitedGeometryShaders,
			G->mSelectedGeometryShader,
			&mCurrentGeometryShader), ppClassInstances, NumClassInstances);
	if (mSetGeometryShader)
	{
		if (mSetGeometryShader->mShaderFix) {
			if (defer_BindStereoGeometry)
			{
				defer_BindStereoGeometry = false;
				mSetGeometryShader->BindStereoResourcesForShaderFix(mOrigContext1);
			}
		}
	}
}

STDMETHODIMP_(void) HackerContext::IASetPrimitiveTopology(THIS_
	/* [annotation] */
	__in D3D11_PRIMITIVE_TOPOLOGY Topology)
{
	 mOrigContext1->IASetPrimitiveTopology(Topology);
}

STDMETHODIMP_(void) HackerContext::VSSetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__in_ecount(NumSamplers) ID3D11SamplerState *const *ppSamplers)
{
	mOrigContext1->VSSetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContext::PSSetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__in_ecount(NumSamplers) ID3D11SamplerState *const *ppSamplers)
{
	mOrigContext1->PSSetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContext::Begin(THIS_
	/* [annotation] */
	__in  ID3D11Asynchronous *pAsync)
{
	mOrigContext1->Begin(pAsync);
}

STDMETHODIMP_(void) HackerContext::End(THIS_
	/* [annotation] */
	__in  ID3D11Asynchronous *pAsync)
{
	 mOrigContext1->End(pAsync);
}

STDMETHODIMP HackerContext::GetData(THIS_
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

STDMETHODIMP_(void) HackerContext::SetPredication(THIS_
	/* [annotation] */
	__in_opt ID3D11Predicate *pPredicate,
	/* [annotation] */
	__in  BOOL PredicateValue)
{
	return mOrigContext1->SetPredication(pPredicate, PredicateValue);
}

STDMETHODIMP_(void) HackerContext::GSSetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__in_ecount(NumViews) ID3D11ShaderResourceView *const *ppShaderResourceViews)
{
	SetShaderResources<&ID3D11DeviceContext::GSSetShaderResources>(StartSlot, NumViews, ppShaderResourceViews);
}

STDMETHODIMP_(void) HackerContext::GSSetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__in_ecount(NumSamplers) ID3D11SamplerState *const *ppSamplers)
{
	mOrigContext1->GSSetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContext::OMSetBlendState(THIS_
	/* [annotation] */
	__in_opt  ID3D11BlendState *pBlendState,
	/* [annotation] */
	__in_opt  const FLOAT BlendFactor[4],
	/* [annotation] */
	__in  UINT SampleMask)
{
	 mOrigContext1->OMSetBlendState(pBlendState, BlendFactor, SampleMask);
}

STDMETHODIMP_(void) HackerContext::OMSetDepthStencilState(THIS_
	/* [annotation] */
	__in_opt  ID3D11DepthStencilState *pDepthStencilState,
	/* [annotation] */
	__in  UINT StencilRef)
{
	mOrigContext1->OMSetDepthStencilState(pDepthStencilState, StencilRef);
}

STDMETHODIMP_(void) HackerContext::SOSetTargets(THIS_
	/* [annotation] */
	__in_range(0, D3D11_SO_BUFFER_SLOT_COUNT)  UINT NumBuffers,
	/* [annotation] */
	__in_ecount_opt(NumBuffers)  ID3D11Buffer *const *ppSOTargets,
	/* [annotation] */
	__in_ecount_opt(NumBuffers)  const UINT *pOffsets)
{
	 mOrigContext1->SOSetTargets(NumBuffers, ppSOTargets, pOffsets);
}

//void HackerContext::AfterDraw(DrawContext& data)
//{
//	_AfterDraw<HackerDevice, HackerContext>(data);
//}

//void HackerContext::AfterDrawDM(DrawContext& data)
//{
//	_AfterDraw<HackerDeviceDirectMode, HackerContextDirectMode>(data);
//}

bool HackerContext::BeforeDispatch(DispatchContext *context)
{
	if (G->hunting == HUNTING_MODE_ENABLED) {
		if (G->DumpUsage)
			RecordComputeShaderStats();

		if (mCurrentComputeShader == G->mSelectedComputeShader) {
			if (G->marking_mode == MarkingMode::SKIP)
				return false;
		}

		if (!G->fix_enabled)
			return true;

		DeferredShaderReplacementBeforeDispatch();
	}
	else {
		if (!G->fix_enabled)
			return true;
		if (G->shader_regex_patch_mode == 0)
			DeferredShaderReplacementBeforeDispatch();
	}
	// Override settings?
	if (mSetComputeShader)
	{
		if (mSetComputeShader->mShaderOverride) {
			context->post_commands = &mSetComputeShader->mShaderOverride->post_command_list;
			// XXX: Not using ProcessShaderOverride() as a
			// lot of it's logic doesn't really apply to
			// compute shaders. The main thing we care
			// about is the command list, so just run that:
			RunCommandList(mHackerDevice, this, &mSetComputeShader->mShaderOverride->command_list, &context->call_info, false);
			return !context->call_info.skip;
		}
	}
	return true;
}
void HackerContext::AfterDispatch(DispatchContext* context)
{
	_AfterDispatch<HackerDevice, HackerContext>(context);
}
void HackerContext::AfterDispatchDM(DispatchContext* context)
{
	_AfterDispatch<HackerDeviceDirectMode, HackerContextDirectMode>(context);
}
template<class Device, class Context>
void HackerContext::_AfterDispatch(DispatchContext *context)
{
	if (context->post_commands)
		RunCommandList(reinterpret_cast<Device*>(mHackerDevice), reinterpret_cast<Context*>(this), context->post_commands, &context->call_info, true);
}

STDMETHODIMP_(void) HackerContext::Dispatch(THIS_
	/* [annotation] */
	__in  UINT ThreadGroupCountX,
	/* [annotation] */
	__in  UINT ThreadGroupCountY,
	/* [annotation] */
	__in  UINT ThreadGroupCountZ)
{
	DispatchContext context{ThreadGroupCountX, ThreadGroupCountY, ThreadGroupCountZ };
	if (BeforeDispatch(&context))
		mOrigContext1->Dispatch(ThreadGroupCountX, ThreadGroupCountY, ThreadGroupCountZ);
	else
		Profiling::skipped_draw_calls++;
	AfterDispatch(&context);
}

STDMETHODIMP_(void) HackerContext::DispatchIndirect(THIS_
	/* [annotation] */
	__in  ID3D11Buffer *pBufferForArgs,
	/* [annotation] */
	__in  UINT AlignedByteOffsetForArgs)
{
	DispatchContext context{&pBufferForArgs, AlignedByteOffsetForArgs};

	if (BeforeDispatch(&context))
		mOrigContext1->DispatchIndirect(pBufferForArgs, AlignedByteOffsetForArgs);
	else
		Profiling::skipped_draw_calls++;

	AfterDispatch(&context);
}

STDMETHODIMP_(void) HackerContext::RSSetState(THIS_
	/* [annotation] */
	__in_opt  ID3D11RasterizerState *pRasterizerState)
{
	mOrigContext1->RSSetState(pRasterizerState);
}

STDMETHODIMP_(void) HackerContext::RSSetViewports(THIS_
	/* [annotation] */
	__in_range(0, D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE)  UINT NumViewports,
	/* [annotation] */
	__in_ecount_opt(NumViewports)  const D3D11_VIEWPORT *pViewports)
{
	mOrigContext1->RSSetViewports(NumViewports, pViewports);
}

STDMETHODIMP_(void) HackerContext::RSSetScissorRects(THIS_
	/* [annotation] */
	__in_range(0, D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE)  UINT NumRects,
	/* [annotation] */
	__in_ecount_opt(NumRects)  const D3D11_RECT *pRects)
{
	 mOrigContext1->RSSetScissorRects(NumRects, pRects);
}

/*
 * Used for CryEngine games like Lichdom that copy a 2D rectangle from the
 * colour render target to a texture as an input for transparent refraction
 * effects. Expands the rectange to the full width.
 */
bool HackerContext::ExpandRegionCopy(ID3D11Resource *pDstResource, UINT DstX,
		UINT DstY, ID3D11Resource *pSrcResource, const D3D11_BOX *pSrcBox,
		UINT *replaceDstX, D3D11_BOX *replaceBox)
{
	ID3D11Texture2D *srcTex = (ID3D11Texture2D*)pSrcResource;
	ID3D11Texture2D *dstTex = (ID3D11Texture2D*)pDstResource;
	D3D11_TEXTURE2D_DESC srcDesc, dstDesc;
	D3D11_RESOURCE_DIMENSION srcDim, dstDim;
	uint32_t srcHash, dstHash;
	TextureOverrideMap::iterator i;

	if (!pSrcResource || !pDstResource || !pSrcBox)
		return false;

	pSrcResource->GetType(&srcDim);
	pDstResource->GetType(&dstDim);
	if (srcDim != dstDim || srcDim != D3D11_RESOURCE_DIMENSION_TEXTURE2D)
		return false;

	srcTex->GetDesc(&srcDesc);
	dstTex->GetDesc(&dstDesc);
	EnterCriticalSectionPretty(&G->mCriticalSection);
		srcHash = GetResourceHash(srcTex);
		dstHash = GetResourceHash(dstTex);
	LeaveCriticalSection(&G->mCriticalSection);

	LogDebug("CopySubresourceRegion %08lx (%u:%u x %u:%u / %u x %u) -> %08lx (%u x %u / %u x %u)\n",
			srcHash, pSrcBox->left, pSrcBox->right, pSrcBox->top, pSrcBox->bottom, srcDesc.Width, srcDesc.Height, 
			dstHash, DstX, DstY, dstDesc.Width, dstDesc.Height);

	i = lookup_textureoverride(dstHash);
	if (i == G->mTextureOverrideMap.end())
		return false;

	if (!i->second.begin()->expand_region_copy)
		return false;

	memcpy(replaceBox, pSrcBox, sizeof(D3D11_BOX));
	*replaceDstX = 0;
	replaceBox->left = 0;
	replaceBox->right = dstDesc.Width;

	return true;
}

STDMETHODIMP_(void) HackerContext::CopySubresourceRegion(THIS_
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
	D3D11_BOX replaceSrcBox;
	UINT replaceDstX = DstX;

	if (G->hunting && G->track_texture_updates != 2) { // Any hunting mode - want to catch hash contamination even while soft disabled
		MarkResourceHashContaminated(pDstResource, DstSubresource, pSrcResource, SrcSubresource, 'S', DstX, DstY, DstZ, pSrcBox);
	}

	if (ExpandRegionCopy(pDstResource, DstX, DstY, pSrcResource, pSrcBox, &replaceDstX, &replaceSrcBox))
		pSrcBox = &replaceSrcBox;

	mOrigContext1->CopySubresourceRegion(pDstResource, DstSubresource, replaceDstX, DstY, DstZ,
		pSrcResource, SrcSubresource, pSrcBox);

	// We only update the destination resource hash when the entire
	// subresource 0 is updated and pSrcBox is NULL. We could check if the
	// pSrcBox fills the entire resource, but if the game is using pSrcBox
	// it stands to reason that it won't always fill the entire resource
	// and the hashes might be less predictable. Possibly something to
	// enable as an option in the future if there is a proven need.
	if (G->track_texture_updates == 1 && DstSubresource == 0 && DstX == 0 && DstY == 0 && DstZ == 0 && pSrcBox == NULL)
		PropagateResourceHash(pDstResource, pSrcResource);
}

STDMETHODIMP_(void) HackerContext::CopyResource(THIS_
	/* [annotation] */
	__in  ID3D11Resource* pDstResource,
	/* [annotation] */
	__in  ID3D11Resource* pSrcResource)
{
	if (G->hunting && G->track_texture_updates != 2) { // Any hunting mode - want to catch hash contamination even while soft disabled
		MarkResourceHashContaminated(pDstResource, 0, pSrcResource, 0, 'C', 0, 0, 0, NULL);
	}

	mOrigContext1->CopyResource(pDstResource, pSrcResource);

	if (G->track_texture_updates == 1)
		PropagateResourceHash(pDstResource, pSrcResource);
}

STDMETHODIMP_(void) HackerContext::UpdateSubresource(THIS_
	/* [annotation] */
	__in  ID3D11Resource* pDstResource,
	/* [annotation] */
	__in  UINT DstSubresource,
	/* [annotation] */
	__in_opt  const D3D11_BOX* pDstBox,
	/* [annotation] */
	__in  const void* pSrcData,
	/* [annotation] */
	__in  UINT SrcRowPitch,
	/* [annotation] */
	__in  UINT SrcDepthPitch)
{
	if (G->hunting && G->track_texture_updates != 2) { // Any hunting mode - want to catch hash contamination even while soft disabled
		MarkResourceHashContaminated(pDstResource, DstSubresource, NULL, 0, 'U', 0, 0, 0, NULL);
	}

	mOrigContext1->UpdateSubresource(pDstResource, DstSubresource, pDstBox, pSrcData, SrcRowPitch,
		SrcDepthPitch);

	// We only update the destination resource hash when the entire
	// subresource 0 is updated and pDstBox is NULL. We could check if the
	// pDstBox fills the entire resource, but if the game is using pDstBox
	// it stands to reason that it won't always fill the entire resource
	// and the hashes might be less predictable. Possibly something to
	// enable as an option in the future if there is a proven need.
	if (G->track_texture_updates == 1 && DstSubresource == 0 && pDstBox == NULL)
		UpdateResourceHashFromCPU(pDstResource, pSrcData, SrcRowPitch, SrcDepthPitch);
}

STDMETHODIMP_(void) HackerContext::CopyStructureCount(THIS_
	/* [annotation] */
	__in  ID3D11Buffer* pDstBuffer,
	/* [annotation] */
	__in  UINT DstAlignedByteOffset,
	/* [annotation] */
	__in  ID3D11UnorderedAccessView* pSrcView)
{
	mOrigContext1->CopyStructureCount(pDstBuffer, DstAlignedByteOffset, pSrcView);
}

STDMETHODIMP_(void) HackerContext::ClearUnorderedAccessViewUint(THIS_
	/* [annotation] */
	__in  ID3D11UnorderedAccessView* pUnorderedAccessView,
	/* [annotation] */
	__in  const UINT Values[4])
{
	RunViewCommandList(mHackerDevice, this, &G->clear_uav_uint_command_list, pUnorderedAccessView, false);
	mOrigContext1->ClearUnorderedAccessViewUint(pUnorderedAccessView, Values);
	RunViewCommandList(mHackerDevice, this, &G->post_clear_uav_uint_command_list, pUnorderedAccessView, true);
}

STDMETHODIMP_(void) HackerContext::ClearUnorderedAccessViewFloat(THIS_
	/* [annotation] */
	__in  ID3D11UnorderedAccessView* pUnorderedAccessView,
	/* [annotation] */
	__in  const FLOAT Values[4])
{
	RunViewCommandList(mHackerDevice, this, &G->clear_uav_float_command_list, pUnorderedAccessView, false);
	mOrigContext1->ClearUnorderedAccessViewFloat(pUnorderedAccessView, Values);
	RunViewCommandList(mHackerDevice, this, &G->post_clear_uav_float_command_list, pUnorderedAccessView, true);
}

STDMETHODIMP_(void) HackerContext::ClearDepthStencilView(THIS_
	/* [annotation] */
	__in  ID3D11DepthStencilView* pDepthStencilView,
	/* [annotation] */
	__in  UINT ClearFlags,
	/* [annotation] */
	__in  FLOAT Depth,
	/* [annotation] */
	__in  UINT8 Stencil)
{
	RunViewCommandList(mHackerDevice, this, &G->clear_dsv_command_list, pDepthStencilView, false);
	mOrigContext1->ClearDepthStencilView(pDepthStencilView, ClearFlags, Depth, Stencil);
	RunViewCommandList(mHackerDevice, this, &G->post_clear_dsv_command_list, pDepthStencilView, true);
}

STDMETHODIMP_(void) HackerContext::GenerateMips(THIS_
	/* [annotation] */
	__in  ID3D11ShaderResourceView* pShaderResourceView)
{
	mOrigContext1->GenerateMips(pShaderResourceView);
}

STDMETHODIMP_(void) HackerContext::SetResourceMinLOD(THIS_
	/* [annotation] */
	__in  ID3D11Resource* pResource,
	FLOAT MinLOD)
{
	mOrigContext1->SetResourceMinLOD(pResource, MinLOD);
}

STDMETHODIMP_(FLOAT) HackerContext::GetResourceMinLOD(THIS_
	/* [annotation] */
	__in  ID3D11Resource* pResource)
{
	FLOAT ret = mOrigContext1->GetResourceMinLOD(pResource);

	return ret;
}

STDMETHODIMP_(void) HackerContext::ResolveSubresource(THIS_
	/* [annotation] */
	__in  ID3D11Resource* pDstResource,
	/* [annotation] */
	__in  UINT DstSubresource,
	/* [annotation] */
	__in  ID3D11Resource* pSrcResource,
	/* [annotation] */
	__in  UINT SrcSubresource,
	/* [annotation] */
	__in  DXGI_FORMAT Format)
{
	mOrigContext1->ResolveSubresource(pDstResource, DstSubresource, pSrcResource, SrcSubresource,
		Format);
}

STDMETHODIMP_(void) HackerContext::ExecuteCommandList(THIS_
	/* [annotation] */
	__in  ID3D11CommandList *pCommandList,
	BOOL RestoreContextState)
{
	if (G->deferred_contexts_enabled)
		mOrigContext1->ExecuteCommandList(pCommandList, RestoreContextState);

	if (!RestoreContextState) {
		// This is equivalent to calling ClearState() afterwards, so we
		// need to rebind the 3DMigoto resources now. See also
		// FinishCommandList's RestoreDeferredContextState:
		StateCleared();
		//Bind3DMigotoResources();
	}
}

STDMETHODIMP_(void) HackerContext::HSSetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__in_ecount(NumViews)  ID3D11ShaderResourceView *const *ppShaderResourceViews)
{
	SetShaderResources<&ID3D11DeviceContext::HSSetShaderResources>(StartSlot, NumViews, ppShaderResourceViews);
}

STDMETHODIMP_(void) HackerContext::HSSetShader(THIS_
	/* [annotation] */
	__in_opt  ID3D11HullShader *pHullShader,
	/* [annotation] */
	__in_ecount_opt(NumClassInstances)  ID3D11ClassInstance *const *ppClassInstances,
	UINT NumClassInstances)
{
	HackerHullShader* pNewShader = reinterpret_cast<HackerHullShader*>(pHullShader);
	if (pNewShader)
		pNewShader->AddRefGeo11();
	if (mSetHullShader)
		mSetHullShader->ReleaseGeo11();
	mSetHullShader = pNewShader;
	mOrigContext1->HSSetShader(SetShader<ID3D11HullShader, HackerHullShader, &ID3D11DeviceContext::HSSetShader>
		(mSetHullShader, ppClassInstances, NumClassInstances,
			&G->mVisitedHullShaders,
			G->mSelectedHullShader,
			&mCurrentHullShader), ppClassInstances, NumClassInstances);
	if (mSetHullShader)
	{
		if (mSetHullShader->mShaderFix) {
			if (defer_BindStereoHull)
			{
				defer_BindStereoHull = false;
				mSetHullShader->BindStereoResourcesForShaderFix(mOrigContext1);
			}
		}
	}
}

STDMETHODIMP_(void) HackerContext::HSSetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__in_ecount(NumSamplers)  ID3D11SamplerState *const *ppSamplers)
{
	mOrigContext1->HSSetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContext::HSSetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__in_ecount(NumBuffers)  ID3D11Buffer *const *ppConstantBuffers)
{
	 mOrigContext1->HSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContext::DSSetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__in_ecount(NumViews)  ID3D11ShaderResourceView *const *ppShaderResourceViews)
{
	SetShaderResources<&ID3D11DeviceContext::DSSetShaderResources>(StartSlot, NumViews, ppShaderResourceViews);
}

STDMETHODIMP_(void) HackerContext::DSSetShader(THIS_
	/* [annotation] */
	__in_opt  ID3D11DomainShader *pDomainShader,
	/* [annotation] */
	__in_ecount_opt(NumClassInstances)  ID3D11ClassInstance *const *ppClassInstances,
	UINT NumClassInstances)
{
	HackerDomainShader* pNewShader = reinterpret_cast<HackerDomainShader*>(pDomainShader);
	if (pNewShader)
		pNewShader->AddRefGeo11();
	if (mSetDomainShader)
		mSetDomainShader->ReleaseGeo11();
	mSetDomainShader = pNewShader;
	mOrigContext1->DSSetShader(SetShader<ID3D11DomainShader, HackerDomainShader, &ID3D11DeviceContext::DSSetShader>
		(mSetDomainShader, ppClassInstances, NumClassInstances,
			&G->mVisitedDomainShaders,
			G->mSelectedDomainShader,
			&mCurrentDomainShader), ppClassInstances, NumClassInstances);
	if (mSetDomainShader)
	{
		if (mSetDomainShader->mShaderFix) {
			if (defer_BindStereoDomain)
			{
				defer_BindStereoDomain = false;
				mSetDomainShader->BindStereoResourcesForShaderFix(mOrigContext1);
			}
		}
	}
}

STDMETHODIMP_(void) HackerContext::DSSetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__in_ecount(NumSamplers)  ID3D11SamplerState *const *ppSamplers)
{
	mOrigContext1->DSSetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContext::DSSetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__in_ecount(NumBuffers)  ID3D11Buffer *const *ppConstantBuffers)
{
	mOrigContext1->DSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContext::CSSetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__in_ecount(NumViews)  ID3D11ShaderResourceView *const *ppShaderResourceViews)
{
	mOrigContext1->CSSetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
}

STDMETHODIMP_(void) HackerContext::CSSetUnorderedAccessViews(THIS_
	/* [annotation] */
	__in_range(0, D3D11_PS_CS_UAV_REGISTER_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_PS_CS_UAV_REGISTER_COUNT - StartSlot)  UINT NumUAVs,
	/* [annotation] */
	__in_ecount(NumUAVs)  ID3D11UnorderedAccessView *const *ppUnorderedAccessViews,
	/* [annotation] */
	__in_ecount(NumUAVs)  const UINT *pUAVInitialCounts)
{
	mOrigContext1->CSSetUnorderedAccessViews(StartSlot, NumUAVs, ppUnorderedAccessViews, pUAVInitialCounts);
}


// C++ function template of common code shared by all XXSetShader functions:
template <class ID3D11Shader, class ID3D11ShaderWrapper,
	 void (__stdcall ID3D11DeviceContext::*OrigSetShader)(THIS_
			 ID3D11Shader *pShader,
			 ID3D11ClassInstance *const *ppClassInstances,
			 UINT NumClassInstances)
	 >
	ID3D11Shader* HackerContext::SetShader(THIS_
	/* [annotation] */
	__in_opt ID3D11ShaderWrapper *pShaderWrapper,
	/* [annotation] */
	__in_ecount_opt(NumClassInstances) ID3D11ClassInstance *const *ppClassInstances,
	UINT NumClassInstances,
	std::set<UINT64> *visitedShaders,
	UINT64 selectedShader,
	UINT64 *currentShaderHash)//,
	//ID3D11Shader **currentShaderHandle)
{
	ID3D11Shader *repl_shader = NULL;

	// Always update the current shader handle no matter what so we can
	// reliably check if a shader of a given type is bound and for certain
	// types of old style filtering:
	if (G->hunting == HUNTING_MODE_ENABLED) {
		if (pShaderWrapper) 
		{
			repl_shader = pShaderWrapper->mOrigShader;
			*currentShaderHash = pShaderWrapper->mHash;
			LogDebug("  shader found: handle = %p, hash = %016I64x\n", pShaderWrapper->mOrigShader, *currentShaderHash);
			EnterCriticalSectionPretty(&G->mCriticalSection);
			visitedShaders->insert(pShaderWrapper->mHash);
			LeaveCriticalSection(&G->mCriticalSection);
			// If the shader has been live reloaded from ShaderFixes, use the new one
			// No longer conditional on G->hunting now that hunting may be soft enabled via key binding
			if (pShaderWrapper->replacement) {
				LogDebug("  shader replaced by: %p\n", pShaderWrapper->replacement);

				// It might make sense to Release() the original shader, to recover memory on GPU
				//   -Bo3b
				// No - we're already not incrementing the refcount since we don't bind it, and if we
				// released the original it would mean the game has an invalid pointer and can crash.
				// I wouldn't worry too much about GPU memory usage beyond leaks - the driver has a
				// full virtual memory system and can swap rarely used resources out to system memory.
				// If we did want to do better here we could return a wrapper object when the game
				// creates the original shader, and manage original/replaced/reverted/etc from there.
				//   -DSS
				repl_shader = (ID3D11Shader*)pShaderWrapper->replacement;
			}
			// Replacement map.
			if (G->marking_mode == MarkingMode::ORIGINAL || !G->fix_enabled) {
				if ((selectedShader == *currentShaderHash || !G->fix_enabled) && pShaderWrapper->mNonFixedShader) {
					repl_shader = (ID3D11Shader*)pShaderWrapper->mNonFixedShader;
				}
			}
		}
		else
			*currentShaderHash = 0;
	}
	else {
		if (pShaderWrapper) {
			//ID3D11Shader *pShader = pShaderWrapper->mOrigShader;
			repl_shader = pShaderWrapper->mOrigShader;
			// If the shader has been live reloaded from ShaderFixes, use the new one
			// No longer conditional on G->hunting now that hunting may be soft enabled via key binding
			//ShaderReload::iterator it = lookup_reloaded_shader(pShaderWrapper);
			//if (it != G->mReloadedShaders.end() && (*it)->replacement != NULL) {
			if (pShaderWrapper->replacement) {
				LogDebug("  shader replaced by: %p\n", pShaderWrapper->replacement);

				// It might make sense to Release() the original shader, to recover memory on GPU
				//   -Bo3b
				// No - we're already not incrementing the refcount since we don't bind it, and if we
				// released the original it would mean the game has an invalid pointer and can crash.
				// I wouldn't worry too much about GPU memory usage beyond leaks - the driver has a
				// full virtual memory system and can swap rarely used resources out to system memory.
				// If we did want to do better here we could return a wrapper object when the game
				// creates the original shader, and manage original/replaced/reverted/etc from there.
				//   -DSS
				repl_shader = (ID3D11Shader*)pShaderWrapper->replacement;
			}
		}
	}
	return repl_shader;
	// Call through to original XXSetShader, but pShader may have been replaced.
	//(mOrigContext1->*OrigSetShader)(repl_shader, ppClassInstances, NumClassInstances);
}

STDMETHODIMP_(void) HackerContext::CSSetShader(THIS_
	/* [annotation] */
	__in_opt  ID3D11ComputeShader *pComputeShader,
	/* [annotation] */
	__in_ecount_opt(NumClassInstances)  ID3D11ClassInstance *const *ppClassInstances,
	UINT NumClassInstances)
{
	HackerComputeShader* pNewShader = reinterpret_cast<HackerComputeShader*>(pComputeShader);
	if (pNewShader)
		pNewShader->AddRefGeo11();
	if (mSetComputeShader)
		mSetComputeShader->ReleaseGeo11();
	mSetComputeShader = pNewShader;
	mOrigContext1->CSSetShader(SetShader<ID3D11ComputeShader, HackerComputeShader, &ID3D11DeviceContext::CSSetShader>
		(mSetComputeShader, ppClassInstances, NumClassInstances,
			&G->mVisitedComputeShaders,
			G->mSelectedComputeShader,
			&mCurrentComputeShader), ppClassInstances, NumClassInstances);
	if (defer_BindStereoCompute && mSetComputeShader && mSetComputeShader->mShaderFix) {
		defer_BindStereoCompute = false;
		mSetComputeShader->BindStereoResourcesForShaderFix(mOrigContext1);
	}
}

STDMETHODIMP_(void) HackerContext::CSSetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__in_ecount(NumSamplers)  ID3D11SamplerState *const *ppSamplers)
{
	mOrigContext1->CSSetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContext::CSSetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__in_ecount(NumBuffers)  ID3D11Buffer *const *ppConstantBuffers)
{
	mOrigContext1->CSSetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContext::VSGetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__out_ecount(NumBuffers)  ID3D11Buffer **ppConstantBuffers)
{
	mOrigContext1->VSGetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContext::PSGetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__out_ecount(NumViews)  ID3D11ShaderResourceView **ppShaderResourceViews)
{
	mOrigContext1->PSGetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
}

STDMETHODIMP_(void) HackerContext::PSGetShader(THIS_
	/* [annotation] */
	__out  ID3D11PixelShader **ppPixelShader,
	/* [annotation] */
	__out_ecount_opt(*pNumClassInstances)  ID3D11ClassInstance **ppClassInstances,
	/* [annotation] */
	__inout_opt  UINT *pNumClassInstances)
{
	GetShader<ID3D11PixelShader, HackerPixelShader, &ID3D11DeviceContext::PSGetShader>(ppPixelShader, ppClassInstances, pNumClassInstances, mSetPixelShader);
}

STDMETHODIMP_(void) HackerContext::PSGetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__out_ecount(NumSamplers)  ID3D11SamplerState **ppSamplers)
{
	mOrigContext1->PSGetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContext::VSGetShader(THIS_
	/* [annotation] */
	__out  ID3D11VertexShader **ppVertexShader,
	/* [annotation] */
	__out_ecount_opt(*pNumClassInstances)  ID3D11ClassInstance **ppClassInstances,
	/* [annotation] */
	__inout_opt  UINT *pNumClassInstances)
{
	GetShader<ID3D11VertexShader, HackerVertexShader, &ID3D11DeviceContext::VSGetShader>(ppVertexShader, ppClassInstances, pNumClassInstances, mSetVertexShader);
	// Todo: At GetShader, we need to return the original shader if it's been reloaded.
}

STDMETHODIMP_(void) HackerContext::PSGetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__out_ecount(NumBuffers)  ID3D11Buffer **ppConstantBuffers)
{
	mOrigContext1->PSGetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContext::IAGetInputLayout(THIS_
	/* [annotation] */
	__out  ID3D11InputLayout **ppInputLayout)
{
	 mOrigContext1->IAGetInputLayout(ppInputLayout);
}

STDMETHODIMP_(void) HackerContext::IAGetVertexBuffers(THIS_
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

STDMETHODIMP_(void) HackerContext::IAGetIndexBuffer(THIS_
	/* [annotation] */
	__out_opt  ID3D11Buffer **pIndexBuffer,
	/* [annotation] */
	__out_opt  DXGI_FORMAT *Format,
	/* [annotation] */
	__out_opt  UINT *Offset)
{
	 mOrigContext1->IAGetIndexBuffer(pIndexBuffer, Format, Offset);
}

STDMETHODIMP_(void) HackerContext::GSGetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__out_ecount(NumBuffers)  ID3D11Buffer **ppConstantBuffers)
{
	mOrigContext1->GSGetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContext::GSGetShader(THIS_
	/* [annotation] */
	__out  ID3D11GeometryShader **ppGeometryShader,
	/* [annotation] */
	__out_ecount_opt(*pNumClassInstances)  ID3D11ClassInstance **ppClassInstances,
	/* [annotation] */
	__inout_opt  UINT *pNumClassInstances)
{
	GetShader<ID3D11GeometryShader, HackerGeometryShader, &ID3D11DeviceContext::GSGetShader>(ppGeometryShader, ppClassInstances, pNumClassInstances, mSetGeometryShader);
}

STDMETHODIMP_(void) HackerContext::IAGetPrimitiveTopology(THIS_
	/* [annotation] */
	__out  D3D11_PRIMITIVE_TOPOLOGY *pTopology)
{
	 mOrigContext1->IAGetPrimitiveTopology(pTopology);
}

STDMETHODIMP_(void) HackerContext::VSGetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__out_ecount(NumViews)  ID3D11ShaderResourceView **ppShaderResourceViews)
{
	mOrigContext1->VSGetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
}

STDMETHODIMP_(void) HackerContext::VSGetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__out_ecount(NumSamplers)  ID3D11SamplerState **ppSamplers)
{
	mOrigContext1->VSGetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContext::GetPredication(THIS_
	/* [annotation] */
	__out_opt  ID3D11Predicate **ppPredicate,
	/* [annotation] */
	__out_opt  BOOL *pPredicateValue)
{
	 mOrigContext1->GetPredication(ppPredicate, pPredicateValue);
}

STDMETHODIMP_(void) HackerContext::GSGetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__out_ecount(NumViews)  ID3D11ShaderResourceView **ppShaderResourceViews)
{
	mOrigContext1->GSGetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
}

STDMETHODIMP_(void) HackerContext::GSGetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__out_ecount(NumSamplers)  ID3D11SamplerState **ppSamplers)
{
	mOrigContext1->GSGetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContext::OMGetRenderTargets(THIS_
	/* [annotation] */
	__in_range(0, D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT)  UINT NumViews,
	/* [annotation] */
	__out_ecount_opt(NumViews)  ID3D11RenderTargetView **ppRenderTargetViews,
	/* [annotation] */
	__out_opt  ID3D11DepthStencilView **ppDepthStencilView)
{
	mOrigContext1->OMGetRenderTargets(NumViews, ppRenderTargetViews, ppDepthStencilView);
}

STDMETHODIMP_(void) HackerContext::OMGetRenderTargetsAndUnorderedAccessViews(THIS_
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
	mOrigContext1->OMGetRenderTargetsAndUnorderedAccessViews(NumRTVs, ppRenderTargetViews, ppDepthStencilView,
		UAVStartSlot, NumUAVs, ppUnorderedAccessViews);
}

STDMETHODIMP_(void) HackerContext::OMGetBlendState(THIS_
	/* [annotation] */
	__out_opt  ID3D11BlendState **ppBlendState,
	/* [annotation] */
	__out_opt  FLOAT BlendFactor[4],
	/* [annotation] */
	__out_opt  UINT *pSampleMask)
{
	 mOrigContext1->OMGetBlendState(ppBlendState, BlendFactor, pSampleMask);
}

STDMETHODIMP_(void) HackerContext::OMGetDepthStencilState(THIS_
	/* [annotation] */
	__out_opt  ID3D11DepthStencilState **ppDepthStencilState,
	/* [annotation] */
	__out_opt  UINT *pStencilRef)
{
	 mOrigContext1->OMGetDepthStencilState(ppDepthStencilState, pStencilRef);
}

STDMETHODIMP_(void) HackerContext::SOGetTargets(THIS_
	/* [annotation] */
	__in_range(0, D3D11_SO_BUFFER_SLOT_COUNT)  UINT NumBuffers,
	/* [annotation] */
	__out_ecount(NumBuffers)  ID3D11Buffer **ppSOTargets)
{
	 mOrigContext1->SOGetTargets(NumBuffers, ppSOTargets);
}

STDMETHODIMP_(void) HackerContext::RSGetState(THIS_
	/* [annotation] */
	__out  ID3D11RasterizerState **ppRasterizerState)
{
	mOrigContext1->RSGetState(ppRasterizerState);
}

STDMETHODIMP_(void) HackerContext::RSGetViewports(THIS_
	/* [annotation] */
	__inout /*_range(0, D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE )*/   UINT *pNumViewports,
	/* [annotation] */
	__out_ecount_opt(*pNumViewports)  D3D11_VIEWPORT *pViewports)
{
	mOrigContext1->RSGetViewports(pNumViewports, pViewports);
}

STDMETHODIMP_(void) HackerContext::RSGetScissorRects(THIS_
	/* [annotation] */
	__inout /*_range(0, D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE )*/   UINT *pNumRects,
	/* [annotation] */
	__out_ecount_opt(*pNumRects)  D3D11_RECT *pRects)
{
	mOrigContext1->RSGetScissorRects(pNumRects, pRects);
}

STDMETHODIMP_(void) HackerContext::HSGetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__out_ecount(NumViews)  ID3D11ShaderResourceView **ppShaderResourceViews)
{
	mOrigContext1->HSGetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
}

STDMETHODIMP_(void) HackerContext::HSGetShader(THIS_
	/* [annotation] */
	__out  ID3D11HullShader **ppHullShader,
	/* [annotation] */
	__out_ecount_opt(*pNumClassInstances)  ID3D11ClassInstance **ppClassInstances,
	/* [annotation] */
	__inout_opt  UINT *pNumClassInstances)
{
	GetShader<ID3D11HullShader, HackerHullShader, &ID3D11DeviceContext::HSGetShader>(ppHullShader, ppClassInstances, pNumClassInstances, mSetHullShader);
}

STDMETHODIMP_(void) HackerContext::HSGetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__out_ecount(NumSamplers)  ID3D11SamplerState **ppSamplers)
{
	mOrigContext1->HSGetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContext::HSGetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__out_ecount(NumBuffers)  ID3D11Buffer **ppConstantBuffers)
{
	mOrigContext1->HSGetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContext::DSGetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__out_ecount(NumViews)  ID3D11ShaderResourceView **ppShaderResourceViews)
{
	mOrigContext1->DSGetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
}

STDMETHODIMP_(void) HackerContext::DSGetShader(THIS_
	/* [annotation] */
	__out  ID3D11DomainShader **ppDomainShader,
	/* [annotation] */
	__out_ecount_opt(*pNumClassInstances)  ID3D11ClassInstance **ppClassInstances,
	/* [annotation] */
	__inout_opt  UINT *pNumClassInstances)
{
	GetShader<ID3D11DomainShader, HackerDomainShader, &ID3D11DeviceContext::DSGetShader>(ppDomainShader, ppClassInstances, pNumClassInstances, mSetDomainShader);
}

STDMETHODIMP_(void) HackerContext::DSGetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__out_ecount(NumSamplers)  ID3D11SamplerState **ppSamplers)
{
	mOrigContext1->DSGetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContext::DSGetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__out_ecount(NumBuffers)  ID3D11Buffer **ppConstantBuffers)
{
	mOrigContext1->DSGetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContext::CSGetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__out_ecount(NumViews)  ID3D11ShaderResourceView **ppShaderResourceViews)
{
	mOrigContext1->CSGetShaderResources(StartSlot, NumViews, ppShaderResourceViews);
}

STDMETHODIMP_(void) HackerContext::CSGetUnorderedAccessViews(THIS_
	/* [annotation] */
	__in_range(0, D3D11_PS_CS_UAV_REGISTER_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_PS_CS_UAV_REGISTER_COUNT - StartSlot)  UINT NumUAVs,
	/* [annotation] */
	__out_ecount(NumUAVs)  ID3D11UnorderedAccessView **ppUnorderedAccessViews)
{
	mOrigContext1->CSGetUnorderedAccessViews(StartSlot, NumUAVs, ppUnorderedAccessViews);
}

STDMETHODIMP_(void) HackerContext::CSGetShader(THIS_
	/* [annotation] */
	__out  ID3D11ComputeShader **ppComputeShader,
	/* [annotation] */
	__out_ecount_opt(*pNumClassInstances)  ID3D11ClassInstance **ppClassInstances,
	/* [annotation] */
	__inout_opt  UINT *pNumClassInstances)
{
	GetShader<ID3D11ComputeShader, HackerComputeShader, &ID3D11DeviceContext::CSGetShader>(ppComputeShader, ppClassInstances, pNumClassInstances, mSetComputeShader);

}

STDMETHODIMP_(void) HackerContext::CSGetSamplers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT - StartSlot)  UINT NumSamplers,
	/* [annotation] */
	__out_ecount(NumSamplers)  ID3D11SamplerState **ppSamplers)
{
	mOrigContext1->CSGetSamplers(StartSlot, NumSamplers, ppSamplers);
}

STDMETHODIMP_(void) HackerContext::CSGetConstantBuffers(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	__out_ecount(NumBuffers)  ID3D11Buffer **ppConstantBuffers)
{
	mOrigContext1->CSGetConstantBuffers(StartSlot, NumBuffers, ppConstantBuffers);
}

STDMETHODIMP_(void) HackerContext::ClearState(THIS)
{
	 mOrigContext1->ClearState();
}

STDMETHODIMP_(void) HackerContext::Flush(THIS)
{
	 mOrigContext1->Flush();
}

STDMETHODIMP_(D3D11_DEVICE_CONTEXT_TYPE) HackerContext::GetType(THIS)
{
	return mOrigContext1->GetType();
}

STDMETHODIMP_(UINT) HackerContext::GetContextFlags(THIS)
{
	return mOrigContext1->GetContextFlags();
}

STDMETHODIMP HackerContext::FinishCommandList(THIS_
	BOOL RestoreDeferredContextState,
	/* [annotation] */
	__out_opt  ID3D11CommandList **ppCommandList)
{
	BOOL ret = mOrigContext1->FinishCommandList(RestoreDeferredContextState, ppCommandList);

	if (!RestoreDeferredContextState) {
		// This is equivalent to calling ClearState() afterwards, so we
		// need to rebind the 3DMigoto resources now. See also
		// ExecuteCommandList's RestoreContextState:
		StateCleared();
	}

	return ret;
}
// -----------------------------------------------------------------------------------------------
template <void (__stdcall ID3D11DeviceContext::*OrigSetShaderResources)(THIS_
		UINT StartSlot,
		UINT NumViews,
		ID3D11ShaderResourceView *const *ppShaderResourceViews)>
void HackerContext::BindStereoResources()
{
	if (!mHackerDevice) {
		LogInfo("  error querying device. Can't set NVidia stereo parameter texture.\n");
		return;
	}
	// Set NVidia stereo texture.
	if (mHackerDevice->mStereoResourceView && G->StereoParamsReg >= 0) {
		LogDebug("  adding NVidia stereo parameter texture to shader resources in slot %i.\n", G->StereoParamsReg);

		(mOrigContext1->*OrigSetShaderResources)(G->StereoParamsReg, 1, &mHackerDevice->mStereoResourceView);
	}
	// Set constants from ini file if they exist
	if (mHackerDevice->mIniResourceView && G->IniParamsReg >= 0) {
		LogDebug("  adding ini constants as texture to shader resources in slot %i.\n", G->IniParamsReg);

		(mOrigContext1->*OrigSetShaderResources)(G->IniParamsReg, 1, &mHackerDevice->mIniResourceView);
	}
}
void HackerContext::Bind3DMigotoResources()
{
	// Third generation of binding the stereo resources. We used to do this
	// in the SetShader calls, but that was problematic in certain games
	// like Akiba's Trip that would unbind all resources between then and
	// the following draw call. We then did this in the draw/dispatch
	// calls, which was very succesful, but cost a few percent CPU time
	// which can add up to a significant drop in framerate in CPU bound
	// games.
	//
	// Our new strategy is to bind them when the context is created, then
	// make sure that they stay bound in the SetShaderResource() calls. We
	// do this after the SetHackerDevice call because we need mHackerDevice
	BindStereoResources<&ID3D11DeviceContext::VSSetShaderResources>();
	BindStereoResources<&ID3D11DeviceContext::HSSetShaderResources>();
	BindStereoResources<&ID3D11DeviceContext::DSSetShaderResources>();
	BindStereoResources<&ID3D11DeviceContext::GSSetShaderResources>();
	BindStereoResources<&ID3D11DeviceContext::PSSetShaderResources>();
	BindStereoResources<&ID3D11DeviceContext::CSSetShaderResources>();
}
void HackerContext::InitIniParams()
{
	_InitIniParams<HackerDevice, HackerContext>();
}
void HackerContext::InitIniParamsDM()
{
	_InitIniParams<HackerDeviceDirectMode, HackerContextDirectMode>();
}
template<class Device, class Context>
void HackerContext::_InitIniParams()
{
	D3D11_MAPPED_SUBRESOURCE mappedResource;
	HRESULT hr;

	// Only the immediate context is allowed to perform [Constants]
	// initialisation, as otherwise creating a deferred context could
	// clobber any changes since then. The only exception I can think of is
	// if a deferred context is created before the immediate context, but
	// an immediate context will have to be created before the frame ends
	// to execute that deferred context, so the worst case is that a
	// deferred context may run for one frame without the constants command
	// list being run. This situation is unlikely, and even if it does
	// happen is unlikely to cause any issues in practice, so let's not try
	// to do anything heroic to deal with it.
	if (mOrigContext1->GetType() != D3D11_DEVICE_CONTEXT_IMMEDIATE) {
		LogInfo("BUG: InitIniParams called on a deferred context\n");
		DoubleBeepExit();
	}

	// The command list only changes ini params that are defined, but for
	// consistency we want all other ini params to be initialised as well:
	memset(G->iniParams.data(), 0, sizeof(DirectX::XMFLOAT4) * G->iniParams.size());

	// Update the IniParams resource on the GPU before executing the
	// [Constants] command list. This ensures that it does get updated,
	// even if the [Constants] command list doesn't initialise any IniParam
	// (to non-zero), and we do this first in case [Constants] runs any
	// custom shaders that may check IniParams. This is a bit wasteful
	// since in most cases we will update the resource twice in a row, and
	// the alternative is setting a flag to force update_params in the
	// [Constants] command list, but this is a cold path so a little extra
	// overhead won't matter and I don't want to forget about this if
	// further command list optimisations cause [Constants] to bail out
	// early and not consider update_params at all.
	if (mHackerDevice->mIniTexture) {
		hr = mOrigContext1->Map(mHackerDevice->mIniTexture, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
		if (SUCCEEDED(hr)) {
			memcpy(mappedResource.pData, G->iniParams.data(), sizeof(DirectX::XMFLOAT4) * G->iniParams.size());
			mOrigContext1->Unmap(mHackerDevice->mIniTexture, 0);
			Profiling::iniparams_updates++;
		} else {
			LogInfo("InitIniParams: Map failed\n");
		}
	}
	int allow_sep_changes = G->allow_sep_changes;
	if (G->gForceStereo == 2 && G->gDirectMode == DirectMode::Spatial_Labs)
		G->allow_sep_changes = 0;
	// The command list will take care of initialising any non-zero values:
	RunCommandList(reinterpret_cast<Device*>(mHackerDevice), reinterpret_cast<Context*>(this), &G->constants_command_list, NULL, false);
	// We don't consider persistent globals set in the [Constants] pre
	// command list as making the user config file dirty, because this
	// command list includes the user config file's [Constants] itself.
	// We clear only the low bit here, so that this may be overridden if
	// an invalid value is found that is scheduled to be removed:
	G->user_config_dirty &= ~(UserConfigDirty::D3DX | UserConfigDirty::TG);
	RunCommandList(reinterpret_cast<Device*>(mHackerDevice), reinterpret_cast<Context*>(this), &G->post_constants_command_list, NULL, true);

	G->allow_sep_changes = allow_sep_changes;
	G->dm_prev_convergence = G->dm_actual_convergence;
	G->dm_prev_final_separation = G->dm_actual_separation * 0.01 * G->dm_eye_separation;
	// Only want to run [Constants] on initial load and config reload. In
	// some games we see additional DirectX devices & contexts being
	// created (e.g. this happens in DOAXVV when displaying any news) and
	// we don't want to re-run Constants at that time since it may reset
	// variables and resources back to default.
	//
	// This may also happen in some game's init paths if they create some
	// throwaway devices (e.g. to probe the system's capabilities) or
	// potentially due to some overlays or other 3rd party tools. In most
	// of those cases running [Constants] once at launch still should be
	// the preferred option so that variables don't get reset unexpectedly,
	// though it is conceivable that in some cases we might want to reinit
	// custom resources, shaders, discard caches and re-run [Constants] at
	// that time. That could simplify cases where we create a custom
	// resource on one device and later need it on another (which we now do
	// through on-demand inter-device transfers - which has some
	// limitations), but I might wait until we have a proven need for that.
	G->constants_run = true;
}

// This function makes sure that the StereoParams and IniParams resources
// remain pinned whenever the game assigns shader resources:
template <void(__stdcall ID3D11DeviceContext::* OrigSetShaderResources)(THIS_
	UINT StartSlot,
	UINT NumViews,
	ID3D11ShaderResourceView* const* ppShaderResourceViews)>
	void HackerContext::SetShaderResources(UINT StartSlot, UINT NumViews,
		ID3D11ShaderResourceView* const* ppShaderResourceViews)
{
	ID3D11ShaderResourceView** override_srvs = NULL;

	if (!mHackerDevice)
		return;

	if (mHackerDevice->mStereoResourceView && G->StereoParamsReg >= 0) {
		if (NumViews > G->StereoParamsReg - StartSlot) {
			LogDebug("  Game attempted to unbind StereoParams, pinning in slot %i\n", G->StereoParamsReg);
			override_srvs = new ID3D11ShaderResourceView * [NumViews];
			memcpy(override_srvs, ppShaderResourceViews, sizeof(ID3D11ShaderResourceView*) * NumViews);
			override_srvs[G->StereoParamsReg - StartSlot] = mHackerDevice->mStereoResourceView;
			if (ppShaderResourceViews[G->StereoParamsReg - StartSlot])
				LogDebug("  Game was binding non null srv \n");
		}
	}

	if (mHackerDevice->mIniResourceView && G->IniParamsReg >= 0) {
		if (NumViews > G->IniParamsReg - StartSlot) {
			LogDebug("  Game attempted to unbind IniParams, pinning in slot %i\n", G->IniParamsReg);
			if (!override_srvs) {
				override_srvs = new ID3D11ShaderResourceView * [NumViews];
				memcpy(override_srvs, ppShaderResourceViews, sizeof(ID3D11ShaderResourceView*) * NumViews);
			}
			override_srvs[G->IniParamsReg - StartSlot] = mHackerDevice->mIniResourceView;
			if (ppShaderResourceViews[G->IniParamsReg - StartSlot])
				LogDebug("  Game was binding non null srv \n");
		}
	}

	if (override_srvs) {
		(mOrigContext1->*OrigSetShaderResources)(StartSlot, NumViews, override_srvs);
		delete[] override_srvs;
	}
	else {
		(mOrigContext1->*OrigSetShaderResources)(StartSlot, NumViews, ppShaderResourceViews);
	}
}
// The rest of these methods are all the primary code for the tool, Direct3D calls that we override
// in order to replace or modify shaders.

STDMETHODIMP_(void) HackerContext::VSSetShader(THIS_
	/* [annotation] */
	__in_opt ID3D11VertexShader *pVertexShader,
	/* [annotation] */
	__in_ecount_opt(NumClassInstances) ID3D11ClassInstance *const *ppClassInstances,
	UINT NumClassInstances)
{
	HackerVertexShader* pNewShader = reinterpret_cast<HackerVertexShader*>(pVertexShader);
	if (pNewShader)
		pNewShader->AddRefGeo11();
	if (mSetVertexShader)
		mSetVertexShader->ReleaseGeo11();
	mSetVertexShader = pNewShader;
	mOrigContext1->VSSetShader(SetShader<ID3D11VertexShader, HackerVertexShader, &ID3D11DeviceContext::VSSetShader>
		(mSetVertexShader, ppClassInstances, NumClassInstances,
			&G->mVisitedVertexShaders,
			G->mSelectedVertexShader,
			&mCurrentVertexShader), ppClassInstances, NumClassInstances);
	if (mSetVertexShader)
	{
		if (mSetVertexShader->mShaderFix) {
			if (defer_BindStereoVertex)
			{
				defer_BindStereoVertex = false;
				mSetVertexShader->BindStereoResourcesForShaderFix(mOrigContext1);
			}
		}
	}
}

STDMETHODIMP_(void) HackerContext::PSSetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__in_ecount(NumViews) ID3D11ShaderResourceView *const *ppShaderResourceViews)
{
	SetShaderResources<&ID3D11DeviceContext::PSSetShaderResources>(StartSlot, NumViews, ppShaderResourceViews);
}

STDMETHODIMP_(void) HackerContext::PSSetShader(THIS_
	/* [annotation] */
	__in_opt ID3D11PixelShader *pPixelShader,
	/* [annotation] */
	__in_ecount_opt(NumClassInstances) ID3D11ClassInstance *const *ppClassInstances,
	UINT NumClassInstances)
{
	HackerPixelShader* pNewShader = reinterpret_cast<HackerPixelShader*>(pPixelShader);
	if (pNewShader)
		pNewShader->AddRefGeo11();
	if (mSetPixelShader)
		mSetPixelShader->ReleaseGeo11();
	mSetPixelShader = pNewShader;
	mOrigContext1->PSSetShader(SetShader<ID3D11PixelShader, HackerPixelShader, &ID3D11DeviceContext::PSSetShader>
		(mSetPixelShader, ppClassInstances, NumClassInstances,
			&G->mVisitedPixelShaders,
			G->mSelectedPixelShader,
			&mCurrentPixelShader), ppClassInstances, NumClassInstances);
	if (mSetPixelShader)
	{
		if (mHackerDevice->mZBufferResourceView)
		{
			LogDebug("  adding Z buffer to shader resources in slot 126.\n");

			mOrigContext1->PSSetShaderResources(126, 1, &mHackerDevice->mZBufferResourceView);
		}
		if (mSetPixelShader->mShaderFix) {
			if (defer_BindStereoPixel)
			{
				defer_BindStereoPixel = false;
				mSetPixelShader->BindStereoResourcesForShaderFix(mOrigContext1);
			}
		}
	}
}

STDMETHODIMP_(void) HackerContext::DrawIndexed(THIS_
	/* [annotation] */
	__in  UINT IndexCount,
	/* [annotation] */
	__in  UINT StartIndexLocation,
	/* [annotation] */
	__in  INT BaseVertexLocation)
{
	DrawContext c = DrawContext(DrawCall::DrawIndexed, 0, IndexCount, 0, BaseVertexLocation, StartIndexLocation, 0, NULL, 0);
	BeforeDraw(c);

	if (!c.call_info.skip)
		mOrigContext1->DrawIndexed(IndexCount, StartIndexLocation, BaseVertexLocation);	

	AfterDraw(c);
}

STDMETHODIMP_(void) HackerContext::Draw(THIS_
	/* [annotation] */
	__in  UINT VertexCount,
	/* [annotation] */
	__in  UINT StartVertexLocation)
{
	DrawContext c = DrawContext(DrawCall::Draw, VertexCount, 0, 0, StartVertexLocation, 0, 0, NULL, 0);
	BeforeDraw(c);

	if (!c.call_info.skip)
		mOrigContext1->Draw(VertexCount, StartVertexLocation);

	AfterDraw(c);
}

STDMETHODIMP_(void) HackerContext::IASetIndexBuffer(THIS_
	/* [annotation] */
	__in_opt ID3D11Buffer *pIndexBuffer,
	/* [annotation] */
	__in DXGI_FORMAT Format,
	/* [annotation] */
	__in  UINT Offset)
{
	mOrigContext1->IASetIndexBuffer(pIndexBuffer, Format, Offset);

	// This is only used for index buffer hunting nowadays since the
	// command list checks the hash on demand only when it is needed
	mCurrentIndexBuffer = 0;
	if (pIndexBuffer && G->hunting == HUNTING_MODE_ENABLED) {
		mCurrentIndexBuffer = GetResourceHash(pIndexBuffer);
		if (mCurrentIndexBuffer) {
			// When hunting, save this as a visited index buffer to cycle through.
			EnterCriticalSectionPretty(&G->mCriticalSection);
			G->mVisitedIndexBuffers.insert(mCurrentIndexBuffer);
			LeaveCriticalSection(&G->mCriticalSection);
		}
	}
}

STDMETHODIMP_(void) HackerContext::DrawIndexedInstanced(THIS_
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
	DrawContext c = DrawContext(DrawCall::DrawIndexedInstanced, 0, IndexCountPerInstance, InstanceCount, BaseVertexLocation, StartIndexLocation, StartInstanceLocation, NULL, 0);
	BeforeDraw(c);

	if (!c.call_info.skip)
		mOrigContext1->DrawIndexedInstanced(IndexCountPerInstance, InstanceCount, StartIndexLocation,
			BaseVertexLocation, StartInstanceLocation);
	
	AfterDraw(c);
}

STDMETHODIMP_(void) HackerContext::DrawInstanced(THIS_
	/* [annotation] */
	__in  UINT VertexCountPerInstance,
	/* [annotation] */
	__in  UINT InstanceCount,
	/* [annotation] */
	__in  UINT StartVertexLocation,
	/* [annotation] */
	__in  UINT StartInstanceLocation)
{
	DrawContext c = DrawContext(DrawCall::DrawInstanced, VertexCountPerInstance, 0, InstanceCount, StartVertexLocation, 0, StartInstanceLocation, NULL, 0);
	BeforeDraw(c);

	if (!c.call_info.skip) 
		mOrigContext1->DrawInstanced(VertexCountPerInstance, InstanceCount, StartVertexLocation, StartInstanceLocation);
	
	AfterDraw(c);
}

STDMETHODIMP_(void) HackerContext::VSSetShaderResources(THIS_
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	__in_range(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT - StartSlot)  UINT NumViews,
	/* [annotation] */
	__in_ecount(NumViews) ID3D11ShaderResourceView *const *ppShaderResourceViews)
{
	SetShaderResources<&ID3D11DeviceContext::VSSetShaderResources>(StartSlot, NumViews, ppShaderResourceViews);
}
STDMETHODIMP_(void) HackerContext::OMSetRenderTargets(THIS_
	/* [annotation] */
	__in_range(0, D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT)  UINT NumViews,
	/* [annotation] */
	__in_ecount_opt(NumViews) ID3D11RenderTargetView *const *ppRenderTargetViews,
	/* [annotation] */
	__in_opt ID3D11DepthStencilView *pDepthStencilView)
{
	Profiling::State profiling_state;

	if (G->hunting == HUNTING_MODE_ENABLED) {
		EnterCriticalSectionPretty(&G->mCriticalSection);
		mCurrentRenderTargets.clear();
		mCurrentDepthTarget = NULL;
		mCurrentPSNumUAVs = 0;
		LeaveCriticalSection(&G->mCriticalSection);

		if (G->DumpUsage) {
			if (Profiling::mode == Profiling::Mode::SUMMARY)
				Profiling::start(&profiling_state);

			if (ppRenderTargetViews) {
				for (UINT i = 0; i < NumViews; ++i) {
					if (!ppRenderTargetViews[i])
						continue;
					RecordRenderTargetInfo(ppRenderTargetViews[i], i);
				}
			}

			RecordDepthStencil(pDepthStencilView);

			if (Profiling::mode == Profiling::Mode::SUMMARY)
				Profiling::end(&profiling_state, &Profiling::stat_overhead);
		}
	}

	mOrigContext1->OMSetRenderTargets(NumViews, ppRenderTargetViews, pDepthStencilView);
}

STDMETHODIMP_(void) HackerContext::OMSetRenderTargetsAndUnorderedAccessViews(THIS_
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

	if (G->hunting == HUNTING_MODE_ENABLED) {
		EnterCriticalSectionPretty(&G->mCriticalSection);

		if (NumRTVs != D3D11_KEEP_RENDER_TARGETS_AND_DEPTH_STENCIL) {
			mCurrentRenderTargets.clear();
			mCurrentDepthTarget = NULL;
			if (G->DumpUsage) {
				if (Profiling::mode == Profiling::Mode::SUMMARY)
					Profiling::start(&profiling_state);

				if (ppRenderTargetViews) {
					for (UINT i = 0; i < NumRTVs; ++i) {
						if (ppRenderTargetViews[i])
							RecordRenderTargetInfo(ppRenderTargetViews[i], i);
					}
				}
				RecordDepthStencil(pDepthStencilView);

				if (Profiling::mode == Profiling::Mode::SUMMARY)
					Profiling::end(&profiling_state, &Profiling::stat_overhead);
			}
		}

		if (NumUAVs != D3D11_KEEP_UNORDERED_ACCESS_VIEWS) {
			mCurrentPSUAVStartSlot = UAVStartSlot;
			mCurrentPSNumUAVs = NumUAVs;
			// TODO: Record UAV stats
		}

		LeaveCriticalSection(&G->mCriticalSection);
	}

	mOrigContext1->OMSetRenderTargetsAndUnorderedAccessViews(NumRTVs, ppRenderTargetViews, pDepthStencilView,
		UAVStartSlot, NumUAVs, ppUnorderedAccessViews, pUAVInitialCounts);
}

STDMETHODIMP_(void) HackerContext::DrawAuto(THIS)
{
	DrawContext c = DrawContext(DrawCall::DrawAuto, 0, 0, 0, 0, 0, 0, NULL, 0);
	BeforeDraw(c);

	if (!c.call_info.skip)
		mOrigContext1->DrawAuto();
	
	AfterDraw(c);
}

STDMETHODIMP_(void) HackerContext::DrawIndexedInstancedIndirect(THIS_
	/* [annotation] */
	__in  ID3D11Buffer *pBufferForArgs,
	/* [annotation] */
	__in  UINT AlignedByteOffsetForArgs)
{
	DrawContext c = DrawContext(DrawCall::DrawIndexedInstancedIndirect, 0, 0, 0, 0, 0, 0, &pBufferForArgs, AlignedByteOffsetForArgs);
	BeforeDraw(c);

	if (!c.call_info.skip)
		mOrigContext1->DrawIndexedInstancedIndirect(pBufferForArgs, AlignedByteOffsetForArgs);
	
	AfterDraw(c);
}

STDMETHODIMP_(void) HackerContext::DrawInstancedIndirect(THIS_
	/* [annotation] */
	__in  ID3D11Buffer *pBufferForArgs,
	/* [annotation] */
	__in  UINT AlignedByteOffsetForArgs)
{
	DrawContext c = DrawContext(DrawCall::DrawInstancedIndirect, 0, 0, 0, 0, 0, 0, &pBufferForArgs, AlignedByteOffsetForArgs);
	BeforeDraw(c);

	if (!c.call_info.skip)
		mOrigContext1->DrawInstancedIndirect(pBufferForArgs, AlignedByteOffsetForArgs);

	AfterDraw(c);
}

STDMETHODIMP_(void) HackerContext::ClearRenderTargetView(THIS_
	/* [annotation] */
	__in  ID3D11RenderTargetView *pRenderTargetView,
	/* [annotation] */
	__in  const FLOAT ColorRGBA[4])
{
	RunViewCommandList(mHackerDevice, this, &G->clear_rtv_command_list, pRenderTargetView, false);
	mOrigContext1->ClearRenderTargetView(pRenderTargetView, ColorRGBA);
	RunViewCommandList(mHackerDevice, this, &G->post_clear_rtv_command_list, pRenderTargetView, true);
}


// -----------------------------------------------------------------------------
// Sort of HackerContext1
//	Requires Win7 Platform Update

// Hierarchy:
//  HackerContext <- ID3D11DeviceContext1 <- ID3D11DeviceContext <- ID3D11DeviceChild <- IUnknown

void STDMETHODCALLTYPE HackerContext::CopySubresourceRegion1(
	/* [annotation] */
	_In_  ID3D11Resource* pDstResource,
	/* [annotation] */
	_In_  UINT DstSubresource,
	/* [annotation] */
	_In_  UINT DstX,
	/* [annotation] */
	_In_  UINT DstY,
	/* [annotation] */
	_In_  UINT DstZ,
	/* [annotation] */
	_In_  ID3D11Resource* pSrcResource,
	/* [annotation] */
	_In_  UINT SrcSubresource,
	/* [annotation] */
	_In_opt_  const D3D11_BOX* pSrcBox,
	/* [annotation] */
	_In_  UINT CopyFlags)
{
	mOrigContext1->CopySubresourceRegion1(pDstResource, DstSubresource, DstX, DstY, DstZ, pSrcResource, SrcSubresource, pSrcBox, CopyFlags);
}

void STDMETHODCALLTYPE HackerContext::UpdateSubresource1(
	/* [annotation] */
	_In_  ID3D11Resource* pDstResource,
	/* [annotation] */
	_In_  UINT DstSubresource,
	/* [annotation] */
	_In_opt_  const D3D11_BOX* pDstBox,
	/* [annotation] */
	_In_  const void* pSrcData,
	/* [annotation] */
	_In_  UINT SrcRowPitch,
	/* [annotation] */
	_In_  UINT SrcDepthPitch,
	/* [annotation] */
	_In_  UINT CopyFlags)
{
	mOrigContext1->UpdateSubresource1(pDstResource, DstSubresource, pDstBox, pSrcData, SrcRowPitch, SrcDepthPitch, CopyFlags);

	// TODO: Track resource hash updates
}


void STDMETHODCALLTYPE HackerContext::DiscardResource(
	/* [annotation] */
	_In_  ID3D11Resource* pResource)
{
	mOrigContext1->DiscardResource(pResource);
}

void STDMETHODCALLTYPE HackerContext::DiscardView(
	/* [annotation] */
	_In_  ID3D11View* pResourceView)
{
	mOrigContext1->DiscardView(pResourceView);
}


void STDMETHODCALLTYPE HackerContext::VSSetConstantBuffers1(
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  ID3D11Buffer* const* ppConstantBuffers,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  const UINT* pFirstConstant,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  const UINT* pNumConstants)
{
	mOrigContext1->VSSetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}


void STDMETHODCALLTYPE HackerContext::HSSetConstantBuffers1(
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  ID3D11Buffer* const* ppConstantBuffers,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  const UINT* pFirstConstant,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  const UINT* pNumConstants)
{
	mOrigContext1->HSSetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}


void STDMETHODCALLTYPE HackerContext::DSSetConstantBuffers1(
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  ID3D11Buffer* const* ppConstantBuffers,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  const UINT* pFirstConstant,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  const UINT* pNumConstants)
{
	mOrigContext1->DSSetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}



void STDMETHODCALLTYPE HackerContext::GSSetConstantBuffers1(
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  ID3D11Buffer* const* ppConstantBuffers,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  const UINT* pFirstConstant,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  const UINT* pNumConstants)
{
	mOrigContext1->GSSetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}



void STDMETHODCALLTYPE HackerContext::PSSetConstantBuffers1(
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  ID3D11Buffer* const* ppConstantBuffers,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  const UINT* pFirstConstant,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  const UINT* pNumConstants)
{
	mOrigContext1->PSSetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}



void STDMETHODCALLTYPE HackerContext::CSSetConstantBuffers1(
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  ID3D11Buffer* const* ppConstantBuffers,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  const UINT* pFirstConstant,
	/* [annotation] */
	_In_reads_opt_(NumBuffers)  const UINT* pNumConstants)
{
	mOrigContext1->CSSetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}



void STDMETHODCALLTYPE HackerContext::VSGetConstantBuffers1(
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  ID3D11Buffer** ppConstantBuffers,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  UINT* pFirstConstant,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  UINT* pNumConstants)
{
	mOrigContext1->VSGetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}



void STDMETHODCALLTYPE HackerContext::HSGetConstantBuffers1(
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  ID3D11Buffer** ppConstantBuffers,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  UINT* pFirstConstant,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  UINT* pNumConstants)
{
	mOrigContext1->HSGetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}



void STDMETHODCALLTYPE HackerContext::DSGetConstantBuffers1(
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  ID3D11Buffer** ppConstantBuffers,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  UINT* pFirstConstant,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  UINT* pNumConstants)
{
	mOrigContext1->DSGetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}


void STDMETHODCALLTYPE HackerContext::GSGetConstantBuffers1(
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  ID3D11Buffer** ppConstantBuffers,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  UINT* pFirstConstant,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  UINT* pNumConstants)
{
	mOrigContext1->GSGetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}


void STDMETHODCALLTYPE HackerContext::PSGetConstantBuffers1(
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  ID3D11Buffer** ppConstantBuffers,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  UINT* pFirstConstant,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  UINT* pNumConstants)
{
	mOrigContext1->PSGetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}


void STDMETHODCALLTYPE HackerContext::CSGetConstantBuffers1(
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - 1)  UINT StartSlot,
	/* [annotation] */
	_In_range_(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT - StartSlot)  UINT NumBuffers,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  ID3D11Buffer** ppConstantBuffers,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  UINT* pFirstConstant,
	/* [annotation] */
	_Out_writes_opt_(NumBuffers)  UINT* pNumConstants)
{
	mOrigContext1->CSGetConstantBuffers1(StartSlot, NumBuffers, ppConstantBuffers, pFirstConstant, pNumConstants);
}


void STDMETHODCALLTYPE HackerContext::SwapDeviceContextState(
	/* [annotation] */
	_In_  ID3DDeviceContextState* pState,
	/* [annotation] */
	_Out_opt_  ID3DDeviceContextState** ppPreviousState)
{
	mOrigContext1->SwapDeviceContextState(pState, ppPreviousState);

	// If a game or overlay creates separate context state objects we won't
	// have had a chance to bind the 3DMigoto resources when it was
	// first created, so do so now:
	Bind3DMigotoResources();
}


void STDMETHODCALLTYPE HackerContext::ClearView(
	/* [annotation] */
	_In_  ID3D11View* pView,
	/* [annotation] */
	_In_  const FLOAT Color[4],
	/* [annotation] */
	_In_reads_opt_(NumRects)  const D3D11_RECT* pRect,
	UINT NumRects)
{
	// TODO: Add a command list here, but we probably actualy want to call
	// the existing RTV / DSV / UAV clear command lists instead for
	// compatibility with engines that might use this if the feature level
	// is high enough, and the others if it is not.
	mOrigContext1->ClearView(pView, Color, pRect, NumRects);
}


void STDMETHODCALLTYPE HackerContext::DiscardView1(
	/* [annotation] */
	_In_  ID3D11View* pResourceView,
	/* [annotation] */
	_In_reads_opt_(NumRects)  const D3D11_RECT* pRects,
	UINT NumRects)
{
	mOrigContext1->DiscardView1(pResourceView, pRects, NumRects);
}
