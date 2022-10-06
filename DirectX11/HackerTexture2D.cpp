#include "HackerTexture2D.h"
#include "HackerDXGI.h"
#include "HackerShaderResourceView.h"
void HackerTexture2D::Delete()
{
	//ULONG ulRef = mOrigTexture2D->Release();
	//LogDebug("HackerTexture2D::Release counter=%d, this=%p\n", ulRef, this);

	//if (ulRef <= 0)
	//{
	//	/*if (m_stereo_marker)
	//		m_stereo_marker->Release();*/
	//		/*	if (m_intermediate_resolve)
	//				m_intermediate_resolve->Release();
	//			if (m_resolved)
	//				m_resolved->Release();*/
	LogDebug("HackerTexture2D::Delete this=%p\n", this);
	if (possibleDepthBuffer)
	{
		LogInfo("possibleDepthBuffer delete this=%p\n", this);
		EnterCriticalSectionPretty(&mHackerDevice->csDepthSources);
		//mHackerDevice->depth_sources.erase(this);
		auto it = std::find(mHackerDevice->depth_sources.begin(), mHackerDevice->depth_sources.end(), this);
		if (it != mHackerDevice->depth_sources.end()) { mHackerDevice->depth_sources.erase(it); }
		LeaveCriticalSection(&mHackerDevice->csDepthSources);
		if (mHackerDevice->depth_buffer == this)
			mHackerDevice->depth_buffer = nullptr;
		depthBufferCleanUp();
	}
	else if (G->auto_detect_depth_buffer){
		EnterCriticalSectionPretty(&mHackerDevice->mCSDeferredPossibleDepthBuffers);
		//mHackerDevice->mDeferredPossibleDepthBuffers.erase(this);
		auto it = std::find(mHackerDevice->mDeferredPossibleDepthBuffers.begin(), mHackerDevice->mDeferredPossibleDepthBuffers.end(), this);
		if (it != mHackerDevice->mDeferredPossibleDepthBuffers.end()) { mHackerDevice->mDeferredPossibleDepthBuffers.erase(it); }
		LeaveCriticalSection(&mHackerDevice->mCSDeferredPossibleDepthBuffers);
	}

	if (possibleGameResolution)
		mHackerDevice->PossibleGameResDepthStencilDeleted(orig_desc.Height, orig_desc.Width);
	
	if (m_possibly_stereo)
	{
		EnterCriticalSectionPretty(&mHackerDevice->mCSPossiblyStereoResources);
		auto it = std::find(mHackerDevice->mPossiblyStereoResources.begin(), mHackerDevice->mPossiblyStereoResources.end(), this);
		if (it != mHackerDevice->mPossiblyStereoResources.end()) { mHackerDevice->mPossiblyStereoResources.erase(it); }
		LeaveCriticalSection(&mHackerDevice->mCSPossiblyStereoResources);
	}

	//if (mHackerDevice->mHudDepthBuffer == this)
	//{
	//	EnterCriticalSectionPretty(&mHackerDevice->mHudDepthBuffersCS);
	//	mHackerDevice->mHudDepthBuffer = nullptr;
	//	mHackerDevice->mHudDepthBuffers.clear();
	//	mHackerDevice->mMaxHudDepthBufferCount = 0;
	//	LeaveCriticalSection(&mHackerDevice->mHudDepthBuffersCS);

	//}
	HackerResource::Delete();
	//EnterCriticalSectionPretty(&mHackerDevice->mCSPossiblyStereoResources);
	//std::vector<HackerResource*>::iterator it = std::find(mHackerDevice->mPossiblyStereoResources.begin(), mHackerDevice->mPossiblyStereoResources.end(), this);
	//if (it != mHackerDevice->mPossiblyStereoResources.end())
	//	mHackerDevice->mPossiblyStereoResources.erase(it);
	//LeaveCriticalSection(&mHackerDevice->mCSPossiblyStereoResources);
	delete this;
}
D3D11_COMPARISON_FUNC HackerTexture2D::depth_func()
{
	if (depth_func_this_frame) {
		LogInfo("depth func - %i\n", _depth_func);
		return _depth_func;
	}
	if (multiple_depth_funcs)
	{
		if (multiple_depth_funcs_next_frame)
		{
			UINT vertices_count = 0;
			D3D11_COMPARISON_FUNC func = D3D11_COMPARISON_ALWAYS;
			for (auto it = depth_info.multiple_depth_funcs.begin(); it != depth_info.multiple_depth_funcs.end(); ++it)
			{
				if (it->second.vertices_count >= vertices_count && mHackerDevice->depthFunc(it->first))//it->first != D3D11_COMPARISON_FUNC::D3D11_COMPARISON_ALWAYS && it->first != D3D11_COMPARISON_FUNC::D3D11_COMPARISON_NEVER)
				{
					func = it->first;
					vertices_count = it->second.vertices_count;
				}
			}
			if (!mHackerDevice->depthFunc(func)) {
				if (!mHackerDevice->depthFunc(_last_depth_func))
					_depth_func = mHackerDevice->_depthFunc;
				else
					_depth_func = _last_depth_func;
			}
			else
				_depth_func = func;
			_last_depth_func = _depth_func;
			last_calculated_depth_func = func;
		}
		else {
			if (!mHackerDevice->depthFunc(_last_depth_func))
				_depth_func = mHackerDevice->_depthFunc;
			else
				_depth_func = _last_depth_func;
			last_calculated_depth_func = _last_depth_func;
		}
		depth_func_this_frame = true;
		LogInfo("depth func - %i\n", _depth_func);
		return _depth_func;
	}
	if (!mHackerDevice->depthFunc(depth_info.last_depth_func)) {
		if (!mHackerDevice->depthFunc(_last_depth_func))
			_depth_func = mHackerDevice->_depthFunc;
		else
			_depth_func = _last_depth_func;
	}
	else
		_depth_func = depth_info.last_depth_func;
	depth_func_this_frame = true;
	last_calculated_depth_func = depth_info.last_depth_func;
	LogInfo("depth func - %i\n", _depth_func);
	return _depth_func;
}
void HackerTexture2D::depthBufferCleanUp()
{
	LogDebug("depthBufferCleanUp \n");

	if (depth_buffer_to_resolve_shader_resource) {
		depth_buffer_to_resolve_shader_resource->Release();
		mHackerDevice->migotoResourceCount--;
		depth_buffer_to_resolve_shader_resource = nullptr;
	}
	if (depth_buffer_resolved_unordered_access_view) {
		depth_buffer_resolved_unordered_access_view->Release();
		mHackerDevice->migotoResourceCount--;
		depth_buffer_resolved_unordered_access_view = nullptr;
	}

	if (depth_buffer_shader_resource) {
		depth_buffer_shader_resource->Release();
		mHackerDevice->migotoResourceCount--;
		depth_buffer_shader_resource = nullptr;
	}
	//if (hacker_depth_buffer_shader_resource_view)
	//{
	//	hacker_depth_buffer_shader_resource_view->Release();
	//	mHackerDevice->migotoResourceCount--;
	//	hacker_depth_buffer_shader_resource_view = nullptr;
	//	depth_buffer_shader_resource_view = nullptr;
	//}else 
	if (depth_buffer_shader_resource_view) {
		depth_buffer_shader_resource_view->Release();
		mHackerDevice->migotoResourceCount--;
		depth_buffer_shader_resource_view = nullptr;
	}

	if (depth_buffer_shader_resource_gameres) {
		depth_buffer_shader_resource_gameres->Release();
		mHackerDevice->migotoResourceCount--;
		depth_buffer_shader_resource_gameres = nullptr;
	}

	if (depth_buffer_shader_resource_view_gameres) {
		depth_buffer_shader_resource_view_gameres->Release();
		mHackerDevice->migotoResourceCount--;
		depth_buffer_shader_resource_view_gameres = nullptr;
	}
	//if (depth_buffer_resolved)
		//depth_buffer_resolved->Release();
	//if (hacker_depth_buffer_copied_by_game_shader_resource)
	//{
	//	hacker_depth_buffer_copied_by_game_shader_resource->Release();
	//	mHackerDevice->migotoResourceCount--;
	//	hacker_depth_buffer_copied_by_game_shader_resource = nullptr;
	//	depth_buffer_copied_by_game_shader_resource = nullptr;
	//}
	//else 
	if (depth_buffer_copied_by_game_shader_resource)
	{
		depth_buffer_copied_by_game_shader_resource->Release();
		mHackerDevice->migotoResourceCount--;
		depth_buffer_copied_by_game_shader_resource = nullptr;
	}
	//if (depth_buffer_resolved_by_game)
		//depth_buffer_resolved_by_game->Release();
	//if (depth_buffer_copied_by_game){
		//depth_buffer_copied_by_game->Release();
	if (depth_buffer_to_resolve) {
		depth_buffer_to_resolve->Release();
		mHackerDevice->migotoResourceCount--;
		depth_buffer_to_resolve = nullptr;
	}

	if (depth_buffer_resolved)
	{
		depth_buffer_resolved->Release();
		mHackerDevice->migotoResourceCount--;
		depth_buffer_resolved = nullptr;
	}


}
void HackerTexture2D::GetDepthBufferResource(ID3D11Resource** ppResource)
{
	ID3D11Resource* pResource;
	HRESULT hr;
	if (!depth_buffer_shader_resource_view)
		return;
	/*if (depth_buffer_copied_by_game_this_frame)
	{
		LogDebug("  depth_buffer_copied_by_game_this_frame\n");
		if (depth_buffer_copied_by_game_shader_resource)
		{
			LogDebug("  depth_buffer_copied_by_game_shader_resource\n");
			*ppResourceView = depth_buffer_copied_by_game_shader_resource;
		}
		else if (last_depth_buffer_copied_by_game_shader_resource)
		{
			LogDebug("  last_depth_buffer_copied_by_game_shader_resource\n");
			last_depth_buffer_copied_by_game_shader_resource->GetResource(&pResource);
			if (pResource == depth_buffer_copied_by_game) {
				depth_buffer_copied_by_game_shader_resource = last_depth_buffer_copied_by_game_shader_resource;
				if (!hacker_depth_buffer_copied_by_game_shader_resource)
					hacker_depth_buffer_copied_by_game_shader_resource = new HackerShaderResourceView(depth_buffer_copied_by_game_shader_resource, mHackerDevice, nullptr, nullptr, nullptr);
				*ppResource = depth_buffer_copied_by_game;
				*ppResourceView = hacker_depth_buffer_copied_by_game_shader_resource;
			}
			else {
				hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(depth_buffer_copied_by_game, &shader_res_desc, &depth_buffer_copied_by_game_shader_resource);
				if (FAILED(hr))
					LogDebug("  CreateShaderResourceView failed - %i\n", hr);
				if (hacker_depth_buffer_copied_by_game_shader_resource)
					hacker_depth_buffer_copied_by_game_shader_resource->Release();
				else
					last_depth_buffer_copied_by_game_shader_resource->Release();
				last_depth_buffer_copied_by_game_shader_resource = depth_buffer_copied_by_game_shader_resource;
				if (!hacker_depth_buffer_copied_by_game_shader_resource)
					hacker_depth_buffer_copied_by_game_shader_resource = new HackerShaderResourceView(depth_buffer_copied_by_game_shader_resource, mHackerDevice, nullptr, nullptr, nullptr);
				*ppResource = depth_buffer_copied_by_game;
				*ppResourceView = hacker_depth_buffer_copied_by_game_shader_resource;
			}
			pResource->Release();
		}
		else
		{
			hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(depth_buffer_copied_by_game, &shader_res_desc, &depth_buffer_copied_by_game_shader_resource);
			if (FAILED(hr))
				LogDebug("  CreateShaderResourceView failed - %i\n", hr);
			else
				mHackerDevice->migotoResourceCount++;
			last_depth_buffer_copied_by_game_shader_resource = depth_buffer_copied_by_game_shader_resource;
			if (!hacker_depth_buffer_copied_by_game_shader_resource)
				hacker_depth_buffer_copied_by_game_shader_resource = new HackerShaderResourceView(depth_buffer_copied_by_game_shader_resource, mHackerDevice, nullptr, nullptr, nullptr);
			*ppResource = depth_buffer_copied_by_game;
			*ppResourceView = hacker_depth_buffer_copied_by_game_shader_resource;
		}
		return;
	}*/
	if (depth_buffer_copied_this_frame)
	{
		if (orig_desc.Width != G->mResolutionInfo.width || orig_desc.Height != G->mResolutionInfo.height)
		{
			if (!depth_buffer_copied_this_frame_gameres)
			{
				if (depth_buffer_shader_resource_gameres)
				{
					D3D11_TEXTURE2D_DESC tex2DDesc;
					depth_buffer_shader_resource_gameres->GetDesc(&tex2DDesc);
					if (tex2DDesc.Width != G->mResolutionInfo.width || tex2DDesc.Height != G->mResolutionInfo.height)
					{
						depth_buffer_shader_resource_gameres->Release();
						depth_buffer_shader_resource_gameres = nullptr;
						mHackerDevice->migotoResourceCount--;
						if (depth_buffer_shader_resource_view_gameres)
						{
							depth_buffer_shader_resource_view_gameres->Release();
							depth_buffer_shader_resource_view_gameres = nullptr;
							mHackerDevice->migotoResourceCount--;
						}
					}
				}
				if (!depth_buffer_shader_resource_gameres)
				{
					D3D11_TEXTURE2D_DESC tex2DDesc;
					depth_buffer_shader_resource->GetDesc(&tex2DDesc);
					tex2DDesc.Width = G->mResolutionInfo.width;
					tex2DDesc.Height = G->mResolutionInfo.height;
					HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateTexture2D(&tex2DDesc, nullptr, &depth_buffer_shader_resource_gameres);
					if (!FAILED(hr))
						mHackerDevice->migotoResourceCount++;
					else
						LogDebug("Failed to create depth_buffer_shader_resource_gameres - %i \n", hr);
				}
				if (depth_buffer_shader_resource_gameres && !depth_buffer_shader_resource_view_gameres)
				{
					D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
					depth_buffer_shader_resource_view->GetDesc(&srvDesc);
					HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(depth_buffer_shader_resource_gameres, &srvDesc, &depth_buffer_shader_resource_view_gameres);
					if (!FAILED(hr))
						mHackerDevice->migotoResourceCount++;
					else
						LogDebug("Failed to create depth_buffer_shader_resource_view_gameres - %i \n", hr);
				}
				if (depth_buffer_shader_resource_gameres && depth_buffer_shader_resource_view_gameres)
				{
					D3D11_BOX src;
					src.left = 0;
					src.right = G->mResolutionInfo.width;
					src.top = 0;
					src.bottom = G->mResolutionInfo.height;
					src.front = 0;
					src.back = 1;
					ID3D11Resource* pDstResource;
					depth_buffer_shader_resource_view->GetResource(&pDstResource);
					mHackerDevice->GetPassThroughOrigContext1()->CopySubresourceRegion(depth_buffer_shader_resource_gameres, 0, 0, 0, 0, pDstResource, 0, &src);
					mHackerDevice->GetPassThroughOrigContext1()->CopySubresourceRegion(depth_buffer_shader_resource_gameres, 1, 0, 0, 0, pDstResource, 1, &src);
					*ppResource = depth_buffer_shader_resource_gameres;
					pDstResource->Release();
					depth_buffer_copied_this_frame_gameres = true;
					return;
				}
			}
			else 
			{
				*ppResource = depth_buffer_shader_resource_gameres;
				return;
			}
		}

		ID3D11Resource* pDstResource;
		depth_buffer_shader_resource_view->GetResource(&pDstResource);
		*ppResource = pDstResource;
		/*if (!hacker_depth_buffer_shader_resource_view)
			hacker_depth_buffer_shader_resource_view = new HackerShaderResourceView(depth_buffer_shader_resource_view, mHackerDevice, nullptr, nullptr, nullptr);
		*ppResourceView = hacker_depth_buffer_shader_resource_view;*/
		pDstResource->Release();
		return;
	}
	if (orig_desc.SampleDesc.Count > 1 && depth_buffer_to_resolve)
	{
		LogInfo("  depth_buffer_multisampled\n");
		LogInfo("  depth_buffer resolve\n");
		if (!depth_buffer_preserved_this_frame)
		{
			mHackerDevice->GetPassThroughOrigContext1()->CopyResource(depth_buffer_to_resolve, mOrigTexture2D);
		}
		D3D11_COMPARISON_FUNC func = mHackerDevice->_depthFunc;
		D3D11_TEXTURE2D_DESC desc;
		mOrigTexture2D->GetDesc(&desc);
		//if (func == D3D11_COMPARISON_GREATER || func == D3D11_COMPARISON_GREATER_EQUAL)
		//	mHackerDevice->ResolveTex2DMax(&desc, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view);
		//else
		//	mHackerDevice->ResolveTex2DMin(&desc, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view);
		if (desc.ArraySize > 1)
		{
			if (func == D3D11_COMPARISON_GREATER || func == D3D11_COMPARISON_GREATER_EQUAL)
				mHackerDevice->ResolveTex2D(mHackerDevice->mResolveShaderArrayMax, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view, desc.Width, desc.Height);
			else
				mHackerDevice->ResolveTex2D(mHackerDevice->mResolveShaderArrayMin, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view, desc.Width, desc.Height);
		}
		else {
			if (func == D3D11_COMPARISON_GREATER || func == D3D11_COMPARISON_GREATER_EQUAL)
				mHackerDevice->ResolveTex2D(mHackerDevice->mResolveShaderMax, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view, desc.Width, desc.Height);
			else
				mHackerDevice->ResolveTex2D(mHackerDevice->mResolveShaderMin, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view, desc.Width, desc.Height);
		}
		depth_buffer_copied_this_frame = true;
		if (orig_desc.Width != G->mResolutionInfo.width || orig_desc.Height != G->mResolutionInfo.height)
		{
			if (depth_buffer_shader_resource_gameres)
			{
				D3D11_TEXTURE2D_DESC tex2DDesc;
				depth_buffer_shader_resource_gameres->GetDesc(&tex2DDesc);
				if (tex2DDesc.Width != G->mResolutionInfo.width || tex2DDesc.Height != G->mResolutionInfo.height)
				{
					depth_buffer_shader_resource_gameres->Release();
					depth_buffer_shader_resource_gameres = nullptr;
					mHackerDevice->migotoResourceCount--;
					if (depth_buffer_shader_resource_view_gameres)
					{
						depth_buffer_shader_resource_view_gameres->Release();
						depth_buffer_shader_resource_view_gameres = nullptr;
						mHackerDevice->migotoResourceCount--;
					}
				}
			}
			if (!depth_buffer_shader_resource_gameres)
			{
				D3D11_TEXTURE2D_DESC tex2DDesc;
				depth_buffer_shader_resource->GetDesc(&tex2DDesc);
				tex2DDesc.Width = G->mResolutionInfo.width;
				tex2DDesc.Height = G->mResolutionInfo.height;
				HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateTexture2D(&tex2DDesc, nullptr, &depth_buffer_shader_resource_gameres);
				if (!FAILED(hr))
					mHackerDevice->migotoResourceCount++;
				else
					LogDebug("Failed to create depth_buffer_shader_resource_gameres - %i \n", hr);
			}
			if (depth_buffer_shader_resource_gameres && !depth_buffer_shader_resource_view_gameres)
			{
				D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
				depth_buffer_shader_resource_view->GetDesc(&srvDesc);
				HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(depth_buffer_shader_resource_gameres, &srvDesc, &depth_buffer_shader_resource_view_gameres);
				if (!FAILED(hr))
					mHackerDevice->migotoResourceCount++;
				else
					LogDebug("Failed to create depth_buffer_shader_resource_view_gameres - %i \n", hr);
			}
			if (depth_buffer_shader_resource_gameres && depth_buffer_shader_resource_view_gameres)
			{
				D3D11_BOX src;
				src.left = 0;
				src.right = G->mResolutionInfo.width;
				src.top = 0;
				src.bottom = G->mResolutionInfo.height;
				src.front = 0;
				src.back = 1;
				mHackerDevice->GetPassThroughOrigContext1()->CopySubresourceRegion(depth_buffer_shader_resource_gameres, 0, 0, 0, 0, depth_buffer_shader_resource, 0, &src);
				mHackerDevice->GetPassThroughOrigContext1()->CopySubresourceRegion(depth_buffer_shader_resource_gameres, 1, 0, 0, 0, depth_buffer_shader_resource, 1, &src);
				*ppResource = depth_buffer_shader_resource_gameres;
				depth_buffer_copied_this_frame_gameres = true;
			}
			else
				*ppResource = depth_buffer_resolved;
		}
		else
			*ppResource = depth_buffer_resolved;
		
		//if (!hacker_depth_buffer_shader_resource_view)
		//	hacker_depth_buffer_shader_resource_view = new HackerShaderResourceView(depth_buffer_shader_resource_view, mHackerDevice, nullptr, nullptr, nullptr);
		//*ppResourceView = hacker_depth_buffer_shader_resource_view;
		return;
	}
	LogInfo("  depth_buffer copy\n");
	ID3D11Resource* pDstResource;
	depth_buffer_shader_resource_view->GetResource(&pDstResource);
	mHackerDevice->GetPassThroughOrigContext1()->CopyResource(pDstResource, mOrigTexture2D);
	depth_buffer_copied_this_frame = true;

	if (orig_desc.Width != G->mResolutionInfo.width || orig_desc.Height != G->mResolutionInfo.height)
	{
		if (depth_buffer_shader_resource_gameres)
		{
			D3D11_TEXTURE2D_DESC tex2DDesc;
			depth_buffer_shader_resource_gameres->GetDesc(&tex2DDesc);
			if (tex2DDesc.Width != G->mResolutionInfo.width || tex2DDesc.Height != G->mResolutionInfo.height)
			{
				depth_buffer_shader_resource_gameres->Release();
				depth_buffer_shader_resource_gameres = nullptr;
				mHackerDevice->migotoResourceCount--;
				if (depth_buffer_shader_resource_view_gameres)
				{
					depth_buffer_shader_resource_view_gameres->Release();
					depth_buffer_shader_resource_view_gameres = nullptr;
					mHackerDevice->migotoResourceCount--;
				}
			}
		}
		if (!depth_buffer_shader_resource_gameres)
		{
			D3D11_TEXTURE2D_DESC tex2DDesc;
			depth_buffer_shader_resource->GetDesc(&tex2DDesc);
			tex2DDesc.Width = G->mResolutionInfo.width;
			tex2DDesc.Height = G->mResolutionInfo.height;
			HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateTexture2D(&tex2DDesc, nullptr, &depth_buffer_shader_resource_gameres);
			if (!FAILED(hr))
				mHackerDevice->migotoResourceCount++;
			else
				LogDebug("Failed to create depth_buffer_shader_resource_gameres - %i \n", hr);
		}
		if (depth_buffer_shader_resource_gameres && !depth_buffer_shader_resource_view_gameres)
		{
			D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
			depth_buffer_shader_resource_view->GetDesc(&srvDesc);
			HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(depth_buffer_shader_resource_gameres, &srvDesc, &depth_buffer_shader_resource_view_gameres);
			if (!FAILED(hr))
				mHackerDevice->migotoResourceCount++;
			else
				LogDebug("Failed to create depth_buffer_shader_resource_view_gameres - %i \n", hr);
		}
		if (depth_buffer_shader_resource_gameres && depth_buffer_shader_resource_view_gameres)
		{
			D3D11_BOX src;
			src.left = 0;
			src.right = G->mResolutionInfo.width;
			src.top = 0;
			src.bottom = G->mResolutionInfo.height;
			src.front = 0;
			src.back = 1;
			mHackerDevice->GetPassThroughOrigContext1()->CopySubresourceRegion(depth_buffer_shader_resource_gameres, 0, 0, 0, 0, pDstResource, 0, &src);
			mHackerDevice->GetPassThroughOrigContext1()->CopySubresourceRegion(depth_buffer_shader_resource_gameres, 1, 0, 0, 0, pDstResource, 1, &src);
			*ppResource = depth_buffer_shader_resource_gameres;
			pDstResource->Release();
			depth_buffer_copied_this_frame_gameres = true;
			return;
		}
	}

	*ppResource = pDstResource;
	/*if (!hacker_depth_buffer_shader_resource_view)
		hacker_depth_buffer_shader_resource_view = new HackerShaderResourceView(depth_buffer_shader_resource_view, mHackerDevice, nullptr, nullptr, nullptr);
	*ppResourceView = hacker_depth_buffer_shader_resource_view;*/
	pDstResource->Release();
}
void HackerTexture2D::GetDepthBufferSRV(ID3D11ShaderResourceView ** ppResourceView)
{
	ID3D11Resource *pResource;
	HRESULT hr;
	if (!depth_buffer_shader_resource_view)
		return;
	if (depth_buffer_copied_by_game_this_frame)
	{
		LogInfo("  depth_buffer_copied_by_game_this_frame\n");
		if (depth_buffer_copied_by_game_shader_resource)
		{
			LogInfo("  depth_buffer_copied_by_game_shader_resource\n");
			*ppResourceView = depth_buffer_copied_by_game_shader_resource;
		}
		else if (last_depth_buffer_copied_by_game_shader_resource)
		{
			LogInfo("  last_depth_buffer_copied_by_game_shader_resource\n");
			last_depth_buffer_copied_by_game_shader_resource->GetResource(&pResource);
			if (pResource == depth_buffer_copied_by_game) {
				depth_buffer_copied_by_game_shader_resource = last_depth_buffer_copied_by_game_shader_resource;
				*ppResourceView = depth_buffer_copied_by_game_shader_resource;
			}
			else {
				hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(depth_buffer_copied_by_game, &shader_res_desc, &depth_buffer_copied_by_game_shader_resource);
				if (FAILED(hr))
					LogInfo("  CreateShaderResourceView failed - %i\n", hr);
				last_depth_buffer_copied_by_game_shader_resource->Release();
				last_depth_buffer_copied_by_game_shader_resource = depth_buffer_copied_by_game_shader_resource;
				*ppResourceView = depth_buffer_copied_by_game_shader_resource;
			}
			pResource->Release();
		}
		else
		{
			hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(depth_buffer_copied_by_game, &shader_res_desc, &depth_buffer_copied_by_game_shader_resource);
			if (FAILED(hr))
				LogInfo("  CreateShaderResourceView failed - %i\n", hr);
			else
				mHackerDevice->migotoResourceCount++;
			last_depth_buffer_copied_by_game_shader_resource = depth_buffer_copied_by_game_shader_resource;
			*ppResourceView = depth_buffer_copied_by_game_shader_resource;
		}
		return;
	}
	if (depth_buffer_copied_this_frame)
	{
		if (orig_desc.Width != G->mResolutionInfo.width || orig_desc.Height != G->mResolutionInfo.height)
		{
			if (!depth_buffer_copied_this_frame_gameres)
			{
				if (depth_buffer_shader_resource_gameres)
				{
					D3D11_TEXTURE2D_DESC tex2DDesc;
					depth_buffer_shader_resource_gameres->GetDesc(&tex2DDesc);
					if (tex2DDesc.Width != G->mResolutionInfo.width || tex2DDesc.Height != G->mResolutionInfo.height)
					{
						depth_buffer_shader_resource_gameres->Release();
						depth_buffer_shader_resource_gameres = nullptr;
						mHackerDevice->migotoResourceCount--;
						if (depth_buffer_shader_resource_view_gameres)
						{
							depth_buffer_shader_resource_view_gameres->Release();
							depth_buffer_shader_resource_view_gameres = nullptr;
							mHackerDevice->migotoResourceCount--;
						}
					}
				}
				if (!depth_buffer_shader_resource_gameres)
				{
					D3D11_TEXTURE2D_DESC tex2DDesc;
					depth_buffer_shader_resource->GetDesc(&tex2DDesc);
					tex2DDesc.Width = G->mResolutionInfo.width;
					tex2DDesc.Height = G->mResolutionInfo.height;
					HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateTexture2D(&tex2DDesc, nullptr, &depth_buffer_shader_resource_gameres);
					if (!FAILED(hr))
						mHackerDevice->migotoResourceCount++;
					else
						LogDebug("Failed to create depth_buffer_shader_resource_gameres - %i \n", hr);
				}
				if (depth_buffer_shader_resource_gameres && !depth_buffer_shader_resource_view_gameres)
				{
					D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
					depth_buffer_shader_resource_view->GetDesc(&srvDesc);
					HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(depth_buffer_shader_resource_gameres, &srvDesc, &depth_buffer_shader_resource_view_gameres);
					if (!FAILED(hr))
						mHackerDevice->migotoResourceCount++;
					else
						LogDebug("Failed to create depth_buffer_shader_resource_view_gameres - %i \n", hr);
				}
				if (depth_buffer_shader_resource_gameres && depth_buffer_shader_resource_view_gameres)
				{
					D3D11_BOX src;
					src.left = 0;
					src.right = G->mResolutionInfo.width;
					src.top = 0;
					src.bottom = G->mResolutionInfo.height;
					src.front = 0;
					src.back = 1;
					ID3D11Resource* pDstResource;
					depth_buffer_shader_resource_view->GetResource(&pDstResource);
					mHackerDevice->GetPassThroughOrigContext1()->CopySubresourceRegion(depth_buffer_shader_resource_gameres, 0, 0, 0, 0, pDstResource, 0, &src);
					mHackerDevice->GetPassThroughOrigContext1()->CopySubresourceRegion(depth_buffer_shader_resource_gameres, 1, 0, 0, 0, pDstResource, 1, &src);
					*ppResourceView = depth_buffer_shader_resource_view_gameres;
					pDstResource->Release();
					depth_buffer_copied_this_frame_gameres = true;
					return;
				}
			}
			else
			{
				*ppResourceView = depth_buffer_shader_resource_view_gameres;
				return;
			}
		}
		*ppResourceView = depth_buffer_shader_resource_view;
		return;
	}
	//ID3D11Resource *pSrcResource;
	if (orig_desc.SampleDesc.Count > 1 && depth_buffer_to_resolve)
	{
		LogInfo("  depth_buffer_multisampled\n");
		LogInfo("  depth_buffer resolve\n");
		if (!depth_buffer_preserved_this_frame)
		{
			//GetResource(&pSrcResource);
			mHackerDevice->GetPassThroughOrigContext1()->CopyResource(depth_buffer_to_resolve, mOrigTexture2D);
			//pSrcResource->Release();
		}
		D3D11_COMPARISON_FUNC func = mHackerDevice->_depthFunc;// depth_func();
		//D3D11_DEPTH_STENCIL_VIEW_DESC desc;
		//mOrigDepthStencilView->GetDesc(&desc);
		D3D11_TEXTURE2D_DESC desc;
		mOrigTexture2D->GetDesc(&desc);
		//if (func == D3D11_COMPARISON_GREATER || func == D3D11_COMPARISON_GREATER_EQUAL)
		//	mHackerDevice->ResolveTex2DMax(&desc, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view);
		//else
		//	mHackerDevice->ResolveTex2DMin(&desc, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view);

		if (desc.ArraySize > 1)
		{
			if (func == D3D11_COMPARISON_GREATER || func == D3D11_COMPARISON_GREATER_EQUAL)
				mHackerDevice->ResolveTex2D(mHackerDevice->mResolveShaderArrayMax, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view, desc.Width, desc.Height);
			else
				mHackerDevice->ResolveTex2D(mHackerDevice->mResolveShaderArrayMin, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view, desc.Width, desc.Height);
		}
		else {
			if (func == D3D11_COMPARISON_GREATER || func == D3D11_COMPARISON_GREATER_EQUAL)
				mHackerDevice->ResolveTex2D(mHackerDevice->mResolveShaderMax, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view, desc.Width, desc.Height);
			else
				mHackerDevice->ResolveTex2D(mHackerDevice->mResolveShaderMin, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view, desc.Width, desc.Height);
		}
		depth_buffer_copied_this_frame = true;
		if (orig_desc.Width != G->mResolutionInfo.width || orig_desc.Height != G->mResolutionInfo.height)
		{
			if (depth_buffer_shader_resource_gameres)
			{
				D3D11_TEXTURE2D_DESC tex2DDesc;
				depth_buffer_shader_resource_gameres->GetDesc(&tex2DDesc);
				if (tex2DDesc.Width != G->mResolutionInfo.width || tex2DDesc.Height != G->mResolutionInfo.height)
				{
					depth_buffer_shader_resource_gameres->Release();
					depth_buffer_shader_resource_gameres = nullptr;
					mHackerDevice->migotoResourceCount--;
					if (depth_buffer_shader_resource_view_gameres)
					{
						depth_buffer_shader_resource_view_gameres->Release();
						depth_buffer_shader_resource_view_gameres = nullptr;
						mHackerDevice->migotoResourceCount--;
					}
				}
			}
			if (!depth_buffer_shader_resource_gameres)
			{
				D3D11_TEXTURE2D_DESC tex2DDesc;
				depth_buffer_shader_resource->GetDesc(&tex2DDesc);
				tex2DDesc.Width = G->mResolutionInfo.width;
				tex2DDesc.Height = G->mResolutionInfo.height;
				HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateTexture2D(&tex2DDesc, nullptr, &depth_buffer_shader_resource_gameres);
				if (!FAILED(hr))
					mHackerDevice->migotoResourceCount++;
				else
					LogDebug("Failed to create depth_buffer_shader_resource_gameres - %i \n", hr);
			}
			if (depth_buffer_shader_resource_gameres && !depth_buffer_shader_resource_view_gameres)
			{
				D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
				depth_buffer_shader_resource_view->GetDesc(&srvDesc);
				HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(depth_buffer_shader_resource_gameres, &srvDesc, &depth_buffer_shader_resource_view_gameres);
				if (!FAILED(hr))
					mHackerDevice->migotoResourceCount++;
				else
					LogDebug("Failed to create depth_buffer_shader_resource_view_gameres - %i \n", hr);
			}
			if (depth_buffer_shader_resource_gameres && depth_buffer_shader_resource_view_gameres)
			{
				D3D11_BOX src;
				src.left = 0;
				src.right = G->mResolutionInfo.width;
				src.top = 0;
				src.bottom = G->mResolutionInfo.height;
				src.front = 0;
				src.back = 1;
				mHackerDevice->GetPassThroughOrigContext1()->CopySubresourceRegion(depth_buffer_shader_resource_gameres, 0, 0, 0, 0, depth_buffer_shader_resource, 0, &src);
				mHackerDevice->GetPassThroughOrigContext1()->CopySubresourceRegion(depth_buffer_shader_resource_gameres, 1, 0, 0, 0, depth_buffer_shader_resource, 1, &src);
				*ppResourceView = depth_buffer_shader_resource_view_gameres;
				depth_buffer_copied_this_frame_gameres = true;
			}else
				*ppResourceView = depth_buffer_shader_resource_view;
		}else
			*ppResourceView = depth_buffer_shader_resource_view;
		return;
	}
	LogInfo("  depth_buffer copy\n");
	depth_buffer_copied_this_frame = true;
	ID3D11Resource* pDstResource;
	//mOrigDepthStencilView->GetResource(&pSrcResource);
	depth_buffer_shader_resource_view->GetResource(&pDstResource);
	//LogDebug("blah1 -%p, %p, %p \n", mHackerDevice->GetPassThroughOrigContext1(), pDstResource, mOrigTexture2D);
	mHackerDevice->GetPassThroughOrigContext1()->CopyResource(pDstResource, mOrigTexture2D);
	//LogDebug("blah2 \n");

	if (orig_desc.Width != G->mResolutionInfo.width || orig_desc.Height != G->mResolutionInfo.height)
	{
		if (depth_buffer_shader_resource_gameres)
		{
			D3D11_TEXTURE2D_DESC tex2DDesc;
			depth_buffer_shader_resource_gameres->GetDesc(&tex2DDesc);
			if (tex2DDesc.Width != G->mResolutionInfo.width || tex2DDesc.Height != G->mResolutionInfo.height)
			{
				depth_buffer_shader_resource_gameres->Release();
				depth_buffer_shader_resource_gameres = nullptr;
				mHackerDevice->migotoResourceCount--;
				if (depth_buffer_shader_resource_view_gameres)
				{
					depth_buffer_shader_resource_view_gameres->Release();
					depth_buffer_shader_resource_view_gameres = nullptr;
					mHackerDevice->migotoResourceCount--;
				}
			}
		}

		if (!depth_buffer_shader_resource_gameres)
		{
			D3D11_TEXTURE2D_DESC tex2DDesc;
			depth_buffer_shader_resource->GetDesc(&tex2DDesc);
			tex2DDesc.Width = G->mResolutionInfo.width;
			tex2DDesc.Height = G->mResolutionInfo.height;
			HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateTexture2D(&tex2DDesc, nullptr, &depth_buffer_shader_resource_gameres);
			if (!FAILED(hr))
				mHackerDevice->migotoResourceCount++;
			else
				LogDebug("Failed to create depth_buffer_shader_resource_gameres - %i \n", hr);
		}
		if (depth_buffer_shader_resource_gameres && !depth_buffer_shader_resource_view_gameres)
		{
			D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
			depth_buffer_shader_resource_view->GetDesc(&srvDesc);
			HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(depth_buffer_shader_resource_gameres, &srvDesc, &depth_buffer_shader_resource_view_gameres);
			if (!FAILED(hr))
				mHackerDevice->migotoResourceCount++;
			else
				LogDebug("Failed to create depth_buffer_shader_resource_view_gameres - %i \n", hr);
		}
		if (depth_buffer_shader_resource_gameres && depth_buffer_shader_resource_view_gameres)
		{
			D3D11_BOX src;
			src.left = 0;
			src.right = G->mResolutionInfo.width;
			src.top = 0;
			src.bottom = G->mResolutionInfo.height;
			src.front = 0;
			src.back = 1;
			mHackerDevice->GetPassThroughOrigContext1()->CopySubresourceRegion(depth_buffer_shader_resource_gameres, 0, 0, 0, 0, pDstResource, 0, &src);
			mHackerDevice->GetPassThroughOrigContext1()->CopySubresourceRegion(depth_buffer_shader_resource_gameres, 1, 0, 0, 0, pDstResource, 1, &src);
			*ppResourceView = depth_buffer_shader_resource_view_gameres;
			pDstResource->Release();
			depth_buffer_copied_this_frame_gameres = true;
			return;
		}
	}
	*ppResourceView = depth_buffer_shader_resource_view;
	//pSrcResource->Release();
	pDstResource->Release();
}
//void HackerTexture2D::GetDepthBufferSRV(HackerShaderResourceView** ppResourceView)
//{
//	ID3D11Resource* pResource;
//	HRESULT hr;
//	if (!depth_buffer_shader_resource_view)
//		return;
//	if (depth_buffer_copied_by_game_this_frame)
//	{
//		LogDebug("  depth_buffer_copied_by_game_this_frame\n");
//		if (depth_buffer_copied_by_game_shader_resource)
//		{
//			LogDebug("  depth_buffer_copied_by_game_shader_resource\n");
//			if (!hacker_depth_buffer_copied_by_game_shader_resource)
//				hacker_depth_buffer_copied_by_game_shader_resource = new HackerShaderResourceView(depth_buffer_copied_by_game_shader_resource, mHackerDevice, nullptr, nullptr, nullptr);
//			*ppResourceView = hacker_depth_buffer_copied_by_game_shader_resource;
//		}
//		else if (last_depth_buffer_copied_by_game_shader_resource)
//		{
//			LogDebug("  last_depth_buffer_copied_by_game_shader_resource\n");
//			last_depth_buffer_copied_by_game_shader_resource->GetResource(&pResource);
//			if (pResource == depth_buffer_copied_by_game) {
//				depth_buffer_copied_by_game_shader_resource = last_depth_buffer_copied_by_game_shader_resource;
//				if (!hacker_depth_buffer_copied_by_game_shader_resource)
//					hacker_depth_buffer_copied_by_game_shader_resource = new HackerShaderResourceView(depth_buffer_copied_by_game_shader_resource, mHackerDevice, nullptr, nullptr, nullptr);
//				*ppResourceView = hacker_depth_buffer_copied_by_game_shader_resource;
//			}
//			else {
//				hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(depth_buffer_copied_by_game, &shader_res_desc, &depth_buffer_copied_by_game_shader_resource);
//				if (FAILED(hr))
//					LogDebug("  CreateShaderResourceView failed - %i\n", hr);
//				if (hacker_depth_buffer_copied_by_game_shader_resource)
//					hacker_depth_buffer_copied_by_game_shader_resource->Release();
//				else
//					last_depth_buffer_copied_by_game_shader_resource->Release();
//				last_depth_buffer_copied_by_game_shader_resource = depth_buffer_copied_by_game_shader_resource;
//				if (!hacker_depth_buffer_copied_by_game_shader_resource)
//					hacker_depth_buffer_copied_by_game_shader_resource = new HackerShaderResourceView(depth_buffer_copied_by_game_shader_resource, mHackerDevice, nullptr, nullptr, nullptr);
//				*ppResourceView = hacker_depth_buffer_copied_by_game_shader_resource;
//			}
//			pResource->Release();
//		}
//		else
//		{
//			hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(depth_buffer_copied_by_game, &shader_res_desc, &depth_buffer_copied_by_game_shader_resource);
//			if (FAILED(hr))
//				LogDebug("  CreateShaderResourceView failed - %i\n", hr);
//			else
//				mHackerDevice->migotoResourceCount++;
//			last_depth_buffer_copied_by_game_shader_resource = depth_buffer_copied_by_game_shader_resource;
//			if (!hacker_depth_buffer_copied_by_game_shader_resource)
//				hacker_depth_buffer_copied_by_game_shader_resource = new HackerShaderResourceView(depth_buffer_copied_by_game_shader_resource, mHackerDevice, nullptr, nullptr, nullptr);
//			*ppResourceView = hacker_depth_buffer_copied_by_game_shader_resource;
//		}
//		return;
//	}
//	if (depth_buffer_copied_this_frame)
//	{
//		if (!hacker_depth_buffer_shader_resource_view)
//			hacker_depth_buffer_shader_resource_view = new HackerShaderResourceView(depth_buffer_shader_resource_view, mHackerDevice, nullptr, nullptr, nullptr);
//		*ppResourceView = hacker_depth_buffer_shader_resource_view;
//		return;
//	}
//	//ID3D11Resource *pSrcResource;
//	if (orig_desc.SampleDesc.Count > 1 && depth_buffer_to_resolve)
//	{
//		LogDebug("  depth_buffer_multisampled\n");
//		LogDebug("  depth_buffer resolve\n");
//		if (!depth_buffer_preserved_this_frame)
//		{
//			//GetResource(&pSrcResource);
//			mHackerDevice->GetPassThroughOrigContext1()->CopyResource(depth_buffer_to_resolve, mOrigTexture2D);
//			//pSrcResource->Release();
//		}
//		D3D11_COMPARISON_FUNC func = mHackerDevice->_depthFunc;// depth_func();
//		//D3D11_DEPTH_STENCIL_VIEW_DESC desc;
//		//mOrigDepthStencilView->GetDesc(&desc);
//		D3D11_TEXTURE2D_DESC desc;
//		mOrigTexture2D->GetDesc(&desc);
//		if (desc.ArraySize > 1)
//		{
//			if (func == D3D11_COMPARISON_GREATER || func == D3D11_COMPARISON_GREATER_EQUAL)
//				mHackerDevice->ResolveResource(mHackerDevice->mResolveShaderArrayMax, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view);
//			else
//				mHackerDevice->ResolveResource(mHackerDevice->mResolveShaderArrayMin, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view);
//		}
//		else {
//			if (func == D3D11_COMPARISON_GREATER || func == D3D11_COMPARISON_GREATER_EQUAL)
//				mHackerDevice->ResolveResource(mHackerDevice->mResolveShaderMax, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view);
//			else
//				mHackerDevice->ResolveResource(mHackerDevice->mResolveShaderMin, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view);
//		}
//		depth_buffer_copied_this_frame = true;
//		if (!hacker_depth_buffer_shader_resource_view)
//			hacker_depth_buffer_shader_resource_view = new HackerShaderResourceView(depth_buffer_shader_resource_view, mHackerDevice, nullptr, nullptr, nullptr);
//		*ppResourceView = hacker_depth_buffer_shader_resource_view;
//		return;
//	}
//	LogDebug("  depth_buffer copy\n");
//	ID3D11Resource* pDstResource;
//	//mOrigDepthStencilView->GetResource(&pSrcResource);
//	depth_buffer_shader_resource_view->GetResource(&pDstResource);
//	mHackerDevice->GetPassThroughOrigContext1()->CopyResource(pDstResource, mOrigTexture2D);
//	depth_buffer_copied_this_frame = true;
//	if (!hacker_depth_buffer_shader_resource_view)
//		hacker_depth_buffer_shader_resource_view = new HackerShaderResourceView(depth_buffer_shader_resource_view, mHackerDevice, nullptr, nullptr, nullptr);
//	*ppResourceView = hacker_depth_buffer_shader_resource_view;
//	pDstResource->Release();
//}
//void HackerTexture2D::GetDepthBufferViewAndResource(ID3D11ShaderResourceView** ppResourceView, ID3D11Resource** ppTexture)
//{
//	mOrigTexture2D->AddRef();
//	*ppTexture = this;
//	HackerShaderResourceView* pSRV = nullptr;
//	GetDepthBufferSRV(&pSRV);
//	if (pSRV)
//		pSRV->mOrigShaderResourceView->AddRef();
//	*ppResourceView = pSRV;
//	//ID3D11Resource *pResource;
//	//HRESULT hr;
//	//if (!depth_buffer_shader_resource_view)
//	//	return;
//	//if (depth_buffer_copied_by_game_this_frame)
//	//{
//	//	LogDebug("  depth_buffer_copied_by_game_this_frame\n");
//	//	if (depth_buffer_copied_by_game_shader_resource)
//	//	{
//	//		LogDebug("  depth_buffer_copied_by_game_shader_resource\n");
//	//		*ppTexture = depth_buffer_copied_by_game;
//	//		*ppResourceView = depth_buffer_copied_by_game_shader_resource;
//	//		(*ppTexture)->AddRef();
//	//		(*ppResourceView)->AddRef();
//	//	}
//	//	else if (last_depth_buffer_copied_by_game_shader_resource)
//	//	{
//	//		LogDebug("  last_depth_buffer_copied_by_game_shader_resource\n");
//	//		last_depth_buffer_copied_by_game_shader_resource->GetResource(&pResource);
//	//		if (pResource == depth_buffer_copied_by_game) {
//	//			depth_buffer_copied_by_game_shader_resource = last_depth_buffer_copied_by_game_shader_resource;
//	//			*ppTexture = depth_buffer_copied_by_game;
//	//			*ppResourceView = depth_buffer_copied_by_game_shader_resource;
//	//			(*ppResourceView)->AddRef();
//	//		}
//	//		else {
//	//			hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(depth_buffer_copied_by_game, &shader_res_desc, &depth_buffer_copied_by_game_shader_resource);
//	//			if (FAILED(hr))
//	//				LogDebug("  CreateShaderResourceView failed - %i\n", hr);
//	//			last_depth_buffer_copied_by_game_shader_resource->Release();
//	//			last_depth_buffer_copied_by_game_shader_resource = depth_buffer_copied_by_game_shader_resource;
//	//			*ppTexture = depth_buffer_copied_by_game;
//	//			*ppResourceView = depth_buffer_copied_by_game_shader_resource;
//	//			(*ppTexture)->AddRef();
//	//			(*ppResourceView)->AddRef();
//	//		}
//	//	}
//	//	else
//	//	{
//	//		hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(depth_buffer_copied_by_game, &shader_res_desc, &depth_buffer_copied_by_game_shader_resource);
//	//		if (FAILED(hr))
//	//			LogDebug("  CreateShaderResourceView failed - %i\n", hr);
//	//		else
//	//			mHackerDevice->migotoResourceCount++;
//	//		last_depth_buffer_copied_by_game_shader_resource = depth_buffer_copied_by_game_shader_resource;
//	//		*ppTexture = depth_buffer_copied_by_game;
//	//		*ppResourceView = depth_buffer_copied_by_game_shader_resource;
//	//		(*ppTexture)->AddRef();
//	//		(*ppResourceView)->AddRef();
//	//	}
//	//	return;
//	//}
//	//if (depth_buffer_copied_this_frame)
//	//{
//	//	depth_buffer_shader_resource_view->GetResource(&pResource);
//	//	*ppTexture = pResource;
//	//	*ppResourceView = depth_buffer_shader_resource_view;
//	//	(*ppResourceView)->AddRef();
//	//	return;
//	//}
//	//ID3D11Resource *pSrcResource;
//	//ID3D11Resource *pDstResource;
//	//depth_buffer_shader_resource_view->GetResource(&pDstResource);
//	//if (orig_desc.SampleDesc.Count > 1 && depth_buffer_to_resolve)
//	//{
//	//	LogDebug("  depth_buffer_multisampled\n");
//	//	/*if (depth_buffer_resolved_by_game_this_frame)
//	//	{
//	//		LogDebug("  depth_buffer_resolved_by_game\n");
//	//		mHackerDevice->GetPassThroughOrigContext1()->CopyResource(pDstResource, depth_buffer_resolved_by_game);
//	//		depth_buffer_copied_this_frame = true;
//	//		*ppTexture = pDstResource;
//	//		*ppResourceView = depth_buffer_shader_resource;
//	//	}
//	//	else
//	//	{*/
//	//	LogDebug("  depth_buffer resolve\n");
//	//	//depth_buffer_resolved_unordered_access_view->GetResource(&pDstResource);
//	//	//D3D11_TEXTURE2D_DESC desc;
//	//	//depth_buffer_resolved->GetDesc(&desc);
//	//	//UINT support;
//	//	//hr = mHackerDevice->GetPassThroughOrigDevice1()->CheckFormatSupport(MakeDSVFormat(desc.Format), &support);
//	//	//if (FAILED(hr) || !(support & D3D11_FORMAT_SUPPORT_MULTISAMPLE_RESOLVE)) {
//	//	//	// TODO: Implement a fallback using a SM5 shader to resolve it
//	//	//	LogDebug("Resource copy cannot resolve MSAA format %d\n", MakeDSVFormat(desc.Format));
//	//	//}
//	//	//if (!depth_buffer_resolved)
//	//	//	LogDebug("  no resolved object \n");
//	//	//if (!pSrcResource)
//	//	//	LogDebug("  no pSrcResource \n");
//	//	//mHackerDevice->GetPassThroughOrigContext1()->ResolveSubresource(depth_buffer_resolved, 0, pSrcResource, 0, MakeDSVFormat(desc.Format));
//	//	if (!depth_buffer_preserved_this_frame)
//	//	{
//	//		//mOrigDepthStencilView->GetResource(&pSrcResource);
//	//		pSrcResource = mOrigTexture2D;
//	//		mHackerDevice->GetPassThroughOrigContext1()->CopyResource(depth_buffer_to_resolve, pSrcResource);
//	//		//pSrcResource->Release();
//	//	}
//	//	D3D11_COMPARISON_FUNC func = mHackerDevice->_depthFunc;
//	//	//D3D11_DEPTH_STENCIL_VIEW_DESC desc;
//	//	//mOrigDepthStencilView->GetDesc(&desc);
//	//	D3D11_TEXTURE2D_DESC desc;
//	//	mOrigTexture2D->GetDesc(&desc);
//	//	//if (desc.ViewDimension == D3D11_DSV_DIMENSION_TEXTURE2DMSARRAY)
//	//	if (desc.ArraySize > 1)
//	//	{
//	//		if (func == D3D11_COMPARISON_GREATER || func == D3D11_COMPARISON_GREATER_EQUAL)
//	//			mHackerDevice->ResolveResource(mHackerDevice->mResolveShaderArrayMax, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view);
//	//		else
//	//			mHackerDevice->ResolveResource(mHackerDevice->mResolveShaderArrayMin, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view);
//	//	}
//	//	else {
//	//		if (func == D3D11_COMPARISON_GREATER || func == D3D11_COMPARISON_GREATER_EQUAL)
//	//			mHackerDevice->ResolveResource(mHackerDevice->mResolveShaderMax, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view);
//	//		else
//	//			mHackerDevice->ResolveResource(mHackerDevice->mResolveShaderMin, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view);
//	//	}
//
//	//	//mHackerDevice->ResolveResource(depth_buffer_to_resolve_shader_resource, &depth_buffer_resolved_unordered_access_view);
//	//		//mHackerDevice->GetPassThroughOrigContext1()->CopyResource(pDstResource, depth_buffer_resolved);
//	//	//mHackerDevice->GetPassThroughOrigContext1()->Flush();
//	//	depth_buffer_copied_this_frame = true;
//	//	*ppTexture = pDstResource;
//	//	*ppResourceView = depth_buffer_shader_resource_view;
//	//	//pSrcResource->Release();
//	////}
//	//	(*ppResourceView)->AddRef();
//	//	return;
//	//}
//	//LogDebug("  depth_buffer copy\n");
//	////mOrigDepthStencilView->GetResource(&pSrcResource);
//	//pSrcResource = mOrigTexture2D;
//	//mHackerDevice->GetPassThroughOrigContext1()->CopyResource(pDstResource, pSrcResource);
//	//depth_buffer_copied_this_frame = true;
//	//*ppTexture = pDstResource;
//	//*ppResourceView = depth_buffer_shader_resource_view;
//	//(*ppResourceView)->AddRef();
//	////pSrcResource->Release();
//}
void HackerTexture2D::PreserveDepthBuffer(HackerContext *pContext)
{
	if (!mHackerDevice->afrSpecific)
		return;
	LogDebug("  PreserveDepthBuffer\n");
	depth_buffer_preserved_this_frame = true;
	ID3D11Resource *pDstResource;
	//ID3D11Resource *pSrcResource;
	//mOrigDepthStencilView->GetResource(&pSrcResource);
	if (orig_desc.SampleDesc.Count > 1)
		pDstResource = depth_buffer_to_resolve;
	else
	{
		depth_buffer_shader_resource_view->GetResource(&pDstResource);
		depth_buffer_copied_this_frame = true;
		pDstResource->Release();
	}
	/*OMState state;
	save_om_state(pContext->GetPassThroughOrigContext1(), &state);
	ID3D11RenderTargetView * renderTargetViewArrayTQ[1] = { nullptr };
	pContext->GetPassThroughOrigContext1()->OMSetRenderTargets(1, renderTargetViewArrayTQ, nullptr);*/

	pContext->GetActualPassThroughOrigContext1()->CopyResource(pDstResource, mOrigTexture2D);
	//	restore_om_state(pContext->GetPassThroughOrigContext1(), &state);
		//pSrcResource->Release();
		//ID3D11Resource *pSrcResource;
		//depth_buffer_shader_resource->GetResource(&pDstResource);
		//ID3D11Resource *pDstResource;
		//ID3D11Resource *pSrcResource;
		//depth_buffer_shader_resource->GetResource(&pDstResource);
		//if (depth_buffer_multisampled)
		//{
		//	if (depth_buffer_resolved_by_game_this_frame)
		//	{
		//		mHackerDevice->GetPassThroughOrigContext1()->CopyResource(pDstResource, depth_buffer_resolved_by_game);
		//		depth_buffer_copied_this_frame = true;
		//	}
		//	else {
		//		//mOrigDepthStencilView->GetResource(&pSrcResource);
		//		//D3D11_TEXTURE2D_DESC desc;
		//		//reinterpret_cast<ID3D11Texture2D*>(depth_buffer_resolved)->GetDesc(&desc);
		//		//mHackerDevice->GetPassThroughOrigContext1()->ResolveSubresource(depth_buffer_resolved, 0, pSrcResource, 0, desc.Format);
		//		//mHackerDevice->GetPassThroughOrigContext1()->CopyResource(pDstResource, depth_buffer_resolved);
		//		//depth_buffer_copied_this_frame = true;
		//		//pSrcResource->Release();
		//		if (last_depth_func == D3D11_COMPARISON_GREATER || last_depth_func == D3D11_COMPARISON_GREATER_EQUAL)
		//			mHackerDevice->ResolveResource(mHackerDevice->mResolveShaderMax, depth_buffer_to_resolve_shader_resource, &depth_buffer_resolved_unordered_access_view);
		//		else
		//			mHackerDevice->ResolveResource(mHackerDevice->mResolveShaderMin, depth_buffer_to_resolve_shader_resource, &depth_buffer_resolved_unordered_access_view);
		//		depth_buffer_copied_this_frame = true;
		//	}
		//}
		//else {
		//	mOrigDepthStencilView->GetResource(&pSrcResource);
		//	mHackerDevice->GetPassThroughOrigContext1()->CopyResource(pDstResource, pSrcResource);
		//	depth_buffer_copied_this_frame = true;
		//	pSrcResource->Release();
		//}
		//pDstResource->Release();
}
//void HackerTexture2D::Bound()
//{
//	mBoundCount++;
//}
//void HackerTexture2D::Unbound()
//{
//	mBoundCount--;
//	if (mBoundCount == 0 && mZeroRef)
//		Delete();
//}
//#include "HackerRenderTargetView.h"
//#include "HackerUnorderedAccessView.h"
//#include "HackerShaderResourceView.h"
//#include "HackerDepthStencilView.h"
//bool HackerTexture2D::is_stereo()
//{
//	return m_is_stereo;
//}
//bool HackerTexture2D::is_shader_resource()
//{
//	return m_is_shader_resource;
//}
//void HackerTexture2D::append_stereo_marker()
//{
//	mHackerDevice->GetPassThroughOrigContext1()->CopySubresourceRegion(mOrigTexture2D, 0, 0, 0, 0, m_stereo_marker, 0, NULL);
//}
//static ID3D11Texture2D *create_right(HackerDevice *pHackerDevice, const D3D11_TEXTURE2D_DESC * pDesc, const D3D11_SUBRESOURCE_DATA *pInitialData)
//{
//	if (!pDesc || G->gForceStereo != 2)
//		return nullptr;
//	ID3D11Texture2D* right = nullptr;
//	if (pDesc->Height >= (UINT)G->mResolutionInfo.height && pDesc->Width >= (UINT)G->mResolutionInfo.width && pDesc->Height != pDesc->Width)
//	{
//		pHackerDevice->GetPassThroughOrigDevice1()->CreateTexture2D(pDesc, pInitialData, &right);
//	}
//	return right;
//}
//ID3D11Texture2D * HackerTexture2D::get(Eye eye)
//{
//	if (eye == Eye::Right)
//		return mRightTexture2D;
//	else
//		return mOrigTexture2D;
//}
//ID3D11Texture2D * HackerTexture2D::left_eye()
//{
//	return mOrigTexture2D;
//}
//ID3D11Texture2D * HackerTexture2D::right_eye()
//{
//	return mRightTexture2D;
//}
//ID3D11Texture2D * HackerTexture2D::orig_resource()
//{
//	return mOrigTexture2D;
//}
//HackerTexture2D::HackerTexture2D(ID3D11Texture2D * pOrigTexture2D, HackerDevice * pHackerDevice, bool back_buffer, const D3D11_TEXTURE2D_DESC * pDesc, const D3D11_SUBRESOURCE_DATA *pInitialData)
//	: mOrigTexture2D(pOrigTexture2D), mRightTexture2D(create_right(pHackerDevice, pDesc, pInitialData)), mBackBuffer(back_buffer), HackerResource(pOrigTexture2D, pHackerDevice, mRightTexture2D)
//{
//	mRightTexture2D =;
//	set_right_resource(mRightTexture2D);
//}
//HackerTexture2D::HackerTexture2D(ID3D11Texture2D * pOrigTexture2D, HackerDevice * pHackerDevice, const D3D11_TEXTURE2D_DESC * pDesc, const D3D11_SUBRESOURCE_DATA *pInitialData)
//	: HackerTexture2D(pOrigTexture2D, pHackerDevice, false, pDesc, pInitialData)
//{
//	mRightTexture2D =;
//	set_right_resource(mRightTexture2D);
//}
//void HackerTexture2D::StereoRecreate(bool deferred_stereo)
//{
//	LogDebug("  StereoRecreate = %p \n", this);
//	ID3D11Texture2D *pRecreatedTex = nullptr;
//	D3D11_TEXTURE2D_DESC desc = orig_desc;
//	desc.ArraySize *= 2;
//	HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateTexture2D(&desc, nullptr, &pRecreatedTex);
//	if (!FAILED(hr))
//	{
//		if (deferred_stereo)
//			m_is_stereo = true;
//		if (dirty)
//		{
//			LogDebug("  recreate stereo texture dirty = %p \n", this);
//			for (UINT mip = 0; mip < mip_levels; mip++)
//			{
//				mHackerDevice->GetPassThroughOrigContext1()->CopySubresourceRegion(pRecreatedTex, mip, 0, 0, 0, mOrigTexture2D, mip, nullptr);
//				if (m_is_stereo)
//					mHackerDevice->GetPassThroughOrigContext1()->CopySubresourceRegion(pRecreatedTex, (mip + mip_levels), 0, 0, 0, mOrigTexture2D, mip, nullptr);
//			}
//			dirty = false;
//		}
//		
//		ULONG ref = mOrigTexture2D->Release();
//		LogDebug(" releasing old tex, ref count = %i \n", ref);
//		if (ref > 0)
//		{
//			for (ULONG i = ref; i <= 0; i--) {
//				mOrigTexture2D->Release();
//				pRecreatedTex->AddRef();
//			}
//		}
//		mOrigTexture2D = pRecreatedTex;
//	}
//	else
//	{
//		LogDebug("  failed to recreate stereo texture = %i \n", hr);
//		m_rt_stereo_mode = RenderTargetStereoMode::Duplication;
//		if (deferred_stereo)
//			deferred_stereoize();
//	}
//	mStereoRecreate = false;
//}
//ID3D11Texture2D * HackerTexture2D::get_right()
//{
//	return mRightTexture2D ? mRightTexture2D : mOrigTexture2D;
//}
//ID3D11Texture2D * HackerTexture2D::get(Eye eye)
//{
//	if (eye == Eye::Right)
//	{
//		return get_right();
//	}
//	else
//		return mOrigTexture2D;
//}
//ID3D11Texture2D * HackerTexture2D::get_right()
//{
//	if (mRightTexture2D)
//		return mRightTexture2D;
//	else
//	{
//		D3D11_TEXTURE2D_DESC desc;
//		mRightTexture2D->GetDesc(&desc);
//		HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateTexture2D(&desc, nullptr, )
//		if (FAILED(hr))
//			LogDebug("failed to create right srv - %i \n", hr);
//		mRightView = mRightUnorderedAccessView;
//		return mRightUnorderedAccessView;
//	}
//}
HackerTexture2D::HackerTexture2D(ID3D11Texture2D * pOrigTexture2D, HackerDeviceDirectMode* pHackerDevice, const D3D11_TEXTURE2D_DESC * pOrigDesc, const D3D11_TEXTURE2D_DESC * pNewDesc, RenderTargetStereoMode rt_stereo_mode, bool is_stereo, ID3D11Texture2D *pRightTexture2D, bool stereoAllowed, bool possibleGameResolution, bool dm_game_3dvision_fix_stereo_sig)
	: HackerResource(pHackerDevice, rt_stereo_mode, is_stereo, pOrigDesc->MipLevels, pOrigDesc->ArraySize, pOrigDesc->Height, pOrigDesc->Width, pOrigTexture2D, pRightTexture2D, stereoAllowed, dm_game_3dvision_fix_stereo_sig),
	mOrigTexture2D(pOrigTexture2D)
	, orig_desc(*pOrigDesc), new_desc(*pNewDesc)
	, mRightTexture2D(pRightTexture2D)
	,possibleGameResolution(possibleGameResolution),
	depth_info(depth_source_info()),
	depth_buffer_copied_this_frame(false),
	depth_buffer_copied_this_frame_gameres(false),
	depth_buffer_copied_by_game_this_frame(false),
	depth_buffer_preserved_this_frame(false),
	depth_buffer_copied_by_game(nullptr),
	depth_buffer_resolved(nullptr),
	depth_buffer_to_resolve_shader_resource(nullptr),
	depth_buffer_resolved_unordered_access_view(nullptr),
	depth_buffer_to_resolve(nullptr),
	depth_buffer_shader_resource(nullptr),
	depth_buffer_shader_resource_view(nullptr),
	depth_buffer_copied_by_game_shader_resource(nullptr),
	depth_buffer_shader_resource_gameres(nullptr),
	depth_buffer_shader_resource_view_gameres(nullptr),
	last_depth_buffer_copied_by_game_shader_resource(nullptr),
	depth_func_this_frame(false),
	multiple_depth_funcs(false),
	multiple_depth_funcs_next_frame(false),
	last_calculated_depth_func(D3D11_COMPARISON_FUNC::D3D11_COMPARISON_ALWAYS),
	_depth_func(D3D11_COMPARISON_FUNC::D3D11_COMPARISON_ALWAYS),
	_last_depth_func(D3D11_COMPARISON_FUNC::D3D11_COMPARISON_ALWAYS), 
	typeless_back_buffer(false)//, 
//	containsHud(false)//, 
	//hacker_depth_buffer_shader_resource_view(nullptr),
	//hacker_depth_buffer_copied_by_game_shader_resource(nullptr)
	//mCreateMode(createMode)
{
	orig_desc.MipLevels = mip_levels;
	wrappedResource = this;
	wrappedTex2D = this;
	//hackerTexture2D = this;
	InitializeCriticalSection(&multiple_depth_funcs_cs);
	//if (pOrigDesc->MipLevels)
	//	mip_levels = pOrigDesc->MipLevels;
	//else
	//	mip_levels = GetNumMipLevels(pOrigDesc->Width, pOrigDesc->Height);

	//mOrigTexture2D = 
	//trampoline_tex2D(pOrigTexture2D);
	//mRightTexture2D =;
	//set_right_resource(mRightTexture2D);
	/*if (m_is_shader_resource)
	{
		D3D11_TEXTURE1D_DESC stereo_marker_desc;
		stereo_marker_desc.Width = 1;
		stereo_marker_desc.Format = pNewDesc->Format;
		stereo_marker_desc.MipLevels = 1;
		D3D11_SUBRESOURCE_DATA initial_data;
		float stereo_marker;
		if (m_is_stereo)
			stereo_marker = 1;
		else
			stereo_marker = 0;
		initial_data.pSysMem = &stereo_marker;
		initial_data.SysMemPitch = 0;
		initial_data.SysMemSlicePitch = 0;
		pHackerDevice->GetPassThroughOrigDevice1()->CreateTexture1D(&stereo_marker_desc, &initial_data, &m_stereo_marker);
		append_stereo_marker();*/
		/*float stereo_marker;
		if (m_is_stereo)
			stereo_marker = 1;
		else
			stereo_marker = 0;
		D3D11_BOX dst_bx;
		dst_bx.top = pNewDesc->Height - 1;
		dst_bx.bottom = pNewDesc->Height;
		dst_bx.left = 0;
		dst_bx.right = 1;
		pHackerDevice->GetPassThroughOrigContext1()->UpdateSubresource(pOrigTexture2D, 0, &dst_bx, &stereo_marker, 1, 0);*/
		//if (pNewDesc->SampleDesc.Count > 1)
		//{
		//	D3D11_TEXTURE2D_DESC int_resolve;
		//	D3D11_TEXTURE2D_DESC resolve;
		//	int_resolve = *pNewDesc;
		//	//if (m_is_stereo)
		//		//int_resolve.Height = orig_desc.Height * 2;
		//	//else
		//		int_resolve.Height = orig_desc.Height;
		//	pHackerDevice->GetPassThroughOrigDevice1()->CreateTexture2D(&int_resolve, nullptr, &m_intermediate_resolve);
		//	resolve = int_resolve;
		//	resolve.SampleDesc.Count = 1;
		//	resolve.SampleDesc.Quality = 0;
		//	pHackerDevice->GetPassThroughOrigDevice1()->CreateTexture2D(&resolve, nullptr, &m_resolved);
		//}
	//}
	
}
//bool HackerTexture2D::is_stereo()
//{
//	return m_is_stereo;
//}
void HackerTexture2D::deferred_stereoize(HackerContextDirectMode* pContext)
{
	LogDebug("deferred_stereoize texture2D = %p \n", this);
	m_is_stereo = true;
	if (m_rt_stereo_mode == RenderTargetStereoMode::Duplication)
	{
		D3D11_TEXTURE2D_DESC desc;
		mOrigTexture2D->GetDesc(&desc);
		desc.CPUAccessFlags = 0;
		desc.Usage = D3D11_USAGE_DEFAULT;
		HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateTexture2D(&desc, nullptr, &mRightTexture2D);
		if (FAILED(hr))
			LogDebug("failed to create right srv - %i \n", hr);
		//else if (dirty)
		//{
		//	mHackerDevice->migotoResourceCount++;
		//	mHackerDevice->GetPassThroughOrigContext1()->CopyResource(mRightTexture2D, mOrigTexture2D);
		//	dirty = false;
		//}
		else {
			pContext->GetActualPassThroughOrigContext1()->CopyResource(mRightTexture2D, mOrigTexture2D);
			mHackerDevice->migotoResourceCount++;
			rightResource = mRightTexture2D;
		}
		//mRightResource = mRightTexture2D;
		deferred_stereoize_create_views();
	}
	else {
		for (UINT mip = 0; mip < mip_levels; mip++)
			pContext->GetActualPassThroughOrigContext1()->CopySubresourceRegion(mOrigTexture2D, mip +  mip_levels, 0, 0, 0, mOrigTexture2D, mip, nullptr);
	}
			//else if (dirty)
	//{
	//	for (UINT mip = 0; mip < mip_levels; mip++)
	//		mHackerDevice->GetPassThroughOrigContext1()->CopySubresourceRegion(mOrigTexture2D, (mip + (orig_desc.ArraySize * mip_levels)), 0, 0, 0, mOrigTexture2D, mip, nullptr);
	//	dirty = false;
	//}
	
}
HRESULT HackerTexture2D::CreateUnorderedAccessView(const D3D11_UNORDERED_ACCESS_VIEW_DESC* pDesc, ID3D11UnorderedAccessView** ppUAV, ID3D11UnorderedAccessView** ppUAVRight, D3D11_UNORDERED_ACCESS_VIEW_DESC* pOrigDesc)
{
	HRESULT hr = S_OK;
	D3D11_UNORDERED_ACCESS_VIEW_DESC newDesc;
	const D3D11_UNORDERED_ACCESS_VIEW_DESC* pNewDesc = pDesc;
	mHackerDevice->uav_desc(&orig_desc, pDesc, pOrigDesc, &pNewDesc, &newDesc, typeless_back_buffer);
	hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateUnorderedAccessView(mOrigTexture2D, pNewDesc, ppUAV);
	if (FAILED(hr)) {
		LogDebug(" failed to create uav %i \n", hr);
		return hr;
	}
	if (m_rt_stereo_mode == RenderTargetStereoMode::Array)
	{
		newDesc.Texture2DArray.FirstArraySlice = 1;
		hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateUnorderedAccessView(mOrigTexture2D, &newDesc, ppUAVRight);
		if (FAILED(hr))
			LogDebug(" failed to create right uav on array %i \n", hr);
		else
			mHackerDevice->migotoResourceCount++;
	}
	else {
		if (is_stereo()) {
			hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateUnorderedAccessView(mRightTexture2D, pNewDesc, ppUAVRight);
			if (FAILED(hr))
				LogDebug(" failed to create right uav on duplicate %i \n", hr);
			else
				mHackerDevice->migotoResourceCount++;
		}
	}
	
	return hr;
}
//HRESULT HackerTexture2D::CreateUnorderedAccessView(const D3D11_UNORDERED_ACCESS_VIEW_DESC* pDesc, ID3D11UnorderedAccessView** ppUAV, ID3D11UnorderedAccessView** ppUAVLeft, ID3D11UnorderedAccessView** ppUAVRight)
//{
//	HRESULT hr;
//	D3D11_UNORDERED_ACCESS_VIEW_DESC new_uav_desc;
//	if (m_rt_stereo_mode == RenderTargetStereoMode::Array) {
//		if (pDesc) {
//			new_uav_desc = mHackerDevice->uav_desc(pDesc, this);
//			pDesc = &new_uav_desc;
//		}
//		D3D11_UNORDERED_ACCESS_VIEW_DESC left_desc;
//		D3D11_UNORDERED_ACCESS_VIEW_DESC right_desc;
//		if (pDesc)
//		{
//			left_desc = *pDesc;
//			left_desc.ViewDimension = D3D11_UAV_DIMENSION_TEXTURE2DARRAY;
//			left_desc.Texture2DArray.MipSlice = pDesc->Texture2D.MipSlice;
//			left_desc.Texture2DArray.ArraySize = 1;
//			left_desc.Texture2DArray.FirstArraySlice = 0;
//			right_desc = left_desc;
//			right_desc.Texture2DArray.FirstArraySlice = 1;
//		}
//		else {
//			left_desc.Format = orig_desc.Format;
//			left_desc.ViewDimension = D3D11_UAV_DIMENSION_TEXTURE2DARRAY;
//			left_desc.Texture2DArray.MipSlice = 0;
//			left_desc.Texture2DArray.ArraySize = 1;
//			left_desc.Texture2DArray.FirstArraySlice = 0;
//			right_desc = left_desc;
//			right_desc.Texture2DArray.FirstArraySlice = 1;
//		}
//		hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateUnorderedAccessView(mOrigTexture2D, &left_desc, ppUAVLeft);
//		if (FAILED(hr))
//			LogDebug(" failed to create left uav %i \n", hr);
//		else
//			mHackerDevice->migotoResourceCount++;
//		//if (is_stereo())
//		//{
//			hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateUnorderedAccessView(mOrigTexture2D, &right_desc, ppUAVRight);
//			if (FAILED(hr))
//				LogDebug(" failed to create right uav on array %i \n", hr);
//			else
//				mHackerDevice->migotoResourceCount++;
//		//}
//		hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateUnorderedAccessView(mOrigTexture2D, pDesc, ppUAV);
//		if (FAILED(hr))
//			LogDebug(" failed to create uav %i \n", hr);
//	}
//	else if (is_stereo()) {
//		hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateUnorderedAccessView(mRightTexture2D, pDesc, ppUAVRight);
//		if (FAILED(hr))
//			LogDebug(" failed to create right uav on duplicate %i \n", hr);
//		else
//			mHackerDevice->migotoResourceCount++;
//		hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateUnorderedAccessView(mOrigTexture2D, pDesc, ppUAV);
//		if (FAILED(hr))
//			LogDebug(" failed to create uav %i \n", hr);
//		*ppUAVLeft = *ppUAV;
//	}
//	else {
//		hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateUnorderedAccessView(mOrigTexture2D, pDesc, ppUAV);
//		if (FAILED(hr))
//			LogDebug(" failed to create uav %i \n", hr);
//		*ppUAVLeft = *ppUAV;
//	}
//
//	return hr;
//}
HRESULT HackerTexture2D::CreateRenderTargetView(const D3D11_RENDER_TARGET_VIEW_DESC** ppDesc, D3D11_RENDER_TARGET_VIEW_DESC* pNewDesc, ID3D11RenderTargetView** ppRTV, ID3D11RenderTargetView** ppRTVLeft, ID3D11RenderTargetView** ppRTVRight)
{
	HRESULT hr = S_OK;
	LogDebug("orig resource_handle = %p\n", origResource);
	if (m_rt_stereo_mode == RenderTargetStereoMode::Array) {
		D3D11_RENDER_TARGET_VIEW_DESC leftDesc;
		D3D11_RENDER_TARGET_VIEW_DESC rightDesc;
		if ((!(*ppDesc) && typeless_back_buffer) || (*ppDesc))
		{
			if ((!(*ppDesc) && typeless_back_buffer))
			{
				if (orig_desc.SampleDesc.Count > 1)
				{
					pNewDesc->ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2DMSARRAY;
					pNewDesc->Texture2DMSArray.ArraySize = 2;
					pNewDesc->Texture2DMSArray.FirstArraySlice = 0;
				}
				else {
					pNewDesc->ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2DARRAY;
					pNewDesc->Texture2DArray.ArraySize = 2;
					pNewDesc->Texture2DArray.FirstArraySlice = 0;
					pNewDesc->Texture2DArray.MipSlice = 0;
				}
				pNewDesc->Format = orig_desc.Format;
			}
			else {
				*pNewDesc = mHackerDevice->rtv_desc(*ppDesc, this);
				if ((*ppDesc)->Format == DXGI_FORMAT_UNKNOWN && typeless_back_buffer)
					pNewDesc->Format = orig_desc.Format;

			}
			*ppDesc = pNewDesc;
			leftDesc = **ppDesc;
			rightDesc = **ppDesc;
			switch ((*ppDesc)->ViewDimension)
			{
			case D3D11_RTV_DIMENSION_TEXTURE2DARRAY:
				leftDesc.Texture2DArray.ArraySize = 1;
				leftDesc.Texture2DArray.FirstArraySlice = 0;
				rightDesc.Texture2DArray.ArraySize = 1;
				rightDesc.Texture2DArray.FirstArraySlice = 1;
				break;
			case D3D11_RTV_DIMENSION_TEXTURE2DMSARRAY:
				leftDesc.Texture2DMSArray.ArraySize = 1;
				leftDesc.Texture2DMSArray.FirstArraySlice = 0;
				rightDesc.Texture2DMSArray.ArraySize = 1;
				rightDesc.Texture2DMSArray.FirstArraySlice = 1;
				break;
			}
		}
		hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateRenderTargetView(mOrigTexture2D, *ppDesc, ppRTV);
		if (FAILED(hr)) {
			LogDebug(" failed to create rtv %i \n", hr);
			return hr;
		}
		if (!(*ppDesc) && !typeless_back_buffer)
		{
			(*ppRTV)->GetDesc(&leftDesc);
			rightDesc = leftDesc;
			switch (leftDesc.ViewDimension)
			{
			case D3D11_RTV_DIMENSION_TEXTURE2DARRAY:
				leftDesc.Texture2DArray.ArraySize = 1;
				leftDesc.Texture2DArray.FirstArraySlice = 0;
				rightDesc.Texture2DArray.ArraySize = 1;
				rightDesc.Texture2DArray.FirstArraySlice = 1;
				break;
			case D3D11_RTV_DIMENSION_TEXTURE2DMSARRAY:
				leftDesc.Texture2DMSArray.ArraySize = 1;
				leftDesc.Texture2DMSArray.FirstArraySlice = 0;
				rightDesc.Texture2DMSArray.ArraySize = 1;
				rightDesc.Texture2DMSArray.FirstArraySlice = 1;
				break;
			}
		}
		hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateRenderTargetView(mOrigTexture2D, &leftDesc, ppRTVLeft);
		if (FAILED(hr))
			LogDebug(" failed to create left rtv %i \n", hr);
		else
			mHackerDevice->migotoResourceCount++;

		hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateRenderTargetView(mOrigTexture2D, &rightDesc, ppRTVRight);
		if (FAILED(hr))
			LogDebug(" failed to create right rtv %i \n", hr);
		else
			mHackerDevice->migotoResourceCount++;
	}
	else 
	{
		hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateRenderTargetView(mOrigTexture2D, *ppDesc, ppRTV);
		if (FAILED(hr)) {
			LogDebug(" failed to create rtv %i \n", hr);
			return hr;
		}
		*ppRTVLeft = *ppRTV;
		if (is_stereo()) {
			hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateRenderTargetView(mRightTexture2D, *ppDesc, ppRTVRight);
			if (FAILED(hr))
				LogDebug(" failed to create right rtv %i \n", hr);
			else
				mHackerDevice->migotoResourceCount++;
		}
	}
	return hr;
}
HRESULT HackerTexture2D::CreateDepthStencilView(const D3D11_DEPTH_STENCIL_VIEW_DESC** ppDesc, D3D11_DEPTH_STENCIL_VIEW_DESC* pNewDesc, ID3D11DepthStencilView** ppDSV, ID3D11DepthStencilView** ppDSVLeft, ID3D11DepthStencilView** ppDSVRight)
{
	HRESULT hr = S_OK;
	LogDebug("orig resource_handle = %p\n", origResource);
	if (m_rt_stereo_mode == RenderTargetStereoMode::Array) {
		D3D11_DEPTH_STENCIL_VIEW_DESC leftDesc;
		D3D11_DEPTH_STENCIL_VIEW_DESC rightDesc;
		if (*ppDesc) {
			*pNewDesc = mHackerDevice->dsv_desc(*ppDesc, this);
			*ppDesc = pNewDesc;
			leftDesc = **ppDesc;
			rightDesc = **ppDesc;
			switch ((*ppDesc)->ViewDimension)
			{
			case D3D11_DSV_DIMENSION_TEXTURE2DARRAY:
				leftDesc.Texture2DArray.ArraySize = 1;
				leftDesc.Texture2DArray.FirstArraySlice = 0;
				rightDesc.Texture2DArray.ArraySize = 1;
				rightDesc.Texture2DArray.FirstArraySlice = 1;
				break;
			case D3D11_DSV_DIMENSION_TEXTURE2DMSARRAY:
				leftDesc.Texture2DMSArray.ArraySize = 1;
				leftDesc.Texture2DMSArray.FirstArraySlice = 0;
				rightDesc.Texture2DMSArray.ArraySize = 1;
				rightDesc.Texture2DMSArray.FirstArraySlice = 1;
				break;
			}
		}
		hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateDepthStencilView(mOrigTexture2D, *ppDesc, ppDSV);
		if (FAILED(hr)) {
			LogDebug(" failed to create dsv %i \n", hr);
			return hr;
		}
		if (!(*ppDesc))
		{
			(*ppDSV)->GetDesc(&leftDesc);
			rightDesc = leftDesc;
			switch (leftDesc.ViewDimension)
			{
			case D3D11_DSV_DIMENSION_TEXTURE2DARRAY:
				leftDesc.Texture2DArray.ArraySize = 1;
				leftDesc.Texture2DArray.FirstArraySlice = 0;
				rightDesc.Texture2DArray.ArraySize = 1;
				rightDesc.Texture2DArray.FirstArraySlice = 1;
				break;
			case D3D11_DSV_DIMENSION_TEXTURE2DMSARRAY:
				leftDesc.Texture2DMSArray.ArraySize = 1;
				leftDesc.Texture2DMSArray.FirstArraySlice = 0;
				rightDesc.Texture2DMSArray.ArraySize = 1;
				rightDesc.Texture2DMSArray.FirstArraySlice = 1;
				break;
			}
		}
		hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateDepthStencilView(mOrigTexture2D, &leftDesc, ppDSVLeft);
		if (FAILED(hr))
			LogDebug(" failed to create left dsv %i \n", hr);
		else
			mHackerDevice->migotoResourceCount++;

		hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateDepthStencilView(mOrigTexture2D, &rightDesc, ppDSVRight);
		if (FAILED(hr))
			LogDebug(" failed to create right dsv %i \n", hr);
		else
			mHackerDevice->migotoResourceCount++;
	}
	else {
		hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateDepthStencilView(mOrigTexture2D, *ppDesc, ppDSV);
		if (FAILED(hr)) {
			LogDebug(" failed to create dsv %i \n", hr);
			return hr;
		}
		*ppDSVLeft = *ppDSV;
		if (is_stereo()) {
			hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateDepthStencilView(mRightTexture2D, *ppDesc, ppDSVRight);
			if (FAILED(hr))
				LogDebug(" failed to create right dsv %i \n", hr);
			else
				mHackerDevice->migotoResourceCount++;
		}
	}
	return hr;
}
void HackerTexture2D::CreateShaderResourceView(const D3D11_SHADER_RESOURCE_VIEW_DESC** ppDesc, D3D11_SHADER_RESOURCE_VIEW_DESC* pNewDesc, ID3D11Resource** ppOrigResource, ID3D11ShaderResourceView** ppSRVRight, D3D11_SHADER_RESOURCE_VIEW_DESC* pRightDesc)
{
	HRESULT hr = S_OK;
	*ppOrigResource = mOrigTexture2D;
	if (mRightTexture2D)
	{
		hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(mRightTexture2D, *ppDesc, ppSRVRight);
		if (FAILED(hr))
			LogDebug(" failed to create right srv %i \n", hr);
		else
			mHackerDevice->migotoResourceCount++;
	}
	else if (m_rt_stereo_mode == RenderTargetStereoMode::Array)
	{
		if (*ppDesc)
		{
			*pNewDesc = **ppDesc;
			if ((*ppDesc)->Format == DXGI_FORMAT_UNKNOWN && typeless_back_buffer)
				pNewDesc->Format = orig_desc.Format;
			switch ((*ppDesc)->ViewDimension)
			{
			case D3D11_SRV_DIMENSION_TEXTURE2DARRAY:
			case D3D11_SRV_DIMENSION_TEXTURE2D:
				pNewDesc->ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
				pNewDesc->Texture2DArray.ArraySize = 1;
				pNewDesc->Texture2DArray.FirstArraySlice = 0;
				pNewDesc->Texture2DArray.MipLevels = (*ppDesc)->Texture2D.MipLevels;
				pNewDesc->Texture2DArray.MostDetailedMip = (*ppDesc)->Texture2D.MostDetailedMip;
				*pRightDesc = *pNewDesc;
				pRightDesc->Texture2DArray.FirstArraySlice = 1;
				break;
			case D3D11_SRV_DIMENSION_TEXTURE2DMSARRAY:
			case D3D11_SRV_DIMENSION_TEXTURE2DMS:
				pNewDesc->ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DMSARRAY;
				pNewDesc->Texture2DMSArray.ArraySize = 1;
				pNewDesc->Texture2DMSArray.FirstArraySlice = 0;
				*pRightDesc = *pNewDesc;
				pRightDesc->Texture2DMSArray.FirstArraySlice = 1;
				break;
			/*case D3D11_SRV_DIMENSION_TEXTURE2DARRAY:
				*pRightDesc = *pNewDesc;
				pRightDesc->Texture2DArray.FirstArraySlice += orig_desc.ArraySize;
				break;
			case D3D11_SRV_DIMENSION_TEXTURE2DMSARRAY:
				*pRightDesc = *pNewDesc;
				pRightDesc->Texture2DMSArray.FirstArraySlice += orig_desc.ArraySize;
				break;*/
			}
		}
		else {
			//if (m_is_back_buffer)
				//pNewDesc->Format = orig_desc.Format;
			//else
				pNewDesc->Format = MakeNonDSVFormat(orig_desc.Format);
			//pNewDesc->Format = orig_desc.Format;
			//if (orig_desc.ArraySize == 1)
			//{
				if (orig_desc.SampleDesc.Count == 1)
				{
					//D3D11_SRV_DIMENSION_TEXTURE2D
					pNewDesc->ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
					pNewDesc->Texture2DArray.ArraySize = 1;
					pNewDesc->Texture2DArray.FirstArraySlice = 0;
					pNewDesc->Texture2DArray.MipLevels = mip_levels;
					pNewDesc->Texture2DArray.MostDetailedMip = 0;
					*pRightDesc = *pNewDesc;
					pRightDesc->Texture2DArray.FirstArraySlice = 1;
				}
				else
				{
					//D3D11_SRV_DIMENSION_TEXTURE2DMS
					pNewDesc->ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DMSARRAY;
					pNewDesc->Texture2DMSArray.ArraySize = 1;
					pNewDesc->Texture2DMSArray.FirstArraySlice = 0;
					*pRightDesc = *pNewDesc;
					pRightDesc->Texture2DMSArray.FirstArraySlice = 1;
				}
			//}
			//else {
			//	if (orig_desc.SampleDesc.Count == 1)
			//	{
			//		//D3D11_SRV_DIMENSION_TEXTURE2DARRAY
			//		pNewDesc->ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
			//		pNewDesc->Texture2DArray.ArraySize = new_desc.ArraySize / 2;
			//		pNewDesc->Texture2DArray.FirstArraySlice = 0;
			//		pNewDesc->Texture2DArray.MipLevels = -1;
			//		pNewDesc->Texture2DArray.MostDetailedMip = 0;
			//		*pRightDesc = *pNewDesc;
			//		pRightDesc->Texture2DArray.FirstArraySlice = new_desc.ArraySize / 2;
			//	}
			//	else {
			//		//D3D11_SRV_DIMENSION_TEXTURE2DMSARRAY
			//		pNewDesc->ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DMSARRAY;
			//		pNewDesc->Texture2DMSArray.ArraySize = new_desc.ArraySize / 2;
			//		pNewDesc->Texture2DMSArray.FirstArraySlice = 0;
			//		*pRightDesc = *pNewDesc;
			//		pRightDesc->Texture2DMSArray.FirstArraySlice = new_desc.ArraySize / 2;
			//	}
			//}
		}
		*ppDesc = pNewDesc;
		//if (is_stereo())
		//{
			hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(mOrigTexture2D, pRightDesc, ppSRVRight);
			if (FAILED(hr))
				LogDebug(" failed to create right srv % \ni", hr);
			else
				mHackerDevice->migotoResourceCount++;
		//}
	}
}
//bool HackerTexture2D::possibleDepthBuffer()
//{
//	return possible_depth_buffer;
//}
//HackerTexture2D* HackerTexture2D::hackerTexture2D()
//{
//	return this;
//}
//ID3D11Resource* HackerTexture2D::origResource()
//{
//	return mOrigTexture2D;
//}
//ID3D11Resource* HackerTexture2D::rightResource()
//{
//	return mRightTexture2D;
//}
//ID3D11Resource* HackerTexture2D::wrappedRealResource()
//{
//	return this;
//}
//bool HackerTexture2D::dm_game_3dvision_fix_stereo_sig()
//{
//	LogDebug("HackerTexture2D::dm_game_3dvision_fix_stereo_sig - %i\n", _dm_game_3dvision_fix_stereo_sig);
//	return _dm_game_3dvision_fix_stereo_sig;
//}
//bool HackerTexture2D::stereoAllowed
//{
//	return mCreateMode != SurfaceCreateMode::Mono;
//}
//bool HackerTexture2D::deferredViews()
//{
//	return (m_rt_stereo_mode == RenderTargetStereoMode::Duplication && !is_stereo());
//}
//void HackerTexture2D::deferred_stereoize(bool copy)
//{
//	D3D11_TEXTURE2D_DESC new_desc;
//	new_desc = orig_desc;
//	new_desc.ArraySize *= 2;
//	ID3D11Texture2D *replacement;
//	mHackerDevice->GetPassThroughOrigDevice1()->CreateTexture2D(&new_desc, nullptr, &replacement);
//
//	if (copy)
//	{
//		UINT sub_res = 0;
//		for (UINT arr = 0; arr < orig_desc.ArraySize; arr++) {
//			for (UINT mip = 0; mip < mip_levels; mip++) {
//				mHackerDevice->GetPassThroughOrigContext1()->CopySubresourceRegion(replacement, sub_res, 0, 0, 0, mOrigTexture2D, sub_res, nullptr);
//				mHackerDevice->GetPassThroughOrigContext1()->CopySubresourceRegion(replacement, (sub_res + (orig_desc.ArraySize * mip_levels)), 0, 0, 0, mOrigTexture2D, sub_res, nullptr);
//				sub_res++;
//			}
//		}
//	}
//	
//	for (auto rtv : rtvs)
//		rtv->stereoize();
//	for (auto dsv : dsvs)
//		dsv->stereoize();
//	for (auto uav : uavs)
//		uav->stereoize();
//	for (auto srv : srvs)
//		srv->dstereoize(this);
//
//	UINT ref = mOrigTexture2D->Release();
//	for (UINT i = 0; i < ref; i++) {
//		replacement->AddRef();
//		mOrigTexture2D->Release();
//	}
//	mOrigTexture2D = replacement;
//}
HRESULT STDMETHODCALLTYPE HackerTexture2D::QueryInterface(
	/* [in] */ REFIID riid,
	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject)
{
	
	if (ppvObject && IsEqualIID(riid, IID_HackerResource))
	{
		//migoto call
		*ppvObject = hackerResource();
		return S_OK;
	}
	LogDebug("HackerTexture2D::QueryInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(riid).c_str());

	if (riid == __uuidof(ID3D11Texture2D) || riid == __uuidof(ID3D11Resource))
	{
		mOrigTexture2D->AddRef();
		*ppvObject = this;
		LogDebug("  __uuidof(ID3D11Texture2D) return HackerTexture2D(%s@%p) wrapper of %p\n", type_name(this), this, mOrigTexture2D);
		return S_OK;
	}
	HRESULT hr = TrampolineQueryInterface(mOrigTexture2D, riid, ppvObject);
	LogDebug("  returns result = %x for %p\n", hr, *ppvObject);
	return hr;
}
STDMETHODIMP_(ULONG) HackerTexture2D::AddRef(THIS)
{
	//mZeroRef = false;
	return mOrigTexture2D->AddRef();
	//return mOrigTexture2D->AddRef();
}

STDMETHODIMP_(ULONG) HackerTexture2D::Release(THIS)
{
	//mOrigTexture2D->AddRef();
	UINT ref = mOrigTexture2D->Release();
	if (ref == 0)
	{
		//if (mBoundCount == 0)
			Delete();
		//else
		//	mZeroRef = true;
	}
	return ref;
	//ULONG ulRef = mOrigTexture2D->Release();
	//LogDebug("HackerTexture2D::Release counter=%d, this=%p\n", ulRef, this);

	//if (ulRef <= 0)
	//{
	//	/*if (m_stereo_marker)
	//		m_stereo_marker->Release();*/
	///*	if (m_intermediate_resolve)
	//		m_intermediate_resolve->Release();
	//	if (m_resolved)
	//		m_resolved->Release();*/

	//	if (mRightTexture2D) {
	//		mRightTexture2D->Release();
	//		mHackerDevice->migotoResourceCount--;
	//	}
	//	if (!gLogDebug)
	//		LogInfo("HackerTexture2D::Release counter=%d, this=%p\n", ulRef, this);
	//	LogInfo("  deleting self\n");
	//	delete this;
	//	return 0L;
	//}
	//return ulRef;
}
STDMETHODIMP_(void) HackerTexture2D::GetDevice(THIS_
	/* [annotation] */
	__out  ID3D11Device **ppDevice)
{
	LogDebug("HackerTexture2D::GetDevice(%s@%p) returns %p\n", type_name(this), this, mHackerDevice);

	// Fix ref counting bug that slowly eats away at the device until we
	// crash. In FC4 this can happen after about 10 minutes, or when
	// running in windowed mode during launch.

	// Follow our rule of always calling the original call first to ensure that
	// any side-effects (including ref counting) are activated.
	mOrigTexture2D->GetDevice(ppDevice);

	// Return our wrapped device though.
	if (!(G->enable_hooks & EnableHooks::DEVICE))
		*ppDevice = mHackerDevice;
}

STDMETHODIMP HackerTexture2D::GetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__inout  UINT *pDataSize,
	/* [annotation] */
	__out_bcount_opt(*pDataSize)  void *pData)
{
	LogDebug("HackerTexture2D::GetPrivateData(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigTexture2D->GetPrivateData(guid, pDataSize, pData);
	LogDebug("  returns result = %x, DataSize = %d\n", hr, *pDataSize);

	return hr;
}

STDMETHODIMP HackerTexture2D::SetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in  UINT DataSize,
	/* [annotation] */
	__in_bcount_opt(DataSize)  const void *pData)
{
	LogInfo("HackerTexture2D::SetPrivateData(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());
	LogInfo("  DataSize = %d\n", DataSize);

	HRESULT hr = mOrigTexture2D->SetPrivateData(guid, DataSize, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

STDMETHODIMP HackerTexture2D::SetPrivateDataInterface(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in_opt  const IUnknown *pData)
{
	LogInfo("HackerTexture2D::SetPrivateDataInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigTexture2D->SetPrivateDataInterface(guid, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

void STDMETHODCALLTYPE HackerTexture2D::GetType(
	/* [annotation] */
	_Out_  D3D11_RESOURCE_DIMENSION *pResourceDimension)
{
	LogDebug("HackerTexture2D::GetType(%s@%p) \n", type_name(this), this);
	mOrigTexture2D->GetType(pResourceDimension);
}

void STDMETHODCALLTYPE HackerTexture2D::SetEvictionPriority(
	/* [annotation] */
	_In_  UINT EvictionPriority)
{
	LogDebug("HackerTexture2D::SetEvictionPriority(%s@%p) \n", type_name(this), this);
	mOrigTexture2D->SetEvictionPriority(EvictionPriority);
}

UINT STDMETHODCALLTYPE HackerTexture2D::GetEvictionPriority(void) {
	LogDebug("HackerTexture2D::GetEvictionPriority(%s@%p) \n", type_name(this), this);
	return mOrigTexture2D->GetEvictionPriority();
}

void HackerTexture2D::GetDesc(D3D11_TEXTURE2D_DESC * pDesc)
{
	LogDebug("HackerTexture2D::GetDesc(%s@%p) \n", type_name(this), this);
	//mOrigTexture2D->GetDesc(pDesc);
	*pDesc = orig_desc;
}
//HackerBackBuffer::HackerBackBuffer(ID3D11Texture2D *pOrigBuffer, ID3D11Texture2D * pOrigTexture2D, HackerDevice * pHackerDevice, const D3D11_TEXTURE2D_DESC * pOrigDesc, const D3D11_TEXTURE2D_DESC * pNewDesc)//, ID3D11Texture2D *pOrigBufferRight)
//	: HackerTexture2D(pOrigTexture2D, pHackerDevice, pOrigDesc, pNewDesc, RenderTargetStereoMode::Array, true, nullptr), mOrigBackBuffer(pOrigBuffer), mBackBufferRenderTargetView(nullptr), mBackBufferShaderResourceViewLeft(nullptr),
//	mBackBufferShaderResourceViewRight(nullptr), mBackBufferRenderTargetViewRight(nullptr)//, mOrigBackBufferRight(pOrigBufferRight)
//{
//	HRESULT hr;
//	if (pOrigBuffer != pOrigTexture2D)
//	{
//	/*HRESULT hr;
//	if (G->gDirectMode == 0)
//	{
//		D3D11_RENDER_TARGET_VIEW_DESC rtv_desc_left;
//		D3D11_RENDER_TARGET_VIEW_DESC rtv_desc_right;
//		rtv_desc_left.Format = pOrigDesc->Format;
//		rtv_desc_left.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2DARRAY;
//		rtv_desc_left.Texture2DArray.ArraySize = 1;
//		rtv_desc_left.Texture2DArray.FirstArraySlice = 0;
//		rtv_desc_left.Texture2DArray.MipSlice = 0;
//		rtv_desc_right = rtv_desc_left;
//		rtv_desc_right.Texture2DArray.FirstArraySlice = 1;
//
//		hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateRenderTargetView(pOrigBuffer, &rtv_desc_left, &mBackBufferRenderTargetView);
//		if (FAILED(hr))
//			LogDebug(" error creating back buffer render target view : %i \n", hr);
//
//		hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateRenderTargetView(pOrigBuffer, &rtv_desc_right, &mBackBufferRenderTargetViewRight);
//		if (FAILED(hr))
//			LogDebug(" error creating back buffer render target view right : %i \n", hr);
//	}
//	else {*/
//		hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateRenderTargetView(pOrigBuffer, nullptr, &mBackBufferRenderTargetView);
//		if (FAILED(hr))
//			LogDebug(" error creating back buffer render target view : %i \n", hr);
//	//}
//
//		/*if (pOrigBufferRight)
//		{
//			hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateRenderTargetView(pOrigBufferRight, nullptr, &mBackBufferRenderTargetViewRight);
//			if (FAILED(hr))
//				LogDebug(" error creating back buffer right render target view : %i \n", hr);
//		}*/
//
//		D3D11_SHADER_RESOURCE_VIEW_DESC srv_desc_left;
//		D3D11_SHADER_RESOURCE_VIEW_DESC srv_desc_right;
//		srv_desc_left.Format = pOrigDesc->Format;
//		if (pOrigDesc->SampleDesc.Count == 1)
//		{
//			srv_desc_left.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
//			srv_desc_left.Texture2DArray.ArraySize = 1;
//			srv_desc_left.Texture2DArray.FirstArraySlice = 0;
//			srv_desc_left.Texture2DArray.MipLevels = 1;
//			srv_desc_left.Texture2DArray.MostDetailedMip = 0;
//			srv_desc_right = srv_desc_left;
//			srv_desc_right.Texture2DArray.FirstArraySlice = 1;
//		}
//		else {
//			srv_desc_left.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DMSARRAY;
//			srv_desc_left.Texture2DMSArray.ArraySize = 1;
//			srv_desc_left.Texture2DMSArray.FirstArraySlice = 0;
//			srv_desc_right = srv_desc_left;
//			srv_desc_right.Texture2DMSArray.FirstArraySlice = 1;
//		}
//		hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(pOrigTexture2D, &srv_desc_left, &mBackBufferShaderResourceViewLeft);
//		if (FAILED(hr))
//			LogDebug(" error creating back buffer shader resource view left: %i \n", hr);
//
//		hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(pOrigTexture2D, &srv_desc_right, &mBackBufferShaderResourceViewRight);
//		if (FAILED(hr))
//			LogDebug(" error creating back buffer shader resource view right: %i \n", hr);
//	}
//}
//STDMETHODIMP_(ULONG) HackerBackBuffer::Release(THIS)
//{
//	ULONG ulRef = mOrigTexture2D->Release();
//	LogDebug("HackerBackBuffer::Release counter=%d, this=%p\n", ulRef, this);
//
//	if (ulRef <= 0)
//	{
//
//		if (mBackBufferRenderTargetView)
//			mBackBufferRenderTargetView->Release();
//		if (mBackBufferShaderResourceViewLeft)
//			mBackBufferShaderResourceViewLeft->Release();
//		if (mBackBufferShaderResourceViewRight)
//			mBackBufferShaderResourceViewLeft->Release();
//
//		//if (mBackBufferRenderTargetViewRight)
//			//mBackBufferRenderTargetViewRight->Release();
//
//		if (!gLogDebug)
//			LogInfo("HackerBackBuffer::Release counter=%d, this=%p\n", ulRef, this);
//		LogInfo("  deleting self\n");
//		delete this;
//		return 0L;
//	}
//	return ulRef;
//}

HackerBackBuffer::HackerBackBuffer(ID3D11Texture2D* pOrigTexture2D, HackerDeviceDirectMode* pHackerDevice, const D3D11_TEXTURE2D_DESC* pOrigDesc, const D3D11_TEXTURE2D_DESC* pNewDesc)
	: HackerTexture2D(pOrigTexture2D, pHackerDevice, pOrigDesc, pNewDesc, RenderTargetStereoMode::Array, true, nullptr)
{
	pOrigTexture2D->AddRef();
	geo11Ref = pOrigTexture2D->Release();
	typeless_back_buffer = (G->fake_back_buffer_mode == 1 || (G->fake_back_buffer_mode == 2 && !mHackerDevice->GetHackerSwapChain()->mFakeSwapChain1));
}

HRESULT __stdcall HackerBackBuffer::QueryInterface(REFIID riid, void** ppvObject)
{
	if (ppvObject && IsEqualIID(riid, IID_HackerResource))
	{
		//migoto call
		*ppvObject = hackerResource();
		return S_OK;
	}
	LogDebug("HackerBackBuffer::QueryInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(riid).c_str());

	if (riid == __uuidof(ID3D11Texture2D) || riid == __uuidof(ID3D11Resource))
	{
		mOrigTexture2D->AddRef();
		*ppvObject = this;
		LogDebug("  __uuidof(ID3D11Texture2D) return HackerBackBuffer(%s@%p) wrapper of %p\n", type_name(this), this, mOrigTexture2D);
		return S_OK;
	}
	HRESULT hr = TrampolineQueryInterface(mOrigTexture2D, riid, ppvObject);
	if (FAILED(hr))
	{
		hr = TrampolineQueryInterface(mHackerDevice->mRealBackBuffer, riid, ppvObject);
		LogInfo("  forwarded to real back buffer, result = %x for %p\n", hr, ppvObject);
		return hr;
	}
	LogDebug("  returns result = %x for %p\n", hr, *ppvObject);
	return hr;
}

ULONG __stdcall HackerBackBuffer::AddRef(void)
{
	ULONG ref = mOrigTexture2D->AddRef();
	INT adjusted = (INT)ref - geo11Ref;
	return adjusted >= 0 ? (ULONG)adjusted : 0;
}

ULONG __stdcall HackerBackBuffer::Release(void)
{
	ULONG ref = mOrigTexture2D->Release();
	INT adjusted = (INT)ref - geo11Ref;
	if (ref == 0 && geo11Ref == 0)
		HackerTexture2D::Delete();
	return adjusted >= 0 ? (ULONG)adjusted : 0;
}

void HackerBackBuffer::ReleaseBackBuffer()
{
	ULONG ref = mOrigTexture2D->Release();
	if (ref == 0)
		HackerTexture2D::Delete();
}

HackerBackBuffer3DV::HackerBackBuffer3DV(ID3D11Texture2D* pOrigTexture2D, HackerDeviceDirectMode* pHackerDevice, const D3D11_TEXTURE2D_DESC* pOrigDesc, const D3D11_TEXTURE2D_DESC* pNewDesc, ID3D11Texture2D* pRightTexture2D)
	: HackerBackBuffer(pOrigTexture2D, pHackerDevice, pOrigDesc, pNewDesc)
{
	mRightTexture2D = pRightTexture2D;
	rightResource = pRightTexture2D;
	m_rt_stereo_mode = RenderTargetStereoMode::Duplication;
}
