#include "HackerDepthStencilView.h"
#include <algorithm>
void HackerDepthStencilView::Delete()
{
	//HackerView::Delete();
	//ULONG ulRef = mOrigDepthStencilView->Release();
//LogDebug("HackerDepthStencilView::Release counter=%d, this=%p\n", ulRef, this);

//if (ulRef <= 0)
//{
//	if (!gLogDebug)
//		LogInfo("HackerDepthStencilView::Release counter=%d, this=%p\n", ulRef, this);
//	LogInfo("  deleting self\n");
	LogInfo("HackerDepthStencilView::Delete this=%p\n", this);
	/*mHackerDevice->depth_sources.erase(this);
	if (mHackerDevice->depth_buffer == this)
		mHackerDevice->depth_buffer = nullptr;
	depthBufferCleanUp();*/
	if (mLeftWindow && mLeftWindow != mOrigDepthStencilView)
	{
		mLeftWindow->Release();
		mHackerDevice->migotoResourceCount--;
	}
	if (mRightWindow && mRightWindow != mRightDepthStencilView)
	{
		mRightWindow->Release();
		mHackerDevice->migotoResourceCount--;
	}
	if (mRightDepthStencilView) {
		mRightDepthStencilView->Release();
		mHackerDevice->migotoResourceCount--;
	}
	if (mHackerResource)
	{
		if (mHackerResource->m_init_deferred_views)
		{
			EnterCriticalSectionPretty(&mHackerResource->mDSVsCS);
			if (deferredViews)
			{
				auto it = std::find(mHackerResource->mDSVs.begin(), mHackerResource->mDSVs.end(), this);
				if (it != mHackerResource->mDSVs.end())
					mHackerResource->mDSVs.erase(it);
			}
			LeaveCriticalSection(&mHackerResource->mDSVsCS);
		}
		mHackerResource->wrappedRealResource->Release();
	}
	
	delete this;
//	return 0L;
//}
//return ulRef;
}
void HackerDepthStencilView::deferred_stereoize(HackerContextDirectMode* pContext)
{
	LogDebug("deferred_stereoize dsv = %p \n", this);
	mHackerResource->deferred_stereoize(pContext);
}
void HackerDepthStencilView::deferredStereoizeCreate()
{
	if (mRightDepthStencilView)
		return;
	//if (mHackerResource->rightResource)
	//{
		D3D11_DEPTH_STENCIL_VIEW_DESC desc;
		mOrigDepthStencilView->GetDesc(&desc);
		HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateDepthStencilView(mHackerResource->rightResource, &desc, &mRightDepthStencilView);
		if (FAILED(hr))
			LogDebug(" failed to create right rtv %i", hr);
		else
			mHackerDevice->migotoResourceCount++;
		mRightWindow = mRightDepthStencilView;
		rightView = mRightDepthStencilView;
		//mRightView = mRightDepthStencilView;
	//}
}
//void HackerDepthStencilView::deferred_stereoize()
//{
//	mHackerTexture2D->deferred_stereoize(true);
//}
//static void bind_replacement(HackerContext *pHackerContext, HackerDepthStencilView *pHackerDsv, ID3D11DepthStencilView *replacement)
//{
//	if (pHackerContext->mSetDepthStencilView == pHackerDsv)
//	{
//		OMState state;
//		save_om_state(pHackerContext->GetPassThroughOrigContext1(), &state);
//		state.dsv = replacement;
//		restore_om_state(pHackerContext->GetPassThroughOrigContext1(), &state);
//	}
//}
//void HackerDepthStencilView::stereoize()
//{
//	D3D11_DEPTH_STENCIL_VIEW_DESC desc;
//	mOrigDepthStencilView->GetDesc(&desc);
//	D3D11_DEPTH_STENCIL_VIEW_DESC new_desc = mHackerDevice->stereo_dsv_desc(&desc, mHackerTexture2D);
//	ID3D11DepthStencilView *replacement;
//	mHackerDevice->GetPassThroughOrigDevice1()->CreateDepthStencilView(mHackerTexture2D->mOrigTexture2D, &new_desc, &replacement);
//
//	bind_replacement(mHackerDevice->GetHackerContext(), this, replacement);
//
//	for (auto hacker_context : mHackerDevice->mDeferredContexts)
//		bind_replacement(hacker_context, this, replacement);
//
//	UINT ref = mOrigDepthStencilView->Release();
//	for (UINT i = 0; i < ref; i++) {
//		replacement->AddRef();
//		mOrigDepthStencilView->Release();
//	}
//	mOrigDepthStencilView = replacement;
//}
//D3D11_COMPARISON_FUNC HackerDepthStencilView::depth_func()
//{
//	if (depth_func_this_frame)
//		return _depth_func;
//	if (multiple_depth_funcs)
//	{
//		if (multiple_depth_funcs_next_frame)
//		{
//			UINT vertices_count = 0;
//			D3D11_COMPARISON_FUNC func;
//			for (auto it = depth_info.multiple_depth_funcs.begin(); it != depth_info.multiple_depth_funcs.end(); ++it)
//			{
//				if (it->second.vertices_count >= vertices_count)
//				{
//					func = it->first;
//					vertices_count = it->second.vertices_count;
//				}
//			}
//			_last_depth_func = func;
//			_depth_func = func;
//		}
//		else {
//			_depth_func = _last_depth_func;
//		}
//		depth_func_this_frame = true;
//		last_calculated_depth_func = _depth_func;
//		return _depth_func;
//	}
//	_depth_func = depth_info.last_depth_func;
//	depth_func_this_frame = true;
//	last_calculated_depth_func = _depth_func;
//	return _depth_func;
//}
//void HackerDepthStencilView::depthBufferCleanUp()
//{
//	if (depth_buffer_shader_resource) {
//		depth_buffer_shader_resource->Release();
//		mHackerDevice->migotoResourceCount--;
//		depth_buffer_shader_resource = nullptr;
//	}
//	if (depth_buffer_shader_resource_view) {
//		depth_buffer_shader_resource_view->Release();
//		mHackerDevice->migotoResourceCount--;
//		depth_buffer_shader_resource_view = nullptr;
//	}
//	//if (depth_buffer_resolved)
//		//depth_buffer_resolved->Release();
//	if (depth_buffer_copied_by_game_shader_resource)
//	{
//		depth_buffer_copied_by_game_shader_resource->Release();
//		mHackerDevice->migotoResourceCount--;
//		depth_buffer_copied_by_game_shader_resource = nullptr;
//	}
//	//if (depth_buffer_resolved_by_game)
//		//depth_buffer_resolved_by_game->Release();
//	//if (depth_buffer_copied_by_game){
//		//depth_buffer_copied_by_game->Release();
//	if (depth_buffer_to_resolve) {
//		depth_buffer_to_resolve->Release();
//		mHackerDevice->migotoResourceCount--;
//		depth_buffer_to_resolve = nullptr;
//	}
//	if (depth_buffer_to_resolve_shader_resource) {
//		depth_buffer_to_resolve_shader_resource->Release();
//		mHackerDevice->migotoResourceCount--;
//		depth_buffer_to_resolve_shader_resource = nullptr;
//	}
//	if (depth_buffer_resolved)
//	{
//		depth_buffer_resolved->Release();
//		mHackerDevice->migotoResourceCount--;
//		depth_buffer_resolved = nullptr;
//	}
//	if (depth_buffer_resolved_unordered_access_view) {
//		depth_buffer_resolved_unordered_access_view->Release();
//		mHackerDevice->migotoResourceCount--;
//		depth_buffer_resolved_unordered_access_view = nullptr;
//	}
//
//}
//void HackerDepthStencilView::GetDepthBufferSRV(ID3D11ShaderResourceView ** ppResourceView)
//{
//	ID3D11Resource *pResource;
//	HRESULT hr;
//	if (!depth_buffer_shader_resource_view)
//		return;
//	if (depth_buffer_copied_by_game_this_frame)
//	{
//		LogDebug("  depth_buffer_copied_by_game_this_frame\n");
//		if (depth_buffer_copied_by_game_shader_resource)
//		{
//			LogDebug("  depth_buffer_copied_by_game_shader_resource\n");
//			*ppResourceView = depth_buffer_copied_by_game_shader_resource;
//		}
//		else if (last_depth_buffer_copied_by_game_shader_resource)
//		{
//			LogDebug("  last_depth_buffer_copied_by_game_shader_resource\n");
//			last_depth_buffer_copied_by_game_shader_resource->GetResource(&pResource);
//			if (pResource == depth_buffer_copied_by_game) {
//				depth_buffer_copied_by_game_shader_resource = last_depth_buffer_copied_by_game_shader_resource;
//				*ppResourceView = depth_buffer_copied_by_game_shader_resource;
//			}
//			else {
//				hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(depth_buffer_copied_by_game, &shader_res_desc, &depth_buffer_copied_by_game_shader_resource);
//				if (FAILED(hr))
//					LogDebug("  CreateShaderResourceView failed - %i\n", hr);
//				last_depth_buffer_copied_by_game_shader_resource->Release();
//				last_depth_buffer_copied_by_game_shader_resource = depth_buffer_copied_by_game_shader_resource;
//				*ppResourceView = depth_buffer_copied_by_game_shader_resource;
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
//			*ppResourceView = depth_buffer_copied_by_game_shader_resource;
//		}
//		return;
//	}
//	if (depth_buffer_copied_this_frame)
//	{
//		*ppResourceView = depth_buffer_shader_resource_view;
//		return;
//	}
//	//ID3D11Resource *pSrcResource;
//	if (depth_buffer_multisampled && depth_buffer_to_resolve)
//	{
//		LogDebug("  depth_buffer_multisampled\n");
//			LogDebug("  depth_buffer resolve\n");
//			if (!depth_buffer_preserved_this_frame)
//			{
//					//GetResource(&pSrcResource);
//				mHackerDevice->GetPassThroughOrigContext1()->CopyResource(depth_buffer_to_resolve, mHackerTexture2D->mOrigTexture2D);
//				//pSrcResource->Release();
//			}
//			D3D11_COMPARISON_FUNC func = depth_func();
//			D3D11_DEPTH_STENCIL_VIEW_DESC desc;
//			mOrigDepthStencilView->GetDesc(&desc);
//			if (desc.ViewDimension == D3D11_DSV_DIMENSION_TEXTURE2DMSARRAY)
//			{
//				if (func == D3D11_COMPARISON_GREATER || func == D3D11_COMPARISON_GREATER_EQUAL)
//					mHackerDevice->ResolveResource(mHackerDevice->mResolveShaderArrayMax, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view);
//				else
//					mHackerDevice->ResolveResource(mHackerDevice->mResolveShaderArrayMin, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view);
//			}
//			else {
//				if (func == D3D11_COMPARISON_GREATER || func == D3D11_COMPARISON_GREATER_EQUAL)
//					mHackerDevice->ResolveResource(mHackerDevice->mResolveShaderMax, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view);
//				else
//					mHackerDevice->ResolveResource(mHackerDevice->mResolveShaderMin, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view);
//			}
//			depth_buffer_copied_this_frame = true;
//			*ppResourceView = depth_buffer_shader_resource_view;
//		return;
//	}
//	LogDebug("  depth_buffer copy\n");
//	ID3D11Resource *pDstResource;
//	//mOrigDepthStencilView->GetResource(&pSrcResource);
//	depth_buffer_shader_resource_view->GetResource(&pDstResource);
//	mHackerDevice->GetPassThroughOrigContext1()->CopyResource(pDstResource, mHackerTexture2D->mOrigTexture2D);
//	depth_buffer_copied_this_frame = true;
//	*ppResourceView = depth_buffer_shader_resource_view;
//	//pSrcResource->Release();
//	pDstResource->Release();
//}
//void HackerDepthStencilView::GetDepthBufferViewAndResource(ID3D11ShaderResourceView **ppResourceView, ID3D11Resource**ppTexture)
//{
//	ID3D11Resource *pResource;
//	HRESULT hr;
//	if (!depth_buffer_shader_resource_view)
//		return;
//	if (depth_buffer_copied_by_game_this_frame)
//	{
//		LogDebug("  depth_buffer_copied_by_game_this_frame\n");
//		if (depth_buffer_copied_by_game_shader_resource)
//		{
//			LogDebug("  depth_buffer_copied_by_game_shader_resource\n");
//			*ppTexture = depth_buffer_copied_by_game;
//			*ppResourceView = depth_buffer_copied_by_game_shader_resource;
//			(*ppTexture)->AddRef();
//			(*ppResourceView)->AddRef();
//		}
//		else if (last_depth_buffer_copied_by_game_shader_resource)
//		{
//			LogDebug("  last_depth_buffer_copied_by_game_shader_resource\n");
//			last_depth_buffer_copied_by_game_shader_resource->GetResource(&pResource);
//			if (pResource == depth_buffer_copied_by_game) {
//				depth_buffer_copied_by_game_shader_resource = last_depth_buffer_copied_by_game_shader_resource;
//				*ppTexture = depth_buffer_copied_by_game;
//				*ppResourceView = depth_buffer_copied_by_game_shader_resource;
//				(*ppResourceView)->AddRef();
//			}
//			else {
//				hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(depth_buffer_copied_by_game, &shader_res_desc, &depth_buffer_copied_by_game_shader_resource);
//				if (FAILED(hr))
//					LogDebug("  CreateShaderResourceView failed - %i\n", hr);
//				last_depth_buffer_copied_by_game_shader_resource->Release();
//				last_depth_buffer_copied_by_game_shader_resource = depth_buffer_copied_by_game_shader_resource;
//				*ppTexture = depth_buffer_copied_by_game;
//				*ppResourceView = depth_buffer_copied_by_game_shader_resource;
//				(*ppTexture)->AddRef();
//				(*ppResourceView)->AddRef();
//			}
//		}
//		else
//		{
//			hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateShaderResourceView(depth_buffer_copied_by_game, &shader_res_desc, &depth_buffer_copied_by_game_shader_resource);
//			if (FAILED(hr))
//				LogDebug("  CreateShaderResourceView failed - %i\n", hr);
//			else
//				mHackerDevice->migotoResourceCount++;
//			last_depth_buffer_copied_by_game_shader_resource = depth_buffer_copied_by_game_shader_resource;
//			*ppTexture = depth_buffer_copied_by_game;
//			*ppResourceView = depth_buffer_copied_by_game_shader_resource;
//			(*ppTexture)->AddRef();
//			(*ppResourceView)->AddRef();
//		}
//		return;
//	}
//	if (depth_buffer_copied_this_frame)
//	{
//		depth_buffer_shader_resource_view->GetResource(&pResource);
//		*ppTexture = pResource;
//		*ppResourceView = depth_buffer_shader_resource_view;
//		(*ppResourceView)->AddRef();
//		return;
//	}
//	ID3D11Resource *pSrcResource;
//	ID3D11Resource *pDstResource;
//	depth_buffer_shader_resource_view->GetResource(&pDstResource);
//	if (depth_buffer_multisampled && depth_buffer_to_resolve)
//	{
//		LogDebug("  depth_buffer_multisampled\n");
//		/*if (depth_buffer_resolved_by_game_this_frame)
//		{
//			LogDebug("  depth_buffer_resolved_by_game\n");
//			mHackerDevice->GetPassThroughOrigContext1()->CopyResource(pDstResource, depth_buffer_resolved_by_game);
//			depth_buffer_copied_this_frame = true;
//			*ppTexture = pDstResource;
//			*ppResourceView = depth_buffer_shader_resource;
//		}
//		else 
//		{*/
//			LogDebug("  depth_buffer resolve\n");
//			//depth_buffer_resolved_unordered_access_view->GetResource(&pDstResource);
//			//D3D11_TEXTURE2D_DESC desc;
//			//depth_buffer_resolved->GetDesc(&desc);
//			//UINT support;
//			//hr = mHackerDevice->GetPassThroughOrigDevice1()->CheckFormatSupport(MakeDSVFormat(desc.Format), &support);
//			//if (FAILED(hr) || !(support & D3D11_FORMAT_SUPPORT_MULTISAMPLE_RESOLVE)) {
//			//	// TODO: Implement a fallback using a SM5 shader to resolve it
//			//	LogDebug("Resource copy cannot resolve MSAA format %d\n", MakeDSVFormat(desc.Format));
//			//}
//			//if (!depth_buffer_resolved)
//			//	LogDebug("  no resolved object \n");
//			//if (!pSrcResource)
//			//	LogDebug("  no pSrcResource \n");
//			//mHackerDevice->GetPassThroughOrigContext1()->ResolveSubresource(depth_buffer_resolved, 0, pSrcResource, 0, MakeDSVFormat(desc.Format));
//			if (!depth_buffer_preserved_this_frame)
//			{
//				mOrigDepthStencilView->GetResource(&pSrcResource);
//				mHackerDevice->GetPassThroughOrigContext1()->CopyResource(depth_buffer_to_resolve, pSrcResource);
//				pSrcResource->Release();
//			}
//			D3D11_COMPARISON_FUNC func = depth_func();
//			D3D11_DEPTH_STENCIL_VIEW_DESC desc;
//			mOrigDepthStencilView->GetDesc(&desc);
//			if (desc.ViewDimension == D3D11_DSV_DIMENSION_TEXTURE2DMSARRAY)
//			{
//				if (func == D3D11_COMPARISON_GREATER || func == D3D11_COMPARISON_GREATER_EQUAL)
//					mHackerDevice->ResolveResource(mHackerDevice->mResolveShaderArrayMax, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view);
//				else
//					mHackerDevice->ResolveResource(mHackerDevice->mResolveShaderArrayMin, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view);
//			}
//			else {
//				if (func == D3D11_COMPARISON_GREATER || func == D3D11_COMPARISON_GREATER_EQUAL)
//					mHackerDevice->ResolveResource(mHackerDevice->mResolveShaderMax, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view);
//				else
//					mHackerDevice->ResolveResource(mHackerDevice->mResolveShaderMin, depth_buffer_to_resolve_shader_resource, depth_buffer_resolved_unordered_access_view);
//			}
//			
//			//mHackerDevice->ResolveResource(depth_buffer_to_resolve_shader_resource, &depth_buffer_resolved_unordered_access_view);
//				//mHackerDevice->GetPassThroughOrigContext1()->CopyResource(pDstResource, depth_buffer_resolved);
//			//mHackerDevice->GetPassThroughOrigContext1()->Flush();
//			depth_buffer_copied_this_frame = true;
//			*ppTexture = pDstResource;
//			*ppResourceView = depth_buffer_shader_resource_view;
//			//pSrcResource->Release();
//		//}
//		(*ppResourceView)->AddRef();
//		return;
//	}
//	LogDebug("  depth_buffer copy\n");
//	mOrigDepthStencilView->GetResource(&pSrcResource);
//	mHackerDevice->GetPassThroughOrigContext1()->CopyResource(pDstResource, pSrcResource);
//	depth_buffer_copied_this_frame = true;
//	*ppTexture = pDstResource;
//	*ppResourceView = depth_buffer_shader_resource_view;
//	(*ppResourceView)->AddRef();
//	pSrcResource->Release();
//}
//void HackerDepthStencilView::PreserveDepthBuffer(HackerContext *pContext)
//{
//	LogDebug("  PreserveDepthBuffer\n");
//	depth_buffer_preserved_this_frame = true;
//	ID3D11Resource *pDstResource;
//	//ID3D11Resource *pSrcResource;
//	//mOrigDepthStencilView->GetResource(&pSrcResource);
//	if (depth_buffer_multisampled)
//		pDstResource = depth_buffer_to_resolve;
//	else
//	{
//		depth_buffer_shader_resource_view->GetResource(&pDstResource);
//		depth_buffer_copied_this_frame = true;
//		pDstResource->Release();
//	}
//	/*OMState state;
//	save_om_state(pContext->GetPassThroughOrigContext1(), &state);
//	ID3D11RenderTargetView * renderTargetViewArrayTQ[1] = { nullptr };
//	pContext->GetPassThroughOrigContext1()->OMSetRenderTargets(1, renderTargetViewArrayTQ, nullptr);*/
//
//	pContext->GetPassThroughOrigContext1()->CopyResource(pDstResource, mHackerTexture2D->mOrigTexture2D);
////	restore_om_state(pContext->GetPassThroughOrigContext1(), &state);
//	//pSrcResource->Release();
//	//ID3D11Resource *pSrcResource;
//	//depth_buffer_shader_resource->GetResource(&pDstResource);
//	//ID3D11Resource *pDstResource;
//	//ID3D11Resource *pSrcResource;
//	//depth_buffer_shader_resource->GetResource(&pDstResource);
//	//if (depth_buffer_multisampled)
//	//{
//	//	if (depth_buffer_resolved_by_game_this_frame)
//	//	{
//	//		mHackerDevice->GetPassThroughOrigContext1()->CopyResource(pDstResource, depth_buffer_resolved_by_game);
//	//		depth_buffer_copied_this_frame = true;
//	//	}
//	//	else {
//	//		//mOrigDepthStencilView->GetResource(&pSrcResource);
//	//		//D3D11_TEXTURE2D_DESC desc;
//	//		//reinterpret_cast<ID3D11Texture2D*>(depth_buffer_resolved)->GetDesc(&desc);
//	//		//mHackerDevice->GetPassThroughOrigContext1()->ResolveSubresource(depth_buffer_resolved, 0, pSrcResource, 0, desc.Format);
//	//		//mHackerDevice->GetPassThroughOrigContext1()->CopyResource(pDstResource, depth_buffer_resolved);
//	//		//depth_buffer_copied_this_frame = true;
//	//		//pSrcResource->Release();
//	//		if (last_depth_func == D3D11_COMPARISON_GREATER || last_depth_func == D3D11_COMPARISON_GREATER_EQUAL)
//	//			mHackerDevice->ResolveResource(mHackerDevice->mResolveShaderMax, depth_buffer_to_resolve_shader_resource, &depth_buffer_resolved_unordered_access_view);
//	//		else
//	//			mHackerDevice->ResolveResource(mHackerDevice->mResolveShaderMin, depth_buffer_to_resolve_shader_resource, &depth_buffer_resolved_unordered_access_view);
//	//		depth_buffer_copied_this_frame = true;
//	//	}
//	//}
//	//else {
//	//	mOrigDepthStencilView->GetResource(&pSrcResource);
//	//	mHackerDevice->GetPassThroughOrigContext1()->CopyResource(pDstResource, pSrcResource);
//	//	depth_buffer_copied_this_frame = true;
//	//	pSrcResource->Release();
//	//}
//	//pDstResource->Release();
//}
//static ID3D11DepthStencilView *create_right(HackerDevice *pHackerDevice, StereoTexture2D *pStereoTexture2D, const D3D11_DEPTH_STENCIL_VIEW_DESC *pDesc)
//{
//	if (!pStereoTexture2D)
//		return nullptr;
//	ID3D11DepthStencilView* right = nullptr;
//	pHackerDevice->GetPassThroughOrigDevice1()->CreateDepthStencilView(pStereoTexture2D->mRightTexture2D, pDesc, &right);
//	return right;
//}
//ID3D11DepthStencilView * HackerDepthStencilView::get(Eye eye)
//{
//	if (eye == Eye::Right)
//		return mRightDepthStencilView;
//	else
//		return mOrigDepthStencilView;
//}
//
//ID3D11DepthStencilView * HackerDepthStencilView::left_eye()
//{
//	return mOrigDepthStencilView;
//}
//
//ID3D11DepthStencilView * HackerDepthStencilView::right_eye()
//{
//	return mRightDepthStencilView;
//}
//ID3D11DepthStencilView * HackerDepthStencilView::orig()
//{
//	return mOrigDepthStencilView;
//}
HackerDepthStencilView::HackerDepthStencilView(ID3D11DepthStencilView *pDepthStencilView, HackerDeviceDirectMode *pHackerDevice, HackerResource *pHackerResource, ID3D11DepthStencilView* pRightWindow, ID3D11DepthStencilView* pLeftWindow)//const D3D11_DEPTH_STENCIL_VIEW_DESC *p_desc)//StereoTexture2D *pStereoTexture2D, const D3D11_DEPTH_STENCIL_VIEW_DESC *pDesc)
	//: mHackerDevice(pHackerDevice), mOrigDepthStencilView(pDepthStencilView),
	: HackerView(pHackerDevice, pHackerResource, pDepthStencilView, !pHackerResource || pHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Array ? nullptr : pRightWindow), mOrigDepthStencilView(pDepthStencilView), mRightDepthStencilView(!pHackerResource || pHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Array ? nullptr : pRightWindow), mLeftWindow(pLeftWindow), mRightWindow(pRightWindow)
	//, mPossibleDeptBuffer(mHackerResource->Poss)
	, mHackerTexture2D(pHackerResource ? pHackerResource->hackerTexture2D : nullptr)
	//possible_depth_buffer(false),
	//depth_info(depth_source_info()),
	//width(0),
	//height(0),
	//depth_buffer_copied_this_frame(false),
	//depth_buffer_copied_by_game_this_frame(false),
	//depth_buffer_preserved_this_frame(false),
	////depth_buffer_resolved_by_game_this_frame(false),
	////depth_buffer_resolved_by_game(nullptr),
	//depth_buffer_copied_by_game(nullptr),
	//depth_buffer_resolved(nullptr),
	//depth_buffer_to_resolve_shader_resource(nullptr),
	//depth_buffer_resolved_unordered_access_view(nullptr),
	//depth_buffer_to_resolve(nullptr),
	////depth_buffer_resolved(nullptr),
	////depth_buffer_preserved(false),
	//depth_buffer_shader_resource(nullptr),
	//depth_buffer_shader_resource_view(nullptr),
	////depth_buffer_replacement(nullptr),
	////depth_buffer_resolved_by_game(nullptr),
	//depth_buffer_copied_by_game_shader_resource(nullptr),
	//last_depth_buffer_copied_by_game_shader_resource(nullptr), 
	//depth_func_this_frame(false),
	//multiple_depth_funcs(false),
	//multiple_depth_funcs_next_frame(false),
	//last_calculated_depth_func(D3D11_COMPARISON_FUNC::D3D11_COMPARISON_LESS)
	//last_depth_func(D3D11_COMPARISON_LESS)//,
	//current_clear_index(0)
{
	if (pHackerResource)
	{
		pHackerResource->origResource->AddRef();
		if (deferredViews)
		{
			EnterCriticalSectionPretty(&pHackerResource->mDSVsCS);
			pHackerResource->mDSVs.emplace_back(this);
			LeaveCriticalSection(&pHackerResource->mDSVsCS);
		}
	}
	
	//mHackerTexture2D = mHackerResource->hackerTexture2D();

	/*InitializeCriticalSectionPretty(&multiple_depth_funcs_cs);*/
	/*if (pHackerTexture2D->orig_desc.ArraySize > 1 && pHackerTexture2D->is_stereo())
	{
		D3D11_DEPTH_STENCIL_VIEW_DESC right_desc;
		right_desc = *p_desc;
		switch (right_desc.ViewDimension)
		{
		case D3D11_RTV_DIMENSION_TEXTURE2DARRAY:
			right_desc.Texture2DArray.FirstArraySlice += pHackerTexture2D->orig_desc.ArraySize;
			break;
		case D3D11_RTV_DIMENSION_TEXTURE2DMSARRAY:
			right_desc.Texture2DMSArray.FirstArraySlice += pHackerTexture2D->orig_desc.ArraySize;
			break;
		}
		HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateDepthStencilView(pHackerTexture2D->mOrigTexture2D, &right_desc, &mRightDepthStencilView);
		if (FAILED(hr))
			LogDebug(" failed to create right rtv %i", hr);
		mRightView = mRightDepthStencilView;

	}*/
}

ID3D11DepthStencilView * HackerDepthStencilView::get_right()
{
	if (mHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Array)
		return mOrigDepthStencilView;
	else if (mRightDepthStencilView)
		return mRightDepthStencilView;
	else
	{
		D3D11_DEPTH_STENCIL_VIEW_DESC desc;
		mOrigDepthStencilView->GetDesc(&desc);
		HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateDepthStencilView(mHackerResource->rightResource, &desc, &mRightDepthStencilView);
		if (FAILED(hr))
			LogDebug(" failed to create right rtv %i", hr);
		else
			mHackerDevice->migotoResourceCount++;
		rightView = mRightDepthStencilView;
		//mRightView = mRightDepthStencilView;
		return mRightDepthStencilView;
	}
	//if (mRightDepthStencilView)
	//	return mRightDepthStencilView;
	//else if (mHackerTexture2D->mRightTexture2D)
	//{
	//	D3D11_DEPTH_STENCIL_VIEW_DESC desc;
	//	mOrigDepthStencilView->GetDesc(&desc);
	//	HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateDepthStencilView(mHackerTexture2D->mRightTexture2D, &desc, &mRightDepthStencilView);
	//	if (FAILED(hr))
	//		LogDebug(" failed to create right rtv %i", hr);
	//	mRightView = mRightDepthStencilView;
	//	return mRightDepthStencilView;
	//}
	//else
	//	return mOrigDepthStencilView;
	/*else {
			switch (desc.ViewDimension)
			{
			case D3D11_RTV_DIMENSION_TEXTURE2DARRAY:
				desc.Texture2DArray.FirstArraySlice += mHackerTexture2D->orig_desc.ArraySize;
				break;
			case D3D11_RTV_DIMENSION_TEXTURE2DMSARRAY:
				desc.Texture2DMSArray.FirstArraySlice += mHackerTexture2D->orig_desc.ArraySize;
				break;
			}
			HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateDepthStencilView(mHackerTexture2D->mOrigTexture2D, &desc, &mRightDepthStencilView);
			if (FAILED(hr))
				LogDebug(" failed to create right dsv %i", hr);
		}
		
	}*/
}

HRESULT STDMETHODCALLTYPE HackerDepthStencilView::QueryInterface(
	/* [in] */ REFIID riid,
	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject)
{
	if (ppvObject && IsEqualIID(riid, IID_HackerDepthStencilView))
	{
		//migoto call
		//mOrigDepthStencilView->AddRef()
		*ppvObject = this;
		return S_OK;
	}
	if (ppvObject && IsEqualIID(riid, IID_HackerView))
	{
		//migoto call
		*ppvObject = hackerView();
		return S_OK;
	}
	LogDebug("HackerDepthStencilView::QueryInterface(%p) called with IID: %s\n", this, NameFromIID(riid).c_str());

	HRESULT hr = mOrigDepthStencilView->QueryInterface(riid, ppvObject);
	if (FAILED(hr))
	{
		LogInfo("  failed result = %x for %p\n", hr, ppvObject);
		return hr;
	}

	// No need for further checks of null ppvObject, as it could not have successfully
	// called the original in that case.

	if (riid == __uuidof(ID3D11DepthStencilView))
	{
		*ppvObject = this;
		LogDebug("  return HackerDepthStencilView(%p) wrapper of %p\n", this, mOrigDepthStencilView);
	}

	LogDebug("  returns result = %x for %p\n", hr, *ppvObject);
	return hr;
}
STDMETHODIMP_(ULONG) HackerDepthStencilView::AddRef(THIS)
{
	LogDebug("HackerDepthStencilView::AddRef this=%p\n", this);
	return mOrigDepthStencilView->AddRef();
		//HackerView::AddRef();// mOrigDepthStencilView->AddRef();
}

STDMETHODIMP_(ULONG) HackerDepthStencilView::Release(THIS)
{
	LogDebug("HackerDepthStencilView::Release this=%p\n", this);
	//return 
		//HackerView::Release();
	ULONG ulRef = mOrigDepthStencilView->Release();
	if (ulRef == 0)
	{
		Delete();
	}
	return ulRef;
	//LogDebug("HackerDepthStencilView::Release counter=%d, this=%p\n", ulRef, this);

	//if (ulRef <= 0)
	//{
	//	if (!gLogDebug)
	//		LogInfo("HackerDepthStencilView::Release counter=%d, this=%p\n", ulRef, this);
	//	LogInfo("  deleting self\n");
	//	mHackerDevice->depth_sources.erase(this);
	//	if (mHackerDevice->depth_buffer == this)
	//		mHackerDevice->depth_buffer = nullptr;
	//	if (depth_buffer_shader_resource) {
	//		depth_buffer_shader_resource->Release();
	//		mHackerDevice->migotoResourceCount--;
	//	}
	//	if (depth_buffer_shader_resource_view) {
	//		depth_buffer_shader_resource_view->Release();
	//		mHackerDevice->migotoResourceCount--;
	//	}
	//	//if (depth_buffer_resolved)
	//		//depth_buffer_resolved->Release();
	//	if (depth_buffer_copied_by_game_shader_resource)
	//	{
	//		depth_buffer_copied_by_game_shader_resource->Release();
	//		mHackerDevice->migotoResourceCount--;
	//	}
	//	//if (depth_buffer_resolved_by_game)
	//		//depth_buffer_resolved_by_game->Release();
	//	//if (depth_buffer_copied_by_game){
	//		//depth_buffer_copied_by_game->Release();
	//	if (depth_buffer_to_resolve_shader_resource) {
	//		depth_buffer_to_resolve_shader_resource->Release();
	//		mHackerDevice->migotoResourceCount--;
	//	}
	//	if (depth_buffer_resolved_unordered_access_view) {
	//		depth_buffer_resolved_unordered_access_view->Release();
	//		mHackerDevice->migotoResourceCount--;
	//	}
	//	if (depth_buffer_to_resolve) {
	//		depth_buffer_to_resolve->Release();
	//		mHackerDevice->migotoResourceCount--;
	//	}
	//	if (depth_buffer_resolved)
	//	{
	//		depth_buffer_resolved->Release();
	//		mHackerDevice->migotoResourceCount--;
	//	}
	//	if (mRightDepthStencilView) {
	//		mRightDepthStencilView->Release();
	//		mHackerDevice->migotoResourceCount--;
	//	}
	//	delete this;
	//	return 0L;
	//}
	//return ulRef;
}
STDMETHODIMP_(void) HackerDepthStencilView::GetDevice(THIS_
	/* [annotation] */
	__out  ID3D11Device **ppDevice)
{
	LogDebug("HackerDepthStencilView::GetDevice(%p) returns %p\n", this, mHackerDevice);

	// Fix ref counting bug that slowly eats away at the device until we
	// crash. In FC4 this can happen after about 10 minutes, or when
	// running in windowed mode during launch.

	// Follow our rule of always calling the original call first to ensure that
	// any side-effects (including ref counting) are activated.
	mOrigDepthStencilView->GetDevice(ppDevice);

	// Return our wrapped device though.
	if (!(G->enable_hooks & EnableHooks::DEVICE))
		*ppDevice = mHackerDevice;
}

STDMETHODIMP HackerDepthStencilView::GetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__inout  UINT *pDataSize,
	/* [annotation] */
	__out_bcount_opt(*pDataSize)  void *pData)
{
	LogDebug("HackerDepthStencilView::GetPrivateData(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigDepthStencilView->GetPrivateData(guid, pDataSize, pData);
	LogDebug("  returns result = %x, DataSize = %d\n", hr, *pDataSize);

	return hr;
}

STDMETHODIMP HackerDepthStencilView::SetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in  UINT DataSize,
	/* [annotation] */
	__in_bcount_opt(DataSize)  const void *pData)
{
	LogInfo("HackerDepthStencilView::SetPrivateData(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());
	LogInfo("  DataSize = %d\n", DataSize);

	HRESULT hr = mOrigDepthStencilView->SetPrivateData(guid, DataSize, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

STDMETHODIMP HackerDepthStencilView::SetPrivateDataInterface(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in_opt  const IUnknown *pData)
{
	LogInfo("HackerDepthStencilView::SetPrivateDataInterface(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigDepthStencilView->SetPrivateDataInterface(guid, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}
void STDMETHODCALLTYPE HackerDepthStencilView::GetResource(THIS_
	/* [annotation] */
	_Outptr_  ID3D11Resource **ppResource)
{
	LogDebug("HackerDepthStencilView::GetResource(%p) \n", this);

	//mOrigDepthStencilView->GetResource(ppResource);
	//mHackerResource->mOrigResource->AddRef();
	//*ppResource = mHackerResource;
	if (mHackerResource) {
		mHackerResource->origResource->AddRef();
		*ppResource = mHackerResource->wrappedRealResource;
	}
	else
		mOrigDepthStencilView->GetResource(ppResource);
	LogInfo("  returns %p\n", ppResource ? *ppResource : NULL);
}
void STDMETHODCALLTYPE HackerDepthStencilView::GetDesc(THIS_
	/* [annotation] */
	_Out_  D3D11_DEPTH_STENCIL_VIEW_DESC *pDesc)
{
	LogDebug("HackerDepthStencilView::GetDesc(%p) \n", this);
	mOrigDepthStencilView->GetDesc(pDesc);
	if (pDesc && mHackerResource && mHackerResource->m_rt_stereo_mode == RenderTargetStereoMode::Array)
	{
		if (pDesc->ViewDimension == D3D11_DSV_DIMENSION_TEXTURE2DMSARRAY)
			pDesc->ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2DMS;
		else
			pDesc->ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
	}
}

//ID3D11View* HackerDepthStencilView::rightView()
//{
//	return mRightDepthStencilView;
//}
//
//ID3D11View* HackerDepthStencilView::origView()
//{
//	return mOrigDepthStencilView;
//}
