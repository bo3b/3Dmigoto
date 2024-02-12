#include "ThreadPool.h"
#include "HackerShader.h"
//#include "HackerDevice.h"
#include "Hunting.h"
#include "DirectModeShaderPatch.h"
#include "HackerContextDirectMode.h"
#include "HackerDXGI.h"
#include "HackerShaderResourceView.h"
template<class ID3D11Shader, class HackerShader, HRESULT(__stdcall ID3D11Device::* CreateShader)(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11Shader** ppShader)>
static ShaderRegexCache _ShaderReplacementRegEx(HackerShader *shader, HackerDevice* device, Geo11GPShaderCaches* pShaderCache)
{

	ID3D11Shader* patched_shader = NULL;
	string asm_text;
	bool patch_regex = false;
	HRESULT hr;
	wstring tagline(L"//");
	vector<::byte> patched_bytecode;
	vector<char> asm_vector;
	bool all_dm = true;

	ShaderRegexCache ret = ShaderRegexCache::NO_CACHE;

	EnterCriticalSectionPretty(&G->mCriticalSection);

	if (!shader->deferred_replacement_candidate)
		goto out_drop;

	// Remember that we have analysed this one so we don't check it again
	// (until config reload) regardless of whether we patch it or not:
	shader->deferred_replacement_processed = true;

	const void* bytecode = nullptr;
	SIZE_T bytecode_size = 0;

	ret = load_shader_regex_cache(shader, shader->mShaderType.c_str(), &patched_bytecode, &tagline, &shader->mShaderRegexReloadPending, G->SHADER_CACHE_PATH, pShaderCache);

	switch (ret) {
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

		ID3DBlob* byteCode = shader->byteCode;

		asm_text = BinaryToAsmText(byteCode->GetBufferPointer(),
			byteCode->GetBufferSize(),
			G->patch_cb_offsets,
			G->disassemble_undecipherable_custom_data);
		if (asm_text.empty())
			goto out_drop;

		try {
			patch_regex = apply_shader_regex_groups(&asm_text, shader->mShaderType.c_str(), &shader->shaderModel, shader, &tagline, G->SHADER_CACHE_PATH, pShaderCache, &all_dm);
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

		ret = ShaderRegexCache::PATCH;
		bytecode = patched_bytecode.data();
		bytecode_size = patched_bytecode.size();
		save_shader_regex_cache_bin(shader->mHash, shader->mShaderType.c_str(), bytecode, bytecode_size, G->SHADER_CACHE_PATH);
	}

	hr = (device->GetPassThroughOrigDevice1()->*CreateShader)(bytecode, bytecode_size,
		shader->linkage, &patched_shader);
	if (FAILED(hr)) {
		LogInfo("    *** Creating replacement shader failed\n");
		ret = ShaderRegexCache::NO_CACHE;
		goto out_drop;
	}
	// Update replacement map so we don't have to repeat this process.
	// Not updating the bytecode in the replaced shader map - we do that
	// elsewhere, but I think that is a bug. Need to untangle that first.
	if (shader->replacement)
		shader->replacement->Release();
	else
		device->migotoResourceCount++;
	shader->replacement = patched_shader;
	shader->infoText = tagline;

	// Now that we've finished updating our data structures we can drop the
	// critical section before calling into DirectX to bind the replacement
	// shader. This was necessary to avoid a deadlock with the resource
	// release tracker, but that now uses a different lock.
	if (shader->mShaderRegexReloadPending)
		shader->mShaderRegexReloadPending = false;
	LeaveCriticalSection(&G->mCriticalSection);
	return ret;
out_drop:
	if (shader->mShaderRegexReloadPending)
		shader->mShaderRegexReloadPending = false;
	LeaveCriticalSection(&G->mCriticalSection);
	return ret;
}
template<class ID3D11Shader, class HackerShader, HRESULT(__stdcall ID3D11Device::* CreateShader)(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11Shader** ppShader)>
static ShaderRegexCache _ShaderReplacementRegEx(HackerShader* shader, HackerDeviceDirectMode *device, Geo11GPShaderCaches* pShaderCache)
{
	ID3D11Shader* patched_shader = NULL;
	string asm_text;
	bool patch_regex = false;
	HRESULT hr;
	wstring tagline(L"//");
	vector<::byte> patched_bytecode;
	vector<char> asm_vector;
	bool all_dm = true;
	ShaderByteCode bytecodeOut;

	ShaderRegexCache ret = ShaderRegexCache::NO_CACHE;

	EnterCriticalSectionPretty(&G->shader_regex_cs);

	if (!shader->deferred_replacement_candidate)
		goto out_drop;

	// Remember that we have analysed this one so we don't check it again
	// (until config reload) regardless of whether we patch it or not:
	shader->deferred_replacement_processed = true;

	const void* bytecode = nullptr;
	SIZE_T bytecode_size = 0;

	ret = load_shader_regex_cache(shader, shader->mShaderType.c_str(), &patched_bytecode, &tagline, &shader->mShaderRegexReloadPending, G->SHADER_CACHE_PATH_DM, pShaderCache);
	switch (ret) {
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

		ID3DBlob* byteCode = shader->byteCode;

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
		ret = ShaderRegexCache::PATCH;
		if (G->GP.GP)
			save_shader_regex_cache_bin(shader->mHash, shader->mShaderType.c_str(), bytecode, bytecode_size, pShaderCache);
		else
			save_shader_regex_cache_bin(shader->mHash, shader->mShaderType.c_str(), bytecode, bytecode_size, G->SHADER_CACHE_PATH_DM);
	}

	hr = (device->GetPassThroughOrigDevice1()->*CreateShader)(bytecode, bytecode_size,
		shader->linkage, &patched_shader);
	if (FAILED(hr)) {
		LogInfo("    *** Creating replacement shader failed\n");
		ret = ShaderRegexCache::NO_CACHE;
		goto out_drop;
	}
	shader->mShaderFix = true;
	// Update replacement map so we don't have to repeat this process.
	// Not updating the bytecode in the replaced shader map - we do that
	// elsewhere, but I think that is a bug. Need to untangle that first.
	if (shader->replacement)
		shader->replacement->Release();
	else
		device->migotoResourceCount++;
	shader->replacement = patched_shader;
	shader->infoText = tagline;

	// Now that we've finished updating our data structures we can drop the
	// critical section before calling into DirectX to bind the replacement
	// shader. This was necessary to avoid a deadlock with the resource
	// release tracker, but that now uses a different lock.
	if (shader->mShaderRegexReloadPending)
		shader->mShaderRegexReloadPending = false;
	LeaveCriticalSection(&G->shader_regex_cs);
	return ret;

out_drop:
	if (shader->mShaderRegexReloadPending)
		shader->mShaderRegexReloadPending = false;
	LeaveCriticalSection(&G->shader_regex_cs);
	return ret;
}
template<class ID3D11Shader, class HackerShader, HRESULT(__stdcall ID3D11Device::* CreateShader)(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11Shader** ppShader)>
static ShaderRegexCache _ShaderReplacementRegEx(HackerShader* shader, HackerDeviceDirectMode* device, std::vector<UINT64> *pInProcess,  Geo11GPShaderCaches* pShaderCache)
{
	ID3D11Shader* patched_shader = NULL;
	string asm_text;
	bool patch_regex = false;
	HRESULT hr;
	wstring tagline(L"//");
	vector<::byte> patched_bytecode;
	vector<char> asm_vector;
	bool all_dm = true;
	ShaderByteCode bytecodeOut;

	ShaderRegexCache ret = ShaderRegexCache::NO_CACHE;

	EnterCriticalSectionPretty(&G->shader_regex_cs);

	if (!shader->deferred_replacement_candidate)
		goto out_drop;

	// Remember that we have analysed this one so we don't check it again
	// (until config reload) regardless of whether we patch it or not:
	//shader->deferred_replacement_processed = true;

	const void* bytecode = nullptr;
	SIZE_T bytecode_size = 0;

	ret = load_shader_regex_cache(shader, shader->mShaderType.c_str(), &patched_bytecode, &tagline, &shader->mShaderRegexReloadPending, G->SHADER_CACHE_PATH_DM, pShaderCache);

	switch (ret) {
	case ShaderRegexCache::NO_MATCH:
		LogInfo("%S %016I64x has cached ShaderRegex miss\n", shader->mShaderType.c_str(), shader->mHash);
		shader->deferred_replacement_processed = true;
		goto out_drop;
	case ShaderRegexCache::MATCH:
		LogInfo("Loaded %S %016I64x command list from ShaderRegex cache\n", shader->mShaderType.c_str(), shader->mHash);
		shader->deferred_replacement_processed = true;
		goto out_drop;
	case ShaderRegexCache::PATCH:
		LogInfo("Loaded %S %016I64x bytecode from ShaderRegex cache\n", shader->mShaderType.c_str(), shader->mHash);
		shader->deferred_replacement_processed = true;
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
		if (shader->mShaderRegexReloadPending)
			shader->mShaderRegexReloadPending = false;
		if (std::find(pInProcess->begin(), pInProcess->end(), shader->mHash) != pInProcess->end()) 
		{
			shader->deferred_replacement_async_posted = true;
			goto out_drop;
		}
		pInProcess->emplace_back(shader->mHash);
		std::unique_lock<std::mutex> regex_lck(G->posted_async_regex_mutex);
		G->posted_async_regex++;
		regex_lck.unlock();
		boost::asio::post(*(get_regex_async_pool()), [shader, pInProcess,  device, pShaderCache]()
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
				std::unique_lock<std::mutex> lck(G->mShaderOverrideReloadMtx);
				G->mShaderOverrideReloadCv.wait(lck, std::bind(&ShaderReloadingComplete));
				lck.unlock();
				if (asm_text.empty())
					goto out_drop;
				bool error = false;
				try {
					patch_regex = apply_shader_regex_groups(&asm_text, shader->mShaderType.c_str(), &shader_model, shader->mHash, nullptr, &tagline, G->SHADER_CACHE_PATH_DM, pShaderCache, &all_dm);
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
			out_drop:
				if (error)
				{
					wchar_t fileName[MAX_PATH];
					swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_ShaderRegex.txt", shader->mHash, shader->mShaderType.c_str());
					device->DMWritePatchFailure(&asm_text, fileName);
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

	hr = (device->GetPassThroughOrigDevice1()->*CreateShader)(bytecode, bytecode_size,
		shader->linkage, &patched_shader);
	if (FAILED(hr)) {
		LogInfo("    *** Creating replacement shader failed\n");
		ret = ShaderRegexCache::NO_CACHE;
		ID3DBlob* pBlobOrig;
		D3DCreateBlob(bytecode_size, &pBlobOrig);
		std::memcpy(pBlobOrig->GetBufferPointer(), bytecode, pBlobOrig->GetBufferSize());
		wchar_t origFileName[MAX_PATH];
		swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_ShaderRegex.txt", shader->mHash, shader->mShaderType.c_str());
		device->DMWritePatchFailure(pBlobOrig, origFileName);
		goto out_drop;
	}
	shader->mShaderFix = true;
	// Update replacement map so we don't have to repeat this process.
	// Not updating the bytecode in the replaced shader map - we do that
	// elsewhere, but I think that is a bug. Need to untangle that first.
	if (shader->replacement)
		shader->replacement->Release();
	else
		device->migotoResourceCount++;
	shader->replacement = patched_shader;
	shader->infoText = tagline;

	// Now that we've finished updating our data structures we can drop the
	// critical section before calling into DirectX to bind the replacement
	// shader. This was necessary to avoid a deadlock with the resource
	// release tracker, but that now uses a different lock.
	if (shader->mShaderRegexReloadPending)
		shader->mShaderRegexReloadPending = false;
	LeaveCriticalSection(&G->shader_regex_cs);
	return ret;

out_drop:
	if (shader->mShaderRegexReloadPending)
		shader->mShaderRegexReloadPending = false;
	LeaveCriticalSection(&G->shader_regex_cs);
	return ret;
}
template <void(__stdcall ID3D11DeviceContext::*OrigSetShaderResources)(THIS_
	UINT StartSlot,
	UINT NumViews,
	ID3D11ShaderResourceView *const *ppShaderResourceViews)>
static void _BindStereoResourcesForShaderFix(HackerShader *pShader, ID3D11DeviceContext*pContext)
{
	if (G->gForceStereo != 2)
	{
		// Set NVidia stereo texture.
		if (pShader->mHackerDevice->mStereoResourceView && G->StereoParamsReg >= 0) {
			LogDebug("  adding NVidia stereo parameter texture to shader resources in slot %i.\n", G->StereoParamsReg);

			(pContext->*OrigSetShaderResources)(G->StereoParamsReg, 1, &pShader->mHackerDevice->mStereoResourceView);
		}
		// Set constants from ini file if they exist
		if (pShader->mHackerDevice->mIniResourceView && G->IniParamsReg >= 0) {
			LogDebug("  adding ini constants as texture to shader resources in slot %i.\n", G->IniParamsReg);

			(pContext->*OrigSetShaderResources)(G->IniParamsReg, 1, &pShader->mHackerDevice->mIniResourceView);
		}
	}
	else {
		// Set constants from ini file if they exist
		if (pShader->mHackerDevice->mHackerIniResourceView && G->IniParamsReg >= 0) {
			LogDebug("  adding ini constants as texture to shader resources in slot %i.\n", G->IniParamsReg);

			(pContext->*OrigSetShaderResources)(G->IniParamsReg, 1, &pShader->mHackerDevice->mHackerIniResourceView->mOrigShaderResourceView);
		}
	}
}
void HackerShader::Delete()
{
	CleanupShaderMaps(this);
	EnterCriticalSectionPretty(&mHackerDevice->mHackerShadersCS);
	auto it = std::find(mHackerDevice->mHackerShaders.begin(), mHackerDevice->mHackerShaders.end(), this);
	if (it != mHackerDevice->mHackerShaders.end())
		mHackerDevice->mHackerShaders.erase(it);
	LeaveCriticalSection(&mHackerDevice->mHackerShadersCS);
	ReleaseResources();
}

void HackerShader::ReleaseResources()
{
	if (dm_pre_patched_bytecode == byteCode)
	{
		if (byteCode) {
			byteCode->Release();
		}
	}
	else {
		if (byteCode) {
			byteCode->Release();
		}
		if (dm_pre_patched_bytecode) {
			dm_pre_patched_bytecode->Release();
		}
	}
	byteCode = nullptr;
	dm_pre_patched_bytecode = nullptr;
	
	if (linkage) {
		linkage->Release();
		linkage = nullptr;
	}
	
	if (replacement == mNonFixedShader)
	{
		if (replacement) {
			replacement->Release();
			mHackerDevice->migotoResourceCount--;
		}
	}
	else {
		if (replacement) {
			replacement->Release();
			mHackerDevice->migotoResourceCount--;
		}
		if (mNonFixedShader) {
			mNonFixedShader->Release();
			mHackerDevice->migotoResourceCount--;
		}
	}
	replacement = nullptr;
	mNonFixedShader = nullptr;
}

ULONG HackerShader::AddRefGeo11()
{
	geo11Ref++;
	return mOrigShader->AddRef();
}

ULONG HackerShader::ReleaseGeo11()
{
	geo11Ref--;
	return wrappedShader->Release();
}

bool HackerShader::CopyToFixesPostShaderRegexDMPatching(bool all_dm, vector<::byte> *pPatched_bytecode, ShaderByteCode *pBytecodeOut, SIZE_T *pBytecodeSize)
{
	if (!all_dm)
		return (PatchD3D11ShaderReplacementDirectMode(pPatched_bytecode->data(), pPatched_bytecode->size(), G->StereoParamsReg, pBytecodeOut, pBytecodeSize, mShaderType.c_str(), -1, G->DMPerContextReg, false, -1, G->dm_max_transform, mContains2DUAV, -1, G->raster_transform_every_ret));
	else if (mContains2DUAV)
		return PatchD3D11ShaderDirectModeUAV(pPatched_bytecode->data(), pPatched_bytecode->size(), pBytecodeOut, pBytecodeSize);

	return false;
}

bool HackerShader::PostShaderRegexDMPatching(bool all_dm, vector<::byte>* pPatched_bytecode, ShaderByteCode * pBytecodeOut, SIZE_T * pBytecodeSize)
{
	return mHackerDevice->PostShaderRegexDMPatching(all_dm, pPatched_bytecode, pBytecodeOut, pBytecodeSize, mShaderType.c_str(), mContains2DUAV);
}

bool HackerShader::CopyToFixes(bool *pSuccess, string *pErrText, bool asm_enabled, std::wstring* pTagline)
{
	return CopyToFixes(pSuccess, pErrText, asm_enabled, byteCode, pTagline, nullptr);
}

bool HackerShader::CopyToFixes(bool *pSuccess, string *pErrText, bool asm_enabled, ID3DBlob *pBytecode, std::wstring* pTagline, const wchar_t *suffix)
{
	//bool success = false;
//	bool asm_enabled = !!(G->marking_actions & MarkingAction::ASM);
	//TO DO - get HLSL pathway working with direct mode. Currently there are issues:
	//- + cb10[0] oppose to -cb10[0]
	//SV_RenderTargetArrayIndex needs to be patched in as semantic name (and ox rather than ox.x)
	//after fixing those two things in a shader it still doesn't seem to work properly, needs more investigation
	//probably need to change the constant buffer definitions (are they even all floats?)
	string asmText, hlslText;
	if (G->marking_actions & MarkingAction::HLSL) {
		// TODO: Allow the decompiler to parse the patched CB offsets
		// and move this line back to the common code path:
		//asmText = BinaryToAsmText(pBytecode->GetBufferPointer(), pBytecode->GetBufferSize(), false);
		//if (asmText.empty())
		//	return true;

		//// Save the decompiled text, and ASM text into the HLSL .txt source file:
		//*pSuccess = WriteHLSL(&asmText, &hlslText, pErrText, mHash, this, byteCode, mHackerDevice, asm_enabled, pTagline, nullptr, suffix);
		//if (*pSuccess)
		//	return true;
		//else if (asm_enabled)
		//	LogOverlay(LOG_NOTICE, "> HLSL decompilation failed. Falling back to assembly\n");
		asmText = BinaryToAsmText(pBytecode->GetBufferPointer(), pBytecode->GetBufferSize(), false);
		if (asmText.empty())
			return true;
		hlslText = Decompile(pBytecode->GetBufferPointer(), &asmText, true);
		if (G->patch_cb_offsets)
		{
			asmText = BinaryToAsmText(pBytecode->GetBufferPointer(), pBytecode->GetBufferSize(), true);
			if (asmText.empty())
				return true;
		}
	}
	else {
		asmText = BinaryToAsmText(pBytecode->GetBufferPointer(), pBytecode->GetBufferSize(), G->patch_cb_offsets);
		if (asmText.empty())
			return true;
	}

	//if (G->gForceStereo == 2 || asm_enabled) {
	//	asmText = BinaryToAsmText(pBytecode->GetBufferPointer(), pBytecode->GetBufferSize(), G->patch_cb_offsets);
	//	if (asmText.empty())
	//		return true;

		*pSuccess = WriteASM(&asmText, &hlslText, pErrText, mHash, this, mHackerDevice, G->SHADER_PATH_DM, pTagline, &timeStamp, suffix);
		return true;
	//}
	//return false;
}

bool HackerShader::CopyToFixesFullname(bool * pSuccess, string * pErrText, bool asm_enabled, ID3DBlob * pBytecode, wchar_t * fullname)
{
	//bool success = false;
//	bool asm_enabled = !!(G->marking_actions & MarkingAction::ASM);
	//TO DO - get HLSL pathway working with direct mode. Currently there are issues:
	//- + cb10[0] oppose to -cb10[0]
	//SV_RenderTargetArrayIndex needs to be patched in as semantic name (and ox rather than ox.x)
	//after fixing those two things in a shader it still doesn't seem to work properly, needs more investigation
	//probably need to change the constant buffer definitions (are they even all floats?)
	string asmText, hlslText;
	if (G->marking_actions & MarkingAction::HLSL) {

		asmText = BinaryToAsmText(pBytecode->GetBufferPointer(), pBytecode->GetBufferSize(), false);
		if (asmText.empty())
			return true;
		hlslText = Decompile(pBytecode->GetBufferPointer(), &asmText, true);
		if (G->patch_cb_offsets)
		{
			asmText = BinaryToAsmText(pBytecode->GetBufferPointer(), pBytecode->GetBufferSize(), true);
			if (asmText.empty())
				return true;
		}
		// TODO: Allow the decompiler to parse the patched CB offsets
		// and move this line back to the common code path:
		//asmText = BinaryToAsmText(pBytecode->GetBufferPointer(), pBytecode->GetBufferSize(), false);
		//if (asmText.empty())
		//	return true;

		//// Save the decompiled text, and ASM text into the HLSL .txt source file:
		//*pSuccess = WriteHLSL(&asmText, &hlslText, pErrText, pBytecode, fullname, nullptr, nullptr);
			//WriteHLSL(&asmText, &hlslText, pErrText, mHash, this, byteCode, mHackerDevice, asm_enabled, suffix);
		//*pSuccess = true;
		//if (*pSuccess)
		//	return true;
		//else if (asm_enabled)
		//	LogOverlay(LOG_NOTICE, "> HLSL decompilation failed. Falling back to assembly\n");
	}
	else {
		asmText = BinaryToAsmText(pBytecode->GetBufferPointer(), pBytecode->GetBufferSize(), G->patch_cb_offsets);
		if (asmText.empty())
			return true;
	}

	/*if (G->gForceStereo == 2 || asm_enabled) {
		if (asmText.empty())
		{
			asmText = BinaryToAsmText(pBytecode->GetBufferPointer(), pBytecode->GetBufferSize(), G->patch_cb_offsets);
			if (asmText.empty())
				return true;
		}*/
		*pSuccess = WriteASM(&asmText, &hlslText, pErrText, fullname);
			//WriteASM(&asmText, &hlslText, pErrText, mHash, this, mHackerDevice, nullptr, suffix);
		return true;
	//}
	//return false;
}

//void HackerShader::ReleaseDMGeometryShaders()
//{
//}

//HackerShader::HackerShader(HackerDevice *pHackerDevice, ID3D11DeviceChild *pShader, UINT64 hash, bool shaderFix, bool DMstereoTex, bool DMstereoRes, std::map<UINT, UINT> *pBoundTextures)
//	: mHackerDevice(pHackerDevice), mOrigShader(pShader), mHash(hash), mShaderFix(shaderFix), mDMstereoTex(DMstereoTex), mDMstereoRes(DMstereoRes), mBoundTextures(pBoundTextures != nullptr ? *pBoundTextures : std::map<UINT, UINT>())
//{
//
//}
HackerShader::HackerShader(HackerDevice *pHackerDevice, ID3D11DeviceChild *pShader, ID3D11DeviceChild *pNonFixedShader, UINT64 hash, std::wstring shaderType, bool shaderFix, bool shaderFixHlsl, ShaderOverride *pShaderOverride, std::wstring *pinfoText, std::vector<UINT> *pBoundTextures, std::vector<UINT>* pBoundTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV)//, std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite)//std::map<UINT, UINT> *pBoundTextures)
	: mHackerDevice(pHackerDevice), mOrigShader(pShader), mNonFixedShader(pNonFixedShader), mHash(hash), mShaderFix(shaderFix), mShaderFixHLSL(shaderFixHlsl), mBoundTextures(pBoundTextures != nullptr ? *pBoundTextures : std::vector<UINT>()), dm_pre_patched_bytecode(nullptr), linkage(nullptr), byteCode(nullptr), replacement(nullptr), found(false), deferred_replacement_candidate(false), deferred_replacement_processed(nullptr), mShaderOverride(pShaderOverride)
	, mShaderType(shaderType)//, //mScissorRectShaderPermitted(scissorRectShaderPermitted)//, mUAVsInput(pUAVsRead ? *pUAVsRead : std::vector<UINT>()), mUAVsOutput(pUAVsWrite ? *pUAVsWrite : std::vector<UINT>())
	, infoText(pinfoText ? *pinfoText : L""), mUAVs(pUAVs ? *pUAVs : std::vector<std::pair<UINT, UAVAccess>>())//, mUAVsWrite(pUAVsWrite ? *pUAVsWrite : std::vector<UINT>())
	, shaderModel("")
	, geo11Ref(0)
	, mShaderRegexReloadPending(false)
	, mContains2DUAV(contains2DUAV)
	, deferred_replacement_async_posted(false)
	, mBoundTexturesOrig(pBoundTexturesOrig != nullptr ? *pBoundTexturesOrig : std::vector<UINT>())
	, mUAVsOrig(pUAVsOrig != nullptr ? *pUAVsOrig : std::vector<std::pair<UINT, UAVAccess>>())
	//: mHackerDevice(pHackerDevice), mOrigShader(pShader), mNonFixedShader(pNonFixedShader), mHash(hash), mShaderFix(shaderFix), mBoundTextures(pBoundTextures != nullptr ? *pBoundTextures : std::map<UINT, UINT>()), dm_pre_patched_bytecode(nullptr), linkage(nullptr), byteCode(nullptr), replacement(nullptr), found(false), deferred_replacement_candidate(false), deferred_replacement_processed(nullptr)
{

}

bool HackerShader::RevertShader(HackerDevice* pDevice)
{
	if (!mNonFixedShader)
		return false;

	if (mNonFixedShader == replacement)
		return false;

	LogInfo("Reverting %016llx not found in ShaderFixes\n", mHash);

	if (replacement) {
		replacement->Release();
		pDevice->migotoResourceCount--;
	}

	mNonFixedShader->AddRef();
	replacement = mNonFixedShader;
	timeStamp = { 0 };
	infoText.clear();

	// Any shaders that we revert become candidates for auto
	// patching. Elsewhere, when reloading the config we also clear
	// the processed flag so that any updated patterns in the ini
	// will be [re]applied:
	mShaderFix = false;

	return true;
}

bool HackerShader::RevertShader(HackerDeviceDirectMode* pDevice)
{
	return HackerShader::RevertShader((HackerDevice*)pDevice);
}

bool HackerRasterizerShader::CopyToFixesPostShaderRegexDMPatching(bool all_dm, vector<::byte> *pPatched_bytecode, ShaderByteCode *pBytecodeOut, SIZE_T *pBytecodeSize)
{
	if (mVPosReg >= 0) {
		if (!all_dm)
			return (PatchD3D11ShaderReplacementDirectMode(pPatched_bytecode->data(), pPatched_bytecode->size(), G->StereoParamsReg, pBytecodeOut, pBytecodeSize, mShaderType.c_str(), mContainsRTArrayIndex ? -1 : mMaxReg, G->DMPerContextReg, true, -1, G->dm_max_transform, mContains2DUAV, mVPosReg, G->raster_transform_every_ret));
		else if (!mContainsRTArrayIndex)
			return (PatchD3D11ShaderReplacementDirectMode(pPatched_bytecode->data(), pPatched_bytecode->size(), G->StereoParamsReg, pBytecodeOut, pBytecodeSize, mShaderType.c_str(), mMaxReg, G->DMPerContextReg, false, -1, G->dm_max_transform, mContains2DUAV, mVPosReg, G->raster_transform_every_ret));
		else if (mContains2DUAV)
			return PatchD3D11ShaderDirectModeUAV(pPatched_bytecode->data(), pPatched_bytecode->size(), pBytecodeOut, pBytecodeSize);
		return false;
	}
	else if (!all_dm) 
		return (PatchD3D11ShaderReplacementDirectMode(pPatched_bytecode->data(), pPatched_bytecode->size(), G->StereoParamsReg, pBytecodeOut, pBytecodeSize, mShaderType.c_str(), -1, G->DMPerContextReg, false, -1, G->dm_max_transform, mContains2DUAV, -1, G->raster_transform_every_ret));
	else if (mContains2DUAV)
		return PatchD3D11ShaderDirectModeUAV(pPatched_bytecode->data(), pPatched_bytecode->size(), pBytecodeOut, pBytecodeSize);
	return false;
}
bool HackerVertexShader::PostShaderRegexDMPatching(bool all_dm, vector<::byte>* pPatched_bytecode, ShaderByteCode * pBytecodeOut, SIZE_T * pBytecodeSize)
{
	return mHackerDevice->PostShaderRegexDMPatchingRasterizer(all_dm, pPatched_bytecode, pBytecodeOut, pBytecodeSize, mMaxReg, mVPosReg, mContainsRTArrayIndex, L"vs", G->DX10VSCBNumber, mContains2DUAV);
}
bool HackerVertexShader::CopyToFixes(bool * pSuccess, string * pErrText, bool asm_enabled, std::wstring* pTagline)
{
	bool complete = HackerShader::CopyToFixes(pSuccess, pErrText, asm_enabled, pTagline);
	if (!*pSuccess)
		return complete;
	if (mHudShader)
		complete = HackerShader::CopyToFixes(pSuccess, pErrText, asm_enabled, mHudBytecode, pTagline, L"hud");
	if (!*pSuccess)
		return complete;
	if (mAutoScissorShader)
		complete = HackerShader::CopyToFixes(pSuccess, pErrText, asm_enabled, mAutoScissorBytecode, pTagline, L"autoscissor");
	return complete;
}
bool HackerVertexShader::CopyToFixesPostShaderRegexDMPatching(bool all_dm, vector<::byte>* pPatched_bytecode, ShaderByteCode* pBytecodeOut, SIZE_T* pBytecodeSize)
{
	if (mVPosReg >= 0) {
		if (!all_dm)
			return (PatchD3D11ShaderReplacementDirectMode(pPatched_bytecode->data(), pPatched_bytecode->size(), G->StereoParamsReg, pBytecodeOut, pBytecodeSize, mShaderType.c_str(), mContainsRTArrayIndex ? -1 : mMaxReg, G->DMPerContextReg, true, G->DX10VSCBNumber, G->dm_max_transform, mContains2DUAV, mVPosReg, G->raster_transform_every_ret));
		else if (!mContainsRTArrayIndex)
			return (PatchD3D11ShaderReplacementDirectMode(pPatched_bytecode->data(), pPatched_bytecode->size(), G->StereoParamsReg, pBytecodeOut, pBytecodeSize, mShaderType.c_str(), mMaxReg, G->DMPerContextReg, false, G->DX10VSCBNumber, G->dm_max_transform, mContains2DUAV, mVPosReg, G->raster_transform_every_ret));
		else if (mContains2DUAV)
			return (PatchD3D11ShaderDirectModeUAV(pPatched_bytecode->data(), pPatched_bytecode->size(), pBytecodeOut, pBytecodeSize));
		return false;

	}
	else if (!all_dm) 
		return (PatchD3D11ShaderReplacementDirectMode(pPatched_bytecode->data(), pPatched_bytecode->size(), G->StereoParamsReg, pBytecodeOut, pBytecodeSize, mShaderType.c_str(), -1, G->DMPerContextReg, false, G->DX10VSCBNumber, G->dm_max_transform, mContains2DUAV, -1, G->raster_transform_every_ret));
	else if (mContains2DUAV)
		return (PatchD3D11ShaderDirectModeUAV(pPatched_bytecode->data(), pPatched_bytecode->size(), pBytecodeOut, pBytecodeSize));
	return false;
}
void HackerVertexShader::BindStereoResourcesForShaderFix(ID3D11DeviceContext* pContext)
{
	_BindStereoResourcesForShaderFix<&ID3D11DeviceContext::VSSetShaderResources>(this, pContext);
}
template<void(__stdcall ID3D11DeviceContext::* OrigSetSRVs)(UINT StartSlot, UINT NumSRVs, ID3D11ShaderResourceView* const* ppSRVs)>
static void _BindBuffers(HackerContextDirectMode* pContext, DrawCallInfoDM* call_info, ID3D11ShaderResourceView **ppCurrentlyBound, HackerShader *pHackerShader) 
{
	if (*ppCurrentlyBound == nullptr)
	{
		(pContext->GetActualPassThroughOrigContext1()->*OrigSetSRVs)(G->StereoParamsReg, 1, &call_info->eyeBufferPair->pCurrent);
//		(pContext->GetActualPassThroughOrigContext1()->*OrigSetSRVs)(G->DMEyeAgnosticReg, 1, &pHackerShader->mHackerDevice->eyeAgnosticSRV);
	}
	else if (*ppCurrentlyBound != call_info->eyeBufferPair->pCurrent)
		(pContext->GetActualPassThroughOrigContext1()->*OrigSetSRVs)(G->StereoParamsReg, 1, &call_info->eyeBufferPair->pCurrent);

	if (call_info->duplicate)
	{
		pContext->dmPerDrawBufferSwitch[call_info->dmPerDrawBufferSwitchCount] = OrigSetSRVs;
		call_info->dmPerDrawBufferSwitchCount++;
		*ppCurrentlyBound = call_info->eyeBufferPair->pOtherEye;
	}
	else
		*ppCurrentlyBound = call_info->eyeBufferPair->pCurrent;
}
template<void(__stdcall ID3D11DeviceContext::* OrigSetSRVs)(UINT StartSlot, UINT NumSRVs, ID3D11ShaderResourceView* const* ppSRVs)>
static void _BindMonoBuffers(HackerContextDirectMode* pContext, DrawCallInfoDM* call_info, ID3D11ShaderResourceView** ppCurrentlyBound, HackerShader* pHackerShader)
{
	if (*ppCurrentlyBound == nullptr || *ppCurrentlyBound != call_info->monoEyeBufferPair->pCurrent)
		(pContext->GetActualPassThroughOrigContext1()->*OrigSetSRVs)(G->StereoParamsReg, 1, &call_info->monoEyeBufferPair->pCurrent);

	if (call_info->duplicate)
	{
		pContext->dmPerDrawMonoBufferSwitch[call_info->dmPerDrawMonoBufferSwitchCount] = OrigSetSRVs;
		call_info->dmPerDrawMonoBufferSwitchCount++;
		*ppCurrentlyBound = call_info->monoEyeBufferPair->pOtherEye;
	}
	else
		*ppCurrentlyBound = call_info->monoEyeBufferPair->pCurrent;
}
void HackerVertexShader::BindBuffers(HackerContextDirectMode* pContext, DrawCallInfoDM* call_info)
{
	_BindBuffers<&ID3D11DeviceContext::VSSetShaderResources>(pContext, call_info, &pContext->vsBoundPerEyeBuffer, this);
}
void HackerVertexShader::BindMonoBuffers(HackerContextDirectMode* pContext, DrawCallInfoDM* call_info)
{
	_BindMonoBuffers<&ID3D11DeviceContext::VSSetShaderResources>(pContext, call_info, &pContext->vsBoundPerEyeBuffer, this);
}
//void HackerVertexShader::SwitchPerEyeBuffer(HackerContext * pContext, ID3D11Buffer * pBuffer)
//{
//	pContext->GetActualPassThroughOrigContext1()->VSSetConstantBuffers(G->DMPerEyeReg, 1, &pBuffer);
//}

//void HackerVertexShader::DeferredSetRealShader(HackerContext* pContext)
//{
//	//if (mAutoScissorShader)
//	pContext->DeferredSetVSShader(pContext->mSetRealVertexShader);
//}

void HackerVertexShader::DeferredSetAutoScissorShader(HackerContextDirectMode* pContext)
{
	if (pContext->mSetRealShaderVS != mAutoScissorShader) {
		pContext->GetActualPassThroughOrigContext1()->VSSetShader(mAutoScissorShader, pContext->mNumClassInstancesVS > 0 ? pContext->mSetVertexClassInstances.data() : nullptr, pContext->mNumClassInstancesVS);
		pContext->mSetRealShaderVS = mAutoScissorShader;
	}
}

void HackerVertexShader::DeferredSetNonTransformShader(HackerContextDirectMode* pContext)
{
	if (pContext->mSetRealShaderVS != mNonTransformShader) {
		pContext->GetActualPassThroughOrigContext1()->VSSetShader(mNonTransformShader, pContext->mNumClassInstancesVS > 0 ? pContext->mSetVertexClassInstances.data() : nullptr, pContext->mNumClassInstancesVS);
		pContext->mSetRealShaderVS = mNonTransformShader;
	}
}

void HackerVertexShader::SetPerContextBuffer(HackerContextDirectMode* pContext)
{
	if (pContext->defer_BindPerContextBufferVS) {
		pContext->GetActualPassThroughOrigContext1()->VSSetConstantBuffers(G->DMPerContextReg, 1, &pContext->per_context_buf);
		pContext->defer_BindPerContextBufferVS = false;
	}
}

void HackerVertexShader::DeferredSetHudShader(HackerContextDirectMode* pContext)
{
	if (pContext->mSetRealShaderVS != mHudShader) {
		pContext->GetActualPassThroughOrigContext1()->VSSetShader(mHudShader, pContext->mNumClassInstancesVS > 0 ? pContext->mSetVertexClassInstances.data() : nullptr, pContext->mNumClassInstancesVS);
		pContext->mSetRealShaderVS = mHudShader;
	}
}

void HackerVertexShader::DeferredSetTransformAutoScissorShader(HackerContextDirectMode* pContext)
{
	if (pContext->mSetRealShaderVS != mAutoScissorShader) {
		pContext->GetActualPassThroughOrigContext1()->VSSetShader(mAutoScissorShader, pContext->mNumClassInstancesVS > 0 ? pContext->mSetVertexClassInstances.data() : nullptr, pContext->mNumClassInstancesVS);
		pContext->mSetRealShaderVS = mAutoScissorShader;
	}
}
void HackerVertexShader::DeferredSetTransformShader(HackerContextDirectMode* pContext)
{
	if (pContext->mSetRealShaderVS != mOrigShader) {
		pContext->GetActualPassThroughOrigContext1()->VSSetShader(mOrigShader, pContext->mNumClassInstancesVS > 0 ? pContext->mSetVertexClassInstances.data() : nullptr, pContext->mNumClassInstancesVS);
		pContext->mSetRealShaderVS = mOrigShader;
	}
}

void HackerVertexShader::DeferredSetReplacementShader(HackerContextDirectMode* pContext)
{
	if (pContext->mSetRealShaderVS != reinterpret_cast<ID3D11VertexShader*>(replacement)) {
		pContext->GetActualPassThroughOrigContext1()->VSSetShader(reinterpret_cast<ID3D11VertexShader*>(replacement), pContext->mNumClassInstancesVS > 0 ? pContext->mSetVertexClassInstances.data() : nullptr, pContext->mNumClassInstancesVS);
		pContext->mSetRealShaderVS = reinterpret_cast<ID3D11VertexShader*>(replacement);
	}
}

void HackerVertexShader::DeferredSetNonFixedShader(HackerContextDirectMode* pContext)
{
	if (pContext->mSetRealShaderVS != mNonFixedShaderVS) {
		pContext->GetActualPassThroughOrigContext1()->VSSetShader(mNonFixedShaderVS, pContext->mNumClassInstancesVS > 0 ? pContext->mSetVertexClassInstances.data() : nullptr, pContext->mNumClassInstancesVS);
		pContext->mSetRealShaderVS = mNonFixedShaderVS;
	}
}

ShaderRegexCache HackerVertexShader::ShaderReplacementRegEx(HackerDevice* pDevice)
{
	return _ShaderReplacementRegEx<ID3D11VertexShader, HackerVertexShader, &ID3D11Device::CreateVertexShader>(this, pDevice, nullptr);
}

ShaderRegexCache HackerVertexShader::ShaderReplacementRegEx(HackerDeviceDirectMode* pDevice)
{
	return _ShaderReplacementRegEx<ID3D11VertexShader, HackerVertexShader, &ID3D11Device::CreateVertexShader>(this, pDevice, &G->GP.GPVSShaderCache);
}

ShaderRegexCache HackerVertexShader::ShaderReplacementRegExAsync(HackerDevice* pDevice)
{
	//TODO - implement 3DMigoto async
	return ShaderRegexCache::NO_CACHE;
}

ShaderRegexCache HackerVertexShader::ShaderReplacementRegExAsync(HackerDeviceDirectMode* pDevice)
{
	return _ShaderReplacementRegEx<ID3D11VertexShader, HackerVertexShader, &ID3D11Device::CreateVertexShader>(this, pDevice, &G->vs_regex_in_process, &G->GP.GPVSShaderCache);
}

bool HackerVertexShader::RevertShader(HackerDevice* pDevice)
{
	return HackerShader::RevertShader(pDevice);
}

bool HackerVertexShader::RevertShader(HackerDeviceDirectMode* pDevice)
{
	ID3DBlob* byteCodeBlob = nullptr;
	if (dm_pre_patched_bytecode)
		byteCodeBlob = dm_pre_patched_bytecode;
	else
		byteCodeBlob = byteCode;
	if (!byteCodeBlob)
		goto out;
	if (dm_pre_patched_bytecode)
	{
		int maxReg = -1;
		DMShaderReflection(dm_pre_patched_bytecode->GetBufferPointer(), dm_pre_patched_bytecode->GetBufferSize(), &mBoundTexturesOrig, &mUAVsOrig, &mContains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &mVPosReg, nullptr, &maxReg, &mContainsRTArrayIndex);
		if (maxReg >= 0)
			mMaxReg = (UINT)maxReg;
		mBoundTextures = mBoundTexturesOrig;
		mUAVs = mUAVsOrig;
	}
	else
		DMShaderReflection(byteCodeBlob->GetBufferPointer(), byteCodeBlob->GetBufferSize(), nullptr, nullptr, &mContains2DUAV, G->StereoParamsReg, G->IniParamsReg);

	if (!mNonFixedShaderVS) {
		pDevice->CreateNonFixedVertexShader(mHash, byteCodeBlob->GetBufferPointer(), byteCodeBlob->GetBufferSize(), linkage, &mNonFixedShaderVS, mVPosReg, mMaxReg, mContainsRTArrayIndex, mContains2DUAV);
		HackerShader::mNonFixedShader = mNonFixedShaderVS;
	}
	if (!mNonTransformShader)
	{
		HRESULT hr = E_FAIL;
		if (mContains2DUAV)
		{
			std::vector<uint32_t> bytecodeOut;
			SIZE_T bytecodeSizeOut = 0;
			if (PatchD3D11ShaderDirectModeUAV(byteCodeBlob->GetBufferPointer(), byteCodeBlob->GetBufferSize(), &bytecodeOut, &bytecodeSizeOut))
			{
				hr = pDevice->GetPassThroughOrigDevice1()->CreateVertexShader(bytecodeOut.data(), bytecodeSizeOut, linkage, &mNonTransformShader);
				if (FAILED(hr)) {
					LogInfo("    error creating 2D UAV patched shader.\n");
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(byteCodeBlob->GetBufferSize(), &pBlobOrig);
					memcpy(pBlobOrig->GetBufferPointer(), byteCodeBlob->GetBufferPointer(), pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", mHash, L"vs");
					pDevice->DMWritePatchFailure(pBlobOrig, origFileName);

					ID3DBlob* pBlobUAVArray;
					D3DCreateBlob(bytecodeSizeOut, &pBlobUAVArray);
					memcpy(pBlobUAVArray->GetBufferPointer(), bytecodeOut.data(), pBlobUAVArray->GetBufferSize());
					wchar_t _fileName[MAX_PATH];
					swprintf_s(_fileName, MAX_PATH, L"%016llx-%ls_UAVArray.txt", mHash, L"vs");
					pDevice->DMWritePatchFailure(pBlobUAVArray, _fileName);
				}
			}
			else {
				LogInfo("    error creating 2D UAV patched shader.\n");
				ID3DBlob* pBlobOrig;
				D3DCreateBlob(byteCodeBlob->GetBufferSize(), &pBlobOrig);
				memcpy(pBlobOrig->GetBufferPointer(), byteCodeBlob->GetBufferPointer(), pBlobOrig->GetBufferSize());
				wchar_t origFileName[MAX_PATH];
				swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", mHash, L"vs");
				pDevice->DMWritePatchFailure(pBlobOrig, origFileName);
			}
		}
		if (FAILED(hr))
			hr = pDevice->GetPassThroughOrigDevice1()->CreateVertexShader(byteCodeBlob->GetBufferPointer(), byteCodeBlob->GetBufferSize(), linkage, &mNonTransformShader);
		if (FAILED(hr)) {
			LogInfo("    error creating shader.\n");
		}
	}
	if (G->matrix_analyzer && G->dm_hud_detection > 0 && !mHudShader)
	{
		pDevice->CreateHudVertexShader(mHash, m_matrices, byteCodeBlob->GetBufferPointer(), byteCodeBlob->GetBufferSize(), mMaxReg, mContains2DUAV, mVPosReg, maxInputReg, mPosMatrixRelAddress, linkage, &mHudShader, &mHudBytecode);
	}
out:
	return HackerShader::RevertShader(pDevice);
}

//void HackerVertexShader::SetAutoScissorShader(HackerContext* pContext)
//{
//	pContext->GetActualPassThroughOrigContext1()->VSSetShader(mAutoScissorShader, pContext->mSetVertexClassInstances.data(), pContext->mNumClassInstancesVS);
//}

//HackerVertexShader::HackerVertexShader(HackerDevice * pHackerDevice, ID3D11VertexShader * pVertexShader, UINT64 hash, bool shaderFix, std::unordered_map<std::string, buffer_info>* pMatrices, bool DMstereoTex, bool DMstereoRes, std::map<UINT, UINT>* pBoundTextures, std::size_t *pOutput_signature, std::array<ID3D11GeometryShader*, 9> *dm_geometry_shaders)
//	: HackerShader(pHackerDevice, pVertexShader, hash, shaderFix, DMstereoTex, DMstereoRes, pBoundTextures), mOrigShader(pVertexShader), m_matrices(pMatrices != nullptr ? *pMatrices : std::unordered_map<std::string, buffer_info>()), matrix_blacklisted(std::string()), m_output_signature(pOutput_signature ? *pOutput_signature : 0),
//	m_GS_PointList(dm_geometry_shaders ? (*dm_geometry_shaders)[0] : nullptr), m_GS_LineStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[1] : nullptr), m_GS_LineAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[2] : nullptr), m_GS_TriangleStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[3] : nullptr), m_GS_TriangleAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[4] : nullptr), m_GS_LineList(dm_geometry_shaders ? (*dm_geometry_shaders)[5] : nullptr), m_GS_LineAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[6] : nullptr), m_GS_TriangleList(dm_geometry_shaders ? (*dm_geometry_shaders)[7] : nullptr), m_GS_TriangleAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[8] : nullptr)
//{
//}
//
//HackerVertexShader::HackerVertexShader(HackerDevice *pHackerDevice, ID3D11VertexShader * pVertexShader, UINT64 hash, bool shaderFix, bool DMstereoTex, bool DMstereoRes, std::map<UINT, UINT> *pBoundTextures, std::size_t *pOutput_signature, std::array<ID3D11GeometryShader*, 9> *dm_geometry_shaders)
//	: HackerShader(pHackerDevice, pVertexShader, hash, shaderFix, DMstereoTex, DMstereoRes, pBoundTextures), mOrigShader(pVertexShader), m_matrices(std::unordered_map<std::string, buffer_info>()), matrix_blacklisted(std::string()), m_output_signature(pOutput_signature ? *pOutput_signature : 0),
//	m_GS_PointList(dm_geometry_shaders ? (*dm_geometry_shaders)[0] : nullptr), m_GS_LineStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[1] : nullptr), m_GS_LineAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[2] : nullptr), m_GS_TriangleStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[3] : nullptr), m_GS_TriangleAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[4] : nullptr), m_GS_LineList(dm_geometry_shaders ? (*dm_geometry_shaders)[5] : nullptr), m_GS_LineAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[6] : nullptr), m_GS_TriangleList(dm_geometry_shaders ? (*dm_geometry_shaders)[7] : nullptr), m_GS_TriangleAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[8] : nullptr)
//{
//
//}
//HackerVertexShader::HackerVertexShader(HackerDevice * pHackerDevice, ID3D11VertexShader * pVertexShader, ID3D11VertexShader *pNonFixedShader, UINT64 hash, bool shaderFix, std::unordered_map<std::string, buffer_info>* pMatrices, ID3D11VertexShader *pHudShader, std::map<UINT, UINT>* pBoundTextures, std::size_t *pOutput_signature, std::array<ID3D11GeometryShader*, 9> *dm_geometry_shaders)//, ID3D11VertexShader *p_VS_DMPatched)
//	: HackerShader(pHackerDevice, pVertexShader, pNonFixedShader, hash, shaderFix, pBoundTextures), mOrigShader(pVertexShader), mNonFixedShader(pNonFixedShader), m_matrices(pMatrices != nullptr ? *pMatrices : std::unordered_map<std::string, buffer_info>()), matrix_blacklisted(std::string()), m_output_signature(pOutput_signature ? *pOutput_signature : 0), //m_VS_DMPatched(p_VS_DMPatched),
//	//m_GS_PointList_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[0] : nullptr), m_GS_LineStrip_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[1] : nullptr), m_GS_LineAdjStrip_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[2] : nullptr), m_GS_TriangleStrip_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[3] : nullptr), m_GS_TriangleAdjStrip_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[4] : nullptr), m_GS_LineList_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[5] : nullptr), m_GS_LineAdjList_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[6] : nullptr), m_GS_TriangleList_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[7] : nullptr), m_GS_TriangleAdjList_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[8] : nullptr),
//	//m_GS_PointList(dm_geometry_shaders ? (*dm_geometry_shaders)[9] : nullptr), m_GS_LineStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[10] : nullptr), m_GS_LineAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[11] : nullptr), m_GS_TriangleStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[12] : nullptr), m_GS_TriangleAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[13] : nullptr), m_GS_LineList(dm_geometry_shaders ? (*dm_geometry_shaders)[14] : nullptr), m_GS_LineAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[15] : nullptr), m_GS_TriangleList(dm_geometry_shaders ? (*dm_geometry_shaders)[16] : nullptr), m_GS_TriangleAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[17] : nullptr)
//	m_GS_PointList(dm_geometry_shaders ? (*dm_geometry_shaders)[0] : nullptr), m_GS_LineStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[1] : nullptr), m_GS_LineAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[2] : nullptr), m_GS_TriangleStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[3] : nullptr), m_GS_TriangleAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[4] : nullptr), m_GS_LineList(dm_geometry_shaders ? (*dm_geometry_shaders)[5] : nullptr), m_GS_LineAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[6] : nullptr), m_GS_TriangleList(dm_geometry_shaders ? (*dm_geometry_shaders)[7] : nullptr), m_GS_TriangleAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[8] : nullptr)
//	,mHudShader(pHudShader)

void HackerVertexShader::ReleaseResources()
{
	if (mNonTransformShader != replacement && mNonTransformShader != mNonFixedShaderVS)
	{
		if (mNonTransformShader)
		{
			mNonTransformShader->Release();
			mHackerDevice->migotoResourceCount--;
		}
	}
	mNonFixedShaderVS = nullptr;
	mNonTransformShader = nullptr;
	if (m_GS_PointList) {
		m_GS_PointList->Release();
		mHackerDevice->migotoResourceCount--;
		m_GS_PointList = nullptr;
	}
	if (m_GS_LineStrip) {
		m_GS_LineStrip->Release();
		mHackerDevice->migotoResourceCount--;
		m_GS_LineStrip = nullptr;
	}
	if (m_GS_LineAdjStrip) {
		m_GS_LineAdjStrip->Release();
		mHackerDevice->migotoResourceCount--;
		m_GS_LineAdjStrip = nullptr;
	}
	if (m_GS_TriangleStrip) {
		m_GS_TriangleStrip->Release();
		mHackerDevice->migotoResourceCount--;
		m_GS_TriangleStrip = nullptr;
	}
	if (m_GS_TriangleAdjStrip) {
		m_GS_TriangleAdjStrip->Release();
		mHackerDevice->migotoResourceCount--;
		m_GS_TriangleAdjStrip = nullptr;
	}
	if (m_GS_LineList) {
		m_GS_LineList->Release();
		mHackerDevice->migotoResourceCount--;
		m_GS_LineList = nullptr;
	}
	if (m_GS_LineAdjList) {
		m_GS_LineAdjList->Release();
		mHackerDevice->migotoResourceCount--;
		m_GS_LineAdjList = nullptr;
	}
	if (m_GS_TriangleList) {
		m_GS_TriangleList->Release();
		mHackerDevice->migotoResourceCount--;
		m_GS_TriangleList = nullptr;
	}
	if (m_GS_TriangleAdjList) {
		m_GS_TriangleAdjList->Release();
		mHackerDevice->migotoResourceCount--;
		m_GS_TriangleAdjList = nullptr;
	}
	if (mAutoScissorShader)
	{
		mAutoScissorShader->Release();
		mHackerDevice->migotoResourceCount--;
		mAutoScissorShader = nullptr;
	}
	if (mAutoScissorBytecode) {
		//{
		mAutoScissorBytecode->Release();
		mAutoScissorBytecode = nullptr;
	}
	//mHackerDevice->migotoResourceCount--;
//}
	if (mHudBytecode) {
		//{
		mHudBytecode->Release();
		mHudBytecode = nullptr;
	}
	//mHackerDevice->migotoResourceCount--;
//}
	for (auto it : mCopiedMatrices)
	{
		if (it.second.copied_matrix_buffer) {
			it.second.copied_matrix_buffer->Release();
			mHackerDevice->migotoResourceCount--;
		}
		it.first->ReleaseGeo11();
	}

	for (auto it : mCopiedMatricesRelAddress)
	{
		if (it.second.copied_matrix_buffer) {
			it.second.copied_matrix_buffer->Release();
			mHackerDevice->migotoResourceCount--;
		}
		if (it.second.mPosMatrixRelAddressStagingBuf) {
			it.second.mPosMatrixRelAddressStagingBuf->Release();
			mHackerDevice->migotoResourceCount--;
		}
		if (it.second.mPosMatrixRelAddressUAV) {
			it.second.mPosMatrixRelAddressUAV->Release();
			mHackerDevice->migotoResourceCount--;
		}
		it.first->ReleaseGeo11();
	}
	if (mHudShader)
	{
		if (mPosMatrixFound)
			DeleteCriticalSection(&mCopiedMatricesCS);
		else if (mPosMatrixRelAddress.offsets.size() == 4)
			DeleteCriticalSection(&mCopiedMatricesRelAddressCS);
		//if (mHudShader) {
			mHudShader->Release();
			mHackerDevice->migotoResourceCount--;
			mHudShader = nullptr;
		//}
	}
	//if (copied_matrix_buffer) {
	//	copied_matrix_buffer->Release();
	//	mHackerDevice->migotoResourceCount--;
	//}

	//if (mPosMatrixRelAddressBuf) 
	//{
	//	mPosMatrixRelAddressBuf->Release();
	//	mHackerDevice->migotoResourceCount--;
	//}
	//if (mPosMatrixRelAddressUAV) 
	//{
	//	mPosMatrixRelAddressUAV->Release();
	//	mHackerDevice->migotoResourceCount--;
	//}
	//if (mPosMatrixRelAddressStagingBuf) {
	//	mPosMatrixRelAddressStagingBuf->Release();
	//	mHackerDevice->migotoResourceCount--;
	//}

}

HackerVertexShader::HackerVertexShader(HackerDevice * pHackerDevice, ID3D11VertexShader * pVertexShader, ID3D11VertexShader *pNonFixedShader, ID3D11VertexShader* pNonTransformShader, UINT64 hash, bool shaderFix, bool shaderFixHlsl, ShaderOverride *pShaderOverride, std::wstring *pinfoText, bool scissorRectShaderPermitted, ID3D11VertexShader *pAutoScissorShader, ID3DBlob *pAutoScissorByteCode, int vPosReg, int vPosIndex, UINT maxReg, bool containsRTArrayIndex, std::vector<output_param> *pOutputSignature, std::size_t *pAutoScissorOutput_signature_hash, std::size_t *pOutput_signature_hash, std::unordered_map<MatrixBinding, MatrixInfo>* pMatrices, std::unordered_map<std::pair<uint32_t, uint32_t>, MatrixDef, pair_hash>* pMatrixDefs, std::vector<uint32_t>* pCBsPossibleMatricesRelAddress, PosMatrixRelAddress* pPosMatrixRelAddress, bool* pVPosXYScaled, MatrixBinding* pPosMatrix, MatrixInfo* pPosMatrixInfo, bool posMatrixDP4, bool posMatrixStandardPattern, bool posMatrixFound, int maxInputReg, ID3D11VertexShader *pHudShader, ID3DBlob *pHudByteCode, std::vector<UINT>* pBoundTextures, std::vector<UINT>* pBoundTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV, std::array<ID3D11GeometryShader*, 9> *dm_geometry_shaders)//, ID3D11VertexShader *p_VS_DMPatched)
	: HackerRasterizerShader(pHackerDevice, pVertexShader, pNonFixedShader, hash, L"vs", shaderFix, shaderFixHlsl, pShaderOverride, pinfoText, scissorRectShaderPermitted, pAutoScissorByteCode, vPosReg, vPosIndex, maxReg, containsRTArrayIndex, pOutputSignature, pAutoScissorOutput_signature_hash, pBoundTextures, pBoundTexturesOrig, pUAVs, pUAVsOrig, contains2DUAV), mOrigShader(pVertexShader), mNonFixedShaderVS(pNonFixedShader), mNonTransformShader(pNonTransformShader), m_matrices(pMatrices != nullptr ? *pMatrices : std::unordered_map<MatrixBinding, MatrixInfo>()), m_matrix_defs(pMatrixDefs != nullptr ? *pMatrixDefs : std::unordered_map<std::pair<uint32_t, uint32_t>, MatrixDef, pair_hash>()),// mVPosReg(vPosReg), //matrix_blacklisted(std::string()), 
	//m_output_signature(pOutputSignature ? *pOutputSignature : std::vector<output_param>()),
	maxInputReg(maxInputReg),
	 m_output_signature_hash(pOutput_signature_hash ? *pOutput_signature_hash : 0),//m_VS_DMPatched(p_VS_DMPatched),
	//m_GS_PointList_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[0] : nullptr), m_GS_LineStrip_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[1] : nullptr), m_GS_LineAdjStrip_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[2] : nullptr), m_GS_TriangleStrip_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[3] : nullptr), m_GS_TriangleAdjStrip_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[4] : nullptr), m_GS_LineList_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[5] : nullptr), m_GS_LineAdjList_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[6] : nullptr), m_GS_TriangleList_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[7] : nullptr), m_GS_TriangleAdjList_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[8] : nullptr),
	//m_GS_PointList(dm_geometry_shaders ? (*dm_geometry_shaders)[9] : nullptr), m_GS_LineStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[10] : nullptr), m_GS_LineAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[11] : nullptr), m_GS_TriangleStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[12] : nullptr), m_GS_TriangleAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[13] : nullptr), m_GS_LineList(dm_geometry_shaders ? (*dm_geometry_shaders)[14] : nullptr), m_GS_LineAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[15] : nullptr), m_GS_TriangleList(dm_geometry_shaders ? (*dm_geometry_shaders)[16] : nullptr), m_GS_TriangleAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[17] : nullptr)
	m_GS_PointList(dm_geometry_shaders ? (*dm_geometry_shaders)[0] : nullptr), m_GS_LineStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[1] : nullptr), m_GS_LineAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[2] : nullptr), m_GS_TriangleStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[3] : nullptr), m_GS_TriangleAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[4] : nullptr), m_GS_LineList(dm_geometry_shaders ? (*dm_geometry_shaders)[5] : nullptr), m_GS_LineAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[6] : nullptr), m_GS_TriangleList(dm_geometry_shaders ? (*dm_geometry_shaders)[7] : nullptr), m_GS_TriangleAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[8] : nullptr)
	, mHudShader(pHudShader), mAutoScissorShader(pAutoScissorShader), mHudBytecode(pHudByteCode)//, mMaxReg(maxReg), mVPosIndex(vPosIndex), m_auto_scissor_output_signature_hash(pAutoScissorOutput_signature_hash ? *pAutoScissorOutput_signature_hash : 0)
	, mPosMatrix(pPosMatrix ? *pPosMatrix : MatrixBinding()), mPosMatrixFound(posMatrixFound), mPosMatrixInfo(pPosMatrixInfo ? *pPosMatrixInfo : MatrixInfo()), mPosMatrixDP4(posMatrixDP4), mPosMatrixStandardPattern(posMatrixStandardPattern)
	, mCBPosRelAddressMatrices(pCBsPossibleMatricesRelAddress ? *pCBsPossibleMatricesRelAddress : std::vector<uint32_t>())
	, mVPosXYScaled(pVPosXYScaled ? *pVPosXYScaled : false)
	//, mMatrixMulCount(pMatrixMulCount ? *pMatrixMulCount : 0)
	, mIsHudShader(-2)
	//, mHudPass(0)
	//, mHudFail(0)
	//, mPosMatrixHud(-2)
	//, has_copied_matrix(false)
	//, copied_matrix_buffer(nullptr)
	, mPosMatrixRelAddress(pPosMatrixRelAddress ? *pPosMatrixRelAddress : PosMatrixRelAddress())
	//, mPosMatrixRelAddressBuf(nullptr)
	//, mPosMatrixRelAddressUAV(nullptr)
	//, mPosMatrixRelAddressStagingBuf(nullptr)
//	, mCopyMatrixPermitted(true)
{
	wrappedShader = this;
	//InitializeCriticalSectionPretty(&matrix_blacklisted_cs);
	if (mHudShader)
	{
		if (mPosMatrixFound)
			InitializeCriticalSection(&mCopiedMatricesCS);
		else if (mPosMatrixRelAddress.offsets.size() == 4)
			InitializeCriticalSection(&mCopiedMatricesRelAddressCS);
		
	}
	
	//	D3D11_BUFFER_DESC buf_desc;
	//	buf_desc.ByteWidth = sizeof(RelativeMatrix);
	//	buf_desc.BindFlags = D3D11_BIND_UNORDERED_ACCESS;
	//	buf_desc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
	//	buf_desc.StructureByteStride = sizeof(RelativeMatrix);
	//	buf_desc.Usage = D3D11_USAGE_DEFAULT;
	//	buf_desc.CPUAccessFlags = 0;

	//	RelativeMatrix rel_matrix;
	//	rel_matrix.write = 1.0f;
	//	rel_matrix.offsets[0] = 0.0f;
	//	rel_matrix.offsets[1] = 0.0f;
	//	rel_matrix.offsets[2] = 0.0f;
	//	rel_matrix.offsets[3] = 0.0f;

	//	D3D11_SUBRESOURCE_DATA InitData;
	//	InitData.pSysMem = &rel_matrix;

	//	HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateBuffer(&buf_desc, &InitData,
	//		&mPosMatrixRelAddressBuf);
	//	if (FAILED(hr)) {
	//		LogInfo("    mPosMatrixRelAddressBuf call failed with result = %x.\n", hr);
	//		mPosMatrixRelAddressBuf = NULL;
	//	}
	//	else {
	//		mHackerDevice->migotoResourceCount++;
	//		D3D11_UNORDERED_ACCESS_VIEW_DESC uav_desc;
	//		uav_desc.ViewDimension = D3D11_UAV_DIMENSION::D3D11_UAV_DIMENSION_BUFFER;
	//		uav_desc.Format = DXGI_FORMAT_UNKNOWN;
	//		uav_desc.Buffer.FirstElement = 0;
	//		uav_desc.Buffer.NumElements = 1;
	//		uav_desc.Buffer.Flags = 0;// D3D11_BUFFER_UAV_FLAG_COUNTER;
	//		hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateUnorderedAccessView(mPosMatrixRelAddressBuf, &uav_desc,
	//			&mPosMatrixRelAddressUAV);
	//		if (FAILED(hr)) {
	//			LogInfo("    mPosMatrixRelAddressUAV call failed with result = %x.\n", hr);
	//			mPosMatrixRelAddressUAV = NULL;
	//		}
	//		else {
	//			mHackerDevice->migotoResourceCount++;
	//			buf_desc.BindFlags = 0;
	//			buf_desc.MiscFlags = 0;
	//			buf_desc.Usage = D3D11_USAGE_STAGING;
	//			buf_desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
	//			hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateBuffer(&buf_desc, &InitData,
	//				&mPosMatrixRelAddressStagingBuf);
	//			if (FAILED(hr)) {
	//				LogInfo("    mPosMatrixRelAddressStagingBuf call failed with result = %x.\n", hr);
	//				mPosMatrixRelAddressStagingBuf = NULL;
	//			}
	//			else 
	//				mHackerDevice->migotoResourceCount++;
	//		}
	//	}
	//}
}

//HackerVertexShader::HackerVertexShader(HackerDevice *pHackerDevice, ID3D11VertexShader * pVertexShader, ID3D11VertexShader *pNonFixedShader, UINT64 hash, bool shaderFix, std::map<UINT, UINT> *pBoundTextures, std::size_t *pOutput_signature, std::array<ID3D11GeometryShader*, 9> *dm_geometry_shaders)//, ID3D11VertexShader *p_VS_DMPatched)
//	: HackerShader(pHackerDevice, pVertexShader, pNonFixedShader, hash, shaderFix, pBoundTextures), mOrigShader(pVertexShader), mNonFixedShader(pNonFixedShader), m_matrices(std::unordered_map<std::string, buffer_info>()), matrix_blacklisted(std::string()), m_output_signature(pOutput_signature ? *pOutput_signature : 0), //m_VS_DMPatched(p_VS_DMPatched),
//	/*m_GS_PointList_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[0] : nullptr), m_GS_LineStrip_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[1] : nullptr), m_GS_LineAdjStrip_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[2] : nullptr), m_GS_TriangleStrip_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[3] : nullptr), m_GS_TriangleAdjStrip_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[4] : nullptr), m_GS_LineList_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[5] : nullptr), m_GS_LineAdjList_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[6] : nullptr), m_GS_TriangleList_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[7] : nullptr), m_GS_TriangleAdjList_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[8] : nullptr),
//	m_GS_PointList(dm_geometry_shaders ? (*dm_geometry_shaders)[9] : nullptr), m_GS_LineStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[10] : nullptr), m_GS_LineAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[11] : nullptr), m_GS_TriangleStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[12] : nullptr), m_GS_TriangleAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[13] : nullptr), m_GS_LineList(dm_geometry_shaders ? (*dm_geometry_shaders)[14] : nullptr), m_GS_LineAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[15] : nullptr), m_GS_TriangleList(dm_geometry_shaders ? (*dm_geometry_shaders)[16] : nullptr), m_GS_TriangleAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[17] : nullptr)*/
//	m_GS_PointList(dm_geometry_shaders ? (*dm_geometry_shaders)[0] : nullptr), m_GS_LineStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[1] : nullptr), m_GS_LineAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[2] : nullptr), m_GS_TriangleStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[3] : nullptr), m_GS_TriangleAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[4] : nullptr), m_GS_LineList(dm_geometry_shaders ? (*dm_geometry_shaders)[5] : nullptr), m_GS_LineAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[6] : nullptr), m_GS_TriangleList(dm_geometry_shaders ? (*dm_geometry_shaders)[7] : nullptr), m_GS_TriangleAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[8] : nullptr)
//	, mHudShader(nullptr)
HackerVertexShader::HackerVertexShader(HackerDevice *pHackerDevice, ID3D11VertexShader * pVertexShader, ID3D11VertexShader *pNonFixedShader, ID3D11VertexShader* pNonTransformShader, UINT64 hash, bool shaderFix,bool shaderFixHlsl, ShaderOverride *pShaderOverride, std::wstring *pinfoText, bool scissorRectShaderPermitted, ID3D11VertexShader *pAutoScissorShader, ID3DBlob *pAutoScissorByteCode, int vPosReg, int vPosIndex, UINT maxReg, bool containsRTArrayIndex, std::vector<output_param> *pOutputSignature, std::size_t *pAutoScissorOutput_signature_hash, std::size_t *pOutput_signature_hash, std::vector<UINT> *pBoundTextures, std::vector<UINT>* pBoundTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV, std::array<ID3D11GeometryShader*, 9> *dm_geometry_shaders)//, ID3D11VertexShader *p_VS_DMPatched)
	: HackerRasterizerShader(pHackerDevice, pVertexShader, pNonFixedShader, hash, L"vs", shaderFix, shaderFixHlsl, pShaderOverride, pinfoText, scissorRectShaderPermitted, pAutoScissorByteCode, vPosReg, vPosIndex, maxReg, containsRTArrayIndex, pOutputSignature, pAutoScissorOutput_signature_hash, pBoundTextures, pBoundTexturesOrig, pUAVs, pUAVsOrig, contains2DUAV), mOrigShader(pVertexShader), mNonFixedShaderVS(pNonFixedShader), mNonTransformShader(pNonTransformShader), m_matrices(std::unordered_map<MatrixBinding, MatrixInfo>()),// mVPosReg(vPosReg),//matrix_blacklisted(std::string()), 
	//m_output_signature(pOutputSignature ? *pOutputSignature : std::vector<output_param>()),
	m_output_signature_hash(pOutput_signature_hash ? *pOutput_signature_hash : 0),//m_VS_DMPatched(p_VS_DMPatched),
	/*m_GS_PointList_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[0] : nullptr), m_GS_LineStrip_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[1] : nullptr), m_GS_LineAdjStrip_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[2] : nullptr), m_GS_TriangleStrip_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[3] : nullptr), m_GS_TriangleAdjStrip_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[4] : nullptr), m_GS_LineList_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[5] : nullptr), m_GS_LineAdjList_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[6] : nullptr), m_GS_TriangleList_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[7] : nullptr), m_GS_TriangleAdjList_Slice(dm_geometry_shaders ? (*dm_geometry_shaders)[8] : nullptr),
	m_GS_PointList(dm_geometry_shaders ? (*dm_geometry_shaders)[9] : nullptr), m_GS_LineStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[10] : nullptr), m_GS_LineAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[11] : nullptr), m_GS_TriangleStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[12] : nullptr), m_GS_TriangleAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[13] : nullptr), m_GS_LineList(dm_geometry_shaders ? (*dm_geometry_shaders)[14] : nullptr), m_GS_LineAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[15] : nullptr), m_GS_TriangleList(dm_geometry_shaders ? (*dm_geometry_shaders)[16] : nullptr), m_GS_TriangleAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[17] : nullptr)*/
	m_GS_PointList(dm_geometry_shaders ? (*dm_geometry_shaders)[0] : nullptr), m_GS_LineStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[1] : nullptr), m_GS_LineAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[2] : nullptr), m_GS_TriangleStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[3] : nullptr), m_GS_TriangleAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[4] : nullptr), m_GS_LineList(dm_geometry_shaders ? (*dm_geometry_shaders)[5] : nullptr), m_GS_LineAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[6] : nullptr), m_GS_TriangleList(dm_geometry_shaders ? (*dm_geometry_shaders)[7] : nullptr), m_GS_TriangleAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[8] : nullptr)
	, mHudShader(nullptr), mAutoScissorShader(pAutoScissorShader), mHudBytecode(nullptr)
	, mPosMatrixFound(false), mPosMatrixDP4(false), mPosMatrixStandardPattern(false)
	, mVPosXYScaled(false)
	//, mMatrixMulCount(0)
	, mIsHudShader(-2)
	//, mHudPass(0)
	//, mHudFail(0)
	//, mPosMatrixHud(-2)
	//, has_copied_matrix(false)
	//, copied_matrix_buffer(nullptr)
	, mPosMatrixRelAddress(PosMatrixRelAddress())
	//, mPosMatrixRelAddressBuf(nullptr)
	//, mPosMatrixRelAddressUAV(nullptr)
	//, mPosMatrixRelAddressStagingBuf(nullptr)
	//mAutoScissorBytecode(pAutoScissorByteCode), mMaxReg(maxReg), mVPosIndex(vPosIndex), m_auto_scissor_output_signature_hash(pAutoScissorOutput_signature_hash ? *pAutoScissorOutput_signature_hash : 0)
//	, mCopyMatrixPermitted(true)
{
	wrappedShader = this;
	//InitializeCriticalSectionPretty(&matrix_blacklisted_cs);
}

//ID3D11Buffer* HackerVertexShader::copy_matrix_buffer(buffer_info info, HackerContext *pContext)
//{
//	ID3D11Buffer *cBuffer;
//	pContext->GetActualPassThroughOrigContext1()->VSGetConstantBuffers(info.mBind_point, 1, &cBuffer);
//	D3D11_BUFFER_DESC source_desc;
//	cBuffer->GetDesc(&source_desc);
//	bool create_new = true;
//	if (matrix_copied_buffer != nullptr)
//	{
//		D3D11_BUFFER_DESC copy_desc;
//		matrix_copied_buffer->GetDesc(&copy_desc);
//		if (copy_desc.ByteWidth == source_desc.ByteWidth)
//			create_new = false;
//	}
//	if (create_new)
//	{
//		D3D11_BUFFER_DESC new_desc;
//		new_desc.ByteWidth = source_desc.ByteWidth;
//		new_desc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_ALLOW_RAW_VIEWS;
//		new_desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
//		new_desc.StructureByteStride = 0;
//		new_desc.CPUAccessFlags = 0;
//		new_desc.Usage = D3D11_USAGE_DEFAULT;
//		HRESULT hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateBuffer(&new_desc, nullptr, &matrix_copied_buffer);
//		if (FAILED(hr))
//			return nullptr;
//	}
//	pContext->GetActualPassThroughOrigContext1()->CopyResource(matrix_copied_buffer, cBuffer);
//	return matrix_copied_buffer;
//}

HRESULT STDMETHODCALLTYPE HackerVertexShader::QueryInterface(
	/* [in] */ REFIID riid,
	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject)
{
	LogDebug("HackerVertexShader::QueryInterface(%p) called with IID: %s\n", this, NameFromIID(riid).c_str());

	HRESULT hr = mOrigShader->QueryInterface(riid, ppvObject);
	if (FAILED(hr))
	{
		LogInfo("  failed result = %x for %p\n", hr, ppvObject);
		return hr;
	}

	// No need for further checks of null ppvObject, as it could not have successfully
	// called the original in that case.

	if (riid == __uuidof(ID3D11VertexShader))
	{
		*ppvObject = this;
		LogDebug("  return HackerVertexShader(%p) wrapper of %p\n", this, mRealOrigShader);
	}

	LogDebug("  returns result = %x for %p\n", hr, *ppvObject);
	return hr;
}
STDMETHODIMP_(ULONG) HackerVertexShader::AddRef(THIS)
{
	return mOrigShader->AddRef();
}

STDMETHODIMP_(ULONG) HackerVertexShader::Release(THIS)
{
	ULONG ref = mOrigShader->Release();
	INT adjusted = (INT)ref - geo11Ref;
	//if (ref == 0 && geo11Ref == 0)
	//	Delete();
	//return adjusted >= 0 ? (ULONG)adjusted : 0;
	//ULONG ulRef = mOrigShader->Release();
	LogDebug("HackerVertexShader::Release counter=%d, this=%p\n", ref, this);

	if (ref == 0 && geo11Ref == 0)
	{
		if (!gLogDebug)
			LogInfo("HackerVertexShader::Release counter=%d, this=%p\n", ref, this);
		LogInfo("  deleting self\n");
		ReleaseResources();
		Delete();
		/*if (reinterpret_cast<HackerDeviceDirectMode*>(mHackerDevice)->copied_matrix_vs == this)
			reinterpret_cast<HackerDeviceDirectMode*>(mHackerDevice)->copied_matrix_vs = nullptr;
		if (reinterpret_cast<HackerDeviceDirectMode*>(mHackerDevice)->copied_matrix_result_vs == this)
			reinterpret_cast<HackerDeviceDirectMode*>(mHackerDevice)->copied_matrix_result_vs = nullptr;*/
		delete this;
		return 0L;
	}
	return adjusted >= 0 ? (ULONG)adjusted : 0;
}
STDMETHODIMP_(void) HackerVertexShader::GetDevice(THIS_
	/* [annotation] */
	__out  ID3D11Device **ppDevice)
{
	LogDebug("HackerVertexShader::GetDevice(%p) returns %p\n",this, mHackerDevice);

	// Fix ref counting bug that slowly eats away at the device until we
	// crash. In FC4 this can happen after about 10 minutes, or when
	// running in windowed mode during launch.

	// Follow our rule of always calling the original call first to ensure that
	// any side-effects (including ref counting) are activated.
	mOrigShader->GetDevice(ppDevice);

	// Return our wrapped device though.
	if (!(G->enable_hooks & EnableHooks::DEVICE))
		*ppDevice = mHackerDevice;
}

STDMETHODIMP HackerVertexShader::GetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__inout  UINT *pDataSize,
	/* [annotation] */
	__out_bcount_opt(*pDataSize)  void *pData)
{
	LogDebug("HackerVertexShader::GetPrivateData(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigShader->GetPrivateData(guid, pDataSize, pData);
	LogDebug("  returns result = %x, DataSize = %d\n", hr, *pDataSize);

	return hr;
}

STDMETHODIMP HackerVertexShader::SetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in  UINT DataSize,
	/* [annotation] */
	__in_bcount_opt(DataSize)  const void *pData)
{
	LogInfo("HackerVertexShader::SetPrivateData(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());
	LogInfo("  DataSize = %d\n", DataSize);

	HRESULT hr = mOrigShader->SetPrivateData(guid, DataSize, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

STDMETHODIMP HackerVertexShader::SetPrivateDataInterface(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in_opt  const IUnknown *pData)
{
	LogInfo("HackerVertexShader::SetPrivateDataInterface(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigShader->SetPrivateDataInterface(guid, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}
template<class Shader>
static bool CopyToFixesTemplate(Shader *pShader, bool * pSuccess, string * pErrText, bool asm_enabled, std::unordered_map<std::size_t, std::unordered_map<std::size_t, ID3DBlob*>> *pAutoScissorBytecode, CRITICAL_SECTION *pCriticalSection, std::wstring* pTagline)
{
	bool complete = pShader->HackerShader::CopyToFixes(pSuccess, pErrText, asm_enabled, pTagline);
	if (!*pSuccess)
		return complete;
	//LogDebug("blah1 \n");
	if (pShader->mAutoScissorShader)
		complete = pShader->HackerShader::CopyToFixes(pSuccess, pErrText, asm_enabled, pShader->mAutoScissorBytecode, pTagline, L"AutoScissor");
	if (!*pSuccess)
		return complete;
	if (G->dm_auto_scissor_rect)
	{
		//LogDebug("blah2 \n");
		wchar_t fileName[MAX_PATH];
		wchar_t fullName[MAX_PATH];

		EnterCriticalSection(pCriticalSection);
		auto it = pAutoScissorBytecode->find(pShader->mHash);
		if (it != pAutoScissorBytecode->end()) {
			//LogDebug("blah3 \n");
			for (auto& inner : it->second) {
				//LogDebug("blah4 \n");
				swprintf_s(fileName, MAX_PATH, L"%016llx-%ls_%016llx_AutoScissor.txt", pShader->mHash, pShader->mShaderType.c_str(), inner.first);
				swprintf_s(fullName, MAX_PATH, L"%ls\\%ls", G->SHADER_PATH_DM, fileName);
				complete = pShader->HackerShader::CopyToFixesFullname(pSuccess, pErrText, asm_enabled, inner.second, fullName);
				if (!*pSuccess)
				{
					//LogDebug("blah5 \n");
					LeaveCriticalSection(pCriticalSection);
					return complete;
				}
			}
		}
		LeaveCriticalSection(pCriticalSection);
	}
	return complete;
	//for (UINT i = 0; i < pShader->mAutoScissorDeferredBytecode.size(); i++) {
	//	std::wstring strAutoScissori = strAutoScissor + std::to_wstring(i);
	//	complete = pShader->HackerShader::CopyToFixes(pSuccess, pErrText, asm_enabled, pShader->mAutoScissorDeferredBytecode[i], strAutoScissori.c_str());
	//	if (!*pSuccess)
	//		return complete;
	//}
}
bool HackerPixelShader::CopyToFixes(bool * pSuccess, string * pErrText, bool asm_enabled, std::wstring* pTagline)
{
	return CopyToFixesTemplate(this, pSuccess, pErrText, asm_enabled, &mHackerDevice->mAutoScissorBytecodePS, &mHackerDevice->csAutoScissorBytecodePS, pTagline);
	//HackerShader::CopyToFixes(pSuccess, pErrText, asm_enabled);
	//if (!*pSuccess)
	//	return;
	//if (mAutoScissorShader)
	//	HackerShader::CopyToFixes(pSuccess, pErrText, asm_enabled, mAutoScissorBytecode, L"autoscissor");
	//if (!*pSuccess)
	//	return;
	////wchar_t suffix[MAX_PATH];
	////swprintf_s(suffix, MAX_PATH, L"%016llx-%ls_%ls.txt", hash, shader->shaderType.c_str(), suffix);
	//std::wstring strAutoScissor = L"autoScissor";
	//for (UINT i = 0; i < mAutoScissorDeferredBytecode.size(); i++){
	//	std::wstring strAutoScissori = strAutoScissor + std::to_wstring(i);
	//	HackerShader::CopyToFixes(pSuccess, pErrText, asm_enabled, mAutoScissorDeferredBytecode[i], strAutoScissori.c_str());
	//	if (!*pSuccess)
	//		break;
	//}
}
//template <void(__stdcall ID3D11DeviceContext::*OrigSetShaderResources)(THIS_
//	UINT StartSlot,
//	UINT NumViews,
//	ID3D11ShaderResourceView *const *ppShaderResourceViews)>
//static void _BindStereoResourcesForShaderFix(HackerShader *pShader, HackerContext * pContext)
//{
//	_BindStereoResources<OrigSetShaderResources>(pShader, pContext);
////	if (pBound->vsBoundBuffers == BoundBuffers::Unbound) {
//		//ID3D11Buffer* buffer[1] = { pShader->mHackerDevice->stereo_buf };
//	//(pContext->GetActualPassThroughOrigContext1()->*OrigSetConstantBuffers)(G->DMEyeAgnosticReg, 1, &pShader->mHackerDevice->eye_agnostic_buf);
//	//}
//}
void HackerPixelShader::BindStereoResourcesForShaderFix(ID3D11DeviceContext* pContext)
{
	_BindStereoResourcesForShaderFix<&ID3D11DeviceContext::PSSetShaderResources>(this, pContext);
}
void HackerPixelShader::BindBuffers(HackerContextDirectMode* pContext, DrawCallInfoDM* call_info)
{
	_BindBuffers<&ID3D11DeviceContext::PSSetShaderResources>(pContext, call_info, &pContext->psBoundPerEyeBuffer, this);
}
void HackerPixelShader::BindMonoBuffers(HackerContextDirectMode* pContext, DrawCallInfoDM* call_info)
{
	_BindMonoBuffers<&ID3D11DeviceContext::PSSetShaderResources>(pContext, call_info, &pContext->psBoundPerEyeBuffer, this);
}
void HackerPixelShader::DeferredSetAutoScissorShader(HackerContextDirectMode* pContext)
{
	if (pContext->mSetRealShaderPS != mAutoScissorShader) {
		pContext->GetActualPassThroughOrigContext1()->PSSetShader(mAutoScissorShader, pContext->mNumClassInstancesPS > 0 ? pContext->mSetPixelClassInstances.data() : nullptr, pContext->mNumClassInstancesPS);
		pContext->mSetRealShaderPS = mAutoScissorShader;
	}
}
void HackerPixelShader::DeferredSetOrigShader(HackerContextDirectMode* pContext)
{
	if (pContext->mSetRealShaderPS != mOrigShader) {
		pContext->GetActualPassThroughOrigContext1()->PSSetShader(mOrigShader, pContext->mNumClassInstancesPS > 0 ? pContext->mSetPixelClassInstances.data() : nullptr, pContext->mNumClassInstancesPS);
		pContext->mSetRealShaderPS = mOrigShader;
	}
}
void HackerPixelShader::DeferredSetReplacementShader(HackerContextDirectMode* pContext)
{
	if (pContext->mSetRealShaderPS != reinterpret_cast<ID3D11PixelShader*>(replacement)) {
		pContext->GetActualPassThroughOrigContext1()->PSSetShader(reinterpret_cast<ID3D11PixelShader*>(replacement), pContext->mNumClassInstancesPS > 0 ? pContext->mSetPixelClassInstances.data() : nullptr, pContext->mNumClassInstancesPS);
		pContext->mSetRealShaderPS = reinterpret_cast<ID3D11PixelShader*>(replacement);
	}
}
ShaderRegexCache HackerPixelShader::ShaderReplacementRegEx(HackerDevice* pDevice)
{
	return _ShaderReplacementRegEx<ID3D11PixelShader, HackerPixelShader, &ID3D11Device::CreatePixelShader>(this, pDevice, nullptr);
}
ShaderRegexCache HackerPixelShader::ShaderReplacementRegEx(HackerDeviceDirectMode* pDevice)
{
	return _ShaderReplacementRegEx<ID3D11PixelShader, HackerPixelShader, &ID3D11Device::CreatePixelShader>(this, pDevice, &G->GP.GPPSShaderCache);
}
ShaderRegexCache HackerPixelShader::ShaderReplacementRegExAsync(HackerDevice* pDevice)
{
	//TODO - implement 3DMigoto async
	return ShaderRegexCache::NO_CACHE;
}
ShaderRegexCache HackerPixelShader::ShaderReplacementRegExAsync(HackerDeviceDirectMode* pDevice)
{
	return _ShaderReplacementRegEx<ID3D11PixelShader, HackerPixelShader, &ID3D11Device::CreatePixelShader>(this, pDevice, &G->ps_regex_in_process, &G->GP.GPPSShaderCache);
}
bool HackerPixelShader::RevertShader(HackerDevice* pDevice)
{
	return HackerShader::RevertShader(pDevice);
}
bool HackerPixelShader::RevertShader(HackerDeviceDirectMode* pDevice)
{
	ID3DBlob* byteCodeBlob = nullptr;
	if (dm_pre_patched_bytecode)
		byteCodeBlob = dm_pre_patched_bytecode;
	else
		byteCodeBlob = byteCode;
	if (!byteCodeBlob)
		goto out;
	if (dm_pre_patched_bytecode)
	{
		DMShaderReflection(byteCodeBlob->GetBufferPointer(), byteCodeBlob->GetBufferSize(), &mBoundTexturesOrig, &mUAVsOrig, &mContains2DUAV, G->StereoParamsReg, G->IniParamsReg);
		mBoundTextures = mBoundTexturesOrig;
		mUAVs = mUAVsOrig;
	}else
		DMShaderReflection(byteCodeBlob->GetBufferPointer(), byteCodeBlob->GetBufferSize(), nullptr, nullptr, &mContains2DUAV, G->StereoParamsReg, G->IniParamsReg);
	
	if (!mNonFixedShaderPS) {
		pDevice->CreateNonFixedPixelShader(mHash, byteCodeBlob->GetBufferPointer(), byteCodeBlob->GetBufferSize(), linkage, &mNonFixedShaderPS, mContains2DUAV);
		HackerShader::mNonFixedShader = mNonFixedShaderPS;
	}
out:
	return HackerShader::RevertShader(pDevice);
}
void HackerPixelShader::ReleaseResources()
{
	mNonFixedShaderPS = nullptr;
	if (mAutoScissorShader)
	{
		mAutoScissorShader->Release();
		mHackerDevice->migotoResourceCount--;
	}
	if (mAutoScissorBytecode)
		mAutoScissorBytecode->Release();
}
//void HackerPixelShader::SwitchPerEyeBuffer(HackerContext * pContext, ID3D11Buffer * pBuffer)
//{
//	pContext->GetActualPassThroughOrigContext1()->PSSetConstantBuffers(G->DMPerEyeReg, 1, &pBuffer);
//}
//void HackerPixelShader::SetAutoScissorShader(HackerContext* pContext)
//{
//	pContext->GetActualPassThroughOrigContext1()->PSSetShader(mAutoScissorShader, pContext->mSetPixelClassInstances.data(), pContext->mNumClassInstancesPS);
//}
//HackerPixelShader::HackerPixelShader(HackerDevice *pHackerDevice, ID3D11PixelShader * pPixelShader, UINT64 hash, bool shaderFix, bool DMstereoTex, bool DMstereoRes, bool DMstereoUAV, std::map<UINT, UINT> *pBoundTextures)//, std::size_t *pOutput_signature, std::array<ID3D11GeometryShader*, 9> *dm_geometry_shaders)
//	: HackerShader(pHackerDevice, pPixelShader, hash, shaderFix, DMstereoTex, DMstereoRes, pBoundTextures), mOrigShader(pPixelShader), mDMstereoUAV(DMstereoUAV)
//	//, m_output_signature(pOutput_signature ? *pOutput_signature : 0),
//	//m_GS_PointList(dm_geometry_shaders ? (*dm_geometry_shaders)[0] : nullptr), m_GS_LineStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[1] : nullptr), m_GS_LineAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[2] : nullptr), m_GS_TriangleStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[3] : nullptr), m_GS_TriangleAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[4] : nullptr), m_GS_LineList(dm_geometry_shaders ? (*dm_geometry_shaders)[5] : nullptr), m_GS_LineAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[6] : nullptr), m_GS_TriangleList(dm_geometry_shaders ? (*dm_geometry_shaders)[7] : nullptr), m_GS_TriangleAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[8] : nullptr)
//{
//
////}
//HackerPixelShader::HackerPixelShader(HackerDevice *pHackerDevice, ID3D11PixelShader * pPixelShader, ID3D11PixelShader *pNonFixedShader, UINT64 hash, bool shaderFix, std::map<UINT, UINT> *pBoundTextures)//, std::size_t *pOutput_signature, std::array<ID3D11GeometryShader*, 9> *dm_geometry_shaders)
//	: HackerShader(pHackerDevice, pPixelShader, pNonFixedShader, hash, shaderFix, pBoundTextures), mOrigShader(pPixelShader), mNonFixedShader(pNonFixedShader)
	//, m_output_signature(pOutput_signature ? *pOutput_signature : 0),
	//m_GS_PointList(dm_geometry_shaders ? (*dm_geometry_shaders)[0] : nullptr), m_GS_LineStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[1] : nullptr), m_GS_LineAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[2] : nullptr), m_GS_TriangleStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[3] : nullptr), m_GS_TriangleAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[4] : nullptr), m_GS_LineList(dm_geometry_shaders ? (*dm_geometry_shaders)[5] : nullptr), m_GS_LineAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[6] : nullptr), m_GS_TriangleList(dm_geometry_shaders ? (*dm_geometry_shaders)[7] : nullptr), m_GS_TriangleAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[8] : nullptr)
//}
HackerPixelShader::HackerPixelShader(HackerDevice *pHackerDevice, ID3D11PixelShader * pPixelShader, ID3D11PixelShader *pNonFixedShader, UINT64 hash, bool shaderFix, bool shaderFixHlsl, ShaderOverride *pShaderOverride, std::wstring *pinfoText, bool scissorRectShaderPermitted, ID3D11PixelShader *pAutoScissorShader, ID3DBlob* pAutoScissorBytecode, int inputVPosReg, std::vector<UINT> *pBoundTextures, std::vector<UINT>* pBoundTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV, std::vector<UINT>* pOutputTargetRegs, int outputDepthReg, bool uniformTargets, bool uniformDepth)//, std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite)//, std::size_t *pOutput_signature, std::array<ID3D11GeometryShader*, 9> *dm_geometry_shaders)
	: HackerOutputMergerShader(pHackerDevice, pPixelShader, pNonFixedShader, hash, L"ps", shaderFix, shaderFixHlsl, pShaderOverride, pinfoText, scissorRectShaderPermitted, pAutoScissorBytecode, pBoundTextures, pBoundTexturesOrig, pUAVs, pUAVsOrig, contains2DUAV), mOrigShader(pPixelShader), mNonFixedShaderPS(pNonFixedShader), mAutoScissorShader(pAutoScissorShader), mInputVPosReg(inputVPosReg)//, mAutoScissorBytecode(pAutoScissorBytecode)
	, mTargetRegs(pOutputTargetRegs ? *pOutputTargetRegs : std::vector<UINT>()), mDepthReg(outputDepthReg), mUniformTargets(uniformTargets), mUniformDepth(uniformDepth)
{
	wrappedShader = this;
	//if (G->gForceStereo == 2 && G->dm_auto_scissor_rect && !pAutoScissorShader)
	//	InitializeCriticalSection(&csAutoScissorPatch);
	if (mDepthReg >= 0 && mUniformDepth)
		LogInfo("uniformDepth, hash - %016I64x\n", hash);

	if (mTargetRegs.size() > 0 && mUniformTargets)
		LogInfo("uniformTargets, hash - %016I64x\n", hash);
}
HRESULT STDMETHODCALLTYPE HackerPixelShader::QueryInterface(
	/* [in] */ REFIID riid,
	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject)
{
	LogDebug("HackerPixelShader::QueryInterface(%p) called with IID: %s\n", this, NameFromIID(riid).c_str());

	//if (ppvObject && IsEqualIID(riid, IID_PixelShader)) {
	//	// This is a special case - only 3DMigoto itself should know
	//	// this IID, so this is us checking if it has a HackerDevice.
	//	// There's no need to call through to DX for this one.
	//	AddRef();
	//	*ppvObject = this;
	//	return S_OK;
	//}

	HRESULT hr = mOrigShader->QueryInterface(riid, ppvObject);
	if (FAILED(hr))
	{
		LogInfo("  failed result = %x for %p\n", hr, ppvObject);
		return hr;
	}

	// No need for further checks of null ppvObject, as it could not have successfully
	// called the original in that case.

	if (riid == __uuidof(ID3D11PixelShader))
	{
		*ppvObject = this;
		LogDebug("  return HackerPixelShader(%p) wrapper of %p\n", this, mRealOrigShader);
	}

	LogDebug("  returns result = %x for %p\n", hr, *ppvObject);
	return hr;
}

STDMETHODIMP_(ULONG) HackerPixelShader::AddRef(THIS)
{
	return mOrigShader->AddRef();
}

STDMETHODIMP_(ULONG) HackerPixelShader::Release(THIS)
{
	ULONG ref = mOrigShader->Release();
	INT adjusted = (INT)ref - geo11Ref;
	LogDebug("HackerPixelShader::Release counter=%d, this=%p\n", ref, this);

	if (ref == 0 && geo11Ref == 0)
	{
		if (!gLogDebug)
			LogInfo("HackerPixelShader::Release counter=%d, this=%p\n", ref, this);
		LogInfo("  deleting self\n");
		//CleanupShaderMaps(this);
		Delete();
		ReleaseResources();
		delete this;
		return 0L;
	}
	return adjusted >= 0 ? (ULONG)adjusted : 0;
}
STDMETHODIMP_(void) HackerPixelShader::GetDevice(THIS_
	/* [annotation] */
	__out  ID3D11Device **ppDevice)
{
	LogDebug("HackerPixelShader::GetDevice(%p) returns %p\n", this, mHackerDevice);

	// Fix ref counting bug that slowly eats away at the device until we
	// crash. In FC4 this can happen after about 10 minutes, or when
	// running in windowed mode during launch.

	// Follow our rule of always calling the original call first to ensure that
	// any side-effects (including ref counting) are activated.
	mOrigShader->GetDevice(ppDevice);

	// Return our wrapped device though.
	if (!(G->enable_hooks & EnableHooks::DEVICE))
		*ppDevice = mHackerDevice;
}

STDMETHODIMP HackerPixelShader::GetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__inout  UINT *pDataSize,
	/* [annotation] */
	__out_bcount_opt(*pDataSize)  void *pData)
{
	LogDebug("HackerPixelShader::GetPrivateData(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigShader->GetPrivateData(guid, pDataSize, pData);
	LogDebug("  returns result = %x, DataSize = %d\n", hr, *pDataSize);

	return hr;
}

STDMETHODIMP HackerPixelShader::SetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in  UINT DataSize,
	/* [annotation] */
	__in_bcount_opt(DataSize)  const void *pData)
{
	LogInfo("HackerPixelShader::SetPrivateData(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());
	LogInfo("  DataSize = %d\n", DataSize);

	HRESULT hr = mOrigShader->SetPrivateData(guid, DataSize, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

STDMETHODIMP HackerPixelShader::SetPrivateDataInterface(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in_opt  const IUnknown *pData)
{
	LogInfo("HackerPixelShader::SetPrivateDataInterface(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigShader->SetPrivateDataInterface(guid, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}
bool HackerGeometryShader::CopyToFixes(bool * pSuccess, string * pErrText, bool asm_enabled, std::wstring* pTagline)
{
	return CopyToFixesTemplate(this, pSuccess, pErrText, asm_enabled, &mHackerDevice->mAutoScissorBytecodeGS, &mHackerDevice->csAutoScissorBytecodeGS, pTagline);
}
void HackerGeometryShader::BindStereoResourcesForShaderFix(ID3D11DeviceContext* pContext)
{
	_BindStereoResourcesForShaderFix<&ID3D11DeviceContext::GSSetShaderResources>(this, pContext);
}
void HackerGeometryShader::BindBuffers(HackerContextDirectMode* pContext, DrawCallInfoDM* call_info)
{
	_BindBuffers<&ID3D11DeviceContext::GSSetShaderResources>(pContext, call_info, &pContext->gsBoundPerEyeBuffer, this);
}
void HackerGeometryShader::BindMonoBuffers(HackerContextDirectMode* pContext, DrawCallInfoDM* call_info)
{
	_BindMonoBuffers<&ID3D11DeviceContext::GSSetShaderResources>(pContext, call_info, &pContext->gsBoundPerEyeBuffer, this);
}
//void HackerGeometryShader::DeferredSetTransformAutoScissorShader(HackerContextDirectMode* pContext)
//{
//	if (pContext->mSetRealShaderGS != mAutoScissorShader){
//		pContext->GetActualPassThroughOrigContext1()->GSSetShader(mAutoScissorShader, pContext->mSetGeometryClassInstances.data(), pContext->mNumClassInstancesGS);
//		pContext->mSetRealShaderGS = mAutoScissorShader;
//	}
//}
//void HackerGeometryShader::DeferredSetTransformShader(HackerContextDirectMode* pContext)
//{
//	if (pContext->mSetRealShaderGS != mOrigShader) {
//		pContext->GetActualPassThroughOrigContext1()->GSSetShader(mOrigShader, pContext->mSetGeometryClassInstances.data(), pContext->mNumClassInstancesGS);
//		pContext->mSetRealShaderGS = mOrigShader;
//	}
//}
//void HackerGeometryShader::SwitchPerEyeBuffer(HackerContext * pContext, ID3D11Buffer * pBuffer)
//{
//	pContext->GetActualPassThroughOrigContext1()->GSSetConstantBuffers(G->DMPerEyeReg, 1, &pBuffer);
//}
//void HackerGeometryShader::DeferredSetRealShader(HackerContextDirectMode* pContext)
//{
////	if (mAutoScissorShader)
//	pContext->GetActualPassThroughOrigContext1()->GSSetShader(pContext->mSetRealGeometryShader, pContext->mSetGeometryClassInstances.data(), pContext->mNumClassInstancesGS);
//}
void HackerGeometryShader::DeferredSetAutoScissorShader(HackerContextDirectMode* pContext)
{
	if (pContext->mSetRealShaderGS != mAutoScissorShader) {
		pContext->GetActualPassThroughOrigContext1()->GSSetShader(mAutoScissorShader, pContext->mNumClassInstancesGS > 0 ? pContext->mSetGeometryClassInstances.data() : nullptr, pContext->mNumClassInstancesGS);
		pContext->mSetRealShaderGS = mAutoScissorShader;
	}
}
void HackerGeometryShader::DeferredSetOrigShader(HackerContextDirectMode* pContext)
{
	if (pContext->mSetRealShaderGS != mOrigShader) {
		pContext->GetActualPassThroughOrigContext1()->GSSetShader(mOrigShader, pContext->mNumClassInstancesGS > 0 ? pContext->mSetGeometryClassInstances.data() : nullptr, pContext->mNumClassInstancesGS);
		pContext->mSetRealShaderGS = mOrigShader;
	}
}
ShaderRegexCache HackerGeometryShader::ShaderReplacementRegEx(HackerDevice* pDevice)
{
	return _ShaderReplacementRegEx<ID3D11GeometryShader, HackerGeometryShader, &ID3D11Device::CreateGeometryShader>(this, pDevice, nullptr);
}
ShaderRegexCache HackerGeometryShader::ShaderReplacementRegEx(HackerDeviceDirectMode* pDevice)
{
	return _ShaderReplacementRegEx<ID3D11GeometryShader, HackerGeometryShader, &ID3D11Device::CreateGeometryShader>(this, pDevice, &G->GP.GPGSShaderCache);
}
ShaderRegexCache HackerGeometryShader::ShaderReplacementRegExAsync(HackerDevice* pDevice)
{
	//TODO - implement 3DMigoto async
	return ShaderRegexCache::NO_CACHE;
}
ShaderRegexCache HackerGeometryShader::ShaderReplacementRegExAsync(HackerDeviceDirectMode* pDevice)
{
	return _ShaderReplacementRegEx<ID3D11GeometryShader, HackerGeometryShader, &ID3D11Device::CreateGeometryShader>(this, pDevice, &G->gs_regex_in_process, &G->GP.GPGSShaderCache);
}
bool HackerGeometryShader::RevertShader(HackerDevice* pDevice)
{
	return HackerShader::RevertShader(pDevice);
}
bool HackerGeometryShader::RevertShader(HackerDeviceDirectMode* pDevice)
{
	ID3DBlob* byteCodeBlob = nullptr;
	if (dm_pre_patched_bytecode)
		byteCodeBlob = dm_pre_patched_bytecode;
	else
		byteCodeBlob = byteCode;
	if (!byteCodeBlob)
		goto out;
	if (dm_pre_patched_bytecode)
	{
		int maxReg = -1;
		DMShaderReflection(byteCodeBlob->GetBufferPointer(), byteCodeBlob->GetBufferSize(), &mBoundTexturesOrig, &mUAVsOrig, &mContains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &mVPosReg, nullptr, &maxReg, &mContainsRTArrayIndex);
		if (maxReg >= 0)
			mMaxReg = (UINT)maxReg;
		mBoundTextures = mBoundTexturesOrig;
		mUAVs = mUAVsOrig;
	}
	else
		DMShaderReflection(byteCodeBlob->GetBufferPointer(), byteCodeBlob->GetBufferSize(), nullptr, nullptr, &mContains2DUAV, G->StereoParamsReg, G->IniParamsReg);
	
	if (!mNonFixedShaderGS) {
		pDevice->CreateNonFixedGeometryShader(mHash, byteCodeBlob->GetBufferPointer(), byteCodeBlob->GetBufferSize(), linkage, &mNonFixedShaderGS, mVPosReg, mMaxReg, mContainsRTArrayIndex, mContains2DUAV);
		HackerShader::mNonFixedShader = mNonFixedShaderGS;
	}
out:
	return HackerShader::RevertShader(pDevice);
}
void HackerGeometryShader::SetPerContextBuffer(HackerContextDirectMode* pContext)
{
	if (pContext->defer_BindPerContextBufferGS) {
		pContext->GetActualPassThroughOrigContext1()->GSSetConstantBuffers(G->DMPerContextReg, 1, &pContext->per_context_buf);
		pContext->defer_BindPerContextBufferGS = false;
	}
}
void HackerGeometryShader::ReleaseResources()
{
	mNonFixedShaderGS = nullptr;
	if (mAutoScissorShader)
	{
		mAutoScissorShader->Release();
		mHackerDevice->migotoResourceCount--;
	}
	if (mAutoScissorBytecode)
		mAutoScissorBytecode->Release();
}
//void HackerGeometryShader::SetAutoScissorShader(HackerContext* pContext)
//{
//	pContext->GetActualPassThroughOrigContext1()->GSSetShader(mAutoScissorShader, pContext->mSetGeometryClassInstances.data(), pContext->mNumClassInstancesGS);
//}
//HackerGeometryShader::HackerGeometryShader(HackerDevice *pHackerDevice, ID3D11GeometryShader * pGeometryShader, UINT64 hash, bool shaderFix, bool DMstereoTex, bool DMstereoRes, std::map<UINT, UINT> *pBoundTextures)
//	: HackerShader(pHackerDevice, pGeometryShader, hash, shaderFix, DMstereoTex, DMstereoRes, pBoundTextures), mOrigShader(pGeometryShader)
//{
//
//}
//HackerGeometryShader::HackerGeometryShader(HackerDevice *pHackerDevice, ID3D11GeometryShader * pGeometryShader, ID3D11GeometryShader *pNonFixedShader, UINT64 hash, bool shaderFix, std::map<UINT, UINT> *pBoundTextures)
//	: HackerShader(pHackerDevice, pGeometryShader, pNonFixedShader, hash, shaderFix, pBoundTextures), mOrigShader(pGeometryShader), mNonFixedShader(pNonFixedShader)
HackerGeometryShader::HackerGeometryShader(HackerDevice *pHackerDevice, ID3D11GeometryShader * pGeometryShader, ID3D11GeometryShader *pNonFixedShader, UINT64 hash, bool shaderFix, bool shaderFixHlsl, ShaderOverride *pShaderOverride, std::wstring *pinfoText, bool scissorRectShaderPermitted, ID3D11GeometryShader *pAutoScissorShader, ID3DBlob *pAutoScissorBytecode, int vPosReg, int vPosIndex, UINT maxReg, bool containsRTArrayIndex, std::vector<output_param>* pOutputSignature, std::size_t* pAutoScissorOutput_signature_hash, std::vector<UINT> *pBoundTextures, std::vector<UINT>* pBoundTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV)//, std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite)
	: HackerRasterizerShader(pHackerDevice, pGeometryShader, pNonFixedShader, hash, L"gs", shaderFix, shaderFixHlsl, pShaderOverride, pinfoText, scissorRectShaderPermitted, pAutoScissorBytecode, vPosReg, vPosIndex, maxReg, containsRTArrayIndex, pOutputSignature, pAutoScissorOutput_signature_hash, pBoundTextures, pBoundTexturesOrig, pUAVs, pUAVsOrig, contains2DUAV),
	//HackerShader(pHackerDevice, pGeometryShader, pNonFixedShader, hash, L"gs", shaderFix, pShaderOverride, pinfoText, scissorRectShaderPermitted, pBoundTextures), 
	mOrigShader(pGeometryShader), mNonFixedShaderGS(pNonFixedShader), mAutoScissorShader(pAutoScissorShader)//, mVPosReg(vPosReg), mVPosIndex(vPosIndex), m_output_signature(pOutputSignature ? *pOutputSignature : std::vector<output_param>()), m_auto_scissor_output_signature_hash(pAutoScissorOutput_signature_hash ? *pAutoScissorOutput_signature_hash : 0), mAutoScissorBytecode(pAutoScissorBytecode)
{
	wrappedShader = this;
	//if (G->gForceStereo == 2 && G->dm_auto_scissor_rect && !pAutoScissorShader)
	//	InitializeCriticalSection(&csAutoScissorPatch);
}
HRESULT STDMETHODCALLTYPE HackerGeometryShader::QueryInterface(
	/* [in] */ REFIID riid,
	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject)
{
	LogDebug("HackerGeometryShader::QueryInterface(%p) called with IID: %s\n", this, NameFromIID(riid).c_str());

	//if (ppvObject && IsEqualIID(riid, IID_GeometryShader)) {
	//	// This is a special case - only 3DMigoto itself should know
	//	// this IID, so this is us checking if it has a HackerDevice.
	//	// There's no need to call through to DX for this one.
	//	AddRef();
	//	*ppvObject = this;
	//	return S_OK;
	//}

	HRESULT hr = mOrigShader->QueryInterface(riid, ppvObject);
	if (FAILED(hr))
	{
		LogInfo("  failed result = %x for %p\n", hr, ppvObject);
		return hr;
	}

	// No need for further checks of null ppvObject, as it could not have successfully
	// called the original in that case.

	if (riid == __uuidof(ID3D11GeometryShader))
	{
		*ppvObject = this;
		LogDebug("  return HackerGeometryShader(%p) wrapper of %p\n", this, mRealOrigShader);
	}

	LogDebug("  returns result = %x for %p\n", hr, *ppvObject);
	return hr;
}

STDMETHODIMP_(ULONG) HackerGeometryShader::AddRef(THIS)
{
	return mOrigShader->AddRef();
}

STDMETHODIMP_(ULONG) HackerGeometryShader::Release(THIS)
{
	ULONG ref = mOrigShader->Release();
	INT adjusted = (INT)ref - geo11Ref;
	LogDebug("HackerGeometryShader::Release counter=%d, this=%p\n", ref, this);

	if (ref == 0 && geo11Ref == 0)
	{
		if (!gLogDebug)
			LogInfo("HackerGeometryShader::Release counter=%d, this=%p\n", ref, this);
		LogInfo("  deleting self\n");
		//CleanupShaderMaps(this);
		Delete();
		ReleaseResources();
		delete this;
		return 0L;
	}
	return adjusted >= 0 ? (ULONG)adjusted : 0;
}
STDMETHODIMP_(void) HackerGeometryShader::GetDevice(THIS_
	/* [annotation] */
	__out  ID3D11Device **ppDevice)
{
	LogDebug("HackerGeometryShader::GetDevice(%p) returns %p\n", this, mHackerDevice);

	// Fix ref counting bug that slowly eats away at the device until we
	// crash. In FC4 this can happen after about 10 minutes, or when
	// running in windowed mode during launch.

	// Follow our rule of always calling the original call first to ensure that
	// any side-effects (including ref counting) are activated.
	mOrigShader->GetDevice(ppDevice);

	// Return our wrapped device though.
	if (!(G->enable_hooks & EnableHooks::DEVICE))
		*ppDevice = mHackerDevice;
}

STDMETHODIMP HackerGeometryShader::GetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__inout  UINT *pDataSize,
	/* [annotation] */
	__out_bcount_opt(*pDataSize)  void *pData)
{
	LogDebug("HackerGeometryShader::GetPrivateData(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigShader->GetPrivateData(guid, pDataSize, pData);
	LogDebug("  returns result = %x, DataSize = %d\n", hr, *pDataSize);

	return hr;
}

STDMETHODIMP HackerGeometryShader::SetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in  UINT DataSize,
	/* [annotation] */
	__in_bcount_opt(DataSize)  const void *pData)
{
	LogInfo("HackerGeometryShader::SetPrivateData(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());
	LogInfo("  DataSize = %d\n", DataSize);

	HRESULT hr = mOrigShader->SetPrivateData(guid, DataSize, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

STDMETHODIMP HackerGeometryShader::SetPrivateDataInterface(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in_opt  const IUnknown *pData)
{
	LogInfo("HackerGeometryShader::SetPrivateDataInterface(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigShader->SetPrivateDataInterface(guid, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}
bool HackerHullShader::CopyToFixes(bool * pSuccess, string * pErrText, bool asm_enabled, std::wstring* pTagline)
{
	return CopyToFixesTemplate(this, pSuccess, pErrText, asm_enabled, &mHackerDevice->mAutoScissorBytecodeHS, &mHackerDevice->csAutoScissorBytecodeHS, pTagline);
}
void HackerHullShader::BindStereoResourcesForShaderFix(ID3D11DeviceContext* pContext)
{
	_BindStereoResourcesForShaderFix<&ID3D11DeviceContext::HSSetShaderResources>(this, pContext);
}
void HackerHullShader::BindBuffers(HackerContextDirectMode* pContext, DrawCallInfoDM* call_info)
{
	_BindBuffers<&ID3D11DeviceContext::HSSetShaderResources>(pContext, call_info, &pContext->hsBoundPerEyeBuffer, this);
}
void HackerHullShader::BindMonoBuffers(HackerContextDirectMode* pContext, DrawCallInfoDM* call_info)
{
	_BindMonoBuffers<&ID3D11DeviceContext::HSSetShaderResources>(pContext, call_info, &pContext->hsBoundPerEyeBuffer, this);
}
//void HackerHullShader::SwitchPerEyeBuffer(HackerContext * pContext, ID3D11Buffer * pBuffer)
//{
//	pContext->GetActualPassThroughOrigContext1()->HSSetConstantBuffers(G->DMPerEyeReg, 1, &pBuffer);
////}
//void HackerHullShader::DeferredSetRealShader(HackerContext* pContext)
//{
//	//if (mAutoScissorShader)
//	pContext->GetActualPassThroughOrigContext1()->HSSetShader(pContext->mSetRealHullShader, pContext->mSetHullClassInstances.data(), pContext->mNumClassInstancesHS);
//}
void HackerHullShader::DeferredSetAutoScissorShader(HackerContextDirectMode* pContext)
{
	if (pContext->mSetRealShaderHS != mAutoScissorShader) {
		pContext->GetActualPassThroughOrigContext1()->HSSetShader(mAutoScissorShader, pContext->mNumClassInstancesHS > 0 ? pContext->mSetHullClassInstances.data() : nullptr, pContext->mNumClassInstancesHS);
		pContext->mSetRealShaderHS = mAutoScissorShader;
	}
}
void HackerHullShader::DeferredSetOrigShader(HackerContextDirectMode* pContext)
{
	if (pContext->mSetRealShaderHS != mOrigShader) {
		pContext->GetActualPassThroughOrigContext1()->HSSetShader(mOrigShader, pContext->mNumClassInstancesHS > 0 ? pContext->mSetHullClassInstances.data() : nullptr, pContext->mNumClassInstancesHS);
		pContext->mSetRealShaderHS = mOrigShader;
	}
}
ShaderRegexCache HackerHullShader::ShaderReplacementRegEx(HackerDevice* pDevice)
{
	return _ShaderReplacementRegEx<ID3D11HullShader, HackerHullShader, &ID3D11Device::CreateHullShader>(this, pDevice, nullptr);
}
ShaderRegexCache HackerHullShader::ShaderReplacementRegEx(HackerDeviceDirectMode* pDevice)
{
	return _ShaderReplacementRegEx<ID3D11HullShader, HackerHullShader, &ID3D11Device::CreateHullShader>(this, pDevice, &G->GP.GPHSShaderCache);
}
ShaderRegexCache HackerHullShader::ShaderReplacementRegExAsync(HackerDevice* pDevice)
{
	//TODO - implement 3DMigoto async
	return ShaderRegexCache::NO_CACHE;
}
ShaderRegexCache HackerHullShader::ShaderReplacementRegExAsync(HackerDeviceDirectMode* pDevice)
{
	return _ShaderReplacementRegEx<ID3D11HullShader, HackerHullShader, &ID3D11Device::CreateHullShader>(this, pDevice, &G->hs_regex_in_process, &G->GP.GPHSShaderCache);
}
bool HackerHullShader::RevertShader(HackerDevice* pDevice)
{
	return HackerShader::RevertShader(pDevice);
}
bool HackerHullShader::RevertShader(HackerDeviceDirectMode* pDevice)
{
	ID3DBlob* byteCodeBlob = nullptr;
	if (dm_pre_patched_bytecode)
		byteCodeBlob = dm_pre_patched_bytecode;
	else
		byteCodeBlob = byteCode;
	if (!byteCodeBlob)
		goto out;
	if (dm_pre_patched_bytecode)
	{
		DMShaderReflection(byteCodeBlob->GetBufferPointer(), byteCodeBlob->GetBufferSize(), &mBoundTexturesOrig, &mUAVsOrig, &mContains2DUAV, G->StereoParamsReg, G->IniParamsReg);
		mBoundTextures = mBoundTexturesOrig;
		mUAVs = mUAVsOrig;
	}else
		DMShaderReflection(byteCodeBlob->GetBufferPointer(), byteCodeBlob->GetBufferSize(), nullptr, nullptr, &mContains2DUAV, G->StereoParamsReg, G->IniParamsReg);
	
	if (!mNonFixedShaderHS) {
		pDevice->CreateNonFixedHullShader(mHash, byteCodeBlob->GetBufferPointer(), byteCodeBlob->GetBufferSize(), linkage, &mNonFixedShaderHS, mContains2DUAV);
		HackerShader::mNonFixedShader = mNonFixedShaderHS;
	}
out:
	return HackerShader::RevertShader(pDevice);
}
//void HackerHullShader::DeferredSetNonFixedShader(HackerContextDirectMode* pContext)
//{
//	if (pContext->mSetRealShaderHS != mNonFixedShader) {
//		pContext->GetActualPassThroughOrigContext1()->HSSetShader(mNonFixedShader, pContext->mSetHullClassInstances.data(), pContext->mNumClassInstancesHS);
//		pContext->mSetRealShaderHS = mNonFixedShader;
//	}
//}
void HackerHullShader::SetPerContextBuffer(HackerContextDirectMode* pContext)
{
	if (pContext->defer_BindPerContextBufferHS) {
		pContext->GetActualPassThroughOrigContext1()->HSSetConstantBuffers(G->DMPerContextReg, 1, &pContext->per_context_buf);
		pContext->defer_BindPerContextBufferHS = false;
	}
}
//void HackerHullShader::DeferredSetTransformAutoScissorShader(HackerContextDirectMode* pContext)
//{
//	if (pContext->mSetRealShaderHS != mAutoScissorShader) {
//		pContext->GetActualPassThroughOrigContext1()->HSSetShader(mAutoScissorShader, pContext->mSetHullClassInstances.data(), pContext->mNumClassInstancesHS);
//		pContext->mSetRealShaderHS = mAutoScissorShader;
//	}
//}
//void HackerHullShader::DeferredSetTransformShader(HackerContextDirectMode* pContext)
//{
//	if (pContext->mSetRealShaderHS != mOrigShader) {
//		pContext->GetActualPassThroughOrigContext1()->HSSetShader(mOrigShader, pContext->mSetHullClassInstances.data(), pContext->mNumClassInstancesHS);
//		pContext->mSetRealShaderHS = mOrigShader;
//	}
//}
void HackerHullShader::ReleaseResources()
{
	//if (m_GS_PointList) {
	//	m_GS_PointList->Release();
	//	mHackerDevice->migotoResourceCount--;
	//}
	//if (m_GS_LineStrip) {
	//	m_GS_LineStrip->Release();
	//	mHackerDevice->migotoResourceCount--;
	//}
	//if (m_GS_LineAdjStrip) {
	//	m_GS_LineAdjStrip->Release();
	//	mHackerDevice->migotoResourceCount--;
	//}
	//if (m_GS_TriangleStrip) {
	//	m_GS_TriangleStrip->Release();
	//	mHackerDevice->migotoResourceCount--;
	//}
	//if (m_GS_TriangleAdjStrip) {
	//	m_GS_TriangleAdjStrip->Release();
	//	mHackerDevice->migotoResourceCount--;
	//}
	//if (m_GS_LineList) {
	//	m_GS_LineList->Release();
	//	mHackerDevice->migotoResourceCount--;
	//}
	//if (m_GS_LineAdjList) {
	//	m_GS_LineAdjList->Release();
	//	mHackerDevice->migotoResourceCount--;
	//}
	//if (m_GS_TriangleList) {
	//	m_GS_TriangleList->Release();
	//	mHackerDevice->migotoResourceCount--;
	//}
	//if (m_GS_TriangleAdjList) {
	//	m_GS_TriangleAdjList->Release();
	//	mHackerDevice->migotoResourceCount--;
	//}
	mNonFixedShaderHS = nullptr;
	if (mAutoScissorShader)
	{
		mAutoScissorShader->Release();
		mHackerDevice->migotoResourceCount--;
	}
	if (mAutoScissorBytecode)
		mAutoScissorBytecode->Release();
}
//void HackerHullShader::SetAutoScissorShader(HackerContext* pContext)
//{
//	pContext->GetActualPassThroughOrigContext1()->HSSetShader(mAutoScissorShader, pContext->mSetHullClassInstances.data(), pContext->mNumClassInstancesHS);
//}
//HackerHullShader::HackerHullShader(HackerDevice *pHackerDevice, ID3D11HullShader * pHullShader, UINT64 hash, bool shaderFix, bool DMstereoTex, bool DMstereoRes, std::map<UINT, UINT> *pBoundTextures)
//	: HackerShader(pHackerDevice, pHullShader, hash, shaderFix, DMstereoTex, DMstereoRes, pBoundTextures), mOrigShader(pHullShader)
//{
//
//}
//HackerHullShader::HackerHullShader(HackerDevice *pHackerDevice, ID3D11HullShader * pHullShader, ID3D11HullShader *pNonFixedShader, UINT64 hash, bool shaderFix, std::map<UINT, UINT> *pBoundTextures, std::size_t *pOutput_signature, std::array<ID3D11GeometryShader*, 9> *dm_geometry_shaders)
//	: HackerShader(pHackerDevice, pHullShader, pNonFixedShader, hash, shaderFix, pBoundTextures), mOrigShader(pHullShader), mNonFixedShader(pNonFixedShader), m_output_signature(pOutput_signature ? *pOutput_signature : 0),
//	m_GS_PointList(dm_geometry_shaders ? (*dm_geometry_shaders)[0] : nullptr), m_GS_LineStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[1] : nullptr), m_GS_LineAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[2] : nullptr), m_GS_TriangleStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[3] : nullptr), m_GS_TriangleAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[4] : nullptr), m_GS_LineList(dm_geometry_shaders ? (*dm_geometry_shaders)[5] : nullptr), m_GS_LineAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[6] : nullptr), m_GS_TriangleList(dm_geometry_shaders ? (*dm_geometry_shaders)[7] : nullptr), m_GS_TriangleAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[8] : nullptr)
//HackerHullShader::HackerHullShader(HackerDevice *pHackerDevice, ID3D11HullShader * pHullShader, ID3D11HullShader *pNonFixedShader, UINT64 hash, bool shaderFix, ShaderOverride *pShaderOverride, std::wstring *pinfoText, bool scissorRectShaderPermitted, ID3D11HullShader *pAutoScissorShader, ID3DBlob *pAutoScissorBytecode, int vPosReg, int vPosIndex, UINT maxReg, bool containsRTArrayIndex, std::vector<output_param>* pOutputSignature, std::size_t* pAutoScissorOutput_signature_hash, std::vector<UINT> *pBoundTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool contains2DUAV, std::size_t *pOutput_signature_hash, std::array<ID3D11GeometryShader*, 9> *dm_geometry_shaders)
//	: HackerRasterizerShader(pHackerDevice, pHullShader, pNonFixedShader, hash, L"hs", shaderFix, pShaderOverride, pinfoText, scissorRectShaderPermitted, pAutoScissorBytecode, vPosReg, vPosIndex, maxReg, containsRTArrayIndex, pOutputSignature, pAutoScissorOutput_signature_hash, pBoundTextures, pUAVs, contains2DUAV),
//	//HackerShader(pHackerDevice, pHullShader, pNonFixedShader, hash, L"hs", shaderFix, pShaderOverride, pinfoText, scissorRectShaderPermitted, pBoundTextures), 
//	mOrigShader(pHullShader), mNonFixedShader(pNonFixedShader), m_output_signature_hash(pOutput_signature_hash ? *pOutput_signature_hash : 0),
//	m_GS_PointList(dm_geometry_shaders ? (*dm_geometry_shaders)[0] : nullptr), m_GS_LineStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[1] : nullptr), m_GS_LineAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[2] : nullptr), m_GS_TriangleStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[3] : nullptr), m_GS_TriangleAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[4] : nullptr), m_GS_LineList(dm_geometry_shaders ? (*dm_geometry_shaders)[5] : nullptr), m_GS_LineAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[6] : nullptr), m_GS_TriangleList(dm_geometry_shaders ? (*dm_geometry_shaders)[7] : nullptr), m_GS_TriangleAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[8] : nullptr)
//	, mAutoScissorShader(pAutoScissorShader)//, mVPosReg(vPosReg), mVPosIndex(vPosIndex), m_output_signature(pOutputSignature ? *pOutputSignature : std::vector<output_param>()), m_auto_scissor_output_signature_hash(pAutoScissorOutput_signature_hash ? *pAutoScissorOutput_signature_hash : 0), mAutoScissorBytecode(pAutoScissorBytecode)
//{
//	/*if (G->gForceStereo == 2 && G->dm_auto_scissor_rect && !pAutoScissorShader)
//		InitializeCriticalSection(&csAutoScissorPatch);*/
//}
HackerHullShader::HackerHullShader(HackerDevice* pHackerDevice, ID3D11HullShader* pHullShader, ID3D11HullShader* pNonFixedShader, UINT64 hash, bool shaderFix, bool shaderFixHlsl, ShaderOverride* pShaderOverride, std::wstring* pinfoText, bool scissorRectShaderPermitted, ID3D11HullShader* pAutoScissorShader, ID3DBlob *pAutoScissorBytecode,  std::vector<UINT>* pBoundTextures, std::vector<UINT>* pBoundTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV)
	: HackerOutputMergerShader(pHackerDevice, pHullShader, pNonFixedShader, hash, L"hs", shaderFix, shaderFixHlsl, pShaderOverride, pinfoText, scissorRectShaderPermitted, pAutoScissorBytecode, pBoundTextures, pBoundTexturesOrig, pUAVs, pUAVsOrig, contains2DUAV), mOrigShader(pHullShader), mNonFixedShaderHS(pNonFixedShader), mAutoScissorShader(pAutoScissorShader)

{
	wrappedShader = this;
}
HRESULT STDMETHODCALLTYPE HackerHullShader::QueryInterface(
	/* [in] */ REFIID riid,
	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject)
{
	LogDebug("HackerHullShader::QueryInterface(%p) called with IID: %s\n", this, NameFromIID(riid).c_str());

	//if (ppvObject && IsEqualIID(riid, IID_HullShader)) {
	//	// This is a special case - only 3DMigoto itself should know
	//	// this IID, so this is us checking if it has a HackerDevice.
	//	// There's no need to call through to DX for this one.
	//	AddRef();
	//	*ppvObject = this;
	//	return S_OK;
	//}

	HRESULT hr = mOrigShader->QueryInterface(riid, ppvObject);
	if (FAILED(hr))
	{
		LogInfo("  failed result = %x for %p\n", hr, ppvObject);
		return hr;
	}

	// No need for further checks of null ppvObject, as it could not have successfully
	// called the original in that case.

	if (riid == __uuidof(ID3D11HullShader))
	{
		*ppvObject = this;
		LogDebug("  return HackerHullShader(%p) wrapper of %p\n", this, mRealOrigShader);
	}

	LogDebug("  returns result = %x for %p\n", hr, *ppvObject);
	return hr;
}

STDMETHODIMP_(ULONG) HackerHullShader::AddRef(THIS)
{
	return mOrigShader->AddRef();
}

STDMETHODIMP_(ULONG) HackerHullShader::Release(THIS)
{
	ULONG ref = mOrigShader->Release();
	INT adjusted = (INT)ref - geo11Ref;
	LogDebug("HackerHullShader::Release counter=%d, this=%p\n", ref, this);

	if (ref == 0 && geo11Ref == 0)
	{
		if (!gLogDebug)
			LogInfo("HackerHullShader::Release counter=%d, this=%p\n", ref, this);
		LogInfo("  deleting self\n");
		//CleanupShaderMaps(this);
		Delete();
		ReleaseResources();
		delete this;
		return 0L;
	}
	return adjusted >= 0 ? (ULONG)adjusted : 0;
}
STDMETHODIMP_(void) HackerHullShader::GetDevice(THIS_
	/* [annotation] */
	__out  ID3D11Device **ppDevice)
{
	LogDebug("HackerHullShader::GetDevice(%p) returns %p\n", this, mHackerDevice);

	// Fix ref counting bug that slowly eats away at the device until we
	// crash. In FC4 this can happen after about 10 minutes, or when
	// running in windowed mode during launch.

	// Follow our rule of always calling the original call first to ensure that
	// any side-effects (including ref counting) are activated.
	mOrigShader->GetDevice(ppDevice);

	// Return our wrapped device though.
	if (!(G->enable_hooks & EnableHooks::DEVICE))
		*ppDevice = mHackerDevice;
}

STDMETHODIMP HackerHullShader::GetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__inout  UINT *pDataSize,
	/* [annotation] */
	__out_bcount_opt(*pDataSize)  void *pData)
{
	LogDebug("HackerHullShader::GetPrivateData(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigShader->GetPrivateData(guid, pDataSize, pData);
	LogDebug("  returns result = %x, DataSize = %d\n", hr, *pDataSize);

	return hr;
}

STDMETHODIMP HackerHullShader::SetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in  UINT DataSize,
	/* [annotation] */
	__in_bcount_opt(DataSize)  const void *pData)
{
	LogInfo("HackerHullShader::SetPrivateData(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());
	LogInfo("  DataSize = %d\n", DataSize);

	HRESULT hr = mOrigShader->SetPrivateData(guid, DataSize, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

STDMETHODIMP HackerHullShader::SetPrivateDataInterface(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in_opt  const IUnknown *pData)
{
	LogInfo("HackerHullShader::SetPrivateDataInterface(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigShader->SetPrivateDataInterface(guid, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}
bool HackerDomainShader::CopyToFixes(bool * pSuccess, string * pErrText, bool asm_enabled, std::wstring* pTagline)
{
	return CopyToFixesTemplate(this, pSuccess, pErrText, asm_enabled, &mHackerDevice->mAutoScissorBytecodeDS, &mHackerDevice->csAutoScissorBytecodeDS, pTagline);
}
bool HackerDomainShader::CopyToFixesPostShaderRegexDMPatching(bool all_dm, vector<::byte>* pPatched_bytecode, ShaderByteCode* pBytecodeOut, SIZE_T* pBytecodeSize)
{
	if (mVPosReg >= 0) {
		if (!all_dm)
			return (PatchD3D11ShaderReplacementDirectMode(pPatched_bytecode->data(), pPatched_bytecode->size(), G->StereoParamsReg, pBytecodeOut, pBytecodeSize, mShaderType.c_str(), mContainsRTArrayIndex ? -1 : mMaxReg, G->DMPerContextReg, true, G->DX10DSCBNumber, G->dm_max_transform, mContains2DUAV, mVPosReg, G->raster_transform_every_ret));
		else if (!mContainsRTArrayIndex)
			return (PatchD3D11ShaderReplacementDirectMode(pPatched_bytecode->data(), pPatched_bytecode->size(), G->StereoParamsReg, pBytecodeOut, pBytecodeSize, mShaderType.c_str(), mMaxReg, G->DMPerContextReg, false, G->DX10DSCBNumber, G->dm_max_transform, mContains2DUAV, mVPosReg, G->raster_transform_every_ret));
		else if (mContains2DUAV)
			return PatchD3D11ShaderDirectModeUAV(pPatched_bytecode->data(), pPatched_bytecode->size(), pBytecodeOut, pBytecodeSize);
		return false;
	}
	else if (!all_dm) 
		return (PatchD3D11ShaderReplacementDirectMode(pPatched_bytecode->data(), pPatched_bytecode->size(), G->StereoParamsReg, pBytecodeOut, pBytecodeSize, mShaderType.c_str(), -1, G->DMPerContextReg, false, G->DX10DSCBNumber, G->dm_max_transform, mContains2DUAV, -1, G->raster_transform_every_ret));
	else if (mContains2DUAV)
		return PatchD3D11ShaderDirectModeUAV(pPatched_bytecode->data(), pPatched_bytecode->size(), pBytecodeOut, pBytecodeSize);
	return false;
}
bool HackerDomainShader::PostShaderRegexDMPatching(bool all_dm, vector<::byte>* pPatched_bytecode, ShaderByteCode* pBytecodeOut, SIZE_T* pBytecodeSize)
{
	return mHackerDevice->PostShaderRegexDMPatchingRasterizer(all_dm, pPatched_bytecode, pBytecodeOut, pBytecodeSize, mMaxReg, mVPosReg, mContainsRTArrayIndex, mShaderType.c_str(), G->DX10DSCBNumber, mContains2DUAV);
}
void HackerDomainShader::BindStereoResourcesForShaderFix(ID3D11DeviceContext* pContext)
{
	_BindStereoResourcesForShaderFix<&ID3D11DeviceContext::DSSetShaderResources>(this, pContext);
}
void HackerDomainShader::BindBuffers(HackerContextDirectMode* pContext, DrawCallInfoDM* call_info)
{
	_BindBuffers<&ID3D11DeviceContext::DSSetShaderResources>(pContext, call_info, &pContext->dsBoundPerEyeBuffer, this);
}
void HackerDomainShader::BindMonoBuffers(HackerContextDirectMode* pContext, DrawCallInfoDM* call_info)
{
	_BindMonoBuffers<&ID3D11DeviceContext::DSSetShaderResources>(pContext, call_info, &pContext->dsBoundPerEyeBuffer, this);
}
//void HackerDomainShader::SwitchPerEyeBuffer(HackerContext * pContext, ID3D11Buffer * pBuffer)
//{
//	pContext->GetActualPassThroughOrigContext1()->DSSetConstantBuffers(G->DMPerEyeReg, 1, &pBuffer);
//}
//void HackerDomainShader::DeferredSetRealShader(HackerContext* pContext)
//{
//	//if (mAutoScissorShader)
//	pContext->GetActualPassThroughOrigContext1()->DSSetShader(pContext->mSetRealDomainShader, pContext->mSetDomainClassInstances.data(), pContext->mNumClassInstancesDS);
//}
void HackerDomainShader::DeferredSetAutoScissorShader(HackerContextDirectMode* pContext)
{
	if (pContext->mSetRealShaderDS != mAutoScissorShader) {
		pContext->GetActualPassThroughOrigContext1()->DSSetShader(mAutoScissorShader, pContext->mNumClassInstancesDS > 0 ? pContext->mSetDomainClassInstances.data() : nullptr, pContext->mNumClassInstancesDS);
		pContext->mSetRealShaderDS = mAutoScissorShader;
	}
}
void HackerDomainShader::DeferredSetNonTransformShader(HackerContextDirectMode* pContext)
{
	if (pContext->mSetRealShaderDS != mNonTransformShader) {
		pContext->GetActualPassThroughOrigContext1()->DSSetShader(mNonTransformShader, pContext->mNumClassInstancesDS > 0 ? pContext->mSetDomainClassInstances.data() : nullptr, pContext->mNumClassInstancesDS);
		pContext->mSetRealShaderDS = mNonTransformShader;
	}
}
void HackerDomainShader::DeferredSetReplacementShader(HackerContextDirectMode* pContext)
{
	if (pContext->mSetRealShaderDS != reinterpret_cast<ID3D11DomainShader*>(replacement)) {
		pContext->GetActualPassThroughOrigContext1()->DSSetShader(reinterpret_cast<ID3D11DomainShader*>(replacement), pContext->mNumClassInstancesDS > 0 ? pContext->mSetDomainClassInstances.data() : nullptr, pContext->mNumClassInstancesDS);
		pContext->mSetRealShaderDS = reinterpret_cast<ID3D11DomainShader*>(replacement);
	}
}
void HackerDomainShader::DeferredSetNonFixedShader(HackerContextDirectMode* pContext)
{
	if (pContext->mSetRealShaderDS != mNonFixedShaderDS) {
		pContext->GetActualPassThroughOrigContext1()->DSSetShader(mNonFixedShaderDS, pContext->mNumClassInstancesDS > 0 ? pContext->mSetDomainClassInstances.data() : nullptr, pContext->mNumClassInstancesDS);
		pContext->mSetRealShaderDS = mNonFixedShaderDS;
	}
}
ShaderRegexCache HackerDomainShader::ShaderReplacementRegEx(HackerDevice* pDevice)
{
	return _ShaderReplacementRegEx<ID3D11DomainShader, HackerDomainShader, &ID3D11Device::CreateDomainShader>(this, pDevice, nullptr);
}
ShaderRegexCache HackerDomainShader::ShaderReplacementRegEx(HackerDeviceDirectMode* pDevice)
{
	return _ShaderReplacementRegEx<ID3D11DomainShader, HackerDomainShader, &ID3D11Device::CreateDomainShader>(this, pDevice, &G->GP.GPDSShaderCache);
}
ShaderRegexCache HackerDomainShader::ShaderReplacementRegExAsync(HackerDevice* pDevice)
{
	//TODO - implement 3DMigoto async
	return ShaderRegexCache::NO_CACHE;
}
ShaderRegexCache HackerDomainShader::ShaderReplacementRegExAsync(HackerDeviceDirectMode* pDevice)
{
	return _ShaderReplacementRegEx<ID3D11DomainShader, HackerDomainShader, &ID3D11Device::CreateDomainShader>(this, pDevice, &G->ds_regex_in_process, &G->GP.GPDSShaderCache);
}
bool HackerDomainShader::RevertShader(HackerDevice* pDevice)
{	
	return HackerShader::RevertShader(pDevice);
}
bool HackerDomainShader::RevertShader(HackerDeviceDirectMode* pDevice)
{
	ID3DBlob* byteCodeBlob = nullptr;
	if (dm_pre_patched_bytecode)
		byteCodeBlob = dm_pre_patched_bytecode;
	else
		byteCodeBlob = byteCode;
	if (!byteCodeBlob)
		goto out;
	if (dm_pre_patched_bytecode)
	{
		int maxReg = -1;
		DMShaderReflection(byteCodeBlob->GetBufferPointer(), byteCodeBlob->GetBufferSize(), &mBoundTexturesOrig, &mUAVsOrig, &mContains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &mVPosReg, nullptr, &maxReg, &mContainsRTArrayIndex);
		if (maxReg >= 0)
			mMaxReg = (UINT)maxReg;
		mBoundTextures = mBoundTexturesOrig;
		mUAVs = mUAVsOrig;
	}else
		DMShaderReflection(byteCodeBlob->GetBufferPointer(), byteCodeBlob->GetBufferSize(), nullptr, nullptr, &mContains2DUAV, G->StereoParamsReg, G->IniParamsReg);

	if (!mNonFixedShaderDS) {
		pDevice->CreateNonFixedDomainShader(mHash, byteCodeBlob->GetBufferPointer(), byteCodeBlob->GetBufferSize(), linkage, &mNonFixedShaderDS, mVPosReg, mMaxReg, mContainsRTArrayIndex, mContains2DUAV);
		HackerShader::mNonFixedShader = mNonFixedShaderDS;
	}
	if (!mNonTransformShader)
	{
		HRESULT hr = E_FAIL;
		if (mContains2DUAV)
		{
			std::vector<uint32_t> bytecodeOut;
			SIZE_T bytecodeSizeOut = 0;
			if (PatchD3D11ShaderDirectModeUAV(byteCodeBlob->GetBufferPointer(), byteCodeBlob->GetBufferSize(), &bytecodeOut, &bytecodeSizeOut))
			{
				hr = pDevice->GetPassThroughOrigDevice1()->CreateDomainShader(bytecodeOut.data(), bytecodeSizeOut, linkage, &mNonTransformShader);
				if (FAILED(hr)) {
					LogInfo("    error creating 2D UAV patched shader.\n");
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(byteCodeBlob->GetBufferSize(), &pBlobOrig);
					memcpy(pBlobOrig->GetBufferPointer(), byteCodeBlob->GetBufferPointer(), pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", mHash, L"ds");
					pDevice->DMWritePatchFailure(pBlobOrig, origFileName);

					ID3DBlob* pBlobUAVArray;
					D3DCreateBlob(bytecodeSizeOut, &pBlobUAVArray);
					memcpy(pBlobUAVArray->GetBufferPointer(), bytecodeOut.data(), pBlobUAVArray->GetBufferSize());
					wchar_t _fileName[MAX_PATH];
					swprintf_s(_fileName, MAX_PATH, L"%016llx-%ls_UAVArray.txt", mHash, L"ds");
					pDevice->DMWritePatchFailure(pBlobUAVArray, _fileName);
				}
			}
			else {
				LogInfo("    error creating 2D UAV patched shader.\n");
				ID3DBlob* pBlobOrig;
				D3DCreateBlob(byteCodeBlob->GetBufferSize(), &pBlobOrig);
				memcpy(pBlobOrig->GetBufferPointer(), byteCodeBlob->GetBufferPointer(), pBlobOrig->GetBufferSize());
				wchar_t origFileName[MAX_PATH];
				swprintf_s(origFileName, MAX_PATH, L"%016llx-%ls_OrigUAVArray.txt", mHash, L"ds");
				pDevice->DMWritePatchFailure(pBlobOrig, origFileName);
			}
		}
		if (FAILED(hr))
			hr = pDevice->GetPassThroughOrigDevice1()->CreateDomainShader(byteCodeBlob->GetBufferPointer(), byteCodeBlob->GetBufferSize(), linkage, &mNonTransformShader);
		if (FAILED(hr)) {
			LogInfo("    error creating shader.\n");
		}
	}
out:
	return HackerShader::RevertShader(pDevice);
}
void HackerDomainShader::SetPerContextBuffer(HackerContextDirectMode* pContext)
{
	if (pContext->defer_BindPerContextBufferDS) {
		pContext->GetActualPassThroughOrigContext1()->DSSetConstantBuffers(G->DMPerContextReg, 1, &pContext->per_context_buf);
		pContext->defer_BindPerContextBufferDS = false;
	}
}
void HackerDomainShader::DeferredSetTransformAutoScissorShader(HackerContextDirectMode* pContext)
{
	if (pContext->mSetRealShaderDS != mAutoScissorShader) {
		pContext->GetActualPassThroughOrigContext1()->DSSetShader(mAutoScissorShader, pContext->mNumClassInstancesDS > 0 ? pContext->mSetDomainClassInstances.data() : nullptr, pContext->mNumClassInstancesDS);
		pContext->mSetRealShaderDS = mAutoScissorShader;
	}
}
void HackerDomainShader::DeferredSetTransformShader(HackerContextDirectMode* pContext)
{
	if (pContext->mSetRealShaderDS != mOrigShader) {
		pContext->GetActualPassThroughOrigContext1()->DSSetShader(mOrigShader, pContext->mNumClassInstancesDS > 0 ? pContext->mSetDomainClassInstances.data() : nullptr, pContext->mNumClassInstancesDS);
		pContext->mSetRealShaderDS = mOrigShader;
	}
}
void HackerDomainShader::ReleaseResources()
{
	if (mNonTransformShader != replacement && mNonTransformShader != mNonFixedShaderDS)
	{
		if (mNonTransformShader) {
			mNonTransformShader->Release();
			mHackerDevice->migotoResourceCount--;
		}
	}
	mNonFixedShaderDS = nullptr;
	mNonTransformShader = nullptr;
	if (m_GS_PointList) {
		m_GS_PointList->Release();
		mHackerDevice->migotoResourceCount--;
	}
	if (m_GS_LineStrip) {
		m_GS_LineStrip->Release();
		mHackerDevice->migotoResourceCount--;
	}
	if (m_GS_LineAdjStrip) {
		m_GS_LineAdjStrip->Release();
		mHackerDevice->migotoResourceCount--;
	}
	if (m_GS_TriangleStrip) {
		m_GS_TriangleStrip->Release();
		mHackerDevice->migotoResourceCount--;
	}
	if (m_GS_TriangleAdjStrip) {
		m_GS_TriangleAdjStrip->Release();
		mHackerDevice->migotoResourceCount--;
	}
	if (m_GS_LineList) {
		m_GS_LineList->Release();
		mHackerDevice->migotoResourceCount--;
	}
	if (m_GS_LineAdjList) {
		m_GS_LineAdjList->Release();
		mHackerDevice->migotoResourceCount--;
	}
	if (m_GS_TriangleList) {
		m_GS_TriangleList->Release();
		mHackerDevice->migotoResourceCount--;
	}
	if (m_GS_TriangleAdjList) {
		m_GS_TriangleAdjList->Release();
		mHackerDevice->migotoResourceCount--;
	}
	if (mAutoScissorShader)
	{
		mAutoScissorShader->Release();
		mHackerDevice->migotoResourceCount--;
	}
	if (mAutoScissorBytecode)
		mAutoScissorBytecode->Release();
}
//void HackerDomainShader::SetAutoScissorShader(HackerContext* pContext)
//{
//	pContext->GetActualPassThroughOrigContext1()->DSSetShader(mAutoScissorShader, pContext->mSetDomainClassInstances.data(), pContext->mNumClassInstancesDS);
//}
//HackerDomainShader::HackerDomainShader(HackerDevice *pHackerDevice, ID3D11DomainShader * pDomainShader, UINT64 hash, bool shaderFix, bool DMstereoTex, bool DMstereoRes, std::map<UINT, UINT> *pBoundTextures)
//: HackerShader(pHackerDevice, pDomainShader, hash, shaderFix, DMstereoTex, DMstereoRes, pBoundTextures), mOrigShader(pDomainShader)
//{
//
//}
//HackerDomainShader::HackerDomainShader(HackerDevice *pHackerDevice, ID3D11DomainShader * pDomainShader, ID3D11DomainShader *pNonFixedShader, UINT64 hash, bool shaderFix, std::map<UINT, UINT> *pBoundTextures, std::size_t *pOutput_signature, std::array<ID3D11GeometryShader*, 9> *dm_geometry_shaders)
//	: HackerShader(pHackerDevice, pDomainShader, pNonFixedShader, hash, shaderFix, pBoundTextures), mOrigShader(pDomainShader), mNonFixedShader(pNonFixedShader) ,m_output_signature(pOutput_signature ? *pOutput_signature : 0),
//	m_GS_PointList(dm_geometry_shaders ? (*dm_geometry_shaders)[0] : nullptr), m_GS_LineStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[1] : nullptr), m_GS_LineAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[2] : nullptr), m_GS_TriangleStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[3] : nullptr), m_GS_TriangleAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[4] : nullptr), m_GS_LineList(dm_geometry_shaders ? (*dm_geometry_shaders)[5] : nullptr), m_GS_LineAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[6] : nullptr), m_GS_TriangleList(dm_geometry_shaders ? (*dm_geometry_shaders)[7] : nullptr), m_GS_TriangleAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[8] : nullptr)
	HackerDomainShader::HackerDomainShader(HackerDevice *pHackerDevice, ID3D11DomainShader * pDomainShader, ID3D11DomainShader *pNonFixedShader, ID3D11DomainShader* pNonTransformShader, UINT64 hash, bool shaderFix, bool shaderFixHlsl, ShaderOverride *pShaderOverride, std::wstring *pinfoText, bool scissorRectShaderPermitted, ID3D11DomainShader *pAutoScissorShader, ID3DBlob *pAutoScissorBytecode, int vPosReg, int vPosIndex, UINT maxReg, bool containsRTArrayIndex, std::vector<output_param>* pOutputSignature, std::size_t* pAutoScissorOutput_signature_hash, std::vector<UINT> *pBoundTextures, std::vector<UINT>* pBoundTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV, std::size_t *pOutput_signature_hash, std::array<ID3D11GeometryShader*, 9> *dm_geometry_shaders)
	: HackerRasterizerShader(pHackerDevice, pDomainShader, pNonFixedShader, hash, L"ds", shaderFix, shaderFixHlsl, pShaderOverride, pinfoText, scissorRectShaderPermitted, pAutoScissorBytecode, vPosReg, vPosIndex, maxReg, containsRTArrayIndex, pOutputSignature, pAutoScissorOutput_signature_hash, pBoundTextures, pBoundTexturesOrig, pUAVs, pUAVsOrig, contains2DUAV),
		//HackerShader(pHackerDevice, pDomainShader, pNonFixedShader, hash, L"ds",  shaderFix, pShaderOverride, pinfoText, scissorRectShaderPermitted,pBoundTextures),
		mOrigShader(pDomainShader), mNonFixedShaderDS(pNonFixedShader), mNonTransformShader(pNonTransformShader), m_output_signature_hash(pOutput_signature_hash ? *pOutput_signature_hash : 0),
	m_GS_PointList(dm_geometry_shaders ? (*dm_geometry_shaders)[0] : nullptr), m_GS_LineStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[1] : nullptr), m_GS_LineAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[2] : nullptr), m_GS_TriangleStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[3] : nullptr), m_GS_TriangleAdjStrip(dm_geometry_shaders ? (*dm_geometry_shaders)[4] : nullptr), m_GS_LineList(dm_geometry_shaders ? (*dm_geometry_shaders)[5] : nullptr), m_GS_LineAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[6] : nullptr), m_GS_TriangleList(dm_geometry_shaders ? (*dm_geometry_shaders)[7] : nullptr), m_GS_TriangleAdjList(dm_geometry_shaders ? (*dm_geometry_shaders)[8] : nullptr)
		, mAutoScissorShader(pAutoScissorShader)//, mVPosReg(vPosReg), mVPosIndex(vPosIndex), m_output_signature(pOutputSignature ? *pOutputSignature : std::vector<output_param>()), m_auto_scissor_output_signature_hash(pAutoScissorOutput_signature_hash ? *pAutoScissorOutput_signature_hash : 0), mAutoScissorBytecode(pAutoScissorBytecode)
{
		wrappedShader = this;
		/*if (G->gForceStereo == 2 && G->dm_auto_scissor_rect && !pAutoScissorShader)
			InitializeCriticalSection(&csAutoScissorPatch);*/
}
HRESULT STDMETHODCALLTYPE HackerDomainShader::QueryInterface(
	/* [in] */ REFIID riid,
	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject)
{
	LogDebug("HackerDomainShader::QueryInterface(%p) called with IID: %s\n", this, NameFromIID(riid).c_str());

	//if (ppvObject && IsEqualIID(riid, IID_DomainShader)) {
	//	// This is a special case - only 3DMigoto itself should know
	//	// this IID, so this is us checking if it has a HackerDevice.
	//	// There's no need to call through to DX for this one.
	//	AddRef();
	//	*ppvObject = this;
	//	return S_OK;
	//}

	HRESULT hr = mOrigShader->QueryInterface(riid, ppvObject);
	if (FAILED(hr))
	{
		LogInfo("  failed result = %x for %p\n", hr, ppvObject);
		return hr;
	}

	// No need for further checks of null ppvObject, as it could not have successfully
	// called the original in that case.

	if (riid == __uuidof(ID3D11DomainShader))
	{
		*ppvObject = this;
		LogDebug("  return HackerDomainShader(%p) wrapper of %p\n", this, mRealOrigShader);
	}

	LogDebug("  returns result = %x for %p\n", hr, *ppvObject);
	return hr;
}
STDMETHODIMP_(ULONG) HackerDomainShader::AddRef(THIS)
{
	return mOrigShader->AddRef();
}

STDMETHODIMP_(ULONG) HackerDomainShader::Release(THIS)
{
	ULONG ref = mOrigShader->Release();
	INT adjusted = (INT)ref - geo11Ref;
	LogDebug("HackerDomainShader::Release counter=%d, this=%p\n", ref, this);

	if (ref == 0 && geo11Ref == 0)
	{
		if (!gLogDebug)
			LogInfo("HackerDomainShader::Release counter=%d, this=%p\n", ref, this);
		LogInfo("  deleting self\n");
		//CleanupShaderMaps(this);
		ReleaseResources();
		Delete();
		delete this;
		return 0L;
	}
	return adjusted >= 0 ? (ULONG)adjusted : 0;
}
STDMETHODIMP_(void) HackerDomainShader::GetDevice(THIS_
	/* [annotation] */
	__out  ID3D11Device **ppDevice)
{
	LogDebug("HackerDomainShader::GetDevice(%p) returns %p\n", this, mHackerDevice);

	// Fix ref counting bug that slowly eats away at the device until we
	// crash. In FC4 this can happen after about 10 minutes, or when
	// running in windowed mode during launch.

	// Follow our rule of always calling the original call first to ensure that
	// any side-effects (including ref counting) are activated.
	mOrigShader->GetDevice(ppDevice);

	// Return our wrapped device though.
	if (!(G->enable_hooks & EnableHooks::DEVICE))
		*ppDevice = mHackerDevice;
}

STDMETHODIMP HackerDomainShader::GetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__inout  UINT *pDataSize,
	/* [annotation] */
	__out_bcount_opt(*pDataSize)  void *pData)
{
	LogDebug("HackerDomainShader::GetPrivateData(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigShader->GetPrivateData(guid, pDataSize, pData);
	LogDebug("  returns result = %x, DataSize = %d\n", hr, *pDataSize);

	return hr;
}

STDMETHODIMP HackerDomainShader::SetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in  UINT DataSize,
	/* [annotation] */
	__in_bcount_opt(DataSize)  const void *pData)
{
	LogInfo("HackerDomainShader::SetPrivateData(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());
	LogInfo("  DataSize = %d\n", DataSize);

	HRESULT hr = mOrigShader->SetPrivateData(guid, DataSize, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

STDMETHODIMP HackerDomainShader::SetPrivateDataInterface(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in_opt  const IUnknown *pData)
{
	LogInfo("HackerDomainShader::SetPrivateDataInterface(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigShader->SetPrivateDataInterface(guid, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

//HackerComputeShader::HackerComputeShader(HackerDevice *pHackerDevice, ID3D11ComputeShader * pComputeShader, UINT64 hash, bool shaderFix, bool DMstereoTex, bool DMstereoRes, std::map<UINT, UINT> *pBoundTextures)
//	: HackerShader(pHackerDevice, pComputeShader, hash, shaderFix, DMstereoTex, DMstereoRes, pBoundTextures), mOrigShader(pComputeShader), mBoundUnorderedAccessViews(std::map<UINT, UINT>()), mOutputMerger(false)
//{
//
//}
//HackerComputeShader::HackerComputeShader(HackerDevice *pHackerDevice, ID3D11ComputeShader * pComputeShader, ID3D11ComputeShader *pNonFixedShader, UINT64 hash, bool shaderFix, std::map<UINT, UINT> *pBoundTextures)
//	: HackerShader(pHackerDevice, pComputeShader, pNonFixedShader, hash, shaderFix, pBoundTextures), mOrigShader(pComputeShader), mNonFixedShader(pNonFixedShader),mBoundUnorderedAccessViews(std::map<UINT, UINT>())
HackerComputeShader::HackerComputeShader(HackerDevice *pHackerDevice, ID3D11ComputeShader * pComputeShader, ID3D11ComputeShader *pNonFixedShader, UINT64 hash, bool shaderFix, bool shaderFixHlsl, ShaderOverride *pShaderOverride, std::wstring *pinfoText, std::vector<UINT> *pBoundTextures, std::vector<UINT>* pBoundTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV)//Read, std::vector<UINT> *pUAVsWrite)
	: HackerShader(pHackerDevice, pComputeShader, pNonFixedShader, hash, L"cs", shaderFix, shaderFixHlsl, pShaderOverride, pinfoText, pBoundTextures, pBoundTextures, pUAVs, pUAVsOrig, contains2DUAV), mOrigShader(pComputeShader), mNonFixedShaderCS(pNonFixedShader)
{
	wrappedShader = this;
}
HRESULT STDMETHODCALLTYPE HackerComputeShader::QueryInterface(
	/* [in] */ REFIID riid,
	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject)
{
	LogDebug("HackerComputeShader::QueryInterface(%p) called with IID: %s\n", this, NameFromIID(riid).c_str());

	//if (ppvObject && IsEqualIID(riid, IID_ComputeShader)) {
	//	// This is a special case - only 3DMigoto itself should know
	//	// this IID, so this is us checking if it has a HackerDevice.
	//	// There's no need to call through to DX for this one.
	//	AddRef();
	//	*ppvObject = this;
	//	return S_OK;
	//}

	HRESULT hr = mOrigShader->QueryInterface(riid, ppvObject);
	if (FAILED(hr))
	{
		LogInfo("  failed result = %x for %p\n", hr, ppvObject);
		return hr;
	}

	// No need for further checks of null ppvObject, as it could not have successfully
	// called the original in that case.

	if (riid == __uuidof(ID3D11ComputeShader))
	{
		*ppvObject = this;
		LogDebug("  return HackerComputeShader(%p) wrapper of %p\n", this, mRealOrigShader);
	}

	LogDebug("  returns result = %x for %p\n", hr, *ppvObject);
	return hr;
}
STDMETHODIMP_(ULONG) HackerComputeShader::AddRef(THIS)
{
	return mOrigShader->AddRef();
}

STDMETHODIMP_(ULONG) HackerComputeShader::Release(THIS)
{
	ULONG ref = mOrigShader->Release();
	INT adjusted = (INT)ref - geo11Ref;
	LogDebug("HackerComputeShader::Release counter=%d, this=%p\n", ref, this);

	if (ref == 0 && geo11Ref == 0)
	{
		if (!gLogDebug)
			LogInfo("HackerComputeShader::Release counter=%d, this=%p\n", ref, this);
		LogInfo("  deleting self\n");
		//CleanupShaderMaps(this);
		Delete();
		delete this;
		return 0L;
	}
	return adjusted >= 0 ? (ULONG)adjusted : 0;
}
STDMETHODIMP_(void) HackerComputeShader::GetDevice(THIS_
	/* [annotation] */
	__out  ID3D11Device **ppDevice)
{
	LogDebug("HackerComputeShader::GetDevice(%p) returns %p\n", this, mHackerDevice);

	// Fix ref counting bug that slowly eats away at the device until we
	// crash. In FC4 this can happen after about 10 minutes, or when
	// running in windowed mode during launch.

	// Follow our rule of always calling the original call first to ensure that
	// any side-effects (including ref counting) are activated.
	mOrigShader->GetDevice(ppDevice);

	// Return our wrapped device though.
	if (!(G->enable_hooks & EnableHooks::DEVICE))
		*ppDevice = mHackerDevice;
}

STDMETHODIMP HackerComputeShader::GetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__inout  UINT *pDataSize,
	/* [annotation] */
	__out_bcount_opt(*pDataSize)  void *pData)
{
	LogDebug("HackerComputeShader::GetPrivateData(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigShader->GetPrivateData(guid, pDataSize, pData);
	LogDebug("  returns result = %x, DataSize = %d\n", hr, *pDataSize);

	return hr;
}

STDMETHODIMP HackerComputeShader::SetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in  UINT DataSize,
	/* [annotation] */
	__in_bcount_opt(DataSize)  const void *pData)
{
	LogInfo("HackerComputeShader::SetPrivateData(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());
	LogInfo("  DataSize = %d\n", DataSize);

	HRESULT hr = mOrigShader->SetPrivateData(guid, DataSize, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

STDMETHODIMP HackerComputeShader::SetPrivateDataInterface(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in_opt  const IUnknown *pData)
{
	LogInfo("HackerComputeShader::SetPrivateDataInterface(%p) called with IID: %s\n", this, NameFromIID(guid).c_str());

	HRESULT hr = mOrigShader->SetPrivateDataInterface(guid, pData);
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

void HackerComputeShader::BindStereoResourcesForShaderFix(ID3D11DeviceContext* pContext)
{
	_BindStereoResourcesForShaderFix<&ID3D11DeviceContext::CSSetShaderResources>(this, pContext);
}

void HackerComputeShader::BindBuffers(HackerContextDirectMode* pContext, DispatchCallInfoDM* call_info)
{
	if (pContext->csBoundPerEyeBuffer == nullptr || pContext->csBoundPerEyeBuffer != call_info->eyeBufferPair->pCurrent)
		pContext->GetActualPassThroughOrigContext1()->CSSetConstantBuffers(G->StereoParamsCBReg, 1, &call_info->eyeBufferPair->pCurrent);
	if (call_info->duplicate)
		pContext->csBoundPerEyeBuffer = call_info->eyeBufferPair->pOtherEye;
	else
		pContext->csBoundPerEyeBuffer = call_info->eyeBufferPair->pCurrent;
}
ShaderRegexCache HackerComputeShader::ShaderReplacementRegEx(HackerDevice* pDevice)
{
	return _ShaderReplacementRegEx<ID3D11ComputeShader, HackerComputeShader, &ID3D11Device::CreateComputeShader>(this, pDevice, nullptr);
}
ShaderRegexCache HackerComputeShader::ShaderReplacementRegEx(HackerDeviceDirectMode* pDevice)
{
	return _ShaderReplacementRegEx<ID3D11ComputeShader, HackerComputeShader, &ID3D11Device::CreateComputeShader>(this, pDevice, &G->GP.GPCSShaderCache);
}
ShaderRegexCache HackerComputeShader::ShaderReplacementRegExAsync(HackerDevice* pDevice)
{
	//TODO - implement 3DMigoto async
	return ShaderRegexCache::NO_CACHE;
}
ShaderRegexCache HackerComputeShader::ShaderReplacementRegExAsync(HackerDeviceDirectMode* pDevice)
{
	return _ShaderReplacementRegEx<ID3D11ComputeShader, HackerComputeShader, &ID3D11Device::CreateComputeShader>(this, pDevice, &G->cs_regex_in_process, &G->GP.GPCSShaderCache);
}
bool HackerComputeShader::PostShaderRegexDMPatching(bool all_dm, vector<::byte>* pPatched_bytecode, ShaderByteCode* pBytecodeOut, SIZE_T* pBytecodeSize)
{
	return mHackerDevice->PostShaderRegexDMPatchingCompute(all_dm, pPatched_bytecode, pBytecodeOut, pBytecodeSize, mShaderType.c_str(), mContains2DUAV);
}
bool HackerComputeShader::CopyToFixesPostShaderRegexDMPatching(bool all_dm, vector<::byte>* pPatched_bytecode, ShaderByteCode* pBytecodeOut, SIZE_T* pBytecodeSize)
{
	if (!all_dm)
		return (PatchD3D11ShaderReplacementDirectMode(pPatched_bytecode->data(), pPatched_bytecode->size(), G->StereoParamsReg, pBytecodeOut, pBytecodeSize, mShaderType.c_str(), -1, G->DMPerContextReg, false, G->StereoParamsCBReg, G->dm_max_transform, mContains2DUAV, -1, G->raster_transform_every_ret));
	else if (mContains2DUAV)
		return PatchD3D11ShaderDirectModeUAV(pPatched_bytecode->data(), pPatched_bytecode->size(), pBytecodeOut, pBytecodeSize);

	return false;
}
bool HackerComputeShader::RevertShader(HackerDevice* pDevice)
{
	return HackerShader::RevertShader(pDevice);
}
bool HackerComputeShader::RevertShader(HackerDeviceDirectMode* pDevice)
{
	ID3DBlob* byteCodeBlob = nullptr;
	if (dm_pre_patched_bytecode)
		byteCodeBlob = dm_pre_patched_bytecode;
	else
		byteCodeBlob = byteCode;
	if (!byteCodeBlob)
		goto out;
	if (dm_pre_patched_bytecode)
	{
		DMShaderReflection(byteCodeBlob->GetBufferPointer(), byteCodeBlob->GetBufferSize(), &mBoundTexturesOrig, &mUAVsOrig, &mContains2DUAV, G->StereoParamsReg, G->IniParamsReg);
		mBoundTextures = mBoundTexturesOrig;
		mUAVs = mUAVsOrig;
	}else
		DMShaderReflection(byteCodeBlob->GetBufferPointer(), byteCodeBlob->GetBufferSize(), nullptr, nullptr, &mContains2DUAV, G->StereoParamsReg, G->IniParamsReg);

	if (!mNonFixedShaderCS) {
		pDevice->CreateNonFixedComputeShader(mHash, byteCodeBlob->GetBufferPointer(), byteCodeBlob->GetBufferSize(), linkage, &mNonFixedShaderCS, mContains2DUAV);
		HackerShader::mNonFixedShader = mNonFixedShaderCS;
	}
out:
	return HackerShader::RevertShader(pDevice);
}
//void HackerComputeShader::SwitchPerEyeBuffer(HackerContext * pContext, ID3D11Buffer * pBuffer)
//{
//	pContext->GetActualPassThroughOrigContext1()->CSSetConstantBuffers(G->DMPerEyeReg, 1, &pBuffer);
//}

HackerRasterizerShader::HackerRasterizerShader(HackerDevice* pHackerDevice, ID3D11DeviceChild* pShader, ID3D11DeviceChild* pNonFixedShader, UINT64 hash, std::wstring shaderType, bool shaderFix, bool shaderFixHlsl, ShaderOverride* pShaderOverride, std::wstring* pinfoText, bool scissorRectShaderPermitted, ID3DBlob* pAutoScissorBytecode, int vPosReg, int vPosIndex, UINT maxReg, bool containsRTArrayIndex, std::vector<output_param>* pOutputSignature, std::size_t* pAutoScissorOutput_signature_hash, std::vector<UINT>* pBoundTextures, std::vector<UINT>* pBoundTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV)
	: HackerOutputMergerShader(pHackerDevice, pShader, pNonFixedShader, hash, shaderType, shaderFix, shaderFixHlsl, pShaderOverride, pinfoText, scissorRectShaderPermitted, pAutoScissorBytecode, pBoundTextures, pBoundTexturesOrig, pUAVs, pUAVsOrig, contains2DUAV), m_output_signature(pOutputSignature ? *pOutputSignature : std::vector<output_param>()), m_auto_scissor_output_signature_hash(pAutoScissorOutput_signature_hash ? *pAutoScissorOutput_signature_hash : 0), mVPosReg(vPosReg), mVPosIndex(vPosReg), mMaxReg(maxReg), mContainsRTArrayIndex(containsRTArrayIndex)
{

}

bool HackerRasterizerShader::PostShaderRegexDMPatching(bool all_dm, vector<::byte>* pPatched_bytecode, ShaderByteCode* pBytecodeOut, SIZE_T* pBytecodeSize)
{
	return mHackerDevice->PostShaderRegexDMPatchingRasterizer(all_dm, pPatched_bytecode, pBytecodeOut, pBytecodeSize, mMaxReg, mVPosReg, mContainsRTArrayIndex, mShaderType.c_str(), -1, mContains2DUAV);
}

HackerOutputMergerShader::HackerOutputMergerShader(HackerDevice* pHackerDevice, ID3D11DeviceChild* pShader, ID3D11DeviceChild* pNonFixedShader, UINT64 hash, std::wstring shaderType, bool shaderFix, bool shaderFixHlsl, ShaderOverride* pShaderOverride, std::wstring* pinfoText, bool scissorRectShaderPermitted, ID3DBlob* pAutoScissorBytecode, std::vector<UINT>* pBoundTextures, std::vector<UINT>* pBoundTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV)
	:HackerShader(pHackerDevice, pShader, pNonFixedShader, hash, shaderType, shaderFix, shaderFixHlsl, pShaderOverride, pinfoText, pBoundTextures, pBoundTexturesOrig, pUAVs, pUAVsOrig, contains2DUAV), mScissorRectShaderPermitted(scissorRectShaderPermitted), mAutoScissorBytecode(pAutoScissorBytecode)
{
}

STDMETHODIMP_(ULONG __stdcall) HackerVertexShaderProxy::Release(void)
{
	ULONG ulRef = mOrigShader->Release();
	LogDebug("HackerVertexShaderProxy::Release counter=%d, this=%p\n", ulRef, this);

	if (ulRef <= 0)
	{
		if (!gLogDebug)
			LogInfo("HackerVertexShaderProxy::Release counter=%d, this=%p\n", ulRef, this);
		LogInfo("  deleting self\n");
		ReleaseResources();
		HackerShader::ReleaseResources();
		delete this;
		return 0L;
	}
	return ulRef;
}

HackerVertexShaderProxy::HackerVertexShaderProxy(HackerDevice* pHackerDevice, ID3D11VertexShader* pVertexShader, bool shaderFixHlsl, int vPosReg, int vPosIndex, UINT maxReg, bool containsRTArrayIndex, std::vector<UINT>* pBoundTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool contains2DUAV)
	: HackerVertexShader(pHackerDevice, pVertexShader, nullptr, nullptr, 0, true, shaderFixHlsl, nullptr, nullptr, false, nullptr, nullptr, vPosReg, vPosIndex, maxReg, containsRTArrayIndex, nullptr, nullptr, nullptr, pBoundTextures, pBoundTextures, pUAVs, pUAVs, contains2DUAV)
{
}
HackerPixelShaderProxy::HackerPixelShaderProxy(HackerDevice* pHackerDevice, ID3D11PixelShader* pPixelShader, bool shaderFixHlsl, std::vector<UINT>* pBoundTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool contains2DUAV)
: HackerPixelShader(pHackerDevice, pPixelShader, nullptr, 0, true, shaderFixHlsl, nullptr, nullptr, false, nullptr, nullptr, -1, pBoundTextures, pBoundTextures, pUAVs, pUAVs, contains2DUAV)
{

}
STDMETHODIMP_(ULONG) HackerPixelShaderProxy::Release(THIS)
{
	ULONG ulRef = mOrigShader->Release();
	LogDebug("HackerPixelShaderProxy::Release counter=%d, this=%p\n", ulRef, this);

	if (ulRef <= 0)
	{
		if (!gLogDebug)
			LogInfo("HackerPixelShaderProxy::Release counter=%d, this=%p\n", ulRef, this);
		LogInfo("  deleting self\n");
		HackerShader::ReleaseResources();
		ReleaseResources();
		delete this;
		return 0L;
	}
	return ulRef;
}
HackerDomainShaderProxy::HackerDomainShaderProxy(HackerDevice* pHackerDevice, ID3D11DomainShader* pDomainShader, bool shaderFixHlsl, int vPosReg, int vPosIndex, UINT maxReg, bool containsRTArrayIndex, std::vector<UINT>* pBoundTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool contains2DUAV)
	: HackerDomainShader(pHackerDevice, pDomainShader, nullptr, nullptr, 0, true, shaderFixHlsl, nullptr, nullptr, false, nullptr, nullptr, vPosReg, vPosIndex, maxReg, containsRTArrayIndex, nullptr, nullptr, pBoundTextures, pBoundTextures, pUAVs, pUAVs, contains2DUAV)
{

}

STDMETHODIMP_(ULONG) HackerDomainShaderProxy::Release(THIS)
{
	ULONG ulRef = mOrigShader->Release();
	LogDebug("HackerDomainShaderProxy::Release counter=%d, this=%p\n", ulRef, this);

	if (ulRef <= 0)
	{
		if (!gLogDebug)
			LogInfo("HackerDomainShaderProxy::Release counter=%d, this=%p\n", ulRef, this);
		LogInfo("  deleting self\n");
		//CleanupShaderMaps(this);
		ReleaseResources();
		HackerShader::ReleaseResources();
		delete this;
		return 0L;
	}
	return ulRef;
}

//HackerHullShaderProxy::HackerHullShaderProxy(HackerDevice* pHackerDevice, ID3D11HullShader* pHullShader, ID3D11HullShader* pNonFixedShader, UINT64 hash, bool shaderFix, ShaderOverride* pShaderOverride, std::wstring* pinfoText, bool scissorRectShaderPermitted, ID3D11HullShader* pAutoScissorShader, ID3DBlob* pAutoScissorBytecode, int vPosReg, int vPosIndex, UINT maxReg, bool containsRTArrayIndex, std::vector<output_param>* pOutputSignature, std::size_t* pAutoScissorOutput_signature_hash, std::vector<UINT>* pBoundTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool contains2DUAV, std::size_t* pOutput_signature_hash, std::array<ID3D11GeometryShader*, 9>* dm_geometry_shaders)
//	: HackerHullShader(pHackerDevice, pHullShader, pNonFixedShader, hash, shaderFix, pShaderOverride, pinfoText, scissorRectShaderPermitted, pAutoScissorShader, pAutoScissorBytecode, vPosReg, vPosIndex, maxReg, containsRTArrayIndex, pOutputSignature, pAutoScissorOutput_signature_hash, pBoundTextures, pUAVs, contains2DUAV, pOutput_signature_hash, dm_geometry_shaders)
//{
//
//}

HackerHullShaderProxy::HackerHullShaderProxy(HackerDevice* pHackerDevice, ID3D11HullShader* pHullShader, bool shaderFixHlsl, std::vector<UINT>* pBoundTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool contains2DUAV)
	: HackerHullShader(pHackerDevice, pHullShader, nullptr, 0, true, shaderFixHlsl, nullptr, nullptr, false, nullptr, nullptr, pBoundTextures, pBoundTextures, pUAVs, pUAVs, contains2DUAV)
{
}

STDMETHODIMP_(ULONG) HackerHullShaderProxy::Release(THIS)
{
	ULONG ulRef = mOrigShader->Release();
	LogDebug("HackerHullShaderProxy::Release counter=%d, this=%p\n", ulRef, this);

	if (ulRef <= 0)
	{
		if (!gLogDebug)
			LogInfo("HackerHullShaderProxy::Release counter=%d, this=%p\n", ulRef, this);
		LogInfo("  deleting self\n");
		//CleanupShaderMaps(this);
		HackerShader::ReleaseResources();
		ReleaseResources();
		delete this;
		return 0L;
	}
	return ulRef;
}
HackerGeometryShaderProxy::HackerGeometryShaderProxy(HackerDevice* pHackerDevice, ID3D11GeometryShader* pGeometryShader, bool shaderFixHlsl, int vPosReg, int vPosIndex, UINT maxReg, bool containsRTArrayIndex, std::vector<UINT>* pBoundTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool contains2DUAV)
	: HackerGeometryShader(pHackerDevice, pGeometryShader, nullptr, 0, true, shaderFixHlsl, nullptr, nullptr, false, nullptr, nullptr, vPosReg, vPosIndex, maxReg, containsRTArrayIndex, nullptr, nullptr, pBoundTextures, pBoundTextures, pUAVs, pUAVs, contains2DUAV)
{

}
STDMETHODIMP_(ULONG) HackerGeometryShaderProxy::Release(THIS)
{
	ULONG ulRef = mOrigShader->Release();
	LogDebug("HackerGeometryShaderProxy::Release counter=%d, this=%p\n", ulRef, this);

	if (ulRef <= 0)
	{
		if (!gLogDebug)
			LogInfo("HackerGeometryShaderProxy::Release counter=%d, this=%p\n", ulRef, this);
		LogInfo("  deleting self\n");
		//CleanupShaderMaps(this);
		HackerShader::ReleaseResources();
		ReleaseResources();
		delete this;
		return 0L;
	}
	return ulRef;
}
HackerComputeShaderProxy::HackerComputeShaderProxy(HackerDevice* pHackerDevice, ID3D11ComputeShader* pComputeShader, bool shaderFixHlsl, std::vector<UINT>* pBoundTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool contains2DUAV)
: HackerComputeShader(pHackerDevice, pComputeShader, nullptr, 0, true, shaderFixHlsl, nullptr, nullptr, pBoundTextures, pBoundTextures, pUAVs, pUAVs, contains2DUAV)
{

}

STDMETHODIMP_(ULONG) HackerComputeShaderProxy::Release(THIS)
{
	ULONG ulRef = mOrigShader->Release();
	LogDebug("HackerComputeShaderProxy::Release counter=%d, this=%p\n", ulRef, this);

	if (ulRef <= 0)
	{
		if (!gLogDebug)
			LogInfo("HackerComputeShaderProxy::Release counter=%d, this=%p\n", ulRef, this);
		LogInfo("  deleting self\n");
		HackerShader::ReleaseResources();
		delete this;
		return 0L;
	}
	return ulRef;
}