#include "HackerDeviceDirectMode3DV.h"
#include "HackerBuffer.h"
#include "HackerTexture1D.h"
#include "HackerTexture2D.h"
#include "HackerTexture3D.h"
#include "D3D11Wrapper.h"
HackerDeviceDirectMode3DV::HackerDeviceDirectMode3DV(ID3D11Device1* pDevice1, ID3D11DeviceContext1* pContext1, UINT UAVSlotCount) : HackerDeviceDirectMode(pDevice1, pContext1, UAVSlotCount)
	, nvapi_set_eye(Eye::Left)
{
	G->dm_game_3dvision_fix_direct_mode = true;
	G->dm_game_3dvision_fix = true;
	ActiveEyePtr((int*)&nvapi_set_eye);
}
template <typename DescType>
static const DescType* process_texture_override(uint32_t hash,
	StereoHandle mStereoHandle,
	const DescType* origDesc,
	DescType* newDesc,
	NVAPI_STEREO_SURFACECREATEMODE* newMode)
{
	*newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO;
	TextureOverrideMatches matches;
	TextureOverride* textureOverride = NULL;
	const DescType* ret = origDesc;
	unsigned i;

	NVAPI_STEREO_SURFACECREATEMODE gameMode = (NVAPI_STEREO_SURFACECREATEMODE)-1;
	NvAPI_Stereo_GetSurfaceCreationMode(mStereoHandle, &gameMode);
	if (gameMode == NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO)
		*newMode = gameMode;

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
			}

			if (!check_texture_override_iteration(textureOverride))
				continue;

			if (textureOverride->stereoMode != -1)
				*newMode = (NVAPI_STEREO_SURFACECREATEMODE)textureOverride->stereoMode;

			override_resource_desc(newDesc, textureOverride);
		}
	}
	return ret;
}
HRESULT __stdcall HackerDeviceDirectMode3DV::CreateBuffer(const D3D11_BUFFER_DESC* pDesc, const D3D11_SUBRESOURCE_DATA* pInitialData, ID3D11Buffer** ppBuffer)
{
	D3D11_BUFFER_DESC newDesc;
	const D3D11_BUFFER_DESC* pNewDesc = NULL;
	NVAPI_STEREO_SURFACECREATEMODE newMode;
	ID3D11Buffer* pBuffer = NULL;

	LogDebug("HackerDeviceDirectMode3DV::CreateBuffer called\n");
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
		if (!(pNewDesc->BindFlags & D3D11_BIND_CONSTANT_BUFFER) && (G->gEnableStereoSOBuffers == 1 || !(pNewDesc->BindFlags & D3D11_BIND_STREAM_OUTPUT)) && (G->gEnableStereoVertexBuffers == 1 || !(pNewDesc->BindFlags & D3D11_BIND_VERTEX_BUFFER)) && (G->gEnableStereoIndexBuffers == 1 || !(pNewDesc->BindFlags & D3D11_BIND_INDEX_BUFFER)))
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

HRESULT __stdcall HackerDeviceDirectMode3DV::CreateTexture1D(const D3D11_TEXTURE1D_DESC* pDesc, const D3D11_SUBRESOURCE_DATA* pInitialData, ID3D11Texture1D** ppTexture1D)
{
	D3D11_TEXTURE1D_DESC newDesc;
	const D3D11_TEXTURE1D_DESC* pNewDesc = NULL;
	NVAPI_STEREO_SURFACECREATEMODE newMode;
	uint32_t data_hash, hash;
	ID3D11Texture1D* pTexture1D = NULL;

	LogDebug("HackerDeviceDirectMode3DV::CreateTexture1D called\n");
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

HRESULT __stdcall HackerDeviceDirectMode3DV::CreateTexture2D(const D3D11_TEXTURE2D_DESC* pDesc, const D3D11_SUBRESOURCE_DATA* pInitialData, ID3D11Texture2D** ppTexture2D)
{
	D3D11_TEXTURE2D_DESC newDesc;
	const D3D11_TEXTURE2D_DESC* pNewDesc = NULL;
	NVAPI_STEREO_SURFACECREATEMODE newMode;
	ID3D11Texture2D* pTexture2D = NULL;

	LogDebug("HackerDeviceDirectMode3DV::CreateTexture2D called with parameters\n");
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
			else if (G->mResolutionInfo.width != G->mResolutionInfo.lastSeenSwapChainWidth || G->mResolutionInfo.height != G->mResolutionInfo.lastSeenSwapChainHeight) {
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

	// Override custom settings?
	pNewDesc = process_texture_override(hash, mStereoHandle, pDesc, &newDesc, &newMode);

	bool _rendertarget = false;
	bool _stereo = false;
	bool _video = false;
	RenderTargetStereoMode _rt_stereo_mode = RenderTargetStereoMode::Duplication;
	D3D11_TEXTURE2D_DESC dm_desc;
	ID3D11Texture2D* right_tex = nullptr;
	HRESULT hr;
	const D3D11_SUBRESOURCE_DATA* pNewInitialData = pInitialData;
	std::vector<D3D11_SUBRESOURCE_DATA> vecInitData;
	if ((pNewDesc->BindFlags & D3D11_BIND_VIDEO_ENCODER) || (pNewDesc->BindFlags & D3D11_BIND_DECODER))
	{
		_video = true;
		newMode = NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO;
	}
	LogDebug("    NvAPI surface create mode - %i \n", newMode);
	if (((pNewDesc->BindFlags & D3D11_BIND_RENDER_TARGET) || (pNewDesc->BindFlags & D3D11_BIND_DEPTH_STENCIL) || (pNewDesc->BindFlags & D3D11_BIND_UNORDERED_ACCESS)))
		_rendertarget = true;
	if (!_video && (_rendertarget || newMode == NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO))
	{
		dm_desc = *pNewDesc;
		if (newMode == NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO)
			_stereo = true;
		else if (newMode == NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO)
			_stereo = false;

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
		pNewDesc = &dm_desc;
	}

	LogDebug("  pNewDesc array_size = %i, stereo mode = %i, is_stereo = %i \n", pNewDesc->ArraySize, _rt_stereo_mode, _stereo);

	hr = GetPassThroughOrigDevice1()->CreateTexture2D(pNewDesc, pNewInitialData, &pTexture2D);
	// Register texture. Every one seen.
	if (hr == S_OK && ppTexture2D)
	{
		hook_resource(pTexture2D);
		if (newMode != NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO)
		{
			HackerTexture2D* pWrappedTexture = new HackerTexture2D(pTexture2D, this, pDesc, pNewDesc, _rt_stereo_mode, _stereo, right_tex, newMode != NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO, possibleGameResolution);
			*ppTexture2D = pWrappedTexture;
			if (_rendertarget)
			{
				if (!_stereo && possibly_stereo_resource(pNewDesc->Width, pNewDesc->Height))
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

	}
	else
		LogDebug("  failed to create texture, result = %x \n", hr);

	if (ppTexture2D && *ppTexture2D) LogDebug("  returns result = %x, handle = %p\n", hr, *ppTexture2D);
	return hr;
}

HRESULT __stdcall HackerDeviceDirectMode3DV::CreateTexture3D(const D3D11_TEXTURE3D_DESC* pDesc, const D3D11_SUBRESOURCE_DATA* pInitialData, ID3D11Texture3D** ppTexture3D)
{
	D3D11_TEXTURE3D_DESC newDesc;
	const D3D11_TEXTURE3D_DESC* pNewDesc = NULL;
	NVAPI_STEREO_SURFACECREATEMODE newMode;
	ID3D11Texture3D* pTexture3D = NULL;

	LogInfo("HackerDeviceDirectMode3DV::CreateTexture3D called with parameters\n");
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
			HackerTexture3D* pWrappedTex = new HackerTexture3D(pTexture3D, this, pNewDesc, right_tex);
			if (G->dm_texture3d_creation_heuristics && !_stereo && _rendertarget && possibly_stereo_resource(pNewDesc->Width, pNewDesc->Height))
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

HRESULT __stdcall HackerDeviceDirectMode3DV::CreateVertexShader(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11VertexShader** ppVertexShader)
{
	return HackerDevice::CreateVertexShader(pShaderBytecode, BytecodeLength, pClassLinkage, ppVertexShader);
}

HRESULT __stdcall HackerDeviceDirectMode3DV::CreateGeometryShader(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11GeometryShader** ppGeometryShader)
{
	return HackerDevice::CreateGeometryShader(pShaderBytecode, BytecodeLength, pClassLinkage, ppGeometryShader);
}

HRESULT __stdcall HackerDeviceDirectMode3DV::CreateGeometryShaderWithStreamOutput(const void* pShaderBytecode, SIZE_T BytecodeLength, const D3D11_SO_DECLARATION_ENTRY* pSODeclaration, UINT NumEntries, const UINT* pBufferStrides, UINT NumStrides, UINT RasterizedStream, ID3D11ClassLinkage* pClassLinkage, ID3D11GeometryShader** ppGeometryShader)
{
	return HackerDevice::CreateGeometryShaderWithStreamOutput(pShaderBytecode, BytecodeLength, pSODeclaration, NumEntries, pBufferStrides, NumStrides, RasterizedStream, pClassLinkage, ppGeometryShader);
}

HRESULT __stdcall HackerDeviceDirectMode3DV::CreatePixelShader(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11PixelShader** ppPixelShader)
{
	return HackerDevice::CreatePixelShader(pShaderBytecode, BytecodeLength, pClassLinkage, ppPixelShader);
}

HRESULT __stdcall HackerDeviceDirectMode3DV::CreateHullShader(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11HullShader** ppHullShader)
{
	return HackerDevice::CreateHullShader(pShaderBytecode, BytecodeLength, pClassLinkage, ppHullShader);
}

HRESULT __stdcall HackerDeviceDirectMode3DV::CreateDomainShader(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11DomainShader** ppDomainShader)
{
	return HackerDevice::CreateDomainShader(pShaderBytecode, BytecodeLength, pClassLinkage, ppDomainShader);
}

HRESULT __stdcall HackerDeviceDirectMode3DV::CreateComputeShader(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11ComputeShader** ppComputeShader)
{
	return HackerDevice::CreateComputeShader(pShaderBytecode, BytecodeLength, pClassLinkage, ppComputeShader);
}
