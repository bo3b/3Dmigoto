// Wrapper for the ID3D11Device.
// This gives us access to every D3D11 call for a device, and override the pieces needed.

// Object			OS				D3D11 version	Feature level
// ID3D11Device		Win7			11.0			11.0
// ID3D11Device1	Platform update	11.1			11.1
// ID3D11Device2	Win8.1			11.2
// ID3D11Device3	Win10			11.3
// ID3D11Device4					11.4

// Include before util.h (or any header that includes util.h) to get pretty
// version of LockResourceCreationMode:
#include "ThreadPool.h"
#include "lock.h"

#include "HackerDeviceDirectMode.h"
#include "HookedDevice.h"
#include "FrameAnalysis.h"

#include <D3Dcompiler.h>
#include <codecvt>

#include <algorithm>
#include <string>
#include <cctype>

#include <future>

#include <shellscalingapi.h>
#pragma comment(lib, "SHCore")

#include "nvapi.h"
#include "log.h"
#include "util.h"
#include "shader.h"
#include "DecompileHLSL.h"
#include "HackerContextDirectMode.h"
#include "HackerDXGI.h"

#include "D3D11Wrapper.h"
#include "SpriteFont.h"
#include "D3D_Shaders\stdafx.h"
#include "ResourceHash.h"
#include "ShaderRegex.h"
#include "CommandList.h" 
#include "Hunting.h"
#include "HackerShader.h"
#include "HackerRenderTargetView.h"
#include "HackerDepthStencilView.h"
#include "HackerUnorderedAccessView.h"
#include "HackerShaderResourceView.h"
#include "HackerTexture1D.h"
//#include "HackerTexture2D.h"
#include "HackerTexture3D.h"
#include "HackerBuffer.h"
//#include "StereoTexture2D.h"
//#include "DirectModeShaderPatch.h"
//#include "directxmath.h"
//#include "HackerRenderTargetView.h"
//#include "HackerShaderResourceView.h"
//#include "HackerUnorderedAccessView.h"
#include "HackerRasterizerState.h"
#include "HackerSamplerState.h"
#include <sstream>
//#include "HookedRenderTargetView.h"
//#include <iostream>
#include <filesystem>
#include "HackerDXGI.h"
#include <d3d11_4.h>

    // Map DXGI flags to closest D3DPRESENT variants

DWORD D3D9PresentFlags(UINT D3D11Flags)
{
	DWORD D3D9Flags = 0;
	if (D3D11Flags & DXGI_SWAP_CHAIN_FLAG_NONPREROTATED)
		D3D9Flags |= D3DPRESENTFLAG_NOAUTOROTATE;
	if (D3D11Flags & DXGI_SWAP_CHAIN_FLAG_RESTRICTED_CONTENT)
		D3D9Flags |= D3DPRESENTFLAG_RESTRICTED_CONTENT;
	if (D3D11Flags & DXGI_SWAP_CHAIN_FLAG_RESTRICT_SHARED_RESOURCE_DRIVER)
		D3D9Flags |= D3DPRESENTFLAG_RESTRICT_SHARED_RESOURCE_DRIVER;
	if (D3D11Flags & DXGI_SWAP_CHAIN_FLAG_FULLSCREEN_VIDEO)
		D3D9Flags |= D3DPRESENTFLAG_VIDEO;
	return D3D9Flags;
}

    // Convert from DXGI/DX11 formats to DX9/D3DFormats
    // TODO: Some formats are not directly mappable.
    // Revisit when we find games that don't map.

D3DFORMAT D3D9BackBufferFormat(DXGI_FORMAT format)
{
	switch (format)
	{
		case DXGI_FORMAT_R10G10B10A2_TYPELESS:
		case DXGI_FORMAT_R10G10B10A2_UNORM:
		case DXGI_FORMAT_R10G10B10A2_UINT:
			return D3DFMT_A2R10G10B10;
		default:
			return D3DFMT_A8R8G8B8;
	}
}
DXGI_FORMAT D3D11_D3D9_BackBufferSharedSurfaceFormat(DXGI_FORMAT format)
{
	switch (format)
	{
	case DXGI_FORMAT_B8G8R8A8_UNORM:
	case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:
	case DXGI_FORMAT_B8G8R8X8_UNORM:
	case DXGI_FORMAT_R10G10B10A2_UNORM:
		return format;
	default:
		return DXGI_FORMAT_B8G8R8A8_UNORM;

	}
}
void HackerDeviceDirectMode::DetectDepthBuffer(bool *detect_ran, bool *changed)
{
	if (G->frame_no % 30)
	{
		*detect_ran = false;
		*changed = false;
		return;
	}
	//Profiling::State profiling_state_depth_buffer;
	//if (Profiling::mode == Profiling::Mode::SUMMARY)
		//Profiling::start(&profiling_state_depth_buffer);
	*detect_ran = true;
	bool _changed = false;
	EnterCriticalSectionPretty(&csDepthSources);
	LogInfo("  DetectDepthSource - depth sources count = %zu \n", depth_sources.size());
	if (!depth_sources.empty())
	{
		HackerTexture2D *best_match = nullptr;
		depth_source_info *best_info = nullptr;
		
		if (depth_sources.size() == 1 && depth_sources[0]->depth_info.stats.vertices_count > 2000)
		{
			best_match = depth_sources[0];
			best_info = &depth_sources[0]->depth_info;
		}
		else
		{
			for (auto it = depth_sources.begin(); it != depth_sources.end(); ++it)
			{
				HackerTexture2D* depth_source = (*it);
				depth_source_info* depth_info = &depth_source->depth_info;
				LogInfo("  depth_source - %p, depth_info->stats.vertices_count - %i, depth_info->stats.drawcall_count - %i \n", depth_source, depth_info->stats.vertices_count, depth_info->stats.drawcall_count);
				if (depth_info->stats.drawcall_count == 0 || depth_info->stats.vertices_count <= 2000)
					continue;
				if (!best_info || (depth_info->stats.vertices_count * (1.2f - float(depth_info->stats.drawcall_count) / mHackerContextDM->stats.drawcall_count)) >= (best_info->stats.vertices_count * (1.2f - float(best_info->stats.drawcall_count) / mHackerContextDM->stats.drawcall_count)))
				{
					if (best_info) {
						best_info->stats.drawcall_count = best_info->stats.vertices_count = 0;
						best_info->dirty_viewport = D3DRECT{ 0, 0, 0, 0 };
					}
					best_match = depth_source;
					best_info = depth_info;
				}
				else {
					depth_info->stats.drawcall_count = depth_info->stats.vertices_count = 0;
					depth_info->dirty_viewport = D3DRECT{ 0, 0, 0, 0 };
				}
			}
		}
		LeaveCriticalSection(&csDepthSources);
		preserve_depth_buffers = G->preserve_depth_buffers;
		if (best_match != nullptr)
		{
			if (G->mResolutionInfo.from == GetResolutionFrom::DEPTH_BUFFER_DETECTION)
			{
				//FLOAT width = 0;
				//FLOAT height = 0;
				//UINT most_used_viewport = 0;
				//LogInfo(" viewports size - %i \n", best_info->viewports.size());
				//for (auto v : best_info->viewports)
				//{
				//	LogInfo(" vieport width - %f, height - %f, count - %i \n", v.first.first, v.first.second, v.second);
				//	if (v.second > most_used_viewport)
				//	{
				//		LogInfo("most_used_viewport - %i \n", most_used_viewport);
				//		most_used_viewport = v.second;
				//		width = v.first.first;
				//		height = v.first.second;
				//	}
				//}
				//if (best_info->viewports.size() && (best_info->viewports.rbegin()->first != G->mResolutionInfo.width || best_info->viewports.rbegin()->second != G->mResolutionInfo.height))
				//{
				LogInfo("depth buffer width - %i, height - %i \n", best_match->orig_desc.Width, best_match->orig_desc.Height);
				if ((best_info->dirty_viewport.x2 - best_info->dirty_viewport.x1) != G->mResolutionInfo.width || (best_info->dirty_viewport.y2 - best_info->dirty_viewport.y1) != G->mResolutionInfo.height)
				{
					G->mResolutionInfo.width = (best_info->dirty_viewport.x2 - best_info->dirty_viewport.x1);
					G->mResolutionInfo.height = (best_info->dirty_viewport.y2 - best_info->dirty_viewport.y1);
					LogInfo("Got resolution from depth buffer: %ix%i\n",
						G->mResolutionInfo.width, G->mResolutionInfo.height);
					ProcessResources();
				}
			}
			if (depth_buffer != best_match)
			{
				_changed = true;
				LogInfo("  DetectDepthSource - depth_buffer_changed - %p \n", best_match);
				if (depth_buffer) 
				{
					depth_buffer->depth_buffer_preserved_this_frame = false;
					depth_buffer->depth_buffer_copied_this_frame = false;
					depth_buffer->depth_buffer_copied_this_frame_gameres = false;
					if (depth_buffer->depth_buffer_copied_by_game)
						depth_buffer->depth_buffer_copied_by_game->Release();
					depth_buffer->depth_buffer_copied_by_game = nullptr;
					depth_buffer->depth_func_this_frame = false;

					depth_buffer->depth_info.multiple_depth_funcs.clear();
					depth_buffer->multiple_depth_funcs_next_frame = false;
					LogInfo("  DetectDepthSource - depth_buffer \n");
				}
				depth_buffer = best_match;
				if (!depth_buffer->depth_buffer_shader_resource_view)
					DepthBufferCopy(best_match);					
			}
			if (preserve_depth_buffers)
			{
				depth_clear_index_override = (std::numeric_limits<UINT>::max)();
				if (G->clear_index_override <= clear_index)
				{
					depth_clear_index_override = G->clear_index_override;
				}
			}
			best_info->stats.drawcall_count = best_info->stats.vertices_count = 0;
			best_info->dirty_viewport = D3DRECT{ 0, 0, 0, 0 };
		}
		else {
			//_changed = false;
			if (depth_buffer)
			{
				depth_buffer->depth_buffer_preserved_this_frame = false;
				depth_buffer->depth_buffer_copied_this_frame = false;
				depth_buffer->depth_buffer_copied_this_frame_gameres = false;
				if (depth_buffer->depth_buffer_copied_by_game)
					depth_buffer->depth_buffer_copied_by_game->Release();
				depth_buffer->depth_buffer_copied_by_game = nullptr;
				depth_buffer->depth_func_this_frame = false;

				depth_buffer->depth_info.multiple_depth_funcs.clear();
				depth_buffer->multiple_depth_funcs_next_frame = false;
			}
			LogInfo("  DetectDepthSource - no best match \n");
			depth_buffer = nullptr;
		}
	}else
		LeaveCriticalSection(&csDepthSources);
	mHackerContextDM->stats.drawcall_count = mHackerContextDM->stats.vertices_count = 0;
	*changed = _changed;
	//if (Profiling::mode == Profiling::Mode::SUMMARY)
		//Profiling::end(&profiling_state_depth_buffer, &Profiling::depth_buffer_detection_overhead);
}
void HackerDeviceDirectMode::DepthBufferPostCommandList(bool detect_ran, bool changed)
{
	if (preserve_depth_buffers)
	{
		best_clear_count = 0;
		prev_clear_count = clear_index;
		clear_index = 0;
		preserve_index = next_preserve_index;
	}
	if (changed)
		return;
	//Profiling::State profiling_state_depth_buffer;
	//if (Profiling::mode == Profiling::Mode::SUMMARY)
		//Profiling::start(&profiling_state_depth_buffer);
	if (depth_buffer) 
	{
		depth_buffer->depth_buffer_preserved_this_frame = false;
		depth_buffer->depth_buffer_copied_this_frame = false;
		depth_buffer->depth_buffer_copied_this_frame_gameres = false;
		if (depth_buffer->depth_buffer_copied_by_game)
			depth_buffer->depth_buffer_copied_by_game->Release();
		depth_buffer->depth_buffer_copied_by_game = nullptr;
		depth_buffer->depth_func_this_frame = false;
		if (detect_ran)
		{
			depth_buffer->depth_info.multiple_depth_funcs.clear();
			depth_buffer->multiple_depth_funcs_next_frame = false;
		}
		else if (depth_buffer->multiple_depth_funcs)
			depth_buffer->multiple_depth_funcs_next_frame = true;
	}
	//if (Profiling::mode == Profiling::Mode::SUMMARY)
		//Profiling::end(&profiling_state_depth_buffer, &Profiling::depth_buffer_detection_overhead);
}
bool HackerDeviceDirectMode::DepthBufferCopy(HackerTexture2D *depthBuffer)
{
	HRESULT hr;
	if (depthBuffer != nullptr)
	{
		//depthStencil->depthBufferCleanUp();
		//D3D11_TEXTURE2D_DESC orig_desc;
		D3D11_TEXTURE2D_DESC desc;
		//ID3D11Resource *pResource;
		ID3D11Resource *pShaderResource = nullptr;
		//ID3D11Texture2D *pTex2D;
		//depthStencil->mOrigDepthStencilView->GetResource(&pResource);
		//reinterpret_cast<ID3D11Texture2D*>(pResource)->GetDesc(&desc);
		//pResource->Release();
		depthBuffer->mOrigTexture2D->GetDesc(&desc);
		DXGI_FORMAT non_dsv_fmt = MakeNonDSVFormat(desc.Format);
		D3D11_SHADER_RESOURCE_VIEW_DESC shader_res_desc;
		//if (depthStencil->depth_buffer_multisampled)
		if (depthBuffer->orig_desc.SampleDesc.Count > 1)
		{
			LogInfo("  DetectDepthSource - depth_buffer_multisampled \n");
			if (G->resolve_msaa_depth_buffers)
			{
				LogInfo("  DetectDepthSource - resolve_msaa_depth_buffers \n");
				D3D11_SHADER_RESOURCE_VIEW_DESC to_resolve_shader_res_desc;
				D3D11_UNORDERED_ACCESS_VIEW_DESC unordered_access_desc;
				to_resolve_shader_res_desc.Format = non_dsv_fmt;
				unordered_access_desc.Format = DXGI_FORMAT_R32_FLOAT;
				shader_res_desc.Format = DXGI_FORMAT_R32_FLOAT;
				if (desc.ArraySize == 1) {
					shader_res_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
					shader_res_desc.Texture2D.MostDetailedMip = 0;
					shader_res_desc.Texture2D.MipLevels = -1;
					to_resolve_shader_res_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DMS;
					to_resolve_shader_res_desc.Texture2DMS.UnusedField_NothingToDefine = 0;
					unordered_access_desc.ViewDimension = D3D11_UAV_DIMENSION_TEXTURE2D;
					unordered_access_desc.Texture2D.MipSlice = 0;
				}
				else {
					shader_res_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
					shader_res_desc.Texture2DArray.MostDetailedMip = 0;
					shader_res_desc.Texture2DArray.MipLevels = -1;
					shader_res_desc.Texture2DArray.ArraySize = desc.ArraySize;
					shader_res_desc.Texture2DArray.FirstArraySlice = 0;
					to_resolve_shader_res_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DMSARRAY;
					to_resolve_shader_res_desc.Texture2DMSArray.ArraySize = desc.ArraySize;
					to_resolve_shader_res_desc.Texture2DMSArray.FirstArraySlice = 0;
					unordered_access_desc.ViewDimension = D3D11_UAV_DIMENSION_TEXTURE2DARRAY;
					unordered_access_desc.Texture2DArray.MipSlice = 0;
					unordered_access_desc.Texture2DArray.ArraySize = desc.ArraySize;
					unordered_access_desc.Texture2DArray.FirstArraySlice = 0;
				}
				if (!this->preserve_depth_buffers && is_dsv_format(desc.Format) == 2 && (desc.BindFlags & D3D11_BIND_SHADER_RESOURCE))
				{
					LogInfo("  DetectDepthSource - to resolve = orig resource \n");
					desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS;
					hr = GetPassThroughOrigDevice1()->CreateShaderResourceView(depthBuffer->mOrigTexture2D, &to_resolve_shader_res_desc, &depthBuffer->depth_buffer_to_resolve_shader_resource);
					if (FAILED(hr))
					{
						LogInfo("Failed to create depth buffer to resolve shader resource from orig resource! HRESULT is=%d \n",
							hr);
						goto failed;
					}
					migotoResourceCount++;
				}
				else {
					LogInfo("  DetectDepthSource - to resolve = intermediate resource \n");
					desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
					desc.Format = MakeTypeless(desc.Format);
					hr = GetPassThroughOrigDevice1()->CreateTexture2D(&desc, nullptr, &depthBuffer->depth_buffer_to_resolve);
					if (FAILED(hr))
					{
						LogInfo("Failed to create intermediate depth buffer resolve texture! HRESULT is=%d \n",
							hr);
						goto failed;
					}
					migotoResourceCount++;
					hr = GetPassThroughOrigDevice1()->CreateShaderResourceView(depthBuffer->depth_buffer_to_resolve, &to_resolve_shader_res_desc, &depthBuffer->depth_buffer_to_resolve_shader_resource);
					if (FAILED(hr))
					{
						LogInfo("Failed to create depth buffer to resolve shader resource for new resource! HRESULT is=%d \n",
							hr);
						goto failed;
					}
					migotoResourceCount++;
					desc.BindFlags |= D3D11_BIND_UNORDERED_ACCESS;
				}
				desc.Format = DXGI_FORMAT_R32_FLOAT;
				desc.SampleDesc.Count = 1;
				desc.SampleDesc.Quality = 0;
				hr = GetPassThroughOrigDevice1()->CreateTexture2D(&desc, nullptr, &depthBuffer->depth_buffer_resolved);
				if (FAILED(hr))
				{
					LogInfo("Failed to create resolved depth buffer texture! HRESULT is=%d \n",
						hr);
					goto failed;
				}
				migotoResourceCount++;
				hr = GetPassThroughOrigDevice1()->CreateUnorderedAccessView(depthBuffer->depth_buffer_resolved, &unordered_access_desc, &depthBuffer->depth_buffer_resolved_unordered_access_view);
				if (FAILED(hr))
				{
					LogInfo("Failed to create depth buffer resolved unordered access view! HRESULT is=%d \n",
						hr);
					goto failed;
				}
				migotoResourceCount++;
				pShaderResource = depthBuffer->depth_buffer_resolved;
				goto create_shader_resource;
			}
			else {
				if (desc.ArraySize == 1)
				{
					shader_res_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DMS;
					shader_res_desc.Texture2DMS.UnusedField_NothingToDefine = 0;
				}
				else {
					shader_res_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DMSARRAY;
					shader_res_desc.Texture2DMSArray.ArraySize = desc.ArraySize;
					shader_res_desc.Texture2DMSArray.FirstArraySlice = 0;
				}
				goto no_resolve;
			}
		}
		else {
			if (desc.ArraySize == 1) {
				shader_res_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
				shader_res_desc.Texture2D.MostDetailedMip = 0;
				shader_res_desc.Texture2D.MipLevels = -1;
			}
			else {
				shader_res_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
				shader_res_desc.Texture2DArray.MostDetailedMip = 0;
				shader_res_desc.Texture2DArray.MipLevels = -1;
				shader_res_desc.Texture2DArray.ArraySize = desc.ArraySize;
				shader_res_desc.Texture2DArray.FirstArraySlice = 0;
			}
			goto no_resolve;
		}
	no_resolve:
	LogInfo("  DetectDepthSource - no_resolve \n");
		shader_res_desc.Format = non_dsv_fmt;
		if (!this->preserve_depth_buffers && is_dsv_format(desc.Format) == 2 && (desc.BindFlags & D3D11_BIND_SHADER_RESOURCE)) {
			pShaderResource = depthBuffer->mOrigTexture2D;
		}
		else {
			desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
			desc.Format = MakeTypeless(desc.Format);
			hr = GetPassThroughOrigDevice1()->CreateTexture2D(&desc, nullptr, &depthBuffer->depth_buffer_shader_resource);
			if (FAILED(hr))
			{
				LogInfo("Failed to create depth buffer texture! HRESULT is=%x \n",	hr);
				goto failed;
			}
			migotoResourceCount++;
			pShaderResource = depthBuffer->depth_buffer_shader_resource;
		}
	create_shader_resource:
		hr = GetPassThroughOrigDevice1()->CreateShaderResourceView(pShaderResource, &shader_res_desc, &depthBuffer->depth_buffer_shader_resource_view);
		if (FAILED(hr))
		{
			LogInfo("Failed to create depth buffer shader resource! HRESULT is=%d \n",
				hr);
			goto failed;
		}
		migotoResourceCount++;
		depthBuffer->shader_res_desc = shader_res_desc;
	}
	return true;

failed:
	if (depthBuffer)
		depthBuffer->depthBufferCleanUp();
	return false;
}
void HackerDeviceDirectMode::ProcessResources()
{
	ProcessPossiblyStereoResources();
	if (G->auto_detect_depth_buffer)
		ProcessDeferredPossibleDepthBuffers();
	if (G->dm_hud_detection_stencil_tex)
	{
		EnterCriticalSectionPretty(&mHudRTVDescsCS);
		mHudRTVDescs.clear();
		mHudMostUsedHudRTVDescCount = nullptr;
		LeaveCriticalSection(&mHudRTVDescsCS);
	}
	/*if (G->dm_hud_detection_depth_stencil_tex)
	{
		if (mHudDepthStencilGameRes.rtv)
		{
			mHudDepthStencilGameRes.rtv->Release();
			mHudDepthStencilGameRes.rtv = nullptr;
			migotoResourceCount--;
		}
		if (mHudDepthStencilGameRes.srv)
		{
			mHudDepthStencilGameRes.srv->Release();
			mHudDepthStencilGameRes.srv = nullptr;
			migotoResourceCount--;
		}
		if (mHudDepthStencilGameRes.tex)
		{
			mHudDepthStencilGameRes.tex->Release();
			mHudDepthStencilGameRes.tex = nullptr;
			migotoResourceCount--;
		}
		for (auto it : mHudDepthStencilMSGameRes)
		{
			if (it.second.rtv)
			{
				it.second.rtv->Release();
				migotoResourceCount--;
			}
			if (it.second.srv)
			{
				it.second.srv->Release();
				migotoResourceCount--;
			}
			if (it.second.tex)
			{
				it.second.tex->Release();
				migotoResourceCount--;
			}
		}
		mHudDepthStencilMSGameRes.clear();
	}*/
}
void HackerDeviceDirectMode::ProcessPossiblyStereoResources()
{
	EnterCriticalSectionPretty(&mCSPossiblyStereoResources);
	for (HackerResource *pRes : mPossiblyStereoResources)
	{
		LogDebug("  mPossiblyStereoResources = %p \n", pRes);
		if (stereo_rendertarget(pRes->width, pRes->height))
		//if (pRes->height >= (UINT)G->mResolutionInfo.height && pRes->width >= (UINT)G->mResolutionInfo.width)
			pRes->deferred_stereoize(mHackerContextDM);
		pRes->m_possibly_stereo = false;
	}
	mPossiblyStereoResources.clear();
	LeaveCriticalSection(&mCSPossiblyStereoResources);
}
void HackerDeviceDirectMode::ProcessDeferredPossibleDepthBuffers()
{
	EnterCriticalSectionPretty(&mCSDeferredPossibleDepthBuffers);
	for (HackerTexture2D* pTex : mDeferredPossibleDepthBuffers)
	{
		LogDebug("  mDeferredPossibleDepthBuffers = %p \n", pTex);
		PossibleDepthBuffer(pTex);
	}
	mDeferredPossibleDepthBuffers.clear();
	LeaveCriticalSection(&mCSDeferredPossibleDepthBuffers);
}
bool HackerDeviceDirectMode::IsPossibleDepthBuffer(HackerTexture2D* pHackerTex)
{
	switch (G->auto_detect_depth_buffer_source_mode)
	{
	case 0:
		return true;// (float)pHackerTex->orig_desc.Width / (float)pHackerTex->orig_desc.Height == (float)GetHackerSwapChain()->mHackerBackBuffers[0]->orig_desc.Width / (float)GetHackerSwapChain()->mHackerBackBuffers[0]->orig_desc.Height;
	case 1:
		return ((!(pHackerTex->orig_desc.SampleDesc.Count > 1) || !G->ignore_msaa_depth_buffers) && !((pHackerTex->orig_desc.Width < G->mResolutionInfo.width * 0.95 || pHackerTex->orig_desc.Width > G->mResolutionInfo.width * 1.05) ||
			(pHackerTex->orig_desc.Height < G->mResolutionInfo.height * 0.95 || pHackerTex->orig_desc.Height > G->mResolutionInfo.height * 1.05)));
	/*case 2:
		return pHackerTex->orig_desc.Width >= G->mResolutionInfo.width && pHackerTex->orig_desc.Height >= G->mResolutionInfo.height;*/
	}
	/*if (G->auto_detect_depth_buffer_source_mode == 0)
		return (float)pHackerTex->orig_desc.Width / (float)pHackerTex->orig_desc.Height == (float)GetHackerSwapChain()->mHackerBackBuffers[0]->orig_desc.Width / (float)GetHackerSwapChain()->mHackerBackBuffers[0]->orig_desc.Height;
	return ((!(pHackerTex->orig_desc.SampleDesc.Count > 1) || !G->ignore_msaa_depth_buffers) && !((pHackerTex->orig_desc.Width < G->mResolutionInfo.width * 0.95 || pHackerTex->orig_desc.Width > G->mResolutionInfo.width * 1.05) ||
		(pHackerTex->orig_desc.Height < G->mResolutionInfo.height * 0.95 || pHackerTex->orig_desc.Height > G->mResolutionInfo.height * 1.05)));*/
}
//void HackerDeviceDirectMode::CreateResolveViews(D3D11_TEXTURE2D_DESC* pDesc, ID3D11Texture2D* src, ID3D11Texture2D* dst, ID3D11ShaderResourceView** pMSAAResourceView, ID3D11UnorderedAccessView** pResolvedResourceView)
//{
//	D3D11_SHADER_RESOURCE_VIEW_DESC to_resolve_shader_res_desc;
//	D3D11_UNORDERED_ACCESS_VIEW_DESC unordered_access_desc;
//	DXGI_FORMAT fmt = EnsureNotTypeless(MakeNonDSVFormat(pDesc->Format));
//	to_resolve_shader_res_desc.Format = fmt;
//	unordered_access_desc.Format = fmt;
//	if (pDesc->ArraySize > 1) {
//		to_resolve_shader_res_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DMSARRAY;
//		to_resolve_shader_res_desc.Texture2DMSArray.ArraySize = pDesc->ArraySize;
//		to_resolve_shader_res_desc.Texture2DMSArray.FirstArraySlice = 0;
//		unordered_access_desc.ViewDimension = D3D11_UAV_DIMENSION_TEXTURE2DARRAY;
//		unordered_access_desc.Texture2DArray.ArraySize = pDesc->ArraySize;
//		unordered_access_desc.Texture2DArray.MipSlice = 0;
//		unordered_access_desc.Texture2DArray.FirstArraySlice = 0;
//	}
//	else {
//		to_resolve_shader_res_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DMS;
//		unordered_access_desc.ViewDimension = D3D11_UAV_DIMENSION_TEXTURE2D;
//		unordered_access_desc.Texture2D.MipSlice = 0;
//	}
//	mOrigDevice1->CreateShaderResourceView(src, &to_resolve_shader_res_desc, pMSAAResourceView);
//	mOrigDevice1->CreateUnorderedAccessView(dst, &unordered_access_desc, pResolvedResourceView);
//}
//void HackerDeviceDirectMode::ResolveTex2DMin(D3D11_TEXTURE2D_DESC* pDesc, ID3D11ShaderResourceView* pMSAAResourceView, ID3D11UnorderedAccessView* pResolvedResourceView)
//{
//	ID3D11ComputeShader* pResolveShader = nullptr;
//	int components = NumComponents(pDesc->Format);
//	if (pDesc->ArraySize > 1)
//	{
//		switch (components)
//		{
//		case 3:
//			pResolveShader = mResolveShaderArrayMin3;
//			break;
//		case 2:
//			pResolveShader = mResolveShaderArrayMin2;
//			break;
//		case 1:
//			pResolveShader = mResolveShaderArrayMin;
//			break;
//		default:
//			pResolveShader = mResolveShaderArrayMin4;
//			break;
//		}
//	}
//	else {
//		switch (components)
//		{
//		case 3:
//			pResolveShader = mResolveShaderMin3;
//			break;
//		case 2:
//			pResolveShader = mResolveShaderMin2;
//			break;
//		case 1:
//			pResolveShader = mResolveShaderMin;
//			break;
//		default:
//			pResolveShader = mResolveShaderMin4;
//			break;
//		}
//	}
//	ResolveTex2D(pResolveShader, pMSAAResourceView, pResolvedResourceView, pDesc->Width, pDesc->Height);
//}
//void HackerDeviceDirectMode::ResolveTex2DMax(D3D11_TEXTURE2D_DESC* pDesc, ID3D11ShaderResourceView* pMSAAResourceView, ID3D11UnorderedAccessView* pResolvedResourceView)
//{
//	ID3D11ComputeShader* pResolveShader = nullptr;
//	int components = NumComponents(pDesc->Format);
//	if (pDesc->ArraySize > 1)
//	{
//		switch (components)
//		{
//		case 3:
//			pResolveShader = mResolveShaderArrayMax3;
//			break;
//		case 2:
//			pResolveShader = mResolveShaderArrayMax2;
//			break;
//		case 1:
//			pResolveShader = mResolveShaderArrayMax;
//			break;
//		default:
//			pResolveShader = mResolveShaderArrayMax4;
//			break;
//		}
//	}
//	else {
//		switch (components)
//		{
//		case 3:
//			pResolveShader = mResolveShaderMax3;
//			break;
//		case 2:
//			pResolveShader = mResolveShaderMax2;
//			break;
//		case 1:
//			pResolveShader = mResolveShaderMax;
//			break;
//		default:
//			pResolveShader = mResolveShaderMax4;
//			break;
//		}
//	}
//	ResolveTex2D(pResolveShader, pMSAAResourceView, pResolvedResourceView, pDesc->Width, pDesc->Height);
//}

static bool shader_variable_is_matrix(D3D_SHADER_VARIABLE_CLASS shader_variable_class)
{
	switch (shader_variable_class)
	{
	case D3D_SVC_MATRIX_ROWS:
	case D3D_SVC_MATRIX_COLUMNS:
		return true;
	default:
		return false;
	}
}
struct MAXTRIX_CONSTANT_BUFFER
{
	DirectX::XMFLOAT4X4 mMatrix;
};
struct MATRIX_CONSTANT_BUFFER_INFO
{
	float mDP4;
};
void HackerDeviceDirectMode::copy_matrix_buffer(MatrixBinding* pBinding, bool DP4, HackerContextDirectMode * pContext)
{
	//if (matrix_copied_constant_buffer) 
	//{
	//	matrix_copied_constant_buffer->Release();
	//	matrix_copied_constant_buffer = nullptr;
	//}
	//pContext->GetActualPassThroughOrigContext1()->VSGetConstantBuffers(pBinding->mBufferBindPoint, 1, &matrix_copied_constant_buffer);
	//if (!matrix_copied_constant_buffer)
	//	return;
	ID3D11Buffer* cBuffer = nullptr;
	pContext->GetActualPassThroughOrigContext1()->VSGetConstantBuffers(pBinding->mBufferBindPoint, 1, &cBuffer);
	if (!cBuffer)
		return;
	D3D11_BOX src_box;
	src_box.front = 0;
	src_box.back = 1;
	src_box.top = 0;
	src_box.bottom = 1;
	src_box.left = pBinding->mMatrixOffset;
	src_box.right = pBinding->mMatrixOffset + 64;
	//EnterCriticalSectionPretty(&matrix_buffer_cs);
	//pContext->GetActualPassThroughOrigContext1()->CopySubresourceRegion(matrix_copied_buffer, 0, 0, 0, 0, matrix_copied_constant_buffer, 0, &src_box);
	////if (mHackerContextDM == pContext)
	////{
	////}
	//
	////pContext->GetPassThroughOrigContext1()->CopySubresourceRegion(matrix_copied_buffer, 0 , pInfo->mMatrixRowMajor ? 0 : 64, 0, 0, cBuffer, 0, &src_box);
	////matrix_copied_constant_buffer->Release();
	//matrix_copied = *pBinding;
	pContext->GetActualPassThroughOrigContext1()->CopySubresourceRegion(matrix_copied_buffer, 0, 0, 0, 0, cBuffer, 0, &src_box);
//	pContext->GetActualPassThroughOrigContext1()->CopyResource(matrix_copied_buffer_staging, matrix_copied_buffer);
	//pContext->GetPassThroughOrigContext1()->CopySubresourceRegion(matrix_copied_buffer, 0 , pInfo->mMatrixRowMajor ? 0 : 64, 0, 0, cBuffer, 0, &src_box);
	cBuffer->Release();
	if (matrix_copied_buffer_dp4 != DP4)// || matrix_copied_buffer_pre_multiplication != pInfo->mMatrixPreMultiplied)
	{
		LogDebug("    Copy Matrix Buffer - updating info buffer \n");
		MATRIX_CONSTANT_BUFFER_INFO info;
		info.mDP4 = (float)DP4;
		//info.mMatrixRowMajor = pInfo->mMatrixRowMajor;
		//info.mMatrixPreMultiplied = pInfo->mMatrixPreMultiplied;

		D3D11_MAPPED_SUBRESOURCE mapping;
		HRESULT hr = pContext->GetActualPassThroughOrigContext1()->Map(matrix_copied_buffer_info, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapping);
		if (FAILED(hr))
			LogDebug("    Copy Matrix Buffer - failed to map info buffer \n");
		else {
			std::memcpy(mapping.pData, &info, sizeof(MATRIX_CONSTANT_BUFFER_INFO));
			pContext->GetActualPassThroughOrigContext1()->Unmap(matrix_copied_buffer_info, 0);
		}
		matrix_copied_buffer_dp4 = DP4;
		//matrix_copied_buffer_row_major = pInfo->mMatrixRowMajor;
		//matrix_copied_buffer_pre_multiplication = pInfo->mMatrixPreMultiplied;
	}
	matrix_buffer_copied_this_frame = true;
//	copied_matrix_vs = pContext->mSetVertexShader;
	//LeaveCriticalSection(&matrix_buffer_cs);
	copied_matrix_vs_hash = pContext->mSetVertexShader->mHash;
	LogDebug("    Copy Matrix Buffer, BufferBindPoint - %i, MatrixOffset - %i , DP4 - %i \n", pBinding->mBufferBindPoint, pBinding->mMatrixOffset, DP4);// , pInfo->mMatrixPreMultiplied);
}
//case insensitive
bool string_contains(const std::string & string, const std::string & substring)
{
	auto it = std::search(
		string.begin(), string.end(),
		substring.begin(), substring.end(),
		[](char ch1, char ch2) { return std::toupper(ch1) == std::toupper(ch2); }
	);
	return (it != string.end());
}
static bool matrix_name_possibly_contains_projection(LPCSTR name)
{
	return string_contains(name, "p");
}
void HackerDeviceDirectMode::ShaderAnalyzer(const void *pShaderBytecode, SIZE_T BytecodeLength, std::unordered_map<MatrixBinding, MatrixInfo>* pMatrices, std::unordered_map<std::pair<uint32_t, uint32_t>, MatrixDef, pair_hash>* pMatrixDefs, std::vector<uint32_t>* pCBsPossibleMatricesRelAddress, PosMatrixRelAddress* pPosMatrixRelAddress, bool* pVPosXYScaled, MatrixBinding* pPosMatrix, MatrixInfo* pPosMatrixInfo, bool* pPosMatrixDP4, bool* pPosMatrixStandardPattern, bool* pPosMatrixFound, std::vector<UINT>* pBoundTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool *pContains2DUAV, std::vector<output_param>* pOutput_signature, int* pOutputVPosReg, int* pOutputVPosIndex, int* pOutputMaxReg, bool* pContainsRTArrayIndex, int* pInputMaxReg)
{
	DMShaderAnalyzer(pShaderBytecode, BytecodeLength, pMatrices, pMatrixDefs, pCBsPossibleMatricesRelAddress, pPosMatrixRelAddress, pVPosXYScaled, pPosMatrix, pPosMatrixInfo, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound, G->all_matrices_from_bytecode, G->StereoParamsReg, G->IniParamsReg, pBoundTextures, pUAVs, pContains2DUAV, pOutput_signature, pOutputVPosReg, pOutputVPosIndex, pOutputMaxReg, pContainsRTArrayIndex, pInputMaxReg);
	LogDebug(" Shader Analyzer, matrix count - %i, matrix def count - %i, possible matrix rel address count - %i, vPosMatrixDP4 - %i, vPosMatrixStandardPattern - %i, vPosMatrixFound - %i, vPosMatrixInfo - %s, output signature size - %i, vPosXYScaled - %i \n", pMatrices->size(), pMatrixDefs->size(), pCBsPossibleMatricesRelAddress ? pCBsPossibleMatricesRelAddress->size() : -1, *pPosMatrixDP4, *pPosMatrixStandardPattern, *pPosMatrixFound, pPosMatrixInfo->def.name.c_str(), pOutput_signature ? pOutput_signature->size() : -1, pVPosXYScaled ? *pVPosXYScaled : -1);
	if (gLogDebug && pPosMatrixFound && *pPosMatrixFound && pPosMatrix)
		LogDebug("mBufferBindPoint - %i, mMatrixOffset - %i \n", pPosMatrix->mBufferBindPoint, pPosMatrix->mMatrixOffset);
	if (pPosMatrixFound && *pPosMatrixFound)
	{
		EnterCriticalSection(&matrices_cs);
		std::unordered_map<std::string, UINT>::iterator i = m_matrices.find(pPosMatrixInfo->def.name);
		//LogDebug("    Reflected constant buffers matrix: %s - offset - %i, variable_class - %i \n", shader_variable_desc.Name, shader_variable_desc.StartOffset, shader_type_desc.Class);
		if (i == m_matrices.end())
		{
			m_matrices.emplace(pPosMatrixInfo->def.name, 0);
		}
		else {
			i->second++;
			LogDebug("    Reflected matrix : %s - shader ref count - %i \n", i->first.c_str(), i->second);
			if (i->second > m_most_used_matrix_count)
			{
				m_most_used_matrix = i->first;
				m_most_used_matrix_count = i->second;
				LogDebug("    Reflected matrix most used : %s - shader ref count - %i \n", m_most_used_matrix.c_str(), m_most_used_matrix_count);
			}
		}
		LeaveCriticalSection(&matrices_cs);
	}
}
static bool DMLoadCachedAutoPatchedShader(const wchar_t *binPath, __out char* &pCode, SIZE_T &pCodeSize)
{
	HANDLE f;
	DWORD codeSize, readSize;

	f = CreateFile(binPath, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (f == INVALID_HANDLE_VALUE)
		return false;

	LogInfoW(L"    Replacement binary shader found: %s\n", binPath);
	codeSize = GetFileSize(f, 0);
	pCode = new char[codeSize];
	if (!ReadFile(f, pCode, codeSize, &readSize, 0)
		|| codeSize != readSize)
	{
		LogInfo("    Error reading binary file.\n");
		goto err_free_code;
	}

	pCodeSize = codeSize;
	LogInfo("    Bytecode loaded. Size = %Iu\n", pCodeSize);
	CloseHandle(f);

	return true;

err_free_code:
	delete[] pCode;
	pCode = NULL;
bail_close_handle:
	CloseHandle(f);
	return false;
}
HackerDeviceDirectMode::HackerDeviceDirectMode(ID3D11Device1 *pDevice1, ID3D11DeviceContext1 *pContext1, UINT UAVSlotCount) :
	HackerDevice(pDevice1, pContext1, UAVSlotCount),
	mHackerSwapChainDM(nullptr),
	nearest_w(G->dm_actual_convergence),
	matrix_copied_buffer(nullptr),
	//last_working_matrix_copied_buffer(nullptr),
	//last_working_matrix_copied_buffer_uav(nullptr),
//	matrix_copied_buffer_staging(nullptr),
	depth_sources(std::vector<HackerTexture2D*>()),
	preserve_depth_buffers(false),
	//migotoResourceCount(0),
	depth_clear_index_override((std::numeric_limits<UINT>::max)()),
	prev_clear_count(0),
	best_clear_count(0),
	clear_index(0),
	next_preserve_index(0),
	preserve_index(0),
	matrix_buffer_copied_this_frame(false),
	//matrix_copied_buffer(nullptr),
	matrix_copied_buffer_info(nullptr),
	matrix_copied_buffer_dp4(false),
	m_matrices(std::unordered_map<std::string, UINT>()),
	m_most_used_matrix(""),
	m_most_used_matrix_count(0),
	mRealBackBufferRenderTargetView(nullptr),
	mFakeBackBufferShaderResourceViewLeft(nullptr),
	mFakeBackBufferShaderResourceViewRight(nullptr),
	mFakeBackBufferShaderResourceView(nullptr),
	mRealBackBufferUnorderedAccessView(nullptr),
	mOverlayRTVLeft(nullptr),
	mOverlayRTVRight(nullptr),
	mLinearSampler(nullptr),
	mRealBackBuffer(nullptr),
	mFullscreenQuadVS(nullptr),
	mResolveShaderMax(nullptr),
	mResolveShaderMin(nullptr),
	mResolveShaderArrayMax(nullptr),
	mResolveShaderArrayMin(nullptr),
	mResolveShaderAvg(nullptr),
	mResolveShaderArrayAvg(nullptr),
	/*mResolveShaderMax2(nullptr),
	mResolveShaderMin2(nullptr),
	mResolveShaderArrayMax2(nullptr),
	mResolveShaderArrayMin2(nullptr),*/
	mResolveShaderAvg2(nullptr),
	mResolveShaderArrayAvg2(nullptr),
	/*mResolveShaderMax3(nullptr),
	mResolveShaderMin3(nullptr),
	mResolveShaderArrayMax3(nullptr),
	mResolveShaderArrayMin3(nullptr),*/
	mResolveShaderAvg3(nullptr),
	mResolveShaderArrayAvg3(nullptr),
	//mResolveShaderMax4(nullptr),
	//mResolveShaderMin4(nullptr),
	//mResolveShaderArrayMax4(nullptr),
	//mResolveShaderArrayMin4(nullptr),
	mResolveShaderAvg4(nullptr),
	mResolveShaderArrayAvg4(nullptr),
	mSamplePS(nullptr),
	mDMMappedStereoEnabled(G->dm_stereo_enabled),
	mDMMappedConvergence(G->dm_actual_convergence),
	mDMMappedSeparation(G->dm_actual_separation),
	mDMMappedPrevSeparation(G->dm_prev_final_separation),
	mDMMappedPrevConvergence(G->dm_prev_convergence),
	mDMMappedNearestW(G->dm_actual_convergence),
	mDMMappedHudOffset(0.0f),
	mono_right(nullptr),
	mono_left(nullptr),
	right(nullptr),
	left(nullptr),
	monoRightSRV(nullptr),
	monoLeftSRV(nullptr),
	rightSRV(nullptr),
	leftSRV(nullptr),
	auto_convergence_buf(nullptr),
	auto_convergence_staging_buf(nullptr),
	auto_convergence_rtv(nullptr),
	depth_info_params_buf(nullptr),
	nearest_w_uav_buf(nullptr),
	auto_convergence_uav_buf(nullptr),
	auto_convergence_uav_cpu_buf(nullptr),
	auto_convergence_uav_gpu_buf(nullptr),
	auto_convergence_uav_staging_buf(nullptr),
	nearest_w_uav_staging_buf(nullptr),
	auto_convergence_uav_gpu_uav(nullptr),
	auto_convergence_uav(nullptr),
	buffers_staging(nullptr),

	auto_convergence_uav_result_buf(nullptr),
	auto_convergence_uav_result(nullptr),
	auto_convergence_uav_result_staging_buf(nullptr),

	prev_time(0.0f),
	new_convergence(-1.0f),
	scale(1.0f),
	user_popout_bias(0.0f),
	last_calculated_convergence(DirectX::XMFLOAT4(-1.0f, -1.0f, -1.0f, -1.0f)),
	user_convergence_delta(0.0f),
	judder(false),
	judder_time(0.0f),
	staging(false),
	sliEnabled(false),
	afrSpecific(!G->dm_auto_convergence_afr_specific),
	depth_input_buf(nullptr),
	//depth_input_uav(nullptr),
	mtnbscaledCS(nullptr),
		msbsscaledCS(nullptr),
	mtnbscaledCS3DV(nullptr),
	msbsscaledCS3DV(nullptr),
		mScaleFromArraySBSPS(nullptr),
	mScaleFromArrayTNBPS(nullptr),
	mScaleFromArraySBSPS3DV(nullptr),
	mScaleFromArrayTNBPS3DV(nullptr),
	mScaleFromArrayTNBReversedPS(nullptr),
	mScaleFromArrayTNBReversedPS3DV(nullptr),
	mScaleFromArraySBSReversedPS(nullptr),
	mScaleFromArraySBSReversedPS3DV(nullptr),

	mScaleFromArrayInterlacedPS(nullptr),
	mScaleFromArrayInterlacedPS3DV(nullptr),

	mScaleFromArrayInterlacedReversedPS(nullptr),
	mScaleFromArrayInterlacedReversedPS3DV(nullptr),

	mtnbreversedscaledCS(nullptr),
	msbsreversedscaledCS(nullptr),
	mtnbreversedscaledCS3DV(nullptr),
	msbsreversedscaledCS3DV(nullptr),

	minterlacedscaledCS(nullptr),
	minterlacedscaledCS3DV(nullptr),

	minterlacedreversedscaledCS(nullptr),
	minterlacedreversedscaledCS3DV(nullptr),

	mScaleFromArrayCheckerboardPS(nullptr),
	mScaleFromArrayCheckerboardPS3DV(nullptr),
	mScaleFromArrayCheckerboardReversedPS(nullptr),
	mScaleFromArrayCheckerboardReversedPS3DV(nullptr),

	mcheckerboardscaledCS(nullptr),
	mcheckerboardreversedscaledCS(nullptr),
	mcheckerboardscaledCS3DV(nullptr),
	mcheckerboardreversedscaledCS3DV(nullptr),

	mArrayToDoubleWidthPS(nullptr),
	mArrayToDoubleWidthMSPS(nullptr),
	mArrayToDoubleWidthPS3DV(nullptr),
	mArrayToDoubleWidthMSPS3DV(nullptr),
	mScaleVS(nullptr),
	mScalePS(nullptr),
	mAutoConvergenceDownscale(nullptr),
	mAutoConvergenceDownscaleHalfMax(nullptr),
		mAutoConvergenceDownscaleHalfMaxUAV(nullptr),
		mAutoConvergenceAutoHudUAV(nullptr),
		mAutoConvergenceUAV(nullptr),
	mUpdateSep(nullptr),
		mUpdateStereoParams(nullptr),
		mUpdateStereoParamsNearestW(nullptr),
		mUpdateConv(nullptr),
		mUpdateIniParamsCS(nullptr),
		mAutoConvergenceUAVMinCS_32_16(nullptr),
		mAutoConvergenceUAVMinCS_4_2(nullptr),
		mAutoConvergenceUAVMaxCS_32_16(nullptr),
		mAutoConvergenceUAVMaxCS_4_2(nullptr),
	mNearestWPS(nullptr),
		//mNearestWAutoHudPS(nullptr),
		mNearestWUAVPS(nullptr),
		mNearestWAutoHudUAVPS(nullptr),
		auto_convergence_downscale128_cs(nullptr),
		auto_convergence_cs_uav(nullptr),
		auto_convergence_cs_4_2(nullptr),
		auto_convergence_cs_4_2_uav(nullptr),
		auto_convergence_cs_srv(nullptr),
		auto_convergence_cs_rtv(nullptr),
	auto_convergence_downscale128(nullptr),
	auto_convergence_downscale64(nullptr),
	auto_convergence_downscale32(nullptr),
	auto_convergence_downscale16(nullptr),
	auto_convergence_downscale8(nullptr),
	auto_convergence_downscale4(nullptr),
	auto_convergence_downscale2(nullptr),
	auto_convergence_downscale1(nullptr),

	auto_convergence_downscale128_srv(nullptr),
	auto_convergence_downscale64_srv(nullptr),
	auto_convergence_downscale32_srv(nullptr),
	auto_convergence_downscale16_srv(nullptr),
	auto_convergence_downscale8_srv(nullptr),
	auto_convergence_downscale4_srv(nullptr),
	auto_convergence_downscale2_srv(nullptr),
	auto_convergence_downscale1_srv(nullptr),

	auto_convergence_downscale128_rtv(nullptr),
	auto_convergence_downscale64_rtv(nullptr),
	auto_convergence_downscale32_rtv(nullptr),
	auto_convergence_downscale16_rtv(nullptr),
	auto_convergence_downscale8_rtv(nullptr),
	auto_convergence_downscale4_rtv(nullptr),
	auto_convergence_downscale2_rtv(nullptr),
	auto_convergence_downscale1_rtv(nullptr),
	_depthFunc(D3D11_COMPARISON_FUNC::D3D11_COMPARISON_LESS),
		mStereoParamsBuf(nullptr),
		mStereoParamsSRV(nullptr),
		mono_left_cb(nullptr),
		mono_right_cb(nullptr), 
		mono_cb_dirty(false), 
		lastUpdatedBuf(nullptr),
		update_conv_buf(nullptr),
		update_sep_buf(nullptr),
		update_stereoparams_buf(nullptr),
		update_stereoparams_nearestw_buf(nullptr),
		auto_convergence_uav_gpu_update_buf(nullptr), 
		mIniTextureStaging(nullptr), 
		mIniTextureStagingUAV(nullptr),
		mUpdateIniParamsDataBuf(nullptr),
		mUpdateIniParamsDataBufSRV(nullptr), 
		//mHudDepthBuffer(nullptr),
		//mMaxHudDepthBufferCount(0),
	//	matrix_copied_constant_buffer(nullptr), 
		matrix_near_plane(-1.0f), 
		mHudMostUsedHudRTVDescCount(nullptr),
		mHudTex(nullptr),
		mHudSRV(nullptr),
		mHudRTV(nullptr),
		mCreateHudTex(false), 
		mHudBS(nullptr), 
		//copied_matrix_vs(nullptr), 
		//copied_matrix_result_vs(nullptr), 
		copied_matrix_vs_hash(0), 
		copied_matrix_result_vs_hash(0),
		//skip_next_copied_matrix_vs_hash(0),
		copied_matrix_strictness(2), 
		avg_nearest_w_count(0.0f),
		avg_nearest_w_sum(0.0f)
		//hud_depth(G->dm_convergence), 
		//new_auto_hud_depth(G->dm_convergence)
{
	//mRealOrigDevice1 = pDevice1;
	//GetPassThroughOrigContext1() = pContext1;
	
	mDeviceProxy = new HackerDeviceDirectModeProxy(pDevice1, pContext1, this);
	//mOrigDevice1 = mDeviceProxy;
	//mRealOrigDevice1 = mDeviceProxy;

	sliState.version = NV_GET_CURRENT_SLI_STATE_VER;
	NvAPI_Status status;

	status = Profiling::NvAPI_D3D_GetCurrentSLIState(GetPossiblyHookedOrigDevice1(), &sliState);
	if (status != NVAPI_OK) {
		LogInfo("Unable to retrieve SLI state from nvapi\n");
		afrSpecific = true;
	}
	else {
		sliEnabled = sliState.maxNumAFRGroups > 1;
		if (!sliEnabled)
			afrSpecific = true;
	}
	InitializeCriticalSection(&mRasterStatesCS);
	InitializeCriticalSection(&mRasterStatesCS1);
	if (G->matrix_analyzer)
	{
		InitializeCriticalSection(&copied_matrix_cs);
		InitializeCriticalSection(&matrices_cs);
		D3D11_BUFFER_DESC desc;
		desc.ByteWidth = 64;
		desc.MiscFlags = 0;
		desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
		desc.StructureByteStride = 0;
		desc.CPUAccessFlags = 0;
		desc.Usage = D3D11_USAGE_DEFAULT;
		MAXTRIX_CONSTANT_BUFFER cb_data;
		cb_data.mMatrix = { 0, 0, 0, 0 , 0, 0, 0, 0 , 0, 0, 0, 0 , 0, 0, 0, 0};
		//cb_data.mMatrixColumnMajor = { 0, 0, 0, 0 , 0, 0, 0, 0 , 0, 0, 0, 0 , 0, 0, 0, 0 };
		D3D11_SUBRESOURCE_DATA data;
		data.pSysMem = &cb_data;
		data.SysMemPitch = 0;
		data.SysMemSlicePitch = 0;
		HRESULT hr = GetPassThroughOrigDevice1()->CreateBuffer(&desc, &data, &matrix_copied_buffer);
		if (FAILED(hr))
			LogInfo("  Failed to create matrix buffer: %d\n", hr);
		else
			migotoResourceCount++;

		//hr = GetPassThroughOrigDevice1()->CreateBuffer(&desc, &data, &last_working_matrix_copied_buffer);
		//if (FAILED(hr))
		//	LogInfo("  Failed to create matrix buffer: %d\n", hr);
		//else
		//	migotoResourceCount++;

		/*desc.BindFlags = 0;
		desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
		desc.Usage = D3D11_USAGE_STAGING;
		hr = GetPassThroughOrigDevice1()->CreateBuffer(&desc, &data, &matrix_copied_buffer_staging);
		if (FAILED(hr))
			LogInfo("  Failed to create matrix_copied_buffer_staging: %d\n", hr);
		else
			migotoResourceCount++;*/

		desc.ByteWidth = 16;
		desc.Usage = D3D11_USAGE_DYNAMIC;
		desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
		desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
		MATRIX_CONSTANT_BUFFER_INFO cb_info;
		cb_info.mDP4 = 0.0f;

		data.pSysMem = &cb_info;
		hr = GetPassThroughOrigDevice1()->CreateBuffer(&desc, &data, &matrix_copied_buffer_info);
		if (FAILED(hr))
			LogInfo("  Failed to create matrix buffer info: %d\n", hr);
		else
			migotoResourceCount++;

		/*D3D11_BUFFER_DESC last_working_matrix_desc;
		last_working_matrix_desc.ByteWidth = sizeof(DirectX::XMFLOAT4X4);
		last_working_matrix_desc.Usage = D3D11_USAGE_DEFAULT;
		last_working_matrix_desc.BindFlags = D3D11_BIND_UNORDERED_ACCESS;
		last_working_matrix_desc.CPUAccessFlags = 0;
		last_working_matrix_desc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
		last_working_matrix_desc.StructureByteStride = sizeof(DirectX::XMFLOAT4X4);

		data.pSysMem = &cb_data.mMatrix;

		hr = GetPassThroughOrigDevice1()->CreateBuffer(&last_working_matrix_desc, &data,
			&last_working_matrix_copied_buffer);
		if (FAILED(hr))
			LogInfo("    last_working_matrix_copied_buffer call failed with result = %x.\n", hr);
		else
			migotoResourceCount++;

		D3D11_UNORDERED_ACCESS_VIEW_DESC uav_last_working_matrix_desc;
		uav_last_working_matrix_desc.ViewDimension = D3D11_UAV_DIMENSION_BUFFER;
		uav_last_working_matrix_desc.Format = DXGI_FORMAT_UNKNOWN;
		uav_last_working_matrix_desc.Buffer.FirstElement = 0;
		uav_last_working_matrix_desc.Buffer.NumElements = 1;
		uav_last_working_matrix_desc.Buffer.Flags = 0;

		hr = GetPassThroughOrigDevice1()->CreateUnorderedAccessView(last_working_matrix_copied_buffer, &uav_last_working_matrix_desc,
			&last_working_matrix_copied_buffer_uav);
		if (FAILED(hr))
			LogInfo("    last_working_matrix_copied_buffer_uav call failed with result = %x.\n", hr);
		else
			migotoResourceCount++;*/
	}

	HRSRC hResource;
	HGLOBAL hMemory;
	DWORD dwSize;
	LPVOID lpAddress;

	if (G->auto_detect_depth_buffer)
	{
		InitializeCriticalSection(&csDepthSources);
		InitializeCriticalSection(&mCSDeferredPossibleDepthBuffers);
		if (G->preserve_depth_buffers)
			InitializeCriticalSection(&preserve_clear_cs);
		InitializeCriticalSection(&stats_cs);
		if (G->resolve_msaa_depth_buffers)
		{
			hResource = FindResource(migoto_handle, MAKEINTRESOURCE(105), L"TEXT"); // substitute RESOURCE_ID and RESOURCE_TYPE.
			hMemory = LoadResource(migoto_handle, hResource);
			dwSize = SizeofResource(migoto_handle, hResource);
			lpAddress = LockResource(hMemory);

			std::vector<char> resolve_shaders;
			resolve_shaders.resize(dwSize);
			std::memcpy(resolve_shaders.data(), lpAddress, dwSize);

			ID3DBlob *ppBytecode = NULL;
			ID3DBlob *pErrorMsgs = NULL;
			HRESULT hr = D3DCompile(resolve_shaders.data(), resolve_shaders.size(), NULL, NULL, NULL, "ResolveMax", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

			if (pErrorMsgs) {
				LPVOID errMsg = pErrorMsgs->GetBufferPointer();
				SIZE_T errSize = pErrorMsgs->GetBufferSize();
				LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
				LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
				LogInfo("---------------------------------------------- END ----------------------------------------------\n");
				pErrorMsgs->Release();
			}

			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Error compiling ResolveMax shader\n");
				LogDebug(" Error compiling ResolveMax shader\n");
			}
			else
			{
				hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mResolveShaderMax);
				if (FAILED(hr))
				{
					LogOverlay(LOG_WARNING, "Failed to create ResolveShaderMax shader\n");
					LogDebug(" Failed to create direct mode ResolveShaderMax shader\n");
				}
				else {
					migotoResourceCount++;
					ppBytecode->Release();
				}
				ppBytecode = NULL;
			}

			hr = D3DCompile(resolve_shaders.data(), resolve_shaders.size(), NULL, NULL, NULL, "ResolveMin", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

			if (pErrorMsgs) {
				LPVOID errMsg = pErrorMsgs->GetBufferPointer();
				SIZE_T errSize = pErrorMsgs->GetBufferSize();
				LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
				LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
				LogInfo("---------------------------------------------- END ----------------------------------------------\n");
				pErrorMsgs->Release();
			}

			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Error compiling ResolveMin shader\n");
				LogDebug(" Error compiling ResolveMin shader\n");
			}
			else
			{
				hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mResolveShaderMin);
				if (FAILED(hr))
				{
					LogOverlay(LOG_WARNING, "Failed to create ResolveShaderMin shader\n");
					LogDebug(" Failed to create direct mode ResolveShaderMin shader\n");
				}
				else {
					migotoResourceCount++;
					ppBytecode->Release();
				}
				ppBytecode = NULL;
			}

			hr = D3DCompile(resolve_shaders.data(), resolve_shaders.size(), NULL, NULL, NULL, "ResolveArrayMax", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

			if (pErrorMsgs) {
				LPVOID errMsg = pErrorMsgs->GetBufferPointer();
				SIZE_T errSize = pErrorMsgs->GetBufferSize();
				LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
				LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
				LogInfo("---------------------------------------------- END ----------------------------------------------\n");
				pErrorMsgs->Release();
			}

			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Error compiling ResolveArrayMax shader\n");
				LogDebug(" Error compiling ResolveArrayMax shader\n");
			}
			else
			{
				hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mResolveShaderArrayMax);
				if (FAILED(hr))
				{
					LogOverlay(LOG_WARNING, "Failed to create ResolveShaderArrayMax shader\n");
					LogDebug(" Failed to create direct mode ResolveShaderArrayMax shader\n");
				}
				else {
					migotoResourceCount++;
					ppBytecode->Release();
				}
				ppBytecode = NULL;
			}

			hr = D3DCompile(resolve_shaders.data(), resolve_shaders.size(), NULL, NULL, NULL, "ResolveArrayMin", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

			if (pErrorMsgs) {
				LPVOID errMsg = pErrorMsgs->GetBufferPointer();
				SIZE_T errSize = pErrorMsgs->GetBufferSize();
				LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
				LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
				LogInfo("---------------------------------------------- END ----------------------------------------------\n");
				pErrorMsgs->Release();
			}

			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Error compiling ResolveArrayMin shader\n");
				LogDebug(" Error compiling ResolveArrayMin shader\n");
			}
			else
			{
				hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mResolveShaderArrayMin);
				if (FAILED(hr))
				{
					LogOverlay(LOG_WARNING, "Failed to create ResolveShaderArrayMin shader\n");
					LogDebug(" Failed to create direct mode ResolveShaderArrayMin shader\n");
				}
				else {
					migotoResourceCount++;
					ppBytecode->Release();
				}
				ppBytecode = NULL;
			}

			hr = D3DCompile(resolve_shaders.data(), resolve_shaders.size(), NULL, NULL, NULL, "ResolveAvg", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

			if (pErrorMsgs) {
				LPVOID errMsg = pErrorMsgs->GetBufferPointer();
				SIZE_T errSize = pErrorMsgs->GetBufferSize();
				LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
				LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
				LogInfo("---------------------------------------------- END ----------------------------------------------\n");
				pErrorMsgs->Release();
			}

			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Error compiling ResolveAvg shader\n");
				LogDebug(" Error compiling ResolveAvg shader\n");
			}
			else
			{
				hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mResolveShaderAvg);
				if (FAILED(hr))
				{
					LogOverlay(LOG_WARNING, "Failed to create mResolveShaderAvg shader\n");
					LogDebug(" Failed to create direct mode mResolveShaderAvg shader\n");
				}
				else {
					migotoResourceCount++;
					ppBytecode->Release();
				}
				ppBytecode = NULL;
			}
			hr = D3DCompile(resolve_shaders.data(), resolve_shaders.size(), NULL, NULL, NULL, "ResolveArrayAvg", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

			if (pErrorMsgs) {
				LPVOID errMsg = pErrorMsgs->GetBufferPointer();
				SIZE_T errSize = pErrorMsgs->GetBufferSize();
				LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
				LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
				LogInfo("---------------------------------------------- END ----------------------------------------------\n");
				pErrorMsgs->Release();
			}

			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Error compiling ResolveArrayAvg shader\n");
				LogDebug(" Error compiling ResolveArrayAvg shader\n");
			}
			else
			{
				hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mResolveShaderArrayAvg);
				if (FAILED(hr))
				{
					LogOverlay(LOG_WARNING, "Failed to create mResolveShaderArrayAvg shader\n");
					LogDebug(" Failed to create direct mode mResolveShaderArrayAvg shader\n");
				}
				else {
					migotoResourceCount++;
					ppBytecode->Release();
				}
				ppBytecode = NULL;
			}

			//hr = D3DCompile(resolve_shaders.data(), resolve_shaders.size(), NULL, NULL, NULL, "ResolveMax2", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

			//if (pErrorMsgs) {
			//	LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			//	SIZE_T errSize = pErrorMsgs->GetBufferSize();
			//	LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			//	LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			//	LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			//	pErrorMsgs->Release();
			//}

			//if (FAILED(hr))
			//{
			//	LogOverlay(LOG_WARNING, "Error compiling ResolveMax2 shader\n");
			//	LogDebug(" Error compiling ResolveMax2 shader\n");
			//}
			//else
			//{
			//	hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mResolveShaderMax2);
			//	if (FAILED(hr))
			//	{
			//		LogOverlay(LOG_WARNING, "Failed to create ResolveShaderMax2 shader\n");
			//		LogDebug(" Failed to create direct mode ResolveShaderMax2 shader\n");
			//	}
			//	else {
			//		migotoResourceCount++;
			//		ppBytecode->Release();
			//	}
			//	ppBytecode = NULL;
			//}

			//hr = D3DCompile(resolve_shaders.data(), resolve_shaders.size(), NULL, NULL, NULL, "ResolveMin2", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

			//if (pErrorMsgs) {
			//	LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			//	SIZE_T errSize = pErrorMsgs->GetBufferSize();
			//	LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			//	LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			//	LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			//	pErrorMsgs->Release();
			//}

			//if (FAILED(hr))
			//{
			//	LogOverlay(LOG_WARNING, "Error compiling ResolveMin2 shader\n");
			//	LogDebug(" Error compiling ResolveMin2 shader\n");
			//}
			//else
			//{
			//	hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mResolveShaderMin2);
			//	if (FAILED(hr))
			//	{
			//		LogOverlay(LOG_WARNING, "Failed to create ResolveShaderMin2 shader\n");
			//		LogDebug(" Failed to create direct mode ResolveShaderMin2 shader\n");
			//	}
			//	else {
			//		migotoResourceCount++;
			//		ppBytecode->Release();
			//	}
			//	ppBytecode = NULL;
			//}

			/*hr = D3DCompile(resolve_shaders.data(), resolve_shaders.size(), NULL, NULL, NULL, "ResolveArrayMax2", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

			if (pErrorMsgs) {
				LPVOID errMsg = pErrorMsgs->GetBufferPointer();
				SIZE_T errSize = pErrorMsgs->GetBufferSize();
				LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
				LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
				LogInfo("---------------------------------------------- END ----------------------------------------------\n");
				pErrorMsgs->Release();
			}

			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Error compiling ResolveArrayMax2 shader\n");
				LogDebug(" Error compiling ResolveArrayMax2 shader\n");
			}
			else
			{
				hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mResolveShaderArrayMax2);
				if (FAILED(hr))
				{
					LogOverlay(LOG_WARNING, "Failed to create ResolveShaderArrayMax2 shader\n");
					LogDebug(" Failed to create direct mode ResolveShaderArrayMax2 shader\n");
				}
				else {
					migotoResourceCount++;
					ppBytecode->Release();
				}
				ppBytecode = NULL;
			}

			hr = D3DCompile(resolve_shaders.data(), resolve_shaders.size(), NULL, NULL, NULL, "ResolveArrayMin2", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

			if (pErrorMsgs) {
				LPVOID errMsg = pErrorMsgs->GetBufferPointer();
				SIZE_T errSize = pErrorMsgs->GetBufferSize();
				LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
				LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
				LogInfo("---------------------------------------------- END ----------------------------------------------\n");
				pErrorMsgs->Release();
			}

			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Error compiling ResolveArrayMin2 shader\n");
				LogDebug(" Error compiling ResolveArrayMin2 shader\n");
			}
			else
			{
				hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mResolveShaderArrayMin2);
				if (FAILED(hr))
				{
					LogOverlay(LOG_WARNING, "Failed to create ResolveShaderArrayMin2 shader\n");
					LogDebug(" Failed to create direct mode ResolveShaderArrayMin2 shader\n");
				}
				else {
					migotoResourceCount++;
					ppBytecode->Release();
				}
				ppBytecode = NULL;
			}*/

			hr = D3DCompile(resolve_shaders.data(), resolve_shaders.size(), NULL, NULL, NULL, "ResolveAvg2", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

			if (pErrorMsgs) {
				LPVOID errMsg = pErrorMsgs->GetBufferPointer();
				SIZE_T errSize = pErrorMsgs->GetBufferSize();
				LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
				LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
				LogInfo("---------------------------------------------- END ----------------------------------------------\n");
				pErrorMsgs->Release();
			}

			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Error compiling ResolveAvg2 shader\n");
				LogDebug(" Error compiling ResolveAvg2 shader\n");
			}
			else
			{
				hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mResolveShaderAvg2);
				if (FAILED(hr))
				{
					LogOverlay(LOG_WARNING, "Failed to create mResolveShaderAvg2 shader\n");
					LogDebug(" Failed to create direct mode mResolveShaderAvg2 shader\n");
				}
				else {
					migotoResourceCount++;
					ppBytecode->Release();
				}
				ppBytecode = NULL;
			}
			hr = D3DCompile(resolve_shaders.data(), resolve_shaders.size(), NULL, NULL, NULL, "ResolveArrayAvg2", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

			if (pErrorMsgs) {
				LPVOID errMsg = pErrorMsgs->GetBufferPointer();
				SIZE_T errSize = pErrorMsgs->GetBufferSize();
				LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
				LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
				LogInfo("---------------------------------------------- END ----------------------------------------------\n");
				pErrorMsgs->Release();
			}

			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Error compiling ResolveArrayAvg2 shader\n");
				LogDebug(" Error compiling ResolveArrayAvg2 shader\n");
			}
			else
			{
				hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mResolveShaderArrayAvg2);
				if (FAILED(hr))
				{
					LogOverlay(LOG_WARNING, "Failed to create mResolveShaderArrayAvg2 shader\n");
					LogDebug(" Failed to create direct mode mResolveShaderArrayAvg2 shader\n");
				}
				else {
					migotoResourceCount++;
					ppBytecode->Release();
				}
				ppBytecode = NULL;
			}

			/*hr = D3DCompile(resolve_shaders.data(), resolve_shaders.size(), NULL, NULL, NULL, "ResolveMax3", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

			if (pErrorMsgs) {
				LPVOID errMsg = pErrorMsgs->GetBufferPointer();
				SIZE_T errSize = pErrorMsgs->GetBufferSize();
				LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
				LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
				LogInfo("---------------------------------------------- END ----------------------------------------------\n");
				pErrorMsgs->Release();
			}

			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Error compiling ResolveMax3 shader\n");
				LogDebug(" Error compiling ResolveMax3 shader\n");
			}
			else
			{
				hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mResolveShaderMax3);
				if (FAILED(hr))
				{
					LogOverlay(LOG_WARNING, "Failed to create ResolveShaderMax3 shader\n");
					LogDebug(" Failed to create direct mode ResolveShaderMax3 shader\n");
				}
				else {
					migotoResourceCount++;
					ppBytecode->Release();
				}
				ppBytecode = NULL;
			}

			hr = D3DCompile(resolve_shaders.data(), resolve_shaders.size(), NULL, NULL, NULL, "ResolveMin3", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

			if (pErrorMsgs) {
				LPVOID errMsg = pErrorMsgs->GetBufferPointer();
				SIZE_T errSize = pErrorMsgs->GetBufferSize();
				LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
				LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
				LogInfo("---------------------------------------------- END ----------------------------------------------\n");
				pErrorMsgs->Release();
			}

			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Error compiling ResolveMin3 shader\n");
				LogDebug(" Error compiling ResolveMin3 shader\n");
			}
			else
			{
				hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mResolveShaderMin3);
				if (FAILED(hr))
				{
					LogOverlay(LOG_WARNING, "Failed to create ResolveShaderMin3 shader\n");
					LogDebug(" Failed to create direct mode ResolveShaderMin3 shader\n");
				}
				else {
					migotoResourceCount++;
					ppBytecode->Release();
				}
				ppBytecode = NULL;
			}*/

			/*hr = D3DCompile(resolve_shaders.data(), resolve_shaders.size(), NULL, NULL, NULL, "ResolveArrayMax3", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

			if (pErrorMsgs) {
				LPVOID errMsg = pErrorMsgs->GetBufferPointer();
				SIZE_T errSize = pErrorMsgs->GetBufferSize();
				LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
				LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
				LogInfo("---------------------------------------------- END ----------------------------------------------\n");
				pErrorMsgs->Release();
			}

			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Error compiling ResolveArrayMax3 shader\n");
				LogDebug(" Error compiling ResolveArrayMax3 shader\n");
			}
			else
			{
				hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mResolveShaderArrayMax3);
				if (FAILED(hr))
				{
					LogOverlay(LOG_WARNING, "Failed to create ResolveShaderArrayMax3 shader\n");
					LogDebug(" Failed to create direct mode ResolveShaderArrayMax3 shader\n");
				}
				else {
					migotoResourceCount++;
					ppBytecode->Release();
				}
				ppBytecode = NULL;
			}

			hr = D3DCompile(resolve_shaders.data(), resolve_shaders.size(), NULL, NULL, NULL, "ResolveArrayMin3", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

			if (pErrorMsgs) {
				LPVOID errMsg = pErrorMsgs->GetBufferPointer();
				SIZE_T errSize = pErrorMsgs->GetBufferSize();
				LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
				LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
				LogInfo("---------------------------------------------- END ----------------------------------------------\n");
				pErrorMsgs->Release();
			}

			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Error compiling ResolveArrayMin3 shader\n");
				LogDebug(" Error compiling ResolveArrayMin3 shader\n");
			}
			else
			{
				hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mResolveShaderArrayMin3);
				if (FAILED(hr))
				{
					LogOverlay(LOG_WARNING, "Failed to create ResolveShaderArrayMin3 shader\n");
					LogDebug(" Failed to create direct mode ResolveShaderArrayMin3 shader\n");
				}
				else {
					migotoResourceCount++;
					ppBytecode->Release();
				}
				ppBytecode = NULL;
			}*/

			hr = D3DCompile(resolve_shaders.data(), resolve_shaders.size(), NULL, NULL, NULL, "ResolveAvg3", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

			if (pErrorMsgs) {
				LPVOID errMsg = pErrorMsgs->GetBufferPointer();
				SIZE_T errSize = pErrorMsgs->GetBufferSize();
				LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
				LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
				LogInfo("---------------------------------------------- END ----------------------------------------------\n");
				pErrorMsgs->Release();
			}

			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Error compiling ResolveAvg3 shader\n");
				LogDebug(" Error compiling ResolveAvg3 shader\n");
			}
			else
			{
				hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mResolveShaderAvg3);
				if (FAILED(hr))
				{
					LogOverlay(LOG_WARNING, "Failed to create mResolveShaderAvg3 shader\n");
					LogDebug(" Failed to create direct mode mResolveShaderAvg3 shader\n");
				}
				else {
					migotoResourceCount++;
					ppBytecode->Release();
				}
				ppBytecode = NULL;
			}
			hr = D3DCompile(resolve_shaders.data(), resolve_shaders.size(), NULL, NULL, NULL, "ResolveArrayAvg3", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

			if (pErrorMsgs) {
				LPVOID errMsg = pErrorMsgs->GetBufferPointer();
				SIZE_T errSize = pErrorMsgs->GetBufferSize();
				LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
				LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
				LogInfo("---------------------------------------------- END ----------------------------------------------\n");
				pErrorMsgs->Release();
			}

			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Error compiling ResolveArrayAvg3 shader\n");
				LogDebug(" Error compiling ResolveArrayAvg3 shader\n");
			}
			else
			{
				hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mResolveShaderArrayAvg3);
				if (FAILED(hr))
				{
					LogOverlay(LOG_WARNING, "Failed to create mResolveShaderArrayAvg3 shader\n");
					LogDebug(" Failed to create direct mode mResolveShaderArrayAvg3 shader\n");
				}
				else {
					migotoResourceCount++;
					ppBytecode->Release();
				}
				ppBytecode = NULL;
			}

			/*hr = D3DCompile(resolve_shaders.data(), resolve_shaders.size(), NULL, NULL, NULL, "ResolveMax4", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

			if (pErrorMsgs) {
				LPVOID errMsg = pErrorMsgs->GetBufferPointer();
				SIZE_T errSize = pErrorMsgs->GetBufferSize();
				LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
				LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
				LogInfo("---------------------------------------------- END ----------------------------------------------\n");
				pErrorMsgs->Release();
			}

			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Error compiling ResolveMax4 shader\n");
				LogDebug(" Error compiling ResolveMax4 shader\n");
			}
			else
			{
				hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mResolveShaderMax4);
				if (FAILED(hr))
				{
					LogOverlay(LOG_WARNING, "Failed to create ResolveShaderMax4 shader\n");
					LogDebug(" Failed to create direct mode ResolveShaderMax4 shader\n");
				}
				else {
					migotoResourceCount++;
					ppBytecode->Release();
				}
				ppBytecode = NULL;
			}

			hr = D3DCompile(resolve_shaders.data(), resolve_shaders.size(), NULL, NULL, NULL, "ResolveMin4", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

			if (pErrorMsgs) {
				LPVOID errMsg = pErrorMsgs->GetBufferPointer();
				SIZE_T errSize = pErrorMsgs->GetBufferSize();
				LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
				LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
				LogInfo("---------------------------------------------- END ----------------------------------------------\n");
				pErrorMsgs->Release();
			}

			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Error compiling ResolveMin4 shader\n");
				LogDebug(" Error compiling ResolveMin4 shader\n");
			}
			else
			{
				hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mResolveShaderMin4);
				if (FAILED(hr))
				{
					LogOverlay(LOG_WARNING, "Failed to create ResolveShaderMin4 shader\n");
					LogDebug(" Failed to create direct mode ResolveShaderMin4 shader\n");
				}
				else {
					migotoResourceCount++;
					ppBytecode->Release();
				}
				ppBytecode = NULL;
			}*/

			/*hr = D3DCompile(resolve_shaders.data(), resolve_shaders.size(), NULL, NULL, NULL, "ResolveArrayMax4", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

			if (pErrorMsgs) {
				LPVOID errMsg = pErrorMsgs->GetBufferPointer();
				SIZE_T errSize = pErrorMsgs->GetBufferSize();
				LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
				LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
				LogInfo("---------------------------------------------- END ----------------------------------------------\n");
				pErrorMsgs->Release();
			}

			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Error compiling ResolveArrayMax4 shader\n");
				LogDebug(" Error compiling ResolveArrayMax4 shader\n");
			}
			else
			{
				hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mResolveShaderArrayMax4);
				if (FAILED(hr))
				{
					LogOverlay(LOG_WARNING, "Failed to create ResolveShaderArrayMax4 shader\n");
					LogDebug(" Failed to create direct mode ResolveShaderArrayMax4 shader\n");
				}
				else {
					migotoResourceCount++;
					ppBytecode->Release();
				}
				ppBytecode = NULL;
			}

			hr = D3DCompile(resolve_shaders.data(), resolve_shaders.size(), NULL, NULL, NULL, "ResolveArrayMin4", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

			if (pErrorMsgs) {
				LPVOID errMsg = pErrorMsgs->GetBufferPointer();
				SIZE_T errSize = pErrorMsgs->GetBufferSize();
				LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
				LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
				LogInfo("---------------------------------------------- END ----------------------------------------------\n");
				pErrorMsgs->Release();
			}

			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Error compiling ResolveArrayMin4 shader\n");
				LogDebug(" Error compiling ResolveArrayMin4 shader\n");
			}
			else
			{
				hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mResolveShaderArrayMin4);
				if (FAILED(hr))
				{
					LogOverlay(LOG_WARNING, "Failed to create ResolveShaderArrayMin4 shader\n");
					LogDebug(" Failed to create direct mode ResolveShaderArrayMin4 shader\n");
				}
				else {
					migotoResourceCount++;
					ppBytecode->Release();
				}
				ppBytecode = NULL;
			}*/

			hr = D3DCompile(resolve_shaders.data(), resolve_shaders.size(), NULL, NULL, NULL, "ResolveAvg4", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

			if (pErrorMsgs) {
				LPVOID errMsg = pErrorMsgs->GetBufferPointer();
				SIZE_T errSize = pErrorMsgs->GetBufferSize();
				LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
				LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
				LogInfo("---------------------------------------------- END ----------------------------------------------\n");
				pErrorMsgs->Release();
			}

			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Error compiling ResolveAvg4 shader\n");
				LogDebug(" Error compiling ResolveAvg4 shader\n");
			}
			else
			{
				hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mResolveShaderAvg4);
				if (FAILED(hr))
				{
					LogOverlay(LOG_WARNING, "Failed to create mResolveShaderAvg4 shader\n");
					LogDebug(" Failed to create direct mode mResolveShaderAvg4 shader\n");
				}
				else {
					migotoResourceCount++;
					ppBytecode->Release();
				}
				ppBytecode = NULL;
			}
			hr = D3DCompile(resolve_shaders.data(), resolve_shaders.size(), NULL, NULL, NULL, "ResolveArrayAvg4", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

			if (pErrorMsgs) {
				LPVOID errMsg = pErrorMsgs->GetBufferPointer();
				SIZE_T errSize = pErrorMsgs->GetBufferSize();
				LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
				LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
				LogInfo("---------------------------------------------- END ----------------------------------------------\n");
				pErrorMsgs->Release();
			}

			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Error compiling ResolveArrayAvg4 shader\n");
				LogDebug(" Error compiling ResolveArrayAvg4 shader\n");
			}
			else
			{
				hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mResolveShaderArrayAvg4);
				if (FAILED(hr))
				{
					LogOverlay(LOG_WARNING, "Failed to create mResolveShaderArrayAvg4 shader\n");
					LogDebug(" Failed to create direct mode mResolveShaderArrayAvg4 shader\n");
				}
				else {
					migotoResourceCount++;
					ppBytecode->Release();
				}
				ppBytecode = NULL;
			}
		}
	}
		InitializeCriticalSection(&mCSPossiblyStereoResources);
		if (G->dm_auto_scissor_rect)
		{
			InitializeCriticalSection(&csAutoScissorPS);
			InitializeCriticalSection(&csAutoScissorGS);
			InitializeCriticalSection(&csAutoScissorDS);
			InitializeCriticalSection(&csAutoScissorHS);

			InitializeCriticalSection(&csAutoScissorBytecodePS);
			InitializeCriticalSection(&csAutoScissorBytecodeGS);
			InitializeCriticalSection(&csAutoScissorBytecodeDS);
			InitializeCriticalSection(&csAutoScissorBytecodeHS);
			if (G->dm_cache_deferred_patched_shaders)
			{
				int ret;
				wchar_t shaderType;
				//INT64 _signatureHash = 0;
				UINT64 signatureHash = 0;
				UINT64 shaderHash = 0;
				char *pCode = 0;
				SIZE_T codeSize = 0;
				for (const auto & entry : std::experimental::filesystem::directory_iterator(G->DM_AUTO_PATCH_CACHE_AUTO_SCISSOR_PATH))
				{	
					ret = swscanf_s(entry.path().filename().generic_wstring().c_str(), L"%016llx-%lcs_%016llx_AutoScissor.bin", &shaderHash, &shaderType, 1, &signatureHash);
					if (ret == 3)
					{
						if (DMLoadCachedAutoPatchedShader(entry.path().generic_wstring().c_str(), pCode, codeSize))
						{
							switch (shaderType)
							{
							case L'g':
								loadDeferredAutoScissorBytecode<ID3D11GeometryShader, &ID3D11Device::CreateGeometryShader>(pCode, codeSize, shaderHash, signatureHash, &mAutoScissorGS, &mAutoScissorBytecodeGS);
								break;
							case 'h':
								loadDeferredAutoScissorBytecode<ID3D11HullShader, &ID3D11Device::CreateHullShader>(pCode, codeSize, shaderHash, signatureHash, &mAutoScissorHS, &mAutoScissorBytecodeHS);
								break;
							case 'd':
								loadDeferredAutoScissorBytecode<ID3D11DomainShader, &ID3D11Device::CreateDomainShader>(pCode, codeSize, shaderHash, signatureHash, &mAutoScissorDS, &mAutoScissorBytecodeDS);
								break;
							default:
								loadDeferredAutoScissorBytecode<ID3D11PixelShader, &ID3D11Device::CreatePixelShader>(pCode, codeSize, shaderHash, signatureHash, &mAutoScissorPS, &mAutoScissorBytecodePS);
								break;
							}
							delete[] pCode;
							pCode = 0;
							codeSize = 0;
						}
						
					}
				}
			}
		}
		D3D11_SAMPLER_DESC sDesc;
		sDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
		sDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
		sDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
		sDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
		sDesc.MipLODBias = 0;
		sDesc.MaxAnisotropy = 16;
		sDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
		sDesc.MinLOD = 0;
		sDesc.MaxLOD = 0;

		HRESULT hr = GetPassThroughOrigDevice1()->CreateSamplerState(&sDesc, &mLinearSampler);
		if (FAILED(hr))
			LogDebug(" error creating mLinearSampler : %i \n", hr);
		else
			migotoResourceCount++;

		//hResource = FindResource(migoto_handle, MAKEINTRESOURCE(103), L"TEXT"); // substitute RESOURCE_ID and RESOURCE_TYPE.
		//hMemory = LoadResource(migoto_handle, hResource);
		//dwSize = SizeofResource(migoto_handle, hResource);
		//lpAddress = LockResource(hMemory);

		//m_dm_geometry_template_data.resize(dwSize);
		//std::memcpy(m_dm_geometry_template_data.data(), lpAddress, dwSize);


		hResource = FindResource(migoto_handle, MAKEINTRESOURCE(104), L"TEXT"); // substitute RESOURCE_ID and RESOURCE_TYPE.
		hMemory = LoadResource(migoto_handle, hResource);
		dwSize = SizeofResource(migoto_handle, hResource);
		lpAddress = LockResource(hMemory);

		std::vector<char> dm_shaders;
		dm_shaders.resize(dwSize);
		std::memcpy(dm_shaders.data(), lpAddress, dwSize);

		ID3DBlob *ppBytecode = NULL;
		ID3DBlob *pErrorMsgs = NULL;
		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "FullscreenQuadVS", "vs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode FullscreenQuadVS shader\n");
			LogDebug(" Error compiling direct mode FullscreenQuadVS shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreateVertexShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mFullscreenQuadVS);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode FullscreenQuadVS shader\n");
				LogDebug(" Failed to create direct mode FullscreenQuadVS shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}
		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "SamplePS", "ps_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode SamplePS shader\n");
			LogDebug(" Error compiling direct mode SamplePS shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mSamplePS);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode SamplePS shader\n");
				LogDebug(" Failed to create direct mode SamplePS shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}
		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ScaleFromArrayTNBPS", "ps_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			char *blah = static_cast<char*>(errMsg);
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ScaleFromArrayTNBPS shader\n");
			LogDebug(" Error compiling direct mode ScaleFromArrayTNBPS shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mScaleFromArrayTNBPS);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mScaleFromArrayTNBPS shader\n");
				LogDebug(" Failed to create direct mode mScaleFromArrayTNBPS shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ScaleFromArrayTNBReversedPS", "ps_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			char* blah = static_cast<char*>(errMsg);
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ScaleFromArrayTNBReversedPS shader\n");
			LogDebug(" Error compiling direct mode ScaleFromArrayTNBReversedPS shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mScaleFromArrayTNBReversedPS);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mScaleFromArrayTNBReversedPS shader\n");
				LogDebug(" Failed to create direct mode mScaleFromArrayTNBReversedPS shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ScaleFromArrayTNBPS3DV", "ps_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			char* blah = static_cast<char*>(errMsg);
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ScaleFromArrayTNBPS3DV shader\n");
			LogDebug(" Error compiling direct mode ScaleFromArrayTNBPS3DV shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mScaleFromArrayTNBPS3DV);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mScaleFromArrayTNBPS3DV shader\n");
				LogDebug(" Failed to create direct mode mScaleFromArrayTNBPS3DV shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ScaleFromArrayTNBReversedPS3DV", "ps_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			char* blah = static_cast<char*>(errMsg);
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ScaleFromArrayTNBReversedPS3DV shader\n");
			LogDebug(" Error compiling direct mode ScaleFromArrayTNBReversedPS3DV shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mScaleFromArrayTNBReversedPS3DV);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mScaleFromArrayTNBReversedPS3DV shader\n");
				LogDebug(" Failed to create direct mode mScaleFromArrayTNBReversedPS3DV shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ComputeTNBScaled", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ComputeTNBScaled shader\n");
			LogDebug(" Error compiling direct mode ComputeTNBScaled shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mtnbscaledCS);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mtnbscaledCS shader\n");
				LogDebug(" Failed to create direct mode mtnbscaledCS shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ComputeTNBReversedScaled", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ComputeTNBReversedScaled shader\n");
			LogDebug(" Error compiling direct mode ComputeTNBReversedScaled shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mtnbreversedscaledCS);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mtnbreversedscaledCS shader\n");
				LogDebug(" Failed to create direct mode mtnbreversedscaledCS shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ComputeTNBScaled3DV", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ComputeTNBScaled3DV shader\n");
			LogDebug(" Error compiling direct mode ComputeTNBScaled3DV shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mtnbscaledCS3DV);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mtnbscaledCS3DV shader\n");
				LogDebug(" Failed to create direct mode mtnbscaledCS3DV shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ComputeTNBReversedScaled3DV", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ComputeTNBReversedScaled3DV shader\n");
			LogDebug(" Error compiling direct mode ComputeTNBReversedScaled3DV shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mtnbreversedscaledCS3DV);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mtnbreversedscaledCS3DV shader\n");
				LogDebug(" Failed to create direct mode mtnbreversedscaledCS3DV shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ScaleFromArraySBSPS", "ps_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			char* blah = static_cast<char*>(errMsg);
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ScaleFromArraySBSPS shader\n");
			LogDebug(" Error compiling direct mode ScaleFromArraySBSPS shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mScaleFromArraySBSPS);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mScaleFromArraySBSPS shader\n");
				LogDebug(" Failed to create direct mode mScaleFromArraySBSPS shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ScaleFromArraySBSReversedPS", "ps_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			char* blah = static_cast<char*>(errMsg);
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ScaleFromArraySBSReversedPS shader\n");
			LogDebug(" Error compiling direct mode ScaleFromArraySBSReversedPS shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mScaleFromArraySBSReversedPS);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mScaleFromArraySBSReversedPS shader\n");
				LogDebug(" Failed to create direct mode mScaleFromArraySBSReversedPS shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ScaleFromArraySBSPS3DV", "ps_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			char* blah = static_cast<char*>(errMsg);
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ScaleFromArraySBSPS3DV shader\n");
			LogDebug(" Error compiling direct mode ScaleFromArraySBSPS3DV shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mScaleFromArraySBSPS3DV);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mScaleFromArraySBSPS3DV shader\n");
				LogDebug(" Failed to create direct mode mScaleFromArraySBSPS3DV shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ScaleFromArraySBSReversedPS3DV", "ps_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			char* blah = static_cast<char*>(errMsg);
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ScaleFromArraySBSReversedPS3DV shader\n");
			LogDebug(" Error compiling direct mode ScaleFromArraySBSReversedPS3DV shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mScaleFromArraySBSReversedPS3DV);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mScaleFromArraySBSReversedPS3DV shader\n");
				LogDebug(" Failed to create direct mode mScaleFromArraySBSReversedPS3DV shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ScaleFromArrayInterlacedReversedPS3DV", "ps_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			char* blah = static_cast<char*>(errMsg);
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ScaleFromArrayInterlacedReversedPS3DV shader\n");
			LogDebug(" Error compiling direct mode ScaleFromArrayInterlacedReversedPS3DV shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mScaleFromArrayInterlacedReversedPS3DV);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mScaleFromArrayInterlacedReversedPS3DV shader\n");
				LogDebug(" Failed to create direct mode mScaleFromArrayInterlacedReversedPS3DV shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ScaleFromArrayInterlacedPS3DV", "ps_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			char* blah = static_cast<char*>(errMsg);
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ScaleFromArrayInterlacedPS3DV shader\n");
			LogDebug(" Error compiling direct mode ScaleFromArrayInterlacedPS3DV shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mScaleFromArrayInterlacedPS3DV);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mScaleFromArrayInterlacedPS3DV shader\n");
				LogDebug(" Failed to create direct mode mScaleFromArrayInterlacedPS3DV shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ScaleFromArrayInterlacedReversedPS", "ps_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			char* blah = static_cast<char*>(errMsg);
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ScaleFromArrayInterlacedReversedPS shader\n");
			LogDebug(" Error compiling direct mode ScaleFromArrayInterlacedReversedPS shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mScaleFromArrayInterlacedReversedPS);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mScaleFromArrayInterlacedReversedPS shader\n");
				LogDebug(" Failed to create direct mode mScaleFromArrayInterlacedReversedPS shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ScaleFromArrayInterlacedPS", "ps_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			char* blah = static_cast<char*>(errMsg);
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ScaleFromArrayInterlacedPS shader\n");
			LogDebug(" Error compiling direct mode ScaleFromArrayInterlacedPS shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mScaleFromArrayInterlacedPS);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mScaleFromArrayInterlacedPS shader\n");
				LogDebug(" Failed to create direct mode mScaleFromArrayInterlacedPS shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ScaleFromArrayCheckerboardPS", "ps_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			char* blah = static_cast<char*>(errMsg);
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ScaleFromArrayCheckerboardPS shader\n");
			LogDebug(" Error compiling direct mode ScaleFromArrayCheckerboardPS shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mScaleFromArrayCheckerboardPS);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mScaleFromArrayCheckerboardPS shader\n");
				LogDebug(" Failed to create direct mode mScaleFromArrayCheckerboardPS shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ScaleFromArrayCheckerboardReversedPS", "ps_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			char* blah = static_cast<char*>(errMsg);
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ScaleFromArrayCheckerboardReversedPS shader\n");
			LogDebug(" Error compiling direct mode ScaleFromArrayCheckerboardReversedPS shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mScaleFromArrayCheckerboardReversedPS);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mScaleFromArrayCheckerboardReversedPS shader\n");
				LogDebug(" Failed to create direct mode mScaleFromArrayCheckerboardReversedPS shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ScaleFromArrayCheckerboardReversedPS3DV", "ps_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			char* blah = static_cast<char*>(errMsg);
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ScaleFromArrayCheckerboardReversedPS3DV shader\n");
			LogDebug(" Error compiling direct mode ScaleFromArrayCheckerboardReversedPS3DV shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mScaleFromArrayCheckerboardReversedPS3DV);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mScaleFromArrayCheckerboardReversedPS3DV shader\n");
				LogDebug(" Failed to create direct mode mScaleFromArrayCheckerboardReversedPS3DV shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ScaleFromArrayCheckerboardPS3DV", "ps_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			char* blah = static_cast<char*>(errMsg);
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ScaleFromArrayCheckerboardPS3DV shader\n");
			LogDebug(" Error compiling direct mode ScaleFromArrayCheckerboardPS3DV shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mScaleFromArrayCheckerboardPS3DV);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mScaleFromArrayCheckerboardPS3DV shader\n");
				LogDebug(" Failed to create direct mode mScaleFromArrayCheckerboardPS3DV shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ComputeSBSScaled", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ComputeSBSScaled shader\n");
			LogDebug(" Error compiling direct mode ComputeSBSScaled shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &msbsscaledCS);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode msbsscaledCS shader\n");
				LogDebug(" Failed to create direct mode msbsscaledCS shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ComputeSBSReversedScaled", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ComputeSBSReversedScaled shader\n");
			LogDebug(" Error compiling direct mode ComputeSBSReversedScaled shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &msbsreversedscaledCS);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode msbsreversedscaledCS shader\n");
				LogDebug(" Failed to create direct mode msbsreversedscaledCS shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ComputeSBSScaled3DV", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ComputeSBSScaled3DV shader\n");
			LogDebug(" Error compiling direct mode ComputeSBSScaled3DV shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &msbsscaledCS3DV);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode msbsscaledCS3DV shader\n");
				LogDebug(" Failed to create direct mode msbsscaledCS3DV shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ComputeSBSReversedScaled3DV", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ComputeSBSReversedScaled3DV shader\n");
			LogDebug(" Error compiling direct mode ComputeSBSReversedScaled3DV shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &msbsreversedscaledCS3DV);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode msbsreversedscaledCS3DV shader\n");
				LogDebug(" Failed to create direct mode msbsreversedscaledCS3DV shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ComputeInterlacedReversedScaled3DV", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ComputeInterlacedReversedScaled3DV shader\n");
			LogDebug(" Error compiling direct mode ComputeInterlacedReversedScaled3DV shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &minterlacedreversedscaledCS3DV);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode minterlacedreversedscaledCS3DV shader\n");
				LogDebug(" Failed to create direct mode minterlacedreversedscaledCS3DV shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ComputeInterlacedScaled3DV", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ComputeInterlacedScaled3DV shader\n");
			LogDebug(" Error compiling direct mode ComputeInterlacedScaled3DV shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &minterlacedscaledCS3DV);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode minterlacedscaledCS3DV shader\n");
				LogDebug(" Failed to create direct mode minterlacedscaledCS3DV shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ComputeInterlacedReversedScaled", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ComputeInterlacedReversedScaled shader\n");
			LogDebug(" Error compiling direct mode ComputeInterlacedReversedScaled shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &minterlacedreversedscaledCS);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode minterlacedreversedscaledCS shader\n");
				LogDebug(" Failed to create direct mode minterlacedreversedscaledCS shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ComputeInterlacedScaled", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ComputeInterlacedScaled shader\n");
			LogDebug(" Error compiling direct mode ComputeInterlacedScaled shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &minterlacedscaledCS);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode minterlacedscaledCS shader\n");
				LogDebug(" Failed to create direct mode minterlacedscaledCS shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ComputeCheckerboardScaled", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ComputeCheckerboardScaled shader\n");
			LogDebug(" Error compiling direct mode ComputeCheckerboardScaled shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mcheckerboardscaledCS);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mcheckerboardscaledCS shader\n");
				LogDebug(" Failed to create direct mode mcheckerboardscaledCS shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ComputeCheckerboardScaled3DV", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ComputeCheckerboardScaled3DV shader\n");
			LogDebug(" Error compiling direct mode ComputeCheckerboardScaled3DV shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mcheckerboardscaledCS3DV);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mcheckerboardscaledCS3DV shader\n");
				LogDebug(" Failed to create direct mode mcheckerboardscaledCS3DV shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ComputeCheckerboardReversedScaled", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ComputeCheckerboardReversedScaled shader\n");
			LogDebug(" Error compiling direct mode ComputeCheckerboardReversedScaled shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mcheckerboardreversedscaledCS);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mcheckerboardreversedscaledCS shader\n");
				LogDebug(" Failed to create direct mode mcheckerboardreversedscaledCS shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ComputeCheckerboardReversedScaled3DV", "cs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);
		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ComputeCheckerboardReversedScaled3DV shader\n");
			LogDebug(" Error compiling direct mode ComputeCheckerboardReversedScaled3DV shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mcheckerboardreversedscaledCS3DV);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mcheckerboardreversedscaledCS3DV shader\n");
				LogDebug(" Failed to create direct mode mcheckerboardreversedscaledCS3DV shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ArrayToDoubleWidthPS", "ps_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ArrayToDoubleWidthPS shader\n");
			LogDebug(" Error compiling direct mode ArrayToDoubleWidthPS shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mArrayToDoubleWidthPS);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mArrayToDoubleWidthPS shader\n");
				LogDebug(" Failed to create direct mode mArrayToDoubleWidthPS shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ArrayToDoubleWidthMSPS", "ps_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ArrayToDoubleWidthMSPS shader\n");
			LogDebug(" Error compiling direct mode ArrayToDoubleWidthMSPS shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mArrayToDoubleWidthMSPS);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mArrayToDoubleWidthMSPS shader\n");
				LogDebug(" Failed to create direct mode mArrayToDoubleWidthMSPS shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ArrayToDoubleWidthPS3DV", "ps_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ArrayToDoubleWidthPS3DV shader\n");
			LogDebug(" Error compiling direct mode ArrayToDoubleWidthPS3DV shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mArrayToDoubleWidthPS3DV);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mArrayToDoubleWidthPS3DV shader\n");
				LogDebug(" Failed to create direct mode mArrayToDoubleWidthPS3DV shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ArrayToDoubleWidthMSPS3DV", "ps_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode ArrayToDoubleWidthMSPS3DV shader\n");
			LogDebug(" Error compiling direct mode ArrayToDoubleWidthMSPS3DV shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mArrayToDoubleWidthMSPS3DV);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mArrayToDoubleWidthMSPS3DV shader\n");
				LogDebug(" Failed to create direct mode mArrayToDoubleWidthMSPS3DV shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

			hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ScaleVS", "vs_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

			if (pErrorMsgs) {
				LPVOID errMsg = pErrorMsgs->GetBufferPointer();
				SIZE_T errSize = pErrorMsgs->GetBufferSize();
				LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
				LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
				LogInfo("---------------------------------------------- END ----------------------------------------------\n");
				pErrorMsgs->Release();
			}

			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Error compiling direct mode ScaleVS shader\n");
				LogDebug(" Error compiling direct mode ScaleVS shader\n");
			}
			else
			{
				hr = GetPassThroughOrigDevice1()->CreateVertexShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mScaleVS);
				if (FAILED(hr))
				{
					LogOverlay(LOG_WARNING, "Failed to create direct mode mScaleVS shader\n");
					LogDebug(" Failed to create direct mode mScaleVS shader\n");
				}
				else {
					migotoResourceCount++;
					ppBytecode->Release();
				}
				ppBytecode = NULL;
			}
			hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "ScaleArrayPS", "ps_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

			if (pErrorMsgs) {
				LPVOID errMsg = pErrorMsgs->GetBufferPointer();
				SIZE_T errSize = pErrorMsgs->GetBufferSize();
				LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
				LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
				LogInfo("---------------------------------------------- END ----------------------------------------------\n");
				pErrorMsgs->Release();
			}

			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Error compiling direct mode ScaleArrayPS shader\n");
				LogDebug(" Error compiling direct mode ScaleArrayPS shader\n");
			}
			else
			{
				hr = GetPassThroughOrigDevice1()->CreatePixelShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mScalePS);
				if (FAILED(hr))
				{
					LogOverlay(LOG_WARNING, "Failed to create direct mode mScalePS shader\n");
					LogDebug(" Failed to create direct mode mScalePS shader\n");
				}
				else {
					migotoResourceCount++;
					ppBytecode->Release();
				}
				ppBytecode = NULL;
			}
		hResource = FindResource(migoto_handle, MAKEINTRESOURCE(109), L"TEXT"); // substitute RESOURCE_ID and RESOURCE_TYPE.
		hMemory = LoadResource(migoto_handle, hResource);
		dwSize = SizeofResource(migoto_handle, hResource);
		lpAddress = LockResource(hMemory);

		std::vector<char> downscale_coarse_shader;
		downscale_coarse_shader.resize(dwSize);
		std::memcpy(downscale_coarse_shader.data(), lpAddress, dwSize);

		hr = D3DCompile(downscale_coarse_shader.data(), downscale_coarse_shader.size(), NULL, NULL, NULL, "downscale_coarse", "ps_5_0", 0, 0, &ppBytecode, &pErrorMsgs);

		if (pErrorMsgs) {
			LPVOID errMsg = pErrorMsgs->GetBufferPointer();
			SIZE_T errSize = pErrorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			pErrorMsgs->Release();
		}

		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Error compiling direct mode downscale_coarse shader\n");
			LogDebug(" Error compiling direct mode downscale_coarse shader\n");
		}
		else
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(ppBytecode->GetBufferPointer(), ppBytecode->GetBufferSize(), NULL, &mAutoConvergenceDownscale);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mAutoConvergenceDownscale shader\n");
				LogDebug(" Failed to create direct mode mAutoConvergenceDownscale shader\n");
			}
			else {
				migotoResourceCount++;
				ppBytecode->Release();
			}
			ppBytecode = NULL;
		}

		ppBytecode = NULL;

		hResource = FindResource(migoto_handle, MAKEINTRESOURCE(113), L"CSO"); // substitute RESOURCE_ID and RESOURCE_TYPE.
		HGLOBAL hMemoryDownscaleHalfMax = LoadResource(migoto_handle, hResource);
		DWORD dwSizeDownscaleHalfMax = SizeofResource(migoto_handle, hResource);
		LPVOID lpAddressDownscaleHalfMax = LockResource(hMemoryDownscaleHalfMax);

		if (lpAddressDownscaleHalfMax && dwSizeDownscaleHalfMax)
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(lpAddressDownscaleHalfMax, dwSizeDownscaleHalfMax, NULL, &mAutoConvergenceDownscaleHalfMax);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mAutoConvergenceDownscaleHalfMax shader\n");
				LogDebug(" Failed to create direct mode mAutoConvergenceDownscaleHalfMax shader\n");
			}
			else {
				migotoResourceCount++;
			}
		}
		
		hResource = FindResource(migoto_handle, MAKEINTRESOURCE(112), L"CSO"); // substitute RESOURCE_ID and RESOURCE_TYPE.
		HGLOBAL hMemoryNearestw = LoadResource(migoto_handle, hResource);
		DWORD dwSizeNearestw = SizeofResource(migoto_handle, hResource);
		LPVOID lpAddressNearestw = LockResource(hMemoryNearestw);

		if (lpAddressNearestw && dwSizeNearestw)
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(lpAddressNearestw, dwSizeNearestw, NULL, &mNearestWPS);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mNearestWPS shader\n");
				LogDebug(" Failed to create direct mode mNearestWPS shader\n");
			}
			else {
				migotoResourceCount++;
				//	ppBytecode->Release();
			}
			//	ppBytecode = NULL;
		}


		//hResource = FindResource(migoto_handle, MAKEINTRESOURCE(125), L"CSO"); // substitute RESOURCE_ID and RESOURCE_TYPE.
		//HGLOBAL hMemoryNearestwAutoHud = LoadResource(migoto_handle, hResource);
		//DWORD dwSizeNearestwAutoHud = SizeofResource(migoto_handle, hResource);
		//LPVOID lpAddressNearestwAutoHud = LockResource(hMemoryNearestwAutoHud);

		//if (lpAddressNearestwAutoHud && dwSizeNearestwAutoHud)
		//{
		//	hr = GetPassThroughOrigDevice1()->CreatePixelShader(lpAddressNearestwAutoHud, dwSizeNearestwAutoHud, NULL, &mNearestWAutoHudPS);
		//	if (FAILED(hr))
		//	{
		//		LogOverlay(LOG_WARNING, "Failed to create direct mode mNearestWAutoHudPS shader\n");
		//		LogDebug(" Failed to create direct mode mNearestWAutoHudPS shader\n");
		//	}
		//	else {
		//		migotoResourceCount++;
		//	}
		//}

		hResource = FindResource(migoto_handle, MAKEINTRESOURCE(128), L"CSO"); // substitute RESOURCE_ID and RESOURCE_TYPE.
		HGLOBAL hMemoryNearestwUAV = LoadResource(migoto_handle, hResource);
		DWORD dwSizeNearestwUAV = SizeofResource(migoto_handle, hResource);
		LPVOID lpAddressNearestwUAV = LockResource(hMemoryNearestwUAV);

		if (dwSizeNearestwUAV && lpAddressNearestwUAV)
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(lpAddressNearestwUAV, dwSizeNearestwUAV, NULL, &mNearestWUAVPS);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mNearestWUAVPS shader\n");
				LogDebug(" Failed to create direct mode mNearestWUAVPS shader\n");
			}
			else {
				migotoResourceCount++;
			}
		}

		hResource = FindResource(migoto_handle, MAKEINTRESOURCE(129), L"CSO"); // substitute RESOURCE_ID and RESOURCE_TYPE.
		HGLOBAL hMemoryNearestwAutoHudUAV = LoadResource(migoto_handle, hResource);
		DWORD dwSizeNearestwAutoHudUAV = SizeofResource(migoto_handle, hResource);
		LPVOID lpAddressNearestwAutoHudUAV = LockResource(hMemoryNearestwAutoHudUAV);

		if (dwSizeNearestwAutoHudUAV && lpAddressNearestwAutoHudUAV)
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(lpAddressNearestwAutoHudUAV, dwSizeNearestwAutoHudUAV, NULL, &mNearestWAutoHudUAVPS);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mNearestWAutoHudUAVPS shader\n");
				LogDebug(" Failed to create direct mode mNearestWAutoHudUAVPS shader\n");
			}
			else {
				migotoResourceCount++;
			}
		}

		hResource = FindResource(migoto_handle, MAKEINTRESOURCE(114), L"CSO"); // substitute RESOURCE_ID and RESOURCE_TYPE.
		HGLOBAL hMemoryDownscaleCourseUAV = LoadResource(migoto_handle, hResource);
		DWORD dwSizeDownscaleCourseUAV = SizeofResource(migoto_handle, hResource);
		LPVOID lpAddressDownscaleCourseUAV = LockResource(hMemoryDownscaleCourseUAV);
		if (lpAddressDownscaleCourseUAV && dwSizeDownscaleCourseUAV)
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(lpAddressDownscaleCourseUAV, dwSizeDownscaleCourseUAV, NULL, &mAutoConvergenceDownscaleHalfMaxUAV);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mAutoConvergenceDownscaleHalfMaxUAV shader\n");
				LogDebug(" Failed to create direct mode mAutoConvergenceDownscaleHalfMaxUAV shader\n");
			}
			else {
				migotoResourceCount++;
			}
		}

		hResource = FindResource(migoto_handle, MAKEINTRESOURCE(115), L"CSO"); // substitute RESOURCE_ID and RESOURCE_TYPE.
		HGLOBAL hMemoryAutoConvergenceAutoHudUAV = LoadResource(migoto_handle, hResource);
		DWORD dwSizeAutoConvergenceAutoHudUAV = SizeofResource(migoto_handle, hResource);
		LPVOID lpAddressAutoConvergenceAutoHudUAV = LockResource(hMemoryAutoConvergenceAutoHudUAV);
		if (lpAddressAutoConvergenceAutoHudUAV && dwSizeAutoConvergenceAutoHudUAV)
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(lpAddressAutoConvergenceAutoHudUAV, dwSizeAutoConvergenceAutoHudUAV, NULL, &mAutoConvergenceAutoHudUAV);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mAutoConvergenceAutoHudUAV shader\n");
				LogDebug(" Failed to create direct mode mAutoConvergenceAutoHudUAV shader\n");
			}
			else {
				migotoResourceCount++;
			}
		}

		hResource = FindResource(migoto_handle, MAKEINTRESOURCE(124), L"CSO"); // substitute RESOURCE_ID and RESOURCE_TYPE.
		HGLOBAL hMemoryAutoConvergenceUAV = LoadResource(migoto_handle, hResource);
		DWORD dwSizeAutoConvergenceUAV = SizeofResource(migoto_handle, hResource);
		LPVOID lpAddressAutoConvergenceUAV = LockResource(hMemoryAutoConvergenceUAV);
		if (lpAddressAutoConvergenceUAV && dwSizeAutoConvergenceUAV)
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(lpAddressAutoConvergenceUAV, dwSizeAutoConvergenceUAV, NULL, &mAutoConvergenceUAV);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mAutoConvergenceUAV shader\n");
				LogDebug(" Failed to create direct mode mAutoConvergenceUAV shader\n");
			}
			else {
				migotoResourceCount++;
			}
		}

		hResource = FindResource(migoto_handle, MAKEINTRESOURCE(121), L"CSO"); // substitute RESOURCE_ID and RESOURCE_TYPE.
		HGLOBAL hMemoryUpdateConv = LoadResource(migoto_handle, hResource);
		DWORD dwSizeUpdateConv = SizeofResource(migoto_handle, hResource);
		LPVOID lpAddressUpdateConv = LockResource(hMemoryUpdateConv);
		if (lpAddressUpdateConv && dwSizeUpdateConv)
		{
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(lpAddressUpdateConv, dwSizeUpdateConv, NULL, &mUpdateConv);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mUpdateConv shader\n");
				LogDebug(" Failed to create direct mode mUpdateConv shader\n");
			}
			else {
				migotoResourceCount++;
			}
		}

		hResource = FindResource(migoto_handle, MAKEINTRESOURCE(122), L"CSO"); // substitute RESOURCE_ID and RESOURCE_TYPE.
		HGLOBAL hMemoryUpdateSep = LoadResource(migoto_handle, hResource);
		DWORD dwSizeUpdateSep = SizeofResource(migoto_handle, hResource);
		LPVOID lpAddressUpdateSep = LockResource(hMemoryUpdateSep);
		if (lpAddressUpdateSep && dwSizeUpdateSep)
		{
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(lpAddressUpdateSep, dwSizeUpdateSep, NULL, &mUpdateSep);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mUpdateSep shader\n");
				LogDebug(" Failed to create direct mode mUpdateSep shader\n");
			}
			else {
				migotoResourceCount++;
			}
		}

		hResource = FindResource(migoto_handle, MAKEINTRESOURCE(141), L"CSO"); // substitute RESOURCE_ID and RESOURCE_TYPE.
		HGLOBAL hMemoryUpdateStereoParams = LoadResource(migoto_handle, hResource);
		DWORD dwSizeUpdateStereoParams = SizeofResource(migoto_handle, hResource);
		LPVOID lpAddressUpdateStereoParams = LockResource(hMemoryUpdateStereoParams);
		if (lpAddressUpdateStereoParams && dwSizeUpdateStereoParams)
		{
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(lpAddressUpdateStereoParams, dwSizeUpdateStereoParams, NULL, &mUpdateStereoParams);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mUpdateStereoParams shader\n");
				LogDebug(" Failed to create direct mode mUpdateStereoParams shader\n");
			}
			else {
				migotoResourceCount++;
			}
		}

		hResource = FindResource(migoto_handle, MAKEINTRESOURCE(142), L"CSO"); // substitute RESOURCE_ID and RESOURCE_TYPE.
		HGLOBAL hMemoryUpdateStereoParamsNearestW = LoadResource(migoto_handle, hResource);
		DWORD dwSizeUpdateStereoParamsNearestW = SizeofResource(migoto_handle, hResource);
		LPVOID lpAddressUpdateStereoParamsNearestW = LockResource(hMemoryUpdateStereoParamsNearestW);
		if (lpAddressUpdateStereoParamsNearestW && dwSizeUpdateStereoParamsNearestW)
		{
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(lpAddressUpdateStereoParamsNearestW, dwSizeUpdateStereoParamsNearestW, NULL, &mUpdateStereoParamsNearestW);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mUpdateStereoParamsNearestW shader\n");
				LogDebug(" Failed to create direct mode mUpdateStereoParamsNearestW shader\n");
			}
			else {
				migotoResourceCount++;
			}
		}

		hResource = FindResource(migoto_handle, MAKEINTRESOURCE(123), L"CSO"); // substitute RESOURCE_ID and RESOURCE_TYPE.
		HGLOBAL hMemoryUpdateIniParams = LoadResource(migoto_handle, hResource);
		DWORD dwSizeUpdateIniParams = SizeofResource(migoto_handle, hResource);
		LPVOID lpAddressUpdateIniParams = LockResource(hMemoryUpdateIniParams);
		if (lpAddressUpdateIniParams && dwSizeUpdateIniParams)
		{
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(lpAddressUpdateIniParams, dwSizeUpdateIniParams, NULL, &mUpdateIniParamsCS);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mUpdateIniParamsCS shader\n");
				LogDebug(" Failed to create direct mode mUpdateIniParamsCS shader\n");
			}
			else {
				migotoResourceCount++;
			}
		}

		hResource = FindResource(migoto_handle, MAKEINTRESOURCE(116), L"CSO"); // substitute RESOURCE_ID and RESOURCE_TYPE.
		HGLOBAL hMemoryAutoConvergenceUAVMin_32_16 = LoadResource(migoto_handle, hResource);
		DWORD dwSizeAutoConvergenceUAVMin_32_16 = SizeofResource(migoto_handle, hResource);
		LPVOID lpAddressAutoConvergenceUAVMin_32_16 = LockResource(hMemoryAutoConvergenceUAVMin_32_16);
		if (lpAddressAutoConvergenceUAVMin_32_16 && dwSizeAutoConvergenceUAVMin_32_16)
		{
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(lpAddressAutoConvergenceUAVMin_32_16, dwSizeAutoConvergenceUAVMin_32_16, NULL, &mAutoConvergenceUAVMinCS_32_16);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mAutoConvergenceUAVMinCS_32_16 shader\n");
				LogDebug(" Failed to create direct mode mAutoConvergenceUAVMinCS_32_16 shader\n");
			}
			else {
				migotoResourceCount++;
			}
		}

		hResource = FindResource(migoto_handle, MAKEINTRESOURCE(117), L"CSO"); // substitute RESOURCE_ID and RESOURCE_TYPE.
		HGLOBAL hMemoryAutoConvergenceUAVMax_32_16 = LoadResource(migoto_handle, hResource);
		DWORD dwSizeAutoConvergenceUAVMax_32_16 = SizeofResource(migoto_handle, hResource);
		LPVOID lpAddressAutoConvergenceUAVMax_32_16 = LockResource(hMemoryAutoConvergenceUAVMax_32_16);
		if (lpAddressAutoConvergenceUAVMax_32_16 && dwSizeAutoConvergenceUAVMax_32_16)
		{
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(lpAddressAutoConvergenceUAVMax_32_16, dwSizeAutoConvergenceUAVMax_32_16, NULL, &mAutoConvergenceUAVMaxCS_32_16);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mAutoConvergenceUAVMaxCS_32_16 shader\n");
				LogDebug(" Failed to create direct mode mAutoConvergenceUAVMaxCS_32_16 shader\n");
			}
			else {
				migotoResourceCount++;
			}
		}
			

		hResource = FindResource(migoto_handle, MAKEINTRESOURCE(119), L"CSO"); // substitute RESOURCE_ID and RESOURCE_TYPE.
		HGLOBAL hMemoryAutoConvergenceUAVMin_4_2 = LoadResource(migoto_handle, hResource);
		DWORD dwSizeAutoConvergenceUAVMin_4_2 = SizeofResource(migoto_handle, hResource);
		LPVOID lpAddressAutoConvergenceUAVMin_4_2 = LockResource(hMemoryAutoConvergenceUAVMin_4_2);
		if (lpAddressAutoConvergenceUAVMin_4_2 && dwSizeAutoConvergenceUAVMin_4_2)
		{
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(lpAddressAutoConvergenceUAVMin_4_2, dwSizeAutoConvergenceUAVMin_4_2, NULL, &mAutoConvergenceUAVMinCS_4_2);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mAutoConvergenceUAVMinCS_4_2 shader\n");
				LogDebug(" Failed to create direct mode mAutoConvergenceUAVMinCS_4_2 shader\n");
			}
			else {
				migotoResourceCount++;
			}
		}

		hResource = FindResource(migoto_handle, MAKEINTRESOURCE(118), L"CSO"); // substitute RESOURCE_ID and RESOURCE_TYPE.
		HGLOBAL hMemoryAutoConvergenceUAVMax_4_2 = LoadResource(migoto_handle, hResource);
		DWORD dwSizeAutoConvergenceUAVMax_4_2 = SizeofResource(migoto_handle, hResource);
		LPVOID lpAddressAutoConvergenceUAVMax_4_2 = LockResource(hMemoryAutoConvergenceUAVMax_4_2);
		if (lpAddressAutoConvergenceUAVMax_4_2 && dwSizeAutoConvergenceUAVMax_4_2)
		{
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(lpAddressAutoConvergenceUAVMax_4_2, dwSizeAutoConvergenceUAVMax_4_2, NULL, &mAutoConvergenceUAVMaxCS_4_2);
			if (FAILED(hr))
			{
				LogOverlay(LOG_WARNING, "Failed to create direct mode mAutoConvergenceUAVMaxCS_4_2 shader\n");
				LogDebug(" Failed to create direct mode mAutoConvergenceUAVMaxCS_4_2 shader\n");
			}
			else {
				migotoResourceCount++;
			}
		}
		
		D3D11_TEXTURE2D_DESC desc;
		desc.ArraySize = 1;
		desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
		desc.CPUAccessFlags = 0;
		desc.Format = DXGI_FORMAT_R32_FLOAT;
		desc.MipLevels = 1;
		desc.MiscFlags = 0;
		desc.SampleDesc.Count = 1;
		desc.SampleDesc.Quality = 0;
		desc.Usage = D3D11_USAGE_DEFAULT;
		desc.Width = 256;
		desc.Height = 128;

		D3D11_TEXTURE2D_DESC csDesc = desc;
		csDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_UNORDERED_ACCESS;

		hr = GetPassThroughOrigDevice1()->CreateTexture2D(&csDesc, nullptr, &auto_convergence_downscale128_cs);
		if (FAILED(hr))
			LogDebug(" Failed to create auto_convergence_cs_tex\n");
		else
		{
			migotoResourceCount++;
			hr = GetPassThroughOrigDevice1()->CreateRenderTargetView(auto_convergence_downscale128_cs, nullptr, &auto_convergence_cs_rtv);
			if (FAILED(hr))
				LogDebug(" Failed to create auto_convergence_cs_rtv\n");
			else
			{
				migotoResourceCount++;
				hr = GetPassThroughOrigDevice1()->CreateUnorderedAccessView(auto_convergence_downscale128_cs, nullptr, &auto_convergence_cs_uav);
				if (FAILED(hr))
					LogDebug(" Failed to create auto_convergence_cs_uav\n");
				else
				{
					migotoResourceCount++;
					/*hr = GetPassThroughOrigDevice1()->CreateShaderResourceView(auto_convergence_downscale128_cs, nullptr, &auto_convergence_cs_srv);
					if (FAILED(hr))
						LogDebug(" Failed to create auto_convergence_cs_srv\n");
					else
						migotoResourceCount++;*/

				}
			}
		}

		csDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS;
		csDesc.Width = 8;
		csDesc.Height = 4;
		hr = GetPassThroughOrigDevice1()->CreateTexture2D(&csDesc, nullptr, &auto_convergence_cs_4_2);
		if (FAILED(hr))
			LogDebug(" Failed to create auto_convergence_cs_4_2\n");
		else
		{
			migotoResourceCount++;
			hr = GetPassThroughOrigDevice1()->CreateUnorderedAccessView(auto_convergence_cs_4_2, nullptr, &auto_convergence_cs_4_2_uav);
			if (FAILED(hr))
				LogDebug(" Failed to create auto_convergence_cs_4_2_uav\n");
			else
			{
				migotoResourceCount++;
				hr = GetPassThroughOrigDevice1()->CreateShaderResourceView(auto_convergence_cs_4_2, nullptr, &auto_convergence_cs_srv);
				if (FAILED(hr))
					LogDebug(" Failed to create auto_convergence_cs_srv\n");
				else
					migotoResourceCount++;

			}
		}

		hr = GetPassThroughOrigDevice1()->CreateTexture2D(&desc, nullptr, &auto_convergence_downscale128);
		if (FAILED(hr))
			LogDebug(" Failed to create auto_convergence_downscale128\n");
		else
		{
			migotoResourceCount++;
			hr = GetPassThroughOrigDevice1()->CreateRenderTargetView(auto_convergence_downscale128, nullptr, &auto_convergence_downscale128_rtv);
			if (FAILED(hr))
				LogDebug(" Failed to create auto_convergence_downscale128_rtv\n");
			else
			{
				migotoResourceCount++;
				hr = GetPassThroughOrigDevice1()->CreateShaderResourceView(auto_convergence_downscale128, nullptr, &auto_convergence_downscale128_srv);
				if (FAILED(hr))
					LogDebug(" Failed to create auto_convergence_downscale128_srv\n");
				else
					migotoResourceCount++;

			}
		}

		desc.Width = 128;
		desc.Height = 64;

		hr = GetPassThroughOrigDevice1()->CreateTexture2D(&desc, nullptr, &auto_convergence_downscale64);
		if (FAILED(hr))
			LogDebug(" Failed to create auto_convergence_downscale64\n");
		else
		{
			migotoResourceCount++;
			hr = GetPassThroughOrigDevice1()->CreateRenderTargetView(auto_convergence_downscale64, nullptr, &auto_convergence_downscale64_rtv);
			if (FAILED(hr))
				LogDebug(" Failed to create auto_convergence_downscale64_rtv\n");
			else
			{
				migotoResourceCount++;
				hr = GetPassThroughOrigDevice1()->CreateShaderResourceView(auto_convergence_downscale64, nullptr, &auto_convergence_downscale64_srv);
				if (FAILED(hr))
					LogDebug(" Failed to create auto_convergence_downscale64_srv\n");
				else
					migotoResourceCount++;

			}
		}
		
		desc.Width = 64;
		desc.Height = 32;

		hr = GetPassThroughOrigDevice1()->CreateTexture2D(&desc, nullptr, &auto_convergence_downscale32);
		if (FAILED(hr))
			LogDebug(" Failed to create auto_convergence_downscale32\n");
		else
		{
			migotoResourceCount++;
			hr = GetPassThroughOrigDevice1()->CreateRenderTargetView(auto_convergence_downscale32, nullptr, &auto_convergence_downscale32_rtv);
			if (FAILED(hr))
				LogDebug(" Failed to create auto_convergence_downscale32_rtv\n");
			else
			{
				migotoResourceCount++;
				hr = GetPassThroughOrigDevice1()->CreateShaderResourceView(auto_convergence_downscale32, nullptr, &auto_convergence_downscale32_srv);
				if (FAILED(hr))
					LogDebug(" Failed to create auto_convergence_downscale32_srv\n");
				else
					migotoResourceCount++;

			}
		}

		desc.Width = 32;
		desc.Height = 16;

		hr = GetPassThroughOrigDevice1()->CreateTexture2D(&desc, nullptr, &auto_convergence_downscale16);
		if (FAILED(hr))
			LogDebug(" Failed to create auto_convergence_downscale16\n");
		else
		{
			migotoResourceCount++;
			hr = GetPassThroughOrigDevice1()->CreateRenderTargetView(auto_convergence_downscale16, nullptr, &auto_convergence_downscale16_rtv);
			if (FAILED(hr))
				LogDebug(" Failed to create auto_convergence_downscale16_rtv\n");
			else
			{
				migotoResourceCount++;
				hr = GetPassThroughOrigDevice1()->CreateShaderResourceView(auto_convergence_downscale16, nullptr, &auto_convergence_downscale16_srv);
				if (FAILED(hr))
					LogDebug(" Failed to create auto_convergence_downscale16_srv\n");
				else
					migotoResourceCount++;

			}
		}

		desc.Width = 16;
		desc.Height = 8;

		hr = GetPassThroughOrigDevice1()->CreateTexture2D(&desc, nullptr, &auto_convergence_downscale8);
		if (FAILED(hr))
			LogDebug(" Failed to create auto_convergence_downscale8\n");
		else
		{
			migotoResourceCount++;
			hr = GetPassThroughOrigDevice1()->CreateRenderTargetView(auto_convergence_downscale8, nullptr, &auto_convergence_downscale8_rtv);
			if (FAILED(hr))
				LogDebug(" Failed to create auto_convergence_downscale8_rtv\n");
			else
			{
				migotoResourceCount++;
				hr = GetPassThroughOrigDevice1()->CreateShaderResourceView(auto_convergence_downscale8, nullptr, &auto_convergence_downscale8_srv);
				if (FAILED(hr))
					LogDebug(" Failed to create auto_convergence_downscale8_srv\n");
				else
					migotoResourceCount++;

			}
		}

		desc.Width = 8;
		desc.Height = 4;

		hr = GetPassThroughOrigDevice1()->CreateTexture2D(&desc, nullptr, &auto_convergence_downscale4);
		if (FAILED(hr))
			LogDebug(" Failed to create auto_convergence_downscale4\n");
		else
		{
			migotoResourceCount++;
			hr = GetPassThroughOrigDevice1()->CreateRenderTargetView(auto_convergence_downscale4, nullptr, &auto_convergence_downscale4_rtv);
			if (FAILED(hr))
				LogDebug(" Failed to create auto_convergence_downscale4_rtv\n");
			else
			{
				migotoResourceCount++;
				hr = GetPassThroughOrigDevice1()->CreateShaderResourceView(auto_convergence_downscale4, nullptr, &auto_convergence_downscale4_srv);
				if (FAILED(hr))
					LogDebug(" Failed to create auto_convergence_downscale4_srv\n");
				else
					migotoResourceCount++;

			}
		}
		
		desc.Width = 4;
		desc.Height = 2;

		hr = GetPassThroughOrigDevice1()->CreateTexture2D(&desc, nullptr, &auto_convergence_downscale2);
		if (FAILED(hr))
			LogDebug(" Failed to create auto_convergence_downscale2\n");
		else
		{
			migotoResourceCount++;
			hr = GetPassThroughOrigDevice1()->CreateRenderTargetView(auto_convergence_downscale2, nullptr, &auto_convergence_downscale2_rtv);
			if (FAILED(hr))
				LogDebug(" Failed to create auto_convergence_downscale2_rtv\n");
			else
			{
				migotoResourceCount++;
				hr = GetPassThroughOrigDevice1()->CreateShaderResourceView(auto_convergence_downscale2, nullptr, &auto_convergence_downscale2_srv);
				if (FAILED(hr))
					LogDebug(" Failed to create auto_convergence_downscale2_srv\n");
				else
					migotoResourceCount++;

			}
		}
		
		desc.Width = 2;
		desc.Height = 1;

		hr = GetPassThroughOrigDevice1()->CreateTexture2D(&desc, nullptr, &auto_convergence_downscale1);
		if (FAILED(hr))
			LogDebug(" Failed to create auto_convergence_downscale1\n");
		else
		{
			migotoResourceCount++;
			hr = GetPassThroughOrigDevice1()->CreateRenderTargetView(auto_convergence_downscale1, nullptr, &auto_convergence_downscale1_rtv);
			if (FAILED(hr))
				LogDebug(" Failed to create auto_convergence_downscale1_rtv\n");
			else
			{
				migotoResourceCount++;
				hr = GetPassThroughOrigDevice1()->CreateShaderResourceView(auto_convergence_downscale1, nullptr, &auto_convergence_downscale1_srv);
				if (FAILED(hr))
					LogDebug(" Failed to create auto_convergence_downscale1_srv\n");
				else
					migotoResourceCount++;

			}
		}

		if (G->dm_hud_detection > 0) {
			InitializeCriticalSection(&mHudRTVDescsCS);
			if (G->dm_hud_detection_stencil_tex)
			{
				D3D11_BLEND_DESC desc;
				desc.RenderTarget[0].BlendEnable = true;
				desc.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
				desc.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
				desc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
				desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
				desc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
				desc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
				desc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
				desc.AlphaToCoverageEnable = FALSE;
				desc.IndependentBlendEnable = FALSE;
				hr = mOrigDevice1->CreateBlendState(&desc, &mHudBS);
				if (FAILED(hr))
					LogDebug("failed to create mHudBS \n");
				else
					migotoResourceCount++;
			}
			
		}
		//	D3D11_BUFFER_DESC desc;
		//	desc.ByteWidth = 64;
		//	desc.MiscFlags = 0;
		//	desc.BindFlags = 0;
		//	desc.StructureByteStride = 0;
		//	desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
		//	desc.Usage = D3D11_USAGE_STAGING;
		//	D3DMATRIX matrix = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
		//	D3D11_SUBRESOURCE_DATA data;
		//	data.pSysMem = &matrix;
		//	data.SysMemPitch = 0;
		//	data.SysMemSlicePitch = 0;
		//	hr = mOrigDevice1->CreateBuffer(&desc, &data, &copied_matrix);
		//	if (FAILED(hr)) {
		//		LogInfo("  Failed to create matrix buffer: %d\n", hr);
		//		copied_matrix = NULL;
		//	}
		//	else
		//		migotoResourceCount++;
		//}
}
HRESULT HackerDeviceDirectMode::CreateHudVertexShader(UINT64 hash, std::unordered_map<MatrixBinding, MatrixInfo>& matrices, const void* pOrigShaderBytecode, SIZE_T origBytecodeLength, int maxReg, bool contains2DUAV, int vPosReg, int maxInputReg, PosMatrixRelAddress posMatrixRelAddress, ID3D11ClassLinkage* pClassLinkage, ID3D11VertexShader** pphud_vertex_shader, ID3DBlob** ppHudBytecode)
{
	std::vector<uint32_t> bytecodeOutHud;
	SIZE_T bytecodeSizeOutHud = 0;
	HRESULT hr = E_FAIL;
	if (matrices.size() < 5 && PatchD3D11ShaderDirectModeHud(pOrigShaderBytecode, origBytecodeLength, G->StereoParamsReg, &bytecodeOutHud, &bytecodeSizeOutHud, maxReg, G->DMPerContextReg, contains2DUAV, vPosReg, maxInputReg, &posMatrixRelAddress, G->raster_transform_every_ret))
	{
		hr = GetPassThroughOrigDevice1()->CreateVertexShader(bytecodeOutHud.data(), bytecodeSizeOutHud, pClassLinkage, pphud_vertex_shader);
		if (FAILED(hr)) {
			LogDebug(" failed to create patched shader hud - %i \n", hr);
			ID3DBlob* pBlobOrig;
			D3DCreateBlob(origBytecodeLength, &pBlobOrig);
			std::memcpy(pBlobOrig->GetBufferPointer(), pOrigShaderBytecode, pBlobOrig->GetBufferSize());
			wchar_t origFileName[MAX_PATH];
			swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigHud.txt", hash, L"vs");
			DMWritePatchFailure(pBlobOrig, origFileName);

			ID3DBlob* pHudBlob;
			D3DCreateBlob(bytecodeSizeOutHud, &pHudBlob);
			std::memcpy(pHudBlob->GetBufferPointer(), bytecodeOutHud.data(), pHudBlob->GetBufferSize());
			wchar_t fileName[MAX_PATH];
			swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_Hud.txt", hash, L"vs");
			DMWritePatchFailure(pHudBlob, fileName);
		}
		else {
			migotoResourceCount++;
			if (G->hunting)
			{
				D3DCreateBlob(bytecodeSizeOutHud, ppHudBytecode);
				std::memcpy((*ppHudBytecode)->GetBufferPointer(), bytecodeOutHud.data(), (*ppHudBytecode)->GetBufferSize());
			}
		}
	}
	return hr;
}
HRESULT HackerDeviceDirectMode::CreateNonFixedVertexShader(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11VertexShader** ppShader, int vPosReg, int maxReg, bool containsRTArrayIndex, bool containsUAV2D)
{
	HRESULT hr = E_FAIL;
	ShaderByteCode bytecodeOut;
	SIZE_T bytecodeSizeOut;

	if (PatchD3D11ShaderReplacementDirectMode(pShaderBytecode, BytecodeLength, G->StereoParamsReg, &bytecodeOut, &bytecodeSizeOut, L"vs", vPosReg >= 0 && !containsRTArrayIndex ? maxReg : -1, G->DMPerContextReg, vPosReg >= 0, G->DX10VSCBNumber, G->dm_max_transform, containsUAV2D, vPosReg, G->raster_transform_every_ret))
	{
		hr = mOrigDevice1->CreateVertexShader(bytecodeOut.data(), bytecodeSizeOut, pClassLinkage, ppShader);
		if (FAILED(hr))
		{
			LogInfo("    error creating patched vertex shader.\n");
			ID3DBlob* pBlobOrig;
			D3DCreateBlob(BytecodeLength, &pBlobOrig);
			std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
			wchar_t origFileName[MAX_PATH];
			swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_Orig.txt", hash, L"vs");
			DMWritePatchFailure(pBlobOrig, origFileName);

			ID3DBlob* pBlobPatched;
			D3DCreateBlob(bytecodeSizeOut, &pBlobPatched);
			std::memcpy(pBlobPatched->GetBufferPointer(), bytecodeOut.data(), pBlobPatched->GetBufferSize());
			wchar_t _fileName[MAX_PATH];
			swprintf_s(_fileName, MAX_PATH, L"%ls-%ls_Patched.txt", hash, L"vs");
			DMWritePatchFailure(pBlobPatched, _fileName);
		}
	}
	else {
		LogDebug(" failed to patch vertex shader \n");
		ID3DBlob* pBlobOrig;
		D3DCreateBlob(BytecodeLength, &pBlobOrig);
		std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
		wchar_t origFileName[MAX_PATH];
		swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_Orig.txt", hash, L"vs");
		DMWritePatchFailure(pBlobOrig, origFileName);
	}
	return hr;
}
HRESULT HackerDeviceDirectMode::CreateOriginalVertexShader(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11VertexShader** ppShader, std::vector<UINT>* boundResources, std::vector<std::pair<UINT, UAVAccess>>* uavs)
{
	int vPosReg = -1;
	int maxReg = -1;
	bool containsRTArrayIndex = false;
	bool containsUAV2D = false;

	DMShaderReflection(pShaderBytecode, BytecodeLength, boundResources, uavs, &containsUAV2D, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex);
	return CreateNonFixedVertexShader(hash, pShaderBytecode, BytecodeLength, pClassLinkage, ppShader, vPosReg, maxReg, containsRTArrayIndex, containsUAV2D);
}
HRESULT HackerDeviceDirectMode::CreateNonFixedPixelShader(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength,
	ID3D11ClassLinkage* pClassLinkage, ID3D11PixelShader** ppShader, bool containsUAV2D)
{
	HRESULT hr = E_FAIL;
	ShaderByteCode bytecodeOut;
	SIZE_T bytecodeSizeOut;
	if (containsUAV2D)
	{
		if (PatchD3D11ShaderDirectModeUAV(pShaderBytecode, BytecodeLength, &bytecodeOut, &bytecodeSizeOut))
		{
			hr = mOrigDevice1->CreatePixelShader(bytecodeOut.data(), bytecodeSizeOut, pClassLinkage, ppShader);
			if (FAILED(hr))
			{
				LogInfo("    error creating 2D UAV patched shader.\n");
				ID3DBlob* pBlobOrig;
				D3DCreateBlob(BytecodeLength, &pBlobOrig);
				std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
				wchar_t origFileName[MAX_PATH];
				swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_OrigUAVArray.txt", hash, L"ps");
				DMWritePatchFailure(pBlobOrig, origFileName);

				ID3DBlob* pBlobUAVArray;
				D3DCreateBlob(bytecodeSizeOut, &pBlobUAVArray);
				std::memcpy(pBlobUAVArray->GetBufferPointer(), bytecodeOut.data(), pBlobUAVArray->GetBufferSize());
				wchar_t _fileName[MAX_PATH];
				swprintf_s(_fileName, MAX_PATH, L"%ls-%ls_UAVArray.txt", hash, L"ps");
				DMWritePatchFailure(pBlobUAVArray, _fileName);
			}
		}
		else {
			LogInfo("    error creating 2D UAV patched shader.\n");
			ID3DBlob* pBlobOrig;
			D3DCreateBlob(BytecodeLength, &pBlobOrig);
			std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
			wchar_t origFileName[MAX_PATH];
			swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_OrigUAVArray.txt", hash, L"ps");
			DMWritePatchFailure(pBlobOrig, origFileName);
		}
	}
	if (FAILED(hr))
		hr = mOrigDevice1->CreatePixelShader(pShaderBytecode, BytecodeLength, pClassLinkage, ppShader);

	if (FAILED(hr))
		LogInfo("    error creating pixel shader.\n");
	return hr;
}
HRESULT HackerDeviceDirectMode::CreateOriginalPixelShader(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11PixelShader** ppShader, std::vector<UINT>* boundResources, std::vector<std::pair<UINT, UAVAccess>>* uavs)
{
	bool contains2DUAV = false;
	DMShaderReflection(pShaderBytecode, BytecodeLength, boundResources, uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg);
	return CreateNonFixedPixelShader(hash, pShaderBytecode, BytecodeLength, pClassLinkage, ppShader, contains2DUAV);
}
HRESULT HackerDeviceDirectMode::CreateNonFixedDomainShader(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength,
	ID3D11ClassLinkage* pClassLinkage, ID3D11DomainShader** ppShader, int vPosReg, int maxReg, bool containsRTArrayIndex, bool containsUAV2D)
{
	HRESULT hr = E_FAIL;
	ShaderByteCode bytecodeOut;
	SIZE_T bytecodeSizeOut;

	if (PatchD3D11ShaderReplacementDirectMode(pShaderBytecode, BytecodeLength, G->StereoParamsReg, &bytecodeOut, &bytecodeSizeOut, L"vs", vPosReg >= 0 && !containsRTArrayIndex ? maxReg : -1, G->DMPerContextReg, vPosReg >= 0, G->DX10VSCBNumber, G->dm_max_transform, containsUAV2D, vPosReg, G->raster_transform_every_ret))
	{
		hr = mOrigDevice1->CreateDomainShader(bytecodeOut.data(), bytecodeSizeOut, pClassLinkage, ppShader);
		if (FAILED(hr))
		{
			LogInfo("    error creating patched domain shader.\n");
			ID3DBlob* pBlobOrig;
			D3DCreateBlob(BytecodeLength, &pBlobOrig);
			std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
			wchar_t origFileName[MAX_PATH];
			swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_Orig.txt", hash, L"ds");
			DMWritePatchFailure(pBlobOrig, origFileName);

			ID3DBlob* pBlobPatched;
			D3DCreateBlob(bytecodeSizeOut, &pBlobPatched);
			std::memcpy(pBlobPatched->GetBufferPointer(), bytecodeOut.data(), pBlobPatched->GetBufferSize());
			wchar_t _fileName[MAX_PATH];
			swprintf_s(_fileName, MAX_PATH, L"%ls-%ls_Patched.txt", hash, L"ds");
			DMWritePatchFailure(pBlobPatched, _fileName);
		}
	}
	else {
		LogDebug(" failed to patch domain shader \n");
		ID3DBlob* pBlobOrig;
		D3DCreateBlob(BytecodeLength, &pBlobOrig);
		std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
		wchar_t origFileName[MAX_PATH];
		swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_Orig.txt", hash, L"ds");
		DMWritePatchFailure(pBlobOrig, origFileName);
	}
	return hr;
}
HRESULT HackerDeviceDirectMode::CreateOriginalDomainShader(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11DomainShader** ppShader, std::vector<UINT>* boundResources, std::vector<std::pair<UINT, UAVAccess>>* uavs)
{
	int vPosReg = -1;
	int maxReg = -1;
	bool containsRTArrayIndex = false;
	bool containsUAV2D = false;

	DMShaderReflection(pShaderBytecode, BytecodeLength, boundResources, uavs, &containsUAV2D, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr,  nullptr, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex);
	
	return CreateNonFixedDomainShader(hash, pShaderBytecode, BytecodeLength, pClassLinkage, ppShader, vPosReg, maxReg, containsRTArrayIndex, containsUAV2D);
}
HRESULT HackerDeviceDirectMode::CreateNonFixedHullShader(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength,
	ID3D11ClassLinkage* pClassLinkage, ID3D11HullShader** ppShader, bool containsUAV2D)
{
	HRESULT hr = E_FAIL;
	ShaderByteCode bytecodeOut;
	SIZE_T bytecodeSizeOut;
	if (containsUAV2D)
	{
		if (PatchD3D11ShaderDirectModeUAV(pShaderBytecode, BytecodeLength, &bytecodeOut, &bytecodeSizeOut))
		{
			hr = mOrigDevice1->CreateHullShader(bytecodeOut.data(), bytecodeSizeOut, pClassLinkage, ppShader);
			if (FAILED(hr))
			{
				LogInfo("    error creating 2D UAV patched shader.\n");
				ID3DBlob* pBlobOrig;
				D3DCreateBlob(BytecodeLength, &pBlobOrig);
				std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
				wchar_t origFileName[MAX_PATH];
				swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_OrigUAVArray.txt", hash, L"hs");
				DMWritePatchFailure(pBlobOrig, origFileName);

				ID3DBlob* pBlobUAVArray;
				D3DCreateBlob(bytecodeSizeOut, &pBlobUAVArray);
				std::memcpy(pBlobUAVArray->GetBufferPointer(), bytecodeOut.data(), pBlobUAVArray->GetBufferSize());
				wchar_t _fileName[MAX_PATH];
				swprintf_s(_fileName, MAX_PATH, L"%ls-%ls_UAVArray.txt", hash, L"ps");
				DMWritePatchFailure(pBlobUAVArray, _fileName);
			}
		}
		else {
			LogInfo("    error creating 2D UAV patched shader.\n");
			ID3DBlob* pBlobOrig;
			D3DCreateBlob(BytecodeLength, &pBlobOrig);
			std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
			wchar_t origFileName[MAX_PATH];
			swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_OrigUAVArray.txt", hash, L"hs");
			DMWritePatchFailure(pBlobOrig, origFileName);
		}
	}
	if (FAILED(hr))
		hr = mOrigDevice1->CreateHullShader(pShaderBytecode, BytecodeLength, pClassLinkage, ppShader);

	if (FAILED(hr))
		LogInfo("    error creating hull shader.\n");
	return hr;
}
HRESULT HackerDeviceDirectMode::CreateOriginalHullShader(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11HullShader** ppShader, std::vector<UINT>* boundResources, std::vector<std::pair<UINT, UAVAccess>>* uavs)
{
	bool contains2DUAV = false;
	DMShaderReflection(pShaderBytecode, BytecodeLength, boundResources, uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg);
	return CreateNonFixedHullShader(hash, pShaderBytecode, BytecodeLength, pClassLinkage, ppShader, contains2DUAV);
}
HRESULT HackerDeviceDirectMode::CreateNonFixedGeometryShader(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength,
	ID3D11ClassLinkage* pClassLinkage, ID3D11GeometryShader** ppShader, int vPosReg, int maxReg, bool containsRTArrayIndex, bool containsUAV2D)
{
	HRESULT hr = E_FAIL;
	ShaderByteCode bytecodeOut;
	SIZE_T bytecodeSizeOut;

	if (PatchD3D11ShaderReplacementDirectMode(pShaderBytecode, BytecodeLength, G->StereoParamsReg, &bytecodeOut, &bytecodeSizeOut, L"gs", vPosReg >= 0 && !containsRTArrayIndex ? maxReg : -1, G->DMPerContextReg, vPosReg >= 0, -1, G->dm_max_transform, containsUAV2D, vPosReg, G->raster_transform_every_ret))
	{
		hr = mOrigDevice1->CreateGeometryShader(bytecodeOut.data(), bytecodeSizeOut, pClassLinkage, ppShader);
		if (FAILED(hr))
		{
			LogInfo("    error creating patched geometry shader.\n");
			ID3DBlob* pBlobOrig;
			D3DCreateBlob(BytecodeLength, &pBlobOrig);
			std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
			wchar_t origFileName[MAX_PATH];
			swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_Orig.txt", hash, L"gs");
			DMWritePatchFailure(pBlobOrig, origFileName);

			ID3DBlob* pBlobPatched;
			D3DCreateBlob(bytecodeSizeOut, &pBlobPatched);
			std::memcpy(pBlobPatched->GetBufferPointer(), bytecodeOut.data(), pBlobPatched->GetBufferSize());
			wchar_t _fileName[MAX_PATH];
			swprintf_s(_fileName, MAX_PATH, L"%ls-%ls_Patched.txt", hash, L"gs");
			DMWritePatchFailure(pBlobPatched, _fileName);
		}
	}
	else {
		LogDebug(" failed to patch geometry shader \n");
		ID3DBlob* pBlobOrig;
		D3DCreateBlob(BytecodeLength, &pBlobOrig);
		std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
		wchar_t origFileName[MAX_PATH];
		swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_Orig.txt", hash, L"gs");
		DMWritePatchFailure(pBlobOrig, origFileName);
	}
	return hr;
}
HRESULT HackerDeviceDirectMode::CreateOriginalGeometryShader(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11GeometryShader** ppShader, std::vector<UINT>* boundResources, std::vector<std::pair<UINT, UAVAccess>>* uavs)
{
	int vPosReg = -1;
	int maxReg = -1;
	bool containsRTArrayIndex = false;
	bool contains2DUAV = false;

	DMShaderReflection(pShaderBytecode, BytecodeLength, boundResources, uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex);
	return CreateNonFixedGeometryShader(hash, pShaderBytecode, BytecodeLength, pClassLinkage, ppShader, vPosReg, maxReg, containsRTArrayIndex, contains2DUAV);
}
HRESULT HackerDeviceDirectMode::CreateNonFixedComputeShader(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength,
	ID3D11ClassLinkage* pClassLinkage, ID3D11ComputeShader** ppShader, bool containsUAV2D)
{
	HRESULT hr = E_FAIL;
	ShaderByteCode bytecodeOut;
	SIZE_T bytecodeSizeOut;

	if (containsUAV2D)
	{
		if (PatchD3D11ShaderDirectModeUAV(pShaderBytecode, BytecodeLength, &bytecodeOut, &bytecodeSizeOut))
		{
			hr = mOrigDevice1->CreateComputeShader(bytecodeOut.data(), bytecodeSizeOut, pClassLinkage, ppShader);
			if (FAILED(hr))
			{
				LogInfo("    error creating 2D UAV patched shader.\n");
				ID3DBlob* pBlobOrig;
				D3DCreateBlob(BytecodeLength, &pBlobOrig);
				std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
				wchar_t origFileName[MAX_PATH];
				swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_OrigUAVArray.txt", hash, L"cs");
				DMWritePatchFailure(pBlobOrig, origFileName);

				ID3DBlob* pBlobUAVArray;
				D3DCreateBlob(bytecodeSizeOut, &pBlobUAVArray);
				std::memcpy(pBlobUAVArray->GetBufferPointer(), bytecodeOut.data(), pBlobUAVArray->GetBufferSize());
				wchar_t _fileName[MAX_PATH];
				swprintf_s(_fileName, MAX_PATH, L"%ls-%ls_UAVArray.txt", hash, L"cs");
				DMWritePatchFailure(pBlobUAVArray, _fileName);
			}
		}
		else {
			LogInfo("    error creating 2D UAV patched shader.\n");
			ID3DBlob* pBlobOrig;
			D3DCreateBlob(BytecodeLength, &pBlobOrig);
			std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
			wchar_t origFileName[MAX_PATH];
			swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_OrigUAVArray.txt", hash, L"cs");
			DMWritePatchFailure(pBlobOrig, origFileName);
		}
	}
	if (FAILED(hr))
		hr = mOrigDevice1->CreateComputeShader(pShaderBytecode, BytecodeLength, pClassLinkage, ppShader);

	if (FAILED(hr))
		LogInfo("    error creating compute shader.\n");
	return hr;
}
HRESULT HackerDeviceDirectMode::CreateOriginalComputeShader(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11ComputeShader** ppShader, std::vector<UINT>* boundResources, std::vector<std::pair<UINT, UAVAccess>>* uavs)
{
	bool contains2DUAV = false;
	DMShaderReflection(pShaderBytecode, BytecodeLength, boundResources, uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg);	
	return CreateNonFixedComputeShader(hash, pShaderBytecode, BytecodeLength, pClassLinkage, ppShader, contains2DUAV);
}
void HackerDeviceDirectMode::UpdateCBParams()
{
	mono_cb_dirty = false;
	D3D11_BOX src;
	src.top = 0;
	src.bottom = 1;
	src.front = 0;
	src.back = 1;
	src.left = sizeof(stereoParams) * 2;
	src.right = sizeof(stereoParams) * 3;
	mOrigContext1->CopySubresourceRegion(mono_left_cb, 0, 0, 0, 0, lastUpdatedBuf, 0, &src);
	src.left = src.right;
	src.right = sizeof(stereoParams) * 4;
	mOrigContext1->CopySubresourceRegion(mono_right_cb, 0, 0, 0, 0, lastUpdatedBuf, 0, &src);
}
bool HackerDeviceDirectMode::PossibleGameResDepthStencilCreatedAspectRatio(UINT Height, UINT Width)
{
	bool ret = false;
	EnterCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
	if (!depth_buffer && (float)Width / (float)Height == (float)G->mResolutionInfo.lastSeenSwapChainWidth / (float)G->mResolutionInfo.lastSeenSwapChainHeight)
	{
		bool foundExisting = false;
		for (auto iter = G->mResolutionInfo.depthStencilSizes.rbegin(); iter != G->mResolutionInfo.depthStencilSizes.rend(); ++iter) {
			if (iter->first.y / iter->first.x == (float)G->mResolutionInfo.lastSeenSwapChainWidth / (float)G->mResolutionInfo.lastSeenSwapChainHeight)
			{
				foundExisting = true;
				if (Height >= iter->first.x && Width >= iter->first.y)
					ret = true;
				break;
			}
		}
		if (!foundExisting)
			ret = true;
	}
	G->mResolutionInfo.depthStencilSizes[DirectX::SimpleMath::Vector2(Height, Width)]++;
	LeaveCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
	return ret;
}
//bool HackerDeviceDirectMode::PossibleGameResDepthStencilCreated(UINT Height, UINT Width)
//{
//	bool ret = false;
//	EnterCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
//	if (Height <= G->mResolutionInfo.lastSeenSwapChainHeight && Width <= G->mResolutionInfo.lastSeenSwapChainWidth) 
//	{
//		bool foundExisting = false;
//		for (auto iter = G->mResolutionInfo.depthStencilSizes.rbegin(); iter != G->mResolutionInfo.depthStencilSizes.rend(); ++iter) {
//			if (iter->first.x <= G->mResolutionInfo.lastSeenSwapChainHeight && iter->first.y <= G->mResolutionInfo.lastSeenSwapChainWidth)
//			{
//				foundExisting = true;
//				if (Height >= iter->first.x && Width >= iter->first.y)
//					ret = true;
//				break;
//			}
//		}
//		if (!foundExisting)
//			ret = true;
//	}
//	G->mResolutionInfo.depthStencilSizes[DirectX::SimpleMath::Vector2(Height, Width)]++;
//	LeaveCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
//	return ret;
//}
void HackerDeviceDirectMode::PossibleGameResDepthStencilDeleted(UINT Height, UINT Width)
{
	EnterCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
	UINT *pCount = &G->mResolutionInfo.depthStencilSizes[DirectX::SimpleMath::Vector2(Height, Width)];
	(*pCount)--;
	if ((*pCount) == 0)
	{
		G->mResolutionInfo.depthStencilSizes.erase(DirectX::SimpleMath::Vector2(Height, Width));
		if (G->mResolutionInfo.from == GetResolutionFrom::DEPTH_BUFFER_DETECTION)
		{
			if (!depth_buffer && Height == G->mResolutionInfo.height && Width == G->mResolutionInfo.width)
			{
				bool found = false;
				//EnterCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
				for (auto iter = G->mResolutionInfo.depthStencilSizes.rbegin(); iter != G->mResolutionInfo.depthStencilSizes.rend(); ++iter) {
					if (iter->first.y / iter->first.x == (float)G->mResolutionInfo.lastSeenSwapChainWidth / (float)G->mResolutionInfo.lastSeenSwapChainHeight)
					{
						if (G->mResolutionInfo.height != iter->first.x && G->mResolutionInfo.width != iter->first.y)
						{
							G->mResolutionInfo.width = iter->first.y;
							G->mResolutionInfo.height = iter->first.x;
							LogInfo("Got resolution from large 2d depth/stencil buffer: %ix%i\n",
								G->mResolutionInfo.width, G->mResolutionInfo.height);
							ProcessResources();
						}

						found = true;
						break;
					}
				}
				if (!found)
				{
					if (G->mResolutionInfo.height != G->mResolutionInfo.lastSeenSwapChainHeight || G->mResolutionInfo.width != G->mResolutionInfo.lastSeenSwapChainWidth)
					{
						G->mResolutionInfo.width = G->mResolutionInfo.lastSeenSwapChainWidth;
						G->mResolutionInfo.height = G->mResolutionInfo.lastSeenSwapChainHeight;
						LogInfo("  Got resolution from last seen swap chain: %ix%i\n",
							G->mResolutionInfo.width, G->mResolutionInfo.height);
						ProcessResources();
					}
				}
			}
		}
		else {
			if (Height == G->mResolutionInfo.height && Width == G->mResolutionInfo.width && G->mResolutionInfo.lastSeenSwapChainHeight == G->SCREEN_HEIGHT && G->mResolutionInfo.lastSeenSwapChainWidth == G->SCREEN_WIDTH)
			{
				bool found = false;
				//EnterCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
				for (auto iter = G->mResolutionInfo.depthStencilSizes.rbegin(); iter != G->mResolutionInfo.depthStencilSizes.rend(); ++iter) {
					if (iter->first.x <= G->mResolutionInfo.lastSeenSwapChainHeight && iter->first.y <= G->mResolutionInfo.lastSeenSwapChainWidth)
					{
						if (G->mResolutionInfo.height != iter->first.x && G->mResolutionInfo.width != iter->first.y)
						{
							G->mResolutionInfo.width = iter->first.y;
							G->mResolutionInfo.height = iter->first.x;
							LogInfo("Got resolution from large 2d depth/stencil buffer: %ix%i\n",
								G->mResolutionInfo.width, G->mResolutionInfo.height);
							ProcessResources();
						}

						found = true;
						break;
					}
				}
				if (!found)
				{
					if (G->mResolutionInfo.height != G->mResolutionInfo.lastSeenSwapChainHeight || G->mResolutionInfo.width != G->mResolutionInfo.lastSeenSwapChainWidth)
					{
						G->mResolutionInfo.width = G->mResolutionInfo.lastSeenSwapChainWidth;
						G->mResolutionInfo.height = G->mResolutionInfo.lastSeenSwapChainHeight;
						LogInfo("  Got resolution from last seen swap chain: %ix%i\n",
							G->mResolutionInfo.width, G->mResolutionInfo.height);
						ProcessResources();
					}
				}
			}
		}		
	}
	LeaveCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
}
void HackerDeviceDirectMode::ReverseStereoBlit(ID3D11Resource* dst_resource, ID3D11Resource* src_resource, CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>* state)
{
	NvAPI_Status nvret;
	D3D11_RESOURCE_DIMENSION src_dimension;
	ID3D11Texture2D* src;
	D3D11_TEXTURE2D_DESC srcDesc;
	UINT item, level, index, width, height;
	D3D11_BOX srcBox;
	//int fallbackside, fallback = 0;

	src_resource->GetType(&src_dimension);

	if (src_dimension != D3D11_RESOURCE_DIMENSION_TEXTURE2D) {
		// TODO: I think it should be possible to do this with all
		// resource types (possibly including buffers from the
		// discovery of the stereo parameters in the cb12 slot), but I
		// need to test it and make sure it works first
		LogInfo("Resource copy: Reverse stereo blit not supported on resource type %d\n", src_dimension);
		return;
	}

	src = (ID3D11Texture2D*)src_resource;
	src->GetDesc(&srcDesc);

	HackerResource* pHackerResSrc = nullptr;
	HackerTexture2D* pHackerTexture2DSrc = nullptr;
	HackerTexture2D* pHackerTexture2DDst = reinterpret_cast<HackerTexture2D*>(dst_resource);
	HRESULT hr = src_resource->QueryInterface(IID_HackerResource, (void**)&pHackerResSrc);

	ID3D11Texture2D* dst = pHackerTexture2DDst->mOrigTexture2D;

	if (!FAILED(hr) && pHackerResSrc) {
		pHackerTexture2DSrc = reinterpret_cast<HackerTexture2D*>(src_resource);
		src = pHackerTexture2DSrc->mOrigTexture2D;
	}

	// Set the source box as per the nvapi documentation:
	srcBox.left = 0;
	srcBox.top = 0;
	srcBox.front = 0;
	srcBox.right = width = srcDesc.Width;
	srcBox.bottom = height = srcDesc.Height;
	srcBox.back = 1;

	if (!pHackerTexture2DSrc || !pHackerTexture2DSrc->is_stereo())
	{
		for (UINT i = 0; i < 2; i++) {

			// Perform the reverse stereo blit on all sub-resources and mip-maps:
			for (item = 0; item < srcDesc.ArraySize; item++) {
				for (level = 0; level < srcDesc.MipLevels; level++) {
					index = D3D11CalcSubresource(level, item, std::max(srcDesc.MipLevels, (UINT)1));
					srcBox.right = width >> level;
					srcBox.bottom = height >> level;
					state->mHackerContext->GetActualPassThroughOrigContext1()->CopySubresourceRegion(dst, index,
						i * srcBox.right, 0, 0,
						src, index, &srcBox);
				}
			}
		}
	}
	else
	{
		if (pHackerTexture2DSrc->m_rt_stereo_mode == RenderTargetStereoMode::Array)
		{
			state->mHackerContext->GetActualPassThroughOrigContext1()->CopySubresourceRegion(dst, 0,
				0, 0, 0,
				src, 0, &srcBox);
			state->mHackerContext->GetActualPassThroughOrigContext1()->CopySubresourceRegion(dst, 0,
				srcBox.right, 0, 0,
				src, 1, &srcBox);
		}
		else {

			// Perform the reverse stereo blit on all sub-resources and mip-maps:
			for (item = 0; item < srcDesc.ArraySize; item++) {
				for (level = 0; level < srcDesc.MipLevels; level++) {
					index = D3D11CalcSubresource(level, item, std::max(srcDesc.MipLevels, (UINT)1));
					srcBox.right = width >> level;
					srcBox.bottom = height >> level;
					state->mHackerContext->GetActualPassThroughOrigContext1()->CopySubresourceRegion(dst, index,
						0, 0, 0,
						src, index, &srcBox);
				}
			}
			src = pHackerTexture2DSrc->mRightTexture2D;
			for (item = 0; item < srcDesc.ArraySize; item++) {
				for (level = 0; level < srcDesc.MipLevels; level++) {
					index = D3D11CalcSubresource(level, item, std::max(srcDesc.MipLevels, (UINT)1));
					srcBox.right = width >> level;
					srcBox.bottom = height >> level;
					state->mHackerContext->GetActualPassThroughOrigContext1()->CopySubresourceRegion(dst, index,
						srcBox.right, 0, 0,
						src, index, &srcBox);
				}
			}
		}
	}
}
//ID3D11ShaderResourceView* HackerDeviceDirectMode::stereoParamSRV()
//{
//	return mStereoParamsSRV;
//}
//ID3D11Resource* HackerDeviceDirectMode::stereoParamsRes()
//{
//	return mStereoParamsBuf;
//}
bool HackerDeviceDirectMode::depthFunc(D3D11_COMPARISON_FUNC func)
{
	switch (func)
	{
	case D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER:
	case D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER_EQUAL:
	case D3D11_COMPARISON_FUNC::D3D11_COMPARISON_LESS:
	case D3D11_COMPARISON_FUNC::D3D11_COMPARISON_LESS_EQUAL:
		return true;
	default:
		return false;
	}
}
void HackerDeviceDirectMode::DMWritePatchFailure(ID3DBlob *pBytecode, const wchar_t *fileName)
{
	if (G->GP.GP)
		return;
	LogDebug("DMWritePatchFailure - ");
	wchar_t fullName[MAX_PATH];
	swprintf_s(fullName, MAX_PATH, L"%ls\\%ls", G->DM_AUTO_PATCH_FAILURE_PATH, fileName);
	LogDebug("%ls \n", fullName);
	string asmText, hlslText, errText;

		asmText = BinaryToAsmText(pBytecode->GetBufferPointer(), pBytecode->GetBufferSize(), G->patch_cb_offsets);
		if (asmText.empty()) {
			LogOverlay(LOG_NOTICE, "> Failure writing failed patch. Empty asmText.\n");
			return;
		}
		WriteASM(&asmText, &hlslText, &errText, fullName);
}
void HackerDeviceDirectMode::DMWritePatchFailure(string *asmText, const wchar_t* fileName)
{
	if (G->GP.GP)
		return;
	LogDebug("DMWritePatchFailure - ");
	wchar_t fullName[MAX_PATH];
	swprintf_s(fullName, MAX_PATH, L"%ls\\%ls", G->DM_AUTO_PATCH_FAILURE_PATH, fileName);
	LogDebug("%ls \n", fullName);
	string hlslText, errText;
	WriteASM(asmText, &hlslText, &errText, fullName);
}

HRESULT HackerDeviceDirectMode::CreateStereoParamResources()
{
	HRESULT hr;
	NvAPI_Status nvret;

	// We use the original device here. Functionally it should not matter
	// if we use the HackerDeviceDirectMode, but it does result in a lot of noise in
	// the frame analysis log as every call into nvapi using the
	// mStereoHandle calls Begin() and End() on the immediate context.

	// Todo: This call will fail if stereo is disabled. Proper notification?
	if (G->gDirectMode == DirectMode::Nvidia_DX11)
	{
		NvAPIOverride();
		nvret = NvAPI_Stereo_CreateHandleFromIUnknown(GetPassThroughOrigDevice1(), &mStereoHandle);
		if (nvret != NVAPI_OK)
		{
			mStereoHandle = 0;
			LogInfo("HackerDeviceDirectMode::CreateStereoParamResources NvAPI_Stereo_CreateHandleFromIUnknown failed: %d\n", nvret);
			return nvret;
		}
		mParamTextureManager.mStereoHandle = mStereoHandle;
		NvAPIOverride();
		nvret = NvAPI_Stereo_Activate(mStereoHandle);
		if (nvret != NVAPI_OK)
		{
			mStereoHandle = 0;
			LogInfo("HackerDeviceDirectMode::NvAPI_Stereo_Activate failed: %d\n", nvret);
			return nvret;
		}
		NvAPIOverride();
		if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO))
			LogInfo("    failed to force mono creation mode for direct mode.\n");

		LogInfo("  created NVAPI stereo handle. Handle = %p\n", mStereoHandle);
	}
	// Create stereo parameter texture.
	LogInfo("  creating stereo parameter texture.\n");

		HMONITOR mon = MonitorFromPoint(POINT{ 0, 0 }, MONITOR_DEFAULTTOPRIMARY);
		UINT x, y;
		GetDpiForMonitor(mon, MDT_RAW_DPI, &x, &y);
		//108 - upstairs
		//60 - downstars
		LogDebug("MDT_RAW_DPI - %i \n", x);
		LogDebug("SCREEN_HEIGHT - %i, SCREEN_WIDTH - %i \n", G->SCREEN_HEIGHT, G->SCREEN_WIDTH);
		//0.104522616
		//G->dm_eye_separation = (2.47757312 * x) / G->SCREEN_WIDTH;
		//G->dm_eye_separation = 0.104522616f;// (G->SCREEN_WIDTH / x) * 0.0044095478625f;
		G->dm_eye_separation = 0.104522616f;// *((((float)G->SCREEN_WIDTH / (float)x) / 23.703703703703703703703703703704f) / 2);
		//G->dm_eye_separation = x / (G->SCREEN_WIDTH * 0.40362078193680112254366079012029);
		G->dm_final_separation = G->dm_eye_separation * G->dm_actual_separation * 0.01f;
		G->dm_prev_final_separation = G->dm_final_separation;
		mDMMappedPrevSeparation = G->dm_prev_final_separation;

		LogDebug("dm_convergence - %f \n", G->dm_actual_convergence);
		LogDebug("dm_eye_separation - %f \n", G->dm_eye_separation);
		LogDebug("dm_final_separation - %f \n", G->dm_final_separation);

		if (G->dm_game_3dvision_fix)
		{
			NvAPIOverride();
			NvAPI_Stereo_SetSeparation(mStereoHandle, G->dm_actual_separation);
			NvAPIOverride();
			NvAPI_Stereo_SetConvergence(mStereoHandle, G->dm_actual_convergence);
		}
		D3D11_BUFFER_DESC bufDescCB;
		bufDescCB.ByteWidth = 48;
		bufDescCB.MiscFlags = 0;
		bufDescCB.StructureByteStride = 0;
		bufDescCB.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
		bufDescCB.Usage = D3D11_USAGE_DEFAULT;
		bufDescCB.CPUAccessFlags = 0;
		
		D3D11_BUFFER_DESC bufDesc;
		D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
		srvDesc.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
		bufDesc.ByteWidth = 48;
		bufDesc.MiscFlags = 0;
		bufDesc.StructureByteStride = 0;

			bufDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
			bufDesc.Usage = D3D11_USAGE_DEFAULT;
			bufDesc.CPUAccessFlags = 0;

		hud_offset = std::max(std::min((G->dm_final_separation * G->dm_static_hud_depth), G->dm_auto_hud_offset_max), G->dm_auto_hud_offset_min);
		new_auto_hud_offset = hud_offset;
		mDMMappedHudOffset = hud_offset;

		leftData.separation = -G->dm_final_separation;
		leftData.convergence = G->dm_actual_convergence;
		leftData.eye = 0;
		leftData.transform = 1.0f;
		leftData.hud_offset = -hud_offset;
		leftData.nearest_w = G->dm_actual_convergence;
		leftData.rawSeparation = -G->dm_actual_separation * 0.01f;
		leftData.prev_final_separation = -G->dm_prev_final_separation;
		leftData.prev_convergence = G->dm_prev_convergence;

		rightData.separation = G->dm_final_separation;
		rightData.convergence = G->dm_actual_convergence;
		rightData.eye = 1;
		rightData.transform = 1.0f;
		rightData.hud_offset = hud_offset;
		rightData.nearest_w = G->dm_actual_convergence;
		rightData.rawSeparation = G->dm_actual_separation * 0.01f;
		rightData.prev_final_separation = G->dm_prev_final_separation;
		rightData.prev_convergence = G->dm_prev_convergence;

		leftMonoData.separation = -G->dm_final_separation;
		leftMonoData.convergence = G->dm_actual_convergence;
		leftMonoData.eye = 0;
		leftMonoData.transform = 0.0f;
		leftMonoData.hud_offset = -hud_offset;
		leftMonoData.nearest_w = G->dm_actual_convergence;
		leftMonoData.rawSeparation = -G->dm_actual_separation * 0.01f;
		leftMonoData.prev_final_separation = -G->dm_prev_final_separation;
		leftMonoData.prev_convergence = G->dm_prev_convergence;

		rightMonoData.separation = G->dm_final_separation;
		rightMonoData.convergence = G->dm_actual_convergence;
		rightMonoData.eye = 1;
		rightMonoData.transform = 0.0f;
		rightMonoData.hud_offset = hud_offset;
		rightMonoData.nearest_w = G->dm_actual_convergence;
		rightMonoData.rawSeparation = G->dm_actual_separation * 0.01f;
		rightMonoData.prev_final_separation = G->dm_prev_final_separation;
		rightMonoData.prev_convergence = G->dm_prev_convergence;
		
		// Fill in the subresource data.
		D3D11_SUBRESOURCE_DATA InitData;
		InitData.pSysMem = &leftData;
		InitData.SysMemPitch = 0;
		InitData.SysMemSlicePitch = 0;

		hr = GetPassThroughOrigDevice1()->CreateBuffer(&bufDesc, &InitData,
			&left);
		if (FAILED(hr))
		{
			LogInfo("    left_buf call failed with result = %x.\n", hr);
			return hr;

		}
		migotoResourceCount++;

		srvDesc.ViewDimension = D3D11_SRV_DIMENSION::D3D11_SRV_DIMENSION_BUFFER;
		srvDesc.Buffer.FirstElement = 0;
		srvDesc.Buffer.ElementOffset = 0;
		srvDesc.Buffer.ElementWidth = 1;
		srvDesc.Buffer.NumElements = 3;

		hr = GetPassThroughOrigDevice1()->CreateShaderResourceView(left, &srvDesc, &leftSRV);
		if (FAILED(hr))
		{
			LogInfo("    create leftSRV failed with result = %x.\n", hr);
			return hr;

		}
		migotoResourceCount++;

		InitData.pSysMem = &rightData;
		hr = GetPassThroughOrigDevice1()->CreateBuffer(&bufDesc, &InitData,
			&right);
		if (FAILED(hr))
		{
			LogInfo("    right_buf call failed with result = %x.\n", hr);
			return hr;
		}
		migotoResourceCount++;

		hr = GetPassThroughOrigDevice1()->CreateShaderResourceView(right, &srvDesc, &rightSRV);
		if (FAILED(hr))
		{
			LogInfo("    create rightSRV failed with result = %x.\n", hr);
			return hr;

		}
		migotoResourceCount++;
		mStereoParamsBuf = new HackerBuffer(left, this, &bufDesc, right);
		mStereoParamsSRV = new HackerShaderResourceView(leftSRV, this, mStereoParamsBuf, rightSRV, &srvDesc);

		InitData.pSysMem = &leftMonoData;
		hr = GetPassThroughOrigDevice1()->CreateBuffer(&bufDesc, &InitData,
			&mono_left);
		if (FAILED(hr))
		{
			LogInfo("    left_mono_buf call failed with result = %x.\n", hr);
			return hr;
		}
		migotoResourceCount++;

		hr = GetPassThroughOrigDevice1()->CreateBuffer(&bufDescCB, &InitData,
			&mono_left_cb);
		if (FAILED(hr))
		{
			LogInfo("    mono_left_cb call failed with result = %x.\n", hr);
			return hr;
		}
		migotoResourceCount++;

		hr = GetPassThroughOrigDevice1()->CreateShaderResourceView(mono_left, &srvDesc, &monoLeftSRV);
		if (FAILED(hr))
		{
			LogInfo("    create monoLeftSRV failed with result = %x.\n", hr);
			return hr;

		}
		migotoResourceCount++;

		InitData.pSysMem = &rightMonoData;
		hr = GetPassThroughOrigDevice1()->CreateBuffer(&bufDesc, &InitData,
			&mono_right);
		if (FAILED(hr))
		{
			LogInfo("    mono_right_buf call failed with result = %x.\n", hr);
			return hr;

		}
		migotoResourceCount++;

		hr = GetPassThroughOrigDevice1()->CreateBuffer(&bufDescCB, &InitData,
			&mono_right_cb);
		if (FAILED(hr))
		{
			LogInfo("    mono_right_cb call failed with result = %x.\n", hr);
			return hr;

		}
		migotoResourceCount++;

		hr = GetPassThroughOrigDevice1()->CreateShaderResourceView(mono_right, &srvDesc, &monoRightSRV);
		if (FAILED(hr))
		{
			LogInfo("    create monoRightSRV failed with result = %x.\n", hr);
			return hr;

		}
		migotoResourceCount++;

		left_right = EyeBufferPair{ leftSRV, rightSRV };
		right_left = EyeBufferPair{ rightSRV, leftSRV };
		mono_left_right = EyeBufferPair{ monoLeftSRV, monoRightSRV };
		mono_right_left = EyeBufferPair{ monoRightSRV, monoLeftSRV };

		mono_left_right_cb = DispatchEyeBufferPair{ mono_left_cb, mono_right_cb };
		mono_right_left_cb = DispatchEyeBufferPair{ mono_right_cb, mono_left_cb };

		update_conv_data conv_data;
		conv_data.convergence = G->dm_actual_convergence;

		D3D11_BUFFER_DESC update_buffer_desc;
		update_buffer_desc.ByteWidth = 16;
		update_buffer_desc.Usage = D3D11_USAGE_DYNAMIC;
		update_buffer_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
		update_buffer_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
		update_buffer_desc.MiscFlags = 0;
		update_buffer_desc.StructureByteStride = 0;

		InitData.pSysMem = &conv_data;

		hr = GetPassThroughOrigDevice1()->CreateBuffer(&update_buffer_desc, &InitData,
			&update_conv_buf);
		if (FAILED(hr))
		{
			LogInfo("    update_conv_buf call failed with result = %x.\n", hr);
			return hr;
		}
		migotoResourceCount++;

		update_sep_data sep_data;
		sep_data.final_separation = G->dm_final_separation;
		sep_data.raw_separation = G->dm_actual_separation * 0.01f;
		InitData.pSysMem = &sep_data;

		hr = GetPassThroughOrigDevice1()->CreateBuffer(&update_buffer_desc, &InitData,
			&update_sep_buf);
		if (FAILED(hr))
		{
			LogInfo("    update_sep_buf call failed with result = %x.\n", hr);
			return hr;
		}
		migotoResourceCount++;

		if (G->config_reloadable || ((G->dm_auto_convergence || G->dm_nearest_w) && G->dm_auto_convergence_uav_buffer_updates))
		{
			if (G->dm_auto_convergence)
			{
				update_stereo_data stereo_data;
				stereo_data.final_separation = G->dm_final_separation;
				stereo_data.raw_separation = G->dm_actual_separation * 0.01f;
				stereo_data.prev_final_separation = G->dm_prev_final_separation;
				InitData.pSysMem = &stereo_data;

				hr = GetPassThroughOrigDevice1()->CreateBuffer(&update_buffer_desc, &InitData,
					&update_stereoparams_buf);
				if (FAILED(hr))
				{
					LogInfo("    update_stereoparams_buf call failed with result = %x.\n", hr);
					return hr;
				}
				migotoResourceCount++;
			}
			else if (G->dm_nearest_w)
			{
				update_buffer_desc.ByteWidth = 32;
				update_stereo_data_nearestw stereo_data_nearestw;
				stereo_data_nearestw.final_separation = G->dm_final_separation;
				stereo_data_nearestw.raw_separation = G->dm_actual_separation * 0.01f;
				stereo_data_nearestw.prev_final_separation = G->dm_prev_final_separation;
				stereo_data_nearestw.prev_convergence = G->dm_prev_convergence;
				stereo_data_nearestw.convergence = G->dm_actual_convergence;
				InitData.pSysMem = &stereo_data_nearestw;

				hr = GetPassThroughOrigDevice1()->CreateBuffer(&update_buffer_desc, &InitData,
					&update_stereoparams_nearestw_buf);
				if (FAILED(hr))
				{
					LogInfo("    update_stereoparams_nearestw_buf call failed with result = %x.\n", hr);
					return hr;
				}
				migotoResourceCount++;
			}

			D3D11_BUFFER_DESC auto_convergence_uav_result_desc;
			auto_convergence_uav_result_desc.ByteWidth = sizeof(auto_conv_result);
			auto_convergence_uav_result_desc.Usage = D3D11_USAGE_DEFAULT;
			auto_convergence_uav_result_desc.BindFlags = D3D11_BIND_UNORDERED_ACCESS;
			auto_convergence_uav_result_desc.CPUAccessFlags = 0;
			auto_convergence_uav_result_desc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
			auto_convergence_uav_result_desc.StructureByteStride = sizeof(auto_conv_result);

			auto_conv_result resultData;
			resultData.matrix_fail = 0;

			InitData.pSysMem = &resultData;

			hr = GetPassThroughOrigDevice1()->CreateBuffer(&auto_convergence_uav_result_desc, &InitData,
				&auto_convergence_uav_result_buf);
			if (FAILED(hr))
			{
				LogInfo("    auto_convergence_uav_result_buf call failed with result = %x.\n", hr);
				return hr;
			}
			migotoResourceCount++;

			D3D11_UNORDERED_ACCESS_VIEW_DESC uav_result_desc;
			uav_result_desc.ViewDimension = D3D11_UAV_DIMENSION_BUFFER;
			uav_result_desc.Format = DXGI_FORMAT_UNKNOWN;
			uav_result_desc.Buffer.FirstElement = 0;
			uav_result_desc.Buffer.NumElements = 1;
			uav_result_desc.Buffer.Flags = 0;

			hr = GetPassThroughOrigDevice1()->CreateUnorderedAccessView(auto_convergence_uav_result_buf, &uav_result_desc,
				&auto_convergence_uav_result);
			if (FAILED(hr))
			{
				LogInfo("    auto_convergence_uav_result call failed with result = %x.\n", hr);
				return hr;
			}
			migotoResourceCount++;

			D3D11_BUFFER_DESC auto_convergence_uav_result_staging_desc = {};
			auto_convergence_uav_result_staging_desc.BindFlags = 0;
			auto_convergence_uav_result_staging_desc.ByteWidth = sizeof(auto_conv_result);
			auto_convergence_uav_result_staging_desc.MiscFlags = 0;
			auto_convergence_uav_result_staging_desc.StructureByteStride = 0;
			auto_convergence_uav_result_staging_desc.Usage = D3D11_USAGE_STAGING;
			auto_convergence_uav_result_staging_desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;

			hr = GetPassThroughOrigDevice1()->CreateBuffer(&auto_convergence_uav_result_staging_desc, &InitData,
				&auto_convergence_uav_result_staging_buf);
			if (FAILED(hr))
			{
				LogInfo("    auto_convergence_uav_result_staging_buf call failed with result = %x.\n", hr);
				return hr;
			}
			migotoResourceCount++;

			D3D11_BUFFER_DESC auto_convergence_uav_params_desc;
			auto_convergence_uav_params_desc.ByteWidth = sizeof(stereoParams) * 4;
			auto_convergence_uav_params_desc.Usage = D3D11_USAGE_DEFAULT;
			auto_convergence_uav_params_desc.BindFlags = D3D11_BIND_UNORDERED_ACCESS;
			auto_convergence_uav_params_desc.CPUAccessFlags = 0;
			auto_convergence_uav_params_desc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
			auto_convergence_uav_params_desc.StructureByteStride = sizeof(stereoParams);

			stereoParams uavData[4];
			uavData[0] = leftData;
			uavData[1] = rightData;
			uavData[2] = leftMonoData;
			uavData[3] = rightMonoData;

			InitData.pSysMem = &uavData;

			hr = GetPassThroughOrigDevice1()->CreateBuffer(&auto_convergence_uav_params_desc, &InitData,
				&auto_convergence_uav_buf);
			if (FAILED(hr))
			{
				LogInfo("    auto_convergence_uav_buf call failed with result = %x.\n", hr);
				return hr;
			}
			migotoResourceCount++;

			D3D11_UNORDERED_ACCESS_VIEW_DESC uav_desc;
			uav_desc.ViewDimension = D3D11_UAV_DIMENSION_BUFFER;
			uav_desc.Format = DXGI_FORMAT_UNKNOWN;
			uav_desc.Buffer.FirstElement = 0;
			uav_desc.Buffer.NumElements = 4;
			uav_desc.Buffer.Flags = 0;

			hr = GetPassThroughOrigDevice1()->CreateUnorderedAccessView(auto_convergence_uav_buf, &uav_desc,
				&auto_convergence_uav);
			if (FAILED(hr))
			{
				LogInfo("    auto_convergence_uav call failed with result = %x.\n", hr);
				return hr;
			}
			migotoResourceCount++;
			if (G->config_reloadable || G->dm_auto_convergence)
			{
				auto_convergence_uav_cpu params;
				params.depth_buffer_func = D3D11_COMPARISON_LESS;
				params.final_separation = G->dm_final_separation;
				params.prev_final_separation = G->dm_prev_final_separation;
				params.raw_separation = G->dm_actual_separation * 0.01f;
			
				D3D11_BUFFER_DESC auto_convergence_uav_params_desc;
				auto_convergence_uav_params_desc.ByteWidth = 32;
				auto_convergence_uav_params_desc.Usage = D3D11_USAGE_DYNAMIC;
				auto_convergence_uav_params_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
				auto_convergence_uav_params_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
				auto_convergence_uav_params_desc.MiscFlags = 0;
				auto_convergence_uav_params_desc.StructureByteStride = 0;

				InitData.pSysMem = &params;

				hr = GetPassThroughOrigDevice1()->CreateBuffer(&auto_convergence_uav_params_desc, &InitData,
					&auto_convergence_uav_cpu_buf);
				if (FAILED(hr))
				{
					LogInfo("    auto_convergence_uav_cpu_buf call failed with result = %x.\n", hr);
					return hr;
				}
				migotoResourceCount++;

				//auto_convergence_uav_staging auto_convergence_uav_staging_data;
				//auto_convergence_uav_staging_data.convergence = G->dm_convergence;
				//auto_convergence_uav_staging_data.nearest_w = G->dm_convergence;
				InitData.pSysMem = &rightMonoData;

				D3D11_BUFFER_DESC auto_convergence_uav_staging_desc = {};
				auto_convergence_uav_staging_desc.BindFlags = 0;
				auto_convergence_uav_staging_desc.ByteWidth = sizeof(stereoParams);
				auto_convergence_uav_staging_desc.MiscFlags = 0;
				auto_convergence_uav_staging_desc.StructureByteStride = 0;
				auto_convergence_uav_staging_desc.Usage = D3D11_USAGE_STAGING;
				auto_convergence_uav_staging_desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;

				hr = GetPassThroughOrigDevice1()->CreateBuffer(&auto_convergence_uav_staging_desc, &InitData,
					&auto_convergence_uav_staging_buf);
				if (FAILED(hr))
				{
					LogInfo("    auto_convergence_uav_staging_buf call failed with result = %x.\n", hr);
					return hr;
				}
				migotoResourceCount++;

				auto_convergence_uav_gpu auto_convergence_uav_gpu_data;
				auto_convergence_uav_gpu_data.anti_judder_threshold = G->dm_anti_judder_threshold;
				auto_convergence_uav_gpu_data.current_scale = 1.0f;
				auto_convergence_uav_gpu_data.instant_convergence_threshold = G->dm_instant_convergence_threshold;
				auto_convergence_uav_gpu_data.judder = false;
				auto_convergence_uav_gpu_data.max_convergence_hard = G->dm_max_convergence_hard;
				auto_convergence_uav_gpu_data.max_convergence_soft = G->dm_max_convergence_soft;
				auto_convergence_uav_gpu_data.min_convergence = G->dm_min_convergence;
				auto_convergence_uav_gpu_data.popout_bias = G->dm_actual_popout_bias;
				auto_convergence_uav_gpu_data.slow_convergence_rate = G->dm_slow_convergence_rate;
				auto_convergence_uav_gpu_data.slow_convergence_threshold_far = G->dm_slow_convergence_threshold_far;
				auto_convergence_uav_gpu_data.slow_convergence_threshold_near = G->dm_slow_convergence_threshold_near;
				//auto_convergence_uav_gpu_data.hud_depth_max_offset_in = G->dm_hud_depth_max_offset_in;
				auto_convergence_uav_gpu_data.user_convergence_delta = 0.0f;
				auto_convergence_uav_gpu_data.user_popout_bias = 0.0f;
				auto_convergence_uav_gpu_data.new_convergence = -1.0f;
				auto_convergence_uav_gpu_data.last_calculated_convergence = DirectX::XMFLOAT4(-1.0f, -1.0f, -1.0f, -1.0f);
				auto_convergence_uav_gpu_data.prev_time = 0.0f;
				auto_convergence_uav_gpu_data.judder_time = 0.0f;

				auto_convergence_uav_gpu_data.anti_judder_threshold_absolute_override = G->dm_anti_judder_threshold_absolute_override;
				auto_convergence_uav_gpu_data.instant_convergence_threshold_absolute_override = G->dm_instant_convergence_threshold_absolute_override;
				auto_convergence_uav_gpu_data.max_convergence_hard_absolute_override = G->dm_max_convergence_hard_absolute_override;
				auto_convergence_uav_gpu_data.max_convergence_soft_absolute_override = G->dm_max_convergence_soft_absolute_override;
				auto_convergence_uav_gpu_data.min_convergence_absolute_override = G->dm_min_convergence_absolute_override;
				auto_convergence_uav_gpu_data.slow_convergence_rate_absolute_override = G->dm_slow_convergence_rate_absolute_override;
				auto_convergence_uav_gpu_data.slow_convergence_threshold_far_absolute_override = G->dm_slow_convergence_threshold_far_absolute_override;
				auto_convergence_uav_gpu_data.slow_convergence_threshold_near_absolute_override = G->dm_slow_convergence_threshold_near_absolute_override;

				auto_convergence_uav_gpu_data.auto_hud_offset_min = G->dm_auto_hud_offset_min;
				auto_convergence_uav_gpu_data.auto_hud_offset_max = G->dm_auto_hud_offset_max;
				auto_convergence_uav_gpu_data.auto_hud_offset_instant_threshold = G->dm_auto_hud_offset_instant_threshold;
				auto_convergence_uav_gpu_data.auto_hud_offset_slow_rate = G->dm_auto_hud_offset_slow_rate;
				auto_convergence_uav_gpu_data.auto_hud_offset_slow_threshold_near = G->dm_auto_hud_offset_slow_threshold_near;
				auto_convergence_uav_gpu_data.auto_hud_offset_slow_threshold_far = G->dm_auto_hud_offset_slow_threshold_far;
				auto_convergence_uav_gpu_data.current_hud_offset = hud_offset;
				auto_convergence_uav_gpu_data.new_auto_hud_offset = new_auto_hud_offset;

				auto_convergence_uav_gpu_data.avg_nearest_w = 0.0f;
				auto_convergence_uav_gpu_data.avg_nearest_w_count = 0.0f;

				auto_convergence_uav_gpu_data.last_working_matrix = { 0.0f,0.0f,0.0f,0.0f,0.0f,0.0f,0.0f,0.0f,0.0f,0.0f,0.0f,0.0f,0.0f,0.0f,0.0f,0.0f };

				//auto_convergence_uav_gpu_data.last_working_near = 0.0f;
				//auto_convergence_uav_gpu_data.last_working_far = 0.0f;

				InitData.pSysMem = &auto_convergence_uav_gpu_data;

				D3D11_BUFFER_DESC auto_convergence_uav_gpu_params_desc;
				auto_convergence_uav_gpu_params_desc.ByteWidth = sizeof(auto_convergence_uav_gpu);
				auto_convergence_uav_gpu_params_desc.Usage = D3D11_USAGE_DEFAULT;
				auto_convergence_uav_gpu_params_desc.BindFlags = D3D11_BIND_UNORDERED_ACCESS;
				auto_convergence_uav_gpu_params_desc.CPUAccessFlags = 0;
				auto_convergence_uav_gpu_params_desc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
				auto_convergence_uav_gpu_params_desc.StructureByteStride = sizeof(auto_convergence_uav_gpu);

				hr = GetPassThroughOrigDevice1()->CreateBuffer(&auto_convergence_uav_gpu_params_desc, &InitData,
					&auto_convergence_uav_gpu_buf);
				if (FAILED(hr))
				{
					LogInfo("    auto_convergence_uav_gpu_buf call failed with result = %x.\n", hr);
					return hr;
				}
				migotoResourceCount++;

				if (G->config_reloadable)
				{
					D3D11_BUFFER_DESC auto_convergence_uav_gpu_params_update_desc = {};
					auto_convergence_uav_gpu_params_update_desc.BindFlags = 0;
					auto_convergence_uav_gpu_params_update_desc.ByteWidth = sizeof(auto_convergence_uav_gpu_update);
					auto_convergence_uav_gpu_params_update_desc.MiscFlags = 0;
					auto_convergence_uav_gpu_params_update_desc.StructureByteStride = 0;
					auto_convergence_uav_gpu_params_update_desc.Usage = D3D11_USAGE_STAGING;
					auto_convergence_uav_gpu_params_update_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

					hr = GetPassThroughOrigDevice1()->CreateBuffer(&auto_convergence_uav_gpu_params_update_desc, nullptr,
						&auto_convergence_uav_gpu_update_buf);
					if (FAILED(hr))
					{
						LogInfo("    auto_convergence_uav_gpu_buf_update call failed with result = %x.\n", hr);
						return hr;
					}
					migotoResourceCount++;
				}

				D3D11_UNORDERED_ACCESS_VIEW_DESC uav_gpu_auto_conv_desc;
				uav_gpu_auto_conv_desc.ViewDimension = D3D11_UAV_DIMENSION_BUFFER;
				uav_gpu_auto_conv_desc.Format = DXGI_FORMAT_UNKNOWN;
				uav_gpu_auto_conv_desc.Buffer.FirstElement = 0;
				uav_gpu_auto_conv_desc.Buffer.NumElements = 1;
				uav_gpu_auto_conv_desc.Buffer.Flags = 0;

				hr = GetPassThroughOrigDevice1()->CreateUnorderedAccessView(auto_convergence_uav_gpu_buf, &uav_gpu_auto_conv_desc,
					&auto_convergence_uav_gpu_uav);
				if (FAILED(hr))
				{
					LogInfo("    auto_convergence_uav_gpu_uav call failed with result = %x.\n", hr);
					return hr;
				}
				migotoResourceCount++;
				if (G->config_reloadable) {
					hr = CreateNearestWResources(InitData);
					if (FAILED(hr))
						return hr;
				}
			}
			else {
				hr = CreateNearestWResources(InitData);
				if (FAILED(hr))
					return hr;
			}
			if (G->config_reloadable) {
				hr = CreateDepthInfoResources(InitData);
				if (FAILED(hr))
					return hr;
			}
		}
		else {
			hr = CreateDepthInfoResources(InitData);
			if (FAILED(hr))
				return hr;
		}
		mStereoParams = mStereoParamsSRV;
		mStereoParamsRes = mStereoParamsBuf;
	return S_OK;
}

void HackerDeviceDirectMode::Create3DMigotoResources()
{
	LogInfo("HackerDeviceDirectMode::Create3DMigotoResources(%s@%p) called.\n", type_name(this), this);

	// XXX: Ignoring the return values for now because so do our callers.
	// If we want to change this, keep in mind that failures in
	// CreateStereoParamResources and SetGlobalNVSurfaceCreationMode should
	// be considdered non-fatal, as stereo could be disabled in the control
	// panel, or we could be on an AMD or Intel card.

	LockResourceCreationMode();

	CreateStereoParamResources();
	Create3DMigotoResourcesCommon();
	if (mIniResourceView)
	{
		mHackerIniResourceView = new HackerShaderResourceView(mIniResourceView, this, nullptr, nullptr, nullptr);
		mIniResourceView = mHackerIniResourceView;
		D3D11_TEXTURE1D_DESC desc;
		mIniTexture->GetDesc(&desc);
		desc.Usage = D3D11_USAGE_DEFAULT;
		desc.CPUAccessFlags = 0;
		desc.BindFlags = D3D11_BIND_UNORDERED_ACCESS;
		HRESULT hr = mOrigDevice1->CreateTexture1D(&desc, nullptr, &mIniTextureStaging);
		if (FAILED(hr))
			LogDebug("Failed to create mIniTextureStaging - %i \n", hr);
		else
			migotoResourceCount++;
		hr = mOrigDevice1->CreateUnorderedAccessView(mIniTextureStaging, nullptr, &mIniTextureStagingUAV);
		if (FAILED(hr))
			LogDebug("Failed to create mIniTextureStagingUAV - %i \n", hr);
		else
			migotoResourceCount++;
		D3D11_BUFFER_DESC bufDesc;
		bufDesc.ByteWidth = sizeof(iniParamUpdate) * G->iniParams.size();
		bufDesc.Usage = D3D11_USAGE_DYNAMIC;
		bufDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
		bufDesc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
		bufDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
		bufDesc.StructureByteStride = sizeof(iniParamUpdate);
		hr = mOrigDevice1->CreateBuffer(&bufDesc, nullptr, &mUpdateIniParamsDataBuf);
		if (FAILED(hr))
			LogDebug("Failed to create mUpdateIniParamsDataBuf - %i \n", hr);
		else
			migotoResourceCount++;

		/*D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
		srvDesc.Format = DXGI_FORMAT_UNKNOWN;
		srvDesc.ViewDimension = D3D11_SRV_DIMENSION_BUFFER;
		srvDesc.Buffer.ElementOffset = 0;
		srvDesc.Buffer.ElementWidth = G->iniParams.size();*/
		hr = mOrigDevice1->CreateShaderResourceView(mUpdateIniParamsDataBuf, nullptr, &mUpdateIniParamsDataBufSRV);
		if (FAILED(hr))
			LogDebug("Failed to create mUpdateIniParamsDataBufSRV - %i \n", hr);
		else
			migotoResourceCount++;
	}
	UnlockResourceCreationMode();

	optimise_command_lists(this);
}

void HackerDeviceDirectMode::UpdateAutoConvParams()
{
	//if (G->dm_min_convergence_absolute_override != -1.0f)
	//	G->dm_min_convergence = G->dm_min_convergence_absolute_override;
	//if (G->dm_max_convergence_soft_absolute_override != -1.0f)
	//	G->dm_max_convergence_soft = G->dm_max_convergence_soft_absolute_override;
	//if (G->dm_max_convergence_hard_absolute_override != -1.0f)
	//	G->dm_max_convergence_hard = G->dm_max_convergence_hard_absolute_override;
	//if (G->dm_slow_convergence_rate_absolute_override != -1.0f)
	//	G->dm_slow_convergence_rate = G->dm_slow_convergence_rate_absolute_override;
	//if (G->dm_slow_convergence_threshold_near_absolute_override != -1.0f)
	//	G->dm_slow_convergence_threshold_near = G->dm_slow_convergence_threshold_near_absolute_override;
	//if (G->dm_slow_convergence_threshold_far_absolute_override != -1.0f)
	//	G->dm_slow_convergence_threshold_far = G->dm_slow_convergence_threshold_far_absolute_override;
	//if (G->dm_instant_convergence_threshold_absolute_override != -1.0f)
	//	G->dm_instant_convergence_threshold = G->dm_instant_convergence_threshold_absolute_override;
	//if (G->dm_anti_judder_threshold_absolute_override != -1.0f)
	//	G->dm_anti_judder_threshold = G->dm_anti_judder_threshold_absolute_override;

	G->dm_actual_popout_bias = G->dm_popout_bias + ((G->osd_popout - G->osd_popout_base) * G->popout_ac_bias_step);

	auto_convergence_uav_gpu_update auto_convergence_uav_gpu_data;
	auto_convergence_uav_gpu_data.anti_judder_threshold = G->dm_anti_judder_threshold;
	auto_convergence_uav_gpu_data.instant_convergence_threshold = G->dm_instant_convergence_threshold;
	auto_convergence_uav_gpu_data.max_convergence_hard = G->dm_max_convergence_hard;
	auto_convergence_uav_gpu_data.max_convergence_soft = G->dm_max_convergence_soft;
	auto_convergence_uav_gpu_data.min_convergence = G->dm_min_convergence;
	auto_convergence_uav_gpu_data.popout_bias = G->dm_actual_popout_bias;
	auto_convergence_uav_gpu_data.slow_convergence_rate = G->dm_slow_convergence_rate;
	auto_convergence_uav_gpu_data.slow_convergence_threshold_far = G->dm_slow_convergence_threshold_far;
	auto_convergence_uav_gpu_data.slow_convergence_threshold_near = G->dm_slow_convergence_threshold_near;
	//	auto_convergence_uav_gpu_data.hud_depth_max_offset_in = G->dm_hud_depth_max_offset_in;

	auto_convergence_uav_gpu_data.anti_judder_threshold_absolute_override = G->dm_anti_judder_threshold_absolute_override;
	auto_convergence_uav_gpu_data.instant_convergence_threshold_absolute_override = G->dm_instant_convergence_threshold_absolute_override;
	auto_convergence_uav_gpu_data.max_convergence_hard_absolute_override = G->dm_max_convergence_hard_absolute_override;
	auto_convergence_uav_gpu_data.max_convergence_soft_absolute_override = G->dm_max_convergence_soft_absolute_override;
	auto_convergence_uav_gpu_data.min_convergence_absolute_override = G->dm_min_convergence_absolute_override;
	auto_convergence_uav_gpu_data.slow_convergence_rate_absolute_override = G->dm_slow_convergence_rate_absolute_override;
	auto_convergence_uav_gpu_data.slow_convergence_threshold_far_absolute_override = G->dm_slow_convergence_threshold_far_absolute_override;
	auto_convergence_uav_gpu_data.slow_convergence_threshold_near_absolute_override = G->dm_slow_convergence_threshold_near_absolute_override;

	auto_convergence_uav_gpu_data.auto_hud_offset_min = G->dm_auto_hud_offset_min;
	auto_convergence_uav_gpu_data.auto_hud_offset_max = G->dm_auto_hud_offset_max;
	auto_convergence_uav_gpu_data.auto_hud_offset_instant_threshold = G->dm_auto_hud_offset_instant_threshold;
	auto_convergence_uav_gpu_data.auto_hud_offset_slow_rate = G->dm_auto_hud_offset_slow_rate;
	auto_convergence_uav_gpu_data.auto_hud_offset_slow_threshold_near = G->dm_auto_hud_offset_slow_threshold_near;
	auto_convergence_uav_gpu_data.auto_hud_offset_slow_threshold_far = G->dm_auto_hud_offset_slow_threshold_far;
	auto_convergence_uav_gpu_data.current_hud_offset = hud_offset;
	auto_convergence_uav_gpu_data.new_auto_hud_offset = new_auto_hud_offset;

	D3D11_MAPPED_SUBRESOURCE mapped;
	mOrigContext1->Map(auto_convergence_uav_gpu_update_buf, 0, D3D11_MAP::D3D11_MAP_WRITE, 0, &mapped);
	memcpy(mapped.pData, &auto_convergence_uav_gpu_data, sizeof(auto_convergence_uav_gpu_update));
	mOrigContext1->Unmap(auto_convergence_uav_gpu_update_buf, 0);
	mOrigContext1->CopySubresourceRegion(auto_convergence_uav_gpu_buf, 0, 0, 0, 0, auto_convergence_uav_gpu_update_buf, 0, nullptr);

	G->dm_auto_conv_state_dirty = false;
}

// Save reference to corresponding HackerContext during CreateDevice, needed for GetImmediateContext.

void HackerDeviceDirectMode::SetHackerContext(HackerContextDirectMode *pHackerContext)
{
	HackerDevice::SetHackerContext(pHackerContext);
	mHackerContextDM = pHackerContext;
//	mContextProxy = pHackerContext->mContextProxy;
	//mDeviceProxy->SetHackerContext(pHackerContext);
	//mOrigContext1 = pHackerContext->mContextProxy;
}

void HackerDeviceDirectMode::SetHackerSwapChain(HackerSwapChainDirectMode* pHackerSwapChain)
{
	HackerDevice::SetHackerSwapChain(pHackerSwapChain);
	mHackerSwapChainDM = pHackerSwapChain;
}

HackerContextDirectMode* HackerDeviceDirectMode::GetHackerContext()
{
	LogDebug("HackerDeviceDirectMode::GetHackerContext returns %p\n", mHackerContextDM);
	return mHackerContextDM;
}

HackerSwapChainDirectMode* HackerDeviceDirectMode::GetHackerSwapChain()
{
	return mHackerSwapChainDM;
}

//void HackerDeviceDirectMode::SetHackerSwapChain(HackerSwapChain *pHackerSwapChain)
//{
//	mHackerSwapChain = pHackerSwapChain;
//}
//
//HackerSwapChain* HackerDeviceDirectMode::GetHackerSwapChain()
//{
//	return mHackerSwapChain;
//}

//ID3D11Device1* HackerDeviceDirectMode::GetPossiblyHookedOrigDevice1()
//{
//	return mDeviceProxy->GetPossiblyHookedOrigDevice1();
//}


// Returns the "real" DirectX object. Note that if hooking is enabled calls
// through this object will go back into 3DMigoto, which would then subject
// them to extra logging and any processing 3DMigoto applies, which may be
// undesirable in some cases. This used to cause a crash if a command list
// issued a draw call, since that would then trigger the command list and
// recurse until the stack ran out:
// Use this one when you specifically don't want calls through this object to
// ever go back into 3DMigoto. If hooking is disabled this is identical to the
// above, but when hooking this will be the trampoline object instead:
//ID3D11Device1* HackerDeviceDirectMode::GetPassThroughOrigDevice1()
//{
//	return mDeviceProxy->GetPassThroughOrigDevice1();
//}

//ID3D11DeviceContext1* HackerDeviceDirectMode::GetPossiblyHookedOrigContext1()
//{
//	return mHackerContextDM->mContextProxy->GetPossiblyHookedOrigContext1();
//}

//ID3D11DeviceContext1* HackerDeviceDirectMode::GetPassThroughOrigContext1()
//{
//	if (mHackerContextDM)
//		return mHackerContextDM->GetActualPassThroughOrigContext1();
//
//	return HackerDevice::GetPassThroughOrigContext1();
//}

//void HackerDeviceDirectMode::HookDevice()
//{
//	mDeviceProxy->HookDevice();
//}

//IUnknown* HackerDeviceDirectMode::GetIUnknown()
//{
//	return mUnknown;
//}
//
//void HackerDeviceDirectMode::HookDevice()
//{
//	// This will install hooks in the original device (if they have not
//	// already been installed from a prior device) which will call the
//	// equivalent function in this HackerDeviceDirectMode. It returns a trampoline
//	// interface which we use in place of GetPassThroughOrigDevice1() to call the real
//	// original device, thereby side stepping the problem that calling the
//	// old GetPassThroughOrigDevice1() would be hooked and call back into us endlessly:
//	mactual = hook_device(GetPassThroughOrigDevice1(), this);
//}





// -----------------------------------------------------------------------------------------------
// ToDo: I'd really rather not have these standalone utilities here, this file should
// ideally be only HackerDeviceDirectMode and it's methods.  Because of our spaghetti Globals+Utils,
// it gets too involved to move these out right now.

HRESULT HackerDeviceDirectMode::ReplaceShaderFromShaderFixesVertex(UINT64 hash, const void * pShaderBytecode, SIZE_T BytecodeLength, const void* pOrigShaderBytecode, SIZE_T origBytecodeLength, ID3D11ClassLinkage * pClassLinkage, ShaderOverride *pShaderOverride, ID3D11VertexShader *pOrigShader, std::vector<UINT> *pBound2DTextures, std::vector<UINT>* pBound2DTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV, int vPosReg, std::vector<UINT>* pOutputTargetRegs, int outputDepthReg, bool uniformTarget, bool uniformDepth, HackerVertexShader ** ppShaderWrapper, bool hlsl)
{
	HRESULT hr;
	ID3D11VertexShader *pRealShader = nullptr;
	std::wstring infoText = L"";
	LogDebug(" create vertex shader, size - %i \n", BytecodeLength);
	hr = GetPassThroughOrigDevice1()->CreateVertexShader(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);
	if (FAILED(hr)) {
		LogInfo("    error replacing shader.\n");
		return hr;
	}
	std::vector<UINT> boundSRVsOrig;
	std::vector<std::pair<UINT, UAVAccess>> boundUAVsOrig;
	std::vector<UINT>* pBoundSrvsOrig = pBound2DTexturesOrig;
	std::vector<std::pair<UINT, UAVAccess>>* pBoundUAVsOrig = pUAVsOrig;
	if (G->matrix_analyzer) {

		PosMatrixRelAddress posMatrixRelAddress;
		std::unordered_map<MatrixBinding, MatrixInfo> matrices;
		std::unordered_map<std::pair<uint32_t, uint32_t>, MatrixDef, pair_hash> matrixDefs;
		std::vector<uint32_t> cbPosRelAddressMatrices;
		//int matrixMulCount = 0;
		int maxReg = -1;
		bool containsRTArrayIndex = false;
		bool contains2DUAV = false;
		int vPosReg = -1;
		MatrixBinding posMatrix;
		MatrixInfo posMatrixInfo;
		bool posMatrixDP4 = false;
		bool posMatrixStandardPattern = false;
		bool posMatrixFound = false;

		int maxInputReg = -1;
		//std::vector<output_param> output_signature;

		bool vPosXYScaled = false;
		ShaderByteCode bytecodeOutHud;
		SIZE_T bytecodeSizeOutHud = 0;
		ID3D11VertexShader* hud_vertex_shader = nullptr;
		ID3DBlob* hudBytecode = nullptr;

		ShaderAnalyzer(pOrigShaderBytecode, origBytecodeLength, &matrices, &matrixDefs, &cbPosRelAddressMatrices, &posMatrixRelAddress, &vPosXYScaled, &posMatrix, &posMatrixInfo, &posMatrixDP4, &posMatrixStandardPattern, &posMatrixFound, &boundSRVsOrig, &boundUAVsOrig, &contains2DUAV, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex, &maxInputReg);
		pBoundSrvsOrig = &boundSRVsOrig;
		pBoundUAVsOrig = &boundUAVsOrig;
		//if (G->dm_hud_detection == 2 && matrices.size() < 5 && matrixDefs.size() < 5 && PatchD3D11ShaderDirectModeHud(pOrigShaderBytecode, origBytecodeLength, G->StereoParamsReg, &bytecodeOutHud, &bytecodeSizeOutHud, maxReg, G->DMPerContextReg, contains2DUAV, vPosReg, maxInputReg, &posMatrixRelAddress))
		if (G->dm_hud_detection == 2)// && matrices.size() < 5 && PatchD3D11ShaderDirectModeHud(pOrigShaderBytecode, origBytecodeLength, G->StereoParamsReg, &bytecodeOutHud, &bytecodeSizeOutHud, maxReg, G->DMPerContextReg, contains2DUAV, vPosReg, maxInputReg, &posMatrixRelAddress, G->raster_transform_every_ret))
		{
			hr = CreateHudVertexShader(hash, matrices, pOrigShaderBytecode, origBytecodeLength, maxReg, contains2DUAV, vPosReg, maxInputReg, posMatrixRelAddress, pClassLinkage, &hud_vertex_shader, &hudBytecode);
			//hr = GetPassThroughOrigDevice1()->CreateVertexShader(bytecodeOutHud.data(), bytecodeSizeOutHud, pClassLinkage, &hud_vertex_shader);
			//if (FAILED(hr)) {
			//	LogDebug(" failed to create patched shader hud - %i \n", hr);
			//	ID3DBlob* pBlobOrig;
			//	D3DCreateBlob(BytecodeLength, &pBlobOrig);
			//	std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
			//	wchar_t origFileName[MAX_PATH];
			//	swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigHud.txt", hash, L"vs");
			//	DMWritePatchFailure(pBlobOrig, origFileName);

			//	ID3DBlob* pHudBlob;
			//	D3DCreateBlob(bytecodeSizeOutHud, &pHudBlob);
			//	std::memcpy(pHudBlob->GetBufferPointer(), bytecodeOutHud.data(), pHudBlob->GetBufferSize());
			//	wchar_t fileName[MAX_PATH];
			//	swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_Hud.txt", hash, L"vs");
			//	DMWritePatchFailure(pHudBlob, fileName);
			//}
			//else {
			//	migotoResourceCount++;
			//	if (G->hunting)
			//	{
			//		D3DCreateBlob(bytecodeSizeOutHud, &hudBytecode);
			//		std::memcpy(hudBytecode->GetBufferPointer(), bytecodeOutHud.data(), hudBytecode->GetBufferSize());
			//	}
			//}
		}
		*ppShaderWrapper = new HackerVertexShader(this, pRealShader, pOrigShader, nullptr, hash, true, hlsl, pShaderOverride, &infoText, false, nullptr, nullptr, vPosReg, -1, 0, false, nullptr, nullptr, nullptr, &matrices, &matrixDefs, &cbPosRelAddressMatrices, &posMatrixRelAddress, &vPosXYScaled, &posMatrix, &posMatrixInfo, posMatrixDP4, posMatrixStandardPattern, posMatrixFound, maxInputReg, hud_vertex_shader, hudBytecode, pBound2DTextures, pBoundSrvsOrig, pUAVs, pBoundUAVsOrig, contains2DUAV);
	}else
		*ppShaderWrapper = new HackerVertexShader(this, pRealShader, pOrigShader, nullptr, hash, true, hlsl, pShaderOverride, &infoText, false, nullptr, nullptr, vPosReg, -1, 0, false, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false, false, false, -1, nullptr, nullptr, pBound2DTextures, pBound2DTextures, pUAVs, pUAVs, contains2DUAV);
	return hr;
}
HRESULT HackerDeviceDirectMode::ReplaceShaderFromShaderFixesPixel(UINT64 hash, const void * pShaderBytecode, SIZE_T BytecodeLength, const void* pOrigShaderBytecode, SIZE_T origBytecodeLength, ID3D11ClassLinkage * pClassLinkage, ShaderOverride * pShaderOverride, ID3D11PixelShader * pOrigShader, std::vector<UINT> *pBound2DTextures, std::vector<UINT>* pBound2DTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV, int vPosReg, std::vector<UINT>* pOutputTargetRegs, int outputDepthReg, bool uniformTarget, bool uniformDepth, HackerPixelShader ** ppShaderWrapper, bool hlsl)
{
	LogDebug(" create pixel shader \n");
	ID3D11PixelShader *pRealShader = nullptr;
	std::wstring infoText = L"";
	std::vector<UINT> boundSRVsOrig;
	std::vector<std::pair<UINT, UAVAccess>> boundUAVsOrig;
	std::vector<UINT>* pBoundSrvsOrig = pBound2DTexturesOrig;
	std::vector<std::pair<UINT, UAVAccess>>* pBoundUAVsOrig = pUAVsOrig;
	HRESULT hr = GetPassThroughOrigDevice1()->CreatePixelShader(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);
	if (FAILED(hr)) {
		LogInfo("    error replacing shader.\n");
		return hr;
	}
	if (G->dm_hud_detection == 2 && (!pBoundSrvsOrig || !pBoundUAVsOrig))
	{
		DMShaderReflection(pOrigShaderBytecode, origBytecodeLength, &boundSRVsOrig, &boundUAVsOrig, nullptr, G->StereoParamsReg, G->IniParamsReg);
		pBoundSrvsOrig = &boundSRVsOrig;
		pBoundUAVsOrig = &boundUAVsOrig;
	}
	*ppShaderWrapper = new HackerPixelShader(this, pRealShader, pOrigShader, hash, true, hlsl, pShaderOverride, &infoText, false, nullptr, nullptr, -1, pBound2DTextures, pBoundSrvsOrig, pUAVs, pBoundUAVsOrig, contains2DUAV, pOutputTargetRegs, outputDepthReg, uniformTarget, uniformDepth);
	
	return hr;
}
template <class ID3D11Shader, class ID3D11ShaderWrapper,
	HRESULT(__stdcall ID3D11Device::*OrigCreateShader)(THIS_
		__in const void *pShaderBytecode,
		__in SIZE_T BytecodeLength,
		__in_opt ID3D11ClassLinkage *pClassLinkage,
		__out_opt ID3D11Shader **ppShader)
>
static HRESULT ReplaceShaderFromShaderFixesTemplate(HackerDeviceDirectMode *pHackerDeviceDirectMode, UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength, const void* pOrigShaderBytecode, SIZE_T origBytecodeLength,
	ID3D11ClassLinkage *pClassLinkage, wchar_t *shaderType, ShaderOverride *pShaderOverride, ID3D11Shader * pOrigShader, std::vector<UINT> *pBound2DTextures, std::vector<UINT>* pBound2DTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV, int vPosReg, ID3D11ShaderWrapper **ppShaderWrapper, bool hlsl)
{
	HRESULT hr;
	ID3D11Shader *pRealShader = nullptr;
	std::wstring infoText = L"";
	std::vector<UINT> boundSRVsOrig;
	std::vector<std::pair<UINT, UAVAccess>> boundUAVsOrig;
	std::vector<UINT>* pBoundSrvsOrig = pBound2DTexturesOrig;
	std::vector<std::pair<UINT, UAVAccess>>* pBoundUAVsOrig = pUAVsOrig;
	hr = (pHackerDeviceDirectMode->GetPassThroughOrigDevice1()->*OrigCreateShader)(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);
	if (FAILED(hr)) {
		LogInfo("    error replacing shader.\n");
		return hr;
	}
	if (G->dm_hud_detection == 2 && (!pBoundSrvsOrig || !pBoundUAVsOrig))
	{
		DMShaderReflection(pOrigShaderBytecode, origBytecodeLength, &boundSRVsOrig, &boundUAVsOrig, nullptr, G->StereoParamsReg, G->IniParamsReg);
		pBoundSrvsOrig = &boundSRVsOrig;
		pBoundUAVsOrig = &boundUAVsOrig;
	}
	*ppShaderWrapper = new ID3D11ShaderWrapper(pHackerDeviceDirectMode, pRealShader, pOrigShader, nullptr, hash, true, hlsl, pShaderOverride, &infoText, false, nullptr, nullptr, vPosReg, -1, 0, false, nullptr, nullptr, pBound2DTextures, pBoundSrvsOrig, pUAVs, pBoundUAVsOrig, contains2DUAV);
	return hr;

}
HRESULT HackerDeviceDirectMode::ReplaceShaderFromShaderFixesDomain(UINT64 hash, const void * pShaderBytecode, SIZE_T BytecodeLength, const void* pOrigShaderBytecode, SIZE_T origBytecodeLength, ID3D11ClassLinkage * pClassLinkage, ShaderOverride * pShaderOverride, ID3D11DomainShader * pOrigShader, std::vector<UINT> *pBound2DTextures, std::vector<UINT>* pBound2DTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV, int vPosReg, std::vector<UINT>* pOutputTargetRegs, int outputDepthReg, bool uniformTarget, bool uniformDepth, HackerDomainShader ** ppShaderWrapper, bool hlsl)
{
	LogDebug(" create domain shader \n");
	return ReplaceShaderFromShaderFixesTemplate<ID3D11DomainShader, HackerDomainShader, &ID3D11Device::CreateDomainShader>(this, hash, pShaderBytecode, BytecodeLength, pOrigShaderBytecode, origBytecodeLength, pClassLinkage, L"ds", pShaderOverride, pOrigShader, pBound2DTextures, pBound2DTexturesOrig, pUAVs, pUAVsOrig, contains2DUAV, vPosReg, ppShaderWrapper, hlsl);
}
HRESULT HackerDeviceDirectMode::ReplaceShaderFromShaderFixesGeometry(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength, const void* pOrigShaderBytecode, SIZE_T origBytecodeLength,
	ID3D11ClassLinkage *pClassLinkage, ShaderOverride *pShaderOverride, ID3D11GeometryShader *pOrigShader, std::vector<UINT> *pBound2DTextures, std::vector<UINT>* pBound2DTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV, int vPosReg, std::vector<UINT>* pOutputTargetRegs, int outputDepthReg, bool uniformTarget, bool uniformDepth, HackerGeometryShader **ppShaderWrapper, bool hlsl)
{
	LogDebug(" create geometry shader \n");
	HRESULT hr;
	ID3D11GeometryShader *pRealShader = nullptr;
	std::wstring infoText = L"";
	std::vector<UINT> boundSRVsOrig;
	std::vector<std::pair<UINT, UAVAccess>> boundUAVsOrig;
	std::vector<UINT>* pBoundSrvsOrig = pBound2DTexturesOrig;
	std::vector<std::pair<UINT, UAVAccess>>* pBoundUAVsOrig = pUAVsOrig;
	hr = GetPassThroughOrigDevice1()->CreateGeometryShader(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);
	if (FAILED(hr)) {
		LogInfo("    error replacing shader.\n");
		return hr;
	}
	if (G->dm_hud_detection == 2 && (!pBoundSrvsOrig || !pBoundUAVsOrig))
	{
		DMShaderReflection(pOrigShaderBytecode, origBytecodeLength, &boundSRVsOrig, &boundUAVsOrig, nullptr, G->StereoParamsReg, G->IniParamsReg);
		pBoundSrvsOrig = &boundSRVsOrig;
		pBoundUAVsOrig = &boundUAVsOrig;
	}
	*ppShaderWrapper = new HackerGeometryShader(this, pRealShader, pOrigShader, hash, true, hlsl, pShaderOverride, &infoText, false, nullptr, nullptr, vPosReg, -1, 0, false, nullptr, 0, pBound2DTextures, pBoundSrvsOrig, pUAVs, pBoundUAVsOrig, contains2DUAV);
	return hr;
}
HRESULT HackerDeviceDirectMode::ReplaceShaderFromShaderFixesHull(UINT64 hash, const void * pShaderBytecode, SIZE_T BytecodeLength, const void* pOrigShaderBytecode, SIZE_T origBytecodeLength, ID3D11ClassLinkage * pClassLinkage, ShaderOverride * pShaderOverride, ID3D11HullShader * pOrigShader, std::vector<UINT> *pBound2DTextures, std::vector<UINT>* pBound2DTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV, int vPosReg, std::vector<UINT>* pOutputTargetRegs, int outputDepthReg, bool uniformTarget, bool uniformDepth, HackerHullShader ** ppShaderWrapper, bool hlsl)
{
	LogDebug(" create hull shader \n");
	ID3D11HullShader* pRealShader = nullptr;
	std::wstring infoText = L"";
	std::vector<UINT> boundSRVsOrig;
	std::vector<std::pair<UINT, UAVAccess>> boundUAVsOrig;
	std::vector<UINT>* pBoundSrvsOrig = pBound2DTexturesOrig;
	std::vector<std::pair<UINT, UAVAccess>>* pBoundUAVsOrig = pUAVsOrig;
	HRESULT hr = GetPassThroughOrigDevice1()->CreateHullShader(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);
	if (FAILED(hr)) {
		LogInfo("    error replacing shader.\n");
		return hr;
	}
	if (G->dm_hud_detection == 2 || (!pBoundSrvsOrig || !pBoundUAVsOrig))
	{
		DMShaderReflection(pOrigShaderBytecode, origBytecodeLength, &boundSRVsOrig, &boundUAVsOrig, nullptr, G->StereoParamsReg, G->IniParamsReg);
		pBoundSrvsOrig = &boundSRVsOrig;
		pBoundUAVsOrig = &boundUAVsOrig;
	}
	*ppShaderWrapper = new HackerHullShader(this, pRealShader, pOrigShader, hash, true, hlsl, pShaderOverride, &infoText, false, nullptr, nullptr, pBound2DTextures, pBoundSrvsOrig, pUAVs, pBoundUAVsOrig, contains2DUAV);

	return hr;
	//return ReplaceShaderFromShaderFixesTemplate<ID3D11HullShader, HackerHullShader, &ID3D11Device::CreateHullShader>(this, hash, pShaderBytecode, BytecodeLength, pClassLinkage, L"hs", pShaderOverride, pOrigShader, pMatrices, pPosMatrix, pPosMatrixInfo, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound, pBound2DTextures, pUAVs, contains2DUAV, pOutput_signature, pOutput_signature_hash, pDM_geometry_shaders, vPosReg, ppShaderWrapper);
}

HRESULT HackerDeviceDirectMode::ReplaceShaderFromShaderFixesCompute(UINT64 hash, const void * pShaderBytecode, SIZE_T BytecodeLength, const void* pOrigShaderBytecode, SIZE_T origBytecodeLength, ID3D11ClassLinkage * pClassLinkage, ShaderOverride * pShaderOverride, ID3D11ComputeShader * pOrigShader, std::vector<UINT> *pBound2DTextures, std::vector<UINT>* pBound2DTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV, int vPosReg, std::vector<UINT>* pOutputTargetRegs, int outputDepthReg, bool uniformTarget, bool uniformDepth, HackerComputeShader ** ppShaderWrapper, bool hlsl)
{
	LogDebug(" create compute shader \n");
	ID3D11ComputeShader *pRealShader = nullptr;
	std::wstring infoText = L"";
	HRESULT hr = GetPassThroughOrigDevice1()->CreateComputeShader(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);
	if (FAILED(hr)) {
		LogInfo("    error replacing shader.\n");
		return hr;
	}
	
	*ppShaderWrapper = new HackerComputeShader(this, pRealShader, pOrigShader, hash, true, hlsl, pShaderOverride, &infoText, pBound2DTextures, pBound2DTexturesOrig, pUAVs, pUAVsOrig, contains2DUAV);
	return hr;
}
template<class ID3D11Shader, HRESULT(HackerDeviceDirectMode::* CreateOriginalShader)(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11Shader** ppShader, std::vector<UINT>* boundResources, std::vector<std::pair<UINT, UAVAccess>>* uavs)>
ID3D11Shader* HackerDeviceDirectMode::KeepOriginalShader(UINT64 hash, ShaderOverride* pShaderOverride, const wchar_t* shaderType, const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, std::vector<UINT>** boundResources, std::vector<std::pair<UINT, UAVAccess>>** uavs)
{
	ID3D11Shader* originalShader = nullptr;
	HRESULT hr;

	if (!NeedOriginalShader(pShaderOverride)) {
		(*boundResources) = nullptr;
		(*uavs) = nullptr;
		return nullptr;
	}

	LogInfoW(L"    keeping original shader for filtering: %016llx-%ls\n", hash, shaderType);

	hr = (this->*CreateOriginalShader)(hash, pShaderBytecode, BytecodeLength, pClassLinkage, &originalShader, *boundResources, *uavs);
	if (SUCCEEDED(hr))
		migotoResourceCount++;
	return originalShader;
}
template<void(* Analysis)(
	UINT64 hash, const void* pOrigShaderBytecode, SIZE_T OrigBytecodeLength, wchar_t* shaderType, std::vector<UINT>* pBound2DTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool* pContains2DUAV, int* pVPosReg, int* pMaxOutputReg, bool* pContainsRTArrayIndex, std::vector<UINT>* pOutputTargetRegs, int* pOutputDepthReg, bool* pUniformTarget, bool* pUniformDepth)>
	bool HackerDeviceDirectMode::convert_shader_fix_dm(UINT64 hash,
		const void* pShaderBytecode, SIZE_T BytecodeLength, wchar_t* shaderType, string& shaderModel, FILETIME& ftWrite, wstring& headerLine, const char*& overrideShaderModel, ShaderByteCode& bytecodeOut, SIZE_T& bytecodeSizeOut, std::vector<UINT>* pBound2DTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool* pContains2DUAV, int* pVPosReg, int CBNumber, std::vector<UINT>* pOutputTargetRegs, int* pOutputDepthReg, bool* pUniformTarget, bool* pUniformDepth, Geo11GPShaderFixes *pShaderFixes, bool *hlsl)
{
	//bool patched = false;
	//bool hlsl = false;
	SIZE_T replaceShaderSize;
	char* replaceShader = nullptr;
	std::vector<byte> vec;
	if (pShaderFixes->GPShaderFixes)
	{
		replaceShader = HackerDeviceDirectMode::_ReplaceShaderFromShaderFixes(hash, shaderType,
			pShaderBytecode, BytecodeLength, replaceShaderSize,
			shaderModel, ftWrite, headerLine, overrideShaderModel, pShaderFixes, &vec, hlsl);
		if (!replaceShader && vec.size() > 0) {
			replaceShader = (char*)vec.data();
			replaceShaderSize = vec.size();
		}
	}
	else {
		replaceShader = HackerDevice::_ReplaceShaderFromShaderFixes(hash, shaderType,
			pShaderBytecode, BytecodeLength, replaceShaderSize,
			shaderModel, ftWrite, headerLine, overrideShaderModel, G->SHADER_PATH, G->SHADER_CACHE_PATH, hlsl);
	}
	if (replaceShader)
	{
		//int vPosReg = -1;
		int maxReg = -1;
		bool containsRTArrayIndex = false;
		(*Analysis)(hash, replaceShader, replaceShaderSize, shaderType, pBound2DTextures, pUAVs, pContains2DUAV, pVPosReg, &maxReg, &containsRTArrayIndex, pOutputTargetRegs, pOutputDepthReg, pUniformTarget, pUniformDepth);
		if (PatchD3D11ShaderReplacementDirectMode(replaceShader, replaceShaderSize, G->StereoParamsReg, &bytecodeOut, &bytecodeSizeOut, shaderType, *pVPosReg >= 0 && !containsRTArrayIndex ? maxReg : -1, G->DMPerContextReg, *pVPosReg >= 0, CBNumber, G->dm_max_transform, *pContains2DUAV, *pVPosReg, G->raster_transform_every_ret))
		{
			if (!pShaderFixes->GPShaderFixes)
				delete replaceShader;
			_writeToShaderFixes(hash, &bytecodeOut, bytecodeSizeOut, shaderType, L"// AUTOMATICALLY CONVERTED FROM SHADER FIXES ", &ftWrite, pShaderFixes, *hlsl);
			return true;
		}
		if (!pShaderFixes->GPShaderFixes)
			delete replaceShader;
	}
	return false;
}
HRESULT HackerDeviceDirectMode::CreateNearestWResources(D3D11_SUBRESOURCE_DATA InitData)
{
	nearest_w_uav_cpu params;
	params.depth_buffer_func = D3D11_COMPARISON_LESS;
	params.convergence = G->dm_actual_convergence;
	params.final_separation = G->dm_final_separation;
	params.raw_separation = G->dm_actual_separation * 0.01f;
	params.prev_final_separation = G->dm_prev_final_separation;
	params.prev_convergence = G->dm_prev_convergence;
	params.time = ((float)(GetTickCount() - G->ticks_at_launch) / 1000.0f);
	D3D11_BUFFER_DESC nearest_w_params_desc;
	nearest_w_params_desc.ByteWidth = 32;
	nearest_w_params_desc.Usage = D3D11_USAGE_DYNAMIC;
	nearest_w_params_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	nearest_w_params_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	nearest_w_params_desc.MiscFlags = 0;
	nearest_w_params_desc.StructureByteStride = 0;

	InitData.pSysMem = &params;

	HRESULT hr = GetPassThroughOrigDevice1()->CreateBuffer(&nearest_w_params_desc, &InitData,
		&nearest_w_uav_buf);
	if (FAILED(hr))
	{
		LogInfo("    nearest_w_uav_buf call failed with result = %x.\n", hr);
		return hr;
	}
	migotoResourceCount++;

	D3D11_BUFFER_DESC nearest_w_staging_desc = {};
	nearest_w_staging_desc.BindFlags = 0;
	nearest_w_staging_desc.ByteWidth = sizeof(float);
	nearest_w_staging_desc.MiscFlags = 0;
	nearest_w_staging_desc.StructureByteStride = sizeof(float);
	nearest_w_staging_desc.Usage = D3D11_USAGE_STAGING;
	nearest_w_staging_desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;

	float nearest_w = G->dm_actual_convergence;
	InitData.pSysMem = &nearest_w;

	hr = GetPassThroughOrigDevice1()->CreateBuffer(&nearest_w_staging_desc, &InitData,
		&nearest_w_uav_staging_buf);
	if (FAILED(hr))
	{
		LogInfo("    nearest_w_uav_staging_buf call failed with result = %x.\n", hr);
		return hr;
	}
	migotoResourceCount++;
}
HRESULT HackerDeviceDirectMode::CreateDepthInfoResources(D3D11_SUBRESOURCE_DATA InitData)
{
	D3D11_BUFFER_DESC depth_info_desc = {};
	depth_info_desc.BindFlags = D3D11_BIND_RENDER_TARGET;
	depth_info_desc.ByteWidth = sizeof(depth_info_output);
	depth_info_desc.MiscFlags = 0;
	depth_info_desc.StructureByteStride = sizeof(depth_info_output);
	depth_info_desc.Usage = D3D11_USAGE_DEFAULT;
	depth_info_desc.CPUAccessFlags = 0;

	depth_info_output depth_output;
	depth_output.nearest_w = G->dm_actual_convergence;
	depth_output.scale = 1.0f;
	depth_output.z = -1.0f;
	depth_output.near_dist = std::numeric_limits<float>::quiet_NaN();

	InitData.pSysMem = &depth_output;
	HRESULT hr = GetPassThroughOrigDevice1()->CreateBuffer(&depth_info_desc, &InitData,
		&auto_convergence_buf);
	if (FAILED(hr))
	{
		LogInfo("    auto_convergence_buf call failed with result = %x.\n", hr);
		return hr;
	}
	migotoResourceCount++;

	D3D11_BUFFER_DESC depth_info_staging_desc = {};
	depth_info_staging_desc.BindFlags = 0;
	depth_info_staging_desc.ByteWidth = sizeof(depth_info_output);
	depth_info_staging_desc.MiscFlags = 0;
	depth_info_staging_desc.StructureByteStride = sizeof(depth_info_output);
	depth_info_staging_desc.Usage = D3D11_USAGE_STAGING;
	depth_info_staging_desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;

	hr = GetPassThroughOrigDevice1()->CreateBuffer(&depth_info_staging_desc, &InitData,
		&auto_convergence_staging_buf);
	if (FAILED(hr))
	{
		LogInfo("    auto_convergence_staging_buf call failed with result = %x.\n", hr);
		return hr;
	}
	migotoResourceCount++;

	D3D11_RENDER_TARGET_VIEW_DESC rtv_auto_conv_desc;
	rtv_auto_conv_desc.ViewDimension = D3D11_RTV_DIMENSION_BUFFER;
	rtv_auto_conv_desc.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
	rtv_auto_conv_desc.Buffer.FirstElement = 0;
	rtv_auto_conv_desc.Buffer.ElementOffset = 0;
	rtv_auto_conv_desc.Buffer.NumElements = 1;
	rtv_auto_conv_desc.Buffer.ElementWidth = 1;

	hr = GetPassThroughOrigDevice1()->CreateRenderTargetView(auto_convergence_buf, &rtv_auto_conv_desc,
		&auto_convergence_rtv);
	if (FAILED(hr))
	{
		LogInfo("    auto_convergence_rtv call failed with result = %x.\n", hr);
		return hr;
	}
	migotoResourceCount++;

	depth_info_params params;
	params.depth_buffer_func = D3D11_COMPARISON_LESS;
	D3D11_BUFFER_DESC depth_info_params_desc;
	depth_info_params_desc.ByteWidth = 16;
	depth_info_params_desc.Usage = D3D11_USAGE_DYNAMIC;
	depth_info_params_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	depth_info_params_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	depth_info_params_desc.MiscFlags = 0;
	depth_info_params_desc.StructureByteStride = 0;

	InitData.pSysMem = &params;

	hr = GetPassThroughOrigDevice1()->CreateBuffer(&depth_info_params_desc, &InitData,
		&depth_info_params_buf);
	if (FAILED(hr))
	{
		LogInfo("    depth_info_params_buf call failed with result = %x.\n", hr);
		return hr;
	}
	migotoResourceCount++;

	D3D11_BUFFER_DESC update_staging_desc = {};
	update_staging_desc.BindFlags = 0;
	update_staging_desc.ByteWidth = sizeof(stereoParams) * 4;
	update_staging_desc.MiscFlags = 0;
	update_staging_desc.StructureByteStride = 0;
	update_staging_desc.Usage = D3D11_USAGE_STAGING;
	update_staging_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

	hr = GetPassThroughOrigDevice1()->CreateBuffer(&update_staging_desc, nullptr,
		&buffers_staging);
	if (FAILED(hr))
	{
		LogInfo("    left_staging call failed with result = %x.\n", hr);
		return hr;

	}
	migotoResourceCount++;
}
void HackerDeviceDirectMode::PossibleDepthBuffer(HackerTexture2D* pHackerTex)
{
		if (IsPossibleDepthBuffer(pHackerTex))
		{
			pHackerTex->possibleDepthBuffer = true;
			EnterCriticalSectionPretty(&csDepthSources);
			depth_sources.emplace_back(pHackerTex);
			LeaveCriticalSection(&csDepthSources);
		}
}
char* HackerDeviceDirectMode::_ReplaceShaderFromShaderFixesDM(UINT64 hash, const wchar_t* shaderType, const void* pShaderBytecode, SIZE_T BytecodeLength, SIZE_T& pCodeSize, string& foundShaderModel, FILETIME& timeStamp, wstring& headerLine, const char* overrideShaderModel, Geo11GPShaderFixes* pShaderFixes, std::vector<byte>* pVec, bool* pHLSL)
{
	foundShaderModel = "";
	timeStamp = { 0 };

	char* pCode = 0;
	const Geo11::ShaderFix *pShaderFix = pShaderFixes->GPShaderFixesDM->LookupByKey(hash);
	if (pShaderFix)
	{
		if (pShaderFix->bin())
		{
			pCode = (char*)pShaderFix->bin()->data();
			pCodeSize = pShaderFix->bin()->size();
			foundShaderModel = "bin";
			if (pHLSL)
				*pHLSL = true;
			return pCode;
		}
		/*else if (pShaderFix->asm_bin())
		{
			pCode = (char*)pShaderFix->asm_bin()->data();
			pCodeSize = pShaderFix->asm_bin()->size();
			foundShaderModel = "bin";
			if (pHLSL)
				*pHLSL = false;
			return pCode;
		}*/
		else if (pShaderFix->hlsl_txt())
		{
			GPHlslTxt(hash, shaderType, pShaderBytecode, BytecodeLength, pCodeSize, headerLine, overrideShaderModel, pShaderFix->hlsl_txt()->data(), pShaderFix->hlsl_txt()->size(), pVec);
		}
		else if (pShaderFix->asm_txt())
		{
			GPAsmTxt(hash, shaderType, pShaderBytecode, BytecodeLength, pCodeSize, headerLine, overrideShaderModel, pShaderFix->asm_txt()->data(), pShaderFix->asm_txt()->size(), pVec);
		}
	}
	if (pShaderFixes->GPShaderFixesDMLocal)
	{
		const Geo11Local::ShaderFix* pShaderFix = pShaderFixes->GPShaderFixesDMLocal->LookupByKey(hash);
		if (pShaderFix)
		{
			if (pShaderFix->bin())
			{
				pCode = (char*)pShaderFix->bin()->data();
				pCodeSize = pShaderFix->bin()->size();
				foundShaderModel = "bin";
				if (pHLSL)
					*pHLSL = true;
				return pCode;
			}
			/*else if (pShaderFix->asm_bin())
			{
				pCode = (char*)pShaderFix->asm_bin()->data();
				pCodeSize = pShaderFix->asm_bin()->size();
				foundShaderModel = "bin";
				if (pHLSL)
					*pHLSL = false;
				return pCode;
			}*/

		}
	}
	if (pShaderFixes->GPShaderFixesDMNew)
	{
		EnterCriticalSection(&pShaderFixes->GPShaderFixesDMNewCS);
		auto it = pShaderFixes->GPShaderFixesDMNew->find(hash);
		if (it != pShaderFixes->GPShaderFixesDMNew->end())
		{
			//if (it->second.hlsl_bin.size() > 0)
			//{
			//	replaceShader = new char[it->second.hlsl_bin.size()];
			//	memcpy_s(replaceShader, (char*)it->second.hlsl_bin.data());
			//	replaceShaderSize = it->second.hlsl_bin.size();
			//	shaderModel = "bin";
			//}
			//else 
			if (it->second.bin.size() > 0)
			{
				(*pVec) = std::vector<byte>((byte*)it->second.bin.data(), (byte*)it->second.bin.data() + it->second.bin.size());
				foundShaderModel = "bin";
			}
		}
		LeaveCriticalSection(&pShaderFixes->GPShaderFixesDMNewCS);
	}
	return pCode;
}
char* HackerDeviceDirectMode::_ReplaceShaderFromShaderFixes(UINT64 hash, const wchar_t* shaderType, const void* pShaderBytecode, SIZE_T BytecodeLength, SIZE_T& pCodeSize, string& foundShaderModel, FILETIME& timeStamp, wstring& headerLine, const char* overrideShaderModel, Geo11GPShaderFixes* pShaderFixes, std::vector<byte> *pVec, bool* pHLSL)
{
	foundShaderModel = "";
	timeStamp = { 0 };

	char* pCode = 0;
	const Geo11::ShaderFix* pShaderFix = pShaderFixes->GPShaderFixes->LookupByKey(hash);
	if (pShaderFix)
	{
		if (pShaderFix->bin())
		{
			pCode = (char*)pShaderFix->bin()->data();
			pCodeSize = pShaderFix->bin()->size();
			foundShaderModel = "bin";
			if (pHLSL)
				*pHLSL = true;
			return pCode;
		}
		/*else if (pShaderFix->asm_bin())
		{
			pCode = (char*)pShaderFix->asm_bin()->data();
			pCodeSize = pShaderFix->asm_bin()->size();
			foundShaderModel = "bin";
			if (pHLSL)
				*pHLSL = false;
			return pCode;
		}*/
		else if (pShaderFix->hlsl_txt())
		{
			if (!G->encrypt_entire_gp_file) {
				std::vector<uint8_t> decrypted = EncryptDecryptGP(pShaderFix->hlsl_txt()->data(), pShaderFix->hlsl_txt()->size());
				GPHlslTxt(hash, shaderType, pShaderBytecode, BytecodeLength, pCodeSize, headerLine, overrideShaderModel, decrypted.data(), decrypted.size(), pVec);
			}
			else
				GPHlslTxt(hash, shaderType, pShaderBytecode, BytecodeLength, pCodeSize, headerLine, overrideShaderModel, pShaderFix->hlsl_txt()->data(), pShaderFix->hlsl_txt()->size(), pVec);
			
		}
		else if (pShaderFix->asm_txt())
		{
			if (!G->encrypt_entire_gp_file) {
				std::vector<uint8_t> decrypted = EncryptDecryptGP(pShaderFix->asm_txt()->data(), pShaderFix->asm_txt()->size());
				GPAsmTxt(hash, shaderType, pShaderBytecode, BytecodeLength, pCodeSize, headerLine, overrideShaderModel, decrypted.data(), decrypted.size(), pVec);
			}else
				GPAsmTxt(hash, shaderType, pShaderBytecode, BytecodeLength, pCodeSize, headerLine, overrideShaderModel, pShaderFix->asm_txt()->data(), pShaderFix->asm_txt()->size(), pVec);
		}
	}
	return pCode;
}
bool HackerDeviceDirectMode::GPHlslTxt(UINT64 hash, const wchar_t* shaderType, const void* pShaderBytecode,
	SIZE_T BytecodeLength, SIZE_T& pCodeSize, wstring& headerLine, const char* overrideShaderModel, const uint8_t* pData, SIZE_T dataSize, std::vector<byte>* pVec)
{
	/*wchar_t path[MAX_PATH];
			HANDLE f;*/
	pCodeSize = 0;
	string shaderModel;
	char path[MAX_PATH];
	sprintf_s(path, MAX_PATH, "%016llx-%s_replace.txt", hash, shaderType);
	shaderModel = GetShaderModel(pShaderBytecode, BytecodeLength);
	if (shaderModel.empty())
	{
		LogInfo("    disassembly of original shader failed.\n");
		return false;
	}
	else
	{
		// Any HLSL compiled shaders are reloading candidates, if moved to ShaderFixes
		//pShaderModel = shaderModel;
		//pTimeStamp = ftWrite;
		std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>> utf8_to_utf16;
		headerLine = utf8_to_utf16.from_bytes((char*)pData, strchr((char*)pData, '\n'));

		// Way too many obscure interractions in this function, using another
		// temporary variable to not modify anything already here and reduce
		// the risk of breaking it in some subtle way:
		const char* tmpShaderModel;
		char apath[MAX_PATH];

		if (overrideShaderModel)
			tmpShaderModel = overrideShaderModel;
		else
			tmpShaderModel = shaderModel.c_str();

		// Compile replacement.
		LogInfo("    compiling replacement HLSL code with shader model %s\n", tmpShaderModel);

		// TODO: Add #defines for StereoParams and IniParams

		ID3DBlob* errorMsgs; // FIXME: This can leak
		ID3DBlob* compiledOutput = 0;
		// Pass the real filename and use the standard include handler so that
		// #include will work with a relative path from the shader itself.
		// Later we could add a custom include handler to track dependencies so
		// that we can make reloading work better when using includes:
		//wcstombs(apath, path, MAX_PATH);
		Geo11GameProfileIncludeHandler include_handler(path);
		HRESULT ret = D3DCompile(pData, dataSize, path, 0,
			G->recursive_include == -1 ? D3D_COMPILE_STANDARD_FILE_INCLUDE : &include_handler,
			"main", tmpShaderModel, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &compiledOutput, &errorMsgs);
		bool _ret = false;
		if (compiledOutput)
		{
			pCodeSize = compiledOutput->GetBufferSize();
			*(pVec) = std::vector<byte>(pCodeSize);
			memcpy(pVec->data(), compiledOutput->GetBufferPointer(), compiledOutput->GetBufferSize());
			compiledOutput->Release(); compiledOutput = 0;
			_ret = true;
		}

		LogInfo("    compile result of replacement HLSL shader: %x\n", ret);

		if (LogFile && errorMsgs)
		{
			LPVOID errMsg = errorMsgs->GetBufferPointer();
			SIZE_T errSize = errorMsgs->GetBufferSize();
			LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
			fwrite(errMsg, 1, errSize - 1, LogFile);
			LogInfo("---------------------------------------------- END ----------------------------------------------\n");
			errorMsgs->Release();
		}

		return _ret;
	}
}
bool HackerDeviceDirectMode::GPAsmTxt(UINT64 hash, const wchar_t* shaderType, const void* pShaderBytecode, SIZE_T BytecodeLength, SIZE_T& pCodeSize, wstring& headerLine, const char* overrideShaderModel, const uint8_t* pData, SIZE_T dataSize, std::vector<byte>* pVec)
{
	pCodeSize = 0;
	string shaderModel;
	char path[MAX_PATH];
	sprintf_s(path, MAX_PATH, "%016llx-%s.txt", hash, shaderType);

	if (shaderModel.empty())
	{
		LogInfo("    disassembly of original shader failed.\n");
		return false;
	}
	else
	{
		// Any ASM shaders are reloading candidates, if moved to ShaderFixes
		std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>> utf8_to_utf16;
		headerLine = utf8_to_utf16.from_bytes((char*)pData, strchr((char*)pData, '\n'));

		memcpy(pVec->data(), pShaderBytecode, BytecodeLength);

		vector<char> asmTextBytes = vector<char>((char*)pData, (char*)pData + dataSize);

		// Re-assemble the ASM text back to binary
		try
		{
			vector<AssemblerParseError> parse_errors;
			(*pVec) = AssembleFluganWithOptionalSignatureParsing(&asmTextBytes, G->assemble_signature_comments, pVec, &parse_errors);
			pCodeSize = pVec->size();
			return true;
		}
		catch (const exception& e)
		{
			LogOverlay(LOG_WARNING, "Error assembling %S: %s\n",
				path, e.what());

			return false;
		}
	}
}
void _writeToShaderFixes(UINT64 hash, ShaderByteCode* pBytecode, SIZE_T bytecodeSize, const wchar_t* shaderType, std::wstring tagline, FILETIME* pFtWrite, bool hlsl)
{
	string asmText, hlslText, errText;
	if (hlsl)
	{
		asmText = BinaryToAsmText((char*)pBytecode->data(), bytecodeSize, false);
		if (asmText.empty())
			return;
		hlslText = Decompile(pBytecode->data(), &asmText, true);
		if (G->patch_cb_offsets)
		{
			asmText = BinaryToAsmText((char*)pBytecode->data(), bytecodeSize, true);
			if (asmText.empty())
				return;
		}
	}
	else {
		asmText = BinaryToAsmText((char*)pBytecode->data(), bytecodeSize, G->patch_cb_offsets);
		if (asmText.empty())
			return;
	}
	wchar_t fileName[MAX_PATH];
	wchar_t fullName[MAX_PATH];
	swprintf_s(fileName, MAX_PATH, L"%016llx-%ls.txt", hash, shaderType);
	swprintf_s(fullName, MAX_PATH, L"%ls\\%ls", G->SHADER_PATH_DM, fileName);
	if (!WriteASM(&asmText, &hlslText, &errText, fullName, &tagline, pFtWrite))
		return;
	if (G->CACHE_SHADERS)
	{
		wchar_t path[MAX_PATH];
		// Write reassembled binary output as a cached shader.
		FILE* fw;
		swprintf_s(path, MAX_PATH, L"%ls\\%016llx-%ls.bin", G->SHADER_PATH_DM, hash, shaderType);
		wfopen_ensuring_access(&fw, path, L"wb");
		if (fw)
		{
			LogInfoW(L"    storing reassembled binary to %s\n", path);
			fwrite((char*)pBytecode->data(), 1, bytecodeSize, fw);
			fclose(fw);
			if (pFtWrite)
			{
				// Set the last modified timestamp on the cached shader to match the
			// .txt file it is created from, so we can later check its validity:
				set_file_last_write_time(path, pFtWrite);
			}
		}
		else
		{
			LogInfoW(L"    error storing reassembled binary to %s\n", path);
		}
	}
}
void _writeToShaderFixes(UINT64 hash, ShaderByteCode *pBytecode, SIZE_T bytecodeSize, const wchar_t* shaderType, std::wstring tagline, FILETIME *pFtWrite, Geo11GPShaderFixes* pShaderFixes, bool hlsl)
{
	if (pShaderFixes->GPShaderFixesDMNew)
	{
		EnterCriticalSection(&pShaderFixes->GPShaderFixesDMNewCS);
		G->GP.GPShaderFixesDMDirty.store(true);
		(*pShaderFixes->GPShaderFixesDMNew)[hash].bin = std::vector<uint8_t>((uint8_t*)pBytecode->data(), (uint8_t*)pBytecode->data() + bytecodeSize);
		LeaveCriticalSection(&pShaderFixes->GPShaderFixesDMNewCS);
		return;
	}
	string asmText, hlslText, errText;
	if (hlsl)
	{
		asmText = BinaryToAsmText((char*)pBytecode->data(), bytecodeSize, false);
		if (asmText.empty())
			return;
		hlslText = Decompile(pBytecode->data(), &asmText, true);
		if (G->patch_cb_offsets)
		{
			asmText = BinaryToAsmText((char*)pBytecode->data(), bytecodeSize, true);
			if (asmText.empty())
				return;
		}
	}
	else {
		asmText = BinaryToAsmText((char*)pBytecode->data(), bytecodeSize, G->patch_cb_offsets);
		if (asmText.empty())
			return;
	}
	wchar_t fileName[MAX_PATH];
	wchar_t fullName[MAX_PATH];
	swprintf_s(fileName, MAX_PATH, L"%016llx-%ls.txt", hash, shaderType);
	swprintf_s(fullName, MAX_PATH, L"%ls\\%ls", G->SHADER_PATH_DM, fileName);
	if (!WriteASM(&asmText, &hlslText, &errText, fullName, &tagline, pFtWrite))
		return;
	if (G->CACHE_SHADERS)
	{
		wchar_t path[MAX_PATH];
		// Write reassembled binary output as a cached shader.
		FILE* fw;
		wcscpy_s(path, fullName);
		wcsrchr(path, L'.')[1] = 0;
		wcscat(path, L"bin");
		//swprintf_s(path, MAX_PATH, L"%ls\\%016llx-%ls.bin", G->SHADER_PATH_DM, hash, shaderType);
		wfopen_ensuring_access(&fw, path, L"wb");
		if (fw)
		{
			LogInfoW(L"    storing reassembled binary to %s\n", path);
			fwrite((char*)pBytecode->data(), 1, bytecodeSize, fw);
			fclose(fw);
			if (pFtWrite)
			{
				// Set the last modified timestamp on the cached shader to match the
			// .txt file it is created from, so we can later check its validity:
				set_file_last_write_time(path, pFtWrite);
			}
		}
		else
		{
			LogInfoW(L"    error storing reassembled binary to %s\n", path);
		}
	}
}
void HackerDeviceDirectMode::writeToShaderFixes(const wchar_t* file, ShaderByteCode* pBytecode, SIZE_T bytecodeSize, const wchar_t* shaderType, FILETIME* pFileTime, bool hlsl)
{
	string asmText, hlslText, errText;
	if (G->GP.GPShaderFixesDMDirNew)
	{
		wchar_t fileName[MAX_PATH];
		swprintf_s(fileName, MAX_PATH, L"%ls\\%ls-%ls.bin", G->SHADERFIXESDM_SUFFIX, file, shaderType);
		char _fileName[MAX_PATH];
		wcstombs(_fileName, fileName, MAX_PATH);
		EnterCriticalSection(&G->GP.GPShaderFixesDMDirNewCS);
		G->GP.GPShaderFixesDMDirty.store(true);
		(*G->GP.GPShaderFixesDMDirNew)[_fileName] = std::vector<uint8_t>((uint8_t*)pBytecode->data(), (uint8_t*)pBytecode->data() + bytecodeSize);
		LeaveCriticalSection(&G->GP.GPShaderFixesDMDirNewCS);
		return;
	}
	wchar_t fileName[MAX_PATH];
	wchar_t fullName[MAX_PATH];
	swprintf_s(fileName, MAX_PATH, L"%ls-%ls.txt", file, shaderType);
	swprintf_s(fullName, MAX_PATH, L"%ls\\%ls", G->SHADER_PATH_DM, fileName);
	if (hlsl)
	{
		asmText = BinaryToAsmText((char*)pBytecode->data(), bytecodeSize, false);
		if (asmText.empty())
			return;
		hlslText = Decompile(pBytecode->data(), &asmText, true);

		if (G->patch_cb_offsets)
		{
			asmText = BinaryToAsmText((char*)pBytecode->data(), bytecodeSize, true);
			if (asmText.empty())
				return;
		}
	}
	else
	{
		asmText = BinaryToAsmText((char*)pBytecode->data(), bytecodeSize, G->patch_cb_offsets);
		if (asmText.empty())
			return;
	}

	if (!WriteASM(&asmText, &hlslText, &errText, fullName, nullptr, pFileTime))
		return;
	if (G->CACHE_SHADERS)
	{
		wchar_t path[MAX_PATH];
		// Write reassembled binary output as a cached shader.
		FILE* fw;
		swprintf_s(path, MAX_PATH, L"%ls\\%ls-%ls.bin", G->SHADER_PATH_DM, file, shaderType);
		wfopen_ensuring_access(&fw, path, L"wb");
		if (fw)
		{
			LogInfoW(L"    storing reassembled binary to %s\n", path);
			fwrite((char*)pBytecode->data(), 1, bytecodeSize, fw);
			fclose(fw);
			if (pFileTime)
			{
				// Set the last modified timestamp on the cached shader to match the
			// .txt file it is created from, so we can later check its validity:
				set_file_last_write_time(path, pFileTime);
			}
		}
		else
		{
			LogInfoW(L"    error storing reassembled binary to %s\n", path);
		}
	}
}
void dm_shader_replacement_analysis(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, wchar_t* shaderType, std::vector<UINT>* pBound2DTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool* pContains2DUAV, int* pVPosReg, int* pMaxOutputReg, bool* pContainsRTArrayIndex, std::vector<UINT>* pOutputTargetRegs, int* pOutputDepthReg, bool* pUniformTarget, bool* pUniformDepth)
{
	DMShaderReflection(pShaderBytecode, BytecodeLength, pBound2DTextures, pUAVs, pContains2DUAV, G->StereoParamsReg, G->IniParamsReg);
	//if (pUAVsReadWrite->size() > 0)
		//ParseD3D11Shader(pShaderBytecode, BytecodeLength, shaderType, pUAVsRead, pUAVsWrite, pUAVsReadWrite);
}
void dm_shader_replacement_analysis_vertex(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, wchar_t* shaderType, std::vector<UINT>* pBound2DTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool* pContains2DUAV, int* pVPosReg, int* pMaxOutputReg, bool* pContainsRTArrayIndex, std::vector<UINT>* pOutputTargetRegs, int* pOutputDepthReg, bool* pUniformTarget, bool* pUniformDepth)
{
	//if (G->matrix_analyzer)
	//	ShaderAnalyzer(pShaderBytecode, BytecodeLength, pMatrices, pMatrixDefs, pCBsPossibleMatricesRelAddress, nullptr, nullptr, pMatrixMulCount, pPosMatrix, pPosMatrixInfo, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound, pBound2DTextures, pUAVs, pContains2DUAV, nullptr, pVPosReg, nullptr, pMaxOutputReg, pContainsRTArrayIndex);
	//else
		DMShaderReflection(pShaderBytecode, BytecodeLength, pBound2DTextures, pUAVs, pContains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, pVPosReg, nullptr, pMaxOutputReg, pContainsRTArrayIndex);
}
void dm_shader_replacement_analysis_pixel(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, wchar_t* shaderType, std::vector<UINT>* pBound2DTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool* pContains2DUAV, int* pVPosReg, int* pMaxOutputReg, bool* pContainsRTArrayIndex, std::vector<UINT>* pOutputTargetRegs, int* pOutputDepthReg, bool* pUniformTarget, bool* pUniformDepth)
{
	DMShaderReflection(pShaderBytecode, BytecodeLength, pBound2DTextures, pUAVs, pContains2DUAV, G->StereoParamsReg, G->IniParamsReg, pOutputTargetRegs, pOutputDepthReg, pUniformTarget, pUniformDepth);
}
void dm_shader_replacement_analysis_rasterizer(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, wchar_t* shaderType, std::vector<UINT>* pBound2DTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool* pContains2DUAV, int* pVPosReg, int* pMaxOutputReg, bool* pContainsRTArrayIndex, std::vector<UINT>* pOutputTargetRegs, int* pOutputDepthReg, bool* pUniformTarget, bool* pUniformDepth)
{
	DMShaderReflection(pShaderBytecode, BytecodeLength, pBound2DTextures, pUAVs, pContains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, pVPosReg, nullptr, pMaxOutputReg, pContainsRTArrayIndex);
}
void dm_shader_replacement_analysis_geometry(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, wchar_t* shaderType, std::vector<UINT>* pBound2DTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool* pContains2DUAV, int* pVPosReg, int* pMaxOutputReg, bool* pContainsRTArrayIndex, std::vector<UINT>* pOutputTargetRegs, int* pOutputDepthReg, bool* pUniformTarget, bool* pUniformDepth)
{
	//	if (G->dm_patch_geometry_shaders)
	DMShaderReflection(pShaderBytecode, BytecodeLength, pBound2DTextures, pUAVs, pContains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, pVPosReg, nullptr, pMaxOutputReg, pContainsRTArrayIndex);
	//else
		//DMShaderReflection(pShaderBytecode, BytecodeLength, pBound2DTextures, pUAVs);
}
template <class ID3D11Shader, class ID3D11ShaderWrapper,
	HRESULT(__stdcall ID3D11Device::* OrigCreateShader)(THIS_
		__in const void* pShaderBytecode,
		__in SIZE_T BytecodeLength,
		__in_opt ID3D11ClassLinkage* pClassLinkage,
		__out_opt ID3D11Shader** ppShader),
	void(* Analysis)(
		UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, wchar_t* shaderType, std::vector<UINT>* pBound2DTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool* pContains2DUAV, int* pVPosReg, int* pMaxOutputReg, bool* pContainsRTArrayIndex, std::vector<UINT>* pOutputTargetRegs, int* pOutputDepthReg, bool* pUniformTarget, bool* pUniformDepth),
	HRESULT(HackerDeviceDirectMode::* ReplaceShader)(
		UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, const void* pOrigShaderBytecode, SIZE_T origBytecodeLength,
		ID3D11ClassLinkage* pClassLinkage, ShaderOverride* pShaderOverride, ID3D11Shader* pOrigShader, std::vector<UINT>* pBound2DTextures, std::vector<UINT>* pBound2DTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV, int vPosReg, std::vector<UINT>* pOutputTargetRegs, int outputDepthReg, bool uniformTarget, bool uniformDepth, ID3D11ShaderWrapper** ppShaderWrapper, bool hlsl),
	HRESULT(HackerDeviceDirectMode::* CreateOriginalShader)(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11Shader** ppShader, std::vector<UINT>* boundResources, std::vector<std::pair<UINT, UAVAccess>>* uavs)>
	HRESULT HackerDeviceDirectMode::ReplaceShaderFromShaderFixes(UINT64 hash,
		const void* pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage* pClassLinkage,
		wchar_t* shaderType, ID3D11ShaderWrapper** ppShaderWrapper, int CBNumber, Geo11GPShaderFixes* pShaderFixes)
{
	//ShaderOverrideMap::iterator override;
	const char* overrideShaderModel = NULL;
	SIZE_T replaceShaderSize;
	string shaderModel;
	wstring headerLine;
	FILETIME ftWrite;
	HRESULT hr = E_FAIL;

	ShaderOverride* pShaderOverride = nullptr;
	// Check if the user has overridden the shader model:
	//override = lookup_shaderoverride(hash);
	//if (override != G->mShaderOverrideMap.end()) {
	//	if (override->second.model[0])
		//	overrideShaderModel = override->second.model;
	//}
	char* replaceShader = nullptr;
	const void* pReplacedShaderBytecode = nullptr;
	ShaderByteCode bytecodeOut;
	SIZE_T bytecodeOutSize = 0;

	std::vector<byte> newReplacement;
	//std::unordered_map<MatrixBinding, MatrixInfo> matrices;
	//std::unordered_map<std::pair<uint32_t, uint32_t>, MatrixDef, pair_hash> matrixDefs;
	//std::vector<uint32_t> cbPosRelAddressMatrices;
	//int matrixMulCount = 0;
	//MatrixBinding vPosMatrix;
	//MatrixInfo vPosMatrixInfo;
	//bool vPosMatrixFound = false;
	//bool vPosMatrixDP4 = false;
	//bool vPosMatrixStandardPattern = false;

	int vPosReg = -1;

	std::vector<UINT> bound2DTextures;
	std::vector<std::pair<UINT, UAVAccess>> uavs;

	std::vector<UINT> bound2DTexturesOrig;
	std::vector<std::pair<UINT, UAVAccess>> uavsOrig;

	std::vector<UINT>* pBound2DTexturesOrig = &bound2DTexturesOrig;
	std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig = &uavsOrig;

	bool contains2DUAV = false;
	//std::vector<UINT> uavsWrite;
	//std::vector<UINT> uavsReadWrite;
	std::vector<output_param> output_signature;
	//std::size_t output_signature_hash;
	//std::array<ID3D11GeometryShader*, 9> dm_geometry_shaders;

	std::vector<UINT> targetRegs;
	int depthReg = -1;
	bool uniformTargets = false;
	bool uniformDepth = false;
	bool hlsl = false;
	char* replaceShader_sf = nullptr;
	const char* overrideShaderModel_sf = NULL;

	ShaderOverrideMap::iterator i;
	i = lookup_shaderoverride(hash);
	if (i != G->mShaderOverrideMap.end()) {
		pShaderOverride = &i->second;
		if (pShaderOverride->model[0])
			overrideShaderModel = pShaderOverride->model;
	}

	if (pShaderFixes->GPShaderFixesDM)
	{
		replaceShader = _ReplaceShaderFromShaderFixesDM(hash, shaderType,
			pShaderBytecode, BytecodeLength, replaceShaderSize,
			shaderModel, ftWrite, headerLine, overrideShaderModel, pShaderFixes, &newReplacement);
		if (!replaceShader && newReplacement.size() > 0) {
			replaceShader = (char*)newReplacement.data();
			replaceShaderSize = newReplacement.size();
		}
	}
	else
	{

		replaceShader = HackerDevice::_ReplaceShaderFromShaderFixes(hash, shaderType,
			pShaderBytecode, BytecodeLength, replaceShaderSize,
			shaderModel, ftWrite, headerLine, overrideShaderModel, G->SHADER_PATH_DM, G->SHADER_CACHE_PATH_DM, &hlsl);
	}

	if (!replaceShader)
	{
		if (convert_shader_fix_dm<Analysis>(hash, pShaderBytecode, BytecodeLength, shaderType, shaderModel, ftWrite, headerLine, overrideShaderModel, bytecodeOut, bytecodeOutSize, &bound2DTextures, &uavs, &contains2DUAV, &vPosReg, CBNumber, &targetRegs, &depthReg, &uniformTargets, &uniformDepth, pShaderFixes, &hlsl)) {
			pReplacedShaderBytecode = bytecodeOut.data();
			replaceShaderSize = bytecodeOutSize;
		}
	}
	else
	{
		if (!pShaderFixes->GPShaderFixesDM)
		{
			SIZE_T replaceShaderSize_sf;
			string shaderModel_sf;
			wstring headerLine_sf;
			FILETIME ftWrite_sf;
			replaceShader_sf = HackerDevice::_ReplaceShaderFromShaderFixes(hash, shaderType,
				pShaderBytecode, BytecodeLength, replaceShaderSize_sf,
				shaderModel_sf, ftWrite_sf, headerLine_sf, overrideShaderModel_sf, G->SHADER_PATH, G->SHADER_CACHE_PATH, &hlsl);
			if (replaceShader_sf)
			{
				if (CompareFileTime(&ftWrite_sf, &ftWrite) == 1) {
					int maxReg = -1;
					bool containsRTArrayIndex = false;
					(*Analysis)(hash, replaceShader_sf, replaceShaderSize_sf, shaderType, &bound2DTextures, &uavs, &contains2DUAV, &vPosReg, &maxReg, &containsRTArrayIndex, &targetRegs, &depthReg, &uniformTargets, &uniformDepth);
					if (PatchD3D11ShaderReplacementDirectMode(replaceShader_sf, replaceShaderSize_sf, G->StereoParamsReg, &bytecodeOut, &bytecodeOutSize, shaderType, vPosReg >= 0 && !containsRTArrayIndex ? maxReg : -1, G->DMPerContextReg, vPosReg >= 0, CBNumber, G->dm_max_transform, contains2DUAV, vPosReg, G->raster_transform_every_ret))
					{
						_writeToShaderFixes(hash, &bytecodeOut, bytecodeOutSize, shaderType, L"// AUTOMATICALLY CONVERTED FROM SHADER FIXES ", &ftWrite_sf, hlsl);
						delete replaceShader;
						replaceShader = replaceShader_sf;
						overrideShaderModel = overrideShaderModel_sf;
						shaderModel = shaderModel_sf;;
						headerLine = headerLine_sf;
						ftWrite = ftWrite_sf;

						pReplacedShaderBytecode = bytecodeOut.data();
						replaceShaderSize = bytecodeOutSize;
					}
				}
			}
		}
		if (!pReplacedShaderBytecode)
		{
			(*Analysis)(hash, replaceShader, replaceShaderSize, shaderType, &bound2DTextures, &uavs, &contains2DUAV, &vPosReg, nullptr, nullptr, &targetRegs, &depthReg, &uniformTargets, &uniformDepth);
			if (contains2DUAV)
			{
				if (PatchD3D11ShaderDirectModeUAV(replaceShader, replaceShaderSize, &bytecodeOut, &bytecodeOutSize)) {
					_writeToShaderFixes(hash, &bytecodeOut, bytecodeOutSize, shaderType, headerLine, &ftWrite, pShaderFixes);
					pReplacedShaderBytecode = bytecodeOut.data();
					replaceShaderSize = bytecodeOutSize;
				}
			}
			else
				pReplacedShaderBytecode = replaceShader;
		}
	}
	
	if (!pReplacedShaderBytecode)
		return E_FAIL;

	// Create the new shader.
	LogDebug("    HackerDeviceDirectMode::Create%lsShader.  Device: %p\n", shaderType, this);
	//*ppShader = NULL; // Appease the static analysis gods
	ID3D11Shader* pRealShader = nullptr;
	//ShaderByteCode bytecodeOut;
	//SIZE_T bytecodeSizeOut = 0;

	CleanupShaderMaps(*ppShaderWrapper);

	// FIXME: We have some very similar data structures that we should merge together:
	// mReloadedShaders and mOriginalShader.
	ID3D11Shader* pOrigShader = KeepOriginalShader<ID3D11Shader, CreateOriginalShader>
		(hash, pShaderOverride, shaderType, pShaderBytecode, BytecodeLength, pClassLinkage, &pBound2DTexturesOrig, &pUAVsOrig);

	hr = (this->*ReplaceShader)(hash, pReplacedShaderBytecode, replaceShaderSize, pShaderBytecode, BytecodeLength, pClassLinkage, pShaderOverride, pOrigShader, &bound2DTextures, pBound2DTexturesOrig, &uavs, pUAVsOrig, contains2DUAV, vPosReg, &targetRegs, depthReg, uniformTargets, uniformDepth, ppShaderWrapper, hlsl);


	if (FAILED(hr))
		goto out_delete;
	
	LogInfo("    shader successfully replaced.\n");

	if (G->hunting) {
		// Hunting mode:  keep byteCode around for possible replacement or marking
		ID3DBlob* blob;
		hr = D3DCreateBlob(BytecodeLength, &blob);
		if (SUCCEEDED(hr)) {
			// We save the *original* shader bytecode, not the replaced shader,
			// because we will use this in CopyToFixes and ShaderRegex in the
			// event that the shader is deleted.
			std::memcpy(blob->GetBufferPointer(), pShaderBytecode, blob->GetBufferSize());
			EnterCriticalSectionPretty(&G->mCriticalSection);
			RegisterForReload(*ppShaderWrapper, hash, shaderType, shaderModel, pClassLinkage, blob, ftWrite, headerLine, false);
			LeaveCriticalSection(&G->mCriticalSection);
		}
	}

out_delete:
	if (!pShaderFixes->GPShaderFixesDM)
		delete replaceShader;
	return hr;
}
void HackerDeviceDirectMode::cacheBytecode(char * pCode, SIZE_T & pCodeSize, wchar_t * fullpath)
{
	FILE *fw;
	wfopen_ensuring_access(&fw, fullpath, L"wb");
	if (fw)
	{
		LogInfo("    storing bytecode to %S\n", fullpath);
		fwrite(pCode, 1, pCodeSize, fw);
		fclose(fw);

		// Set the last modified timestamp on the cached shader to match the
		// .txt file it is created from, so we can later check its validity:
		//set_file_last_write_time(fullpath, &ftWrite);
	}
	else
		LogInfo("    error writing compiled shader to %S\n", fullpath);
}
void HackerDeviceDirectMode::uav_desc(D3D11_TEXTURE2D_DESC* pOrigResDesc, const D3D11_UNORDERED_ACCESS_VIEW_DESC* pDesc, D3D11_UNORDERED_ACCESS_VIEW_DESC* pOrigDesc, const D3D11_UNORDERED_ACCESS_VIEW_DESC** ppNewDesc, D3D11_UNORDERED_ACCESS_VIEW_DESC* pNewDesc, bool typeless_back_buffer)
{
	if (pDesc)
		*pOrigDesc = *pDesc;
	else
	{
		if (pOrigResDesc->ArraySize == 1)
		{
			pOrigDesc->ViewDimension = D3D11_UAV_DIMENSION_TEXTURE2D;
			pOrigDesc->Format = MakeNonDSVFormat(pOrigResDesc->Format);
			pOrigDesc->Texture2D.MipSlice = 0;
		}
		else {
			pOrigDesc->ViewDimension = D3D11_UAV_DIMENSION_TEXTURE2DARRAY;
			pOrigDesc->Format = MakeNonDSVFormat(pOrigResDesc->Format);
			pOrigDesc->Texture2DArray.MipSlice = 0;
			pOrigDesc->Texture2DArray.ArraySize = pOrigResDesc->ArraySize;
			pOrigDesc->Texture1DArray.FirstArraySlice = 0;
		}
	}
	if ((typeless_back_buffer && (!pDesc || pDesc && pDesc->Format == DXGI_FORMAT_UNKNOWN)) || (!pDesc && pOrigResDesc->ArraySize == 1) || (pDesc && pDesc->ViewDimension == D3D11_UAV_DIMENSION_TEXTURE2D)) {
		pNewDesc->ViewDimension = D3D11_UAV_DIMENSION_TEXTURE2DARRAY;
		if (typeless_back_buffer && (!pDesc || pDesc && pDesc->Format == DXGI_FORMAT_UNKNOWN))
			pNewDesc->Format = MakeNonDSVFormat(pOrigResDesc->Format);
		else
			pNewDesc->Format = pDesc ? pDesc->Format : MakeNonDSVFormat(pOrigResDesc->Format);
		pNewDesc->Texture2DArray.ArraySize = 1;
		pNewDesc->Texture2DArray.FirstArraySlice = 0;
		pNewDesc->Texture2DArray.MipSlice = pDesc ? pDesc->Texture2D.MipSlice : 0;
		(*ppNewDesc) = pNewDesc;
	}
	else if (pDesc)
		*pNewDesc = *pDesc;
}
D3D11_RENDER_TARGET_VIEW_DESC HackerDeviceDirectMode::rtv_desc(const D3D11_RENDER_TARGET_VIEW_DESC *pDesc, HackerResource *pHackerRes)
{
	D3D11_RENDER_TARGET_VIEW_DESC new_desc = *pDesc;
	switch (pDesc->ViewDimension)
	{
	case D3D11_RTV_DIMENSION_TEXTURE2DARRAY:
	case D3D11_RTV_DIMENSION_TEXTURE2D:
		new_desc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2DARRAY;
		new_desc.Texture2DArray.ArraySize = 2;
		new_desc.Texture2DArray.FirstArraySlice = 0;
		new_desc.Texture2DArray.MipSlice = pDesc->Texture2D.MipSlice;
		break;
	case D3D11_RTV_DIMENSION_TEXTURE2DMSARRAY:
	case D3D11_RTV_DIMENSION_TEXTURE2DMS:
		new_desc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2DMSARRAY;
		new_desc.Texture2DMSArray.ArraySize = 2;
		new_desc.Texture2DMSArray.FirstArraySlice = 0;
		break;
	/*case D3D11_RTV_DIMENSION_TEXTURE2DARRAY:
		new_desc.Texture2DArray.ArraySize = 2 * (pHackerTex->orig_desc.ArraySize - pDesc->Texture2DArray.FirstArraySlice);
		break;
	case D3D11_RTV_DIMENSION_TEXTURE2DMSARRAY:
		new_desc.Texture2DMSArray.ArraySize = 2 * (pHackerTex->orig_desc.ArraySize - pDesc->Texture2DMSArray.FirstArraySlice);
		break;*/
	}
	return new_desc;
}
D3D11_DEPTH_STENCIL_VIEW_DESC HackerDeviceDirectMode::dsv_desc(const D3D11_DEPTH_STENCIL_VIEW_DESC * pDesc, HackerResource * pHackerRes)
{
	D3D11_DEPTH_STENCIL_VIEW_DESC new_desc = *pDesc;
	switch (pDesc->ViewDimension)
	{
	case D3D11_DSV_DIMENSION_TEXTURE2DARRAY:
	case D3D11_DSV_DIMENSION_TEXTURE2D:
		new_desc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2DARRAY;
		new_desc.Texture2DArray.ArraySize = 2;
		new_desc.Texture2DArray.FirstArraySlice = 0;
		new_desc.Texture2DArray.MipSlice = pDesc->Texture2D.MipSlice;
		break;
	case D3D11_DSV_DIMENSION_TEXTURE2DMSARRAY:
	case D3D11_DSV_DIMENSION_TEXTURE2DMS:
		new_desc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2DMSARRAY;
		new_desc.Texture2DMSArray.ArraySize = 2;
		new_desc.Texture2DMSArray.FirstArraySlice = 0;
		break;
	/*case D3D11_DSV_DIMENSION_TEXTURE2DARRAY:
		new_desc.Texture2DArray.ArraySize = 2 * (pHackerTex->orig_desc.ArraySize - pDesc->Texture2DArray.FirstArraySlice);
		break;
	case D3D11_DSV_DIMENSION_TEXTURE2DMSARRAY:
		new_desc.Texture2DMSArray.ArraySize = 2 * (pHackerTex->orig_desc.ArraySize - pDesc->Texture2DMSArray.FirstArraySlice);
		break;*/
	}
	return new_desc;
}
//D3D11_UNORDERED_ACCESS_VIEW_DESC HackerDeviceDirectMode::uav_desc(const D3D11_UNORDERED_ACCESS_VIEW_DESC *pDesc, HackerResource *pHackerRes)
//{
//	D3D11_UNORDERED_ACCESS_VIEW_DESC new_desc = *pDesc;
//	switch (pDesc->ViewDimension)
//	{
//	case D3D11_UAV_DIMENSION_TEXTURE2D:
//		new_desc.ViewDimension = D3D11_UAV_DIMENSION_TEXTURE2DARRAY;
//		new_desc.Texture2DArray.ArraySize = 2;
//		new_desc.Texture2DArray.FirstArraySlice = 0;
//		new_desc.Texture2DArray.MipSlice = pDesc->Texture2D.MipSlice;
//		break;
//	//case D3D11_UAV_DIMENSION_TEXTURE1D:
//	//	new_desc.ViewDimension = D3D11_UAV_DIMENSION_TEXTURE1DARRAY;
//	//	new_desc.Texture1DArray.ArraySize = 2;
//	//	new_desc.Texture1DArray.FirstArraySlice = 0;
//	//	new_desc.Texture1DArray.MipSlice = pDesc->Texture2D.MipSlice;
//	//	break;
//	/*case D3D11_UAV_DIMENSION_TEXTURE2DMS:
//		new_desc.ViewDimension = D3D11_UAV_DIMENSION_TEXTURE2DMSARRAY;
//		new_desc.Texture2DMSArray.ArraySize = 2;
//		new_desc.Texture2DMSArray.FirstArraySlice = 0;
//		break;*/
//		/*case D3D11_RTV_DIMENSION_TEXTURE2DARRAY:
//			new_desc.Texture2DArray.ArraySize = 2 * (pHackerTex->orig_desc.ArraySize - pDesc->Texture2DArray.FirstArraySlice);
//			break;
//		case D3D11_RTV_DIMENSION_TEXTURE2DMSARRAY:
//			new_desc.Texture2DMSArray.ArraySize = 2 * (pHackerTex->orig_desc.ArraySize - pDesc->Texture2DMSArray.FirstArraySlice);
//			break;*/
//	}
//	return new_desc;
//}
	template <class ID3D11Shader, class ID3D11ShaderWrapper, HRESULT(__stdcall ID3D11Device::*OrigCreateShader)(THIS_
		__in const void *pShaderBytecode,
		__in SIZE_T BytecodeLength,
		__in_opt ID3D11ClassLinkage *pClassLinkage,
		__out_opt ID3D11Shader **ppShader)
		, HRESULT(HackerDeviceDirectMode::*ProcessShader)(
		UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride **ppShaderOverride, ShaderByteCode *pBytecodeOut,
			SIZE_T *pBytecodeSizeOut, bool *pDeferPatch, std::wstring* pInfoText, ID3D11ShaderWrapper **ppShaderWrapper)>
	HRESULT HackerDeviceDirectMode::ProcessShaderNotFoundInShaderFixes(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, wchar_t *shaderType, ID3D11ShaderWrapper **ppShaderWrapper)
{
	LogDebug(" ProcessShaderNotFoundInShaderFixes, hash -  %016I64x\n", hash);
	HRESULT hr;
	//*ppShader = NULL; // Appease the static analysis gods
	//ID3D11Shader *pRealShader = nullptr;
	ShaderByteCode bytecodeOut;
	SIZE_T bytecodeSizeOut = 0;
	bool deferPatch = false;
	std::wstring infoText = L"";

	CleanupShaderMaps(*ppShaderWrapper);

	ShaderOverride *pShaderOverride = nullptr;
	ShaderOverrideMap::iterator i;
	i = lookup_shaderoverride(hash);
	if (i != G->mShaderOverrideMap.end())
		pShaderOverride = &i->second;

	hr = (this->*ProcessShader)(hash, pShaderBytecode, BytecodeLength, pClassLinkage, &pShaderOverride, &bytecodeOut, &bytecodeSizeOut, &deferPatch, &infoText, ppShaderWrapper);
	if (FAILED(hr)) {
		LogDebug("Failed to process shader \n");
		return hr;
	}
	if ((*ppShaderWrapper) && (*ppShaderWrapper)->mShaderFix)
		(*ppShaderWrapper)->deferred_replacement_processed = true;
	// When in hunting mode, make a copy of the original binary, regardless.  This can be replaced, but we'll at least
	// have a copy for every shader seen. If we are performing any sort of deferred shader replacement, such as pipline
	// state analysis we always need to keep a copy of the original bytecode for later analysis. For now the shader
	// regex engine counts as deferred, though that may change with optimisations in the future.
	if (G->hunting || deferPatch || (!shader_regex_groups.empty() && (G->config_reloadable || !(G->shader_regex_patch_mode % 2)))) {
		ID3DBlob* blob;
		if (bytecodeSizeOut)
		{
			hr = D3DCreateBlob(bytecodeSizeOut, &blob);
			if (SUCCEEDED(hr))
				std::memcpy(blob->GetBufferPointer(), bytecodeOut.data(), blob->GetBufferSize());
			ID3DBlob* pre_dm_patch;
			hr = D3DCreateBlob(BytecodeLength, &pre_dm_patch);
			if (SUCCEEDED(hr)) {
				std::memcpy(pre_dm_patch->GetBufferPointer(), pShaderBytecode, pre_dm_patch->GetBufferSize());
				(*ppShaderWrapper)->dm_pre_patched_bytecode = pre_dm_patch;
			}
		}
		else {
			hr = D3DCreateBlob(BytecodeLength, &blob);
			if (SUCCEEDED(hr))
				std::memcpy(blob->GetBufferPointer(), pShaderBytecode, blob->GetBufferSize());
		}

		EnterCriticalSectionPretty(&G->mCriticalSection);
		RegisterForReload(*ppShaderWrapper, hash, shaderType, "bin", pClassLinkage, blob, { 0 }, infoText, true);
		LeaveCriticalSection(&G->mCriticalSection);
	}

	return hr;
}

template<class ID3D11Shader, HRESULT(__stdcall ID3D11Device::* OrigCreateShader)(const void *pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage *pClassLinkage, ID3D11Shader **ppShader)>
void HackerDeviceDirectMode::loadDeferredAutoScissorBytecode(char * pCode, SIZE_T pCodeSize, UINT64 shaderHash, std::size_t signatureHash, std::unordered_map<std::size_t, ID3D11Shader*>* pAutoScissorMap, std::unordered_map<std::size_t, std::unordered_map<std::size_t, ID3DBlob*>>* pAutoScissorBytecodeMap)
{
	ID3D11Shader *pShader = nullptr;
	if (!FAILED((GetPassThroughOrigDevice1()->*OrigCreateShader)(pCode, pCodeSize, nullptr, &pShader)))
	{
		migotoResourceCount++;
		std::size_t compositHash = shaderHash;
		hash_combine(compositHash, signatureHash);
		(*pAutoScissorMap)[compositHash] = pShader;
		if (G->hunting)
		{
			ID3DBlob *pBlob = nullptr;
			D3DCreateBlob(pCodeSize, &pBlob);
			std::memcpy(pBlob->GetBufferPointer(), pCode, pBlob->GetBufferSize());
			std::unordered_map<std::size_t, ID3DBlob*> *pBlobMap = &(*pAutoScissorBytecodeMap)[shaderHash];
			(*pBlobMap)[signatureHash] = pBlob;
		}
	}
}
bool HackerDeviceDirectMode::ShaderReplacementRegEx(const void * pBytecode, SIZE_T byteCodeLength, UINT64 hash, ShaderOverride **ppShaderOverride, const wchar_t *shaderType, std::string *shader_model, std::wstring *pInfoText, vector<byte> *pPatched_bytecode, bool *pAll_dm, ShaderRegexCache *pCacheRes, Geo11GPShaderCaches* pShaderCache)
{
	string asm_text;
	bool patch_regex = false;
	HRESULT hr;
	wstring tagline(L"//");
	vector<char> asm_vector;

	EnterCriticalSectionPretty(&G->shader_regex_cs);

	*pCacheRes = load_shader_regex_cache(hash, ppShaderOverride, shaderType, pPatched_bytecode, &tagline, nullptr, G->SHADER_CACHE_PATH_DM, pShaderCache);
	switch (*pCacheRes) {
	case ShaderRegexCache::NO_MATCH:
		LogInfo("%S %016I64x has cached ShaderRegex miss\n", shaderType, hash);
		goto out_drop;
	case ShaderRegexCache::MATCH:
		LogInfo("Loaded %S %016I64x command list from ShaderRegex cache\n", shaderType, hash);
		goto out_drop;
	case ShaderRegexCache::PATCH:
		LogInfo("Loaded %S %016I64x bytecode from ShaderRegex cache\n", shaderType, hash);
		break;
	case ShaderRegexCache::NO_CACHE:
		LogInfo("Performing deferred shader analysis on %S %016I64x...\n", shaderType, hash);

		asm_text = BinaryToAsmText(pBytecode,
			byteCodeLength,
			G->patch_cb_offsets,
			G->disassemble_undecipherable_custom_data);
		if (asm_text.empty())
			goto out_drop;
		*shader_model = "bin";
		try {
			patch_regex = apply_shader_regex_groups(&asm_text, shaderType, shader_model, hash, ppShaderOverride, &tagline, G->SHADER_CACHE_PATH_DM, pShaderCache, pAll_dm);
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
			hr = AssembleFluganWithSignatureParsing(&asm_vector, pPatched_bytecode, &parse_errors);
			if (FAILED(hr)) {
				LogInfo("    *** Assembling patched shader failed\n");
				goto out_drop;
			}
			// Parse errors are currently being treated as non-fatal on
			// creation time replacement and ShaderRegex for backwards
			// compatibility (live shader reload is fatal).
			for (auto &parse_error : parse_errors)
				LogOverlay(LOG_NOTICE, "%016I64x-%S %S: %s\n",
					hash, shaderType, tagline.c_str(), parse_error.what());
		}
		catch (const exception &e) {
			LogOverlay(LOG_WARNING, "Error assembling ShaderRegex patched %016I64x-%S\n%S\n%s\n",
				hash, shaderType, tagline.c_str(), e.what());
			goto out_drop;
		}
	}

	*pInfoText = tagline;

	// Now that we've finished updating our data structures we can drop the
	// critical section before calling into DirectX to bind the replacement
	// shader. This was necessary to avoid a deadlock with the resource
	// release tracker, but that now uses a different lock.
	LeaveCriticalSection(&G->shader_regex_cs);
	return true;

out_drop:
	LeaveCriticalSection(&G->shader_regex_cs);
	return false;
}
bool HackerDeviceDirectMode::ShaderReplacementRegExAsync(const void* pBytecode, SIZE_T byteCodeLength, UINT64 hash, ShaderOverride** ppShaderOverride, const wchar_t* shaderType, std::string* shader_model, std::wstring* pInfoText, vector<byte>* pPatched_bytecode, bool* pAll_dm, ShaderRegexCache* pCacheRes, std::vector<UINT64> *pInProcess, bool* deferred_replacement_async_posted, Geo11GPShaderCaches* pShaderCache)
{
	wstring tagline(L"//");
	
	EnterCriticalSectionPretty(&G->shader_regex_cs);
	if (std::find(pInProcess->begin(), pInProcess->end(), hash) != pInProcess->end())
	{
		*deferred_replacement_async_posted = true;
		goto out_drop;
	}

	*pCacheRes = load_shader_regex_cache(hash, ppShaderOverride, shaderType, pPatched_bytecode, &tagline, nullptr, G->SHADER_CACHE_PATH_DM, pShaderCache);
	switch (*pCacheRes) {
	case ShaderRegexCache::NO_MATCH:
		LogInfo("%S %016I64x has cached ShaderRegex miss\n", shaderType, hash);
		goto out_drop;
	case ShaderRegexCache::MATCH:
		LogInfo("Loaded %S %016I64x command list from ShaderRegex cache\n", shaderType, hash);
		goto out_drop;
	case ShaderRegexCache::PATCH:
		LogInfo("Loaded %S %016I64x bytecode from ShaderRegex cache\n", shaderType, hash);
		*pInfoText = tagline;
		break;
	case ShaderRegexCache::NO_CACHE:
		LogInfo("Performing deferred shader analysis on %S %016I64x...\n", shaderType, hash);
		pInProcess->emplace_back(hash);
	}

	// Now that we've finished updating our data structures we can drop the
	// critical section before calling into DirectX to bind the replacement
	// shader. This was necessary to avoid a deadlock with the resource
	// release tracker, but that now uses a different lock.
	LeaveCriticalSection(&G->shader_regex_cs);
	return true;

out_drop:
	LeaveCriticalSection(&G->shader_regex_cs);
	return false;
}
void HackerDeviceDirectMode::ShaderReplacementRegExAsync(const void* pBytecode, SIZE_T byteCodeLength, UINT64 hash, const wchar_t* shaderType, std::vector<UINT64>* pInProcess, Geo11GPShaderCaches* pShaderCache)
{
	ID3DBlob* byteCode = nullptr;
	D3DCreateBlob(byteCodeLength, &byteCode);
	std::memcpy(byteCode->GetBufferPointer(), pBytecode, byteCodeLength);
	std::unique_lock<std::mutex> regex_lck(G->posted_async_regex_mutex);
	G->posted_async_regex++;
	regex_lck.unlock();
	boost::asio::post(*(get_regex_async_pool()), [this, hash, shaderType, pInProcess, byteCode, pShaderCache]()
		{
			bool patch_regex = false;
			HRESULT hr;
			wstring tagline(L"//");
			bool all_dm = true;
			string shader_model = "bin";
			vector<char> asm_vector;
			vector<byte> patched_bytecode;
			ShaderByteCode bytecodeOut;
			std::vector<UINT64>::iterator it;
			string asm_text = BinaryToAsmText(byteCode->GetBufferPointer(),
				byteCode->GetBufferSize(),
				G->patch_cb_offsets,
				G->disassemble_undecipherable_custom_data);
			if (asm_text.empty())
				goto out_drop;
			bool error = false;
			try {
				patch_regex = apply_shader_regex_groups(&asm_text, shaderType, &shader_model, hash, nullptr, &tagline, G->SHADER_CACHE_PATH_DM, pShaderCache, &all_dm);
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
						hash, shaderType, tagline.c_str(), parse_error.what());
				}
			}
			catch (const exception& e) {
				error = true;
				LogOverlay(LOG_WARNING, "Error assembling ShaderRegex patched %016I64x-%S\n%S\n%s\n",
					hash, shaderType, tagline.c_str(), e.what());
				goto out_drop;
			}
			const void* bytecode = patched_bytecode.data();
			SIZE_T bytecode_size = patched_bytecode.size();
			SIZE_T bytecodeSize;
			bool contains2DUAV = false;
			DMShaderReflection(patched_bytecode.data(), patched_bytecode.size(), nullptr, nullptr, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg);
			if (PostShaderRegexDMPatching(all_dm, &patched_bytecode, &bytecodeOut, &bytecodeSize, shaderType, contains2DUAV))
			{
				bytecode = bytecodeOut.data();
				bytecode_size = bytecodeSize;				
			}
			if (pShaderCache->GPShaderCacheDM)
				save_shader_regex_cache_bin(hash, shaderType, bytecode, bytecode_size, pShaderCache);
			else
				save_shader_regex_cache_bin(hash, shaderType, bytecode, bytecode_size, G->SHADER_CACHE_PATH_DM);
		out_drop:
			if (error)
			{
				wchar_t fileName[MAX_PATH];
				swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_ShaderRegex.txt", hash, shaderType);
				DMWritePatchFailure(&asm_text, fileName);
			}
			EnterCriticalSectionPretty(&G->shader_regex_cs);
			it = std::find(pInProcess->begin(), pInProcess->end(), hash);
			if (it != pInProcess->end())
				pInProcess->erase(it);
			LeaveCriticalSection(&G->shader_regex_cs);
			byteCode->Release();
			std::unique_lock<std::mutex> regex_lck(G->posted_async_regex_mutex);
			G->posted_async_regex--;
			regex_lck.unlock();
			if (G->posted_async_regex == 0)
				G->posted_async_regex_cv.notify_all();
		});
}
void HackerDeviceDirectMode::ShaderReplacementRegExAsyncCompute(const void* pBytecode, SIZE_T byteCodeLength, UINT64 hash, std::vector<UINT64>* pInProcess,  Geo11GPShaderCaches* pShaderCache)
{
	ID3DBlob* byteCode = nullptr;
	D3DCreateBlob(byteCodeLength, &byteCode);
	std::memcpy(byteCode->GetBufferPointer(), pBytecode, byteCodeLength);
	std::unique_lock<std::mutex> regex_lck(G->posted_async_regex_mutex);
	G->posted_async_regex++;
	regex_lck.unlock();
	boost::asio::post(*(get_regex_async_pool()), [this, hash, pInProcess,  byteCode, pShaderCache]()
		{
			bool patch_regex = false;
			HRESULT hr;
			wstring tagline(L"//");
			bool all_dm = true;
			string shader_model = "bin";
			vector<char> asm_vector;
			vector<byte> patched_bytecode;
			ShaderByteCode bytecodeOut;
			std::vector<UINT64>::iterator it;
			string asm_text = BinaryToAsmText(byteCode->GetBufferPointer(),
				byteCode->GetBufferSize(),
				G->patch_cb_offsets,
				G->disassemble_undecipherable_custom_data);
			if (asm_text.empty())
				goto out_drop;
			bool error = false;
			try {
				patch_regex = apply_shader_regex_groups(&asm_text, L"cs", &shader_model, hash, nullptr, &tagline, G->SHADER_CACHE_PATH_DM, pShaderCache, &all_dm);
			}
			catch (...) {
				error = true;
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
					error = true;
					LogInfo("    *** Assembling patched shader failed\n");
					goto out_drop;
				}
				// Parse errors are currently being treated as non-fatal on
				// creation time replacement and ShaderRegex for backwards
				// compatibility (live shader reload is fatal).
				for (auto& parse_error : parse_errors) {
					error = true;
					LogOverlay(LOG_NOTICE, "%016I64x-%S %S: %s\n",
						hash, L"cs", tagline.c_str(), parse_error.what());
				}
			}
			catch (const exception& e) {
				error = true;
				LogOverlay(LOG_WARNING, "Error assembling ShaderRegex patched %016I64x-%S\n%S\n%s\n",
					hash, L"cs", tagline.c_str(), e.what());
				goto out_drop;
			}
			const void* bytecode = patched_bytecode.data();
			SIZE_T bytecode_size = patched_bytecode.size();
			SIZE_T bytecodeSize;
			bool contains2DUAV = false;
			DMShaderReflection(patched_bytecode.data(), patched_bytecode.size(), nullptr, nullptr, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg);
			if (PostShaderRegexDMPatchingCompute(all_dm, &patched_bytecode, &bytecodeOut, &bytecodeSize, L"cs", contains2DUAV))
			{
				bytecode = bytecodeOut.data();
				bytecode_size = bytecodeSize;
			}
			if (pShaderCache->GPShaderCacheDM)
				save_shader_regex_cache_bin(hash, L"cs", bytecode, bytecode_size, pShaderCache);
			else
				save_shader_regex_cache_bin(hash, L"cs", bytecode, bytecode_size, G->SHADER_CACHE_PATH_DM);
		out_drop:
			if (error)
			{
				wchar_t fileName[MAX_PATH];
				swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_ShaderRegex.txt", hash, L"cs");
				DMWritePatchFailure(&asm_text, fileName);
			}
			EnterCriticalSectionPretty(&G->shader_regex_cs);
			it = std::find(pInProcess->begin(), pInProcess->end(), hash);
			if (it != pInProcess->end())
				pInProcess->erase(it);
			LeaveCriticalSection(&G->shader_regex_cs);
			byteCode->Release();
			std::unique_lock<std::mutex> regex_lck(G->posted_async_regex_mutex);
			G->posted_async_regex--;
			regex_lck.unlock();
			if (G->posted_async_regex == 0)
				G->posted_async_regex_cv.notify_all();
		});
}
void HackerDeviceDirectMode::ShaderReplacementRegExAsyncRasterizer(const void* pBytecode, SIZE_T byteCodeLength, UINT64 hash, const wchar_t* shaderType, std::vector<UINT64>* pInProcess,  int maxReg, int vPosReg, bool containsRTArrayIndex, int cbNumber, Geo11GPShaderCaches* pShaderCache)
{
	ID3DBlob* byteCode = nullptr;
	D3DCreateBlob(byteCodeLength, &byteCode);
	std::memcpy(byteCode->GetBufferPointer(), pBytecode, byteCodeLength);
	std::unique_lock<std::mutex> regex_lck(G->posted_async_regex_mutex);
	G->posted_async_regex++;
	regex_lck.unlock();
	boost::asio::post(*(get_regex_async_pool()), [this, hash, shaderType, pInProcess,  byteCode, maxReg, vPosReg, containsRTArrayIndex, cbNumber, pShaderCache]()
	{
		bool patch_regex = false;
		HRESULT hr;
		wstring tagline(L"//");
		bool all_dm = true;
		string shader_model = "bin";
		vector<char> asm_vector;
		vector<byte> patched_bytecode;
		ShaderByteCode bytecodeOut;
		std::vector<UINT64>::iterator it;
		string asm_text = BinaryToAsmText(byteCode->GetBufferPointer(),
			byteCode->GetBufferSize(),
			G->patch_cb_offsets,
			G->disassemble_undecipherable_custom_data);
		if (asm_text.empty())
			goto out_drop;
		bool error = false;
		try {
			patch_regex = apply_shader_regex_groups(&asm_text, shaderType, &shader_model, hash, nullptr, &tagline, G->SHADER_CACHE_PATH_DM, pShaderCache, &all_dm);
		}
		catch (...) {
			error = true;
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
				error = true;
				LogInfo("    *** Assembling patched shader failed\n");
				goto out_drop;
			}
			// Parse errors are currently being treated as non-fatal on
			// creation time replacement and ShaderRegex for backwards
			// compatibility (live shader reload is fatal).
			for (auto& parse_error : parse_errors) {
				error = true;
				LogOverlay(LOG_NOTICE, "%016I64x-%S %S: %s\n",
					hash, shaderType, tagline.c_str(), parse_error.what());
			}
		}
		catch (const exception& e) {
			error = true;
			LogOverlay(LOG_WARNING, "Error assembling ShaderRegex patched %016I64x-%S\n%S\n%s\n",
				hash, shaderType, tagline.c_str(), e.what());
			goto out_drop;
		}
		const void* bytecode = patched_bytecode.data();
		SIZE_T bytecode_size = patched_bytecode.size();
		SIZE_T bytecodeSize;
		bool contains2DUAV = false;
		DMShaderReflection(patched_bytecode.data(), patched_bytecode.size(), nullptr, nullptr, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg);
		if (PostShaderRegexDMPatchingRasterizer(all_dm, &patched_bytecode, &bytecodeOut, &bytecodeSize, maxReg, vPosReg, containsRTArrayIndex, shaderType, cbNumber, contains2DUAV))
		{
			bytecode = bytecodeOut.data();
			bytecode_size = bytecodeSize;
		}
		if (pShaderCache->GPShaderCacheDM)
			save_shader_regex_cache_bin(hash, shaderType, bytecode, bytecode_size, pShaderCache);
		else
			save_shader_regex_cache_bin(hash, shaderType, bytecode, bytecode_size, G->SHADER_CACHE_PATH_DM);
	out_drop:
		if (error)
		{
			wchar_t fileName[MAX_PATH];
			swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_ShaderRegex.txt", hash, L"cs");
			DMWritePatchFailure(&asm_text, fileName);
		}
		EnterCriticalSectionPretty(&G->shader_regex_cs);
		it = std::find(pInProcess->begin(), pInProcess->end(), hash);
		if (it != pInProcess->end())
			pInProcess->erase(it);
		LeaveCriticalSection(&G->shader_regex_cs);
		byteCode->Release();
		std::unique_lock<std::mutex> regex_lck(G->posted_async_regex_mutex);
		G->posted_async_regex--;
		regex_lck.unlock();
		if (G->posted_async_regex == 0)
			G->posted_async_regex_cv.notify_all();
	});
}
static std::size_t autoScissorOutputSigHash(std::vector<output_param> *pOutputSignature, UINT vPosIndex)
{
	std::size_t hash = vPosIndex;
	for (UINT x = 0; x < vPosIndex; x++)
	{
		//output_param *pParam = &(*pOutputSignature)[x];
		hash_combine(hash, (*pOutputSignature)[x]);
		//LogDebug("hash - %i, pParam->RegIndex - %i, pParam->SemanticName = %s \n", hash, pParam->RegIndex, pParam->SemanticName);
	}
		
	LogDebug("vPosIndex - %i, hash - %i \n", vPosIndex, hash);
	return hash;
}
HRESULT HackerDeviceDirectMode::ProcessShaderNotFoundInShaderFixesVertex(UINT64 hash, const void * pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage * pClassLinkage, ShaderOverride **ppShaderOverride, ShaderByteCode *pBytecodeOut,
	SIZE_T *pBytecodeSizeOut, bool *pDeferPatch, std::wstring* pInfoText, HackerVertexShader ** ppShaderWrapper)
{
	HRESULT hr = E_FAIL;
	ID3D11VertexShader *pRealShader = nullptr;
	ID3D11VertexShader* pOrigShader = nullptr;
	ID3D11VertexShader* pNonTransformShader = nullptr;
	LogDebug(" create vertex shader \n");
	std::unordered_map<MatrixBinding, MatrixInfo> matrices;
	std::unordered_map<std::pair<uint32_t, uint32_t>, MatrixDef, pair_hash> matrixDefs;
	bool vPosXYScaled = false;
	std::vector<uint32_t> cbPosRelAddressMatrices;
	MatrixBinding vPosMatrix;
	MatrixInfo vPosMatrixInfo;
	bool vPosMatrixFound = false;
	bool vPosMatrixStandardPattern = false;
	bool vPosMatrixDP4 = false;
		ShaderByteCode bytecodeOutAutoScissor;
		SIZE_T bytecodeSizeOutAutoScissor = 0;
		ID3D11VertexShader *hud_vertex_shader = nullptr;
		ID3D11VertexShader *auto_scissor_shader = nullptr;
		ID3DBlob *hudBytecode = nullptr;
		ID3DBlob *autoScissorBytecode = nullptr;
		int vPosReg = -1;
		int vPosIndex = -1;
		int maxReg = -1;
		int maxInputReg = -1;
		bool containsRTArrayIndex = false;
		bool scissorRectShaderPermitted = G->dm_auto_scissor_rect;
		PosMatrixRelAddress posMatrixRelAddress;
		
		std::vector<UINT> bound2DTextures;
		std::vector<std::pair<UINT, UAVAccess>> uavs;

		std::vector<UINT> bound2DTexturesOrig;
		std::vector<std::pair<UINT, UAVAccess>> uavsOrig;
		std::vector<UINT>* pBound2DTexturesOrig = nullptr;// &bound2DTexturesOrig;
		std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig = nullptr;// &uavsOrig;

		bool contains2DUAV = false;
		std::vector<output_param> output_signature;
		std::size_t auto_scissor_output_signature_hash;
		std::string model;
		

		ShaderByteCode bytecodeOutHud;
		SIZE_T bytecodeSizeOutHud = 0;

		bool shaderFix = false;
		bool all_dm = false;
		std::vector<byte> patchedBytecode;
		ShaderRegexCache regexCacheRes;
		bool deferred_replacement_async_posted = false;

		//if (hash == 8915332942858693113)
		//{
		//	LogDebug("blah \n");
		//}
		//	ID3DBlob* pBlobOrig;
		//	D3DCreateBlob(BytecodeLength, &pBlobOrig);
		//	std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
		//	wchar_t origFileName[MAX_PATH];
		//	swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_orig.txt", hash, L"vs");
		//	DMWritePatchFailure(pBlobOrig, origFileName);
		////}

		if (!shader_regex_groups.empty())
		{
			if ((G->shader_regex_patch_mode == 3 || G->shader_regex_patch_mode == 5) && ShaderReplacementRegExAsync(pShaderBytecode, BytecodeLength, hash, ppShaderOverride, L"vs", &model, pInfoText, &patchedBytecode, &all_dm, &regexCacheRes, &G->vs_regex_in_process, &deferred_replacement_async_posted, &G->GP.GPVSShaderCache))
			{
				if (regexCacheRes == ShaderRegexCache::NO_CACHE)
				{
					if (G->dm_auto_scissor_rect)
					{
						if (G->matrix_analyzer)
							ShaderAnalyzer(pShaderBytecode, BytecodeLength, &matrices, &matrixDefs, &cbPosRelAddressMatrices, &posMatrixRelAddress , &vPosXYScaled, &vPosMatrix, &vPosMatrixInfo, &vPosMatrixDP4, &vPosMatrixStandardPattern, &vPosMatrixFound, &bound2DTextures, &uavs, &contains2DUAV, &output_signature, &vPosReg, &vPosIndex, &maxReg, &containsRTArrayIndex, nullptr);
						else
							DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, &output_signature, &vPosReg, &vPosIndex, &maxReg, &containsRTArrayIndex, nullptr);
					}
					else {
						if (G->matrix_analyzer)
							ShaderAnalyzer(pShaderBytecode, BytecodeLength, &matrices, &matrixDefs, &cbPosRelAddressMatrices, &posMatrixRelAddress, &vPosXYScaled, &vPosMatrix, &vPosMatrixInfo, &vPosMatrixDP4, &vPosMatrixStandardPattern, &vPosMatrixFound, &bound2DTextures, &uavs, &contains2DUAV, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex, nullptr);
						else
							DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex, nullptr);
					}
					ShaderReplacementRegExAsyncRasterizer(pShaderBytecode, BytecodeLength, hash, L"vs", &G->vs_regex_in_process, maxReg, vPosReg, containsRTArrayIndex, G->DX10VSCBNumber, &G->GP.GPVSShaderCache);
				}
				else {
					if (G->matrix_analyzer)
						ShaderAnalyzer(patchedBytecode.data(), patchedBytecode.size(), &matrices, &matrixDefs, &cbPosRelAddressMatrices, &posMatrixRelAddress, &vPosXYScaled, &vPosMatrix, &vPosMatrixInfo, &vPosMatrixDP4, &vPosMatrixStandardPattern, &vPosMatrixFound, &bound2DTextures, &uavs, &contains2DUAV, nullptr, &vPosReg, nullptr, &maxReg, nullptr, nullptr);
					else
						DMShaderReflection(patchedBytecode.data(), patchedBytecode.size(), &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg, nullptr, nullptr);

					if (contains2DUAV) {
						if (PatchD3D11ShaderDirectModeUAV(patchedBytecode.data(), patchedBytecode.size(), pBytecodeOut, pBytecodeSizeOut)) {
							if (G->GP.GPVSShaderCache.GPShaderCacheDMNew)
								save_shader_regex_cache_bin(hash, L"vs", pBytecodeOut->data(), *pBytecodeSizeOut, &G->GP.GPVSShaderCache);
							else
								save_shader_regex_cache_bin(hash, L"vs", pBytecodeOut->data(), *pBytecodeSizeOut, G->SHADER_CACHE_PATH_DM);
						}
						else {
							LogDebug(" failed to create 2D UAV patched shader \n");
							ID3DBlob* pBlobOrig;
							D3DCreateBlob(BytecodeLength, &pBlobOrig);
							std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
							wchar_t origFileName[MAX_PATH];
							swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"vs");
							DMWritePatchFailure(pBlobOrig, origFileName);

							*pBytecodeSizeOut = patchedBytecode.size();
							pBytecodeOut->resize(*pBytecodeSizeOut / 4);
							std::memcpy(pBytecodeOut->data(), patchedBytecode.data(), *pBytecodeSizeOut);
						}
					}
					else {
						*pBytecodeSizeOut = patchedBytecode.size();
						pBytecodeOut->resize(*pBytecodeSizeOut / 4);
						std::memcpy(pBytecodeOut->data(), patchedBytecode.data(), *pBytecodeSizeOut);
					}
					hr = GetPassThroughOrigDevice1()->CreateVertexShader(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
					if (FAILED(hr))
					{
						LogDebug(" failed to create shader regex patched shader - %i \n", hr);
						ID3DBlob* pBlobOrig;
						D3DCreateBlob(BytecodeLength, &pBlobOrig);
						std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
						wchar_t origFileName[MAX_PATH];
						swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigShaderRegEx.txt", hash, L"vs");
						DMWritePatchFailure(pBlobOrig, origFileName);

						ID3DBlob* pBlob;
						D3DCreateBlob(*pBytecodeSizeOut, &pBlob);
						std::memcpy(pBlob->GetBufferPointer(), pBytecodeOut->data(), pBlob->GetBufferSize());
						wchar_t fileName[MAX_PATH];
						swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_ShaderRegEx.txt", hash, L"vs");
						DMWritePatchFailure(pBlob, fileName);
						return hr;
					}
					pBound2DTexturesOrig = &bound2DTexturesOrig;
					pUAVsOrig = &uavsOrig;
					pOrigShader = KeepOriginalShader<ID3D11VertexShader, &HackerDeviceDirectMode::CreateOriginalVertexShader>
						(hash, *ppShaderOverride, L"vs", pShaderBytecode, BytecodeLength, pClassLinkage, &pBound2DTexturesOrig, &pUAVsOrig);
					shaderFix = true;
					scissorRectShaderPermitted = false;

					//if (G->dm_hud_detection == 2) {

					//	LogDebug(" hud \n");
					//	if (matrices.size() < 5 && PatchD3D11ShaderDirectModeHud(pShaderBytecode, BytecodeLength, G->StereoParamsReg, &bytecodeOutHud, &bytecodeSizeOutHud, maxReg, G->DMPerContextReg, contains2DUAV, vPosReg))
					//	{
					//		hr = GetPassThroughOrigDevice1()->CreateVertexShader(bytecodeOutHud.data(), bytecodeSizeOutHud, pClassLinkage, &hud_vertex_shader);
					//		if (FAILED(hr)) {
					//			LogDebug(" failed to create patched shader hud - %i \n", hr);
					//			ID3DBlob* pBlobOrig;
					//			D3DCreateBlob(BytecodeLength, &pBlobOrig);
					//			std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					//			wchar_t origFileName[MAX_PATH];
					//			swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigHud.txt", hash, L"vs");
					//			DMWritePatchFailure(pBlobOrig, origFileName);

					//			ID3DBlob* pHudBlob;
					//			D3DCreateBlob(bytecodeSizeOutHud, &pHudBlob);
					//			std::memcpy(pHudBlob->GetBufferPointer(), bytecodeOutHud.data(), pHudBlob->GetBufferSize());
					//			wchar_t fileName[MAX_PATH];
					//			swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_Hud.txt", hash, L"vs");
					//			DMWritePatchFailure(pHudBlob, fileName);
					//		}
					//		else {
					//			migotoResourceCount++;
					//			if (G->hunting)
					//			{
					//				D3DCreateBlob(bytecodeSizeOutHud, &hudBytecode);
					//				std::memcpy(hudBytecode->GetBufferPointer(), bytecodeOutHud.data(), hudBytecode->GetBufferSize());
					//			}
					//		}
					//	}
					//}

					*ppShaderWrapper = new HackerVertexShader(this, pRealShader, pOrigShader, pNonTransformShader, hash, shaderFix, false, *ppShaderOverride, pInfoText, scissorRectShaderPermitted, auto_scissor_shader, autoScissorBytecode, vPosReg, vPosIndex, maxReg, containsRTArrayIndex, &output_signature, &auto_scissor_output_signature_hash, nullptr, &matrices, &matrixDefs, &cbPosRelAddressMatrices, &posMatrixRelAddress, &vPosXYScaled, &vPosMatrix, &vPosMatrixInfo, vPosMatrixDP4, vPosMatrixStandardPattern, vPosMatrixFound, maxInputReg, hud_vertex_shader, hudBytecode, &bound2DTextures, pBound2DTexturesOrig, &uavs, pUAVsOrig, contains2DUAV);
					(*ppShaderWrapper)->deferred_replacement_processed = true;
					(*ppShaderWrapper)->deferred_replacement_async_posted = deferred_replacement_async_posted;
					return hr;
				}
			}
			else if (G->shader_regex_patch_mode == 1 && ShaderReplacementRegEx(pShaderBytecode, BytecodeLength, hash, ppShaderOverride, L"vs", &model, pInfoText, &patchedBytecode, &all_dm, &regexCacheRes, &G->GP.GPVSShaderCache))
			{
				if (regexCacheRes == ShaderRegexCache::NO_CACHE)
				{
					if (G->matrix_analyzer)
						ShaderAnalyzer(patchedBytecode.data(), patchedBytecode.size(), &matrices, &matrixDefs, &cbPosRelAddressMatrices, &posMatrixRelAddress, &vPosXYScaled, &vPosMatrix, &vPosMatrixInfo, &vPosMatrixDP4, &vPosMatrixStandardPattern, &vPosMatrixFound, &bound2DTextures, &uavs, &contains2DUAV, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex, nullptr);
					else
						DMShaderReflection(patchedBytecode.data(), patchedBytecode.size(), &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex, nullptr);

					if (PostShaderRegexDMPatchingRasterizer(all_dm, &patchedBytecode, pBytecodeOut, pBytecodeSizeOut, maxReg, vPosReg, containsRTArrayIndex, L"vs", G->DX10VSCBNumber, contains2DUAV)) {
						if (G->GP.GPVSShaderCache.GPShaderCacheDMNew)
							save_shader_regex_cache_bin(hash, L"vs", pBytecodeOut->data(), *pBytecodeSizeOut, &G->GP.GPVSShaderCache);
						else
							save_shader_regex_cache_bin(hash, L"vs", pBytecodeOut->data(), *pBytecodeSizeOut, G->SHADER_CACHE_PATH_DM);
					}
					else {
						//LogDebug("Failed to patch bytecode of shader regex patch \n");
						//*pBytecodeSizeOut = patchedBytecode.size();
						//pBytecodeOut->insert(pBytecodeOut->begin(), patchedBytecode.begin(), patchedBytecode.end());
						*pBytecodeSizeOut = patchedBytecode.size();
						pBytecodeOut->resize(*pBytecodeSizeOut / 4);
						std::memcpy(pBytecodeOut->data(), patchedBytecode.data(), *pBytecodeSizeOut);
						if (G->GP.GPVSShaderCache.GPShaderCacheDMNew)
							save_shader_regex_cache_bin(hash, L"vs", pBytecodeOut->data(), *pBytecodeSizeOut, &G->GP.GPVSShaderCache);
						else
							save_shader_regex_cache_bin(hash, L"vs", pBytecodeOut->data(), *pBytecodeSizeOut, G->SHADER_CACHE_PATH_DM);
					}
				}
				else {
					if (G->matrix_analyzer)
						ShaderAnalyzer(patchedBytecode.data(), patchedBytecode.size(), &matrices, &matrixDefs, &cbPosRelAddressMatrices, &posMatrixRelAddress, &vPosXYScaled, &vPosMatrix, &vPosMatrixInfo, &vPosMatrixDP4, &vPosMatrixStandardPattern, &vPosMatrixFound, &bound2DTextures, &uavs, &contains2DUAV, nullptr, &vPosReg, nullptr, &maxReg, nullptr, nullptr);
					else
						DMShaderReflection(patchedBytecode.data(), patchedBytecode.size(), &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg, nullptr, nullptr);

					if (contains2DUAV) {
						if (PatchD3D11ShaderDirectModeUAV(patchedBytecode.data(), patchedBytecode.size(), pBytecodeOut, pBytecodeSizeOut))
						{
							if (G->GP.GPVSShaderCache.GPShaderCacheDMNew)
								save_shader_regex_cache_bin(hash, L"vs", pBytecodeOut->data(), *pBytecodeSizeOut, &G->GP.GPVSShaderCache);
							else
								save_shader_regex_cache_bin(hash, L"vs", pBytecodeOut->data(), *pBytecodeSizeOut, G->SHADER_CACHE_PATH_DM);
						}
						else {
							LogDebug(" failed to create 2D UAV patched shader \n");
							ID3DBlob* pBlobOrig;
							D3DCreateBlob(BytecodeLength, &pBlobOrig);
							std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
							wchar_t origFileName[MAX_PATH];
							swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"vs");
							DMWritePatchFailure(pBlobOrig, origFileName);

							*pBytecodeSizeOut = patchedBytecode.size();
							pBytecodeOut->resize(*pBytecodeSizeOut / 4);
							std::memcpy(pBytecodeOut->data(), patchedBytecode.data(), *pBytecodeSizeOut);
						}
					}
					else {
						*pBytecodeSizeOut = patchedBytecode.size();
						pBytecodeOut->resize(*pBytecodeSizeOut / 4);
						std::memcpy(pBytecodeOut->data(), patchedBytecode.data(), *pBytecodeSizeOut);
						//pBytecodeOut->insert(pBytecodeOut->begin(), patchedBytecode.begin(), patchedBytecode.end());
					}
				}
				hr = GetPassThroughOrigDevice1()->CreateVertexShader(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
				if (FAILED(hr))
				{
					LogDebug(" failed to create shader regex patched shader - %i \n", hr);
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigShaderRegEx.txt", hash, L"vs");
					DMWritePatchFailure(pBlobOrig, origFileName);

					ID3DBlob* pBlob;
					D3DCreateBlob(*pBytecodeSizeOut, &pBlob);
					std::memcpy(pBlob->GetBufferPointer(), pBytecodeOut->data(), pBlob->GetBufferSize());
					wchar_t fileName[MAX_PATH];
					swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_ShaderRegEx.txt", hash, L"vs");
					DMWritePatchFailure(pBlob, fileName);
					return hr;
				}
				pBound2DTexturesOrig = &bound2DTexturesOrig;
				pUAVsOrig = &uavsOrig;
				pOrigShader = KeepOriginalShader<ID3D11VertexShader, &HackerDeviceDirectMode::CreateOriginalVertexShader>
					(hash, *ppShaderOverride, L"vs", pShaderBytecode, BytecodeLength, pClassLinkage, &pBound2DTexturesOrig, &pUAVsOrig);
				shaderFix = true;
				scissorRectShaderPermitted = false;

				*ppShaderWrapper = new HackerVertexShader(this, pRealShader, pOrigShader, pNonTransformShader, hash, shaderFix, false, *ppShaderOverride, pInfoText, scissorRectShaderPermitted, auto_scissor_shader, autoScissorBytecode, vPosReg, vPosIndex, maxReg, containsRTArrayIndex, &output_signature, &auto_scissor_output_signature_hash, nullptr, &matrices, &matrixDefs, &cbPosRelAddressMatrices, &posMatrixRelAddress, &vPosXYScaled, &vPosMatrix, &vPosMatrixInfo, vPosMatrixDP4, vPosMatrixStandardPattern, vPosMatrixFound, maxInputReg, hud_vertex_shader, hudBytecode, &bound2DTextures, pBound2DTexturesOrig, &uavs, pUAVsOrig, contains2DUAV);
				return hr;
			}
			else {
				if (G->dm_auto_scissor_rect)
				{
					if (G->matrix_analyzer)
						ShaderAnalyzer(pShaderBytecode, BytecodeLength, &matrices, &matrixDefs, &cbPosRelAddressMatrices, &posMatrixRelAddress, &vPosXYScaled, &vPosMatrix, &vPosMatrixInfo, &vPosMatrixDP4, &vPosMatrixStandardPattern, &vPosMatrixFound, &bound2DTextures, &uavs, &contains2DUAV, &output_signature, &vPosReg, &vPosIndex, &maxReg, &containsRTArrayIndex, nullptr);
					else
						DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, &output_signature, &vPosReg, &vPosIndex, &maxReg, &containsRTArrayIndex, nullptr);
				}
				else {
					if (G->matrix_analyzer)
						ShaderAnalyzer(pShaderBytecode, BytecodeLength, &matrices, &matrixDefs, &cbPosRelAddressMatrices, &posMatrixRelAddress, &vPosXYScaled, &vPosMatrix, &vPosMatrixInfo, &vPosMatrixDP4, &vPosMatrixStandardPattern, &vPosMatrixFound, &bound2DTextures, &uavs, &contains2DUAV, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex, nullptr);
					else
						DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex, nullptr);
				}
			}
		}
		else {
			if (G->dm_auto_scissor_rect)
			{
				if (G->matrix_analyzer)
					ShaderAnalyzer(pShaderBytecode, BytecodeLength, &matrices, &matrixDefs, &cbPosRelAddressMatrices, &posMatrixRelAddress, &vPosXYScaled, &vPosMatrix, &vPosMatrixInfo, &vPosMatrixDP4, &vPosMatrixStandardPattern, &vPosMatrixFound, &bound2DTextures, &uavs, &contains2DUAV, &output_signature, &vPosReg, &vPosIndex, &maxReg, &containsRTArrayIndex, nullptr);
				else
					DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, &output_signature, &vPosReg, &vPosIndex, &maxReg, &containsRTArrayIndex, nullptr);
			}
			else {
				if (G->matrix_analyzer)
					ShaderAnalyzer(pShaderBytecode, BytecodeLength, &matrices, &matrixDefs, &cbPosRelAddressMatrices, &posMatrixRelAddress, &vPosXYScaled, &vPosMatrix, &vPosMatrixInfo, &vPosMatrixDP4, &vPosMatrixStandardPattern, &vPosMatrixFound, &bound2DTextures, &uavs, &contains2DUAV, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex, nullptr);
				else
					DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex, nullptr);
			}
		}
		if (vPosReg >= 0)
		{
			if (G->dm_hud_detection == 0 || matrices.size() > 4){// || matrixDefs.size() > 4) {
				LogDebug(" non hud \n");
				//hr = patch_shader<ID3D11Shader, OrigCreateShader>(pShaderBytecode, BytecodeLength, shaderType, &bytecodeOut, &bytecodeSizeOut, pClassLinkage, &pRealShader, &matrices);
				//hr = (GetPassThroughOrigDevice1()->*OrigCreateShader)(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);
				if (vPosIndex >= 0)
				{
					//also scissor
					if (PatchD3D11ShaderDirectModeRasterizer(pShaderBytecode, BytecodeLength, G->StereoParamsReg, pBytecodeOut, pBytecodeSizeOut, nullptr, nullptr, &bytecodeOutAutoScissor, &bytecodeSizeOutAutoScissor, containsRTArrayIndex ? - 1 : maxReg, G->DMPerContextReg, contains2DUAV, vPosReg, G->raster_transform_every_ret))
					{
						//hr = (GetPassThroughOrigDevice1()->*OrigCreateShader)(pShaderBytecode, BytecodeLength, pClassLinkage, ppShader);
						hr = GetPassThroughOrigDevice1()->CreateVertexShader(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
						if (FAILED(hr))
						{
							LogDebug(" failed to create patched shader - %i \n", hr);
							ID3DBlob* pBlobOrig;
							D3DCreateBlob(BytecodeLength, &pBlobOrig);
							std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
							wchar_t origFileName[MAX_PATH];
							swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_Orig.txt", hash, L"vs");
							DMWritePatchFailure(pBlobOrig, origFileName);

							ID3DBlob* pBlob;
							D3DCreateBlob(*pBytecodeSizeOut, &pBlob);
							std::memcpy(pBlob->GetBufferPointer(), pBytecodeOut->data(), pBlob->GetBufferSize());
							wchar_t fileName[MAX_PATH];
							swprintf_s(fileName, MAX_PATH, L"%016llx-%ls.txt", hash, L"vs");
							DMWritePatchFailure(pBlob, fileName);
							return hr;
						}
						hr = GetPassThroughOrigDevice1()->CreateVertexShader(bytecodeOutAutoScissor.data(), bytecodeSizeOutAutoScissor, pClassLinkage, &auto_scissor_shader);
						if (FAILED(hr)) {
							LogDebug(" failed to create auto_scissor_shader - %i \n", hr);
							ID3DBlob* pBlobOrig;
							D3DCreateBlob(BytecodeLength, &pBlobOrig);
							std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
							wchar_t origFileName[MAX_PATH];
							swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigAutoScissor.txt", hash, L"vs");
							DMWritePatchFailure(pBlobOrig, origFileName);

							scissorRectShaderPermitted = false;
							D3DCreateBlob(bytecodeSizeOutAutoScissor, &autoScissorBytecode);
							std::memcpy(autoScissorBytecode->GetBufferPointer(), bytecodeOutAutoScissor.data(), autoScissorBytecode->GetBufferSize());
							wchar_t fileName[MAX_PATH];
							swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_AutoScissor.txt", hash, L"vs");
							DMWritePatchFailure(autoScissorBytecode, fileName);
						}
						else {
							migotoResourceCount++;
							auto_scissor_output_signature_hash = autoScissorOutputSigHash(&output_signature, vPosIndex);
							if (G->hunting)
							{
								D3DCreateBlob(bytecodeSizeOutAutoScissor, &autoScissorBytecode);
								std::memcpy(autoScissorBytecode->GetBufferPointer(), bytecodeOutAutoScissor.data(), autoScissorBytecode->GetBufferSize());
							}
						}
					}
					else {
						LogDebug(" failed to patch shader \n");
						ID3DBlob* pBlobOrig;
						D3DCreateBlob(BytecodeLength, &pBlobOrig);
						std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
						wchar_t origFileName[MAX_PATH];
						swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_Orig.txt", hash, L"vs");
						DMWritePatchFailure(pBlobOrig, origFileName);
						scissorRectShaderPermitted = false;
						if (contains2DUAV)
						{
							if (PatchD3D11ShaderDirectModeUAV(pShaderBytecode, BytecodeLength, pBytecodeOut, pBytecodeSizeOut))
							{
								hr = GetPassThroughOrigDevice1()->CreateVertexShader(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
								if (FAILED(hr)) {
									LogDebug(" failed to create 2D UAV patched shader - %i \n", hr);
									ID3DBlob* pBlobOrig;
									D3DCreateBlob(BytecodeLength, &pBlobOrig);
									std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
									wchar_t origFileName[MAX_PATH];
									swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"vs");
									DMWritePatchFailure(pBlobOrig, origFileName);

									ID3DBlob* pBlobUAVArray;
									D3DCreateBlob(*pBytecodeSizeOut, &pBlobUAVArray);
									std::memcpy(pBlobUAVArray->GetBufferPointer(), pBytecodeOut->data(), pBlobUAVArray->GetBufferSize());
									wchar_t fileName[MAX_PATH];
									swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_UAVArray.txt", hash, L"vs");
									DMWritePatchFailure(pBlobUAVArray, fileName);
								}
							}
							else {
								LogDebug(" failed to create 2D UAV patched shader \n");
								ID3DBlob* pBlobOrig;
								D3DCreateBlob(BytecodeLength, &pBlobOrig);
								std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
								wchar_t origFileName[MAX_PATH];
								swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"vs");
								DMWritePatchFailure(pBlobOrig, origFileName);
							}
						}
						if (FAILED(hr))
						{
							hr = GetPassThroughOrigDevice1()->CreateVertexShader(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);
							if (FAILED(hr))
							{
								LogDebug(" failed to create orig shader - %i \n", hr);
								return hr;
							}
						}
					}
				}
				else {
					//just patch
					if (PatchD3D11ShaderDirectModeRasterizer(pShaderBytecode, BytecodeLength, G->StereoParamsReg, pBytecodeOut, pBytecodeSizeOut, nullptr, nullptr, nullptr, nullptr, containsRTArrayIndex ? -1 : maxReg, G->DMPerContextReg, contains2DUAV, vPosReg, G->raster_transform_every_ret))
					{
						//hr = (GetPassThroughOrigDevice1()->*OrigCreateShader)(pShaderBytecode, BytecodeLength, pClassLinkage, ppShader);
						hr = GetPassThroughOrigDevice1()->CreateVertexShader(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
						if (FAILED(hr))
						{
							LogDebug(" failed to create patched shader - %i \n", hr);
							ID3DBlob* pBlobOrig;
							D3DCreateBlob(BytecodeLength, &pBlobOrig);
							std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
							wchar_t origFileName[MAX_PATH];
							swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_Orig.txt", hash, L"vs");
							DMWritePatchFailure(pBlobOrig, origFileName);

							ID3DBlob* pBlob;
							D3DCreateBlob(*pBytecodeSizeOut, &pBlob);
							std::memcpy(pBlob->GetBufferPointer(), pBytecodeOut->data(), pBlob->GetBufferSize());
							wchar_t fileName[MAX_PATH];
							swprintf_s(fileName, MAX_PATH, L"%016llx-%ls.txt", hash, L"vs");
							DMWritePatchFailure(pBlob, fileName);
							return hr;
						}
					}
					else {
						LogDebug(" failed to patch shader \n");
						ID3DBlob* pBlobOrig;
						D3DCreateBlob(BytecodeLength, &pBlobOrig);
						std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
						wchar_t origFileName[MAX_PATH];
						swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_Orig.txt", hash, L"vs");
						DMWritePatchFailure(pBlobOrig, origFileName);
						if (contains2DUAV)
						{
							if (PatchD3D11ShaderDirectModeUAV(pShaderBytecode, BytecodeLength, pBytecodeOut, pBytecodeSizeOut))
							{
								hr = GetPassThroughOrigDevice1()->CreateVertexShader(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
								if (FAILED(hr)) {
									LogDebug(" failed to create 2D UAV patched shader - %i \n", hr);
									ID3DBlob* pBlobOrig;
									D3DCreateBlob(BytecodeLength, &pBlobOrig);
									std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
									wchar_t origFileName[MAX_PATH];
									swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"vs");
									DMWritePatchFailure(pBlobOrig, origFileName);

									ID3DBlob* pBlobUAVArray;
									D3DCreateBlob(*pBytecodeSizeOut, &pBlobUAVArray);
									std::memcpy(pBlobUAVArray->GetBufferPointer(), pBytecodeOut->data(), pBlobUAVArray->GetBufferSize());
									wchar_t fileName[MAX_PATH];
									swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_UAVArray.txt", hash, L"vs");
									DMWritePatchFailure(pBlobUAVArray, fileName);
								}
							}
							else {
								LogDebug(" failed to create 2D UAV patched shader \n");
								ID3DBlob* pBlobOrig;
								D3DCreateBlob(BytecodeLength, &pBlobOrig);
								std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
								wchar_t origFileName[MAX_PATH];
								swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"vs");
								DMWritePatchFailure(pBlobOrig, origFileName);
							}
						}
						if (FAILED(hr))
						{
							hr = GetPassThroughOrigDevice1()->CreateVertexShader(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);
							if (FAILED(hr))
							{
								LogDebug(" failed to create orig shader - %i \n", hr);
								return hr;
							}
						}
					}
				}
			}
			else
			{
				LogDebug(" hud \n");
				if (vPosIndex >= 0)
				{
					if (PatchD3D11ShaderDirectModeRasterizerHud(pShaderBytecode, BytecodeLength, G->StereoParamsReg, pBytecodeOut, pBytecodeSizeOut, &bytecodeOutHud, &bytecodeSizeOutHud, &bytecodeOutAutoScissor, &bytecodeSizeOutAutoScissor, containsRTArrayIndex ? - 1 : maxReg, G->DMPerContextReg, contains2DUAV, vPosReg, maxInputReg, &posMatrixRelAddress, G->raster_transform_every_ret))
					{
						hr = GetPassThroughOrigDevice1()->CreateVertexShader(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
						if (FAILED(hr)) {
							LogDebug(" failed to create patched shader - %i \n", hr);
							ID3DBlob* pBlobOrig;
							D3DCreateBlob(BytecodeLength, &pBlobOrig);
							std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
							wchar_t origFileName[MAX_PATH];
							swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_Orig.txt", hash, L"vs");
							DMWritePatchFailure(pBlobOrig, origFileName);

							ID3DBlob* pBlob;
							D3DCreateBlob(*pBytecodeSizeOut, &pBlob);
							std::memcpy(pBlob->GetBufferPointer(), pBytecodeOut->data(), pBlob->GetBufferSize());
							wchar_t fileName[MAX_PATH];
							swprintf_s(fileName, MAX_PATH, L"%016llx-%ls.txt", hash, L"vs");
							DMWritePatchFailure(pBlob, fileName);
							return hr;
						}
						hr = GetPassThroughOrigDevice1()->CreateVertexShader(bytecodeOutAutoScissor.data(), bytecodeSizeOutAutoScissor, pClassLinkage, &auto_scissor_shader);
						if (FAILED(hr)) {
							LogDebug(" failed to create auto_scissor_shader - %i \n", hr);
							ID3DBlob* pBlobOrig;
							D3DCreateBlob(BytecodeLength, &pBlobOrig);
							std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
							wchar_t origFileName[MAX_PATH];
							swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigAutoScissor.txt", hash, L"vs");
							DMWritePatchFailure(pBlobOrig, origFileName);

							scissorRectShaderPermitted = false;
							D3DCreateBlob(bytecodeSizeOutAutoScissor, &autoScissorBytecode);
							std::memcpy(autoScissorBytecode->GetBufferPointer(), bytecodeOutAutoScissor.data(), autoScissorBytecode->GetBufferSize());
							wchar_t fileName[MAX_PATH];
							swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_AutoScissor.txt", hash, L"vs");
							DMWritePatchFailure(autoScissorBytecode, fileName);
						}
						else {
							migotoResourceCount++;
							auto_scissor_output_signature_hash = autoScissorOutputSigHash(&output_signature, vPosIndex);
							if (G->hunting)
							{
								D3DCreateBlob(bytecodeSizeOutAutoScissor, &autoScissorBytecode);
								std::memcpy(autoScissorBytecode->GetBufferPointer(), bytecodeOutAutoScissor.data(), autoScissorBytecode->GetBufferSize());
							}
						}
						//migotoResourceCount++;
						hr = GetPassThroughOrigDevice1()->CreateVertexShader(bytecodeOutHud.data(), bytecodeSizeOutHud, pClassLinkage, &hud_vertex_shader);
						if (FAILED(hr)) {
							LogDebug(" failed to create patched shader hud - %i \n", hr);
							ID3DBlob* pBlobOrig;
							D3DCreateBlob(BytecodeLength, &pBlobOrig);
							std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
							wchar_t origFileName[MAX_PATH];
							swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigHud.txt", hash, L"vs");
							DMWritePatchFailure(pBlobOrig, origFileName);

							ID3DBlob* pHudBlob;
							D3DCreateBlob(bytecodeSizeOutHud, &pHudBlob);
							std::memcpy(pHudBlob->GetBufferPointer(), bytecodeOutHud.data(), pHudBlob->GetBufferSize());
							wchar_t fileName[MAX_PATH];
							swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_Hud.txt", hash, L"vs");
							DMWritePatchFailure(pHudBlob, fileName);
						}
						else {
							migotoResourceCount++;
							if (G->hunting)
							{
								D3DCreateBlob(bytecodeSizeOutHud, &hudBytecode);
								std::memcpy(hudBytecode->GetBufferPointer(), bytecodeOutHud.data(), hudBytecode->GetBufferSize());
							}
						}
					}
					else {
						LogDebug(" failed to patch shader \n");
						ID3DBlob* pBlobOrig;
						D3DCreateBlob(BytecodeLength, &pBlobOrig);
						std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
						wchar_t origFileName[MAX_PATH];
						swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_Orig.txt", hash, L"vs");
						DMWritePatchFailure(pBlobOrig, origFileName);
						scissorRectShaderPermitted = false;
						if (contains2DUAV)
						{
							if (PatchD3D11ShaderDirectModeUAV(pShaderBytecode, BytecodeLength, pBytecodeOut, pBytecodeSizeOut))
							{
								hr = GetPassThroughOrigDevice1()->CreateVertexShader(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
								if (FAILED(hr)) {
									LogDebug(" failed to create 2D UAV patched shader - %i \n", hr);
									ID3DBlob* pBlobOrig;
									D3DCreateBlob(BytecodeLength, &pBlobOrig);
									std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
									wchar_t origFileName[MAX_PATH];
									swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"vs");
									DMWritePatchFailure(pBlobOrig, origFileName);

									ID3DBlob* pBlobUAVArray;
									D3DCreateBlob(*pBytecodeSizeOut, &pBlobUAVArray);
									std::memcpy(pBlobUAVArray->GetBufferPointer(), pBytecodeOut->data(), pBlobUAVArray->GetBufferSize());
									wchar_t fileName[MAX_PATH];
									swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_UAVArray.txt", hash, L"vs");
									DMWritePatchFailure(pBlobUAVArray, fileName);
								}
							}
							else {
								LogDebug(" failed to create 2D UAV patched shader \n");
								ID3DBlob* pBlobOrig;
								D3DCreateBlob(BytecodeLength, &pBlobOrig);
								std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
								wchar_t origFileName[MAX_PATH];
								swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"vs");
								DMWritePatchFailure(pBlobOrig, origFileName);
							}
						}
						if (FAILED(hr))
						{
							hr = GetPassThroughOrigDevice1()->CreateVertexShader(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);
							if (FAILED(hr))
							{
								LogDebug(" failed to create orig shader - %i \n", hr);
								return hr;
							}
						}
					}

				}
				else {
				
					if (PatchD3D11ShaderDirectModeRasterizerHud(pShaderBytecode, BytecodeLength, G->StereoParamsReg, pBytecodeOut, pBytecodeSizeOut, &bytecodeOutHud, &bytecodeSizeOutHud, nullptr, nullptr, containsRTArrayIndex ? -1: maxReg, G->DMPerContextReg, contains2DUAV, vPosReg, maxInputReg, &posMatrixRelAddress, G->raster_transform_every_ret))
					{
						hr = GetPassThroughOrigDevice1()->CreateVertexShader(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
						if (FAILED(hr)) {
							LogDebug(" failed to create patched shader - %i \n", hr);
							ID3DBlob* pBlobOrig;
							D3DCreateBlob(BytecodeLength, &pBlobOrig);
							std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
							wchar_t origFileName[MAX_PATH];
							swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_Orig.txt", hash, L"vs");
							DMWritePatchFailure(pBlobOrig, origFileName);

							ID3DBlob* pBlob;
							D3DCreateBlob(*pBytecodeSizeOut, &pBlob);
							std::memcpy(pBlob->GetBufferPointer(), pBytecodeOut->data(), pBlob->GetBufferSize());
							wchar_t fileName[MAX_PATH];
							swprintf_s(fileName, MAX_PATH, L"%016llx-%ls.txt", hash, L"vs");
							DMWritePatchFailure(pBlob, fileName);
							return hr;
						}
						//migotoResourceCount++;
						hr = GetPassThroughOrigDevice1()->CreateVertexShader(bytecodeOutHud.data(), bytecodeSizeOutHud, pClassLinkage, &hud_vertex_shader);
						if (FAILED(hr)) {
							LogDebug(" failed to create patched shader hud - %i \n", hr);
							ID3DBlob* pBlobOrig;
							D3DCreateBlob(BytecodeLength, &pBlobOrig);
							std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
							wchar_t origFileName[MAX_PATH];
							swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigHud.txt", hash, L"vs");
							DMWritePatchFailure(pBlobOrig, origFileName);

							ID3DBlob* pHudBlob;
							D3DCreateBlob(bytecodeSizeOutHud, &pHudBlob);
							std::memcpy(pHudBlob->GetBufferPointer(), bytecodeOutHud.data(), pHudBlob->GetBufferSize());
							wchar_t fileName[MAX_PATH];
							swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_Hud.txt", hash, L"vs");
							DMWritePatchFailure(pHudBlob, fileName);
						}
						else {
							//ID3DBlob* pHudBlob;
							//D3DCreateBlob(bytecodeSizeOutHud, &pHudBlob);
							//std::memcpy(pHudBlob->GetBufferPointer(), bytecodeOutHud.data(), pHudBlob->GetBufferSize());
							//wchar_t fileName[MAX_PATH];
							//swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_Hud.txt", hash, L"vs");
							//DMWritePatchFailure(pHudBlob, fileName);
							migotoResourceCount++;
							if (G->hunting)
							{
								D3DCreateBlob(bytecodeSizeOutHud, &hudBytecode);
								std::memcpy(hudBytecode->GetBufferPointer(), bytecodeOutHud.data(), hudBytecode->GetBufferSize());
							}
						}
					}
					else {
						LogDebug(" failed to patch shader \n");
						ID3DBlob* pBlobOrig;
						D3DCreateBlob(BytecodeLength, &pBlobOrig);
						std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
						wchar_t origFileName[MAX_PATH];
						swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_Orig.txt", hash, L"vs");
						DMWritePatchFailure(pBlobOrig, origFileName);
						if (contains2DUAV)
						{
							if (PatchD3D11ShaderDirectModeUAV(pShaderBytecode, BytecodeLength, pBytecodeOut, pBytecodeSizeOut))
							{
								hr = GetPassThroughOrigDevice1()->CreateVertexShader(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
								if (FAILED(hr)) {
									LogDebug(" failed to create 2D UAV patched shader - %i \n", hr);
									ID3DBlob* pBlobOrig;
									D3DCreateBlob(BytecodeLength, &pBlobOrig);
									std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
									wchar_t origFileName[MAX_PATH];
									swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"vs");
									DMWritePatchFailure(pBlobOrig, origFileName);

									ID3DBlob* pBlobUAVArray;
									D3DCreateBlob(*pBytecodeSizeOut, &pBlobUAVArray);
									std::memcpy(pBlobUAVArray->GetBufferPointer(), pBytecodeOut->data(), pBlobUAVArray->GetBufferSize());
									wchar_t fileName[MAX_PATH];
									swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_UAVArray.txt", hash, L"vs");
									DMWritePatchFailure(pBlobUAVArray, fileName);
								}
							}
							else {
								LogDebug(" failed to create 2D UAV patched shader \n");
								ID3DBlob* pBlobOrig;
								D3DCreateBlob(BytecodeLength, &pBlobOrig);
								std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
								wchar_t origFileName[MAX_PATH];
								swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"vs");
								DMWritePatchFailure(pBlobOrig, origFileName);
							}
						}
						if (FAILED(hr))
						{
							hr = GetPassThroughOrigDevice1()->CreateVertexShader(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);
							if (FAILED(hr))
							{
								LogDebug(" failed to create orig shader - %i \n", hr);
								return hr;
							}
						}
					}

				}
			}
			hr = GetPassThroughOrigDevice1()->CreateVertexShader(pShaderBytecode, BytecodeLength, pClassLinkage, &pNonTransformShader);
			if (FAILED(hr))
			{
				LogDebug(" failed to create non transform shader - %i \n", hr);
				return hr;
			}
			migotoResourceCount++;
		}
		else {
			if (contains2DUAV)
			{
				if (PatchD3D11ShaderDirectModeUAV(pShaderBytecode, BytecodeLength, pBytecodeOut, pBytecodeSizeOut))
				{
					hr = GetPassThroughOrigDevice1()->CreateVertexShader(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
					if (FAILED(hr)) {
						LogDebug(" failed to create 2D UAV patched shader - %i \n", hr);
						ID3DBlob* pBlobOrig;
						D3DCreateBlob(BytecodeLength, &pBlobOrig);
						std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
						wchar_t origFileName[MAX_PATH];
						swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"vs");
						DMWritePatchFailure(pBlobOrig, origFileName);

						ID3DBlob* pBlobUAVArray;
						D3DCreateBlob(*pBytecodeSizeOut, &pBlobUAVArray);
						std::memcpy(pBlobUAVArray->GetBufferPointer(), pBytecodeOut->data(), pBlobUAVArray->GetBufferSize());
						wchar_t fileName[MAX_PATH];
						swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_UAVArray.txt", hash, L"vs");
						DMWritePatchFailure(pBlobUAVArray, fileName);
					}
				}
				else {
					LogDebug(" failed to create 2D UAV patched shader \n");
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"vs");
					DMWritePatchFailure(pBlobOrig, origFileName);
				}
			}
			if (FAILED(hr))
			{
				hr = GetPassThroughOrigDevice1()->CreateVertexShader(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);
				if (FAILED(hr))
				{
					LogDebug(" failed to create orig shader - %i \n", hr);
					return hr;
				}
			}
		}
	*ppShaderWrapper = new HackerVertexShader(this, pRealShader, pOrigShader, pNonTransformShader, hash, shaderFix, false, *ppShaderOverride, pInfoText, scissorRectShaderPermitted, auto_scissor_shader, autoScissorBytecode, vPosReg, vPosIndex, maxReg, containsRTArrayIndex ,&output_signature, &auto_scissor_output_signature_hash, nullptr, &matrices, &matrixDefs, &cbPosRelAddressMatrices, &posMatrixRelAddress, &vPosXYScaled, &vPosMatrix, &vPosMatrixInfo, vPosMatrixDP4, vPosMatrixStandardPattern, vPosMatrixFound , maxInputReg, hud_vertex_shader, hudBytecode, &bound2DTextures, pBound2DTexturesOrig, &uavs, pUAVsOrig, contains2DUAV);
	return hr;
}
template <class ID3D11Shader,
	HRESULT(__stdcall ID3D11Device::*OrigCreateShader)(THIS_
		__in const void *pShaderBytecode,
		__in SIZE_T BytecodeLength,
		__in_opt ID3D11ClassLinkage *pClassLinkage,
		__out_opt ID3D11Shader **ppShader)>
	static HRESULT patchedShaderRegex(HackerDeviceDirectMode *pHackerDeviceDirectMode, UINT64 hash, const void * pShaderBytecode, SIZE_T BytecodeLength, bool all_dm, ID3D11ClassLinkage *pClassLinkage, std::vector<byte> *pPatchedBytecode, ShaderByteCode *pBytecodeOut, SIZE_T *pBytecodeSizeOut, const wchar_t *shaderType, ID3D11Shader **ppRealShader, ShaderRegexCache regexRes, bool contains2DUAV, Geo11GPShaderCaches* pShaderCache)
{
	if (regexRes == ShaderRegexCache::NO_CACHE)
	{
		if (!pHackerDeviceDirectMode->PostShaderRegexDMPatching(all_dm, pPatchedBytecode, pBytecodeOut, pBytecodeSizeOut, shaderType, contains2DUAV))
		{
			*pBytecodeSizeOut = pPatchedBytecode->size();
			pBytecodeOut->resize(*pBytecodeSizeOut / 4);
			std::memcpy(pBytecodeOut->data(), pPatchedBytecode->data(), *pBytecodeSizeOut);
		}
		if (pShaderCache->GPShaderCacheDM)
			save_shader_regex_cache_bin(hash, shaderType, pBytecodeOut->data(), *pBytecodeSizeOut, pShaderCache);
		else
			save_shader_regex_cache_bin(hash, shaderType, pBytecodeOut->data(), *pBytecodeSizeOut, G->SHADER_CACHE_PATH_DM);
	}
	else if (contains2DUAV) {
		if (PatchD3D11ShaderDirectModeUAV(pPatchedBytecode->data(), pPatchedBytecode->size(), pBytecodeOut, pBytecodeSizeOut)) {
			if (pShaderCache->GPShaderCacheDM)
				save_shader_regex_cache_bin(hash, shaderType, pBytecodeOut->data(), *pBytecodeSizeOut, pShaderCache);
			else
				save_shader_regex_cache_bin(hash, shaderType, pBytecodeOut->data(), *pBytecodeSizeOut, G->SHADER_CACHE_PATH_DM);
		}
		else
		{
			LogDebug(" failed to create 2D UAV patched shader \n");
			ID3DBlob* pBlobOrig;
			D3DCreateBlob(BytecodeLength, &pBlobOrig);
			std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
			wchar_t origFileName[MAX_PATH];
			swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, shaderType);
			pHackerDeviceDirectMode->DMWritePatchFailure(pBlobOrig, origFileName);

			*pBytecodeSizeOut = pPatchedBytecode->size();
			pBytecodeOut->resize(*pBytecodeSizeOut / 4);
			std::memcpy(pBytecodeOut->data(), pPatchedBytecode->data(), *pBytecodeSizeOut);
		}
	}
	else {
		*pBytecodeSizeOut = pPatchedBytecode->size();
		pBytecodeOut->resize(*pBytecodeSizeOut / 4);
		std::memcpy(pBytecodeOut->data(), pPatchedBytecode->data(), *pBytecodeSizeOut);
	}
	HRESULT hr = (pHackerDeviceDirectMode->GetPassThroughOrigDevice1()->*OrigCreateShader)(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, ppRealShader);
	if (FAILED(hr))
	{
		ID3DBlob* pBlobOrig;
		D3DCreateBlob(BytecodeLength, &pBlobOrig);
		std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
		wchar_t origFileName[MAX_PATH];
		swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigShaderRegex.txt", hash, shaderType);
		pHackerDeviceDirectMode->DMWritePatchFailure(pBlobOrig, origFileName);

		LogDebug(" failed to create shader regex patched shader - %i \n", hr);
		ID3DBlob *pBlob;
		D3DCreateBlob(*pBytecodeSizeOut, &pBlob);
		std::memcpy(pBlob->GetBufferPointer(), pBytecodeOut->data(), pBlob->GetBufferSize());
		wchar_t fileName[MAX_PATH];
		swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_ShaderRegex.txt", hash, shaderType);
		pHackerDeviceDirectMode->DMWritePatchFailure(pBlob, fileName);	
	}
	return hr;
}
HRESULT HackerDeviceDirectMode::ProcessShaderNotFoundInShaderFixesPixel(UINT64 hash, const void * pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage * pClassLinkage, ShaderOverride **ppShaderOverride, ShaderByteCode *pBytecodeOut,
	SIZE_T *pBytecodeSizeOut, bool *pDeferPatch, std::wstring* pInfoText, HackerPixelShader ** ppShaderWrapper)
{
	HRESULT hr = E_FAIL;
	ID3D11PixelShader *pRealShader = nullptr;
	ID3D11PixelShader* pOrigShader = nullptr;

	std::vector<UINT> bound2DTextures;
	std::vector<std::pair<UINT, UAVAccess>> uavs;

	std::vector<UINT> bound2DTexturesOrig;
	std::vector<std::pair<UINT, UAVAccess>> uavsOrig;
	std::vector<UINT>* pBound2DTexturesOrig = nullptr;// &bound2DTexturesOrig;
	std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig = nullptr;// &uavsOrig;

	bool contains2DUAV = false;
	int vPosReg = -1;
	bool scissorRectShaderPermitted = G->dm_auto_scissor_rect;
	ID3D11PixelShader *auto_scissor_shader = nullptr;
	ID3DBlob *autoScissorBytecode = nullptr;
	bool shaderFix = false;

	std::string model;
	//std::wstring infoText = L"";
	bool all_dm = false;
	std::vector<byte> patchedBytecode;
	ShaderRegexCache regexRes;
	bool deferred_replacement_async_posted = false;

	std::vector<UINT> outputTargetRegs;
	int outputDepthReg = -1;
	bool uniformTargets = false;
	bool uniformDepth = false;
	//if (hash == 9622965019835083313)
	//{
	//	LogInfo("9622965019835083313 \n");
	//}

	bool targets = false;
	if (G->dm_auto_convergence > 0 || G->dm_hud_detection > 0)
		targets = true;

	if (!shader_regex_groups.empty())
	{
		if ((G->shader_regex_patch_mode == 3 || G->shader_regex_patch_mode == 5) && ShaderReplacementRegExAsync(pShaderBytecode, BytecodeLength, hash, ppShaderOverride, L"ps", &model, pInfoText, &patchedBytecode, &all_dm, &regexRes, &G->ps_regex_in_process, &deferred_replacement_async_posted, &G->GP.GPPSShaderCache))
		{
			if (regexRes == ShaderRegexCache::NO_CACHE)
			{
				if (G->dm_auto_scissor_rect)
					DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, targets ? &outputTargetRegs : nullptr, targets ? &outputDepthReg : nullptr, targets ? &uniformTargets : nullptr, targets ? &uniformDepth : nullptr, &vPosReg);
				else
					DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, targets ? &outputTargetRegs : nullptr, targets ? &outputDepthReg : nullptr, targets ? &uniformTargets : nullptr, targets ? &uniformDepth : nullptr);

				ShaderReplacementRegExAsync(pShaderBytecode, BytecodeLength, hash, L"ps", &G->ps_regex_in_process, &G->GP.GPPSShaderCache);
			}
			else {
				LogDebug(" Process pixel shader, regex \n");
				if (G->dm_auto_scissor_rect)
					DMShaderReflection(patchedBytecode.data(), patchedBytecode.size(), &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, targets ? &outputTargetRegs : nullptr, targets ? &outputDepthReg : nullptr, targets ? &uniformTargets : nullptr, targets ? &uniformDepth : nullptr,  &vPosReg);
				else
					DMShaderReflection(patchedBytecode.data(), patchedBytecode.size(), &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, targets ? &outputTargetRegs : nullptr, targets ? &outputDepthReg : nullptr, targets ? &uniformTargets : nullptr, targets ? &uniformDepth : nullptr);

				hr = patchedShaderRegex<ID3D11PixelShader, &ID3D11Device::CreatePixelShader>(this, hash, pShaderBytecode, BytecodeLength, all_dm, pClassLinkage, &patchedBytecode, pBytecodeOut, pBytecodeSizeOut, L"ps", &pRealShader, regexRes, contains2DUAV, &G->GP.GPPSShaderCache);
				if (FAILED(hr))
					return hr;

				pBound2DTexturesOrig = &bound2DTexturesOrig;
				pUAVsOrig = &uavsOrig;

				pOrigShader = KeepOriginalShader<ID3D11PixelShader, &HackerDeviceDirectMode::CreateOriginalPixelShader>
					(hash, *ppShaderOverride, L"ps", pShaderBytecode, BytecodeLength, pClassLinkage, &pBound2DTexturesOrig, &pUAVsOrig);

				shaderFix = true;
				scissorRectShaderPermitted = false;

				*ppShaderWrapper = new HackerPixelShader(this, pRealShader, pOrigShader, hash, shaderFix, false, *ppShaderOverride, pInfoText, scissorRectShaderPermitted, auto_scissor_shader, autoScissorBytecode, vPosReg, &bound2DTextures, pBound2DTexturesOrig, &uavs, pUAVsOrig, contains2DUAV, &outputTargetRegs, outputDepthReg, uniformTargets, uniformDepth);
				(*ppShaderWrapper)->deferred_replacement_processed = true;
				(*ppShaderWrapper)->deferred_replacement_async_posted = deferred_replacement_async_posted;
				return hr;
			}
		}else if (G->shader_regex_patch_mode == 1 && ShaderReplacementRegEx(pShaderBytecode, BytecodeLength, hash, ppShaderOverride, L"ps", &model, pInfoText, &patchedBytecode, &all_dm, &regexRes, &G->GP.GPPSShaderCache))
		{
			LogDebug(" Process pixel shader, regex \n");
			if (G->dm_auto_scissor_rect)
				DMShaderReflection(patchedBytecode.data(), patchedBytecode.size(), &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, targets ? &outputTargetRegs : nullptr, targets ? &outputDepthReg : nullptr, targets ? &uniformTargets : nullptr, targets ? &uniformDepth : nullptr , &vPosReg);
			else
				DMShaderReflection(patchedBytecode.data(), patchedBytecode.size(), &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, targets ? &outputTargetRegs : nullptr, targets ? &outputDepthReg : nullptr, targets ? &uniformTargets : nullptr, targets ? &uniformDepth : nullptr);

			if (contains2DUAV) {
				if (PatchD3D11ShaderDirectModeUAV(patchedBytecode.data(), patchedBytecode.size(), pBytecodeOut, pBytecodeSizeOut)) {
					if (G->GP.GPPSShaderCache.GPShaderCacheDMNew)
						save_shader_regex_cache_bin(hash, L"ps", pBytecodeOut->data(), *pBytecodeSizeOut, &G->GP.GPPSShaderCache);
					else
						save_shader_regex_cache_bin(hash, L"ps", pBytecodeOut->data(), *pBytecodeSizeOut, G->SHADER_CACHE_PATH_DM);
				}
				else
				{
					LogDebug(" failed to create 2D UAV patched shader \n");
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"ps");
					DMWritePatchFailure(pBlobOrig, origFileName);

					*pBytecodeSizeOut = patchedBytecode.size();
					pBytecodeOut->resize(*pBytecodeSizeOut / 4);
					std::memcpy(pBytecodeOut->data(), patchedBytecode.data(), *pBytecodeSizeOut);
				}
			}
			else {
				*pBytecodeSizeOut = patchedBytecode.size();
				pBytecodeOut->resize(*pBytecodeSizeOut / 4);
				std::memcpy(pBytecodeOut->data(), patchedBytecode.data(), *pBytecodeSizeOut);
			}
			HRESULT hr = GetPassThroughOrigDevice1()->CreatePixelShader(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
			if (FAILED(hr))
			{
				ID3DBlob* pBlobOrig;
				D3DCreateBlob(BytecodeLength, &pBlobOrig);
				std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
				wchar_t origFileName[MAX_PATH];
				swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigShaderRegex.txt", hash, L"ps");
				DMWritePatchFailure(pBlobOrig, origFileName);

				LogDebug(" failed to create shader regex patched shader - %i \n", hr);
				ID3DBlob* pBlob;
				D3DCreateBlob(*pBytecodeSizeOut, &pBlob);
				std::memcpy(pBlob->GetBufferPointer(), pBytecodeOut->data(), pBlob->GetBufferSize());
				wchar_t fileName[MAX_PATH];
				swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_ShaderRegex.txt", hash, L"ps");
				DMWritePatchFailure(pBlob, fileName);
				return hr;
			}
			pBound2DTexturesOrig = &bound2DTexturesOrig;
			pUAVsOrig = &uavsOrig;

			pOrigShader = KeepOriginalShader<ID3D11PixelShader, &HackerDeviceDirectMode::CreateOriginalPixelShader>
				(hash, *ppShaderOverride, L"ps", pShaderBytecode, BytecodeLength, pClassLinkage, &pBound2DTexturesOrig, &pUAVsOrig);

			shaderFix = true;
			scissorRectShaderPermitted = false;

			*ppShaderWrapper = new HackerPixelShader(this, pRealShader, pOrigShader, hash, shaderFix, false, *ppShaderOverride, pInfoText, scissorRectShaderPermitted, auto_scissor_shader, autoScissorBytecode, vPosReg, &bound2DTextures, pBound2DTexturesOrig, &uavs, pUAVsOrig, contains2DUAV, &outputTargetRegs, outputDepthReg, uniformTargets, uniformDepth);
			return hr;
		}
		else {
			if (G->dm_auto_scissor_rect)
				DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, targets ? &outputTargetRegs : nullptr, targets ? &outputDepthReg : nullptr, targets ? &uniformTargets : nullptr, targets ? &uniformDepth : nullptr , &vPosReg);
			else
				DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, targets ? &outputTargetRegs : nullptr, targets ? &outputDepthReg : nullptr, targets ? &uniformTargets : nullptr, targets ? &uniformDepth : nullptr);
		}
	}
	else {
		if (G->dm_auto_scissor_rect)
			DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, targets ? &outputTargetRegs : nullptr, targets ? &outputDepthReg : nullptr, targets ? &uniformTargets : nullptr, targets ? &uniformDepth : nullptr, &vPosReg);
		else
			DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, targets ? &outputTargetRegs : nullptr, targets ? &outputDepthReg : nullptr, targets ? &uniformTargets : nullptr, targets ? &uniformDepth : nullptr);
	}
	//if (G->shader_regex_patch_mode == 1 && ShaderReplacementRegEx(pShaderBytecode, BytecodeLength, hash, ppShaderOverride, L"ps", &model, pInfoText, &patchedBytecode, &all_dm, &regexRes))
	//{
	//	LogDebug(" Process pixel shader, regex \n");
	//	if (G->dm_auto_scissor_rect)
	//		DMShaderReflection(patchedBytecode.data(), patchedBytecode.size(), &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, &vPosReg);
	//	else
	//		DMShaderReflection(patchedBytecode.data(), patchedBytecode.size(), &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg);
	//	
	//	hr = patchedShaderRegex<ID3D11PixelShader, &ID3D11Device::CreatePixelShader>(this, hash, pShaderBytecode, BytecodeLength, all_dm, pClassLinkage, &patchedBytecode, pBytecodeOut, pBytecodeSizeOut, L"ps", &pRealShader, regexRes, contains2DUAV);
	//	if (FAILED(hr))
	//		return hr;

	//	pOrigShader = KeepOriginalShader<ID3D11PixelShader, &HackerDeviceDirectMode::CreateOriginalPixelShader>
	//		(hash, *ppShaderOverride, L"ps", pShaderBytecode, BytecodeLength, pClassLinkage);

	//	shaderFix = true;
	//	scissorRectShaderPermitted = false;
	//}
	//else {
		//if (G->dm_auto_scissor_rect)
		//	DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, &vPosReg);
		//else
		//	DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg);

		if (contains2DUAV)
		{
			if (PatchD3D11ShaderDirectModeUAV(pShaderBytecode, BytecodeLength, pBytecodeOut, pBytecodeSizeOut))
			{
				hr = GetPassThroughOrigDevice1()->CreatePixelShader(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
				if (FAILED(hr)) {
					LogDebug("Failed to create 2D UAV patched pixel shader \n");
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"ps");
					DMWritePatchFailure(pBlobOrig, origFileName);

					ID3DBlob* pBlobUAVArray;
					D3DCreateBlob(*pBytecodeSizeOut, &pBlobUAVArray);
					std::memcpy(pBlobUAVArray->GetBufferPointer(), pBytecodeOut->data(), pBlobUAVArray->GetBufferSize());
					wchar_t fileName[MAX_PATH];
					swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_UAVArray.txt", hash, L"ps");
					DMWritePatchFailure(pBlobUAVArray, fileName);
				}
			}
			else {
				LogDebug("Failed to create 2D UAV patched pixel shader \n");
				ID3DBlob* pBlobOrig;
				D3DCreateBlob(BytecodeLength, &pBlobOrig);
				std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
				wchar_t origFileName[MAX_PATH];
				swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"ps");
				DMWritePatchFailure(pBlobOrig, origFileName);
			}
		}
		if (FAILED(hr))
		{
			hr = GetPassThroughOrigDevice1()->CreatePixelShader(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);
			if (FAILED(hr)) {
				LogDebug("Failed to create original pixel shader \n");
				return hr;
			}
		}

			
			if (vPosReg >= 0)
			{
				ShaderByteCode bytecodeOutAutoScissor;
				SIZE_T bytecodeSizeOutAutoScissor = 0;
				if (AutoScissorPassthroughD3D11PS(pShaderBytecode, BytecodeLength, &bytecodeOutAutoScissor, &bytecodeSizeOutAutoScissor, 0, 0, nullptr, true))
				{
					hr = GetPassThroughOrigDevice1()->CreatePixelShader(bytecodeOutAutoScissor.data(), bytecodeSizeOutAutoScissor, pClassLinkage, &auto_scissor_shader);
					if (FAILED(hr)) {
						LogDebug(" failed to create pixel auto_scissor_shader - %i \n", hr);
						scissorRectShaderPermitted = false;
						ID3DBlob* pBlobOrig;
						D3DCreateBlob(BytecodeLength, &pBlobOrig);
						std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
						wchar_t origFileName[MAX_PATH];
						swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigAutoScissor.txt", hash, L"ps");
						DMWritePatchFailure(pBlobOrig, origFileName);

						ID3DBlob* autoScissorBytecode = nullptr;
						D3DCreateBlob(bytecodeSizeOutAutoScissor, &autoScissorBytecode);
						std::memcpy(autoScissorBytecode->GetBufferPointer(), bytecodeOutAutoScissor.data(), autoScissorBytecode->GetBufferSize());
						wchar_t fileName[MAX_PATH];
						swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_AutoScissor.txt", hash, L"ps");
						DMWritePatchFailure(autoScissorBytecode, fileName);
					}
					else {
						migotoResourceCount++;
						if (G->hunting)
						{
							D3DCreateBlob(bytecodeSizeOutAutoScissor, &autoScissorBytecode);
							std::memcpy(autoScissorBytecode->GetBufferPointer(), bytecodeOutAutoScissor.data(), autoScissorBytecode->GetBufferSize());
						}
					}
				}
				else {
					LogDebug(" failed to patch pixel auto_scissor_shader \n");
					scissorRectShaderPermitted = false;
				}
			}
			else {
				if (G->dm_auto_scissor_rect)
					*pDeferPatch = true;
				//if (uavsReadWrite.size () > 0)
					//ParseD3D11Shader(pShaderBytecode, BytecodeLength, L"ps", &uavsRead, &uavsWrite, &uavsReadWrite);
			}
		
	//}
		/*if (outputTargetRegs.size() > 0 && uniformTargets)
		{
			ID3DBlob* pBlobOrig;
			D3DCreateBlob(BytecodeLength, &pBlobOrig);
			std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
			wchar_t origFileName[MAX_PATH];
			swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_UniformTargets.txt", hash, L"ps");
			DMWritePatchFailure(pBlobOrig, origFileName);
		}*/
	*ppShaderWrapper = new HackerPixelShader(this, pRealShader, pOrigShader, hash, shaderFix, false, *ppShaderOverride, pInfoText, scissorRectShaderPermitted, auto_scissor_shader, autoScissorBytecode, vPosReg, &bound2DTextures, pBound2DTexturesOrig, &uavs, pUAVsOrig, contains2DUAV, &outputTargetRegs, outputDepthReg, uniformTargets, uniformDepth);
	return hr;
}
template<class ID3D11Shader, class HackerShader,
	HRESULT(__stdcall ID3D11Device::* OrigCreateShader)(THIS_
		__in const void* pShaderBytecode,
		__in SIZE_T BytecodeLength,
		__in_opt ID3D11ClassLinkage* pClassLinkage,
		__out_opt ID3D11Shader** ppShader), 
	HRESULT(HackerDeviceDirectMode::* CreateOriginalShader)(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11Shader** ppShader, std::vector<UINT>* boundResources, std::vector<std::pair<UINT, UAVAccess>>* uavs)
>
static HRESULT ProcessShaderNotFoundInShaderFixesHullDomain(HackerDeviceDirectMode* pDevice, const wchar_t* shaderType, UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ShaderOverride** ppShaderOverride, ShaderByteCode* pBytecodeOut,
	SIZE_T* pBytecodeSizeOut, bool* pDeferPatch, std::wstring *pInfoText, HackerShader** ppShaderWrapper, int CBNumber, std::vector<UINT64> *pInProcess,  Geo11GPShaderCaches *pShaderCache)
{
	HRESULT hr = E_FAIL;
	ID3D11Shader* pRealShader = nullptr;
	ID3D11Shader* pOrigShader = nullptr;
	ID3D11Shader* pNonTransformShader = nullptr;
	LogDebug(" create rasterizer shader \n");
	//std::wstring infoText = L"";
	ShaderByteCode bytecodeOutAutoScissor;
	SIZE_T bytecodeSizeOutAutoScissor = 0;
	ID3D11Shader* auto_scissor_shader = nullptr;
	ID3DBlob* autoScissorBytecode = nullptr;
	int vPosReg = -1;
	int vPosIndex = -1;
	int maxReg = -1;
	bool containsRTArrayIndex = false;
	bool scissorRectShaderPermitted = G->dm_auto_scissor_rect;

	std::vector<UINT> bound2DTextures;
	std::vector<std::pair<UINT, UAVAccess>> uavs;

	std::vector<UINT> bound2DTexturesOrig;
	std::vector<std::pair<UINT, UAVAccess>> uavsOrig;
	std::vector<UINT>* pBound2DTexturesOrig = nullptr;// &bound2DTexturesOrig;
	std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig = nullptr;// &uavsOrig;

	bool contains2DUAV = false;
	std::vector<output_param> output_signature;
	std::size_t auto_scissor_output_signature_hash;
	std::string model;
	bool shaderFix = false;
	bool all_dm = false;
	std::vector<byte> patchedBytecode;
	ShaderRegexCache regexCacheRes;
	bool deferred_replacement_async_posted = false;
	if (!shader_regex_groups.empty())
	{
		if ((G->shader_regex_patch_mode == 3 || G->shader_regex_patch_mode == 5) && pDevice->ShaderReplacementRegExAsync(pShaderBytecode, BytecodeLength, hash, ppShaderOverride, shaderType, &model, pInfoText, &patchedBytecode, &all_dm, &regexCacheRes, pInProcess,  &deferred_replacement_async_posted, pShaderCache))
		{
			if (regexCacheRes == ShaderRegexCache::NO_CACHE)
			{
				if (G->dm_auto_scissor_rect)
					DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, &output_signature, &vPosReg, &vPosIndex, &maxReg, &containsRTArrayIndex);
				else
					DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex);
				pDevice->ShaderReplacementRegExAsyncRasterizer(pShaderBytecode, BytecodeLength, hash, shaderType, pInProcess,  maxReg, vPosReg, containsRTArrayIndex, CBNumber, pShaderCache);
			}
			else {
				DMShaderReflection(patchedBytecode.data(), patchedBytecode.size(), &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg);
				if (contains2DUAV) {
					if (PatchD3D11ShaderDirectModeUAV(patchedBytecode.data(), patchedBytecode.size(), pBytecodeOut, pBytecodeSizeOut)) {
						if (pShaderCache->GPShaderCacheDM)
							save_shader_regex_cache_bin(hash, shaderType, pBytecodeOut->data(), *pBytecodeSizeOut, pShaderCache);
						else
							save_shader_regex_cache_bin(hash, shaderType, pBytecodeOut->data(), *pBytecodeSizeOut, G->SHADER_CACHE_PATH_DM);
					}
					else
					{
						LogDebug(" failed to create 2D UAV patched shader \n");
						ID3DBlob* pBlobOrig;
						D3DCreateBlob(BytecodeLength, &pBlobOrig);
						std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
						wchar_t origFileName[MAX_PATH];
						swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, shaderType);
						pDevice->DMWritePatchFailure(pBlobOrig, origFileName);

						*pBytecodeSizeOut = patchedBytecode.size();
						pBytecodeOut->resize(*pBytecodeSizeOut / 4);
						std::memcpy(pBytecodeOut->data(), patchedBytecode.data(), *pBytecodeSizeOut);
					}
				}
				else {
					*pBytecodeSizeOut = patchedBytecode.size();
					pBytecodeOut->resize(*pBytecodeSizeOut / 4);
					std::memcpy(pBytecodeOut->data(), patchedBytecode.data(), *pBytecodeSizeOut);
				}
				hr = (pDevice->GetPassThroughOrigDevice1()->*OrigCreateShader)(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
				if (FAILED(hr))
				{
					LogDebug(" failed to create shader regex patched shader - %i \n", hr);
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigShaderRegEx.txt", hash, shaderType);
					pDevice->DMWritePatchFailure(pBlobOrig, origFileName);

					ID3DBlob* pBlob;
					D3DCreateBlob(*pBytecodeSizeOut, &pBlob);
					std::memcpy(pBlob->GetBufferPointer(), pBytecodeOut->data(), pBlob->GetBufferSize());
					wchar_t fileName[MAX_PATH];
					swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_ShaderRegEx.txt", hash, shaderType);
					pDevice->DMWritePatchFailure(pBlob, fileName);

					return hr;
				}
				pBound2DTexturesOrig = &bound2DTexturesOrig;
				pUAVsOrig = &uavsOrig;

				pOrigShader = pDevice->KeepOriginalShader<ID3D11Shader, CreateOriginalShader>
					(hash, *ppShaderOverride, shaderType, pShaderBytecode, BytecodeLength, pClassLinkage, &pBound2DTexturesOrig, &pUAVsOrig);

				shaderFix = true;
				scissorRectShaderPermitted = false;
				*ppShaderWrapper = new HackerShader(pDevice, pRealShader, pOrigShader, pNonTransformShader, hash, shaderFix, false, *ppShaderOverride, pInfoText, scissorRectShaderPermitted, auto_scissor_shader, autoScissorBytecode, vPosReg, vPosIndex, maxReg, containsRTArrayIndex, &output_signature, &auto_scissor_output_signature_hash, &bound2DTextures, pBound2DTexturesOrig, &uavs, pUAVsOrig, contains2DUAV);
				(*ppShaderWrapper)->deferred_replacement_processed = true;
				(*ppShaderWrapper)->deferred_replacement_async_posted = deferred_replacement_async_posted;
				return hr;
			}
		}else if (G->shader_regex_patch_mode == 1 && pDevice->ShaderReplacementRegEx(pShaderBytecode, BytecodeLength, hash, ppShaderOverride, shaderType, &model, pInfoText, &patchedBytecode, &all_dm, &regexCacheRes, pShaderCache))
		{
			if (regexCacheRes == ShaderRegexCache::NO_CACHE)
			{
				DMShaderReflection(patchedBytecode.data(), patchedBytecode.size(), &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex);
				if (pDevice->PostShaderRegexDMPatchingRasterizer(all_dm, &patchedBytecode, pBytecodeOut, pBytecodeSizeOut, maxReg, vPosReg, containsRTArrayIndex, shaderType, CBNumber, contains2DUAV)) {
					if (pShaderCache->GPShaderCacheDM)
						save_shader_regex_cache_bin(hash, shaderType, pBytecodeOut->data(), *pBytecodeSizeOut, pShaderCache);
					else
						save_shader_regex_cache_bin(hash, shaderType, pBytecodeOut->data(), *pBytecodeSizeOut, G->SHADER_CACHE_PATH_DM);
				}
				else {
					*pBytecodeSizeOut = patchedBytecode.size();
					pBytecodeOut->resize(*pBytecodeSizeOut / 4);
					std::memcpy(pBytecodeOut->data(), patchedBytecode.data(), *pBytecodeSizeOut);
					if (pShaderCache->GPShaderCacheDM)
						save_shader_regex_cache_bin(hash, shaderType, pBytecodeOut->data(), *pBytecodeSizeOut, pShaderCache);
					else
						save_shader_regex_cache_bin(hash, shaderType, pBytecodeOut->data(), *pBytecodeSizeOut, G->SHADER_CACHE_PATH_DM);
				}
			}
			else {
				DMShaderReflection(patchedBytecode.data(), patchedBytecode.size(), &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg);
				if (contains2DUAV) {
					if (PatchD3D11ShaderDirectModeUAV(patchedBytecode.data(), patchedBytecode.size(), pBytecodeOut, pBytecodeSizeOut)) {
						if (pShaderCache->GPShaderCacheDM)
							save_shader_regex_cache_bin(hash, shaderType, pBytecodeOut->data(), *pBytecodeSizeOut, pShaderCache);
						else
							save_shader_regex_cache_bin(hash, shaderType, pBytecodeOut->data(), *pBytecodeSizeOut, G->SHADER_CACHE_PATH_DM);
					}
					else
					{
						LogDebug(" failed to create 2D UAV patched shader \n");
						ID3DBlob* pBlobOrig;
						D3DCreateBlob(BytecodeLength, &pBlobOrig);
						std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
						wchar_t origFileName[MAX_PATH];
						swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, shaderType);
						pDevice->DMWritePatchFailure(pBlobOrig, origFileName);

						*pBytecodeSizeOut = patchedBytecode.size();
						pBytecodeOut->resize(*pBytecodeSizeOut / 4);
						std::memcpy(pBytecodeOut->data(), patchedBytecode.data(), *pBytecodeSizeOut);
					}
				}
				else {
					*pBytecodeSizeOut = patchedBytecode.size();
					pBytecodeOut->resize(*pBytecodeSizeOut / 4);
					std::memcpy(pBytecodeOut->data(), patchedBytecode.data(), *pBytecodeSizeOut);
				}
			}
			hr = (pDevice->GetPassThroughOrigDevice1()->*OrigCreateShader)(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
			if (FAILED(hr))
			{
				LogDebug(" failed to create shader regex patched shader - %i \n", hr);
				ID3DBlob* pBlobOrig;
				D3DCreateBlob(BytecodeLength, &pBlobOrig);
				std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
				wchar_t origFileName[MAX_PATH];
				swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigShaderRegEx.txt", hash, shaderType);
				pDevice->DMWritePatchFailure(pBlobOrig, origFileName);

				ID3DBlob* pBlob;
				D3DCreateBlob(*pBytecodeSizeOut, &pBlob);
				std::memcpy(pBlob->GetBufferPointer(), pBytecodeOut->data(), pBlob->GetBufferSize());
				wchar_t fileName[MAX_PATH];
				swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_ShaderRegEx.txt", hash, shaderType);
				pDevice->DMWritePatchFailure(pBlob, fileName);

				return hr;
			}
			pBound2DTexturesOrig = &bound2DTexturesOrig;
			pUAVsOrig = &uavsOrig;

			pOrigShader = pDevice->KeepOriginalShader<ID3D11Shader, CreateOriginalShader>
				(hash, *ppShaderOverride, shaderType, pShaderBytecode, BytecodeLength, pClassLinkage, &pBound2DTexturesOrig, &pUAVsOrig);

			shaderFix = true;
			scissorRectShaderPermitted = false;
			*ppShaderWrapper = new HackerShader(pDevice, pRealShader, pOrigShader, pNonTransformShader, hash, shaderFix, false, *ppShaderOverride, pInfoText, scissorRectShaderPermitted, auto_scissor_shader, autoScissorBytecode, vPosReg, vPosIndex, maxReg, containsRTArrayIndex, &output_signature, &auto_scissor_output_signature_hash, &bound2DTextures, pBound2DTexturesOrig, &uavs, pUAVsOrig, contains2DUAV);
			return hr;
		}
		else {
			if (G->dm_auto_scissor_rect)
				DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, &output_signature, &vPosReg, &vPosIndex, &maxReg, &containsRTArrayIndex);
			else
				DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex);

		}
	}
	else {
		if (G->dm_auto_scissor_rect)
			DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, &output_signature, &vPosReg, &vPosIndex, &maxReg, &containsRTArrayIndex);
		else
			DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex);

	}
	if (vPosReg >= 0)
	{
		if (vPosIndex >= 0)
		{
			//also scissor
			if (PatchD3D11ShaderDirectModeRasterizer(pShaderBytecode, BytecodeLength, G->StereoParamsReg, pBytecodeOut, pBytecodeSizeOut, nullptr, nullptr, &bytecodeOutAutoScissor, &bytecodeSizeOutAutoScissor, containsRTArrayIndex ? -1 : maxReg, G->DMPerContextReg, contains2DUAV, vPosReg, G->raster_transform_every_ret))
			{
				hr = (pDevice->GetPassThroughOrigDevice1()->*OrigCreateShader)(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
				if (FAILED(hr))
				{
					LogDebug(" failed to create patched shader - %i \n", hr);
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_Orig.txt", hash, shaderType);
					pDevice->DMWritePatchFailure(pBlobOrig, origFileName);

					ID3DBlob* pBlob;
					D3DCreateBlob(*pBytecodeSizeOut, &pBlob);
					std::memcpy(pBlob->GetBufferPointer(), pBytecodeOut->data(), pBlob->GetBufferSize());
					wchar_t fileName[MAX_PATH];
					swprintf_s(fileName, MAX_PATH, L"%016llx-%ls.txt", hash, shaderType);
					pDevice->DMWritePatchFailure(pBlob, fileName);

					return hr;
				}
				hr = (pDevice->GetPassThroughOrigDevice1()->*OrigCreateShader)(bytecodeOutAutoScissor.data(), bytecodeSizeOutAutoScissor, pClassLinkage, &auto_scissor_shader);
				if (FAILED(hr)) {
					LogDebug(" failed to create auto_scissor_shader - %i \n", hr);
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigAutoScissor.txt", hash, shaderType);
					pDevice->DMWritePatchFailure(pBlobOrig, origFileName);

					scissorRectShaderPermitted = false;
					D3DCreateBlob(bytecodeSizeOutAutoScissor, &autoScissorBytecode);
					std::memcpy(autoScissorBytecode->GetBufferPointer(), bytecodeOutAutoScissor.data(), autoScissorBytecode->GetBufferSize());
					wchar_t fileName[MAX_PATH];
					swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_AutoScissor.txt", hash, shaderType);
					pDevice->DMWritePatchFailure(autoScissorBytecode, fileName);
				}
				else {
					pDevice->migotoResourceCount++;
					auto_scissor_output_signature_hash = autoScissorOutputSigHash(&output_signature, vPosIndex);
					if (G->hunting)
					{
						D3DCreateBlob(bytecodeSizeOutAutoScissor, &autoScissorBytecode);
						std::memcpy(autoScissorBytecode->GetBufferPointer(), bytecodeOutAutoScissor.data(), autoScissorBytecode->GetBufferSize());
					}
				}
			}
			else {
				LogDebug(" failed to patch shader \n");
				ID3DBlob* pBlobOrig;
				D3DCreateBlob(BytecodeLength, &pBlobOrig);
				std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
				wchar_t origFileName[MAX_PATH];
				swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_Orig.txt", hash, shaderType);
				pDevice->DMWritePatchFailure(pBlobOrig, origFileName);
				scissorRectShaderPermitted = false;
				if (contains2DUAV)
				{
					if (PatchD3D11ShaderDirectModeUAV(pShaderBytecode, BytecodeLength, pBytecodeOut, pBytecodeSizeOut))
					{
						hr = (pDevice->GetPassThroughOrigDevice1()->*OrigCreateShader)(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
						if (FAILED(hr)) {
							LogDebug(" failed to create 2D UAV patched shader - %i \n", hr);
							ID3DBlob* pBlobOrig;
							D3DCreateBlob(BytecodeLength, &pBlobOrig);
							std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
							wchar_t origFileName[MAX_PATH];
							swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, shaderType);
							pDevice->DMWritePatchFailure(pBlobOrig, origFileName);

							ID3DBlob* pBlobUAVArray;
							D3DCreateBlob(*pBytecodeSizeOut, &pBlobUAVArray);
							std::memcpy(pBlobUAVArray->GetBufferPointer(), pBytecodeOut->data(), pBlobUAVArray->GetBufferSize());
							wchar_t fileName[MAX_PATH];
							swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_UAVArray.txt", hash, shaderType);
							pDevice->DMWritePatchFailure(pBlobUAVArray, fileName);
						}
					}
					else {
						LogDebug(" failed to create 2D UAV patched shader \n");
						ID3DBlob* pBlobOrig;
						D3DCreateBlob(BytecodeLength, &pBlobOrig);
						std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
						wchar_t origFileName[MAX_PATH];
						swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, shaderType);
						pDevice->DMWritePatchFailure(pBlobOrig, origFileName);
					}
				}
				if (FAILED(hr))
				{
					hr = (pDevice->GetPassThroughOrigDevice1()->*OrigCreateShader)(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);
					if (FAILED(hr))
					{
						LogDebug(" failed to create orig shader - %i \n", hr);
						return hr;
					}
				}
					
			}
		}
		else {
			//just patch
			if (PatchD3D11ShaderDirectModeRasterizer(pShaderBytecode, BytecodeLength, G->StereoParamsReg, pBytecodeOut, pBytecodeSizeOut, nullptr, nullptr, nullptr, nullptr, containsRTArrayIndex ? - 1 : maxReg, G->DMPerContextReg, contains2DUAV, vPosReg, G->raster_transform_every_ret))
			{
				hr = (pDevice->GetPassThroughOrigDevice1()->*OrigCreateShader)(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
				if (FAILED(hr))
				{
					LogDebug(" failed to create patched shader - %i \n", hr);
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_Orig.txt", hash, shaderType);
					pDevice->DMWritePatchFailure(pBlobOrig, origFileName);

					ID3DBlob* pBlob;
					D3DCreateBlob(*pBytecodeSizeOut, &pBlob);
					std::memcpy(pBlob->GetBufferPointer(), pBytecodeOut->data(), pBlob->GetBufferSize());
					wchar_t fileName[MAX_PATH];
					swprintf_s(fileName, MAX_PATH, L"%016llx-%ls.txt", hash, shaderType);
					pDevice->DMWritePatchFailure(pBlob, fileName);
					return hr;
				}
			}
			else {
				LogDebug(" failed to patch shader \n");
				ID3DBlob* pBlobOrig;
				D3DCreateBlob(BytecodeLength, &pBlobOrig);
				std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
				wchar_t origFileName[MAX_PATH];
				swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_Orig.txt", hash, shaderType);
				pDevice->DMWritePatchFailure(pBlobOrig, origFileName);
				if (contains2DUAV)
				{
					if (PatchD3D11ShaderDirectModeUAV(pShaderBytecode, BytecodeLength, pBytecodeOut, pBytecodeSizeOut))
					{
						hr = (pDevice->GetPassThroughOrigDevice1()->*OrigCreateShader)(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
						if (FAILED(hr)) {
							LogDebug(" failed to create 2D UAV patched shader - %i \n", hr);
							ID3DBlob* pBlobOrig;
							D3DCreateBlob(BytecodeLength, &pBlobOrig);
							std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
							wchar_t origFileName[MAX_PATH];
							swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, shaderType);
							pDevice->DMWritePatchFailure(pBlobOrig, origFileName);

							ID3DBlob* pBlobUAVArray;
							D3DCreateBlob(*pBytecodeSizeOut, &pBlobUAVArray);
							std::memcpy(pBlobUAVArray->GetBufferPointer(), pBytecodeOut->data(), pBlobUAVArray->GetBufferSize());
							wchar_t fileName[MAX_PATH];
							swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_UAVArray.txt", hash, shaderType);
							pDevice->DMWritePatchFailure(pBlobUAVArray, fileName);
						}
					}
					else {
						LogDebug(" failed to create 2D UAV patched shader \n");
						ID3DBlob* pBlobOrig;
						D3DCreateBlob(BytecodeLength, &pBlobOrig);
						std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
						wchar_t origFileName[MAX_PATH];
						swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, shaderType);
						pDevice->DMWritePatchFailure(pBlobOrig, origFileName);
					}
				}
				if (FAILED(hr))
				{
					hr = (pDevice->GetPassThroughOrigDevice1()->*OrigCreateShader)(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);
					if (FAILED(hr))
					{
						LogDebug(" failed to create orig shader - %i \n", hr);
						return hr;
					}
				}
			}
		}
		hr = (pDevice->GetPassThroughOrigDevice1()->*OrigCreateShader)(pShaderBytecode, BytecodeLength, pClassLinkage, &pNonTransformShader);
		if (FAILED(hr))
		{
			LogDebug(" failed to create orig shader - %i \n", hr);
			return hr;
		}
		pDevice->migotoResourceCount++;
	}
	else {
		if (contains2DUAV)
		{
			if (PatchD3D11ShaderDirectModeUAV(pShaderBytecode, BytecodeLength, pBytecodeOut, pBytecodeSizeOut))
			{
				hr = (pDevice->GetPassThroughOrigDevice1()->*OrigCreateShader)(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
				if (FAILED(hr)) {
					LogDebug(" failed to create 2D UAV patched shader - %i \n", hr);
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, shaderType);
					pDevice->DMWritePatchFailure(pBlobOrig, origFileName);

					ID3DBlob* pBlobUAVArray;
					D3DCreateBlob(*pBytecodeSizeOut, &pBlobUAVArray);
					std::memcpy(pBlobUAVArray->GetBufferPointer(), pBytecodeOut->data(), pBlobUAVArray->GetBufferSize());
					wchar_t fileName[MAX_PATH];
					swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_UAVArray.txt", hash, shaderType);
					pDevice->DMWritePatchFailure(pBlobUAVArray, fileName);
				}
			}
			else {
				LogDebug(" failed to create 2D UAV patched shader \n");
				ID3DBlob* pBlobOrig;
				D3DCreateBlob(BytecodeLength, &pBlobOrig);
				std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
				wchar_t origFileName[MAX_PATH];
				swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, shaderType);
				pDevice->DMWritePatchFailure(pBlobOrig, origFileName);
			}
		}
		if (FAILED(hr))
		{
			hr = (pDevice->GetPassThroughOrigDevice1()->*OrigCreateShader)(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);
			if (FAILED(hr))
			{
				LogDebug(" failed to create orig shader - %i \n", hr);
				return hr;
			}
		}
	}
	*ppShaderWrapper = new HackerShader(pDevice, pRealShader, pOrigShader, pNonTransformShader, hash, shaderFix, false, *ppShaderOverride, pInfoText, scissorRectShaderPermitted, auto_scissor_shader, autoScissorBytecode, vPosReg, vPosIndex, maxReg, containsRTArrayIndex, &output_signature, &auto_scissor_output_signature_hash, &bound2DTextures, pBound2DTexturesOrig, &uavs, pUAVsOrig, contains2DUAV);
	return hr;
}

HRESULT HackerDeviceDirectMode::ProcessShaderNotFoundInShaderFixesGeometry(UINT64 hash, const void * pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage * pClassLinkage, ShaderOverride **ppShaderOverride, ShaderByteCode *pBytecodeOut,
	SIZE_T *pBytecodeSizeOut, bool *pDeferPatch, std::wstring* pInfoText, HackerGeometryShader ** ppShaderWrapper)
{
	HRESULT hr = E_FAIL;
	ID3D11GeometryShader* pRealShader = nullptr;
	ID3D11GeometryShader* pOrigShader = nullptr;
	//ID3D11GeometryShader* pNonFixedShader = nullptr;
	LogDebug(" create geometry shader \n");
	//std::wstring infoText = L"";
	ShaderByteCode bytecodeOutAutoScissor;
	SIZE_T bytecodeSizeOutAutoScissor = 0;
	ID3D11GeometryShader* auto_scissor_shader = nullptr;
	ID3DBlob* autoScissorBytecode = nullptr;
	int vPosReg = -1;
	int vPosIndex = -1;
	int maxReg = -1;
	bool containsRTArrayIndex = false;
	bool scissorRectShaderPermitted = G->dm_auto_scissor_rect;

	std::vector<UINT> bound2DTextures;
	std::vector<std::pair<UINT, UAVAccess>> uavs;

	std::vector<UINT> bound2DTexturesOrig;
	std::vector<std::pair<UINT, UAVAccess>> uavsOrig;
	std::vector<UINT>* pBound2DTexturesOrig = nullptr;// &bound2DTexturesOrig;
	std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig = nullptr;// &uavsOrig;

	bool contains2DUAV = false;
	std::vector<output_param> output_signature;
	std::size_t auto_scissor_output_signature_hash;
	std::string model;
	bool shaderFix = false;
	bool all_dm = false;
	std::vector<byte> patchedBytecode;
	ShaderRegexCache regexCacheRes;
	bool deferred_replacement_async_posted = false;
	if (!shader_regex_groups.empty())
	{
		if ((G->shader_regex_patch_mode == 3 || G->shader_regex_patch_mode == 5) && ShaderReplacementRegExAsync(pShaderBytecode, BytecodeLength, hash, ppShaderOverride, L"gs", &model, pInfoText, &patchedBytecode, &all_dm, &regexCacheRes, &G->gs_regex_in_process, &deferred_replacement_async_posted, &G->GP.GPGSShaderCache))
		{
			if (regexCacheRes == ShaderRegexCache::NO_CACHE)
			{
				if (G->dm_auto_scissor_rect)
					DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, &output_signature, &vPosReg, &vPosIndex, &maxReg, &containsRTArrayIndex);
				else
					DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex);

				ShaderReplacementRegExAsyncRasterizer(pShaderBytecode, BytecodeLength, hash, L"gs", &G->gs_regex_in_process, maxReg, vPosReg, containsRTArrayIndex, -1, &G->GP.GPGSShaderCache);
			}
			else {
				DMShaderReflection(patchedBytecode.data(), patchedBytecode.size(), &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg);
				if (contains2DUAV)
				{
					if (PatchD3D11ShaderDirectModeUAV(patchedBytecode.data(), patchedBytecode.size(), pBytecodeOut, pBytecodeSizeOut)) {
						if (G->GP.GPGSShaderCache.GPShaderCacheDMNew)
							save_shader_regex_cache_bin(hash, L"gs", pBytecodeOut->data(), *pBytecodeSizeOut, &G->GP.GPGSShaderCache);
						else
							save_shader_regex_cache_bin(hash, L"gs", pBytecodeOut->data(), *pBytecodeSizeOut, G->SHADER_CACHE_PATH_DM);
					}
					else
					{
						LogDebug(" failed to create 2D UAV patched shader \n");
						ID3DBlob* pBlobOrig;
						D3DCreateBlob(BytecodeLength, &pBlobOrig);
						std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
						wchar_t origFileName[MAX_PATH];
						swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"gs");
						DMWritePatchFailure(pBlobOrig, origFileName);

						*pBytecodeSizeOut = patchedBytecode.size();
						pBytecodeOut->resize(*pBytecodeSizeOut / 4);
						std::memcpy(pBytecodeOut->data(), patchedBytecode.data(), *pBytecodeSizeOut);
					}
				}
				else {
					*pBytecodeSizeOut = patchedBytecode.size();
					pBytecodeOut->resize(*pBytecodeSizeOut / 4);
					std::memcpy(pBytecodeOut->data(), patchedBytecode.data(), *pBytecodeSizeOut);
				}
				hr = GetPassThroughOrigDevice1()->CreateGeometryShader(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
				if (FAILED(hr))
				{
					LogDebug(" failed to create shader regex patched shader - %i \n", hr);
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigShaderRegEx.txt", hash, L"gs");
					DMWritePatchFailure(pBlobOrig, origFileName);

					ID3DBlob* pBlob;
					D3DCreateBlob(*pBytecodeSizeOut, &pBlob);
					std::memcpy(pBlob->GetBufferPointer(), pBytecodeOut->data(), pBlob->GetBufferSize());
					wchar_t fileName[MAX_PATH];
					swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_ShaderRegEx.txt", hash, L"gs");
					DMWritePatchFailure(pBlob, fileName);
					return hr;
				}
				pBound2DTexturesOrig = &bound2DTexturesOrig;
				pUAVsOrig = &uavsOrig;

				pOrigShader = KeepOriginalShader<ID3D11GeometryShader, &HackerDeviceDirectMode::CreateOriginalGeometryShader>
					(hash, *ppShaderOverride, L"gs", pShaderBytecode, BytecodeLength, pClassLinkage, &pBound2DTexturesOrig, &pUAVsOrig);

				shaderFix = true;
				scissorRectShaderPermitted = false;

				*ppShaderWrapper = new HackerGeometryShader(this, pRealShader, pOrigShader, hash, shaderFix, false, *ppShaderOverride, pInfoText, scissorRectShaderPermitted, auto_scissor_shader, autoScissorBytecode, vPosReg, vPosIndex, maxReg, containsRTArrayIndex, &output_signature, &auto_scissor_output_signature_hash, &bound2DTextures, pBound2DTexturesOrig, &uavs, pUAVsOrig, contains2DUAV);
				(*ppShaderWrapper)->deferred_replacement_processed = true;
				(*ppShaderWrapper)->deferred_replacement_async_posted = deferred_replacement_async_posted;
				return hr;
			}
		}
		else if (G->shader_regex_patch_mode == 1 && ShaderReplacementRegEx(pShaderBytecode, BytecodeLength, hash, ppShaderOverride, L"gs", &model, pInfoText, &patchedBytecode, &all_dm, &regexCacheRes, &G->GP.GPGSShaderCache))
		{
			if (regexCacheRes == ShaderRegexCache::NO_CACHE)
			{
				DMShaderReflection(patchedBytecode.data(), patchedBytecode.size(), &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex);
				if (PostShaderRegexDMPatchingRasterizer(all_dm, &patchedBytecode, pBytecodeOut, pBytecodeSizeOut, maxReg, vPosReg, containsRTArrayIndex, L"gs", -1, contains2DUAV))
				{
					if (G->GP.GPGSShaderCache.GPShaderCacheDMNew)
						save_shader_regex_cache_bin(hash, L"gs", pBytecodeOut->data(), *pBytecodeSizeOut, &G->GP.GPGSShaderCache);
					else
						save_shader_regex_cache_bin(hash, L"gs", pBytecodeOut->data(), *pBytecodeSizeOut, G->SHADER_CACHE_PATH_DM);
				}
				else {
					*pBytecodeSizeOut = patchedBytecode.size();
					pBytecodeOut->resize(*pBytecodeSizeOut / 4);
					std::memcpy(pBytecodeOut->data(), patchedBytecode.data(), *pBytecodeSizeOut);
					if (G->GP.GPGSShaderCache.GPShaderCacheDMNew)
						save_shader_regex_cache_bin(hash, L"gs", pBytecodeOut->data(), *pBytecodeSizeOut, &G->GP.GPGSShaderCache);
					else
						save_shader_regex_cache_bin(hash, L"gs", pBytecodeOut->data(), *pBytecodeSizeOut, G->SHADER_CACHE_PATH_DM);
				}
			}
			else {
				DMShaderReflection(patchedBytecode.data(), patchedBytecode.size(), &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg);
				if (contains2DUAV)
				{
					if (PatchD3D11ShaderDirectModeUAV(patchedBytecode.data(), patchedBytecode.size(), pBytecodeOut, pBytecodeSizeOut))
					{
						if (G->GP.GPGSShaderCache.GPShaderCacheDMNew)
							save_shader_regex_cache_bin(hash, L"gs", pBytecodeOut->data(), *pBytecodeSizeOut, &G->GP.GPGSShaderCache);
						else
							save_shader_regex_cache_bin(hash, L"gs", pBytecodeOut->data(), *pBytecodeSizeOut, G->SHADER_CACHE_PATH_DM);
					}
					else
					{
						LogDebug(" failed to create 2D UAV patched shader \n");
						ID3DBlob* pBlobOrig;
						D3DCreateBlob(BytecodeLength, &pBlobOrig);
						std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
						wchar_t origFileName[MAX_PATH];
						swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"gs");
						DMWritePatchFailure(pBlobOrig, origFileName);

						*pBytecodeSizeOut = patchedBytecode.size();
						pBytecodeOut->resize(*pBytecodeSizeOut / 4);
						std::memcpy(pBytecodeOut->data(), patchedBytecode.data(), *pBytecodeSizeOut);
					}
				}
				else {
					*pBytecodeSizeOut = patchedBytecode.size();
					pBytecodeOut->resize(*pBytecodeSizeOut / 4);
					std::memcpy(pBytecodeOut->data(), patchedBytecode.data(), *pBytecodeSizeOut);
				}
			}
			hr = GetPassThroughOrigDevice1()->CreateGeometryShader(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
			if (FAILED(hr))
			{
				LogDebug(" failed to create shader regex patched shader - %i \n", hr);
				ID3DBlob* pBlobOrig;
				D3DCreateBlob(BytecodeLength, &pBlobOrig);
				std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
				wchar_t origFileName[MAX_PATH];
				swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigShaderRegEx.txt", hash, L"gs");
				DMWritePatchFailure(pBlobOrig, origFileName);

				ID3DBlob* pBlob;
				D3DCreateBlob(*pBytecodeSizeOut, &pBlob);
				std::memcpy(pBlob->GetBufferPointer(), pBytecodeOut->data(), pBlob->GetBufferSize());
				wchar_t fileName[MAX_PATH];
				swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_ShaderRegEx.txt", hash, L"gs");
				DMWritePatchFailure(pBlob, fileName);
				return hr;
			}
			pBound2DTexturesOrig = &bound2DTexturesOrig;
			pUAVsOrig = &uavsOrig;

			pOrigShader = KeepOriginalShader<ID3D11GeometryShader, &HackerDeviceDirectMode::CreateOriginalGeometryShader>
				(hash, *ppShaderOverride, L"gs", pShaderBytecode, BytecodeLength, pClassLinkage, &pBound2DTexturesOrig, &pUAVsOrig);

			shaderFix = true;
			scissorRectShaderPermitted = false;

			*ppShaderWrapper = new HackerGeometryShader(this, pRealShader, pOrigShader, hash, shaderFix, false, *ppShaderOverride, pInfoText, scissorRectShaderPermitted, auto_scissor_shader, autoScissorBytecode, vPosReg, vPosIndex, maxReg, containsRTArrayIndex, &output_signature, &auto_scissor_output_signature_hash, &bound2DTextures, pBound2DTexturesOrig, &uavs, pUAVsOrig, contains2DUAV);
			return hr;
		}
		else {
			if (G->dm_auto_scissor_rect)
				DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, &output_signature, &vPosReg, &vPosIndex, &maxReg, &containsRTArrayIndex);
			else
				DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex);
		}
	}
	else {
		if (G->dm_auto_scissor_rect)
			DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, &output_signature, &vPosReg, &vPosIndex, &maxReg, &containsRTArrayIndex);
		else
			DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex);
	}
	if (vPosReg >= 0)
	{
		if (vPosIndex >= 0)
		{
			//also scissor
			if (PatchD3D11ShaderDirectModeGS(pShaderBytecode, BytecodeLength, G->StereoParamsReg, pBytecodeOut, pBytecodeSizeOut, &bytecodeOutAutoScissor, &bytecodeSizeOutAutoScissor, containsRTArrayIndex ? -1 : maxReg, G->DMPerContextReg, contains2DUAV, vPosReg))
			{
				hr = GetPassThroughOrigDevice1()->CreateGeometryShader(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
				if (FAILED(hr))
				{
					LogDebug(" failed to create patched shader - %i \n", hr);

					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_Orig.txt", hash, L"gs");
					DMWritePatchFailure(pBlobOrig, origFileName);

					ID3DBlob* pBlob;
					D3DCreateBlob(*pBytecodeSizeOut, &pBlob);
					std::memcpy(pBlob->GetBufferPointer(), pBytecodeOut->data(), pBlob->GetBufferSize());
					wchar_t fileName[MAX_PATH];
					swprintf_s(fileName, MAX_PATH, L"%016llx-%ls.txt", hash, L"gs");
					DMWritePatchFailure(pBlob, fileName);
					return hr;
				}
				hr = GetPassThroughOrigDevice1()->CreateGeometryShader(bytecodeOutAutoScissor.data(), bytecodeSizeOutAutoScissor, pClassLinkage, &auto_scissor_shader);
				if (FAILED(hr)) {
					LogDebug(" failed to create auto_scissor_shader - %i \n", hr);
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigAutoScissor.txt", hash, L"gs");
					DMWritePatchFailure(pBlobOrig, origFileName);

					scissorRectShaderPermitted = false;
					D3DCreateBlob(bytecodeSizeOutAutoScissor, &autoScissorBytecode);
					std::memcpy(autoScissorBytecode->GetBufferPointer(), bytecodeOutAutoScissor.data(), autoScissorBytecode->GetBufferSize());
					wchar_t fileName[MAX_PATH];
					swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_AutoScissor.txt", hash, L"gs");
					DMWritePatchFailure(autoScissorBytecode, fileName);
				}
				else {
					migotoResourceCount++;
					auto_scissor_output_signature_hash = autoScissorOutputSigHash(&output_signature, vPosIndex);
					if (G->hunting)
					{
						D3DCreateBlob(bytecodeSizeOutAutoScissor, &autoScissorBytecode);
						std::memcpy(autoScissorBytecode->GetBufferPointer(), bytecodeOutAutoScissor.data(), autoScissorBytecode->GetBufferSize());
					}
				}
			}
			else {
				LogDebug(" failed to patch shader \n");
				ID3DBlob* pBlobOrig;
				D3DCreateBlob(BytecodeLength, &pBlobOrig);
				std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
				wchar_t origFileName[MAX_PATH];
				swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_Orig.txt", hash, L"gs");
				DMWritePatchFailure(pBlobOrig, origFileName);
				scissorRectShaderPermitted = false;
				hr = GetPassThroughOrigDevice1()->CreateGeometryShader(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);
				if (FAILED(hr))
				{
					LogDebug(" failed to create orig shader - %i \n", hr);
					return hr;
				}
			}
		}
		else {
			//just patch
			if (PatchD3D11ShaderDirectModeGS(pShaderBytecode, BytecodeLength, G->StereoParamsReg, pBytecodeOut, pBytecodeSizeOut, nullptr, nullptr, containsRTArrayIndex ? -1 : maxReg, G->DMPerContextReg, contains2DUAV, vPosReg))
			{
				hr = GetPassThroughOrigDevice1()->CreateGeometryShader(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
				if (FAILED(hr))
				{
					LogDebug(" failed to create patched shader - %i \n", hr);
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_Orig.txt", hash, L"gs");
					DMWritePatchFailure(pBlobOrig, origFileName);

					ID3DBlob* pBlob;
					D3DCreateBlob(*pBytecodeSizeOut, &pBlob);
					std::memcpy(pBlob->GetBufferPointer(), pBytecodeOut->data(), pBlob->GetBufferSize());
					wchar_t fileName[MAX_PATH];
					swprintf_s(fileName, MAX_PATH, L"%016llx-%ls.txt", hash, L"gs");
					DMWritePatchFailure(pBlob, fileName);

					return hr;
				}
			}
			else {
				LogDebug(" failed to patch shader \n");
				ID3DBlob* pBlobOrig;
				D3DCreateBlob(BytecodeLength, &pBlobOrig);
				std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
				wchar_t origFileName[MAX_PATH];
				swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_Orig.txt", hash, L"gs");
				DMWritePatchFailure(pBlobOrig, origFileName);
				hr = GetPassThroughOrigDevice1()->CreateGeometryShader(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);
				if (FAILED(hr))
				{
					LogDebug(" failed to create orig shader - %i \n", hr);
					return hr;
				}
			}
		}
		//hr = GetPassThroughOrigDevice1()->CreateGeometryShader(pShaderBytecode, BytecodeLength, pClassLinkage, &pNonFixedShader);
		//if (FAILED(hr))
		//{
		//	LogDebug(" failed to create orig shader - %i \n", hr);
		//	return hr;
		//}
		//migotoResourceCount++;
	}
	else {
		if (contains2DUAV)
		{
			if (PatchD3D11ShaderDirectModeUAV(pShaderBytecode, BytecodeLength, pBytecodeOut, pBytecodeSizeOut))
			{
				hr = GetPassThroughOrigDevice1()->CreateGeometryShader(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
				if (FAILED(hr))
				{
					LogDebug(" failed to create 2D UAV patched shader - %i \n", hr);
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"gs");
					DMWritePatchFailure(pBlobOrig, origFileName);

					ID3DBlob* pBlobUAVArray;
					D3DCreateBlob(*pBytecodeSizeOut, &pBlobUAVArray);
					std::memcpy(pBlobUAVArray->GetBufferPointer(), pBytecodeOut->data(), pBlobUAVArray->GetBufferSize());
					wchar_t fileName[MAX_PATH];
					swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_UAVArray.txt", hash, L"gs");
					DMWritePatchFailure(pBlobUAVArray, fileName);
				}
			}
			else {
				LogDebug(" failed to create 2D UAV patched shader \n");
				ID3DBlob* pBlobOrig;
				D3DCreateBlob(BytecodeLength, &pBlobOrig);
				std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
				wchar_t origFileName[MAX_PATH];
				swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"gs");
				DMWritePatchFailure(pBlobOrig, origFileName);
			}
		}
		if (FAILED(hr))
		{
			hr = GetPassThroughOrigDevice1()->CreateGeometryShader(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);
			if (FAILED(hr))
			{
				LogDebug(" failed to create orig shader - %i \n", hr);
				return hr;
			}
		}
	}
	*ppShaderWrapper = new HackerGeometryShader(this, pRealShader, pOrigShader, hash, shaderFix, false, *ppShaderOverride, pInfoText, scissorRectShaderPermitted, auto_scissor_shader, autoScissorBytecode, vPosReg, vPosIndex, maxReg, containsRTArrayIndex, &output_signature, &auto_scissor_output_signature_hash, &bound2DTextures, pBound2DTexturesOrig, &uavs, pUAVsOrig, contains2DUAV);
	return hr;
}

HRESULT HackerDeviceDirectMode::ProcessShaderNotFoundInShaderFixesHull(UINT64 hash, const void * pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage * pClassLinkage, ShaderOverride **ppShaderOverride, ShaderByteCode *pBytecodeOut,
	SIZE_T *pBytecodeSizeOut, bool *pDeferPatch, std::wstring* pInfoText, HackerHullShader ** ppShaderWrapper)
{
	HRESULT hr = E_FAIL;
	ID3D11HullShader* pRealShader = nullptr;
	ID3D11HullShader* pOrigShader = nullptr;

	std::vector<UINT> bound2DTextures;
	std::vector<std::pair<UINT, UAVAccess>> uavs;

	std::vector<UINT> bound2DTexturesOrig;
	std::vector<std::pair<UINT, UAVAccess>> uavsOrig;

	std::vector<UINT>* pBound2DTexturesOrig = nullptr;// &bound2DTexturesOrig;
	std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig = nullptr;// &uavsOrig;

	bool contains2DUAV = false;
	bool shaderFix = false;

	std::string model;
	bool all_dm = false;
	std::vector<byte> patchedBytecode;
	ShaderRegexCache regexRes;
	bool deferred_replacement_async_posted = false;
	if (!shader_regex_groups.empty())
	{
		if ((G->shader_regex_patch_mode == 3 || G->shader_regex_patch_mode == 5) && ShaderReplacementRegExAsync(pShaderBytecode, BytecodeLength, hash, ppShaderOverride, L"hs", &model, pInfoText, &patchedBytecode, &all_dm, &regexRes, &G->hs_regex_in_process, &deferred_replacement_async_posted, &G->GP.GPHSShaderCache))
		{
			if (regexRes == ShaderRegexCache::NO_CACHE)
			{
				DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg);
				ShaderReplacementRegExAsync(pShaderBytecode, BytecodeLength, hash, L"hs", &G->hs_regex_in_process, &G->GP.GPHSShaderCache);
			}
			else {
				LogDebug(" Process Hull shader, regex \n");
				DMShaderReflection(patchedBytecode.data(), patchedBytecode.size(), &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg);
				if (contains2DUAV) {
					if (PatchD3D11ShaderDirectModeUAV(patchedBytecode.data(), patchedBytecode.size(), pBytecodeOut, pBytecodeSizeOut)) {
						if (G->GP.GPHSShaderCache.GPShaderCacheDMNew)
							save_shader_regex_cache_bin(hash, L"hs", pBytecodeOut->data(), *pBytecodeSizeOut, &G->GP.GPHSShaderCache);
						else
							save_shader_regex_cache_bin(hash, L"hs", pBytecodeOut->data(), *pBytecodeSizeOut, G->SHADER_CACHE_PATH_DM);
					}
					else
					{
						LogDebug(" failed to create 2D UAV patched hull shader \n");
						ID3DBlob* pBlobOrig;
						D3DCreateBlob(BytecodeLength, &pBlobOrig);
						std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
						wchar_t origFileName[MAX_PATH];
						swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"hs");
						DMWritePatchFailure(pBlobOrig, origFileName);

						*pBytecodeSizeOut = patchedBytecode.size();
						pBytecodeOut->resize(*pBytecodeSizeOut / 4);
						std::memcpy(pBytecodeOut->data(), patchedBytecode.data(), *pBytecodeSizeOut);
					}
				}
				else {
					*pBytecodeSizeOut = patchedBytecode.size();
					pBytecodeOut->resize(*pBytecodeSizeOut / 4);
					std::memcpy(pBytecodeOut->data(), patchedBytecode.data(), *pBytecodeSizeOut);
				}
				HRESULT hr = GetPassThroughOrigDevice1()->CreateHullShader(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
				if (FAILED(hr))
				{
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigShaderRegex.txt", hash, L"hs");
					DMWritePatchFailure(pBlobOrig, origFileName);

					LogDebug(" failed to create shader regex patched shader - %i \n", hr);
					ID3DBlob* pBlob;
					D3DCreateBlob(*pBytecodeSizeOut, &pBlob);
					std::memcpy(pBlob->GetBufferPointer(), pBytecodeOut->data(), pBlob->GetBufferSize());
					wchar_t fileName[MAX_PATH];
					swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_ShaderRegex.txt", hash, L"hs");
					DMWritePatchFailure(pBlob, fileName);
					return hr;
				}
				pBound2DTexturesOrig = &bound2DTexturesOrig;
				pUAVsOrig = &uavsOrig;

				pOrigShader = KeepOriginalShader<ID3D11HullShader, &HackerDeviceDirectMode::CreateOriginalHullShader>
					(hash, *ppShaderOverride, L"hs", pShaderBytecode, BytecodeLength, pClassLinkage, &pBound2DTexturesOrig, &pUAVsOrig);

				shaderFix = true;
				*ppShaderWrapper = new HackerHullShader(this, pRealShader, pOrigShader, hash, shaderFix, false, *ppShaderOverride, pInfoText, false, nullptr, nullptr, &bound2DTextures, pBound2DTexturesOrig, &uavs, pUAVsOrig, contains2DUAV);
				(*ppShaderWrapper)->deferred_replacement_processed = true;
				(*ppShaderWrapper)->deferred_replacement_async_posted = deferred_replacement_async_posted;
				return hr;
			}
		}else if (G->shader_regex_patch_mode == 1 && ShaderReplacementRegEx(pShaderBytecode, BytecodeLength, hash, ppShaderOverride, L"hs", &model, pInfoText, &patchedBytecode, &all_dm, &regexRes, &G->GP.GPHSShaderCache))
		{
			LogDebug(" Process Hull shader, regex \n");
			DMShaderReflection(patchedBytecode.data(), patchedBytecode.size(), &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg);

			hr = patchedShaderRegex<ID3D11HullShader, &ID3D11Device::CreateHullShader>(this, hash, pShaderBytecode, BytecodeLength, all_dm, pClassLinkage, &patchedBytecode, pBytecodeOut, pBytecodeSizeOut, L"hs", &pRealShader, regexRes, contains2DUAV, &G->GP.GPHSShaderCache);
			if (FAILED(hr))
				return hr;

			pBound2DTexturesOrig = &bound2DTexturesOrig;
			pUAVsOrig = &uavsOrig;

			pOrigShader = KeepOriginalShader<ID3D11HullShader, &HackerDeviceDirectMode::CreateOriginalHullShader>
				(hash, *ppShaderOverride, L"hs", pShaderBytecode, BytecodeLength, pClassLinkage, &pBound2DTexturesOrig, &pUAVsOrig);

			shaderFix = true;
			*ppShaderWrapper = new HackerHullShader(this, pRealShader, pOrigShader, hash, shaderFix, false, *ppShaderOverride, pInfoText, false, nullptr, nullptr, &bound2DTextures, pBound2DTexturesOrig, &uavs, pUAVsOrig, contains2DUAV);
			return hr;
		}
		else {
			DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg);
		}
	}
	else {
		DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg);
	}
	if (contains2DUAV)
	{
		if (PatchD3D11ShaderDirectModeUAV(pShaderBytecode, BytecodeLength, pBytecodeOut, pBytecodeSizeOut))
		{
			hr = GetPassThroughOrigDevice1()->CreateHullShader(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
			if (FAILED(hr)) {
				LogDebug("Failed to create 2D UAV patched hull shader \n");
				ID3DBlob* pBlobOrig;
				D3DCreateBlob(BytecodeLength, &pBlobOrig);
				std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
				wchar_t origFileName[MAX_PATH];
				swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"hs");
				DMWritePatchFailure(pBlobOrig, origFileName);

				ID3DBlob* pBlobUAVArray;
				D3DCreateBlob(*pBytecodeSizeOut, &pBlobUAVArray);
				std::memcpy(pBlobUAVArray->GetBufferPointer(), pBytecodeOut->data(), pBlobUAVArray->GetBufferSize());
				wchar_t fileName[MAX_PATH];
				swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_UAVArray.txt", hash, L"hs");
				DMWritePatchFailure(pBlobUAVArray, fileName);
			}
		}
		else {
			LogDebug("Failed to create 2D UAV patched Hull shader \n");
			ID3DBlob* pBlobOrig;
			D3DCreateBlob(BytecodeLength, &pBlobOrig);
			std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
			wchar_t origFileName[MAX_PATH];
			swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"hs");
			DMWritePatchFailure(pBlobOrig, origFileName);
		}
	}
	if (FAILED(hr))
	{
		hr = GetPassThroughOrigDevice1()->CreateHullShader(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);
		if (FAILED(hr)) {
			LogDebug("Failed to create original hull shader \n");
			return hr;
		}
	}
	*ppShaderWrapper = new HackerHullShader(this, pRealShader, pOrigShader, hash, shaderFix, false, *ppShaderOverride, pInfoText, false, nullptr, nullptr, &bound2DTextures, pBound2DTexturesOrig, &uavs, pUAVsOrig, contains2DUAV);
	return hr;
}

HRESULT HackerDeviceDirectMode::ProcessShaderNotFoundInShaderFixesDomain(UINT64 hash, const void * pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage * pClassLinkage, ShaderOverride **ppShaderOverride, ShaderByteCode *pBytecodeOut,
	SIZE_T *pBytecodeSizeOut, bool *pDeferPatch, std::wstring* pInfoText, HackerDomainShader ** ppShaderWrapper)
{
	return ProcessShaderNotFoundInShaderFixesHullDomain<ID3D11DomainShader, HackerDomainShader, &ID3D11Device::CreateDomainShader, &HackerDeviceDirectMode::CreateOriginalDomainShader>(this, L"ds", hash, pShaderBytecode, BytecodeLength, pClassLinkage, ppShaderOverride, pBytecodeOut, pBytecodeSizeOut, pDeferPatch, pInfoText, ppShaderWrapper, G->DX10DSCBNumber, &G->ds_regex_in_process, &G->GP.GPDSShaderCache);
}

HRESULT HackerDeviceDirectMode::ProcessShaderNotFoundInShaderFixesCompute(UINT64 hash, const void * pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage * pClassLinkage, ShaderOverride **ppShaderOverride, ShaderByteCode *pBytecodeOut,
	SIZE_T *pBytecodeSizeOut, bool *pDeferPatch, std::wstring* pInfoText, HackerComputeShader ** ppShaderWrapper)
{
	ID3D11ComputeShader *pRealShader = nullptr;
	ID3D11ComputeShader* pOrigShader = nullptr;

	std::vector<UINT> bound2DTextures;
	std::vector<std::pair<UINT, UAVAccess>> uavs;

	std::vector<UINT> bound2DTexturesOrig;
	std::vector<std::pair<UINT, UAVAccess>> uavsOrig;

	std::vector<UINT>* pBound2DTexturesOrig = nullptr;// &bound2DTexturesOrig;
	std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig = nullptr;// &uavsOrig;

	bool contains2DUAV = false;
	std::string model;
	//std::wstring infoText = L"";
	bool all_dm = false;
	bool shaderFix = false;
	std::vector<byte> patchedBytecode;
	HRESULT hr = E_FAIL;
	ShaderRegexCache regexCacheRes;
	bool deferred_replacement_async_posted = false;
	if (!shader_regex_groups.empty())
	{
		if ((G->shader_regex_patch_mode == 3 || G->shader_regex_patch_mode == 5) && ShaderReplacementRegExAsync(pShaderBytecode, BytecodeLength, hash, ppShaderOverride, L"cs", &model, pInfoText, &patchedBytecode, &all_dm, &regexCacheRes, &G->cs_regex_in_process, &deferred_replacement_async_posted, &G->GP.GPCSShaderCache))
		{
			if (regexCacheRes == ShaderRegexCache::NO_CACHE)
			{
				DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg);
				ShaderReplacementRegExAsyncCompute(pShaderBytecode, BytecodeLength, hash, &G->cs_regex_in_process, &G->GP.GPCSShaderCache);
			}
			else {
				DMShaderReflection(patchedBytecode.data(), patchedBytecode.size(), &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg);
				if (contains2DUAV) {
					if (PatchD3D11ShaderDirectModeUAV(patchedBytecode.data(), patchedBytecode.size(), pBytecodeOut, pBytecodeSizeOut))
					{
						if (G->GP.GPCSShaderCache.GPShaderCacheDMNew)
							save_shader_regex_cache_bin(hash, L"cs", pBytecodeOut->data(), *pBytecodeSizeOut, &G->GP.GPCSShaderCache);
						else
							save_shader_regex_cache_bin(hash, L"cs", pBytecodeOut->data(), *pBytecodeSizeOut, G->SHADER_CACHE_PATH_DM);
					}
					else
					{
						LogDebug(" failed to create 2D UAV patched compute shader \n");
						ID3DBlob* pBlobOrig;
						D3DCreateBlob(BytecodeLength, &pBlobOrig);
						std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
						wchar_t origFileName[MAX_PATH];
						swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"cs");
						DMWritePatchFailure(pBlobOrig, origFileName);

						*pBytecodeSizeOut = patchedBytecode.size();
						pBytecodeOut->resize(*pBytecodeSizeOut / 4);
						std::memcpy(pBytecodeOut->data(), patchedBytecode.data(), *pBytecodeSizeOut);
					}
				}
				else {
					*pBytecodeSizeOut = patchedBytecode.size();
					pBytecodeOut->resize(*pBytecodeSizeOut / 4);
					std::memcpy(pBytecodeOut->data(), patchedBytecode.data(), *pBytecodeSizeOut);
				}
				hr = GetPassThroughOrigDevice1()->CreateComputeShader(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
				if (FAILED(hr))
				{
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigShaderRegex.txt", hash, L"cs");
					DMWritePatchFailure(pBlobOrig, origFileName);

					LogDebug(" failed to create shader regex patched shader - %i \n", hr);
					ID3DBlob* pBlob;
					D3DCreateBlob(*pBytecodeSizeOut, &pBlob);
					std::memcpy(pBlob->GetBufferPointer(), pBytecodeOut->data(), pBlob->GetBufferSize());
					wchar_t fileName[MAX_PATH];
					swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_ShaderRegex.txt", hash, L"cs");
					DMWritePatchFailure(pBlob, fileName);
				}
				pBound2DTexturesOrig = &bound2DTexturesOrig;
				pUAVsOrig = &uavsOrig;

				pOrigShader = KeepOriginalShader<ID3D11ComputeShader, &HackerDeviceDirectMode::CreateOriginalComputeShader>
					(hash, *ppShaderOverride, L"cs", pShaderBytecode, BytecodeLength, pClassLinkage, &pBound2DTexturesOrig, &pUAVsOrig);

				shaderFix = true;
				*ppShaderWrapper = new HackerComputeShader(this, pRealShader, pOrigShader, hash, shaderFix, false, *ppShaderOverride, pInfoText, &bound2DTextures, pBound2DTexturesOrig, &uavs, pUAVsOrig, contains2DUAV);
				(*ppShaderWrapper)->deferred_replacement_processed = true;
				(*ppShaderWrapper)->deferred_replacement_async_posted = deferred_replacement_async_posted;
				return hr;
			}
		}else if (G->shader_regex_patch_mode == 1 && ShaderReplacementRegEx(pShaderBytecode, BytecodeLength, hash, ppShaderOverride, L"cs", &model, pInfoText, &patchedBytecode, &all_dm, &regexCacheRes, &G->GP.GPCSShaderCache))
		{
			DMShaderReflection(patchedBytecode.data(), patchedBytecode.size(), &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg);
			if (regexCacheRes == ShaderRegexCache::NO_CACHE)
			{
				if (!PostShaderRegexDMPatchingCompute(all_dm, &patchedBytecode, pBytecodeOut, pBytecodeSizeOut, L"cs", contains2DUAV))
				{
					*pBytecodeSizeOut = patchedBytecode.size();
					pBytecodeOut->resize(*pBytecodeSizeOut / 4);
					std::memcpy(pBytecodeOut->data(), patchedBytecode.data(), *pBytecodeSizeOut);
				}
				if (G->GP.GPCSShaderCache.GPShaderCacheDMNew)
					save_shader_regex_cache_bin(hash, L"cs", pBytecodeOut->data(), *pBytecodeSizeOut, &G->GP.GPCSShaderCache);
				else
					save_shader_regex_cache_bin(hash, L"cs", pBytecodeOut->data(), *pBytecodeSizeOut, G->SHADER_CACHE_PATH_DM);
			}
			else if (contains2DUAV) {
				if (PatchD3D11ShaderDirectModeUAV(patchedBytecode.data(), patchedBytecode.size(), pBytecodeOut, pBytecodeSizeOut))
				{
					if (G->GP.GPCSShaderCache.GPShaderCacheDMNew)
						save_shader_regex_cache_bin(hash, L"cs", pBytecodeOut->data(), *pBytecodeSizeOut, &G->GP.GPCSShaderCache);
					else
						save_shader_regex_cache_bin(hash, L"cs", pBytecodeOut->data(), *pBytecodeSizeOut, G->SHADER_CACHE_PATH_DM);
				}
				else
				{
					LogDebug(" failed to create 2D UAV patched compute shader \n");
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"cs");
					DMWritePatchFailure(pBlobOrig, origFileName);

					*pBytecodeSizeOut = patchedBytecode.size();
					pBytecodeOut->resize(*pBytecodeSizeOut / 4);
					std::memcpy(pBytecodeOut->data(), patchedBytecode.data(), *pBytecodeSizeOut);
				}
			}
			else {
				*pBytecodeSizeOut = patchedBytecode.size();
				pBytecodeOut->resize(*pBytecodeSizeOut / 4);
				std::memcpy(pBytecodeOut->data(), patchedBytecode.data(), *pBytecodeSizeOut);
			}
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
			if (FAILED(hr))
			{
				ID3DBlob* pBlobOrig;
				D3DCreateBlob(BytecodeLength, &pBlobOrig);
				std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
				wchar_t origFileName[MAX_PATH];
				swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigShaderRegex.txt", hash, L"cs");
				DMWritePatchFailure(pBlobOrig, origFileName);

				LogDebug(" failed to create shader regex patched shader - %i \n", hr);
				ID3DBlob* pBlob;
				D3DCreateBlob(*pBytecodeSizeOut, &pBlob);
				std::memcpy(pBlob->GetBufferPointer(), pBytecodeOut->data(), pBlob->GetBufferSize());
				wchar_t fileName[MAX_PATH];
				swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_ShaderRegex.txt", hash, L"cs");
				DMWritePatchFailure(pBlob, fileName);
			}
			pBound2DTexturesOrig = &bound2DTexturesOrig;
			pUAVsOrig = &uavsOrig;

			pOrigShader = KeepOriginalShader<ID3D11ComputeShader, &HackerDeviceDirectMode::CreateOriginalComputeShader>
				(hash, *ppShaderOverride, L"cs", pShaderBytecode, BytecodeLength, pClassLinkage, &pBound2DTexturesOrig, &pUAVsOrig);

			shaderFix = true;
			*ppShaderWrapper = new HackerComputeShader(this, pRealShader, pOrigShader, hash, shaderFix, false, *ppShaderOverride, pInfoText, &bound2DTextures, pBound2DTexturesOrig, &uavs, pUAVsOrig, contains2DUAV);
			return hr;
		}
		else
		{
			DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg);
		}
	}
	else {
		DMShaderReflection(pShaderBytecode, BytecodeLength, &bound2DTextures, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg);
	}
	if (contains2DUAV)
	{
		if (PatchD3D11ShaderDirectModeUAV(pShaderBytecode, BytecodeLength, pBytecodeOut, pBytecodeSizeOut)) {
			hr = GetPassThroughOrigDevice1()->CreateComputeShader(pBytecodeOut->data(), *pBytecodeSizeOut, pClassLinkage, &pRealShader);
			if (FAILED(hr))
			{
				LogDebug(" failed to create 2D UAV patched shader - %i \n", hr);
				ID3DBlob* pBlobOrig;
				D3DCreateBlob(BytecodeLength, &pBlobOrig);
				std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
				wchar_t origFileName[MAX_PATH];
				swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"cs");
				DMWritePatchFailure(pBlobOrig, origFileName);

				ID3DBlob* pBlobUAVArray;
				D3DCreateBlob(*pBytecodeSizeOut, &pBlobUAVArray);
				std::memcpy(pBlobUAVArray->GetBufferPointer(), pBytecodeOut->data(), pBlobUAVArray->GetBufferSize());
				wchar_t fileName[MAX_PATH];
				swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_UAVArray.txt", hash, L"cs");
				DMWritePatchFailure(pBlobUAVArray, fileName);
			}
		}
		else {
			LogDebug(" failed to create 2D UAV patched shader \n");
			ID3DBlob* pBlobOrig;
			D3DCreateBlob(BytecodeLength, &pBlobOrig);
			std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
			wchar_t origFileName[MAX_PATH];
			swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"cs");
			DMWritePatchFailure(pBlobOrig, origFileName);
		}
	}
	if (FAILED(hr))
	{
		hr = GetPassThroughOrigDevice1()->CreateComputeShader(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);
		if (FAILED(hr))
			return hr;
	}
	*ppShaderWrapper = new HackerComputeShader(this, pRealShader, pOrigShader, hash, shaderFix, false,  *ppShaderOverride, pInfoText, &bound2DTextures, pBound2DTexturesOrig, &uavs, pUAVsOrig, contains2DUAV);
	return hr;
}
/*** IUnknown methods ***/

STDMETHODIMP_(ULONG) HackerDeviceDirectMode::AddRef(THIS)
{
	return HackerDevice::AddRef();
}

STDMETHODIMP_(ULONG) HackerDeviceDirectMode::Release(THIS)
{
	ULONG ulRef = mOrigDevice1->Release();
	LogDebug("HackerDeviceDirectMode::Release counter=%d, this=%p\n", ulRef, this);

	if ((ulRef - migotoResourceCount) <= 0)
	{
		if (!gLogDebug)
			LogInfo("HackerDeviceDirectMode::Release counter=%d, this=%p\n", ulRef, this);
		LogInfo("  deleting self\n");

		if (mStereoHandle && G->gDirectMode == DirectMode::Nvidia_DX11)
			NvAPI_Stereo_Deactivate(mStereoHandle);

		Delete();
		DeleteCriticalSection(&mRasterStatesCS);
		DeleteCriticalSection(&mRasterStatesCS1);

		if (G->dm_hud_detection > 0)
			DeleteCriticalSection(&mHudRTVDescsCS);

		if (G->auto_detect_depth_buffer)
		{
			DeleteCriticalSection(&csDepthSources);
			DeleteCriticalSection(&mCSDeferredPossibleDepthBuffers);
			if (G->preserve_depth_buffers)
				DeleteCriticalSection(&preserve_clear_cs);
			DeleteCriticalSection(&stats_cs);
		}
		if (mHudTex)
		{
			long result = mHudTex->Release();
			mHudTex = 0;
			LogInfo("  releasing stereo parameters mHudTex, result = %d\n", result);
		}
		if (mHudSRV)
		{
			long result = mHudSRV->Release();
			mHudSRV = 0;
			LogInfo("  releasing stereo parameters mHudSRV, result = %d\n", result);
		}
		if (mHudRTV)
		{
			long result = mHudRTV->Release();
			mHudRTV = 0;
			LogInfo("  releasing stereo parameters mHudRTV, result = %d\n", result);
		}
		if (mHudBS)
		{
			long result = mHudBS->Release();
			mHudBS = 0;
			LogInfo("  releasing stereo parameters mHudBS, result = %d\n", result);
		}
		/*if (matrix_copied_constant_buffer)
		{

			long result = matrix_copied_constant_buffer->Release();
			matrix_copied_constant_buffer = 0;
			LogInfo("  releasing matrix_copied_constant_buffer, result = %d\n", result);
		}*/
		/*if (copied_matrix)
		{

			long result = copied_matrix->Release();
			copied_matrix = 0;
			LogInfo("  releasing copied_matrix, result = %d\n", result);
		}*/
		DeleteCriticalSection(&copied_matrix_cs);
		/*if (left)
		{

			long result = left->Release();
			left = 0;
			LogInfo("  releasing stereo parameters left, result = %d\n", result);
		}
		if (right)
		{

			long result = right->Release();
			right = 0;
			LogInfo("  releasing stereo parameters right, result = %d\n", result);
		}
		if (leftSRV)
		{

			long result = leftSRV->Release();
			leftSRV = 0;
			LogInfo("  releasing stereo parameters leftSRV, result = %d\n", result);
		}
		if (rightSRV)
		{

			long result = rightSRV->Release();
			rightSRV = 0;
			LogInfo("  releasing stereo parameters rightSRV, result = %d\n", result);
		}*/
		if (mStereoParamsBuf) {
			left = 0;
			right = 0;
			LogInfo("  releasing stereo parameters buf \n");
			mStereoParamsBuf->Release();
		}
		if (mStereoParamsSRV) {
			leftSRV = 0;
			rightSRV = 0;
			LogInfo("  releasing stereo parameters srv \n");
			mStereoParamsSRV->Release();
		}
		if (monoLeftSRV)
		{

			long result = monoLeftSRV->Release();
			monoLeftSRV = 0;
			LogInfo("  releasing stereo parameters monoLeftSRV, result = %d\n", result);
		}
		if (monoRightSRV)
		{

			long result = monoRightSRV->Release();
			monoRightSRV = 0;
			LogInfo("  releasing stereo parameters monoRightSRV, result = %d\n", result);
		}
		if (mono_left)
		{

			long result = mono_left->Release();
			mono_left = 0;
			LogInfo("  releasing stereo parameters mono_left, result = %d\n", result);
		}
		if (mono_right)
		{

			long result = mono_right->Release();
			mono_right = 0;
			LogInfo("  releasing stereo parameters mono_right, result = %d\n", result);
		}
		if (mono_left_cb)
		{

			long result = mono_left_cb->Release();
			mono_left_cb = 0;
			LogInfo("  releasing stereo parameters mono_left_cb, result = %d\n", result);
		}
		if (mono_right_cb)
		{

			long result = mono_right_cb->Release();
			mono_right_cb = 0;
			LogInfo("  releasing stereo parameters mono_right_cb, result = %d\n", result);
		}
		if (mResolveShaderMax)
		{
			long result = mResolveShaderMax->Release();
			mResolveShaderMax = 0;
			LogInfo("  releasing stereo parameters mResolveShaderMax, result = %d\n", result);
		}
		if (mResolveShaderMin)
		{
			long result = mResolveShaderMin->Release();
			mResolveShaderMin = 0;
			LogInfo("  releasing stereo parameters mResolveShaderMin, result = %d\n", result);
		}
		if (mResolveShaderArrayMax)
		{
			long result = mResolveShaderArrayMax->Release();
			mResolveShaderArrayMax = 0;
			LogInfo("  releasing stereo parameters mResolveShaderArrayMax, result = %d\n", result);
		}
		if (mResolveShaderArrayMin)
		{
			long result = mResolveShaderArrayMin->Release();
			mResolveShaderArrayMin = 0;
			LogInfo("  releasing stereo parameters mResolveShaderArrayMin, result = %d\n", result);
		}
		if (mResolveShaderAvg)
		{
			long result = mResolveShaderAvg->Release();
			mResolveShaderAvg = 0;
			LogInfo("  releasing stereo parameters mResolveShaderAvg, result = %d\n", result);
		}
		if (mResolveShaderArrayAvg)
		{
			long result = mResolveShaderArrayAvg->Release();
			mResolveShaderArrayAvg = 0;
			LogInfo("  releasing stereo parameters mResolveShaderArrayAvg, result = %d\n", result);
		}
		/*if (mResolveShaderMax2)
		{
			long result = mResolveShaderMax2->Release();
			mResolveShaderMax2 = 0;
			LogInfo("  releasing stereo parameters mResolveShaderMax2, result = %d\n", result);
		}
		if (mResolveShaderMin2)
		{
			long result = mResolveShaderMin2->Release();
			mResolveShaderMin2 = 0;
			LogInfo("  releasing stereo parameters mResolveShaderMin2, result = %d\n", result);
		}
		if (mResolveShaderArrayMax2)
		{
			long result = mResolveShaderArrayMax2->Release();
			mResolveShaderArrayMax2 = 0;
			LogInfo("  releasing stereo parameters mResolveShaderArrayMax2, result = %d\n", result);
		}
		if (mResolveShaderArrayMin2)
		{
			long result = mResolveShaderArrayMin2->Release();
			mResolveShaderArrayMin2 = 0;
			LogInfo("  releasing stereo parameters mResolveShaderArrayMin2, result = %d\n", result);
		}*/
		if (mResolveShaderAvg2)
		{
			long result = mResolveShaderAvg2->Release();
			mResolveShaderAvg2 = 0;
			LogInfo("  releasing stereo parameters mResolveShaderAvg2, result = %d\n", result);
		}
		if (mResolveShaderArrayAvg2)
		{
			long result = mResolveShaderArrayAvg2->Release();
			mResolveShaderArrayAvg2 = 0;
			LogInfo("  releasing stereo parameters mResolveShaderArrayAvg2, result = %d\n", result);
		}
		/*if (mResolveShaderMax3)
		{
			long result = mResolveShaderMax3->Release();
			mResolveShaderMax3 = 0;
			LogInfo("  releasing stereo parameters mResolveShaderMax3, result = %d\n", result);
		}
		if (mResolveShaderMin3)
		{
			long result = mResolveShaderMin3->Release();
			mResolveShaderMin3 = 0;
			LogInfo("  releasing stereo parameters mResolveShaderMin3, result = %d\n", result);
		}
		if (mResolveShaderArrayMax3)
		{
			long result = mResolveShaderArrayMax3->Release();
			mResolveShaderArrayMax3 = 0;
			LogInfo("  releasing stereo parameters mResolveShaderArrayMax3, result = %d\n", result);
		}
		if (mResolveShaderArrayMin3)
		{
			long result = mResolveShaderArrayMin3->Release();
			mResolveShaderArrayMin3 = 0;
			LogInfo("  releasing stereo parameters mResolveShaderArrayMin3, result = %d\n", result);
		}*/
		if (mResolveShaderAvg3)
		{
			long result = mResolveShaderAvg3->Release();
			mResolveShaderAvg3 = 0;
			LogInfo("  releasing stereo parameters mResolveShaderAvg3, result = %d\n", result);
		}
		if (mResolveShaderArrayAvg3)
		{
			long result = mResolveShaderArrayAvg3->Release();
			mResolveShaderArrayAvg3 = 0;
			LogInfo("  releasing stereo parameters mResolveShaderArrayAvg3, result = %d\n", result);
		}
		/*if (mResolveShaderMax4)
		{
			long result = mResolveShaderMax4->Release();
			mResolveShaderMax4 = 0;
			LogInfo("  releasing stereo parameters mResolveShaderMax4, result = %d\n", result);
		}
		if (mResolveShaderMin4)
		{
			long result = mResolveShaderMin4->Release();
			mResolveShaderMin4 = 0;
			LogInfo("  releasing stereo parameters mResolveShaderMin4, result = %d\n", result);
		}
		if (mResolveShaderArrayMax4)
		{
			long result = mResolveShaderArrayMax4->Release();
			mResolveShaderArrayMax4 = 0;
			LogInfo("  releasing stereo parameters mResolveShaderArrayMax4, result = %d\n", result);
		}
		if (mResolveShaderArrayMin4)
		{
			long result = mResolveShaderArrayMin4->Release();
			mResolveShaderArrayMin4 = 0;
			LogInfo("  releasing stereo parameters mResolveShaderArrayMin4, result = %d\n", result);
		}*/
		if (mResolveShaderAvg4)
		{
			long result = mResolveShaderAvg4->Release();
			mResolveShaderAvg4 = 0;
			LogInfo("  releasing stereo parameters mResolveShaderAvg4, result = %d\n", result);
		}
		if (mResolveShaderArrayAvg4)
		{
			long result = mResolveShaderArrayAvg4->Release();
			mResolveShaderArrayAvg4 = 0;
			LogInfo("  releasing stereo parameters mResolveShaderArrayAvg4, result = %d\n", result);
		}
		if (auto_convergence_buf)
		{
			long result = auto_convergence_buf->Release();
			auto_convergence_buf = 0;
			LogInfo("  releasing auto_convergence_buf, result = %d\n", result);
		}
		if (auto_convergence_rtv)
		{
			long result = auto_convergence_rtv->Release();
			auto_convergence_rtv = 0;
			LogInfo("  releasing auto_convergence_rtv, result = %d\n", result);
		}
		if (auto_convergence_staging_buf)
		{
			long result = auto_convergence_staging_buf->Release();
			auto_convergence_staging_buf = 0;
			LogInfo("  releasing auto_convergence_staging_buf, result = %d\n", result);
		}
		if (nearest_w_uav_buf)
		{
			long result = nearest_w_uav_buf->Release();
			nearest_w_uav_buf = 0;
			LogInfo("  releasing nearest_w_uav_buf, result = %d\n", result);
		}
		if (auto_convergence_uav_cpu_buf)
		{
			long result = auto_convergence_uav_cpu_buf->Release();
			auto_convergence_uav_cpu_buf = 0;
			LogInfo("  releasing auto_convergence_uav_cpu_buf, result = %d\n", result);
		}
		if (auto_convergence_uav_buf)
		{
			long result = auto_convergence_uav_buf->Release();
			auto_convergence_uav_buf = 0;
			LogInfo("  releasing auto_convergence_uav_buf, result = %d\n", result);
		}
		if (auto_convergence_uav_gpu_buf)
		{
			long result = auto_convergence_uav_gpu_buf->Release();
			auto_convergence_uav_gpu_buf = 0;
			LogInfo("  releasing auto_convergence_uav_gpu_buf, result = %d\n", result);
		}
		if (auto_convergence_uav_staging_buf)
		{
			long result = auto_convergence_uav_staging_buf->Release();
			auto_convergence_uav_staging_buf = 0;
			LogInfo("  releasing auto_convergence_uav_staging_buf, result = %d\n", result);
		}
		if (nearest_w_uav_staging_buf)
		{
			long result = nearest_w_uav_staging_buf->Release();
			nearest_w_uav_staging_buf = 0;
			LogInfo("  releasing nearest_w_uav_staging_buf, result = %d\n", result);
		}
		if (auto_convergence_uav_gpu_uav)
		{
			long result = auto_convergence_uav_gpu_uav->Release();
			auto_convergence_uav_gpu_uav = 0;
			LogInfo("  releasing auto_convergence_uav_gpu_uav, result = %d\n", result);
		}
		if (auto_convergence_uav)
		{
			long result = auto_convergence_uav->Release();
			auto_convergence_uav = 0;
			LogInfo("  releasing auto_convergence_uav, result = %d\n", result);
		}
		if (buffers_staging)
		{
			long result = buffers_staging->Release();
			buffers_staging = 0;
			LogInfo("  releasing buffers_staging, result = %d\n", result);
		}
		if (depth_info_params_buf)
		{
			long result = depth_info_params_buf->Release();
			depth_info_params_buf = 0;
			LogInfo("  releasing depth_info_params_buf, result = %d\n", result);
		}
		if (depth_input_buf)
		{
			long result = depth_input_buf->Release();
			depth_input_buf = 0;
			LogInfo("  releasing depth_input_buf, result = %d\n", result);
		}


		if (auto_convergence_uav_result_buf)
		{
			long result = auto_convergence_uav_result_buf->Release();
			auto_convergence_uav_result_buf = 0;
			LogInfo("  releasing auto_convergence_uav_result_buf, result = %d\n", result);
		}
		if (auto_convergence_uav_result)
		{
			long result = auto_convergence_uav_result->Release();
			auto_convergence_uav_result = 0;
			LogInfo("  releasing auto_convergence_uav_result, result = %d\n", result);
		}
		if (auto_convergence_uav_result_staging_buf)
		{
			long result = auto_convergence_uav_result_staging_buf->Release();
			auto_convergence_uav_result_staging_buf = 0;
			LogInfo("  releasing auto_convergence_uav_result_staging_buf, result = %d\n", result);
		}
		/*if (depth_input_uav)
		{
			long result = depth_input_uav->Release();
			depth_input_uav = 0;
			LogInfo("  releasing depth_input_uav, result = %d\n", result);
		}*/
		if (auto_convergence_downscale128)
		{
			long result = auto_convergence_downscale128->Release();
			auto_convergence_downscale128 = 0;
			LogInfo("  releasing auto_convergence_downscale128, result = %d\n", result);
		}
		if (auto_convergence_downscale128_cs)
		{
			long result = auto_convergence_downscale128_cs->Release();
			auto_convergence_downscale128_cs = 0;
			LogInfo("  releasing auto_convergence_downscale128_cs, result = %d\n", result);
		}
		if (auto_convergence_cs_4_2)
		{
			long result = auto_convergence_cs_4_2->Release();
			auto_convergence_cs_4_2 = 0;
			LogInfo("  releasing auto_convergence_cs_4_2, result = %d\n", result);
		}
		if (auto_convergence_cs_4_2_uav)
		{
			long result = auto_convergence_cs_4_2_uav->Release();
			auto_convergence_cs_4_2_uav = 0;
			LogInfo("  releasing auto_convergence_cs_4_2_uav, result = %d\n", result);
		}
		if (auto_convergence_cs_uav)
		{
			long result = auto_convergence_cs_uav->Release();
			auto_convergence_cs_uav = 0;
			LogInfo("  releasing auto_convergence_cs_uav, result = %d\n", result);
		}
		if (auto_convergence_cs_rtv)
		{
			long result = auto_convergence_cs_rtv->Release();
			auto_convergence_cs_rtv = 0;
			LogInfo("  releasing auto_convergence_cs_rtv, result = %d\n", result);
		}
		if (auto_convergence_cs_srv)
		{
			long result = auto_convergence_cs_srv->Release();
			auto_convergence_cs_srv = 0;
			LogInfo("  releasing auto_convergence_cs_srv, result = %d\n", result);
		}
		if (auto_convergence_downscale64)
		{
			long result = auto_convergence_downscale64->Release();
			auto_convergence_downscale64 = 0;
			LogInfo("  releasing auto_convergence_downscale64, result = %d\n", result);
		}
		if (auto_convergence_downscale32)
		{
			long result = auto_convergence_downscale32->Release();
			auto_convergence_downscale32 = 0;
			LogInfo("  releasing auto_convergence_downscale32, result = %d\n", result);
		}
		if (auto_convergence_downscale16)
		{
			long result = auto_convergence_downscale16->Release();
			auto_convergence_downscale16 = 0;
			LogInfo("  releasing auto_convergence_downscale16, result = %d\n", result);
		}
		if (auto_convergence_downscale8)
		{
			long result = auto_convergence_downscale8->Release();
			auto_convergence_downscale8 = 0;
			LogInfo("  releasing auto_convergence_downscale8, result = %d\n", result);
		}
		if (auto_convergence_downscale4)
		{
			long result = auto_convergence_downscale4->Release();
			auto_convergence_downscale4 = 0;
			LogInfo("  releasing auto_convergence_downscale4, result = %d\n", result);
		}
		if (auto_convergence_downscale2)
		{
			long result = auto_convergence_downscale2->Release();
			auto_convergence_downscale2 = 0;
			LogInfo("  releasing auto_convergence_downscale2, result = %d\n", result);
		}
		if (auto_convergence_downscale1)
		{
			long result = auto_convergence_downscale1->Release();
			auto_convergence_downscale1 = 0;
			LogInfo("  releasing auto_convergence_downscale1, result = %d\n", result);
		}
		if (auto_convergence_downscale128_srv)
		{
			long result = auto_convergence_downscale128_srv->Release();
			auto_convergence_downscale128_srv = 0;
			LogInfo("  releasing auto_convergence_downscale128_srv, result = %d\n", result);
		}
		if (auto_convergence_downscale64_srv)
		{
			long result = auto_convergence_downscale64_srv->Release();
			auto_convergence_downscale64_srv = 0;
			LogInfo("  releasing auto_convergence_downscale64_srv, result = %d\n", result);
		}
		if (auto_convergence_downscale32_srv)
		{
			long result = auto_convergence_downscale32_srv->Release();
			auto_convergence_downscale32_srv = 0;
			LogInfo("  releasing auto_convergence_downscale32_srv, result = %d\n", result);
		}
		if (auto_convergence_downscale16_srv)
		{
			long result = auto_convergence_downscale16_srv->Release();
			auto_convergence_downscale16_srv = 0;
			LogInfo("  releasing auto_convergence_downscale16_srv, result = %d\n", result);
		}
		if (auto_convergence_downscale8_srv)
		{
			long result = auto_convergence_downscale8_srv->Release();
			auto_convergence_downscale8_srv = 0;
			LogInfo("  releasing auto_convergence_downscale8_srv, result = %d\n", result);
		}
		if (auto_convergence_downscale4_srv)
		{
			long result = auto_convergence_downscale4_srv->Release();
			auto_convergence_downscale4_srv = 0;
			LogInfo("  releasing auto_convergence_downscale4_srv, result = %d\n", result);
		}
		if (auto_convergence_downscale2_srv)
		{
			long result = auto_convergence_downscale2_srv->Release();
			auto_convergence_downscale2_srv = 0;
			LogInfo("  releasing auto_convergence_downscale2_srv, result = %d\n", result);
		}
		if (auto_convergence_downscale1_srv)
		{
			long result = auto_convergence_downscale1_srv->Release();
			auto_convergence_downscale1_srv = 0;
			LogInfo("  releasing auto_convergence_downscale1_srv, result = %d\n", result);
		}
		if (auto_convergence_downscale128_rtv)
		{
			long result = auto_convergence_downscale128_rtv->Release();
			auto_convergence_downscale128_rtv = 0;
			LogInfo("  releasing auto_convergence_downscale128_rtv, result = %d\n", result);
		}
		if (auto_convergence_downscale64_rtv)
		{
			long result = auto_convergence_downscale64_rtv->Release();
			auto_convergence_downscale64_rtv = 0;
			LogInfo("  releasing auto_convergence_downscale64_rtv, result = %d\n", result);
		}
		if (auto_convergence_downscale32_rtv)
		{
			long result = auto_convergence_downscale32_rtv->Release();
			auto_convergence_downscale32_rtv = 0;
			LogInfo("  releasing auto_convergence_downscale32_rtv, result = %d\n", result);
		}
		if (auto_convergence_downscale16_rtv)
		{
			long result = auto_convergence_downscale16_rtv->Release();
			auto_convergence_downscale16_rtv = 0;
			LogInfo("  releasing auto_convergence_downscale16_rtv, result = %d\n", result);
		}
		if (auto_convergence_downscale8_rtv)
		{
			long result = auto_convergence_downscale8_rtv->Release();
			auto_convergence_downscale8_rtv = 0;
			LogInfo("  releasing auto_convergence_downscale8_rtv, result = %d\n", result);
		}
		if (auto_convergence_downscale4_rtv)
		{
			long result = auto_convergence_downscale4_rtv->Release();
			auto_convergence_downscale4_rtv = 0;
			LogInfo("  releasing auto_convergence_downscale4_rtv, result = %d\n", result);
		}
		if (auto_convergence_downscale2_rtv)
		{
			long result = auto_convergence_downscale2_rtv->Release();
			auto_convergence_downscale2_rtv = 0;
			LogInfo("  releasing auto_convergence_downscale2_rtv, result = %d\n", result);
		}
		if (auto_convergence_downscale1_rtv)
		{
			long result = auto_convergence_downscale1_rtv->Release();
			auto_convergence_downscale1_rtv = 0;
			LogInfo("  releasing auto_convergence_downscale1_rtv, result = %d\n", result);
		}
		if (mFullscreenQuadVS)
		{
			long result = mFullscreenQuadVS->Release();
			mFullscreenQuadVS = 0;
			LogInfo("  releasing mFullscreenQuadVS, result = %d\n", result);
		}
		if (mSamplePS)
		{
			long result = mSamplePS->Release();
			mSamplePS = 0;
			LogInfo("  releasing mSamplePS, result = %d\n", result);
		}
		if (mtnbscaledCS)
		{
			long result = mtnbscaledCS->Release();
			mtnbscaledCS = 0;
			LogInfo("  releasing mtnbscaledCS, result = %d\n", result);
		}
		if (msbsscaledCS)
		{
			long result = msbsscaledCS->Release();
			msbsscaledCS = 0;
			LogInfo("  releasing msbsscaledCS, result = %d\n", result);
		}
		if (mtnbscaledCS3DV)
		{
			long result = mtnbscaledCS3DV->Release();
			mtnbscaledCS3DV = 0;
			LogInfo("  releasing mtnbscaledCS3DV, result = %d\n", result);
		}
		if (msbsscaledCS3DV)
		{
			long result = msbsscaledCS3DV->Release();
			msbsscaledCS3DV = 0;
			LogInfo("  releasing msbsscaledCS3DV, result = %d\n", result);
		}
		if (mScaleFromArrayTNBReversedPS)
		{
			long result = mScaleFromArrayTNBReversedPS->Release();
			mScaleFromArrayTNBReversedPS = 0;
			LogInfo("  releasing mScaleFromArrayTNBReversedPS, result = %d\n", result);
		}
		if (mScaleFromArrayTNBReversedPS3DV)
		{
			long result = mScaleFromArrayTNBReversedPS3DV->Release();
			mScaleFromArrayTNBReversedPS3DV = 0;
			LogInfo("  releasing mScaleFromArrayTNBReversedPS3DV, result = %d\n", result);
		}
		if (mScaleFromArraySBSReversedPS)
		{
			long result = mScaleFromArraySBSReversedPS->Release();
			mScaleFromArraySBSReversedPS = 0;
			LogInfo("  releasing mScaleFromArraySBSReversedPS, result = %d\n", result);
		}
		if (mScaleFromArraySBSReversedPS3DV)
		{
			long result = mScaleFromArraySBSReversedPS3DV->Release();
			mScaleFromArraySBSReversedPS3DV = 0;
			LogInfo("  releasing mScaleFromArraySBSReversedPS3DV, result = %d\n", result);
		}
		if (mScaleFromArrayInterlacedPS)
		{
			long result = mScaleFromArrayInterlacedPS->Release();
			mScaleFromArrayInterlacedPS = 0;
			LogInfo("  releasing mScaleFromArrayInterlacedPS, result = %d\n", result);
		}
		if (mScaleFromArrayInterlacedPS3DV)
		{
			long result = mScaleFromArrayInterlacedPS3DV->Release();
			mScaleFromArrayInterlacedPS3DV = 0;
			LogInfo("  releasing mScaleFromArrayInterlacedPS3DV, result = %d\n", result);
		}
		if (mScaleFromArrayInterlacedReversedPS)
		{
			long result = mScaleFromArrayInterlacedReversedPS->Release();
			mScaleFromArrayInterlacedReversedPS = 0;
			LogInfo("  releasing mScaleFromArrayInterlacedReversedPS, result = %d\n", result);
		}
		if (mScaleFromArrayInterlacedReversedPS3DV)
		{
			long result = mScaleFromArrayInterlacedReversedPS3DV->Release();
			mScaleFromArrayInterlacedReversedPS3DV = 0;
			LogInfo("  releasing mScaleFromArrayInterlacedReversedPS3DV, result = %d\n", result);
		}
		if (mtnbreversedscaledCS)
		{
			long result = mtnbreversedscaledCS->Release();
			mtnbreversedscaledCS = 0;
			LogInfo("  releasing mtnbreversedscaledCS, result = %d\n", result);
		}
		if (msbsreversedscaledCS)
		{
			long result = msbsreversedscaledCS->Release();
			msbsreversedscaledCS = 0;
			LogInfo("  releasing msbsreversedscaledCS, result = %d\n", result);
		}
		if (mtnbreversedscaledCS3DV)
		{
			long result = mtnbreversedscaledCS3DV->Release();
			mtnbreversedscaledCS3DV = 0;
			LogInfo("  releasing mtnbreversedscaledCS3DV, result = %d\n", result);
		}
		if (msbsreversedscaledCS3DV)
		{
			long result = msbsreversedscaledCS3DV->Release();
			msbsreversedscaledCS3DV = 0;
			LogInfo("  releasing msbsreversedscaledCS3DV, result = %d\n", result);
		}
		if (minterlacedscaledCS)
		{
			long result = minterlacedscaledCS->Release();
			minterlacedscaledCS = 0;
			LogInfo("  releasing minterlacedscaledCS, result = %d\n", result);
		}
		if (minterlacedscaledCS3DV)
		{
			long result = minterlacedscaledCS3DV->Release();
			minterlacedscaledCS3DV = 0;
			LogInfo("  releasing minterlacedscaledCS3DV, result = %d\n", result);
		}
		if (minterlacedreversedscaledCS)
		{
			long result = minterlacedreversedscaledCS->Release();
			minterlacedreversedscaledCS = 0;
			LogInfo("  releasing minterlacedreversedscaledCS, result = %d\n", result);
		}
		if (minterlacedreversedscaledCS3DV)
		{
			long result = minterlacedreversedscaledCS3DV->Release();
			minterlacedreversedscaledCS3DV = 0;
			LogInfo("  releasing minterlacedreversedscaledCS3DV, result = %d\n", result);
		}
		if (mScaleFromArrayCheckerboardPS)
		{
			long result = mScaleFromArrayCheckerboardPS->Release();
			mScaleFromArrayCheckerboardPS = 0;
			LogInfo("  releasing mScaleFromArrayCheckerboardPS, result = %d\n", result);
		}
		if (mScaleFromArrayCheckerboardPS3DV)
		{
			long result = mScaleFromArrayCheckerboardPS3DV->Release();
			mScaleFromArrayCheckerboardPS3DV = 0;
			LogInfo("  releasing mScaleFromArrayCheckerboardPS3DV, result = %d\n", result);
		}
		if (mScaleFromArrayCheckerboardReversedPS3DV)
		{
			long result = mScaleFromArrayCheckerboardReversedPS3DV->Release();
			mScaleFromArrayCheckerboardReversedPS3DV = 0;
			LogInfo("  releasing mScaleFromArrayCheckerboardReversedPS3DV, result = %d\n", result);
		}
		if (mScaleFromArrayCheckerboardReversedPS)
		{
			long result = mScaleFromArrayCheckerboardReversedPS->Release();
			mScaleFromArrayCheckerboardReversedPS = 0;
			LogInfo("  releasing mScaleFromArrayCheckerboardReversedPS, result = %d\n", result);
		}
		if (mcheckerboardscaledCS)
		{
			long result = mcheckerboardscaledCS->Release();
			mcheckerboardscaledCS = 0;
			LogInfo("  releasing mcheckerboardscaledCS, result = %d\n", result);
		}
		if (mcheckerboardscaledCS3DV)
		{
			long result = mcheckerboardscaledCS3DV->Release();
			mcheckerboardscaledCS3DV = 0;
			LogInfo("  releasing mcheckerboardscaledCS3DV, result = %d\n", result);
		}
		if (mcheckerboardreversedscaledCS3DV)
		{
			long result = mcheckerboardreversedscaledCS3DV->Release();
			mcheckerboardreversedscaledCS3DV = 0;
			LogInfo("  releasing mcheckerboardreversedscaledCS3DV, result = %d\n", result);
		}
		if (mcheckerboardreversedscaledCS)
		{
			long result = mcheckerboardreversedscaledCS->Release();
			mcheckerboardreversedscaledCS = 0;
			LogInfo("  releasing mcheckerboardreversedscaledCS, result = %d\n", result);
		}

		if (mScaleFromArrayTNBPS)
		{
			long result = mScaleFromArrayTNBPS->Release();
			mScaleFromArrayTNBPS = 0;
			LogInfo("  releasing mScaleFromArrayTNBPS, result = %d\n", result);
		}
		if (mScaleFromArraySBSPS)
		{
			long result = mScaleFromArraySBSPS->Release();
			mScaleFromArraySBSPS = 0;
			LogInfo("  releasing mScaleFromArraySBSPS, result = %d\n", result);
		}
		if (mScaleFromArraySBSPS3DV)
		{
			long result = mScaleFromArraySBSPS3DV->Release();
			mScaleFromArraySBSPS3DV = 0;
			LogInfo("  releasing mScaleFromArraySBSPS3DV, result = %d\n", result);
		}
		if (mScaleFromArrayTNBPS3DV)
		{
			long result = mScaleFromArrayTNBPS3DV->Release();
			mScaleFromArrayTNBPS3DV = 0;
			LogInfo("  releasing mScaleFromArrayTNBPS3DV, result = %d\n", result);
		}
		if (mArrayToDoubleWidthPS)
		{
			long result = mArrayToDoubleWidthPS->Release();
			mArrayToDoubleWidthPS = 0;
			LogInfo("  releasing mArrayToDoubleWidthPS, result = %d\n", result);
		}
		if (mArrayToDoubleWidthMSPS)
		{
			long result = mArrayToDoubleWidthMSPS->Release();
			mArrayToDoubleWidthMSPS = 0;
			LogInfo("  releasing mArrayToDoubleWidthMSPS, result = %d\n", result);
		}
		if (mArrayToDoubleWidthPS3DV)
		{
			long result = mArrayToDoubleWidthPS3DV->Release();
			mArrayToDoubleWidthPS3DV = 0;
			LogInfo("  releasing mArrayToDoubleWidthPS3DV, result = %d\n", result);
		}
		if (mArrayToDoubleWidthMSPS3DV)
		{
			long result = mArrayToDoubleWidthMSPS3DV->Release();
			mArrayToDoubleWidthMSPS3DV = 0;
			LogInfo("  releasing mArrayToDoubleWidthMSPS3DV, result = %d\n", result);
		}

		if (mScaleVS)
		{
			long result = mScaleVS->Release();
			mScaleVS = 0;
			LogInfo("  releasing mScaleVS, result = %d\n", result);
		}
		if (mScalePS)
		{
			long result = mScalePS->Release();
			mScalePS = 0;
			LogInfo("  releasing mScalePS, result = %d\n", result);
		}
		if (mAutoConvergenceDownscale)
		{
			long result = mAutoConvergenceDownscale->Release();
			mAutoConvergenceDownscale = 0;
			LogInfo("  releasing mAutoConvergenceDownscale, result = %d\n", result);
		}
		if (mAutoConvergenceDownscaleHalfMax)
		{
			long result = mAutoConvergenceDownscaleHalfMax->Release();
			mAutoConvergenceDownscaleHalfMax = 0;
			LogInfo("  releasing mAutoConvergenceDownscaleHalfMax, result = %d\n", result);
		}
		if (mAutoConvergenceDownscaleHalfMaxUAV)
		{
			long result = mAutoConvergenceDownscaleHalfMaxUAV->Release();
			mAutoConvergenceDownscaleHalfMaxUAV = 0;
			LogInfo("  releasing mAutoConvergenceDownscaleHalfMaxUAV, result = %d\n", result);
		}
		if (mAutoConvergenceAutoHudUAV)
		{
			long result = mAutoConvergenceAutoHudUAV->Release();
			mAutoConvergenceAutoHudUAV = 0;
			LogInfo("  releasing mAutoConvergenceAutoHudUAV, result = %d\n", result);
		}
		if (mAutoConvergenceUAV)
		{
			long result = mAutoConvergenceUAV->Release();
			mAutoConvergenceUAV = 0;
			LogInfo("  releasing mAutoConvergenceUAV, result = %d\n", result);
		}
		if (mUpdateSep)
		{
			long result = mUpdateSep->Release();
			mUpdateSep = 0;
			LogInfo("  releasing mUpdateSep, result = %d\n", result);
		}
		if (mUpdateStereoParams)
		{
			long result = mUpdateStereoParams->Release();
			mUpdateStereoParams = 0;
			LogInfo("  releasing mUpdateStereoParams, result = %d\n", result);
		}
		if (mUpdateStereoParamsNearestW)
		{
			long result = mUpdateStereoParamsNearestW->Release();
			mUpdateStereoParamsNearestW = 0;
			LogInfo("  releasing mUpdateStereoParamsNearestW, result = %d\n", result);
		}
		if (mUpdateConv)
		{
			long result = mUpdateConv->Release();
			mUpdateConv = 0;
			LogInfo("  releasing mUpdateConv, result = %d\n", result);
		}
		if (mUpdateIniParamsCS)
		{
			long result = mUpdateIniParamsCS->Release();
			mUpdateIniParamsCS = 0;
			LogInfo("  releasing mUpdateIniParamsCS, result = %d\n", result);
		}
		if (mAutoConvergenceUAVMinCS_32_16)
		{
			long result = mAutoConvergenceUAVMinCS_32_16->Release();
			mAutoConvergenceUAVMinCS_32_16 = 0;
			LogInfo("  releasing mAutoConvergenceUAVMinCS_32_16, result = %d\n", result);
		}
		if (mAutoConvergenceUAVMaxCS_32_16)
		{
			long result = mAutoConvergenceUAVMaxCS_32_16->Release();
			mAutoConvergenceUAVMaxCS_32_16 = 0;
			LogInfo("  releasing mAutoConvergenceUAVMaxCS_32_16, result = %d\n", result);
		}
		if (mAutoConvergenceUAVMinCS_4_2)
		{
			long result = mAutoConvergenceUAVMinCS_4_2->Release();
			mAutoConvergenceUAVMinCS_4_2 = 0;
			LogInfo("  releasing mAutoConvergenceUAVMinCS_4_2, result = %d\n", result);
		}
		if (mAutoConvergenceUAVMaxCS_4_2)
		{
			long result = mAutoConvergenceUAVMaxCS_4_2->Release();
			mAutoConvergenceUAVMaxCS_4_2 = 0;
			LogInfo("  releasing mAutoConvergenceUAVMaxCS_4_2, result = %d\n", result);
		}
		if (mNearestWPS)
		{
			long result = mNearestWPS->Release();
			mNearestWPS = 0;
			LogInfo("  releasing mNearestWPS, result = %d\n", result);
		}
		/*if (mNearestWAutoHudPS)
		{
			long result = mNearestWAutoHudPS->Release();
			mNearestWAutoHudPS = 0;
			LogInfo("  releasing mNearestWAutoHudPS, result = %d\n", result);
		}*/
		if (mNearestWAutoHudUAVPS)
		{
			long result = mNearestWAutoHudUAVPS->Release();
			mNearestWAutoHudUAVPS = 0;
			LogInfo("  releasing mNearestWAutoHudUAVPS, result = %d\n", result);
		}
		if (mNearestWUAVPS)
		{
			long result = mNearestWUAVPS->Release();
			mNearestWUAVPS = 0;
			LogInfo("  releasing mNearestWUAVPS, result = %d\n", result);
		}
		if (mRealBackBufferRenderTargetView)
		{
			long result = mRealBackBufferRenderTargetView->Release();
			mRealBackBufferRenderTargetView = 0;
			LogInfo("  releasing mRealBackBufferRenderTargetView, result = %d\n", result);
		}
		if (mRealBackBufferUnorderedAccessView)
		{
			long result = mRealBackBufferUnorderedAccessView->Release();
			mRealBackBufferUnorderedAccessView = 0;
			LogInfo("  releasing mRealBackBufferUnorderedAccessView, result = %d\n", result);
		}
		if (mLinearSampler)
		{
			long result = mLinearSampler->Release();
			mLinearSampler = 0;
			LogInfo("  releasing mLinearSampler, result = %d\n", result);
		}
		if (mFakeBackBufferShaderResourceViewLeft)
		{
			long result = mFakeBackBufferShaderResourceViewLeft->Release();
			mFakeBackBufferShaderResourceViewLeft = 0;
			LogInfo("  releasing mFakeBackBufferShaderResourceViewLeft, result = %d\n", result);
		}
		if (mFakeBackBufferShaderResourceViewRight)
		{
			long result = mFakeBackBufferShaderResourceViewRight->Release();
			mFakeBackBufferShaderResourceViewRight = 0;
			LogInfo("  releasing mFakeBackBufferShaderResourceViewRight, result = %d\n", result);
		}
		if (mFakeBackBufferShaderResourceView)
		{
			long result = mFakeBackBufferShaderResourceView->Release();
			mFakeBackBufferShaderResourceView = 0;
			LogInfo("  releasing mFakeBackBufferShaderResourceView, result = %d\n", result);
		}
		if (mOverlayRTVLeft)
		{
			long result = mOverlayRTVLeft->Release();
			mOverlayRTVLeft = 0;
			LogInfo("  releasing mOverlayRTVLeft, result = %d\n", result);
		}
		if (mOverlayRTVRight)
		{
			long result = mOverlayRTVRight->Release();
			mOverlayRTVRight = 0;
			LogInfo("  releasing mOverlayRTVRight, result = %d\n", result);
		}
		for (auto& it : mAutoScissorPS)
			it.second->Release();
		mAutoScissorPS.clear();
		for (auto& it : mAutoScissorGS)
			it.second->Release();
		mAutoScissorGS.clear();
		for (auto& it : mAutoScissorHS)
			it.second->Release();
		mAutoScissorHS.clear();
		for (auto& it : mAutoScissorDS)
			it.second->Release();
		mAutoScissorDS.clear();
		
		if (matrix_copied_buffer_info)
			matrix_copied_buffer_info->Release();

		if (matrix_copied_buffer)
			matrix_copied_buffer->Release();

		/*if (last_working_matrix_copied_buffer)
			last_working_matrix_copied_buffer->Release();

		if (last_working_matrix_copied_buffer_uav)
			last_working_matrix_copied_buffer_uav->Release();*/

		/*if (matrix_copied_buffer_staging)
			matrix_copied_buffer_staging->Release();*/

		if (update_conv_buf)
		{
			long result = update_conv_buf->Release();
			update_conv_buf = 0;
			LogInfo("  releasing update_conv_buf, result = %d\n", result);
		}

		if (update_sep_buf)
		{
			long result = update_sep_buf->Release();
			update_sep_buf = 0;
			LogInfo("  releasing update_sep_buf, result = %d\n", result);
		}
		if (update_stereoparams_buf)
		{
			long result = update_stereoparams_buf->Release();
			update_stereoparams_buf = 0;
			LogInfo("  releasing update_stereoparams_buf, result = %d\n", result);
		}
		if (update_stereoparams_nearestw_buf)
		{
			long result = update_stereoparams_nearestw_buf->Release();
			update_stereoparams_nearestw_buf = 0;
			LogInfo("  releasing update_stereoparams_nearestw_buf, result = %d\n", result);
		}
		if (auto_convergence_uav_gpu_update_buf)
		{
			long result = auto_convergence_uav_gpu_update_buf->Release();
			auto_convergence_uav_gpu_update_buf = 0;
			LogInfo("  releasing auto_convergence_uav_gpu_update_buf, result = %d\n", result);
		}
		if (mIniTextureStaging)
		{
			long result = mIniTextureStaging->Release();
			mIniTextureStaging = 0;
			LogInfo("  releasing mIniTextureStaging, result = %d\n", result);
		}
		if (mIniTextureStagingUAV)
		{
			long result = mIniTextureStagingUAV->Release();
			mIniTextureStagingUAV = 0;
			LogInfo("  releasing mIniTextureStagingUAV, result = %d\n", result);
		}
		if (mUpdateIniParamsDataBuf)
		{
			long result = mUpdateIniParamsDataBuf->Release();
			mUpdateIniParamsDataBuf = 0;
			LogInfo("  releasing mUpdateIniParamsDataBuf, result = %d\n", result);
		}
		if (mUpdateIniParamsDataBufSRV)
		{
			long result = mUpdateIniParamsDataBufSRV->Release();
			mUpdateIniParamsDataBufSRV = 0;
			LogInfo("  releasing mUpdateIniParamsDataBufSRV, result = %d\n", result);
		}

		//if (mHudDepthStencilBackBuffer.rtv)
		//{
		//	long result = mHudDepthStencilBackBuffer.rtv->Release();
		//	mHudDepthStencilBackBuffer.rtv = 0;
		//	LogInfo("  releasing mHudDepthStencilBackBuffer.rtv, result = %d\n", result);
		//	
		//}
		//if (mHudDepthStencilBackBuffer.srv)
		//{
		//	long result = mHudDepthStencilBackBuffer.srv->Release();
		//	mHudDepthStencilBackBuffer.srv = nullptr;
		//	LogInfo("  releasing mHudDepthStencilBackBuffer.srv, result = %d\n", result);
		//}
		//if (mHudDepthStencilBackBuffer.tex)
		//{
		//	long result = mHudDepthStencilBackBuffer.tex->Release();
		//	mHudDepthStencilBackBuffer.tex = nullptr;
		//	LogInfo("  releasing mHudDepthStencilBackBuffer.tex, result = %d\n", result);
		//}
		//for (auto it : mHudDepthStencilMSBackBuffer)
		//{
		//	if (it.second.rtv)
		//	{
		//		long result = it.second.rtv->Release();
		//		LogInfo("  releasing mHudDepthStencilMSBackBuffer rtv, result = %d\n", result);
		//	}
		//	if (it.second.srv)
		//	{
		//		long result = it.second.srv->Release();
		//		LogInfo("  releasing mHudDepthStencilMSBackBuffer srv, result = %d\n", result);
		//	}
		//	if (it.second.tex)
		//	{
		//		long result = it.second.tex->Release();
		//		LogInfo("  releasing mHudDepthStencilMSBackBuffer tex, result = %d\n", result);
		//	}
		//}
		//if (mHudDepthStencilGameRes.rtv)
		//{
		//	long result = mHudDepthStencilGameRes.rtv->Release();
		//	mHudDepthStencilGameRes.rtv = nullptr;
		//	LogInfo("  releasing mHudDepthStencilGameRes.rtv, result = %d\n", result);
		//}
		//if (mHudDepthStencilGameRes.srv)
		//{
		//	long result = mHudDepthStencilGameRes.srv->Release();
		//	mHudDepthStencilGameRes.srv = nullptr;
		//	LogInfo("  releasing mHudDepthStencilGameRes.srv, result = %d\n", result);
		//}
		//if (mHudDepthStencilGameRes.tex)
		//{
		//	long result = mHudDepthStencilGameRes.tex->Release();
		//	mHudDepthStencilGameRes.tex = nullptr;
		//	LogInfo("  releasing mHudDepthStencilGameRes.tex, result = %d\n", result);
		//}
		//for (auto it : mHudDepthStencilMSGameRes)
		//{
		//	if (it.second.rtv)
		//	{
		//		long result = it.second.rtv->Release();
		//		LogInfo("  releasing mHudDepthStencilMSGameRes rtv, result = %d\n", result);
		//	}
		//	if (it.second.srv)
		//	{
		//		long result = it.second.srv->Release();
		//		LogInfo("  releasing mHudDepthStencilMSGameRes srv, result = %d\n", result);
		//	}
		//	if (it.second.tex)
		//	{
		//		long result = it.second.tex->Release();
		//		LogInfo("  releasing mHudDepthStencilMSGameRes tex, result = %d\n", result);
		//	}
		//}
		//#if _DEBUG_LAYER
		//	ShowDebugInfo(mOrigDevice1);
		//#endif

		delete this;
		return 0L;
	}
	return ulRef;
}
void HackerDeviceDirectMode::HookDevice()
{
	HackerDevice::HookDevice();
	mDeviceProxy->mOrigDevice1 = mOrigDevice1;
}
HRESULT STDMETHODCALLTYPE HackerDeviceDirectMode::QueryInterface(
	/* [in] */ REFIID riid,
	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject)
{
	//return HackerDevice::QueryInterface(riid, ppvObject);
	LogDebug("HackerDevice::QueryInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(riid).c_str());

	if (ppvObject && IsEqualIID(riid, IID_HackerDevice)) {
		// This is a special case - only 3DMigoto itself should know
		// this IID, so this is us checking if it has a HackerDevice.
		// There's no need to call through to DX for this one.
		AddRef();
		*ppvObject = this;
		return S_OK;
	}
	if (riid == __uuidof(ID3D11Device))
	{
		if (!(G->enable_hooks & EnableHooks::DEVICE)) {
			// If we are hooking we don't return the wrapped device
			mOrigDevice1->AddRef();
			*ppvObject = this;
			LogDebug("  return HackerDevice(%s@%p) wrapper of %p\n", type_name(this), this, mRealOrigDevice1);
			return S_OK;
		}
		
	}
	else if (riid == __uuidof(ID3D11Device1))
	{
		// Well, bizarrely, this approach to upcasting to a ID3D11Device1 is supported on Win7, 
		// but only if you have the 'evil update', the platform update installed.  Since that
		// is an optional update, that certainly means that numerous people do not have it 
		// installed. Ergo, a game developer cannot in good faith just assume that it's there,
		// and it's very unlikely they would require it. No performance advantage on Win8.
		// So, that means that a game developer must support a fallback path, even if they
		// actually want Device1 for some reason.
		//
		// Sooo... Current plan is to return an error here, and pretend that the platform
		// update is not installed, or missing feature on Win8.1.  This will force the game
		// to use a more compatible path and make our job easier.
		// This worked in DragonAge, to avoid a crash. Wrapping Device1 also progressed but
		// adds a ton of undesirable complexity, so let's keep it simpler since we don't 
		// seem to lose anything. Not features, not performance.
		//
		// Dishonored 2 is the first known game that lacks a fallback
		// and requires the platform update.

		if (!G->enable_platform_update) {
			LogInfo("  returns E_NOINTERFACE as error for ID3D11Device1 (try allow_platform_update=1 if the game refuses to run).\n");
			*ppvObject = NULL;
			return E_NOINTERFACE;
		}

		if (!(G->enable_hooks & EnableHooks::DEVICE)) {
			// If we are hooking we don't return the wrapped device
			mOrigDevice1->AddRef();
			*ppvObject = this;
			LogDebug("  return HackerDevice(%s@%p) wrapper of %p\n", type_name(this), this, mRealOrigDevice1);
			return S_OK;
		}
	}
	else if (riid == __uuidof(ID3D11Device2) || riid == __uuidof(ID3D11Device3) || riid == __uuidof(ID3D11Device4) || riid == __uuidof(ID3D11Device5))
	{

		if (G->enable_platform_update != 2) {
			LogInfo("  returns E_NOINTERFACE as error for ID3D11DeviceX (try allow_platform_update=2 if the game refuses to run).\n");
			*ppvObject = NULL;
			return E_NOINTERFACE;
		}

		if (!(G->enable_hooks & EnableHooks::DEVICE)) {
			// If we are hooking we don't return the wrapped device
			mOrigDevice1->AddRef();
			*ppvObject = this;
			LogDebug("  return HackerDevice(%s@%p) wrapper of %p\n", type_name(this), this, mRealOrigDevice1);
			return S_OK;
		}
	}
	HRESULT hr = mOrigDevice1->QueryInterface(riid, ppvObject);
	if (FAILED(hr))
	{
		LogInfo("  failed result = %x for %p\n", hr, ppvObject);
		return hr;
	}
	LogDebug("  returns result = %x for %p\n", hr, *ppvObject);
	return hr;
}

// -----------------------------------------------------------------------------------------------

/*** ID3D11Device methods ***/

// These are the boilerplate routines that are necessary to pass through any calls to these
// to Direct3D.  Since Direct3D does not have proper objects, we can't rely on super class calls.

STDMETHODIMP HackerDeviceDirectMode::CreateUnorderedAccessView(THIS_
	/* [annotation] */
	__in  ID3D11Resource *pResource,
	/* [annotation] */
	__in_opt  const D3D11_UNORDERED_ACCESS_VIEW_DESC *pDesc,
	/* [annotation] */
	__out_opt  ID3D11UnorderedAccessView **ppUAView)
{
	return mDeviceProxy->CreateUnorderedAccessView(pResource, pDesc, ppUAView);
}
STDMETHODIMP HackerDeviceDirectMode::CreateRenderTargetView(THIS_
	/* [annotation] */
	__in  ID3D11Resource *pResource,
	/* [annotation] */
	__in_opt  const D3D11_RENDER_TARGET_VIEW_DESC *pDesc,
	/* [annotation] */
	__out_opt  ID3D11RenderTargetView **ppRTView)
{
	return mDeviceProxy->CreateRenderTargetView(pResource, pDesc, ppRTView);
}

STDMETHODIMP HackerDeviceDirectMode::CreateDepthStencilView(THIS_
	/* [annotation] */
	__in  ID3D11Resource *pResource,
	/* [annotation] */
	__in_opt  const D3D11_DEPTH_STENCIL_VIEW_DESC *pDesc,
	/* [annotation] */
	__out_opt  ID3D11DepthStencilView **ppDepthStencilView)
{
	return mDeviceProxy->CreateDepthStencilView(pResource, pDesc, ppDepthStencilView);
}

STDMETHODIMP HackerDeviceDirectMode::CreateInputLayout(THIS_
	/* [annotation] */
	__in_ecount(NumElements)  const D3D11_INPUT_ELEMENT_DESC *pInputElementDescs,
	/* [annotation] */
	__in_range(0, D3D11_IA_VERTEX_INPUT_STRUCTURE_ELEMENT_COUNT)  UINT NumElements,
	/* [annotation] */
	__in  const void *pShaderBytecodeWithInputSignature,
	/* [annotation] */
	__in  SIZE_T BytecodeLength,
	/* [annotation] */
	__out_opt  ID3D11InputLayout **ppInputLayout)
{
	return HackerDevice::CreateInputLayout(pInputElementDescs, NumElements, pShaderBytecodeWithInputSignature,
		BytecodeLength, ppInputLayout);
}

STDMETHODIMP HackerDeviceDirectMode::CreateClassLinkage(THIS_
	/* [annotation] */
	__out  ID3D11ClassLinkage **ppLinkage)
{
	return HackerDevice::CreateClassLinkage(ppLinkage);
}

STDMETHODIMP HackerDeviceDirectMode::CreateBlendState(THIS_
	/* [annotation] */
	__in  const D3D11_BLEND_DESC *pBlendStateDesc,
	/* [annotation] */
	__out_opt  ID3D11BlendState **ppBlendState)
{
	return HackerDevice::CreateBlendState(pBlendStateDesc, ppBlendState);
}

STDMETHODIMP HackerDeviceDirectMode::CreateDepthStencilState(THIS_
	/* [annotation] */
	__in  const D3D11_DEPTH_STENCIL_DESC *pDepthStencilDesc,
	/* [annotation] */
	__out_opt  ID3D11DepthStencilState **ppDepthStencilState)
{
	return HackerDevice::CreateDepthStencilState(pDepthStencilDesc, ppDepthStencilState);
}

STDMETHODIMP HackerDeviceDirectMode::CreateSamplerState(THIS_
	/* [annotation] */
	__in  const D3D11_SAMPLER_DESC *pSamplerDesc,
	/* [annotation] */
	__out_opt  ID3D11SamplerState **ppSamplerState)
{
	return HackerDevice::CreateSamplerState(pSamplerDesc, ppSamplerState);
}

STDMETHODIMP HackerDeviceDirectMode::CreateQuery(THIS_
	/* [annotation] */
	__in  const D3D11_QUERY_DESC *pQueryDesc,
	/* [annotation] */
	__out_opt  ID3D11Query **ppQuery)
{
	return HackerDevice::CreateQuery(pQueryDesc, ppQuery);
}

STDMETHODIMP HackerDeviceDirectMode::CreatePredicate(THIS_
	/* [annotation] */
	__in  const D3D11_QUERY_DESC *pPredicateDesc,
	/* [annotation] */
	__out_opt  ID3D11Predicate **ppPredicate)
{
	return HackerDevice::CreatePredicate(pPredicateDesc, ppPredicate);
}

STDMETHODIMP HackerDeviceDirectMode::CreateCounter(THIS_
	/* [annotation] */
	__in  const D3D11_COUNTER_DESC *pCounterDesc,
	/* [annotation] */
	__out_opt  ID3D11Counter **ppCounter)
{
	return HackerDevice::CreateCounter(pCounterDesc, ppCounter);
}

STDMETHODIMP HackerDeviceDirectMode::OpenSharedResource(THIS_
	/* [annotation] */
	__in  HANDLE hResource,
	/* [annotation] */
	__in  REFIID ReturnedInterface,
	/* [annotation] */
	__out_opt  void **ppResource)
{
	return HackerDevice::OpenSharedResource(hResource, ReturnedInterface, ppResource);
}

STDMETHODIMP HackerDeviceDirectMode::CheckFormatSupport(THIS_
	/* [annotation] */
	__in  DXGI_FORMAT Format,
	/* [annotation] */
	__out  UINT *pFormatSupport)
{
	return HackerDevice::CheckFormatSupport(Format, pFormatSupport);
}

STDMETHODIMP HackerDeviceDirectMode::CheckMultisampleQualityLevels(THIS_
	/* [annotation] */
	__in  DXGI_FORMAT Format,
	/* [annotation] */
	__in  UINT SampleCount,
	/* [annotation] */
	__out  UINT *pNumQualityLevels)
{
	return HackerDevice::CheckMultisampleQualityLevels(Format, SampleCount, pNumQualityLevels);
}

STDMETHODIMP_(void) HackerDeviceDirectMode::CheckCounterInfo(THIS_
	/* [annotation] */
	__out  D3D11_COUNTER_INFO *pCounterInfo)
{
	return HackerDevice::CheckCounterInfo(pCounterInfo);
}

STDMETHODIMP HackerDeviceDirectMode::CheckCounter(THIS_
	/* [annotation] */
	__in  const D3D11_COUNTER_DESC *pDesc,
	/* [annotation] */
	__out  D3D11_COUNTER_TYPE *pType,
	/* [annotation] */
	__out  UINT *pActiveCounters,
	/* [annotation] */
	__out_ecount_opt(*pNameLength)  LPSTR szName,
	/* [annotation] */
	__inout_opt  UINT *pNameLength,
	/* [annotation] */
	__out_ecount_opt(*pUnitsLength)  LPSTR szUnits,
	/* [annotation] */
	__inout_opt  UINT *pUnitsLength,
	/* [annotation] */
	__out_ecount_opt(*pDescriptionLength)  LPSTR szDescription,
	/* [annotation] */
	__inout_opt  UINT *pDescriptionLength)
{
	return HackerDevice::CheckCounter(pDesc, pType, pActiveCounters, szName, pNameLength, szUnits,
		pUnitsLength, szDescription, pDescriptionLength);
}

STDMETHODIMP HackerDeviceDirectMode::CheckFeatureSupport(THIS_
	D3D11_FEATURE Feature,
	/* [annotation] */
	__out_bcount(FeatureSupportDataSize)  void *pFeatureSupportData,
	UINT FeatureSupportDataSize)
{
	return HackerDevice::CheckFeatureSupport(Feature, pFeatureSupportData, FeatureSupportDataSize);
}

STDMETHODIMP HackerDeviceDirectMode::GetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__inout  UINT *pDataSize,
	/* [annotation] */
	__out_bcount_opt(*pDataSize)  void *pData)
{
	return HackerDevice::GetPrivateData(guid, pDataSize, pData);
}

STDMETHODIMP HackerDeviceDirectMode::SetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in  UINT DataSize,
	/* [annotation] */
	__in_bcount_opt(DataSize)  const void *pData)
{
	return HackerDevice::SetPrivateData(guid, DataSize, pData);
}

STDMETHODIMP HackerDeviceDirectMode::SetPrivateDataInterface(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in_opt  const IUnknown *pData)
{
	return HackerDevice::SetPrivateDataInterface(guid, pData);
}

// Doesn't seem like any games use this, but might be something we need to
// return only DX11.

STDMETHODIMP_(D3D_FEATURE_LEVEL) HackerDeviceDirectMode::GetFeatureLevel(THIS)
{
	return HackerDevice::GetFeatureLevel();
}

STDMETHODIMP_(UINT) HackerDeviceDirectMode::GetCreationFlags(THIS)
{
	return HackerDevice::GetCreationFlags();
}

STDMETHODIMP HackerDeviceDirectMode::GetDeviceRemovedReason(THIS)
{
	return HackerDevice::GetDeviceRemovedReason();
}

STDMETHODIMP HackerDeviceDirectMode::SetExceptionMode(THIS_
	UINT RaiseFlags)
{
	return HackerDevice::SetExceptionMode(RaiseFlags);
}

STDMETHODIMP_(UINT) HackerDeviceDirectMode::GetExceptionMode(THIS)
{
	return HackerDevice::GetExceptionMode();
}
template <typename DescType>
void surface_create_mode(DescType* desc, NVAPI_STEREO_SURFACECREATEMODE* newMode) {
	switch (G->gSurfaceCreateMode) {
	case SurfaceStereoMode::Auto:
		*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_AUTO;
		break;
	case SurfaceStereoMode::AllResourcesStereo:
		*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO;
		break;
	case SurfaceStereoMode::AllResourcesMono:
		*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO;
		break;
	}
}
void surface_create_mode(D3D11_TEXTURE2D_DESC* desc, NVAPI_STEREO_SURFACECREATEMODE* newMode) {
	switch (G->gSurfaceCreateMode) {
	case SurfaceStereoMode::Auto:
		*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_AUTO;
		break;
	case SurfaceStereoMode::AllResourcesStereo:
	case SurfaceStereoMode::AllTex2D3D:
		*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO;
		break;
	case SurfaceStereoMode::AllResourcesMono:
		*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO;
		break;
	case SurfaceStereoMode::Tex2D3DGreaterThanRes:
		if (G->mResolutionInfo.width != -1 && desc->Width >= G->mResolutionInfo.width && desc->Height >= G->mResolutionInfo.height)
			*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO;
		break;
	case SurfaceStereoMode::Tex2D3DNonSmall:
		if (desc->Width >= SMALL_WIDTH && desc->Height >= SMALL_HEIGHT)
			*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO;
		break;
	}
}
void surface_create_mode(D3D11_TEXTURE3D_DESC* desc, NVAPI_STEREO_SURFACECREATEMODE* newMode) {
	switch (G->gSurfaceCreateMode) {
	case SurfaceStereoMode::Auto:
		*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_AUTO;
		break;
	case SurfaceStereoMode::AllResourcesStereo:
	case SurfaceStereoMode::AllTex2D3D:
		*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO;
		break;
	case SurfaceStereoMode::AllResourcesMono:
		*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO;
		break;
	case SurfaceStereoMode::Tex2D3DGreaterThanRes:
		if (G->mResolutionInfo.width != -1 && desc->Width >= G->mResolutionInfo.width && desc->Height >= G->mResolutionInfo.height)
			*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO;
		break;
	case SurfaceStereoMode::Tex2D3DNonSmall:
		if (desc->Width >= SMALL_WIDTH && desc->Height >= SMALL_HEIGHT)
			*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO;
		break;
	}
}
template <typename DescType>
void square_surface_create_mode(DescType* desc, NVAPI_STEREO_SURFACECREATEMODE* newMode) {
	return;
}
void square_surface_create_mode(D3D11_TEXTURE2D_DESC* desc, NVAPI_STEREO_SURFACECREATEMODE* newMode) {
	if (is_square_surface(desc))
	{
		switch (G->gSurfaceSquareCreateMode) {
		case SquareSurfaceStereoMode::Auto:
			*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_AUTO;
			break;
		case SquareSurfaceStereoMode::AllSquaresStereo:
			*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO;
			break;
		case SquareSurfaceStereoMode::AllSquaresMono:
			*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO;
			break;
		case SquareSurfaceStereoMode::GreaterThanRes:
			if (G->mResolutionInfo.width != -1 && desc->Width >= G->mResolutionInfo.width)
				*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO;
			break;
		case SquareSurfaceStereoMode::NonSmall:
			if (desc->Width >= SMALL_WIDTH)
				*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO;
			break;
		default:
			*newMode = (NVAPI_STEREO_SURFACECREATEMODE)-1;
			break;
		}
	}
}
void square_surface_create_mode(D3D11_TEXTURE3D_DESC* desc, NVAPI_STEREO_SURFACECREATEMODE* newMode) {
	if (is_square_surface(desc))
	{
		switch (G->gSurfaceSquareCreateMode) {
		case SquareSurfaceStereoMode::Auto:
			*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_AUTO;
			break;
		case SquareSurfaceStereoMode::AllSquaresStereo:
			*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO;
			break;
		case SquareSurfaceStereoMode::AllSquaresMono:
			*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO;
			break;
		case SquareSurfaceStereoMode::GreaterThanRes:
			if (G->mResolutionInfo.width != -1 && desc->Width >= G->mResolutionInfo.width)
				*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO;
			break;
		case SquareSurfaceStereoMode::NonSmall:
			if (desc->Width >= SMALL_WIDTH)
				*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO;
			break;
		default:
			*newMode = (NVAPI_STEREO_SURFACECREATEMODE)-1;
			break;
		}
	}
}
template <typename DescType>
static const DescType* process_texture_override(uint32_t hash,
		StereoHandle mStereoHandle,
		const DescType *origDesc,
		DescType *newDesc,
		NVAPI_STEREO_SURFACECREATEMODE *newMode,
		bool *pdm_game_3dvision_fix_stereo_sig = nullptr)
{
	*newMode = (NVAPI_STEREO_SURFACECREATEMODE) -1;
	TextureOverrideMatches matches;
	TextureOverride *textureOverride = NULL;
	const DescType* ret = origDesc;
	unsigned i;

	surface_create_mode(origDesc, newMode);
	// Check for square surfaces. We used to do this after processing the
	// StereoMode in TextureOverrides, but realistically we always want the
	// TextureOverrides to be able to override this since they are more
	// specific, so now we do this first.
	square_surface_create_mode(origDesc, newMode);

	if (origDesc->BindFlags & D3D11_BIND_UNORDERED_ACCESS)
	{
		switch (G->gStereoComputeEnable)
		{
		case 0:
			*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO;
			break;
		case 1:
			*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_AUTO;
			break;
		case 3:
			*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO;
			break;

		}
	}

	if (G->dm_game_3dvision_fix) {
		NVAPI_STEREO_SURFACECREATEMODE gameMode = (NVAPI_STEREO_SURFACECREATEMODE)-1;
		NvAPI_Stereo_GetSurfaceCreationMode(mStereoHandle, &gameMode);
		switch (gameMode)
		{
		case NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO:
		case NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO:
			*newMode = gameMode;
		}
	}

	find_texture_overrides(hash, origDesc, &matches, NULL);

	if (origDesc && !matches.empty()) {
		// There is at least one matching texture override, which means
		// we may possibly be altering the resource description. Make a
		// copy of it and adjust the return pointer to the copy:
		*newDesc = *origDesc;
		ret = newDesc;

		// We go through each matching texture override applying any
		// resource description and stereo mode overrides. The texture
		// overrides with higher priorities come later in the list, so
		// if there are any conflicts they will override the earlier
		// lower priority ones.
		for (i = 0; i < matches.size(); i++) {
			textureOverride = matches[i];

			if (LogFile) {
				char buf[256];
				StrResourceDesc(buf, 256, origDesc);
				LogInfo("  %S matched resource with hash=%08x %s\n",
						textureOverride->ini_section.c_str(), hash, buf);
				if (pdm_game_3dvision_fix_stereo_sig)
					LogInfo("  dm_game_3dvision_fix_stereo_sig - %i \n", textureOverride->dm_game_3dvision_fix_stereo_sig);
			}

			if (!check_texture_override_iteration(textureOverride))
				continue;

			if (textureOverride->stereoMode != -1)
				*newMode = (NVAPI_STEREO_SURFACECREATEMODE) textureOverride->stereoMode;
			if (pdm_game_3dvision_fix_stereo_sig && textureOverride->dm_game_3dvision_fix_stereo_sig) {
				*pdm_game_3dvision_fix_stereo_sig = true;
				*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO;
			}

			override_resource_desc(newDesc, textureOverride);
		}
	}
	return ret;
}
STDMETHODIMP HackerDeviceDirectMode::CreateBuffer(THIS_
	/* [annotation] */
	__in  const D3D11_BUFFER_DESC *pDesc,
	/* [annotation] */
	__in_opt  const D3D11_SUBRESOURCE_DATA *pInitialData,
	/* [annotation] */
	__out_opt  ID3D11Buffer **ppBuffer)
{
	D3D11_BUFFER_DESC newDesc;
	const D3D11_BUFFER_DESC *pNewDesc = NULL;
	NVAPI_STEREO_SURFACECREATEMODE newMode;
	ID3D11Buffer *pBuffer = NULL;

	LogDebug("HackerDeviceDirectMode::CreateBuffer called\n");
	if (pDesc)
		LogDebugResourceDesc(pDesc);

	// Create hash from the raw buffer data if available, but also include
	// the pDesc data as a unique fingerprint for a buffer.
	uint32_t data_hash = 0, hash = 0;
	if (pInitialData && pInitialData->pSysMem && pDesc)
		hash = data_hash = crc32c_hw(hash, pInitialData->pSysMem, pDesc->ByteWidth);
	if (pDesc)
		hash = crc32c_hw(hash, pDesc, sizeof(D3D11_BUFFER_DESC));
	LogDebug("  InitialData = %p, hash = %08lx\n", pInitialData, hash);

	// Override custom settings?
	pNewDesc = process_texture_override(hash, mStereoHandle, pDesc, &newDesc, &newMode);

	HRESULT hr = GetPassThroughOrigDevice1()->CreateBuffer(pNewDesc, pInitialData, &pBuffer);

	if (hr == S_OK && ppBuffer && pBuffer)
	{
		hook_resource(pBuffer);
		if (!(pNewDesc->BindFlags & D3D11_BIND_CONSTANT_BUFFER) && !(pNewDesc->BindFlags & D3D11_BIND_STREAM_OUTPUT) && (G->gEnableStereoVertexBuffers == 1 || !(pNewDesc->BindFlags & D3D11_BIND_VERTEX_BUFFER)) && !(pNewDesc->BindFlags & D3D11_BIND_INDEX_BUFFER))
		{
			if (newMode == NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO) {
				ID3D11Buffer* pRightBuffer = nullptr;
				D3D11_BUFFER_DESC rightDesc = *pNewDesc;
				rightDesc.CPUAccessFlags = 0;
				rightDesc.Usage = D3D11_USAGE_DEFAULT;
				HRESULT hrRight = GetPassThroughOrigDevice1()->CreateBuffer(&rightDesc, pInitialData, &pRightBuffer);
				if (FAILED(hrRight))
					LogDebug("Failed to create right buffer - %i \n", hrRight);
				*ppBuffer = new HackerBuffer(pBuffer, this, pNewDesc, pRightBuffer);
			}
			else if (newMode != NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO)// && (((pNewDesc->BindFlags & D3D11_BIND_RENDER_TARGET) || (pNewDesc->BindFlags & D3D11_BIND_DEPTH_STENCIL) || (pNewDesc->BindFlags & D3D11_BIND_UNORDERED_ACCESS))))
				*ppBuffer = new HackerBuffer(pBuffer, this, pNewDesc, nullptr);
			else {
				*ppBuffer = pBuffer;
				//only need the resource release tracker for non-wrapped resources, removed from mResources on wrapper delete otherwise.
				new ResourceReleaseTracker(*ppBuffer);
			}
		}
		else {
			*ppBuffer = pBuffer;
			//only need the resource release tracker for non-wrapped resources, removed from mResources on wrapper delete otherwise.
			new ResourceReleaseTracker(*ppBuffer);
		}

		EnterCriticalSectionPretty(&G->mResourcesLock);
		ResourceHandleInfo* handle_info = &G->mResources[*ppBuffer];
		handle_info->type = D3D11_RESOURCE_DIMENSION_BUFFER;
		handle_info->hash = hash;
		handle_info->orig_hash = hash;
		handle_info->data_hash = data_hash;

		// XXX: This is only used for hash tracking, which we
		// don't enable for buffers for performance reasons:
		// if (pDesc)
		//	std::memcpy(&handle_info->descBuf, pDesc, sizeof(D3D11_BUFFER_DESC));

		LeaveCriticalSection(&G->mResourcesLock);
		EnterCriticalSectionPretty(&G->mCriticalSection);
		// For stat collection and hash contamination tracking:
		if (G->hunting && pDesc) {
			G->mResourceInfo[hash] = *pDesc;
			G->mResourceInfo[hash].initial_data_used_in_hash = !!data_hash;
		}
		LeaveCriticalSection(&G->mCriticalSection);
	}
	if (ppBuffer && *ppBuffer) LogDebug("  returns result = %x, handle = %p\n", hr, *ppBuffer);
	return hr;
}

STDMETHODIMP HackerDeviceDirectMode::CreateTexture1D(THIS_
	/* [annotation] */
	__in  const D3D11_TEXTURE1D_DESC *pDesc,
	/* [annotation] */
	__in_xcount_opt(pDesc->MipLevels * pDesc->ArraySize)  const D3D11_SUBRESOURCE_DATA *pInitialData,
	/* [annotation] */
	__out_opt  ID3D11Texture1D **ppTexture1D)
{
	D3D11_TEXTURE1D_DESC newDesc;
	const D3D11_TEXTURE1D_DESC *pNewDesc = NULL;
	NVAPI_STEREO_SURFACECREATEMODE newMode;
	uint32_t data_hash, hash;
	ID3D11Texture1D *pTexture1D = NULL;

	LogDebug("HackerDeviceDirectMode::CreateTexture1D called\n");
	if (pDesc)
		LogDebugResourceDesc(pDesc);

	hash = data_hash = CalcTexture1DDataHash(pDesc, pInitialData);
	if (pDesc)
		hash = crc32c_hw(hash, pDesc, sizeof(D3D11_TEXTURE1D_DESC));
	LogDebug("  InitialData = %p, hash = %08lx\n", pInitialData, hash);

	// Override custom settings?
	pNewDesc = process_texture_override(hash, mStereoHandle, pDesc, &newDesc, &newMode);

	HRESULT hr = GetPassThroughOrigDevice1()->CreateTexture1D(pNewDesc, pInitialData, &pTexture1D);

	if (hr == S_OK && ppTexture1D && pTexture1D)
	{
		hook_resource(pTexture1D);
		if (newMode == NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO) {
			ID3D11Texture1D* pRightTex = nullptr;
			D3D11_TEXTURE1D_DESC rightDesc = *pNewDesc;
			rightDesc.CPUAccessFlags = 0;
			rightDesc.Usage = D3D11_USAGE_DEFAULT;
			HRESULT hrRight = GetPassThroughOrigDevice1()->CreateTexture1D(&rightDesc, pInitialData, &pRightTex);
			if (FAILED(hrRight))
				LogDebug("Failed to create right texture1D - %i \n", hrRight);
			*ppTexture1D = new HackerTexture1D(pTexture1D, this, pNewDesc, pRightTex);
		}
		else if (newMode != NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO)
			*ppTexture1D = new HackerTexture1D(pTexture1D, this, pNewDesc, nullptr);
		else {
			*ppTexture1D = pTexture1D;
			//only need the resource release tracker for non-wrapped resources, removed from mResources on wrapper delete otherwise.
			new ResourceReleaseTracker(*ppTexture1D);
		}

		EnterCriticalSectionPretty(&G->mResourcesLock);
		ResourceHandleInfo* handle_info = &G->mResources[*ppTexture1D];
		handle_info->type = D3D11_RESOURCE_DIMENSION_TEXTURE1D;
		handle_info->hash = hash;
		handle_info->orig_hash = hash;
		handle_info->data_hash = data_hash;

		// TODO: For hash tracking if we ever need it for Texture1Ds:
		// if (pDesc)
		// 	std::memcpy(&handle_info->desc1D, pDesc, sizeof(D3D11_TEXTURE1D_DESC));
		LeaveCriticalSection(&G->mResourcesLock);
		EnterCriticalSectionPretty(&G->mCriticalSection);

		// For stat collection and hash contamination tracking:
		if (G->hunting && pDesc) {
			G->mResourceInfo[hash] = *pDesc;
			G->mResourceInfo[hash].initial_data_used_in_hash = !!data_hash;
		}
		LeaveCriticalSection(&G->mCriticalSection);
		
	}
	if (ppTexture1D && *ppTexture1D) LogDebug("  returns result = %x, handle = %p\n", hr, *ppTexture1D);
	return hr;
}
STDMETHODIMP HackerDeviceDirectMode::CreateTexture2D(THIS_
	/* [annotation] */
	__in  const D3D11_TEXTURE2D_DESC *pDesc,
	/* [annotation] */
	__in_xcount_opt(pDesc->MipLevels * pDesc->ArraySize)  const D3D11_SUBRESOURCE_DATA *pInitialData,
	/* [annotation] */
	__out_opt  ID3D11Texture2D **ppTexture2D)
{
	D3D11_TEXTURE2D_DESC newDesc;
	const D3D11_TEXTURE2D_DESC *pNewDesc = NULL;
	NVAPI_STEREO_SURFACECREATEMODE newMode;
	ID3D11Texture2D *pTexture2D = NULL;
	
	LogDebug("HackerDeviceDirectMode::CreateTexture2D called with parameters\n");
	if (pDesc)
		LogDebugResourceDesc(pDesc);
	if (pInitialData && pInitialData->pSysMem)
	{
		LogDebugNoNL("  pInitialData = %p->%p, SysMemPitch: %u, SysMemSlicePitch: %u ",
			pInitialData, pInitialData->pSysMem, pInitialData->SysMemPitch, pInitialData->SysMemSlicePitch);
		const uint8_t* hex = static_cast<const uint8_t*>(pInitialData->pSysMem);
		for (size_t i = 0; i < 16; i++)
			LogDebugNoNL(" %02hX", hex[i]);
		LogDebug("\n");
	}

	bool possibleGameResolution = false;
	// Rectangular depth stencil textures of at least 640x480 may indicate
	// the game's resolution, for games that upscale to their swap chains:
	if (pDesc &&
		(pDesc->BindFlags & D3D11_BIND_DEPTH_STENCIL) &&
		G->mResolutionInfo.from != GetResolutionFrom::SWAP_CHAIN &&// !G->mResolutionInfo.swap_chain_seen_non_native) &&
		heuristic_could_be_possible_resolution(pDesc->Width, pDesc->Height))
	{
		if (G->mResolutionInfo.from == GetResolutionFrom::DEPTH_BUFFER_DETECTION)
		{
			possibleGameResolution = true;
			if (PossibleGameResDepthStencilCreatedAspectRatio(pDesc->Height, pDesc->Width))
			{
				if (pDesc->Width != G->mResolutionInfo.width || pDesc->Height != G->mResolutionInfo.height)
				{
					G->mResolutionInfo.width = pDesc->Width;
					G->mResolutionInfo.height = pDesc->Height;
					LogInfo("Got resolution from large 2d depth/stencil buffer: %ix%i\n",
						G->mResolutionInfo.width, G->mResolutionInfo.height);
					ProcessResources();
				}
			}
		}
		else if (G->mResolutionInfo.from == GetResolutionFrom::LARGE_2D_DEPTH_STENCIL_IF_SWAP_CHAIN_NATIVE)
		{
			possibleGameResolution = true;
			bool bestGuessGameRes = PossibleGameResDepthStencilCreated(pDesc->Height, pDesc->Width);
			if (G->mResolutionInfo.lastSeenSwapChainHeight == G->SCREEN_HEIGHT && G->mResolutionInfo.lastSeenSwapChainWidth == G->SCREEN_WIDTH)
			{
				if (bestGuessGameRes)
				{
					if (pDesc->Width != G->mResolutionInfo.width || pDesc->Height != G->mResolutionInfo.height)
					{
						G->mResolutionInfo.width = pDesc->Width;
						G->mResolutionInfo.height = pDesc->Height;
						LogInfo("Got resolution from large 2d depth/stencil buffer: %ix%i\n",
							G->mResolutionInfo.width, G->mResolutionInfo.height);
						ProcessResources();
					}
				}	
			}
			else if (G->mResolutionInfo.width != G->mResolutionInfo.lastSeenSwapChainWidth || G->mResolutionInfo.height != G->mResolutionInfo.lastSeenSwapChainHeight){
				G->mResolutionInfo.width = G->mResolutionInfo.lastSeenSwapChainWidth;
				G->mResolutionInfo.height = G->mResolutionInfo.lastSeenSwapChainHeight;
				LogInfo("Got resolution from last seen swap chain: %ix%i\n",
					G->mResolutionInfo.width, G->mResolutionInfo.height);
				ProcessResources();
			}
		}
		else {
			G->mResolutionInfo.width = pDesc->Width;
			G->mResolutionInfo.height = pDesc->Height;
			LogInfo("Got resolution from depth/stencil buffer: %ix%i\n",
				G->mResolutionInfo.width, G->mResolutionInfo.height);
			ProcessResources();
		}
	}

	// Hash based on raw texture data
	// TODO: Wrap these texture objects and return them to the game.
	//  That would avoid the hash lookup later.

	// We are using both pDesc and pInitialData if it exists.  Even in the 
	// pInitialData=0 case, we still need to make a hash, as these are often
	// hashes that are created on the fly, filled in later. So, even though all
	// we have to go on is the easily duplicated pDesc, we'll still use it and
	// accept that we might get collisions.

	// Also, we see duplicate hashes happen, sort-of collisions.  These don't
	// happen because of hash miscalculation, they are literally exactly the
	// same data. Like a fully black texture screen size, shows up multiple times
	// and calculates to same hash.
	// We also see the handle itself get reused. That suggests that maybe we ought
	// to be tracking Release operations as well, and removing them from the map.

	uint32_t data_hash, hash;
	hash = data_hash = CalcTexture2DDataHash(pDesc, pInitialData);
	if (pDesc)
		hash = CalcTexture2DDescHash(hash, pDesc);
	LogDebug("  InitialData = %p, hash = %08lx \n", pInitialData, hash);

	bool dm_game_3dvision_fix_stereo_sig = false;
	// Override custom settings?
	pNewDesc = process_texture_override(hash, mStereoHandle, pDesc, &newDesc, &newMode, &dm_game_3dvision_fix_stereo_sig);

	bool _rendertarget = false;
	bool _stereo = false;
	bool _video = false;
	RenderTargetStereoMode _rt_stereo_mode = RenderTargetStereoMode::Duplication;
	D3D11_TEXTURE2D_DESC dm_desc;
	ID3D11Texture2D *right_tex = nullptr;
	HRESULT hr;
	const D3D11_SUBRESOURCE_DATA *pNewInitialData = pInitialData;
	std::vector<D3D11_SUBRESOURCE_DATA> vecInitData;
	if ((pNewDesc->BindFlags & D3D11_BIND_VIDEO_ENCODER) || (pNewDesc->BindFlags & D3D11_BIND_DECODER))
	{
		_video = true;
		newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO;
	}
	LogDebug("    NvAPI surface create mode - %i \n", newMode);
	if (((pNewDesc->BindFlags& D3D11_BIND_RENDER_TARGET) || (pNewDesc->BindFlags & D3D11_BIND_DEPTH_STENCIL) || (pNewDesc->BindFlags & D3D11_BIND_UNORDERED_ACCESS)))
		_rendertarget = true;
	if (!_video && (_rendertarget || newMode == NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO))
	{
		dm_desc = *pNewDesc;
		if (newMode == NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO)
			_stereo = true;
		else if(newMode == NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO)
			_stereo = false;
		else if (G->mResolutionInfo.width != -1)
			_stereo = stereo_rendertarget(pNewDesc->Width, pNewDesc->Height);
		if (((pNewDesc->BindFlags & D3D11_BIND_RENDER_TARGET) || (pNewDesc->BindFlags & D3D11_BIND_DEPTH_STENCIL)) && dm_desc.ArraySize == 1 && upscale_render_target_to_array(pNewDesc->Width, pNewDesc->Height))
		{
			_rt_stereo_mode = RenderTargetStereoMode::Array;
				dm_desc.ArraySize *= 2;
				if (pInitialData)
				{
					int mip_levels;
					if (pNewDesc->MipLevels)
						mip_levels = pNewDesc->MipLevels;
					else
						mip_levels = GetNumMipLevels(pNewDesc->Width, pNewDesc->Height);
					vecInitData.resize(mip_levels * 2);
					for (int i = 0; i < mip_levels; ++i) {
						vecInitData[i] = pInitialData[i];
						vecInitData[i + mip_levels] = pInitialData[i];
					}
					pNewInitialData = vecInitData.data();
				}
		}
		else {
			if (_stereo)
			{
				D3D11_TEXTURE2D_DESC rightDesc = dm_desc;
				rightDesc.CPUAccessFlags = 0;
				rightDesc.Usage = D3D11_USAGE_DEFAULT;
				hr = GetPassThroughOrigDevice1()->CreateTexture2D(&rightDesc, pInitialData, &right_tex);
				if (FAILED(hr))
					LogDebug("failed to reate right_tex - %i \n", hr);
				else
					migotoResourceCount++;
			}
		}
		pNewDesc = &dm_desc;
	}	

	LogDebug("  pNewDesc array_size = %i, stereo mode = %i, is_stereo = %i \n", pNewDesc->ArraySize, _rt_stereo_mode, _stereo);

	hr = GetPassThroughOrigDevice1()->CreateTexture2D(pNewDesc, pNewInitialData, &pTexture2D);
	// Register texture. Every one seen.
	if (hr == S_OK && ppTexture2D)
	{
		hook_resource(pTexture2D);
		if ((newMode != NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO || _rt_stereo_mode == RenderTargetStereoMode::Array))// || (pDesc->ArraySize == 1 && pNewDesc->BindFlags & D3D11_BIND_UNORDERED_ACCESS)))
		{
			HackerTexture2D *pWrappedTexture = new HackerTexture2D(pTexture2D, this, pDesc, pNewDesc, _rt_stereo_mode, _stereo, right_tex, newMode != NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO, possibleGameResolution, dm_game_3dvision_fix_stereo_sig);
			*ppTexture2D = pWrappedTexture;
			if (_rendertarget)
			{
				if (!_stereo && newMode != NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO && possibly_stereo_resource(pNewDesc->Width, pNewDesc->Height))
				{
					EnterCriticalSectionPretty(&mCSPossiblyStereoResources);
					mPossiblyStereoResources.emplace_back(pWrappedTexture);
					pWrappedTexture->m_possibly_stereo = true;
					LeaveCriticalSection(&mCSPossiblyStereoResources);	
				}
				if (G->auto_detect_depth_buffer && (pNewDesc->BindFlags & D3D11_BIND_DEPTH_STENCIL) && heuristic_could_be_possible_resolution(pNewDesc->Width, pNewDesc->Height))
				{
					if (G->mResolutionInfo.width > 0 && G->mResolutionInfo.height > 0)
						PossibleDepthBuffer(pWrappedTexture);
					if (!pWrappedTexture->possibleDepthBuffer)
					{
						EnterCriticalSectionPretty(&mCSDeferredPossibleDepthBuffers);
						mDeferredPossibleDepthBuffers.emplace_back(pWrappedTexture);
						LeaveCriticalSection(&mCSDeferredPossibleDepthBuffers);
					}
				}
			}
		}
		else {
			*ppTexture2D = pTexture2D;
			//only need the resource release tracker for non-wrapped resources, removed from mResources on wrapper delete otherwise.
			new ResourceReleaseTracker(*ppTexture2D);
		}

		EnterCriticalSectionPretty(&G->mResourcesLock);
		ResourceHandleInfo* handle_info = &G->mResources[*ppTexture2D];
		handle_info->type = D3D11_RESOURCE_DIMENSION_TEXTURE2D;
		handle_info->hash = hash;
		handle_info->orig_hash = hash;
		handle_info->data_hash = data_hash;
		if (pDesc)
			std::memcpy(&handle_info->desc2D, pDesc, sizeof(D3D11_TEXTURE2D_DESC));
		LeaveCriticalSection(&G->mResourcesLock);
		EnterCriticalSectionPretty(&G->mCriticalSection);
		if (G->hunting && pDesc) {
			G->mResourceInfo[hash] = *pDesc;
			G->mResourceInfo[hash].initial_data_used_in_hash = !!data_hash;
		}
		LeaveCriticalSection(&G->mCriticalSection);
			
	}else
		LogDebug("  failed to create texture, result = %x \n", hr);

	if (ppTexture2D && *ppTexture2D) LogDebug("  returns result = %x, handle = %p\n", hr, *ppTexture2D);
	return hr;
}

STDMETHODIMP HackerDeviceDirectMode::CreateTexture3D(THIS_
	/* [annotation] */
	__in  const D3D11_TEXTURE3D_DESC *pDesc,
	/* [annotation] */
	__in_xcount_opt(pDesc->MipLevels)  const D3D11_SUBRESOURCE_DATA *pInitialData,
	/* [annotation] */
	__out_opt  ID3D11Texture3D **ppTexture3D)
{
	D3D11_TEXTURE3D_DESC newDesc;
	const D3D11_TEXTURE3D_DESC *pNewDesc = NULL;
	NVAPI_STEREO_SURFACECREATEMODE newMode;
	ID3D11Texture3D *pTexture3D = NULL;

	LogInfo("HackerDeviceDirectMode::CreateTexture3D called with parameters\n");
	if (pDesc)
		LogDebugResourceDesc(pDesc);
	if (pInitialData && pInitialData->pSysMem) {
		LogInfo("  pInitialData = %p->%p, SysMemPitch: %u, SysMemSlicePitch: %u\n",
			pInitialData, pInitialData->pSysMem, pInitialData->SysMemPitch, pInitialData->SysMemSlicePitch);
	}

	// Rectangular depth stencil textures of at least 640x480 may indicate
	// the game's resolution, for games that upscale to their swap chains:
	if (pDesc && (pDesc->BindFlags & D3D11_BIND_DEPTH_STENCIL) &&
		G->mResolutionInfo.from == GetResolutionFrom::DEPTH_STENCIL && //!G->mResolutionInfo.swap_chain_seen_non_native) &&
		heuristic_could_be_possible_resolution(pDesc->Width, pDesc->Height)) {
			G->mResolutionInfo.width = pDesc->Width;
			G->mResolutionInfo.height = pDesc->Height;
			LogInfo("Got resolution from depth/stencil buffer: %ix%i\n",
				G->mResolutionInfo.width, G->mResolutionInfo.height);
			ProcessResources();
		}
	// Create hash code from raw texture data and description.
	// Initial data is optional, so we might have zero data to add to the hash there.
	uint32_t data_hash, hash;
	hash = data_hash = CalcTexture3DDataHash(pDesc, pInitialData);
	if (pDesc)
		hash = CalcTexture3DDescHash(hash, pDesc);
	LogInfo("  InitialData = %p, hash = %08lx\n", pInitialData, hash);

	// Override custom settings?
	pNewDesc = process_texture_override(hash, mStereoHandle, pDesc, &newDesc, &newMode);

	bool _rendertarget = false;
	bool _stereo = false;
	D3D11_TEXTURE3D_DESC dm_desc;
	ID3D11Texture3D* right_tex = nullptr;
	HRESULT hr;
	LogDebug("    NvAPI surface create mode - %i \n", newMode);
	if (((pNewDesc->BindFlags & D3D11_BIND_RENDER_TARGET) || (pNewDesc->BindFlags & D3D11_BIND_DEPTH_STENCIL) || (pNewDesc->BindFlags & D3D11_BIND_UNORDERED_ACCESS)))
		_rendertarget = true;
	if ((G->dm_texture3d_creation_heuristics && _rendertarget) || newMode == NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO)
	{
		dm_desc = *pNewDesc;
		if (newMode == NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO)
			_stereo = true;
		else if (newMode == NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO)
			_stereo = false;
		else if (G->mResolutionInfo.width != -1)
			_stereo = stereo_rendertarget(pNewDesc->Width, pNewDesc->Height);
		if (_stereo)
		{
			D3D11_TEXTURE3D_DESC rightDesc = dm_desc;
			rightDesc.CPUAccessFlags = 0;
			rightDesc.Usage = D3D11_USAGE_DEFAULT;
			hr = GetPassThroughOrigDevice1()->CreateTexture3D(&rightDesc, pInitialData, &right_tex);
			if (FAILED(hr))
				LogDebug("failed to reate right_tex - %i \n", hr);
			else
				migotoResourceCount++;
		}
		pNewDesc = &dm_desc;
	}

	LogDebug("  is_stereo = %i \n", _stereo);

	hr = GetPassThroughOrigDevice1()->CreateTexture3D(pNewDesc, pInitialData, &pTexture3D);
	
	// Register texture.
	if (hr == S_OK && ppTexture3D)
	{
		hook_resource(pTexture3D);
		//if (newMode == NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO) {
		//	ID3D11Texture3D* pRightTex = nullptr;
		//	HRESULT hrRight = GetPassThroughOrigDevice1()->CreateTexture3D(pNewDesc, pInitialData, &pRightTex);
		//	if (FAILED(hrRight))
		//		LogDebug("Failed to create right texture3D - %i \n", hrRight);
		//	*ppTexture3D = new HackerTexture3D(pTexture3D, this, pNewDesc, pRightTex);
		//}else 
		//	
		if (newMode != NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO) {
			HackerTexture3D *pWrappedTex = new HackerTexture3D(pTexture3D, this, pNewDesc, right_tex);
			if (G->dm_texture3d_creation_heuristics && !_stereo && _rendertarget  && possibly_stereo_resource(pNewDesc->Width, pNewDesc->Height))
			{
				EnterCriticalSectionPretty(&mCSPossiblyStereoResources);
				mPossiblyStereoResources.emplace_back(pWrappedTex);
				pWrappedTex->m_possibly_stereo = true;
				LeaveCriticalSection(&mCSPossiblyStereoResources);
			}
			*ppTexture3D = pWrappedTex;
		}
		else {
			*ppTexture3D = pTexture3D;
			//only need the resource release tracker for non-wrapped resources, removed from mResources on wrapper delete otherwise.
			new ResourceReleaseTracker(*ppTexture3D);
		}

		EnterCriticalSectionPretty(&G->mResourcesLock);
		ResourceHandleInfo* handle_info = &G->mResources[*ppTexture3D];
		handle_info->type = D3D11_RESOURCE_DIMENSION_TEXTURE3D;
		handle_info->hash = hash;
		handle_info->orig_hash = hash;
		handle_info->data_hash = data_hash;
		if (pDesc)
			std::memcpy(&handle_info->desc3D, pDesc, sizeof(D3D11_TEXTURE3D_DESC));
		LeaveCriticalSection(&G->mResourcesLock);
		EnterCriticalSectionPretty(&G->mCriticalSection);
		if (G->hunting && pDesc) {
			G->mResourceInfo[hash] = *pDesc;
			G->mResourceInfo[hash].initial_data_used_in_hash = !!data_hash;
		}
		LeaveCriticalSection(&G->mCriticalSection);
	}
	if (ppTexture3D && *ppTexture3D) LogDebug("  returns result = %x, handle = %p\n", hr, *ppTexture3D);
	return hr;
}

STDMETHODIMP HackerDeviceDirectMode::CreateShaderResourceView(THIS_
	/* [annotation] */
	__in  ID3D11Resource *pResource,
	/* [annotation] */
	__in_opt  const D3D11_SHADER_RESOURCE_VIEW_DESC *pDesc,
	/* [annotation] */
	__out_opt  ID3D11ShaderResourceView **ppSRView)
{
	return mDeviceProxy->CreateShaderResourceView(pResource, pDesc, ppSRView);
}
template <class ID3D11Shader, class ID3D11ShaderWrapper, HRESULT(__stdcall ID3D11Device::* OrigCreateShader)(THIS_
	__in const void* pShaderBytecode,
	__in SIZE_T BytecodeLength,
	__in_opt ID3D11ClassLinkage* pClassLinkage,
	__out_opt ID3D11Shader** ppShader),
	HRESULT(HackerDeviceDirectMode::* ProcessShader)(
		UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage* pClassLinkage, ShaderOverride** ppShaderOverride, ShaderByteCode* pBytecodeOut,
		SIZE_T* pBytecodeSizeOut, bool* pDeferPatch, std::wstring* pInfoText, ID3D11ShaderWrapper** ppShaderWrapper), void(* Analysis)(
			UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, wchar_t* shaderType, std::vector<UINT>* pBound2DTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool* pContains2DUAV, int* pVPosReg, int* pMaxOutputReg, bool* pContainsRTArrayIndex, std::vector<UINT>* pOutputTargetRegs, int* pOutputDepthReg, bool* pUniformTarget, bool* pUniformDepth),
	HRESULT(HackerDeviceDirectMode::* ReplaceShader)(
		UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, const void* pOrigShaderBytecode, SIZE_T origBytecodeLength,
		ID3D11ClassLinkage* pClassLinkage, ShaderOverride* pShaderOverride, ID3D11Shader* pOrigShader, std::vector<UINT>* pBound2DTextures, std::vector<UINT>* pBound2DTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV, int vPosReg, std::vector<UINT>* pOutputTargetRegs, int outputDepthReg, bool uniformTarget, bool uniformDepth, ID3D11ShaderWrapper** ppShaderWrapper, bool hlsl),
	HRESULT(HackerDeviceDirectMode::* CreateOriginalShader)(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11Shader** ppShader, std::vector<UINT>* boundResources, std::vector<std::pair<UINT, UAVAccess>>* uavs)>
	STDMETHODIMP HackerDeviceDirectMode::CreateShader(THIS_
	__in  const void *pShaderBytecode,
	/* [annotation] */
	/* [annotation] */
	__in  SIZE_T BytecodeLength,
	/* [annotation] */
	__in_opt  ID3D11ClassLinkage *pClassLinkage,
	/* [annotation] */
	__out_opt  ID3D11Shader **ppShader,
	wchar_t *shaderType,
	int CBNumber, 
	Geo11GPShaderFixes* pShaderFixes)
{
	HRESULT hr;
	UINT64 hash;

	if (!ppShader || !pShaderBytecode) {
		// Let DX worry about the error code
		return (GetPassThroughOrigDevice1()->*OrigCreateShader)(pShaderBytecode, BytecodeLength, pClassLinkage, ppShader);
	}

	// Calculate hash
	hash = hash_shader(pShaderBytecode, BytecodeLength);

	*ppShader = nullptr;
	ID3D11ShaderWrapper *pHackerShader = nullptr;
	std::unique_lock<std::mutex> lck(G->mShaderOverrideReloadMtx);
	G->mShaderOverrideReloadCv.wait(lck, std::bind(&ShaderOverridesReloadingComplete));
	hr = ReplaceShaderFromShaderFixes<ID3D11Shader, ID3D11ShaderWrapper, OrigCreateShader, Analysis, ReplaceShader, CreateOriginalShader>
		(hash, pShaderBytecode, BytecodeLength, pClassLinkage,
		 shaderType, &pHackerShader, CBNumber, pShaderFixes);

	if (hr != S_OK) {
		//shaderFix = false;
		hr = ProcessShaderNotFoundInShaderFixes<ID3D11Shader, ID3D11ShaderWrapper, OrigCreateShader, ProcessShader>
			(hash, pShaderBytecode, BytecodeLength, pClassLinkage,
			 shaderType, &pHackerShader);
	}

	if (hr == S_OK) {
		if (pHackerShader) {
			*ppShader = reinterpret_cast<ID3D11Shader*>(pHackerShader);
			EnterCriticalSectionPretty(&mHackerShadersCS);
			mHackerShaders.emplace_back(pHackerShader);
			LeaveCriticalSection(&mHackerShadersCS);
		}
	}
	G->mCreateShaderCount--;
	G->mCreateShaderCv.notify_all();
	if (FAILED(hr))
		LogInfo("  failed to create shader = %x, handle = %p\n", hr, *ppShader);
	else
		LogInfo("  returns result = %x, handle = %p\n", hr, *ppShader);
	return hr;
}

STDMETHODIMP HackerDeviceDirectMode::CreateVertexShader(THIS_
	/* [annotation] */
	__in  const void *pShaderBytecode,
	/* [annotation] */
	__in  SIZE_T BytecodeLength,
	/* [annotation] */
	__in_opt  ID3D11ClassLinkage *pClassLinkage,
	/* [annotation] */
	__out_opt  ID3D11VertexShader **ppVertexShader)
{
	LogInfo("HackerDeviceDirectMode::CreateVertexShader called with BytecodeLength = %Iu, handle = %p, ClassLinkage = %p\n", BytecodeLength, pShaderBytecode, pClassLinkage);

	return CreateShader<ID3D11VertexShader, HackerVertexShader, &ID3D11Device::CreateVertexShader, &HackerDeviceDirectMode::ProcessShaderNotFoundInShaderFixesVertex, &dm_shader_replacement_analysis_vertex, &HackerDeviceDirectMode::ReplaceShaderFromShaderFixesVertex, &HackerDeviceDirectMode::CreateOriginalVertexShader>
			(pShaderBytecode, BytecodeLength, pClassLinkage, ppVertexShader, L"vs", G->DX10VSCBNumber, &G->GP.GPVSShaderFixes);
}

STDMETHODIMP HackerDeviceDirectMode::CreateGeometryShader(THIS_
	/* [annotation] */
	__in  const void *pShaderBytecode,
	/* [annotation] */
	__in  SIZE_T BytecodeLength,
	/* [annotation] */
	__in_opt  ID3D11ClassLinkage *pClassLinkage,
	/* [annotation] */
	__out_opt  ID3D11GeometryShader **ppGeometryShader)
{
	LogInfo("HackerDeviceDirectMode::CreateGeometryShader called with BytecodeLength = %Iu, handle = %p\n", BytecodeLength, pShaderBytecode);

	return CreateShader<ID3D11GeometryShader, HackerGeometryShader, &ID3D11Device::CreateGeometryShader, &HackerDeviceDirectMode::ProcessShaderNotFoundInShaderFixesGeometry, &dm_shader_replacement_analysis_geometry, &HackerDeviceDirectMode::ReplaceShaderFromShaderFixesGeometry, &HackerDeviceDirectMode::CreateOriginalGeometryShader>
			(pShaderBytecode, BytecodeLength, pClassLinkage, ppGeometryShader, L"gs", -1, &G->GP.GPGSShaderFixes);
}

STDMETHODIMP HackerDeviceDirectMode::CreateGeometryShaderWithStreamOutput(THIS_
	/* [annotation] */
	__in  const void* pShaderBytecode,
	/* [annotation] */
	__in  SIZE_T BytecodeLength,
	/* [annotation] */
	__in_ecount_opt(NumEntries)  const D3D11_SO_DECLARATION_ENTRY* pSODeclaration,
	/* [annotation] */
	__in_range(0, D3D11_SO_STREAM_COUNT* D3D11_SO_OUTPUT_COMPONENT_COUNT)  UINT NumEntries,
	/* [annotation] */
	__in_ecount_opt(NumStrides)  const UINT* pBufferStrides,
	/* [annotation] */
	__in_range(0, D3D11_SO_BUFFER_SLOT_COUNT)  UINT NumStrides,
	/* [annotation] */
	__in  UINT RasterizedStream,
	/* [annotation] */
	__in_opt  ID3D11ClassLinkage* pClassLinkage,
	/* [annotation] */
	__out_opt  ID3D11GeometryShader** ppGeometryShader)
{
	LogInfo("HackerDeviceDirectMode::CreateGeometryShaderWithStreamOutput called.\n");

	// TODO: This is another call that can create geometry and/or vertex
	// shaders - hook them up and allow them to be overridden as well.

	UINT64 hash;
	if (!ppGeometryShader || !pShaderBytecode) {
		// Let DX worry about the error code
		return GetPassThroughOrigDevice1()->CreateGeometryShaderWithStreamOutput(pShaderBytecode, BytecodeLength, pSODeclaration, NumEntries, pBufferStrides, NumStrides, RasterizedStream, pClassLinkage, ppGeometryShader);
	}

	// Calculate hash
	hash = hash_shader(pShaderBytecode, BytecodeLength);
	*ppGeometryShader = nullptr;
	HackerGeometryShader* pHackerShader = nullptr;
	const char* overrideShaderModel = NULL;
	const char* overrideShaderModel_sf = NULL;
	SIZE_T replaceShaderSize;
	string shaderModel;
	wstring headerLine;
	FILETIME ftWrite;
	HRESULT hr = E_FAIL;

	ShaderOverride* pShaderOverride = nullptr;
	char* replaceShader = nullptr;
	char* replaceShader_sf = nullptr;
	const void* pReplacedShaderBytecode = nullptr;
	ShaderByteCode bytecodeOut;
	SIZE_T bytecodeOutSize = 0;
	//std::unordered_map<MatrixBinding, MatrixInfo> matrices;
	//std::unordered_map<std::pair<uint32_t, uint32_t>, MatrixDef, pair_hash> matrixDefs;
	//std::vector<uint32_t> cbPosRelAddressMatrices;
	//int matrixMulCount;
	//MatrixBinding vPosMatrix;
	//MatrixInfo vPosMatrixInfo;
	//bool vPosMatrixFound = false;
	//bool vPosMatrixDP4 = false;
	//bool vPosMatrixStandardPattern = false;

	std::vector<UINT> boundResources;
	std::vector<std::pair<UINT, UAVAccess>> uavs;

	std::vector<UINT> boundResourcesOrig;
	std::vector<std::pair<UINT, UAVAccess>> uavsOrig;

	std::vector<UINT>* pBoundResourcesOrig = nullptr;// &boundResourcesOrig;
	std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig = nullptr;// &uavsOrig;

	bool contains2DUAV = false;
	std::vector<output_param> output_signature;
	//std::size_t output_signature_hash;
	//std::array<ID3D11GeometryShader*, 9> dm_geometry_shaders;
	//std::vector<UINT> outputTargets;
	//int outputDepth = -1;
	//bool uniformTargets = false;
	//bool uniformDepth = false;

	ID3D11GeometryShader* pOrigShader = nullptr;
	bool hlsl = false;

	int vPosReg = -1;

	ShaderOverrideMap::iterator i;
	i = lookup_shaderoverride(hash);
	if (i != G->mShaderOverrideMap.end()) {
		pShaderOverride = &i->second;
		overrideShaderModel = pShaderOverride->model;
	}

	// Create the new shader.
	LogDebug("    HackerDeviceDirectMode::Create%lsShader.  Device: %p\n", L"gs", this);
	ID3D11GeometryShader* pRealShader = nullptr;
	CleanupShaderMaps(reinterpret_cast<HackerShader*>(*ppGeometryShader));

	std::vector<byte> vec;

	if (G->GP.GPGSShaderFixes.GPShaderFixesDM)
	{
		replaceShader = _ReplaceShaderFromShaderFixesDM(hash, L"gs",
			pShaderBytecode, BytecodeLength, replaceShaderSize,
			shaderModel, ftWrite, headerLine, overrideShaderModel, &G->GP.GPGSShaderFixes, &vec);
		if (!replaceShader && vec.size() > 0) {
			replaceShader = (char*)vec.data();
			replaceShaderSize = vec.size();
		}
	}
	else {
		replaceShader = HackerDevice::_ReplaceShaderFromShaderFixes(hash, L"gs",
			pShaderBytecode, BytecodeLength, replaceShaderSize,
			shaderModel, ftWrite, headerLine, overrideShaderModel, G->SHADER_PATH_DM, G->SHADER_CACHE_PATH_DM);
	}

	if (!replaceShader)
	{
		if (convert_shader_fix_dm<&dm_shader_replacement_analysis_geometry>(hash, pShaderBytecode, BytecodeLength, L"gs", shaderModel, ftWrite, headerLine, overrideShaderModel, bytecodeOut, bytecodeOutSize, &boundResources, &uavs, &contains2DUAV, &vPosReg, -1, nullptr, nullptr, nullptr, nullptr, &G->GP.GPGSShaderFixes, &hlsl)) {
			pReplacedShaderBytecode = bytecodeOut.data();
			replaceShaderSize = bytecodeOutSize;
		}
	}
	else {
		if (!G->GP.GPGSShaderFixes.GPShaderFixesDM)
		{
			SIZE_T replaceShaderSize_sf;
			string shaderModel_sf;
			wstring headerLine_sf;
			FILETIME ftWrite_sf;
			replaceShader_sf = HackerDevice::_ReplaceShaderFromShaderFixes(hash, L"gs",
				pShaderBytecode, BytecodeLength, replaceShaderSize_sf,
				shaderModel_sf, ftWrite_sf, headerLine_sf, overrideShaderModel_sf, G->SHADER_PATH, G->SHADER_CACHE_PATH, &hlsl);
			if (replaceShader_sf)
			{
				if (CompareFileTime(&ftWrite_sf, &ftWrite) == 1) {
					int maxReg = -1;
					bool containsRTArrayIndex = false;
					dm_shader_replacement_analysis_geometry(hash, replaceShader_sf, replaceShaderSize_sf, L"gs", &boundResources, &uavs, &contains2DUAV, &vPosReg, &maxReg, &containsRTArrayIndex, nullptr, nullptr, nullptr, nullptr);
					if (PatchD3D11ShaderReplacementDirectMode(replaceShader_sf, replaceShaderSize_sf, G->StereoParamsReg, &bytecodeOut, &bytecodeOutSize, L"gs", vPosReg >= 0 && !containsRTArrayIndex ? maxReg : -1, G->DMPerContextReg, vPosReg >= 0, -1, G->dm_max_transform, contains2DUAV, vPosReg, G->raster_transform_every_ret))
					{
						_writeToShaderFixes(hash, &bytecodeOut, bytecodeOutSize, L"gs", L"// AUTOMATICALLY CONVERTED FROM SHADER FIXES ", &ftWrite_sf, hlsl);
						delete replaceShader;
						replaceShader = replaceShader_sf;
						overrideShaderModel = overrideShaderModel_sf;
						shaderModel = shaderModel_sf;;
						headerLine = headerLine_sf;
						ftWrite = ftWrite_sf;

						pReplacedShaderBytecode = bytecodeOut.data();
						replaceShaderSize = bytecodeOutSize;
					}
				}
			}
		}
		if (!pReplacedShaderBytecode)
		{
			pReplacedShaderBytecode = replaceShader;
			dm_shader_replacement_analysis_geometry(hash, replaceShader, replaceShaderSize, L"gs", &boundResources, &uavs, &contains2DUAV, &vPosReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
		}
	}
	HackerGeometryShader* pShaderWrapper = nullptr;
	if (pReplacedShaderBytecode)
	{
		pBoundResourcesOrig = &boundResourcesOrig;
		pUAVsOrig = &uavsOrig;
		pOrigShader = KeepOriginalShader<ID3D11GeometryShader, &HackerDeviceDirectMode::CreateOriginalGeometryShader>
			(hash, pShaderOverride, L"gs", pShaderBytecode, BytecodeLength, pClassLinkage, &pBoundResourcesOrig, &pUAVsOrig);
		/*if (NeedOriginalShader(pShaderOverride))
		{
			LogInfoW(L"    keeping original shader for filtering: %016llx-%ls\n", hash, L"gs");
			hr = GetPassThroughOrigDevice1()->CreateGeometryShaderWithStreamOutput(pShaderBytecode, BytecodeLength, pSODeclaration, NumEntries, pBufferStrides, NumStrides, RasterizedStream, pClassLinkage, &pOrigShader);
			if (SUCCEEDED(hr))
				migotoResourceCount++;
		}*/
		LogDebug(" create geometry shader \n");
		ID3D11GeometryShader* pRealShader = nullptr;
		std::wstring infoText = L"";
		hr = GetPassThroughOrigDevice1()->CreateGeometryShaderWithStreamOutput(pReplacedShaderBytecode, replaceShaderSize, pSODeclaration, NumEntries, pBufferStrides, NumStrides, RasterizedStream, pClassLinkage, &pRealShader);
		delete replaceShader;
		if (FAILED(hr))
			LogInfo("    error replacing shader.\n");
		else {
			//std::vector<UINT> boundSRVsOrig;
			//std::vector<UINT>* pBoundSrvsOrig = &boundResources;
			if (G->dm_hud_detection == 2 && (!pBoundResourcesOrig || !pUAVsOrig))
			{
				pBoundResourcesOrig = &boundResources;
				pUAVsOrig = &uavsOrig;
				DMShaderReflection(pShaderBytecode, BytecodeLength, pBoundResourcesOrig, pUAVsOrig, nullptr, G->StereoParamsReg, G->IniParamsReg);
				//pBoundSrvsOrig = &boundSRVsOrig;
			}
			pShaderWrapper = new HackerGeometryShader(this, pRealShader, pOrigShader, hash, true, hlsl, pShaderOverride, &infoText, false, nullptr, nullptr, vPosReg, -1, 0, false, nullptr, 0, &boundResources, pBoundResourcesOrig, &uavs, pUAVsOrig, contains2DUAV);
			LogInfo("    shader successfully replaced.\n");
			if (G->hunting) {
				// Hunting mode:  keep byteCode around for possible replacement or marking
				ID3DBlob* blob;
				hr = D3DCreateBlob(BytecodeLength, &blob);
				if (SUCCEEDED(hr)) {
					// We save the *original* shader bytecode, not the replaced shader,
					// because we will use this in CopyToFixes and ShaderRegex in the
					// event that the shader is deleted.
					std::memcpy(blob->GetBufferPointer(), pShaderBytecode, blob->GetBufferSize());
					EnterCriticalSectionPretty(&G->mCriticalSection);
					RegisterForReload(pShaderWrapper, hash, L"gs", shaderModel, pClassLinkage, blob, ftWrite, headerLine, false);
					LeaveCriticalSection(&G->mCriticalSection);
				}
			}
		}
	}
	else
	{
		LogDebug(" ProcessShaderNotFoundInShaderFixes, hash -  %016I64x\n", hash);
		bool deferPatch = false;
		//ID3D11GeometryShader* pNonFixedShader = nullptr;
		std::wstring infoText = L"";
		ShaderByteCode bytecodeOutAutoScissor;
		SIZE_T bytecodeSizeOutAutoScissor = 0;
		ID3D11GeometryShader* auto_scissor_shader = nullptr;
		ID3DBlob* autoScissorBytecode = nullptr;
		int vPosIndex = -1;
		int maxReg = -1;
		bool containsRTArrayIndex = false;
		bool scissorRectShaderPermitted = G->dm_auto_scissor_rect;
		std::size_t auto_scissor_output_signature_hash;
		std::string model;
		bool shaderFix = false;
		bool all_dm = false;
		std::vector<byte> patchedBytecode;
		ShaderRegexCache regexCacheRes;
		bool deferred_replacement_processed = false;
		bool deferred_replacement_async_posted = false;
		if (!shader_regex_groups.empty())
		{
			if ((G->shader_regex_patch_mode == 3 || G->shader_regex_patch_mode == 5) && ShaderReplacementRegExAsync(pShaderBytecode, BytecodeLength, hash, &pShaderOverride, L"gs", &model, &infoText, &patchedBytecode, &all_dm, &regexCacheRes, &G->gs_regex_in_process, &deferred_replacement_async_posted, &G->GP.GPGSShaderCache))
			{
				if (regexCacheRes == ShaderRegexCache::NO_CACHE)
				{
					if (G->dm_auto_scissor_rect)
						DMShaderReflection(pShaderBytecode, BytecodeLength, &boundResources, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, &output_signature, &vPosReg, &vPosIndex, &maxReg, &containsRTArrayIndex);
					else
						DMShaderReflection(pShaderBytecode, BytecodeLength, &boundResources, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex);
					ShaderReplacementRegExAsyncRasterizer(pShaderBytecode, BytecodeLength, hash, L"gs", &G->gs_regex_in_process, maxReg, vPosReg, containsRTArrayIndex, -1, &G->GP.GPGSShaderCache);
				}
				else {
					DMShaderReflection(patchedBytecode.data(), patchedBytecode.size(), &boundResources, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg);
					if (contains2DUAV) {
						if (PatchD3D11ShaderDirectModeUAV(patchedBytecode.data(), patchedBytecode.size(), &bytecodeOut, &bytecodeOutSize))
						{
							if (G->GP.GPGSShaderCache.GPShaderCacheDMNew)
								save_shader_regex_cache_bin(hash, L"gs", bytecodeOut.data(), bytecodeOutSize, &G->GP.GPGSShaderCache);
							else
								save_shader_regex_cache_bin(hash, L"gs", bytecodeOut.data(), bytecodeOutSize, G->SHADER_CACHE_PATH_DM);
						}
						else
						{
							LogDebug(" failed to create 2D UAV patched shader \n");
							ID3DBlob* pBlobOrig;
							D3DCreateBlob(BytecodeLength, &pBlobOrig);
							std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
							wchar_t origFileName[MAX_PATH];
							swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"gs");
							DMWritePatchFailure(pBlobOrig, origFileName);

							bytecodeOutSize = patchedBytecode.size();
							bytecodeOut.resize(bytecodeOutSize / 4);
							std::memcpy(bytecodeOut.data(), patchedBytecode.data(), bytecodeOutSize);
						}
					}
					else {
						bytecodeOutSize = patchedBytecode.size();
						bytecodeOut.resize(bytecodeOutSize / 4);
						std::memcpy(bytecodeOut.data(), patchedBytecode.data(), bytecodeOutSize);
					}
					hr = GetPassThroughOrigDevice1()->CreateGeometryShaderWithStreamOutput(bytecodeOut.data(), bytecodeOutSize, pSODeclaration, NumEntries, pBufferStrides, NumStrides, RasterizedStream, pClassLinkage, &pRealShader);
					if (FAILED(hr))
					{
						LogDebug(" failed to create shader regex patched shader - %i \n", hr);
						ID3DBlob* pBlobOrig;
						D3DCreateBlob(BytecodeLength, &pBlobOrig);
						std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
						wchar_t origFileName[MAX_PATH];
						swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigShaderRegEx.txt", hash, L"gs");
						DMWritePatchFailure(pBlobOrig, origFileName);

						ID3DBlob* pBlob;
						D3DCreateBlob(bytecodeOutSize, &pBlob);
						std::memcpy(pBlob->GetBufferPointer(), bytecodeOut.data(), pBlob->GetBufferSize());
						wchar_t fileName[MAX_PATH];
						swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_ShaderRegEx.txt", hash, L"gs");
						DMWritePatchFailure(pBlob, fileName);

						LogDebug(" failed to patch shader \n");
						hr = GetPassThroughOrigDevice1()->CreateGeometryShaderWithStreamOutput(pShaderBytecode, BytecodeLength, pSODeclaration, NumEntries, pBufferStrides, NumStrides, RasterizedStream, pClassLinkage, &pRealShader);
						if (FAILED(hr))
							LogDebug(" failed to create orig shader - %i \n", hr);
					}
					else {
						pBoundResourcesOrig = &boundResourcesOrig;
						pUAVsOrig = &uavsOrig;
						pOrigShader = KeepOriginalShader<ID3D11GeometryShader, &HackerDeviceDirectMode::CreateOriginalGeometryShader>
							(hash, pShaderOverride, L"gs", pShaderBytecode, BytecodeLength, pClassLinkage, &pBoundResourcesOrig, &pUAVsOrig);
						shaderFix = true;
						scissorRectShaderPermitted = false;
						deferred_replacement_processed = true;
						goto wrapShader;
					}
				}
			}else if (G->shader_regex_patch_mode == 1 && ShaderReplacementRegEx(pShaderBytecode, BytecodeLength, hash, &pShaderOverride, L"gs", &model, &infoText, &patchedBytecode, &all_dm, &regexCacheRes, &G->GP.GPGSShaderCache))
			{
				if (regexCacheRes == ShaderRegexCache::NO_CACHE)
				{
					DMShaderReflection(patchedBytecode.data(), patchedBytecode.size(), &boundResources, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex);
					if (PostShaderRegexDMPatchingRasterizer(all_dm, &patchedBytecode, &bytecodeOut, &bytecodeOutSize, maxReg, vPosReg, containsRTArrayIndex, L"gs", -1, contains2DUAV))
					{
						if (G->GP.GPGSShaderCache.GPShaderCacheDMNew)
							save_shader_regex_cache_bin(hash, L"gs", bytecodeOut.data(), bytecodeOutSize, &G->GP.GPGSShaderCache);
						else
							save_shader_regex_cache_bin(hash, L"gs", bytecodeOut.data(), bytecodeOutSize, G->SHADER_CACHE_PATH_DM);
					}
					else {
						bytecodeOutSize = patchedBytecode.size();
						bytecodeOut.resize(bytecodeOutSize / 4);
						std::memcpy(bytecodeOut.data(), patchedBytecode.data(), bytecodeOutSize);
						if (G->GP.GPGSShaderCache.GPShaderCacheDMNew)
							save_shader_regex_cache_bin(hash, L"gs", bytecodeOut.data(), bytecodeOutSize, &G->GP.GPGSShaderCache);
						else
							save_shader_regex_cache_bin(hash, L"gs", bytecodeOut.data(), bytecodeOutSize, G->SHADER_CACHE_PATH_DM);
					}
				}
				else {
					DMShaderReflection(patchedBytecode.data(), patchedBytecode.size(), &boundResources, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg);
					if (contains2DUAV) {
						if (PatchD3D11ShaderDirectModeUAV(patchedBytecode.data(), patchedBytecode.size(), &bytecodeOut, &bytecodeOutSize))
						{
							if (G->GP.GPGSShaderCache.GPShaderCacheDMNew)
								save_shader_regex_cache_bin(hash, L"gs", bytecodeOut.data(), bytecodeOutSize, &G->GP.GPGSShaderCache);
							else
								save_shader_regex_cache_bin(hash, L"gs", bytecodeOut.data(), bytecodeOutSize, G->SHADER_CACHE_PATH_DM);
						}
						else
						{
							LogDebug(" failed to create 2D UAV patched shader \n");
							ID3DBlob* pBlobOrig;
							D3DCreateBlob(BytecodeLength, &pBlobOrig);
							std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
							wchar_t origFileName[MAX_PATH];
							swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"gs");
							DMWritePatchFailure(pBlobOrig, origFileName);

							bytecodeOutSize = patchedBytecode.size();
							bytecodeOut.resize(bytecodeOutSize / 4);
							std::memcpy(bytecodeOut.data(), patchedBytecode.data(), bytecodeOutSize);
						}
					}
					else {
						bytecodeOutSize = patchedBytecode.size();
						bytecodeOut.resize(bytecodeOutSize / 4);
						std::memcpy(bytecodeOut.data(), patchedBytecode.data(), bytecodeOutSize);
					}
				}
				hr = GetPassThroughOrigDevice1()->CreateGeometryShaderWithStreamOutput(bytecodeOut.data(), bytecodeOutSize, pSODeclaration, NumEntries, pBufferStrides, NumStrides, RasterizedStream, pClassLinkage, &pRealShader);
				if (FAILED(hr))
				{
					LogDebug(" failed to create shader regex patched shader - %i \n", hr);
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigShaderRegEx.txt", hash, L"gs");
					DMWritePatchFailure(pBlobOrig, origFileName);

					ID3DBlob* pBlob;
					D3DCreateBlob(bytecodeOutSize, &pBlob);
					std::memcpy(pBlob->GetBufferPointer(), bytecodeOut.data(), pBlob->GetBufferSize());
					wchar_t fileName[MAX_PATH];
					swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_ShaderRegEx.txt", hash, L"gs");
					DMWritePatchFailure(pBlob, fileName);

					LogDebug(" failed to patch shader \n");
					hr = GetPassThroughOrigDevice1()->CreateGeometryShaderWithStreamOutput(pShaderBytecode, BytecodeLength, pSODeclaration, NumEntries, pBufferStrides, NumStrides, RasterizedStream, pClassLinkage, &pRealShader);
					if (FAILED(hr))
						LogDebug(" failed to create orig shader - %i \n", hr);
				}
				else {
					pBoundResourcesOrig = &boundResourcesOrig;
					pUAVsOrig = &uavsOrig;
					pOrigShader = KeepOriginalShader<ID3D11GeometryShader, &HackerDeviceDirectMode::CreateOriginalGeometryShader>
						(hash, pShaderOverride, L"gs", pShaderBytecode, BytecodeLength, pClassLinkage, &pBoundResourcesOrig, &pUAVsOrig);
					shaderFix = true;
					scissorRectShaderPermitted = false;
					goto wrapShader;
				}
			}
			else {
				if (G->dm_auto_scissor_rect)
					DMShaderReflection(pShaderBytecode, BytecodeLength, &boundResources, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, &output_signature, &vPosReg, &vPosIndex, &maxReg, &containsRTArrayIndex);
				else
					DMShaderReflection(pShaderBytecode, BytecodeLength, &boundResources, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex);
			}
		}
		else {
			if (G->dm_auto_scissor_rect)
				DMShaderReflection(pShaderBytecode, BytecodeLength, &boundResources, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, &output_signature, &vPosReg, &vPosIndex, &maxReg, &containsRTArrayIndex);
			else
				DMShaderReflection(pShaderBytecode, BytecodeLength, &boundResources, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex);
		}
		if (vPosReg >= 0)
		{
			if (vPosIndex >= 0)
			{
				//also scissor
				if (PatchD3D11ShaderDirectModeGS(pShaderBytecode, BytecodeLength, G->StereoParamsReg, &bytecodeOut, &bytecodeOutSize, &bytecodeOutAutoScissor, &bytecodeSizeOutAutoScissor, containsRTArrayIndex ? -1 : maxReg, G->DMPerContextReg, contains2DUAV, vPosReg))
				{
					hr = GetPassThroughOrigDevice1()->CreateGeometryShaderWithStreamOutput(bytecodeOut.data(), bytecodeOutSize, pSODeclaration, NumEntries, pBufferStrides, NumStrides, RasterizedStream, pClassLinkage, &pRealShader);
					if (FAILED(hr))
					{
						LogDebug(" failed to create patched shader - %i \n", hr);
						ID3DBlob* pBlobOrig;
						D3DCreateBlob(BytecodeLength, &pBlobOrig);
						std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
						wchar_t origFileName[MAX_PATH];
						swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_Orig.txt", hash, L"gs");
						DMWritePatchFailure(pBlobOrig, origFileName);

						ID3DBlob* pBlob;
						D3DCreateBlob(bytecodeOutSize, &pBlob);
						std::memcpy(pBlob->GetBufferPointer(), bytecodeOut.data(), pBlob->GetBufferSize());
						wchar_t fileName[MAX_PATH];
						swprintf_s(fileName, MAX_PATH, L"%016llx-%ls.txt", hash, L"gs");
						DMWritePatchFailure(pBlob, fileName);

						LogDebug(" failed to patch shader \n");
						hr = GetPassThroughOrigDevice1()->CreateGeometryShaderWithStreamOutput(pShaderBytecode, BytecodeLength, pSODeclaration, NumEntries, pBufferStrides, NumStrides, RasterizedStream, pClassLinkage, &pRealShader);
						if (FAILED(hr))
							LogDebug(" failed to create orig shader - %i \n", hr);
					}
					else {
						hr = GetPassThroughOrigDevice1()->CreateGeometryShaderWithStreamOutput(bytecodeOutAutoScissor.data(), bytecodeSizeOutAutoScissor, pSODeclaration, NumEntries, pBufferStrides, NumStrides, RasterizedStream, pClassLinkage, &auto_scissor_shader);
						if (FAILED(hr)) {
							LogDebug(" failed to create auto_scissor_shader - %i \n", hr);
							ID3DBlob* pBlobOrig;
							D3DCreateBlob(BytecodeLength, &pBlobOrig);
							std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
							wchar_t origFileName[MAX_PATH];
							swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigAutoScissor.txt", hash, L"gs");
							DMWritePatchFailure(pBlobOrig, origFileName);

							scissorRectShaderPermitted = false;
							D3DCreateBlob(bytecodeSizeOutAutoScissor, &autoScissorBytecode);
							std::memcpy(autoScissorBytecode->GetBufferPointer(), bytecodeOutAutoScissor.data(), autoScissorBytecode->GetBufferSize());
							wchar_t fileName[MAX_PATH];
							swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_AutoScissor.txt", hash, L"gs");
							DMWritePatchFailure(autoScissorBytecode, fileName);
						}
						else {
							migotoResourceCount++;
							auto_scissor_output_signature_hash = autoScissorOutputSigHash(&output_signature, vPosIndex);
							if (G->hunting)
							{
								D3DCreateBlob(bytecodeSizeOutAutoScissor, &autoScissorBytecode);
								std::memcpy(autoScissorBytecode->GetBufferPointer(), bytecodeOutAutoScissor.data(), autoScissorBytecode->GetBufferSize());
							}
						}
						//hr = GetPassThroughOrigDevice1()->CreateGeometryShaderWithStreamOutput(pShaderBytecode, BytecodeLength, pSODeclaration, NumEntries, pBufferStrides, NumStrides, RasterizedStream, pClassLinkage, &pNonFixedShader);
						//if (FAILED(hr))
						//	LogDebug(" failed to create non fixed shader - %i \n", hr);
						//migotoResourceCount++;
					}
				}
				else {
					LogDebug(" failed to patch shader \n");
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_Orig.txt", hash, L"gs");
					DMWritePatchFailure(pBlobOrig, origFileName);
					scissorRectShaderPermitted = false;
					if (contains2DUAV)
					{
						if (PatchD3D11ShaderDirectModeUAV(pShaderBytecode, BytecodeLength, &bytecodeOut, &bytecodeOutSize)) {
							hr = GetPassThroughOrigDevice1()->CreateGeometryShaderWithStreamOutput(bytecodeOut.data(), bytecodeOutSize, pSODeclaration, NumEntries, pBufferStrides, NumStrides, RasterizedStream, pClassLinkage, &pRealShader);
							if (FAILED(hr)) {
								LogDebug(" failed to create 2D UAV patched shader - %i \n", hr);
								ID3DBlob* pBlobOrig;
								D3DCreateBlob(BytecodeLength, &pBlobOrig);
								std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
								wchar_t origFileName[MAX_PATH];
								swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"gs");
								DMWritePatchFailure(pBlobOrig, origFileName);

								ID3DBlob* pBlobUAVArray;
								D3DCreateBlob(bytecodeOutSize, &pBlobUAVArray);
								std::memcpy(pBlobUAVArray->GetBufferPointer(), bytecodeOut.data(), pBlobUAVArray->GetBufferSize());
								wchar_t fileName[MAX_PATH];
								swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_UAVArray.txt", hash, L"gs");
								DMWritePatchFailure(pBlobUAVArray, fileName);
							}
						}
						else {
							LogDebug(" failed to create 2D UAV patched shader \n");
							ID3DBlob* pBlobOrig;
							D3DCreateBlob(BytecodeLength, &pBlobOrig);
							std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
							wchar_t origFileName[MAX_PATH];
							swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"gs");
							DMWritePatchFailure(pBlobOrig, origFileName);
						}
					}
					if (FAILED(hr))
					{
						hr = GetPassThroughOrigDevice1()->CreateGeometryShaderWithStreamOutput(pShaderBytecode, BytecodeLength, pSODeclaration, NumEntries, pBufferStrides, NumStrides, RasterizedStream, pClassLinkage, &pRealShader);
						if (FAILED(hr))
							LogDebug(" failed to create orig shader - %i \n", hr);
					}
				}
			}
			else {
				//just patch
				if (PatchD3D11ShaderDirectModeGS(pShaderBytecode, BytecodeLength, G->StereoParamsReg, &bytecodeOut, &bytecodeOutSize, nullptr, nullptr, containsRTArrayIndex ? -1 : maxReg, G->DMPerContextReg, contains2DUAV, vPosReg))
				{
					hr = GetPassThroughOrigDevice1()->CreateGeometryShaderWithStreamOutput(bytecodeOut.data(), bytecodeOutSize, pSODeclaration, NumEntries, pBufferStrides, NumStrides, RasterizedStream, pClassLinkage, &pRealShader);
					if (FAILED(hr))
					{
						LogDebug(" failed to create patched shader - %i \n", hr);
						ID3DBlob* pBlobOrig;
						D3DCreateBlob(BytecodeLength, &pBlobOrig);
						std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
						wchar_t origFileName[MAX_PATH];
						swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_Orig.txt", hash, L"gs");
						DMWritePatchFailure(pBlobOrig, origFileName);

						ID3DBlob* pBlob;
						D3DCreateBlob(bytecodeOutSize, &pBlob);
						std::memcpy(pBlob->GetBufferPointer(), bytecodeOut.data(), pBlob->GetBufferSize());
						wchar_t fileName[MAX_PATH];
						swprintf_s(fileName, MAX_PATH, L"%016llx-%ls.txt", hash, L"gs");
						DMWritePatchFailure(pBlob, fileName);

						LogDebug(" failed to patch shader \n");
						hr = GetPassThroughOrigDevice1()->CreateGeometryShaderWithStreamOutput(pShaderBytecode, BytecodeLength, pSODeclaration, NumEntries, pBufferStrides, NumStrides, RasterizedStream, pClassLinkage, &pRealShader);
						if (FAILED(hr))
							LogDebug(" failed to create orig shader - %i \n", hr);
					}
					/*else {
						hr = GetPassThroughOrigDevice1()->CreateGeometryShaderWithStreamOutput(pShaderBytecode, BytecodeLength, pSODeclaration, NumEntries, pBufferStrides, NumStrides, RasterizedStream, pClassLinkage, &pNonFixedShader);
						if (FAILED(hr))
						{
							LogDebug(" failed to create non fixed shader - %i \n", hr);
						}
						migotoResourceCount++;
					}*/
				}
				else {
					LogDebug(" failed to patch shader \n");
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_Orig.txt", hash, L"gs");
					DMWritePatchFailure(pBlobOrig, origFileName);
					if (contains2DUAV)
					{
						if (PatchD3D11ShaderDirectModeUAV(pShaderBytecode, BytecodeLength, &bytecodeOut, &bytecodeOutSize)) {
							hr = GetPassThroughOrigDevice1()->CreateGeometryShaderWithStreamOutput(bytecodeOut.data(), bytecodeOutSize, pSODeclaration, NumEntries, pBufferStrides, NumStrides, RasterizedStream, pClassLinkage, &pRealShader);
							if (FAILED(hr)) {
								LogDebug(" failed to create 2D UAV patched shader - %i \n", hr);
								ID3DBlob* pBlobOrig;
								D3DCreateBlob(BytecodeLength, &pBlobOrig);
								std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
								wchar_t origFileName[MAX_PATH];
								swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"gs");
								DMWritePatchFailure(pBlobOrig, origFileName);

								ID3DBlob* pBlobUAVArray;
								D3DCreateBlob(bytecodeOutSize, &pBlobUAVArray);
								std::memcpy(pBlobUAVArray->GetBufferPointer(), bytecodeOut.data(), pBlobUAVArray->GetBufferSize());
								wchar_t fileName[MAX_PATH];
								swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_UAVArray.txt", hash, L"gs");
								DMWritePatchFailure(pBlobUAVArray, fileName);
							}
						}
						else {
							LogDebug(" failed to create 2D UAV patched shader  \n");
							ID3DBlob* pBlobOrig;
							D3DCreateBlob(BytecodeLength, &pBlobOrig);
							std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
							wchar_t origFileName[MAX_PATH];
							swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"gs");
							DMWritePatchFailure(pBlobOrig, origFileName);
						}
					}
					if (FAILED(hr))
					{
						hr = GetPassThroughOrigDevice1()->CreateGeometryShaderWithStreamOutput(pShaderBytecode, BytecodeLength, pSODeclaration, NumEntries, pBufferStrides, NumStrides, RasterizedStream, pClassLinkage, &pRealShader);
						if (FAILED(hr))
							LogDebug(" failed to create orig shader - %i \n", hr);
					}
				}
			}
		}
		else {
			if (contains2DUAV)
			{
				if (PatchD3D11ShaderDirectModeUAV(pShaderBytecode, BytecodeLength, &bytecodeOut, &bytecodeOutSize)) {
					hr = GetPassThroughOrigDevice1()->CreateGeometryShaderWithStreamOutput(bytecodeOut.data(), bytecodeOutSize, pSODeclaration, NumEntries, pBufferStrides, NumStrides, RasterizedStream, pClassLinkage, &pRealShader);
					if (FAILED(hr)) {
						LogDebug(" failed to create 2D UAV patched shader - %i \n", hr);
						ID3DBlob* pBlobOrig;
						D3DCreateBlob(BytecodeLength, &pBlobOrig);
						std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
						wchar_t origFileName[MAX_PATH];
						swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"gs");
						DMWritePatchFailure(pBlobOrig, origFileName);

						ID3DBlob* pBlobUAVArray;
						D3DCreateBlob(bytecodeOutSize, &pBlobUAVArray);
						std::memcpy(pBlobUAVArray->GetBufferPointer(), bytecodeOut.data(), pBlobUAVArray->GetBufferSize());
						wchar_t fileName[MAX_PATH];
						swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_UAVArray.txt", hash, L"gs");
						DMWritePatchFailure(pBlobUAVArray, fileName);
					}
				}
				else {
					LogDebug(" failed to create 2D UAV patched shader \n");
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					std::memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", hash, L"gs");
					DMWritePatchFailure(pBlobOrig, origFileName);
				}
			}
			if (FAILED(hr))
			{
				hr = GetPassThroughOrigDevice1()->CreateGeometryShaderWithStreamOutput(pShaderBytecode, BytecodeLength, pSODeclaration, NumEntries, pBufferStrides, NumStrides, RasterizedStream, pClassLinkage, &pRealShader);
				if (FAILED(hr))
					LogDebug(" failed to create orig shader - %i \n", hr);
			}
		}
	wrapShader:
		if (FAILED(hr))
			LogDebug("Failed to process shader \n");
		else {
			pShaderWrapper = new HackerGeometryShader(this, pRealShader, pOrigShader, hash, shaderFix, false, pShaderOverride, &infoText, scissorRectShaderPermitted, auto_scissor_shader, autoScissorBytecode, vPosReg, vPosIndex, maxReg, containsRTArrayIndex, &output_signature, &auto_scissor_output_signature_hash, &boundResources, pBoundResourcesOrig, &uavs, pUAVsOrig, contains2DUAV);
			pShaderWrapper->deferred_replacement_processed = deferred_replacement_processed;
			pShaderWrapper->deferred_replacement_async_posted = deferred_replacement_async_posted;
			if (G->hunting || deferPatch || (!shader_regex_groups.empty() && (G->config_reloadable || !(G->shader_regex_patch_mode % 2)))) {
				ID3DBlob* blob;
				if (bytecodeOutSize)
				{
					hr = D3DCreateBlob(bytecodeOutSize, &blob);
					if (SUCCEEDED(hr))
						std::memcpy(blob->GetBufferPointer(), bytecodeOut.data(), blob->GetBufferSize());
					ID3DBlob* pre_dm_patch;
					hr = D3DCreateBlob(BytecodeLength, &pre_dm_patch);
					if (SUCCEEDED(hr)) {
						std::memcpy(pre_dm_patch->GetBufferPointer(), pShaderBytecode, pre_dm_patch->GetBufferSize());
						pShaderWrapper->dm_pre_patched_bytecode = pre_dm_patch;
					}
				}
				else {
					hr = D3DCreateBlob(BytecodeLength, &blob);
					if (SUCCEEDED(hr))
						std::memcpy(blob->GetBufferPointer(), pShaderBytecode, blob->GetBufferSize());
				}

				EnterCriticalSectionPretty(&G->mCriticalSection);
				RegisterForReload(pShaderWrapper, hash, L"gs", "bin", pClassLinkage, blob, { 0 }, infoText, true);
				LeaveCriticalSection(&G->mCriticalSection);
			}
		}
	}
	*ppGeometryShader = reinterpret_cast<ID3D11GeometryShader*>(pShaderWrapper);
	if (FAILED(hr))
		LogInfo("  failed to create shader = %x, handle = %p\n", hr, *ppGeometryShader);
	else
		LogInfo("  returns result = %x, handle = %p\n", hr, *ppGeometryShader);
	return hr;
}

STDMETHODIMP HackerDeviceDirectMode::CreatePixelShader(THIS_
	/* [annotation] */
	__in  const void *pShaderBytecode,
	/* [annotation] */
	__in  SIZE_T BytecodeLength,
	/* [annotation] */
	__in_opt  ID3D11ClassLinkage *pClassLinkage,
	/* [annotation] */
	__out_opt  ID3D11PixelShader **ppPixelShader)
{
	LogInfo("HackerDeviceDirectMode::CreatePixelShader called with BytecodeLength = %Iu, handle = %p, ClassLinkage = %p\n", BytecodeLength, pShaderBytecode, pClassLinkage);
	if (G->dm_auto_convergence > 0 || G->dm_hud_detection > 0) {
		return CreateShader<ID3D11PixelShader, HackerPixelShader, &ID3D11Device::CreatePixelShader, &HackerDeviceDirectMode::ProcessShaderNotFoundInShaderFixesPixel, &dm_shader_replacement_analysis_pixel, &HackerDeviceDirectMode::ReplaceShaderFromShaderFixesPixel, &HackerDeviceDirectMode::CreateOriginalPixelShader>
			(pShaderBytecode, BytecodeLength, pClassLinkage, ppPixelShader, L"ps", -1, &G->GP.GPPSShaderFixes);
	}
	else {
		return CreateShader<ID3D11PixelShader, HackerPixelShader, &ID3D11Device::CreatePixelShader, &HackerDeviceDirectMode::ProcessShaderNotFoundInShaderFixesPixel, &dm_shader_replacement_analysis, &HackerDeviceDirectMode::ReplaceShaderFromShaderFixesPixel, &HackerDeviceDirectMode::CreateOriginalPixelShader>
			(pShaderBytecode, BytecodeLength, pClassLinkage, ppPixelShader, L"ps", -1, &G->GP.GPPSShaderFixes);
	}
}

STDMETHODIMP HackerDeviceDirectMode::CreateHullShader(THIS_
	/* [annotation] */
	__in  const void *pShaderBytecode,
	/* [annotation] */
	__in  SIZE_T BytecodeLength,
	/* [annotation] */
	__in_opt  ID3D11ClassLinkage *pClassLinkage,
	/* [annotation] */
	__out_opt  ID3D11HullShader **ppHullShader)
{
	LogInfo("HackerDeviceDirectMode::CreateHullShader called with BytecodeLength = %Iu, handle = %p\n", BytecodeLength, pShaderBytecode);

	return CreateShader<ID3D11HullShader, HackerHullShader, &ID3D11Device::CreateHullShader, &HackerDeviceDirectMode::ProcessShaderNotFoundInShaderFixesHull, &dm_shader_replacement_analysis_rasterizer, &HackerDeviceDirectMode::ReplaceShaderFromShaderFixesHull, &HackerDeviceDirectMode::CreateOriginalHullShader>
			(pShaderBytecode, BytecodeLength, pClassLinkage, ppHullShader, L"hs", -1, &G->GP.GPHSShaderFixes);
}

STDMETHODIMP HackerDeviceDirectMode::CreateDomainShader(THIS_
	/* [annotation] */
	__in  const void *pShaderBytecode,
	/* [annotation] */
	__in  SIZE_T BytecodeLength,
	/* [annotation] */
	__in_opt  ID3D11ClassLinkage *pClassLinkage,
	/* [annotation] */
	__out_opt  ID3D11DomainShader **ppDomainShader)
{
	LogInfo("HackerDeviceDirectMode::CreateDomainShader called with BytecodeLength = %Iu, handle = %p\n", BytecodeLength, pShaderBytecode);

	return CreateShader<ID3D11DomainShader, HackerDomainShader, &ID3D11Device::CreateDomainShader, &HackerDeviceDirectMode::ProcessShaderNotFoundInShaderFixesDomain, &dm_shader_replacement_analysis_rasterizer, &HackerDeviceDirectMode::ReplaceShaderFromShaderFixesDomain, &HackerDeviceDirectMode::CreateOriginalDomainShader>
			(pShaderBytecode, BytecodeLength, pClassLinkage, ppDomainShader, L"ds", G->DX10DSCBNumber, &G->GP.GPDSShaderFixes);
}

STDMETHODIMP HackerDeviceDirectMode::CreateComputeShader(THIS_
	/* [annotation] */
	__in  const void *pShaderBytecode,
	/* [annotation] */
	__in  SIZE_T BytecodeLength,
	/* [annotation] */
	__in_opt  ID3D11ClassLinkage *pClassLinkage,
	/* [annotation] */
	__out_opt  ID3D11ComputeShader **ppComputeShader)
{
	LogInfo("HackerDeviceDirectMode::CreateComputeShader called with BytecodeLength = %Iu, handle = %p\n", BytecodeLength, pShaderBytecode);

	return CreateShader<ID3D11ComputeShader, HackerComputeShader, &ID3D11Device::CreateComputeShader, &HackerDeviceDirectMode::ProcessShaderNotFoundInShaderFixesCompute, &dm_shader_replacement_analysis, &HackerDeviceDirectMode::ReplaceShaderFromShaderFixesCompute, &HackerDeviceDirectMode::CreateOriginalComputeShader>
			(pShaderBytecode, BytecodeLength, pClassLinkage, ppComputeShader, L"cs", G->StereoParamsCBReg, &G->GP.GPCSShaderFixes);
}

STDMETHODIMP HackerDeviceDirectMode::CreateRasterizerState(THIS_
	/* [annotation] */
	__in const D3D11_RASTERIZER_DESC *pRasterizerDesc,
	/* [annotation] */
	__out_opt  ID3D11RasterizerState **ppRasterizerState)
{
	return mDeviceProxy->CreateRasterizerState(pRasterizerDesc, ppRasterizerState);
	//HRESULT hr;
	//D3D11_RASTERIZER_DESC origDesc;
	//if (pRasterizerDesc) {
	//	LogDebug("HackerDevice::CreateRasterizerState called with\n"
	//		"  FillMode = %d, CullMode = %d, DepthBias = %d, DepthBiasClamp = %f, SlopeScaledDepthBias = %f,\n"
	//		"  DepthClipEnable = %d, ScissorEnable = %d, MultisampleEnable = %d, AntialiasedLineEnable = %d\n",
	//		pRasterizerDesc->FillMode, pRasterizerDesc->CullMode, pRasterizerDesc->DepthBias, pRasterizerDesc->DepthBiasClamp,
	//		pRasterizerDesc->SlopeScaledDepthBias, pRasterizerDesc->DepthClipEnable, pRasterizerDesc->ScissorEnable,
	//		pRasterizerDesc->MultisampleEnable, pRasterizerDesc->AntialiasedLineEnable);
	//	origDesc = *pRasterizerDesc;
	//}

	//if (G->dm_auto_scissor_rect || (G->SCISSOR_DISABLE && pRasterizerDesc && pRasterizerDesc->ScissorEnable))
	//{
	//	LogDebug("  disabling scissor mode.\n");
	//	const_cast<D3D11_RASTERIZER_DESC*>(pRasterizerDesc)->ScissorEnable = FALSE;
	//}

	//hr = GetPassThroughOrigDevice1()->CreateRasterizerState(pRasterizerDesc, ppRasterizerState);
	//if (!FAILED(hr) && ppRasterizerState && *ppRasterizerState)
	//{
	//	if (G->gForceStereo == 2)
	//		*ppRasterizerState = new HackerRasterizerState(this, *ppRasterizerState, &origDesc);
	//	LogDebug("  ppRasterizerState = %p\n", *ppRasterizerState);
	//}

	//LogDebug("  returns result = %x\n", hr);
	//return hr;
}
STDMETHODIMP HackerDeviceDirectMode::CreateDeferredContext(THIS_
	UINT ContextFlags,
	/* [annotation] */
	__out_opt  ID3D11DeviceContext** ppDeferredContext)
{
	LogInfo("HackerDevice::CreateDeferredContext(%s@%p) called with flags = %#x, ptr:%p\n",
		type_name(this), this, ContextFlags, ppDeferredContext);

	HRESULT hr = GetPassThroughOrigDevice1()->CreateDeferredContext(ContextFlags, ppDeferredContext);
	if (FAILED(hr))
	{
		LogInfo("  failed result = %x for %p\n", hr, ppDeferredContext);
		return hr;
	}

	if (ppDeferredContext)
	{
		analyse_iunknown(*ppDeferredContext);
		ID3D11DeviceContext1* origContext1;
		HRESULT res = (*ppDeferredContext)->QueryInterface(IID_PPV_ARGS(&origContext1));
		if (FAILED(res))
			origContext1 = static_cast<ID3D11DeviceContext1*>(*ppDeferredContext);
		HackerContextDirectMode* hackerContext = HackerContextFactoryDM(GetPossiblyHookedOrigDevice1(), origContext1, UAVSlotCount);
		hackerContext->SetHackerDevice(this);
		hackerContext->Bind3DMigotoResources();

		if (G->enable_hooks & EnableHooks::DEFERRED_CONTEXTS)
			hackerContext->HookContext();
		else
			*ppDeferredContext = hackerContext;

		LogInfo("  created HackerContext(%s@%p) wrapper of %p\n", type_name(hackerContext), hackerContext, origContext1);
	}

	LogInfo("  returns result = %x for %p\n", hr, *ppDeferredContext);
	return hr;
}

STDMETHODIMP_(void) HackerDeviceDirectMode::GetImmediateContext(THIS_
	/* [annotation] */
	__out  ID3D11DeviceContext **ppImmediateContext)
{
	LogDebug("HackerDeviceDirectMode::GetImmediateContext(%s@%p) called with:%p\n",
		type_name(this), this, ppImmediateContext);

	if (ppImmediateContext == nullptr)
	{
		LogInfo("  *** no return possible, nullptr input.\n");
		return;
	}

	// XXX: We might need to add locking here if one thread can call
	// GetImmediateContext() while another calls Release on the same
	// immediate context. Thought this might have been necessary to
	// eliminate a race in Far Cry 4, but that turned out to be due to the
	// HackerContext not having a link back to the HackerDevice, and the
	// same device was not being accessed from multiple threads so there
	// was no race.

	// We still need to call the original function to make sure the reference counts are correct:
	GetPassThroughOrigDevice1()->GetImmediateContext(ppImmediateContext);

	// we can arrive here with no mHackerContext created if one was not
	// requested from CreateDevice/CreateDeviceFromSwapChain. In that case
	// we need to wrap the immediate context now:
	if (mHackerContextDM == nullptr)
	{
		LogInfo("*** HackerContext missing at HackerDevice::GetImmediateContext\n");

		analyse_iunknown(*ppImmediateContext);

		ID3D11DeviceContext1* origContext1;
		HRESULT res = (*ppImmediateContext)->QueryInterface(IID_PPV_ARGS(&origContext1));
		if (FAILED(res))
			origContext1 = static_cast<ID3D11DeviceContext1*>(*ppImmediateContext);
		mHackerContextDM = HackerContextFactoryDM(GetPossiblyHookedOrigDevice1(), origContext1, UAVSlotCount);
		mHackerContextDM->SetHackerDevice(this);
		mHackerContextDM->Bind3DMigotoResources();
		if (!G->constants_run)
			mHackerContextDM->InitIniParamsDM();
		if (G->enable_hooks & EnableHooks::IMMEDIATE_CONTEXT)
			mHackerContextDM->HookContext();
		LogInfo("  HackerContext %p created to wrap %p\n", mHackerContextDM, *ppImmediateContext);
	}
	else if (mHackerContextDM->GetPossiblyHookedOrigContext1() != *ppImmediateContext)
	{
		LogInfo("WARNING: mHackerContext %p found to be wrapping %p instead of %p at HackerDevice::GetImmediateContext!\n",
			mHackerContextDM, mHackerContextDM->GetPossiblyHookedOrigContext1(), *ppImmediateContext);
	}

	if (!(G->enable_hooks & EnableHooks::IMMEDIATE_CONTEXT))
		*ppImmediateContext = mHackerContextDM;
	LogDebug("  returns handle = %p\n", *ppImmediateContext);
}
STDMETHODIMP_(void) HackerDeviceDirectMode::GetImmediateContext1(
	/* [annotation] */
	_Out_  ID3D11DeviceContext1** ppImmediateContext)
{
	LogInfo("HackerDeviceDirectMode::GetImmediateContext1(%s@%p) called with:%p\n",
		type_name(this), this, ppImmediateContext);

	if (ppImmediateContext == nullptr)
	{
		LogInfo("  *** no return possible, nullptr input.\n");
		return;
	}

	// We still need to call the original function to make sure the reference counts are correct:
	GetPassThroughOrigDevice1()->GetImmediateContext1(ppImmediateContext);

	// we can arrive here with no mHackerContext created if one was not
	// requested from CreateDevice/CreateDeviceFromSwapChain. In that case
	// we need to wrap the immediate context now:
	if (mHackerContextDM == nullptr)
	{
		LogInfo("*** HackerContext1 missing at HackerDevice::GetImmediateContext1\n");

		analyse_iunknown(*ppImmediateContext);

		mHackerContextDM = HackerContextFactoryDM(GetPossiblyHookedOrigDevice1(), *ppImmediateContext, UAVSlotCount);
		mHackerContextDM->SetHackerDevice(this);
		LogInfo("  mHackerContext %p created to wrap %p\n", mHackerContextDM, *ppImmediateContext);
	}
	else if (mHackerContextDM->GetPossiblyHookedOrigContext1() != *ppImmediateContext)
	{
		LogInfo("WARNING: mHackerContext %p found to be wrapping %p instead of %p at HackerDevice::GetImmediateContext1!\n",
			mHackerContextDM, mHackerContextDM->GetPossiblyHookedOrigContext1(), *ppImmediateContext);
	}

	*ppImmediateContext = reinterpret_cast<ID3D11DeviceContext1*>(mHackerContextDM);
	LogInfo("  returns handle = %p\n", *ppImmediateContext);
}
STDMETHODIMP HackerDeviceDirectMode::CreateDeferredContext1(
	UINT ContextFlags,
	/* [annotation] */
	_Out_opt_  ID3D11DeviceContext1 **ppDeferredContext)
{
	LogInfo("HackerDeviceDirectMode::CreateDeferredContext1(%s@%p) called with flags = %#x, ptr:%p\n",
		type_name(this), this, ContextFlags, ppDeferredContext);

	HRESULT hr = GetPassThroughOrigDevice1()->CreateDeferredContext1(ContextFlags, ppDeferredContext);
	if (FAILED(hr))
	{
		LogInfo("  failed result = %x for %p\n", hr, ppDeferredContext);
		return hr;
	}

	if (ppDeferredContext)
	{
		analyse_iunknown(*ppDeferredContext);
		HackerContextDirectMode* hackerContext = HackerContextFactoryDM(GetPossiblyHookedOrigDevice1(), *ppDeferredContext, UAVSlotCount);
		hackerContext->SetHackerDevice(this);
		hackerContext->Bind3DMigotoResources();

		if (G->enable_hooks & EnableHooks::DEFERRED_CONTEXTS)
			hackerContext->HookContext();
		else
			*ppDeferredContext = hackerContext;

		LogInfo("  created HackerContext(%s@%p) wrapper of %p\n", type_name(hackerContext), hackerContext, *ppDeferredContext);
	}

	LogInfo("  returns result = %x for %p\n", hr, *ppDeferredContext);
	return hr;
}

STDMETHODIMP HackerDeviceDirectMode::CreateBlendState1(
	/* [annotation] */
	_In_  const D3D11_BLEND_DESC1 *pBlendStateDesc,
	/* [annotation] */
	_Out_opt_  ID3D11BlendState1 **ppBlendState)
{
	return HackerDevice::CreateBlendState1(pBlendStateDesc, ppBlendState);
}

STDMETHODIMP HackerDeviceDirectMode::CreateRasterizerState1(
	/* [annotation] */
	_In_  const D3D11_RASTERIZER_DESC1 *pRasterizerDesc,
	/* [annotation] */
	_Out_opt_  ID3D11RasterizerState1 **ppRasterizerState)
{
	return mDeviceProxy->CreateRasterizerState1(pRasterizerDesc, ppRasterizerState);
}

STDMETHODIMP HackerDeviceDirectMode::CreateDeviceContextState(
	UINT Flags,
	/* [annotation] */
	_In_reads_(FeatureLevels)  const D3D_FEATURE_LEVEL *pFeatureLevels,
	UINT FeatureLevels,
	UINT SDKVersion,
	REFIID EmulatedInterface,
	/* [annotation] */
	_Out_opt_  D3D_FEATURE_LEVEL *pChosenFeatureLevel,
	/* [annotation] */
	_Out_opt_  ID3DDeviceContextState **ppContextState)
{
	return HackerDevice::CreateDeviceContextState(Flags, pFeatureLevels, FeatureLevels, SDKVersion, EmulatedInterface, pChosenFeatureLevel, ppContextState);
}

STDMETHODIMP HackerDeviceDirectMode::OpenSharedResource1(
	/* [annotation] */
	_In_  HANDLE hResource,
	/* [annotation] */
	_In_  REFIID returnedInterface,
	/* [annotation] */
	_Out_  void **ppResource)
{
	return HackerDevice::OpenSharedResource1(hResource, returnedInterface, ppResource);
}

STDMETHODIMP HackerDeviceDirectMode::OpenSharedResourceByName(
	/* [annotation] */
	_In_  LPCWSTR lpName,
	/* [annotation] */
	_In_  DWORD dwDesiredAccess,
	/* [annotation] */
	_In_  REFIID returnedInterface,
	/* [annotation] */
	_Out_  void **ppResource)
{
	return HackerDevice::OpenSharedResourceByName(lpName, dwDesiredAccess, returnedInterface, ppResource);
}

HRESULT __stdcall HackerDeviceDirectMode::CreateBuffer(const D3D11_BUFFER_DESC* pDesc, const D3D11_SUBRESOURCE_DATA* pInitialData, ID3D11Buffer** ppBuffer, SurfaceCreateMode createMode)
{
	return mDeviceProxy->CreateBuffer(pDesc, pInitialData, ppBuffer, createMode);
}
HRESULT __stdcall HackerDeviceDirectMode::CreateTexture1D(const D3D11_TEXTURE1D_DESC* pDesc, const D3D11_SUBRESOURCE_DATA* pInitialData, ID3D11Texture1D** ppTexture1D, SurfaceCreateMode createMode)
{
	return mDeviceProxy->CreateTexture1D(pDesc, pInitialData, ppTexture1D, createMode);
}
HRESULT __stdcall HackerDeviceDirectMode::CreateTexture2D(const D3D11_TEXTURE2D_DESC* pDesc, const D3D11_SUBRESOURCE_DATA* pInitialData, ID3D11Texture2D** ppTexture2D, SurfaceCreateMode createMode)
{
	return mDeviceProxy->CreateTexture2D(pDesc, pInitialData, ppTexture2D, createMode);
}

HRESULT __stdcall HackerDeviceDirectMode::CreateTexture3D(const D3D11_TEXTURE3D_DESC* pDesc, const D3D11_SUBRESOURCE_DATA* pInitialData, ID3D11Texture3D** ppTexture3D, SurfaceCreateMode createMode)
{
	return mDeviceProxy->CreateTexture3D(pDesc, pInitialData, ppTexture3D, createMode);
}

HRESULT __stdcall HackerDeviceDirectMode::CreateVertexShader(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11VertexShader** ppVertexShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl)
{
	return mDeviceProxy->CreateVertexShader(pShaderBytecode, BytecodeLength, pClassLinkage, ppVertexShader, patch, fileName, pFileTime, hlsl);
}

HRESULT __stdcall HackerDeviceDirectMode::CreateGeometryShader(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11GeometryShader** ppGeometryShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl)
{
	return mDeviceProxy->CreateGeometryShader(pShaderBytecode, BytecodeLength, pClassLinkage, ppGeometryShader, patch, fileName, pFileTime, hlsl);
}

HRESULT __stdcall HackerDeviceDirectMode::CreatePixelShader(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11PixelShader** ppPixelShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl)
{
	return mDeviceProxy->CreatePixelShader(pShaderBytecode, BytecodeLength, pClassLinkage, ppPixelShader, patch, fileName, pFileTime, hlsl);
}

HRESULT __stdcall HackerDeviceDirectMode::CreateHullShader(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11HullShader** ppHullShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl)
{
	return mDeviceProxy->CreateHullShader(pShaderBytecode, BytecodeLength, pClassLinkage, ppHullShader, patch, fileName, pFileTime, hlsl);
}

HRESULT __stdcall HackerDeviceDirectMode::CreateDomainShader(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11DomainShader** ppDomainShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl)
{
	return mDeviceProxy->CreateDomainShader(pShaderBytecode, BytecodeLength, pClassLinkage, ppDomainShader, patch, fileName, pFileTime, hlsl);
}

HRESULT __stdcall HackerDeviceDirectMode::CreateComputeShader(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11ComputeShader** ppComputeShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl)
{
	return mDeviceProxy->CreateComputeShader(pShaderBytecode, BytecodeLength, pClassLinkage, ppComputeShader, patch, fileName, pFileTime, hlsl);
}
