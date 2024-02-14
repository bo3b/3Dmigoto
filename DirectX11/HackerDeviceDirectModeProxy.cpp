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
#include "lock.h"

#include "HackerDeviceDirectModeProxy.h"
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
#include "HackerContext.h"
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
#include "HackerDeviceDirectMode.h"
#include "HackerContextDirectMode.h"
#include "HackerDXGI.h"
HackerDeviceDirectModeProxy::HackerDeviceDirectModeProxy(ID3D11Device1 *pDevice1, ID3D11DeviceContext1 *pContext1, HackerDeviceDirectMode* pHackerDevice) :
	mHackerDevice(pHackerDevice)
{
	mOrigDevice1 = pDevice1;
	//mRealOrigDevice1 = pDevice1;
//	mOrigContext1 = pContext1;
}
// Save reference to corresponding HackerContext during CreateDevice, needed for GetImmediateContext.
//
//void HackerDeviceDirectModeProxy::SetHackerContext(HackerContext *pHackerContext)
//{
//	mHackerContext = pHackerContext;
//}

//HackerContext* HackerDeviceDirectModeProxy::GetHackerContext()
//{
//	LogInfo("HackerDeviceDirectModeProxy::GetHackerContext returns %p\n", mHackerContext);
//	return mHackerContext;
//}
//
//void HackerDeviceDirectModeProxy::SetHackerSwapChain(HackerSwapChain *pHackerSwapChain)
//{
//	mHackerSwapChain = pHackerSwapChain;
//}
//
//HackerSwapChain* HackerDeviceDirectModeProxy::GetHackerSwapChain()
//{
//	return mHackerSwapChain;
//}


// Returns the "real" DirectX object. Note that if hooking is enabled calls
// through this object will go back into 3DMigoto, which would then subject
// them to extra logging and any processing 3DMigoto applies, which may be
// undesirable in some cases. This used to cause a crash if a command list
// issued a draw call, since that would then trigger the command list and
// recurse until the stack ran out:
//ID3D11Device1* HackerDeviceDirectModeProxy::GetPossiblyHookedOrigDevice1()
//{
//	return mRealOrigDevice1;
//}

// Use this one when you specifically don't want calls through this object to
// ever go back into 3DMigoto. If hooking is disabled this is identical to the
// above, but when hooking this will be the trampoline object instead:
ID3D11Device1* HackerDeviceDirectModeProxy::GetPassThroughOrigDevice1()
{
	return mOrigDevice1;
}

//ID3D11DeviceContext1* HackerDeviceDirectModeProxy::GetPossiblyHookedOrigContext1()
//{
//	return mOrigContext1;
//}
//
//ID3D11DeviceContext1* HackerDeviceDirectModeProxy::GetPassThroughOrigContext1()
//{
//	if (mHackerContext)
//		return mHackerContext->GetPassThroughOrigContext1();
//
//	return mOrigContext1;
//}
//
//IUnknown* HackerDeviceDirectModeProxy::GetIUnknown()
//{
//	return mUnknown;
//}

//void HackerDeviceDirectModeProxy::HookDevice()
//{
//	// This will install hooks in the original device (if they have not
//	// already been installed from a prior device) which will call the
//	// equivalent function in this HackerDeviceDirectModeProxy. It returns a trampoline
//	// interface which we use in place of mOrigDevice1 to call the real
//	// original device, thereby side stepping the problem that calling the
//	// old mOrigDevice1 would be hooked and call back into us endlessly:
//	mOrigDevice1 = hook_device(mOrigDevice1, this);
//}





// -----------------------------------------------------------------------------------------------
// ToDo: I'd really rather not have these standalone utilities here, this file should
// ideally be only HackerDeviceDirectModeProxy and it's methods.  Because of our spaghetti Globals+Utils,
// it gets too involved to move these out right now.
template <class ID3D11Shader, class HackerShader,
	HRESULT(__stdcall ID3D11Device::*OrigCreateShader)(THIS_
		__in const void *pShaderBytecode,
		__in SIZE_T BytecodeLength,
		__in_opt ID3D11ClassLinkage *pClassLinkage,
		__out_opt ID3D11Shader **ppShader)>
static HRESULT CreateHackerRasterShader(HackerDeviceDirectModeProxy *pDeviceProxy, const wchar_t* shaderType, const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11Shader** ppShader, int CBNumber, bool patch, const wchar_t *fileName, FILETIME* pFileTime, bool hlsl)
{
	HRESULT hr = E_FAIL;
	std::vector<UINT> boundResources;
	std::vector<std::pair<UINT, UAVAccess>> uavs;
	int vPosReg = -1;
	int maxReg = -1;
	bool containsRTArrayIndex = false;
	bool contains2DUAV = false;

	ShaderByteCode bytecodeOut;
	SIZE_T bytecodeSizeOut;
	ID3D11Shader* pRealShader = nullptr;
	LogDebug(" create shader, size - %i \n", BytecodeLength);
	if (patch)
	{
		DMShaderReflection(pShaderBytecode, BytecodeLength, &boundResources, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex);
		if (PatchD3D11ShaderReplacementDirectMode(pShaderBytecode, BytecodeLength, G->StereoParamsReg, &bytecodeOut, &bytecodeSizeOut, shaderType, vPosReg >= 0 && !containsRTArrayIndex ? maxReg : -1, G->DMPerContextReg, vPosReg >= 0, CBNumber, G->dm_max_transform, contains2DUAV, vPosReg, G->raster_transform_every_ret)){
			hr = (pDeviceProxy->GetPassThroughOrigDevice1()->*OrigCreateShader)(bytecodeOut.data(), bytecodeSizeOut, pClassLinkage, &pRealShader);
			if (FAILED(hr)) {
				LogInfo("    error creating patched shader.\n");
				if (fileName)
				{
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_Orig.txt", fileName, shaderType);
					pDeviceProxy->mHackerDevice->DMWritePatchFailure(pBlobOrig, origFileName);

					ID3DBlob* pBlobPatched;
					D3DCreateBlob(bytecodeSizeOut, &pBlobPatched);
					memcpy(pBlobPatched->GetBufferPointer(), bytecodeOut.data(), pBlobPatched->GetBufferSize());
					wchar_t _fileName[MAX_PATH];
					swprintf_s(_fileName, MAX_PATH, L"%ls-%ls_Patched.txt", fileName, shaderType);
					pDeviceProxy->mHackerDevice->DMWritePatchFailure(pBlobPatched, _fileName);
				}
				return hr;
			}
			else if (fileName)
				pDeviceProxy->mHackerDevice->writeToShaderFixes(fileName, &bytecodeOut, bytecodeSizeOut, shaderType, pFileTime, hlsl);
		}
		else {
			LogDebug(" failed to patch proxy shader \n");
			ID3DBlob* pBlobOrig;
			D3DCreateBlob(BytecodeLength, &pBlobOrig);
			memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
			wchar_t origFileName[MAX_PATH];
			swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_Orig.txt", fileName, shaderType);
			pDeviceProxy->mHackerDevice->DMWritePatchFailure(pBlobOrig, origFileName);
		}
		//if (vPosReg >= 0)
		//{
		//	if (PatchD3D11ShaderReplacementDirectMode(pShaderBytecode, BytecodeLength, G->StereoParamsReg, &bytecodeOut, &bytecodeSizeOut, shaderType, vPosReg >= 0 && !containsRTArrayIndex ? maxReg : -1, G->DMPerContextReg, vPosReg >= 0, CBNumber, G->dm_max_transform, contains2DUAV, vPosReg))
		//	{
		//		hr = (pDeviceProxy->GetPassThroughOrigDevice1()->*OrigCreateShader)(bytecodeOut.data(), bytecodeSizeOut, pClassLinkage, &pPatchedShader);
		//		if (FAILED(hr)) {
		//			LogInfo("    error creating shader.\n");
		//			return hr;
		//		}
		//		else if (fileName) {
		//			pDeviceProxy->mHackerDevice->writeToShaderFixes(fileName, &bytecodeOut, bytecodeSizeOut, shaderType);
		//			pDeviceProxy->mHackerDevice->migotoResourceCount++;
		//		}
		//	}
		//	else {
		//		LogDebug(" failed to patch proxy shader \n");
		//		ID3DBlob* pBlobOrig;
		//		D3DCreateBlob(BytecodeLength, &pBlobOrig);
		//		memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
		//		wchar_t origFileName[MAX_PATH];
		//		swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_Orig.txt", fileName, shaderType);
		//		pDeviceProxy->mHackerDevice->DMWritePatchFailure(pBlobOrig, origFileName);
		//	}
		//	if (FAILED(hr))
		//		hr = (pDeviceProxy->GetPassThroughOrigDevice1()->*OrigCreateShader)(pShaderBytecode, BytecodeLength, pClassLinkage, &pNonTransformShader);
		//	if (FAILED(hr)) {
		//		LogInfo("    error creating shader.\n");
		//		return hr;
		//	}
		//	*ppShader = new HackerShader(pDeviceProxy->mHackerDevice, pPatchedShader, vPosReg, -1, 0, false, &boundResources, &uavs, contains2DUAV);
		//}
		//else {
		//	if (FAILED(hr))
		//		hr = (pDeviceProxy->GetPassThroughOrigDevice1()->*OrigCreateShader)(pShaderBytecode, BytecodeLength, pClassLinkage, &pNonTransformShader);
		//	if (FAILED(hr)) {
		//		LogInfo("    error creating shader.\n");
		//		return hr;
		//	}
		//	*ppShader = new HackerShader(pDeviceProxy->mHackerDevice, pNonTransformShader, vPosReg, -1, 0, false, &boundResources, &uavs, contains2DUAV);
		//}
	}
	else {
		DMShaderReflection(pShaderBytecode, BytecodeLength, &boundResources, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg);
		if (contains2DUAV)
		{
			if (PatchD3D11ShaderDirectModeUAV(pShaderBytecode, BytecodeLength, &bytecodeOut, &bytecodeSizeOut))
			{
				hr = (pDeviceProxy->GetPassThroughOrigDevice1()->*OrigCreateShader)(bytecodeOut.data(), bytecodeSizeOut, pClassLinkage, &pRealShader);
				if (FAILED(hr)) {
					LogInfo("    error creating 2D UAV patched shader.\n");
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_OrigUAVArray.txt", fileName, shaderType);
					pDeviceProxy->mHackerDevice->DMWritePatchFailure(pBlobOrig, origFileName);

					ID3DBlob* pBlobUAVArray;
					D3DCreateBlob(bytecodeSizeOut, &pBlobUAVArray);
					memcpy(pBlobUAVArray->GetBufferPointer(), bytecodeOut.data(), pBlobUAVArray->GetBufferSize());
					wchar_t _fileName[MAX_PATH];
					swprintf_s(_fileName, MAX_PATH, L"%ls-%ls_UAVArray.txt", fileName, shaderType);
					pDeviceProxy->mHackerDevice->DMWritePatchFailure(pBlobUAVArray, _fileName);
				}
			}
			else {
				LogInfo("    error creating 2D UAV patched shader.\n");
				ID3DBlob* pBlobOrig;
				D3DCreateBlob(BytecodeLength, &pBlobOrig);
				memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
				wchar_t origFileName[MAX_PATH];
				swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_OrigUAVArray.txt", fileName, shaderType);
				pDeviceProxy->mHackerDevice->DMWritePatchFailure(pBlobOrig, origFileName);
			}
		}
		if (FAILED(hr))
		{
			hr = (pDeviceProxy->GetPassThroughOrigDevice1()->*OrigCreateShader)(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);
			if (FAILED(hr)) {
				LogInfo("    error creating shader.\n");
				return hr;
			}
		}
	}

	*ppShader = new HackerShader(pDeviceProxy->mHackerDevice, pRealShader, hlsl, vPosReg, -1, 0, false, &boundResources, &uavs, contains2DUAV);
	return hr;
}
HRESULT HackerDeviceDirectModeProxy::CreateHackerVertexShader(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage * pClassLinkage, ID3D11VertexShader **ppShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl)
{
	HRESULT hr = E_FAIL;
	std::vector<UINT> boundResources;
	std::vector<std::pair<UINT, UAVAccess>> uavs;
	int vPosReg = -1;
	int maxReg = -1;
	bool containsRTArrayIndex = false;
	bool containsUAV2D = false;

	ShaderByteCode bytecodeOut;
	SIZE_T bytecodeSizeOut;
	ID3D11VertexShader* pRealShader = nullptr;
	LogDebug(" create shader, size - %i \n", BytecodeLength);
	if (patch)
	{
		DMShaderReflection(pShaderBytecode, BytecodeLength, &boundResources, &uavs, &containsUAV2D, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex);
		if (PatchD3D11ShaderReplacementDirectMode(pShaderBytecode, BytecodeLength, G->StereoParamsReg, &bytecodeOut, &bytecodeSizeOut, L"vs", vPosReg >= 0 && !containsRTArrayIndex ? maxReg : -1, G->DMPerContextReg, vPosReg >= 0, G->DX10VSCBNumber, G->dm_max_transform, containsUAV2D, vPosReg, G->raster_transform_every_ret))
		{
			hr = mOrigDevice1->CreateVertexShader(bytecodeOut.data(), bytecodeSizeOut, pClassLinkage, &pRealShader);
			
			if (FAILED(hr)) {
				LogInfo("    error creating patched vertex shader.\n");
				if (fileName)
				{
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_Orig.txt", fileName, L"vs");
					mHackerDevice->DMWritePatchFailure(pBlobOrig, origFileName);

					ID3DBlob* pBlobPatched;
					D3DCreateBlob(bytecodeSizeOut, &pBlobPatched);
					memcpy(pBlobPatched->GetBufferPointer(), bytecodeOut.data(), pBlobPatched->GetBufferSize());
					wchar_t _fileName[MAX_PATH];
					swprintf_s(_fileName, MAX_PATH, L"%ls-%ls_Patched.txt", fileName, L"vs");
					mHackerDevice->DMWritePatchFailure(pBlobPatched, _fileName);
				}
				return hr;
			}
			else if (fileName)
				mHackerDevice->writeToShaderFixes(fileName, &bytecodeOut, bytecodeSizeOut, L"vs", pFileTime, hlsl);
		}
		else {
			LogDebug(" failed to patch proxy vertex shader \n");
			ID3DBlob* pBlobOrig;
			D3DCreateBlob(BytecodeLength, &pBlobOrig);
			memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
			wchar_t origFileName[MAX_PATH];
			swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_Orig.txt", fileName, L"vs");
			mHackerDevice->DMWritePatchFailure(pBlobOrig, origFileName);
		}
		/*if (vPosReg >= 0)
		{
			if (PatchD3D11ShaderReplacementDirectMode(pShaderBytecode, BytecodeLength, G->StereoParamsReg, &bytecodeOut, &bytecodeSizeOut, L"vs", vPosReg >= 0 && !containsRTArrayIndex ? maxReg : -1, G->DMPerContextReg, vPosReg >= 0, G->DX10VSCBNumber, G->dm_max_transform, containsUAV2D, vPosReg))
			{
				hr = mOrigDevice1->CreateVertexShader(bytecodeOut.data(), bytecodeSizeOut, pClassLinkage, &pPatchedShader);
				if (FAILED(hr)) {
					LogInfo("    error creating shader.\n");
					return hr;
				}
				else if (fileName) {
					mHackerDevice->writeToShaderFixes(fileName, &bytecodeOut, bytecodeSizeOut, L"vs");
					mHackerDevice->migotoResourceCount++;
				}
			}
			else {
				LogDebug(" failed to patch proxy vertex shader \n");
				ID3DBlob* pBlobOrig;
				D3DCreateBlob(BytecodeLength, &pBlobOrig);
				memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
				wchar_t origFileName[MAX_PATH];
				swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_Orig.txt", fileName, L"vs");
				mHackerDevice->DMWritePatchFailure(pBlobOrig, origFileName);
			}
			if (FAILED(hr))
				hr = mOrigDevice1->CreateVertexShader(pShaderBytecode, BytecodeLength, pClassLinkage, &pNonTransformShader);
			if (FAILED(hr)) {
				LogInfo("    error creating shader.\n");
				return hr;
			}
			*ppShader = new HackerVertexShaderProxy(mHackerDevice, pPatchedShader, vPosReg, -1, 0, false, &boundResources, &uavs, containsUAV2D);
		}
		else {
			if (FAILED(hr))
				hr = mOrigDevice1->CreateVertexShader(pShaderBytecode, BytecodeLength, pClassLinkage, &pNonTransformShader);
			if (FAILED(hr)) {
				LogInfo("    error creating shader.\n");
				return hr;
			}
			*ppShader = new HackerVertexShaderProxy(mHackerDevice, pNonTransformShader, vPosReg, -1, 0, false, &boundResources, &uavs, containsUAV2D);
		}*/
	}
	else {
		DMShaderReflection(pShaderBytecode, BytecodeLength, &boundResources, &uavs, &containsUAV2D, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg);
		if (containsUAV2D)
		{
			if (PatchD3D11ShaderDirectModeUAV(pShaderBytecode, BytecodeLength, &bytecodeOut, &bytecodeSizeOut))
			{
				hr = mOrigDevice1->CreateVertexShader(bytecodeOut.data(), bytecodeSizeOut, pClassLinkage, &pRealShader);
				if (FAILED(hr)) {
					LogInfo("    error creating 2D UAV patched shader.\n");
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_OrigUAVArray.txt", fileName, L"vs");
					mHackerDevice->DMWritePatchFailure(pBlobOrig, origFileName);

					ID3DBlob* pBlobUAVArray;
					D3DCreateBlob(bytecodeSizeOut, &pBlobUAVArray);
					memcpy(pBlobUAVArray->GetBufferPointer(), bytecodeOut.data(), pBlobUAVArray->GetBufferSize());
					wchar_t _fileName[MAX_PATH];
					swprintf_s(_fileName, MAX_PATH, L"%ls-%ls_UAVArray.txt", fileName, L"vs");
					mHackerDevice->DMWritePatchFailure(pBlobUAVArray, _fileName);
				}
			}
			else {
				LogInfo("    error creating 2D UAV patched shader.\n");
				ID3DBlob* pBlobOrig;
				D3DCreateBlob(BytecodeLength, &pBlobOrig);
				memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
				wchar_t origFileName[MAX_PATH];
				swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_OrigUAVArray.txt", fileName, L"vs");
				mHackerDevice->DMWritePatchFailure(pBlobOrig, origFileName);
			}
		}
		if (FAILED(hr))
			hr = mOrigDevice1->CreateVertexShader(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);
		if (FAILED(hr)) {
			LogInfo("    error creating shader.\n");
			return hr;
		}
	}
	*ppShader = new HackerVertexShaderProxy(mHackerDevice, pRealShader, vPosReg, -1, 0, false, hlsl, &boundResources, &uavs, containsUAV2D);
	return hr;
	//return CreateHackerRasterShader<ID3D11VertexShader, HackerVertexShaderProxy, &ID3D11Device::CreateVertexShader>(this, L"vs", pShaderBytecode, BytecodeLength, pClassLinkage, ppShader, G->DX10VSCBNumber, patch, fileName);

	//HRESULT hr = E_FAIL;
	//std::vector<UINT> boundResources;
	//std::vector<std::pair<UINT, UAVAccess>> uavs;
	//int vPosReg = -1;
	//int maxReg = -1;
	//bool containsRTArrayIndex = false;

	//ShaderByteCode bytecodeOut;
	//SIZE_T bytecodeSizeOut;
	//ID3D11VertexShader* pRealShader = nullptr;
	//LogDebug(" create shader, size - %i \n", BytecodeLength);
	//if (patch)
	//{
	//	DMShaderReflection(pShaderBytecode, BytecodeLength, &boundResources, &uavs, nullptr, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex);
	//	if (PatchD3D11ShaderReplacementDirectMode(pShaderBytecode, BytecodeLength, G->StereoParamsReg, &bytecodeOut, &bytecodeSizeOut, L"vs", vPosReg >= 0 && !containsRTArrayIndex ? maxReg : -1, G->DMPerContextReg, vPosReg >= 0, G->DX10VSCBNumber, G->dm_max_transform))
	//	{
	//		hr = mOrigDevice1->CreateVertexShader(bytecodeOut.data(), bytecodeSizeOut, pClassLinkage, &pRealShader);
	//		if (!FAILED(hr) && fileName)
	//			mHackerDevice->writeToShaderFixes(fileName, &bytecodeOut, bytecodeSizeOut, L"vs");
	//	}	
	//}
	//else {
	//	DMShaderReflection(pShaderBytecode, BytecodeLength, &boundResources, &uavs, nullptr, nullptr, &vPosReg, nullptr, nullptr, nullptr);
	//	hr = mOrigDevice1->CreateVertexShader(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);
	//}
	//if (FAILED(hr)) {
	//	LogInfo("    error creating shader.\n");
	//	return hr;
	//}
	//*ppShader = new HackerVertexShaderProxy(mHackerDevice, pRealShader, nullptr, 0, true, nullptr, &std::wstring(L""), false, nullptr, nullptr, vPosReg, -1, 0, containsRTArrayIndex, nullptr, nullptr, nullptr, &boundResources, &uavs);
	//return hr;
}
HRESULT HackerDeviceDirectModeProxy::CreateHackerPixelShader(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11PixelShader** ppShader, bool patch, const wchar_t *fileName, FILETIME* pFileTime, bool hlsl)
{
	HRESULT hr = E_FAIL;
	std::vector<UINT> boundResources;
	std::vector<std::pair<UINT, UAVAccess>> uavs;
	bool contains2DUAV = false;

	ShaderByteCode bytecodeOut;
	SIZE_T bytecodeSizeOut;

	ID3D11PixelShader* pRealShader = nullptr;
	LogDebug(" create pixel shader, size - %i \n", BytecodeLength);
	DMShaderReflection(pShaderBytecode, BytecodeLength, &boundResources, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg);
	if (patch)
	{
		if (PatchD3D11ShaderReplacementDirectMode(pShaderBytecode, BytecodeLength, G->StereoParamsReg, &bytecodeOut, &bytecodeSizeOut, L"ps", -1, G->DMPerContextReg, false, -1, G->dm_max_transform, contains2DUAV, -1, G->raster_transform_every_ret))
			hr = mOrigDevice1->CreatePixelShader(bytecodeOut.data(), bytecodeSizeOut, pClassLinkage, &pRealShader);
		else
		{
			LogDebug(" failed to patch proxy pixel shader \n");
			ID3DBlob* pBlobOrig;
			D3DCreateBlob(BytecodeLength, &pBlobOrig);
			memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
			wchar_t origFileName[MAX_PATH];
			swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_Orig.txt", fileName, L"ps");
			mHackerDevice->DMWritePatchFailure(pBlobOrig, origFileName);
		}
		if (!FAILED(hr) && fileName)
			mHackerDevice->writeToShaderFixes(fileName, &bytecodeOut, bytecodeSizeOut, L"ps", pFileTime, hlsl);
	}
	else if (contains2DUAV)
	{
		if (PatchD3D11ShaderDirectModeUAV(pShaderBytecode, BytecodeLength, &bytecodeOut, &bytecodeSizeOut))
		{
			hr = mOrigDevice1->CreatePixelShader(bytecodeOut.data(), bytecodeSizeOut, pClassLinkage, &pRealShader);
			if (fileName)
			{
				if (FAILED(hr))
				{
					LogInfo("    error creating 2D UAV patched shader.\n");
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_OrigUAVArray.txt", fileName, L"ps");
					mHackerDevice->DMWritePatchFailure(pBlobOrig, origFileName);

					ID3DBlob* pBlobUAVArray;
					D3DCreateBlob(bytecodeSizeOut, &pBlobUAVArray);
					memcpy(pBlobUAVArray->GetBufferPointer(), bytecodeOut.data(), pBlobUAVArray->GetBufferSize());
					wchar_t _fileName[MAX_PATH];
					swprintf_s(_fileName, MAX_PATH, L"%ls-%ls_UAVArray.txt", fileName, L"ps");
					mHackerDevice->DMWritePatchFailure(pBlobUAVArray, _fileName);
				}
				else
					mHackerDevice->writeToShaderFixes(fileName, &bytecodeOut, bytecodeSizeOut, L"ps", pFileTime, hlsl);
			}
		}
		else if (fileName){
			LogInfo("    error creating 2D UAV patched shader.\n");
			ID3DBlob* pBlobOrig;
			D3DCreateBlob(BytecodeLength, &pBlobOrig);
			memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
			wchar_t origFileName[MAX_PATH];
			swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_OrigUAVArray.txt", fileName, L"ps");
			mHackerDevice->DMWritePatchFailure(pBlobOrig, origFileName);
		}
	}
	if (FAILED(hr))
		hr = mOrigDevice1->CreatePixelShader(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);
	
	if (FAILED(hr)) {
		LogInfo("    error creating pixel shader.\n");
		return hr;
	}
	*ppShader = new HackerPixelShaderProxy(mHackerDevice, pRealShader, hlsl, &boundResources, &uavs, contains2DUAV);

	return hr;
}
HRESULT HackerDeviceDirectModeProxy::CreateHackerDomainShader(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11DomainShader** ppShader, bool patch, const wchar_t *fileName, FILETIME* pFileTime, bool hlsl)
{
	return CreateHackerRasterShader<ID3D11DomainShader, HackerDomainShaderProxy, &ID3D11Device::CreateDomainShader>(this, L"ds", pShaderBytecode, BytecodeLength, pClassLinkage, ppShader, G->DX10DSCBNumber, patch, fileName, pFileTime, hlsl);
}
HRESULT HackerDeviceDirectModeProxy::CreateHackerHullShader(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11HullShader** ppShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl)
{
	HRESULT hr = E_FAIL;
	std::vector<UINT> boundResources;
	std::vector<std::pair<UINT, UAVAccess>> uavs;
	bool contains2DUAV = false;

	ShaderByteCode bytecodeOut;
	SIZE_T bytecodeSizeOut;

	ID3D11HullShader* pRealShader = nullptr;
	LogDebug(" create hull shader, size - %i \n", BytecodeLength);
	DMShaderReflection(pShaderBytecode, BytecodeLength, &boundResources, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg);
	if (patch)
	{
		if (PatchD3D11ShaderReplacementDirectMode(pShaderBytecode, BytecodeLength, G->StereoParamsReg, &bytecodeOut, &bytecodeSizeOut, L"hs", -1, G->DMPerContextReg, false, -1, G->dm_max_transform, contains2DUAV, -1, G->raster_transform_every_ret))
			hr = mOrigDevice1->CreateHullShader(bytecodeOut.data(), bytecodeSizeOut, pClassLinkage, &pRealShader);
		else
		{
			LogDebug(" failed to patch proxy hull shader \n");
			ID3DBlob* pBlobOrig;
			D3DCreateBlob(BytecodeLength, &pBlobOrig);
			memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
			wchar_t origFileName[MAX_PATH];
			swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_Orig.txt", fileName, L"hs");
			mHackerDevice->DMWritePatchFailure(pBlobOrig, origFileName);
		}
		if (!FAILED(hr) && fileName)
			mHackerDevice->writeToShaderFixes(fileName, &bytecodeOut, bytecodeSizeOut, L"hs", pFileTime, hlsl);
	}
	else if (contains2DUAV)
	{
		if (PatchD3D11ShaderDirectModeUAV(pShaderBytecode, BytecodeLength, &bytecodeOut, &bytecodeSizeOut))
		{
			hr = mOrigDevice1->CreateHullShader(bytecodeOut.data(), bytecodeSizeOut, pClassLinkage, &pRealShader);
			if (fileName)
			{
				if (FAILED(hr))
				{
					LogInfo("    error creating 2D UAV patched shader.\n");
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_OrigUAVArray.txt", fileName, L"hs");
					mHackerDevice->DMWritePatchFailure(pBlobOrig, origFileName);

					ID3DBlob* pBlobUAVArray;
					D3DCreateBlob(bytecodeSizeOut, &pBlobUAVArray);
					memcpy(pBlobUAVArray->GetBufferPointer(), bytecodeOut.data(), pBlobUAVArray->GetBufferSize());
					wchar_t _fileName[MAX_PATH];
					swprintf_s(_fileName, MAX_PATH, L"%ls-%ls_UAVArray.txt", fileName, L"hs");
					mHackerDevice->DMWritePatchFailure(pBlobUAVArray, _fileName);
				}
				else
					mHackerDevice->writeToShaderFixes(fileName, &bytecodeOut, bytecodeSizeOut, L"hs", pFileTime, hlsl);
			}
		}
		else if (fileName) {
			LogInfo("    error creating 2D UAV patched shader.\n");
			ID3DBlob* pBlobOrig;
			D3DCreateBlob(BytecodeLength, &pBlobOrig);
			memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
			wchar_t origFileName[MAX_PATH];
			swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_OrigUAVArray.txt", fileName, L"hs");
			mHackerDevice->DMWritePatchFailure(pBlobOrig, origFileName);
		}
	}
	if (FAILED(hr))
		hr = mOrigDevice1->CreateHullShader(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);

	if (FAILED(hr)) {
		LogInfo("    error creating hull shader.\n");
		return hr;
	}
	*ppShader = new HackerHullShaderProxy(mHackerDevice, pRealShader, hlsl, &boundResources, &uavs, contains2DUAV);

	return hr;
	//return CreateHackerRasterShader<ID3D11HullShader, HackerHullShaderProxy, &ID3D11Device::CreateHullShader>(this, L"hs", pShaderBytecode, BytecodeLength, pClassLinkage, ppShader, -1, patch, fileName);
}
HRESULT HackerDeviceDirectModeProxy::CreateHackerGeometryShader(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11GeometryShader** ppShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl)
{
	HRESULT hr = E_FAIL;
	std::vector<UINT> boundResources;
	std::vector<std::pair<UINT, UAVAccess>> uavs;
	int vPosReg = -1;
	int maxReg = -1;
	bool containsRTArrayIndex = false;
	bool contains2DUAV = false;

	ShaderByteCode bytecodeOut;
	SIZE_T bytecodeSizeOut;
	ID3D11GeometryShader* pRealShader = nullptr;
	LogDebug(" create shader, size - %i \n", BytecodeLength);
	if (patch)
	{
		DMShaderReflection(pShaderBytecode, BytecodeLength, &boundResources, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex);
		if (PatchD3D11ShaderReplacementDirectMode(pShaderBytecode, BytecodeLength, G->StereoParamsReg, &bytecodeOut, &bytecodeSizeOut, L"gs", vPosReg >= 0 && !containsRTArrayIndex ? maxReg : -1, G->DMPerContextReg, vPosReg >= 0, -1, G->dm_max_transform, contains2DUAV, vPosReg, G->raster_transform_every_ret))
		{
			hr = mOrigDevice1->CreateGeometryShader(bytecodeOut.data(), bytecodeSizeOut, pClassLinkage, &pRealShader);
			if (FAILED(hr))
			{
				LogInfo("    error creating patched geometry shader.\n");
				if (fileName)
				{
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_Orig.txt", fileName, L"gs");
					mHackerDevice->DMWritePatchFailure(pBlobOrig, origFileName);

					ID3DBlob* pBlobPatched;
					D3DCreateBlob(bytecodeSizeOut, &pBlobPatched);
					memcpy(pBlobPatched->GetBufferPointer(), bytecodeOut.data(), pBlobPatched->GetBufferSize());
					wchar_t _fileName[MAX_PATH];
					swprintf_s(_fileName, MAX_PATH, L"%ls-%ls_Patched.txt", fileName, L"gs");
					mHackerDevice->DMWritePatchFailure(pBlobPatched, _fileName);
				}
				return hr;
			}
			else if (fileName)
				mHackerDevice->writeToShaderFixes(fileName, &bytecodeOut, bytecodeSizeOut, L"gs", pFileTime, hlsl);
		}
		else {
			LogDebug(" failed to patch proxy geometry shader \n");
			ID3DBlob* pBlobOrig;
			D3DCreateBlob(BytecodeLength, &pBlobOrig);
			memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
			wchar_t origFileName[MAX_PATH];
			swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_Orig.txt", fileName, L"gs");
			mHackerDevice->DMWritePatchFailure(pBlobOrig, origFileName);
		}
	}
	else {

		DMShaderReflection(pShaderBytecode, BytecodeLength, &boundResources, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, nullptr, nullptr);
		if (contains2DUAV)
		{
			if (PatchD3D11ShaderDirectModeUAV(pShaderBytecode, BytecodeLength, &bytecodeOut, &bytecodeSizeOut))
			{
				hr = mOrigDevice1->CreateGeometryShader(bytecodeOut.data(), bytecodeSizeOut, pClassLinkage, &pRealShader);
				if (fileName)
				{
					if (FAILED(hr))
					{
						LogInfo("    error creating 2D UAV patched shader.\n");
						ID3DBlob* pBlobOrig;
						D3DCreateBlob(BytecodeLength, &pBlobOrig);
						memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
						wchar_t origFileName[MAX_PATH];
						swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_OrigUAVArray.txt", fileName, L"gs");
						mHackerDevice->DMWritePatchFailure(pBlobOrig, origFileName);

						ID3DBlob* pBlobUAVArray;
						D3DCreateBlob(bytecodeSizeOut, &pBlobUAVArray);
						memcpy(pBlobUAVArray->GetBufferPointer(), bytecodeOut.data(), pBlobUAVArray->GetBufferSize());
						wchar_t _fileName[MAX_PATH];
						swprintf_s(_fileName, MAX_PATH, L"%ls-%ls_UAVArray.txt", fileName, L"gs");
						mHackerDevice->DMWritePatchFailure(pBlobUAVArray, _fileName);
					}
					else
						mHackerDevice->writeToShaderFixes(fileName, &bytecodeOut, bytecodeSizeOut, L"gs", pFileTime, hlsl);
				}
			}
			else if (fileName)
			{
				LogInfo("    error creating 2D UAV patched shader.\n");
				ID3DBlob* pBlobOrig;
				D3DCreateBlob(BytecodeLength, &pBlobOrig);
				memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
				wchar_t origFileName[MAX_PATH];
				swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_OrigUAVArray.txt", fileName, L"gs");
				mHackerDevice->DMWritePatchFailure(pBlobOrig, origFileName);
			}
		}
	}
	if (FAILED(hr))
		hr = mOrigDevice1->CreateGeometryShader(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);
	if (FAILED(hr)) {
		LogInfo("    error creating shader.\n");
		return hr;
	}
	*ppShader = new HackerGeometryShaderProxy(mHackerDevice, pRealShader, hlsl, vPosReg, -1, 0, containsRTArrayIndex, &boundResources, &uavs, contains2DUAV);
	return hr;
	//return CreateHackerRasterShader<ID3D11GeometryShader, HackerGeometryShaderProxy, &ID3D11Device::CreateGeometryShader>(this, L"gs", pShaderBytecode, BytecodeLength, pClassLinkage, ppShader, -1, patch, fileName);
}
HRESULT HackerDeviceDirectModeProxy::CreateHackerComputeShader(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11ComputeShader** ppShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl)
{
	HRESULT hr = E_FAIL;
	std::vector<UINT> boundResources;
	std::vector<std::pair<UINT, UAVAccess>> uavs;
	bool contains2DUAV = false;

	ShaderByteCode bytecodeOut;
	SIZE_T bytecodeSizeOut;
	ID3D11ComputeShader* pRealShader = nullptr;
	LogDebug(" create compute shader, size - %i \n", BytecodeLength);
	DMShaderReflection(pShaderBytecode, BytecodeLength, &boundResources, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg);
	if (patch)
	{
		if (PatchD3D11ShaderReplacementDirectMode(pShaderBytecode, BytecodeLength, G->StereoParamsReg, &bytecodeOut, &bytecodeSizeOut, L"cs", -1, G->DMPerContextReg, false, G->StereoParamsCBReg, G->dm_max_transform, contains2DUAV, -1, G->raster_transform_every_ret))
		{
			hr = mOrigDevice1->CreateComputeShader(bytecodeOut.data(), bytecodeSizeOut, pClassLinkage, &pRealShader);
			if (!FAILED(hr) && fileName)
				mHackerDevice->writeToShaderFixes(fileName, &bytecodeOut, bytecodeSizeOut, L"cs", pFileTime, hlsl);
		}
		else {
			LogDebug(" failed to patch proxy compute shader \n");
			ID3DBlob* pBlobOrig;
			D3DCreateBlob(BytecodeLength, &pBlobOrig);
			memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
			wchar_t origFileName[MAX_PATH];
			swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_Orig.txt", fileName, L"cs");
			mHackerDevice->DMWritePatchFailure(pBlobOrig, origFileName);
		}
			
	}
	else if (contains2DUAV)
	{
		if (PatchD3D11ShaderDirectModeUAV(pShaderBytecode, BytecodeLength, &bytecodeOut, &bytecodeSizeOut))
		{
			hr = mOrigDevice1->CreateComputeShader(bytecodeOut.data(), bytecodeSizeOut, pClassLinkage, &pRealShader);
			if (fileName)
			{
				if (FAILED(hr))
				{
					LogInfo("    error creating 2D UAV patched shader.\n");
					ID3DBlob* pBlobOrig;
					D3DCreateBlob(BytecodeLength, &pBlobOrig);
					memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
					wchar_t origFileName[MAX_PATH];
					swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_OrigUAVArray.txt", fileName, L"cs");
					mHackerDevice->DMWritePatchFailure(pBlobOrig, origFileName);

					ID3DBlob* pBlobUAVArray;
					D3DCreateBlob(bytecodeSizeOut, &pBlobUAVArray);
					memcpy(pBlobUAVArray->GetBufferPointer(), bytecodeOut.data(), pBlobUAVArray->GetBufferSize());
					wchar_t _fileName[MAX_PATH];
					swprintf_s(_fileName, MAX_PATH, L"%ls-%ls_UAVArray.txt", fileName, L"cs");
					mHackerDevice->DMWritePatchFailure(pBlobUAVArray, _fileName);
				}else
					mHackerDevice->writeToShaderFixes(fileName, &bytecodeOut, bytecodeSizeOut, L"cs", pFileTime, hlsl);
			}
		}
		else if (fileName)
		{
			LogInfo("    error creating 2D UAV patched shader.\n");
			ID3DBlob* pBlobOrig;
			D3DCreateBlob(BytecodeLength, &pBlobOrig);
			memcpy(pBlobOrig->GetBufferPointer(), pShaderBytecode, pBlobOrig->GetBufferSize());
			wchar_t origFileName[MAX_PATH];
			swprintf_s(origFileName, MAX_PATH, L"%ls-%ls_OrigUAVArray.txt", fileName, L"cs");
			mHackerDevice->DMWritePatchFailure(pBlobOrig, origFileName);
		}
	}
	if (FAILED(hr))
		hr = mOrigDevice1->CreateComputeShader(pShaderBytecode, BytecodeLength, pClassLinkage, &pRealShader);

	if (FAILED(hr)) {
		LogInfo("    error compute creating shader.\n");
		return hr;
	}
	*ppShader = new HackerComputeShaderProxy(mHackerDevice, pRealShader, hlsl, &boundResources, &uavs, contains2DUAV);
	return hr;
}
//char* HackerDeviceDirectModeProxy::LoadPatchedShader(const wchar_t* fileName, const wchar_t* shaderType, const void* pShaderBytecode, SIZE_T BytecodeLength, SIZE_T& pCodeSize)
//{
//	char* pCode = 0;
//	string shaderModel;
//	if (G->GP.GP && G->GP.GPShaderFixesDM)
//	{
//		wchar_t bin_path[MAX_PATH];
//		swprintf_s(bin_path, MAX_PATH, L"%ls\\%ls-%ls.bin", G->SHADERFIXESDM_SUFFIX, fileName, shaderType);
//		//vector<char> asmTextBytes;
//		//if (asmTextBytes.size() == 0)
//		// 
//		//{
//		char _bin_path[MAX_PATH];
//		wcstombs(_bin_path, bin_path, MAX_PATH);
//			const Geo11::File* file = G->GP.GP->binary_files()->LookupByKey(_bin_path);
//			if (file)
//			{
//				pCodeSize = file->bytes()->size();
//				pCode = new char[pCodeSize];
//				LogInfo("    Bytecode loaded. Size = %Iu\n", pCodeSize);
//
//				shaderModel = "bin";		// tag it as reload candidate, but needing disassemble
//				return pCode;
//			}
//			//if (G->GP.GPLocalSF)
//			//{
//			//	const Geo11Local::File* file = G->GP.GPLocalSF->files()->LookupByKey(bin_path);
//			//	if (file)
//			//	{
//			//		pCodeSize = file->bytes()->size();
//			//		pCode = new char[pCodeSize];
//			//		LogInfo("    Bytecode loaded. Size = %Iu\n", pCodeSize);
//
//			//		shaderModel = "bin";		// tag it as reload candidate, but needing disassemble
//			//		return pCode;
//			//	}
//			//}
//			//if (G->GP.GPShaderFixesDMDirNew)
//			//{
//			//	std::unordered_map<std::string, std::vector<uint8_t>>::iterator it = G->GP.GPShaderFixesDMDirNew->find(bin_path);
//			//	if (it != G->GP.GPShaderFixesDMDirNew->end())
//			//	{
//			//		pCodeSize = it->second.size();
//			//		pCode = new char[pCodeSize];
//			//		LogInfo("    Bytecode loaded. Size = %Iu\n", pCodeSize);
//			//		shaderModel = "bin";		// tag it as reload candidate, but needing disassemble
//			//		return pCode;
//			//	}
//			//	/*it = G->GP.GPShaderFixesDMDirNew->find(txt_path);
//			//	if (it != G->GP.GPShaderFixesDMDirNew->end())
//			//	{
//			//		LogInfo("    Replacement ASM shader found. Assembling replacement ASM code.\n");
//			//		asmTextBytes = vector<char>(it->second.size());
//			//		LogInfo("    Asm source code loaded. Size = %d\n", it->second.size());
//			//	}*/
//			//}
//			/*else {
//				const Geo11::File* file = G->GP.GPShaderFixesDMDir->files()->LookupByKey(txt_path);
//				if (file)
//				{
//					LogInfo("    Replacement ASM shader found. Assembling replacement ASM code.\n");
//					asmTextBytes = vector<char>(file->bytes()->size());
//					LogInfo("    Asm source code loaded. Size = %d\n", file->bytes()->size());
//				}
//			}*/
//		//}
//
//		//if (asmTextBytes.size() > 0)
//		//{
//		//	vector<::byte> byteCode(BytecodeLength);
//		//	memcpy(byteCode.data(), pShaderBytecode, BytecodeLength);
//
//		//	// Re-assemble the ASM text back to binary
//		//	try
//		//	{
//		//		vector<AssemblerParseError> parse_errors;
//		//		byteCode = AssembleFluganWithOptionalSignatureParsing(&asmTextBytes, G->assemble_signature_comments, &byteCode, &parse_errors);
//
//		//		// Assuming the re-assembly worked, let's make it the active shader code.
//		//		pCodeSize = byteCode.size();
//		//		pCode = new char[pCodeSize];
//		//		memcpy(pCode, byteCode.data(), pCodeSize);
//
//		//		// Cache binary replacement.
//		//		if (parse_errors.empty()) {
//		//			if (G->CACHE_SHADERS && pCode && parse_errors.empty() && G->GP.GPShaderFixesDMDirNew)
//		//			{
//		//				EnterCriticalSection(&G->GP.GPShaderFixesDMDirNewCS);
//		//				G->GP.GPShaderFixesDMDirty = true;
//		//				(*G->GP.GPShaderFixesDMDirNew)[bin_path] = std::vector<uint8_t>(pCode, pCode + pCodeSize);
//		//				LeaveCriticalSection(&G->GP.GPShaderFixesDMDirNewCS);
//		//			}
//		//		}
//		//		else {
//		//			// Parse errors are currently being treated as non-fatal on
//		//			// creation time replacement and ShaderRegex for backwards
//		//			// compatibility (live shader reload is fatal).
//		//			for (auto& parse_error : parse_errors)
//		//				LogOverlay(LOG_NOTICE, "%S: %s\n", txt_path, parse_error.what());
//
//		//			// Do not record the timestamp so that F10 will reload the
//		//			// shader even if not touched in the meantime allowing the
//		//			// shaderhackers to see their bugs. For much the same
//		//			// reason we disable caching these shaders above (though
//		//			// that is not retrospective if a cache already existed).
//		//			//timeStamp = { 0 };
//		//		}
//		//	}
//		//	catch (const exception& e)
//		//	{
//		//		LogOverlay(LOG_WARNING, "Error assembling %S: %s\n",
//		//			txt_path, e.what());
//		//	}
//		//}
//		return pCode;
//	}
//	FILETIME ftWrite;
//	wchar_t path[MAX_PATH];
//	swprintf_s(path, MAX_PATH, L"%ls\\%ls-%ls.bin", G->SHADER_PATH_DM, fileName, shaderType);
//	if (!LoadCachedShader(path, shaderType, pCode, pCodeSize, shaderModel, ftWrite))
//	{
//		HANDLE f;
//		swprintf_s(path, MAX_PATH, L"%ls\\%ls-%ls.txt", G->SHADER_PATH_DM, fileName, shaderType);
//		f = CreateFile(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
//		if (f != INVALID_HANDLE_VALUE)
//		{
//			LogInfo("    Replacement ASM shader found. Assembling replacement ASM code.\n");
//			WarnIfConflictingShaderExists(path, end_user_conflicting_shader_msg);
//
//			DWORD srcDataSize = GetFileSize(f, 0);
//			vector<char> asmTextBytes(srcDataSize);
//			DWORD readSize;
//			FILETIME ftWrite;
//			if (!ReadFile(f, asmTextBytes.data(), srcDataSize, &readSize, 0)
//				|| !GetFileTime(f, NULL, NULL, &ftWrite)
//				|| srcDataSize != readSize)
//				LogInfo("    Error reading file.\n");
//			CloseHandle(f);
//			LogInfo("    Asm source code loaded. Size = %d\n", srcDataSize);
//
//			vector<::byte> byteCode(BytecodeLength);
//			memcpy(byteCode.data(), pShaderBytecode, BytecodeLength);
//
//			// Re-assemble the ASM text back to binary
//			try
//			{
//				vector<AssemblerParseError> parse_errors;
//				byteCode = AssembleFluganWithOptionalSignatureParsing(&asmTextBytes, G->assemble_signature_comments, &byteCode, &parse_errors);
//
//				// Assuming the re-assembly worked, let's make it the active shader code.
//				pCodeSize = byteCode.size();
//				pCode = new char[pCodeSize];
//				memcpy(pCode, byteCode.data(), pCodeSize);
//
//				// Cache binary replacement.
//				if (parse_errors.empty()) {
//					if (G->CACHE_SHADERS && pCode && parse_errors.empty())
//					{
//						// Write reassembled binary output as a cached shader.
//						FILE* fw;
//						swprintf_s(path, MAX_PATH, L"%ls\\%ls-%ls.bin", G->SHADER_PATH_DM, fileName, shaderType);
//						wfopen_ensuring_access(&fw, path, L"wb");
//						if (fw)
//						{
//							LogInfoW(L"    storing reassembled binary to %s\n", path);
//							fwrite(byteCode.data(), 1, byteCode.size(), fw);
//							fclose(fw);
//
//							// Set the last modified timestamp on the cached shader to match the
//							// .txt file it is created from, so we can later check its validity:
//							set_file_last_write_time(path, &ftWrite);
//						}
//						else
//						{
//							LogInfoW(L"    error storing reassembled binary to %s\n", path);
//						}
//					}
//				}
//				else {
//					// Parse errors are currently being treated as non-fatal on
//					// creation time replacement and ShaderRegex for backwards
//					// compatibility (live shader reload is fatal).
//					for (auto& parse_error : parse_errors)
//						LogOverlay(LOG_NOTICE, "%S: %s\n", path, parse_error.what());
//
//					// Do not record the timestamp so that F10 will reload the
//					// shader even if not touched in the meantime allowing the
//					// shaderhackers to see their bugs. For much the same
//					// reason we disable caching these shaders above (though
//					// that is not retrospective if a cache already existed).
//					//timeStamp = { 0 };
//				}
//			}
//			catch (const exception& e)
//			{
//				LogOverlay(LOG_WARNING, "Error assembling %S: %s\n",
//					path, e.what());
//			}
//		}
//	}
//	return pCode;
//}

// -----------------------------------------------------------------------------------------------
/*** IUnknown methods ***/

STDMETHODIMP_(ULONG) HackerDeviceDirectModeProxy::AddRef(THIS)
{
	return mOrigDevice1->AddRef();
}

STDMETHODIMP_(ULONG) HackerDeviceDirectModeProxy::Release(THIS)
{
	return mOrigDevice1->Release();
}

// If called with IDXGIDevice, that's the game trying to access the original DXGIFactory to 
// get access to the swap chain.  We need to return a HackerDXGIDevice so that we can get 
// access to that swap chain.
// 
// This is the 'secret' path to getting the DXGIFactory and thus the swap chain, without
// having to go direct to DXGI calls. As described:
// https://msdn.microsoft.com/en-us/library/windows/desktop/bb174535(v=vs.85).aspx
//
// This technique is used in Mordor for sure, and very likely others.
//
// Next up, it seems that we also need to handle a QueryInterface(IDXGIDevice1), as
// WatchDogs uses that call.  Another oddity: this device is called to return the
// same device. ID3D11Device->QueryInterface(ID3D11Device).  No idea why, but we
// need to return our wrapped version.
// 
// 1-4-18: No longer using this technique, we have a direct hook on CreateSwapChain,
// which will catch all variants. But leaving documentation for awhile.

// New addition, we need to also look for QueryInterface casts to different types.
// In Dragon Age, it seems clear that they are upcasting their ID3D11Device to an
// ID3D11Device1, and if we don't wrap that, we have an object leak where they can bypass us.
//
// Initial call needs to be LogDebug, because this is otherwise far to chatty in the
// log.  That can be kind of misleading, so careful with missing log info. To
// keep it consistent, all normal cases will be LogDebug, error states are LogInfo.

HRESULT STDMETHODCALLTYPE HackerDeviceDirectModeProxy::QueryInterface(
	/* [in] */ REFIID riid,
	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject)
{
	return mOrigDevice1->QueryInterface(riid, ppvObject);
}

// -----------------------------------------------------------------------------------------------

/*** ID3D11Device methods ***/

// These are the boilerplate routines that are necessary to pass through any calls to these
// to Direct3D.  Since Direct3D does not have proper objects, we can't rely on super class calls.

STDMETHODIMP HackerDeviceDirectModeProxy::CreateUnorderedAccessView(THIS_
	/* [annotation] */
	__in  ID3D11Resource *pResource,
	/* [annotation] */
	__in_opt  const D3D11_UNORDERED_ACCESS_VIEW_DESC *pDesc,
	/* [annotation] */
	__out_opt  ID3D11UnorderedAccessView **ppUAView)
{
	LogDebug("HackerDeviceDirectModeProxy::CreateUnorderedAccessView(%s@%p), with resource handle = %p, dimension = %i \n", type_name(this), this, pResource, pDesc ? pDesc->ViewDimension : -1);
	HRESULT hr = S_OK;
	ID3D11Resource *pOrigResource = pResource;
	HackerResource *pHackerRes = nullptr;
	hr = pResource->QueryInterface(IID_HackerResource, (void**)&pHackerRes);
	ID3D11UnorderedAccessView *pRightUAVView = nullptr;
	ID3D11UnorderedAccessView *pUAVView = nullptr;
	D3D11_UNORDERED_ACCESS_VIEW_DESC orig_desc;
	if (!FAILED(hr) && pHackerRes)
		hr = pHackerRes->CreateUnorderedAccessView(pDesc, &pUAVView, &pRightUAVView, &orig_desc);
	else {
		D3D11_UNORDERED_ACCESS_VIEW_DESC newDesc;
		const D3D11_UNORDERED_ACCESS_VIEW_DESC* pNewDesc = pDesc;
		D3D11_RESOURCE_DIMENSION type;
		pOrigResource->GetType(&type);
		if (type == D3D11_RESOURCE_DIMENSION::D3D11_RESOURCE_DIMENSION_TEXTURE2D) {
			D3D11_TEXTURE2D_DESC tex2DDesc;
			reinterpret_cast<ID3D11Texture2D*>(pOrigResource)->GetDesc(&tex2DDesc);
			mHackerDevice->uav_desc(&tex2DDesc, pDesc, &orig_desc, &pNewDesc, &newDesc, false);
		}
		hr = mOrigDevice1->CreateUnorderedAccessView(pOrigResource, pNewDesc, &pUAVView);
		if (FAILED(hr))
			LogDebug(" failed to create orig uav %i \n", hr);
		pUAVView->GetDesc(&orig_desc);
	}
	if (pUAVView)
	{	
		*ppUAView = new HackerUnorderedAccessView(pUAVView, mHackerDevice, pHackerRes, pRightUAVView, &orig_desc);
		LogDebug("HackerDeviceDirectModeProxy::CreateUnorderedAccessView = %p \n", *ppUAView);
	}
	return hr;
}
STDMETHODIMP HackerDeviceDirectModeProxy::CreateRenderTargetView(THIS_
	/* [annotation] */
	__in  ID3D11Resource *pResource,
	/* [annotation] */
	__in_opt  const D3D11_RENDER_TARGET_VIEW_DESC *pDesc,
	/* [annotation] */
	__out_opt  ID3D11RenderTargetView **ppRTView)
{
	LogDebug("HackerDeviceDirectModeProxy::CreateRenderTargetView(%s@%p), with resource handle = %p, dimension = %i \n", type_name(this), this, pResource, pDesc ? pDesc->ViewDimension : -1);
	HRESULT hr = S_OK;
	ID3D11Resource *pOrigResource = pResource;
	HackerResource *pHackerRes = nullptr;
	hr = pResource->QueryInterface(IID_HackerResource, (void**)&pHackerRes);
	D3D11_RENDER_TARGET_VIEW_DESC new_desc;
	const D3D11_RENDER_TARGET_VIEW_DESC* pNewDesc = pDesc;
	ID3D11RenderTargetView* pLeftRTView = nullptr;
	ID3D11RenderTargetView *pRightRTView = nullptr;
	ID3D11RenderTargetView* pRTView = nullptr;
	if (!FAILED(hr) && pHackerRes)
		hr = pHackerRes->CreateRenderTargetView(&pNewDesc, &new_desc, &pRTView, &pLeftRTView, &pRightRTView);
	else {
		hr = mOrigDevice1->CreateRenderTargetView(pOrigResource, pDesc, &pRTView);
		pLeftRTView = pRTView;
		LogDebug("orig resource_handle = %p\n", pOrigResource);
	}
	if (FAILED(hr))
		LogDebug(" failed to create rtv %i \n", hr);
	if (pRTView)
	{
		*ppRTView = new HackerRenderTargetView(pRTView, mHackerDevice, pHackerRes, pRightRTView, pLeftRTView);
		LogDebug("HackerDeviceDirectModeProxy::CreateRenderTargetView = %p \n", *ppRTView);
	}
	return hr;
}

STDMETHODIMP HackerDeviceDirectModeProxy::CreateDepthStencilView(THIS_
	/* [annotation] */
	__in  ID3D11Resource *pResource,
	/* [annotation] */
	__in_opt  const D3D11_DEPTH_STENCIL_VIEW_DESC *pDesc,
	/* [annotation] */
	__out_opt  ID3D11DepthStencilView **ppDepthStencilView)
{
	LogDebug("HackerDeviceDirectModeProxy::CreateDepthStencilView(%s@%p), with resource handle = %p, dimension = %i \n", type_name(this), this, pResource, pDesc ? pDesc->ViewDimension : -1);
	HRESULT hr = S_OK;
	if (ppDepthStencilView)
	{
		ID3D11DepthStencilView *pOrigDepthStencilView = NULL;
		ID3D11Resource *pOrigResource = pResource;
		HackerResource *pHackerRes = nullptr;
		D3D11_DEPTH_STENCIL_VIEW_DESC new_desc;
		const D3D11_DEPTH_STENCIL_VIEW_DESC* pNewDesc = pDesc;
		ID3D11DepthStencilView *pRightDepthStencilView = nullptr;
		ID3D11DepthStencilView* pLeftDepthStencilView = nullptr;
		hr = pResource->QueryInterface(IID_HackerResource, (void**)&pHackerRes);
		if (!FAILED(hr) && pHackerRes)
			hr = pHackerRes->CreateDepthStencilView(&pNewDesc, &new_desc, &pOrigDepthStencilView, &pLeftDepthStencilView, &pRightDepthStencilView);
		else {
			hr = mOrigDevice1->CreateDepthStencilView(pOrigResource, pDesc, &pOrigDepthStencilView);
			pLeftDepthStencilView = pOrigDepthStencilView;
			LogDebug("orig resource_handle = %p\n", pOrigResource);
		}
		if (FAILED(hr))
			LogDebug(" failed to create depth stencil view %i", hr);
		if (pOrigDepthStencilView) {
			HackerDepthStencilView *pWrappedDepthStencilView = new HackerDepthStencilView(pOrigDepthStencilView, mHackerDevice, pHackerRes, pRightDepthStencilView, pLeftDepthStencilView);
			*ppDepthStencilView = pWrappedDepthStencilView;
		}
		else
			*ppDepthStencilView = NULL;
	}
	else
		hr = mOrigDevice1->CreateDepthStencilView(pResource, pDesc, ppDepthStencilView);
	if (ppDepthStencilView && *ppDepthStencilView) LogDebug("returns result - %i, wrapped depth stencil - %p \n", hr, *ppDepthStencilView);
	return hr;
}

STDMETHODIMP HackerDeviceDirectModeProxy::CreateInputLayout(THIS_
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
	return mOrigDevice1->CreateInputLayout(pInputElementDescs, NumElements, pShaderBytecodeWithInputSignature,
		BytecodeLength, ppInputLayout);
}

STDMETHODIMP HackerDeviceDirectModeProxy::CreateClassLinkage(THIS_
	/* [annotation] */
	__out  ID3D11ClassLinkage **ppLinkage)
{
	return mOrigDevice1->CreateClassLinkage(ppLinkage);
}

STDMETHODIMP HackerDeviceDirectModeProxy::CreateBlendState(THIS_
	/* [annotation] */
	__in  const D3D11_BLEND_DESC *pBlendStateDesc,
	/* [annotation] */
	__out_opt  ID3D11BlendState **ppBlendState)
{
	return mOrigDevice1->CreateBlendState(pBlendStateDesc, ppBlendState);
}

STDMETHODIMP HackerDeviceDirectModeProxy::CreateDepthStencilState(THIS_
	/* [annotation] */
	__in  const D3D11_DEPTH_STENCIL_DESC *pDepthStencilDesc,
	/* [annotation] */
	__out_opt  ID3D11DepthStencilState **ppDepthStencilState)
{
	return mOrigDevice1->CreateDepthStencilState(pDepthStencilDesc, ppDepthStencilState);
}

STDMETHODIMP HackerDeviceDirectModeProxy::CreateSamplerState(THIS_
	/* [annotation] */
	__in  const D3D11_SAMPLER_DESC *pSamplerDesc,
	/* [annotation] */
	__out_opt  ID3D11SamplerState **ppSamplerState)
{
	return mOrigDevice1->CreateSamplerState(pSamplerDesc, ppSamplerState);
}

STDMETHODIMP HackerDeviceDirectModeProxy::CreateQuery(THIS_
	/* [annotation] */
	__in  const D3D11_QUERY_DESC *pQueryDesc,
	/* [annotation] */
	__out_opt  ID3D11Query **ppQuery)
{
	return mOrigDevice1->CreateQuery(pQueryDesc, ppQuery);
}

STDMETHODIMP HackerDeviceDirectModeProxy::CreatePredicate(THIS_
	/* [annotation] */
	__in  const D3D11_QUERY_DESC *pPredicateDesc,
	/* [annotation] */
	__out_opt  ID3D11Predicate **ppPredicate)
{
	return mOrigDevice1->CreatePredicate(pPredicateDesc, ppPredicate);
}

STDMETHODIMP HackerDeviceDirectModeProxy::CreateCounter(THIS_
	/* [annotation] */
	__in  const D3D11_COUNTER_DESC *pCounterDesc,
	/* [annotation] */
	__out_opt  ID3D11Counter **ppCounter)
{
	return mOrigDevice1->CreateCounter(pCounterDesc, ppCounter);
}

STDMETHODIMP HackerDeviceDirectModeProxy::OpenSharedResource(THIS_
	/* [annotation] */
	__in  HANDLE hResource,
	/* [annotation] */
	__in  REFIID ReturnedInterface,
	/* [annotation] */
	__out_opt  void **ppResource)
{
	return mOrigDevice1->OpenSharedResource(hResource, ReturnedInterface, ppResource);
}

STDMETHODIMP HackerDeviceDirectModeProxy::CheckFormatSupport(THIS_
	/* [annotation] */
	__in  DXGI_FORMAT Format,
	/* [annotation] */
	__out  UINT *pFormatSupport)
{
	return mOrigDevice1->CheckFormatSupport(Format, pFormatSupport);
}

STDMETHODIMP HackerDeviceDirectModeProxy::CheckMultisampleQualityLevels(THIS_
	/* [annotation] */
	__in  DXGI_FORMAT Format,
	/* [annotation] */
	__in  UINT SampleCount,
	/* [annotation] */
	__out  UINT *pNumQualityLevels)
{
	return mOrigDevice1->CheckMultisampleQualityLevels(Format, SampleCount, pNumQualityLevels);
}

STDMETHODIMP_(void) HackerDeviceDirectModeProxy::CheckCounterInfo(THIS_
	/* [annotation] */
	__out  D3D11_COUNTER_INFO *pCounterInfo)
{
	return mOrigDevice1->CheckCounterInfo(pCounterInfo);
}

STDMETHODIMP HackerDeviceDirectModeProxy::CheckCounter(THIS_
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
	return mOrigDevice1->CheckCounter(pDesc, pType, pActiveCounters, szName, pNameLength, szUnits,
		pUnitsLength, szDescription, pDescriptionLength);
}

STDMETHODIMP HackerDeviceDirectModeProxy::CheckFeatureSupport(THIS_
	D3D11_FEATURE Feature,
	/* [annotation] */
	__out_bcount(FeatureSupportDataSize)  void *pFeatureSupportData,
	UINT FeatureSupportDataSize)
{
	return mOrigDevice1->CheckFeatureSupport(Feature, pFeatureSupportData, FeatureSupportDataSize);
}

STDMETHODIMP HackerDeviceDirectModeProxy::GetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__inout  UINT *pDataSize,
	/* [annotation] */
	__out_bcount_opt(*pDataSize)  void *pData)
{
	return mOrigDevice1->GetPrivateData(guid, pDataSize, pData);
}

STDMETHODIMP HackerDeviceDirectModeProxy::SetPrivateData(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in  UINT DataSize,
	/* [annotation] */
	__in_bcount_opt(DataSize)  const void *pData)
{
	return mOrigDevice1->SetPrivateData(guid, DataSize, pData);
}

STDMETHODIMP HackerDeviceDirectModeProxy::SetPrivateDataInterface(THIS_
	/* [annotation] */
	__in  REFGUID guid,
	/* [annotation] */
	__in_opt  const IUnknown *pData)
{
	return mOrigDevice1->SetPrivateDataInterface(guid, pData);
}

// Doesn't seem like any games use this, but might be something we need to
// return only DX11.

STDMETHODIMP_(D3D_FEATURE_LEVEL) HackerDeviceDirectModeProxy::GetFeatureLevel(THIS)
{
	return mOrigDevice1->GetFeatureLevel();
}

STDMETHODIMP_(UINT) HackerDeviceDirectModeProxy::GetCreationFlags(THIS)
{
	return mOrigDevice1->GetCreationFlags();
}

STDMETHODIMP HackerDeviceDirectModeProxy::GetDeviceRemovedReason(THIS)
{
	return mOrigDevice1->GetDeviceRemovedReason();
}

STDMETHODIMP HackerDeviceDirectModeProxy::SetExceptionMode(THIS_
	UINT RaiseFlags)
{
	return mOrigDevice1->SetExceptionMode(RaiseFlags);
}

STDMETHODIMP_(UINT) HackerDeviceDirectModeProxy::GetExceptionMode(THIS)
{
	return mOrigDevice1->GetExceptionMode();
}
STDMETHODIMP HackerDeviceDirectModeProxy::CreateBuffer(THIS_
	/* [annotation] */
	__in  const D3D11_BUFFER_DESC *pDesc,
	/* [annotation] */
	__in_opt  const D3D11_SUBRESOURCE_DATA *pInitialData,
	/* [annotation] */
	__out_opt  ID3D11Buffer **ppBuffer)
{
	return CreateBuffer(pDesc, pInitialData, ppBuffer, SurfaceCreateMode::Auto);
}

STDMETHODIMP HackerDeviceDirectModeProxy::CreateTexture1D(THIS_
	/* [annotation] */
	__in  const D3D11_TEXTURE1D_DESC *pDesc,
	/* [annotation] */
	__in_xcount_opt(pDesc->MipLevels * pDesc->ArraySize)  const D3D11_SUBRESOURCE_DATA *pInitialData,
	/* [annotation] */
	__out_opt  ID3D11Texture1D **ppTexture1D)
{
	return CreateTexture1D(pDesc, pInitialData, ppTexture1D, SurfaceCreateMode::Auto);
}
STDMETHODIMP HackerDeviceDirectModeProxy::CreateTexture2D(THIS_
	/* [annotation] */
	__in  const D3D11_TEXTURE2D_DESC *pDesc,
	/* [annotation] */
	__in_xcount_opt(pDesc->MipLevels * pDesc->ArraySize)  const D3D11_SUBRESOURCE_DATA *pInitialData,
	/* [annotation] */
	__out_opt  ID3D11Texture2D **ppTexture2D)
{
	return CreateTexture2D(pDesc, pInitialData, ppTexture2D, SurfaceCreateMode::Auto);
}

STDMETHODIMP HackerDeviceDirectModeProxy::CreateTexture3D(THIS_
	/* [annotation] */
	__in  const D3D11_TEXTURE3D_DESC *pDesc,
	/* [annotation] */
	__in_xcount_opt(pDesc->MipLevels)  const D3D11_SUBRESOURCE_DATA *pInitialData,
	/* [annotation] */
	__out_opt  ID3D11Texture3D **ppTexture3D)
{
	return CreateTexture3D(pDesc, pInitialData, ppTexture3D, SurfaceCreateMode::Auto);
}

STDMETHODIMP HackerDeviceDirectModeProxy::CreateShaderResourceView(THIS_
	/* [annotation] */
	__in  ID3D11Resource *pResource,
	/* [annotation] */
	__in_opt  const D3D11_SHADER_RESOURCE_VIEW_DESC *pDesc,
	/* [annotation] */
	__out_opt  ID3D11ShaderResourceView **ppSRView)
{
	LogDebug("HackerDeviceDirectModeProxy::CreateShaderResourceView(%s@%p), with resource handle = %p, dimension = %i \n", type_name(this), this, pResource, pDesc ? pDesc->ViewDimension : -1);
	HRESULT hr = S_OK;
	ID3D11Resource *pOrigResource = pResource;
	HackerResource *pHackerRes = nullptr;
	hr = pResource->QueryInterface(IID_HackerResource, (void**)&pHackerRes);
	D3D11_SHADER_RESOURCE_VIEW_DESC new_desc;
	const D3D11_SHADER_RESOURCE_VIEW_DESC* pNewDesc = pDesc;
	D3D11_SHADER_RESOURCE_VIEW_DESC right_desc;
	ID3D11ShaderResourceView *pRightSRVView = nullptr;
	if (!FAILED(hr) && pHackerRes)
		pHackerRes->CreateShaderResourceView(&pNewDesc, &new_desc, &pOrigResource, &pRightSRVView, &right_desc);
	LogDebug("orig resource_handle = %p\n", pOrigResource);
	ID3D11ShaderResourceView* pSRVView = nullptr;
	hr = mOrigDevice1->CreateShaderResourceView(pOrigResource, pNewDesc, &pSRVView);
	if (FAILED(hr))
		LogDebug(" failed to create srv %i \n", hr);
	if (pSRVView)
	{
		*ppSRView = new HackerShaderResourceView(pSRVView, mHackerDevice, pHackerRes, pRightSRVView, &right_desc);
		LogDebug("HackerDeviceDirectModeProxy::CreateShaderResourceView = %p \n", *ppSRView);
	}
	return hr;
}
template <class ID3D11Shader, HRESULT(__stdcall ID3D11Device::* OrigCreateShader)(THIS_
	__in const void* pShaderBytecode,
	__in SIZE_T BytecodeLength,
	__in_opt ID3D11ClassLinkage* pClassLinkage,
	__out_opt ID3D11Shader** ppShader),
	HRESULT(HackerDeviceDirectModeProxy::* CreateHackerShader)(
		const void* pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage* pClassLinkage, ID3D11Shader** ppShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl)
>
HRESULT HackerDeviceDirectModeProxy::ProcessShader(
	__in  const void *pShaderBytecode,
	/* [annotation] */
	/* [annotation] */
	__in  SIZE_T BytecodeLength,
	/* [annotation] */
	__in_opt  ID3D11ClassLinkage *pClassLinkage,
	/* [annotation] */
	__out_opt  ID3D11Shader **ppShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, wchar_t* shaderType, bool hlsl)
{
	HRESULT hr;
	if (!ppShader || !pShaderBytecode) {
		// Let DX worry about the error code
		return (mOrigDevice1->*OrigCreateShader)(pShaderBytecode, BytecodeLength, pClassLinkage, ppShader);
	}
	hr = (this->*CreateHackerShader)(pShaderBytecode, BytecodeLength, pClassLinkage, ppShader, patch, fileName, pFileTime, hlsl);
	return hr;
}

STDMETHODIMP HackerDeviceDirectModeProxy::CreateVertexShader(THIS_
	/* [annotation] */
	__in  const void *pShaderBytecode,
	/* [annotation] */
	__in  SIZE_T BytecodeLength,
	/* [annotation] */
	__in_opt  ID3D11ClassLinkage *pClassLinkage,
	/* [annotation] */
	__out_opt  ID3D11VertexShader **ppVertexShader)
{
	return ProcessShader<ID3D11VertexShader, &ID3D11Device::CreateVertexShader, &HackerDeviceDirectModeProxy::CreateHackerVertexShader>(pShaderBytecode, BytecodeLength, pClassLinkage, ppVertexShader, true, nullptr, nullptr, L"vs", false);
}

STDMETHODIMP HackerDeviceDirectModeProxy::CreateGeometryShader(THIS_
	/* [annotation] */
	__in  const void *pShaderBytecode,
	/* [annotation] */
	__in  SIZE_T BytecodeLength,
	/* [annotation] */
	__in_opt  ID3D11ClassLinkage *pClassLinkage,
	/* [annotation] */
	__out_opt  ID3D11GeometryShader **ppGeometryShader)
{
	return ProcessShader<ID3D11GeometryShader, &ID3D11Device::CreateGeometryShader, &HackerDeviceDirectModeProxy::CreateHackerGeometryShader>(pShaderBytecode, BytecodeLength, pClassLinkage, ppGeometryShader, true, nullptr, nullptr, L"gs", false);
}

STDMETHODIMP HackerDeviceDirectModeProxy::CreateGeometryShaderWithStreamOutput(THIS_
	/* [annotation] */
	__in  const void *pShaderBytecode,
	/* [annotation] */
	__in  SIZE_T BytecodeLength,
	/* [annotation] */
	__in_ecount_opt(NumEntries)  const D3D11_SO_DECLARATION_ENTRY *pSODeclaration,
	/* [annotation] */
	__in_range(0, D3D11_SO_STREAM_COUNT * D3D11_SO_OUTPUT_COMPONENT_COUNT)  UINT NumEntries,
	/* [annotation] */
	__in_ecount_opt(NumStrides)  const UINT *pBufferStrides,
	/* [annotation] */
	__in_range(0, D3D11_SO_BUFFER_SLOT_COUNT)  UINT NumStrides,
	/* [annotation] */
	__in  UINT RasterizedStream,
	/* [annotation] */
	__in_opt  ID3D11ClassLinkage *pClassLinkage,
	/* [annotation] */
	__out_opt  ID3D11GeometryShader **ppGeometryShader)
{
	LogInfo("HackerDeviceDirectModeProxy::CreateGeometryShaderWithStreamOutput called.\n");

	HRESULT hr = E_FAIL;
	if (!ppGeometryShader || !pShaderBytecode) {
		// Let DX worry about the error code
		return mOrigDevice1->CreateGeometryShaderWithStreamOutput(pShaderBytecode, BytecodeLength, pSODeclaration, NumEntries, pBufferStrides, NumStrides, RasterizedStream, pClassLinkage, ppGeometryShader);
	}

	std::vector<UINT> boundResources;
	int vPosReg = -1;
	int maxReg = -1;
	bool containsRTArrayIndex = false;


	std::vector<std::pair<UINT, UAVAccess>> uavs;
	bool contains2DUAV = false;

	ShaderByteCode bytecodeOut;
	SIZE_T bytecodeSizeOut;

	DMShaderReflection(pShaderBytecode, BytecodeLength, &boundResources, &uavs, &contains2DUAV, G->StereoParamsReg, G->IniParamsReg, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &vPosReg, nullptr, &maxReg, &containsRTArrayIndex);
	if (PatchD3D11ShaderReplacementDirectMode(pShaderBytecode, BytecodeLength, G->StereoParamsReg, &bytecodeOut, &bytecodeSizeOut, L"gs", vPosReg >= 0 && !containsRTArrayIndex ? maxReg : -1, G->DMPerContextReg, vPosReg >= 0, -1, G->dm_max_transform, contains2DUAV, vPosReg, G->raster_transform_every_ret))
	{
		ID3D11GeometryShader* pRealShader = nullptr;
		LogDebug(" create geometry shader with stream output, size - %i \n", BytecodeLength);
		hr = mOrigDevice1->CreateGeometryShaderWithStreamOutput(bytecodeOut.data(), bytecodeSizeOut, pSODeclaration, NumEntries, pBufferStrides, NumStrides, RasterizedStream, pClassLinkage, &pRealShader);
		if (FAILED(hr)) {
			LogInfo("    error creating shader.\n");
			return hr;
		}
		*ppGeometryShader = new HackerGeometryShaderProxy(mHackerDevice, pRealShader, false, vPosReg, -1, maxReg, containsRTArrayIndex, &boundResources, &uavs, contains2DUAV);
	}
	return hr;
}

STDMETHODIMP HackerDeviceDirectModeProxy::CreatePixelShader(THIS_
	/* [annotation] */
	__in  const void *pShaderBytecode,
	/* [annotation] */
	__in  SIZE_T BytecodeLength,
	/* [annotation] */
	__in_opt  ID3D11ClassLinkage *pClassLinkage,
	/* [annotation] */
	__out_opt  ID3D11PixelShader **ppPixelShader)
{
	return ProcessShader<ID3D11PixelShader, &ID3D11Device::CreatePixelShader, &HackerDeviceDirectModeProxy::CreateHackerPixelShader>(pShaderBytecode, BytecodeLength, pClassLinkage, ppPixelShader, true, nullptr, nullptr, L"ps", false);
}

STDMETHODIMP HackerDeviceDirectModeProxy::CreateHullShader(THIS_
	/* [annotation] */
	__in  const void *pShaderBytecode,
	/* [annotation] */
	__in  SIZE_T BytecodeLength,
	/* [annotation] */
	__in_opt  ID3D11ClassLinkage *pClassLinkage,
	/* [annotation] */
	__out_opt  ID3D11HullShader **ppHullShader)
{
	return ProcessShader<ID3D11HullShader, &ID3D11Device::CreateHullShader, &HackerDeviceDirectModeProxy::CreateHackerHullShader>(pShaderBytecode, BytecodeLength, pClassLinkage, ppHullShader, true, nullptr, nullptr, L"hs", false);
}

STDMETHODIMP HackerDeviceDirectModeProxy::CreateDomainShader(THIS_
	/* [annotation] */
	__in  const void *pShaderBytecode,
	/* [annotation] */
	__in  SIZE_T BytecodeLength,
	/* [annotation] */
	__in_opt  ID3D11ClassLinkage *pClassLinkage,
	/* [annotation] */
	__out_opt  ID3D11DomainShader **ppDomainShader)
{
	return ProcessShader<ID3D11DomainShader, &ID3D11Device::CreateDomainShader, &HackerDeviceDirectModeProxy::CreateHackerDomainShader>(pShaderBytecode, BytecodeLength, pClassLinkage, ppDomainShader, true, nullptr, nullptr, L"ds", false);
}

STDMETHODIMP HackerDeviceDirectModeProxy::CreateComputeShader(THIS_
	/* [annotation] */
	__in  const void *pShaderBytecode,
	/* [annotation] */
	__in  SIZE_T BytecodeLength,
	/* [annotation] */
	__in_opt  ID3D11ClassLinkage *pClassLinkage,
	/* [annotation] */
	__out_opt  ID3D11ComputeShader **ppComputeShader)
{
	return ProcessShader<ID3D11ComputeShader, &ID3D11Device::CreateComputeShader, &HackerDeviceDirectModeProxy::CreateHackerComputeShader>(pShaderBytecode, BytecodeLength, pClassLinkage, ppComputeShader, true, nullptr, nullptr, L"cs", false);
}

STDMETHODIMP HackerDeviceDirectModeProxy::CreateRasterizerState(THIS_
	/* [annotation] */
	__in const D3D11_RASTERIZER_DESC* pRasterizerDesc,
	/* [annotation] */
	__out_opt  ID3D11RasterizerState** ppRasterizerState)
{
	HRESULT hr;
	D3D11_RASTERIZER_DESC origDesc;
	D3D11_RASTERIZER_DESC newDesc;
	const D3D11_RASTERIZER_DESC* pNewDesc = pRasterizerDesc;
	ID3D11RasterizerState* origRSState = nullptr;
	HackerRasterizerState* wrapper = nullptr;
	if (pRasterizerDesc) {
		LogDebug("HackerDeviceDirectModeProxy::CreateRasterizerState called with\n"
			"  FillMode = %d, CullMode = %d, DepthBias = %d, DepthBiasClamp = %f, SlopeScaledDepthBias = %f,\n"
			"  DepthClipEnable = %d, ScissorEnable = %d, MultisampleEnable = %d, AntialiasedLineEnable = %d\n",
			pRasterizerDesc->FillMode, pRasterizerDesc->CullMode, pRasterizerDesc->DepthBias, pRasterizerDesc->DepthBiasClamp,
			pRasterizerDesc->SlopeScaledDepthBias, pRasterizerDesc->DepthClipEnable, pRasterizerDesc->ScissorEnable,
			pRasterizerDesc->MultisampleEnable, pRasterizerDesc->AntialiasedLineEnable);
		origDesc = *pRasterizerDesc;
		newDesc = *pRasterizerDesc;
		if (G->dm_auto_scissor_rect || G->SCISSOR_DISABLE)
		{
			LogDebug("  disabling scissor mode.\n");
			newDesc.ScissorEnable = FALSE;
		}
		pNewDesc = &newDesc;
	}
	EnterCriticalSection(&mHackerDevice->mRasterStatesCS);
	hr = mOrigDevice1->CreateRasterizerState(pNewDesc, &origRSState);
	if (!FAILED(hr) && ppRasterizerState && origRSState)
	{
		if (!pRasterizerDesc)
			origRSState->GetDesc(&origDesc);
		auto it = mHackerDevice->mRasterStates.find(origRSState);
		if (it != mHackerDevice->mRasterStates.end())
			*ppRasterizerState = it->second;
		else {
			wrapper = new HackerRasterizerState(mHackerDevice, origRSState, &origDesc);
			mHackerDevice->mRasterStates[origRSState] = wrapper;
			*ppRasterizerState = wrapper;
		}
		LogDebug("  ppRasterizerState = %p\n", *ppRasterizerState);
	}
	LeaveCriticalSection(&mHackerDevice->mRasterStatesCS);
	LogDebug("  returns result = %x\n", hr);
	return hr;
}

// This method creates a Context, and we want to return a wrapped/hacker
// version as the result. The method signature requires an 
// ID3D11DeviceContext, but we return our HackerContext.

// A deferred context is for multithreading part of the drawing. 

STDMETHODIMP HackerDeviceDirectModeProxy::CreateDeferredContext(THIS_
	UINT ContextFlags,
	/* [annotation] */
	__out_opt  ID3D11DeviceContext **ppDeferredContext)
{
	return mOrigDevice1->CreateDeferredContext(ContextFlags, ppDeferredContext);
}

// A variant where we want to return a HackerContext instead of the
// real one.  Creating a new HackerContext is not correct here, because we 
// need to provide the one created originally with the device.

// This is a main way to get the context when you only have the device.
// There is only one immediate context per device, so if they are requesting
// it, we need to return them the HackerContext.
// 
// It is apparently possible for poorly written games to call this function
// with null as the ppImmediateContext. This not an optional parameter, and
// that call makes no sense, but apparently happens if they pass null to
// CreateDeviceAndSwapChain for ImmediateContext.  A bug in an older SDK.
// WatchDogs seems to do this. 
// 
// Also worth noting here is that by not calling through to GetImmediateContext
// we did not properly account for references.
// "The GetImmediateContext method increments the reference count of the immediate context by one. "
//
// Fairly common to see this called all the time, so switching to LogDebug for
// this as a way to trim down normal log.

STDMETHODIMP_(void) HackerDeviceDirectModeProxy::GetImmediateContext(THIS_
	/* [annotation] */
	__out  ID3D11DeviceContext **ppImmediateContext)
{
	mOrigDevice1->GetImmediateContext(ppImmediateContext);
}


// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
// HackerDeviceDirectModeProxy1 methods.  Requires Win7 Platform Update
//
// This object requires implementation of every single method in the object
// hierarchy ID3D11Device1->ID3D11Device->IUnknown
//
// Everything outside of the methods directly related to the ID3D11Device1 
// will call through to the HackerDeviceDirectModeProxy object using the local reference
// as composition, instead of inheritance.  We cannot use inheritance, because
// the vtable needs to remain exactly as defined by COM.


// Follow the lead for GetImmediateContext and return the wrapped version.

STDMETHODIMP_(void) HackerDeviceDirectModeProxy::GetImmediateContext1(
	/* [annotation] */
	_Out_  ID3D11DeviceContext1 **ppImmediateContext)
{
	mOrigDevice1->GetImmediateContext1(ppImmediateContext);
}


// Now used for platform_update games.  Dishonored2 uses this.
// Updated to follow the lead of CreateDeferredContext.

STDMETHODIMP HackerDeviceDirectModeProxy::CreateDeferredContext1(
	UINT ContextFlags,
	/* [annotation] */
	_Out_opt_  ID3D11DeviceContext1 **ppDeferredContext)
{
	return mOrigDevice1->CreateDeferredContext1(ContextFlags, ppDeferredContext);
}

STDMETHODIMP HackerDeviceDirectModeProxy::CreateBlendState1(
	/* [annotation] */
	_In_  const D3D11_BLEND_DESC1 *pBlendStateDesc,
	/* [annotation] */
	_Out_opt_  ID3D11BlendState1 **ppBlendState)
{
	return mOrigDevice1->CreateBlendState1(pBlendStateDesc, ppBlendState);
}

STDMETHODIMP HackerDeviceDirectModeProxy::CreateRasterizerState1(
	/* [annotation] */
	_In_  const D3D11_RASTERIZER_DESC1* pRasterizerDesc,
	/* [annotation] */
	_Out_opt_  ID3D11RasterizerState1** ppRasterizerState)
{
	HRESULT hr;
	D3D11_RASTERIZER_DESC1 origDesc;
	D3D11_RASTERIZER_DESC1 newDesc;
	const D3D11_RASTERIZER_DESC1* pNewDesc = pRasterizerDesc;
	ID3D11RasterizerState1* origRSState = nullptr;
	HackerRasterizerState* wrapper = nullptr;
	if (pRasterizerDesc) {
		LogDebug("HackerDeviceDirectModeProxy::CreateRasterizerState1 called with\n"
			"  FillMode = %d, CullMode = %d, DepthBias = %d, DepthBiasClamp = %f, SlopeScaledDepthBias = %f,\n"
			"  DepthClipEnable = %d, ScissorEnable = %d, MultisampleEnable = %d, AntialiasedLineEnable = %d\n",
			pRasterizerDesc->FillMode, pRasterizerDesc->CullMode, pRasterizerDesc->DepthBias, pRasterizerDesc->DepthBiasClamp,
			pRasterizerDesc->SlopeScaledDepthBias, pRasterizerDesc->DepthClipEnable, pRasterizerDesc->ScissorEnable,
			pRasterizerDesc->MultisampleEnable, pRasterizerDesc->AntialiasedLineEnable);
		origDesc = *pRasterizerDesc;
		newDesc = *pRasterizerDesc;
		if (G->dm_auto_scissor_rect || G->SCISSOR_DISABLE)
		{
			LogDebug("  disabling scissor mode.\n");
			newDesc.ScissorEnable = FALSE;
		}
		pNewDesc = &newDesc;
	}
	EnterCriticalSection(&mHackerDevice->mRasterStatesCS1);
	hr = mOrigDevice1->CreateRasterizerState1(pNewDesc, &origRSState);
	if (!FAILED(hr) && ppRasterizerState && origRSState)
	{
		if (!pRasterizerDesc)
			origRSState->GetDesc1(&origDesc);
		auto it = mHackerDevice->mRasterStates1.find(origRSState);
		if (it != mHackerDevice->mRasterStates1.end())
			*ppRasterizerState = it->second;
		else {
			wrapper = new HackerRasterizerState(mHackerDevice, origRSState, &origDesc);
			mHackerDevice->mRasterStates1[origRSState] = wrapper;
			*ppRasterizerState = wrapper;
		}
		LogDebug("  ppRasterizerState = %p\n", *ppRasterizerState);
	}
	LeaveCriticalSection(&mHackerDevice->mRasterStatesCS1);
	LogDebug("  returns result = %x\n", hr);
	return hr;
}

STDMETHODIMP HackerDeviceDirectModeProxy::CreateDeviceContextState(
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
	return mOrigDevice1->CreateDeviceContextState(Flags, pFeatureLevels, FeatureLevels, SDKVersion, EmulatedInterface, pChosenFeatureLevel, ppContextState);
}

STDMETHODIMP HackerDeviceDirectModeProxy::OpenSharedResource1(
	/* [annotation] */
	_In_  HANDLE hResource,
	/* [annotation] */
	_In_  REFIID returnedInterface,
	/* [annotation] */
	_Out_  void **ppResource)
{
	return mOrigDevice1->OpenSharedResource1(hResource, returnedInterface, ppResource);
}

STDMETHODIMP HackerDeviceDirectModeProxy::OpenSharedResourceByName(
	/* [annotation] */
	_In_  LPCWSTR lpName,
	/* [annotation] */
	_In_  DWORD dwDesiredAccess,
	/* [annotation] */
	_In_  REFIID returnedInterface,
	/* [annotation] */
	_Out_  void **ppResource)
{
	return mOrigDevice1->OpenSharedResourceByName(lpName, dwDesiredAccess, returnedInterface, ppResource);
}

STDMETHODIMP HackerDeviceDirectModeProxy::CreateBuffer(const D3D11_BUFFER_DESC* pDesc, const D3D11_SUBRESOURCE_DATA* pInitialData, ID3D11Buffer** ppBuffer, SurfaceCreateMode createMode)
{
	ID3D11Buffer* pBuffer = NULL;
	HRESULT hr = mOrigDevice1->CreateBuffer(pDesc, pInitialData, &pBuffer);
	if (hr == S_OK && ppBuffer && pBuffer)
	{
		hook_resource(pBuffer);
		if (!(pDesc->BindFlags & D3D11_BIND_CONSTANT_BUFFER) && (G->gEnableStereoSOBuffers == 1 || !(pDesc->BindFlags & D3D11_BIND_STREAM_OUTPUT)) && (G->gEnableStereoVertexBuffers == 1 || !(pDesc->BindFlags & D3D11_BIND_VERTEX_BUFFER)) && (G->gEnableStereoIndexBuffers == 1 || !(pDesc->BindFlags & D3D11_BIND_INDEX_BUFFER)))
		{
			if (createMode == SurfaceCreateMode::Stereo) {
				ID3D11Buffer* pRightBuffer = nullptr;
				D3D11_BUFFER_DESC rightDesc = *pDesc;
				rightDesc.CPUAccessFlags = 0;
				rightDesc.Usage = D3D11_USAGE_DEFAULT;
				HRESULT hrRight = mOrigDevice1->CreateBuffer(&rightDesc, pInitialData, &pRightBuffer);
				if (FAILED(hrRight))
					LogDebug("Failed to create right buffer - %i \n", hrRight);
				*ppBuffer = new HackerBuffer(pBuffer, mHackerDevice, pDesc, pRightBuffer);
			}
			else if (createMode != SurfaceCreateMode::Mono)
				*ppBuffer = new HackerBuffer(pBuffer, mHackerDevice, pDesc, nullptr);
			else
				*ppBuffer = pBuffer;
		}
		else
			*ppBuffer = pBuffer;
	}
	return hr;
}

STDMETHODIMP HackerDeviceDirectModeProxy::CreateTexture1D(THIS_
	/* [annotation] */
	__in  const D3D11_TEXTURE1D_DESC* pDesc,
	/* [annotation] */
	__in_xcount_opt(pDesc->MipLevels* pDesc->ArraySize)  const D3D11_SUBRESOURCE_DATA* pInitialData,
	/* [annotation] */
	__out_opt  ID3D11Texture1D** ppTexture1D, SurfaceCreateMode createMode)
{
	ID3D11Texture1D* pTexture1D = NULL;
	HRESULT hr = mOrigDevice1->CreateTexture1D(pDesc, pInitialData, &pTexture1D);
	if (hr == S_OK && ppTexture1D && pTexture1D)
	{
		hook_resource(pTexture1D);
		if (createMode == SurfaceCreateMode::Stereo) {
			ID3D11Texture1D* pRightTex = nullptr;
			D3D11_TEXTURE1D_DESC rightDesc = *pDesc;
			rightDesc.CPUAccessFlags = 0;
			rightDesc.Usage = D3D11_USAGE_DEFAULT;
			HRESULT hrRight = mOrigDevice1->CreateTexture1D(&rightDesc, pInitialData, &pRightTex);
			if (FAILED(hrRight))
				LogDebug("Failed to create right texture1D - %i \n", hrRight);
			*ppTexture1D = new HackerTexture1D(pTexture1D, mHackerDevice, pDesc, pRightTex);
		}
		else if (createMode != SurfaceCreateMode::Mono)
			*ppTexture1D = new HackerTexture1D(pTexture1D, mHackerDevice, pDesc, nullptr);
		else
			*ppTexture1D = pTexture1D;

	}
	return hr;
}
STDMETHODIMP HackerDeviceDirectModeProxy::CreateTexture3D(THIS_
	/* [annotation] */
	__in  const D3D11_TEXTURE3D_DESC* pDesc,
	/* [annotation] */
	__in_xcount_opt(pDesc->MipLevels)  const D3D11_SUBRESOURCE_DATA* pInitialData,
	/* [annotation] */
	__out_opt  ID3D11Texture3D** ppTexture3D, SurfaceCreateMode createMode)
{
	ID3D11Texture3D* pTexture3D = NULL;
	const D3D11_TEXTURE3D_DESC* pNewDesc = pDesc;
	bool _rendertarget = false;
	bool _stereo = false;
	D3D11_TEXTURE3D_DESC dm_desc;
	ID3D11Texture3D* right_tex = nullptr;
	HRESULT hr;
	if (((pNewDesc->BindFlags & D3D11_BIND_RENDER_TARGET) || (pNewDesc->BindFlags & D3D11_BIND_DEPTH_STENCIL) || (pNewDesc->BindFlags & D3D11_BIND_UNORDERED_ACCESS)))
		_rendertarget = true;
	if ((G->dm_texture3d_creation_heuristics && _rendertarget) || createMode == SurfaceCreateMode::Stereo)
	{
		dm_desc = *pNewDesc;
		if (createMode == SurfaceCreateMode::Stereo)
			_stereo = true;
		else if (createMode == SurfaceCreateMode::Mono)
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
				LogDebug("failed to reate right_tex - %i \n", hr);;
		}
		pNewDesc = &dm_desc;
	}

	LogDebug("  is_stereo = %i \n", _stereo);
	hr = mOrigDevice1->CreateTexture3D(pNewDesc, pInitialData, &pTexture3D);
	// Register texture.
	if (hr == S_OK && ppTexture3D)
	{
		hook_resource(pTexture3D);
		//if (createMode == NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO) {
		//	ID3D11Texture3D* pRightTex = nullptr;
		//	HRESULT hrRight = mOrigDevice1->CreateTexture3D(pDesc, pInitialData, &pRightTex);
		//	if (FAILED(hrRight))
		//		LogDebug("Failed to create right texture3D - %i \n", hrRight);
		//	*ppTexture3D = new HackerTexture3D(pTexture3D, mHackerDevice, pDesc, pRightTex);
		//}
		//else 
		if (createMode != SurfaceCreateMode::Mono) {
			HackerTexture3D *pWrappedTex = new HackerTexture3D(pTexture3D, mHackerDevice, pDesc, right_tex);
			if (G->dm_texture3d_creation_heuristics && !_stereo && _rendertarget && possibly_stereo_resource(pNewDesc->Width, pNewDesc->Height))
			{
				EnterCriticalSectionPretty(&mHackerDevice->mCSPossiblyStereoResources);
				mHackerDevice->mPossiblyStereoResources.emplace_back(pWrappedTex);
				pWrappedTex->m_possibly_stereo = true;
				LeaveCriticalSection(&mHackerDevice->mCSPossiblyStereoResources);
				*ppTexture3D = pWrappedTex;
			}
		}
		else
			*ppTexture3D = pTexture3D;
	}
	return hr;
}
STDMETHODIMP HackerDeviceDirectModeProxy::CreateTexture2D(THIS_
	/* [annotation] */
	__in  const D3D11_TEXTURE2D_DESC* pDesc,
	/* [annotation] */
	__in_xcount_opt(pDesc->MipLevels* pDesc->ArraySize)  const D3D11_SUBRESOURCE_DATA* pInitialData,
	/* [annotation] */
	__out_opt  ID3D11Texture2D** ppTexture2D, SurfaceCreateMode createMode)
{
	const D3D11_TEXTURE2D_DESC* pNewDesc = pDesc;
	ID3D11Texture2D* pTexture2D = NULL;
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
		createMode = SurfaceCreateMode::Mono;
	}
	if (((pNewDesc->BindFlags & D3D11_BIND_RENDER_TARGET) || (pNewDesc->BindFlags & D3D11_BIND_DEPTH_STENCIL) || (pNewDesc->BindFlags & D3D11_BIND_UNORDERED_ACCESS)))
		_rendertarget = true;
	if (!_video && (_rendertarget || createMode == SurfaceCreateMode::Stereo))
	{
		dm_desc = *pNewDesc;
		if (createMode == SurfaceCreateMode::Stereo)
			_stereo = true;
		else if (createMode == SurfaceCreateMode::Mono)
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
				hr = mOrigDevice1->CreateTexture2D(&rightDesc, pInitialData, &right_tex);
				if (FAILED(hr))
					LogDebug("failed to reate right_tex - %i \n", hr);
				else
					mHackerDevice->migotoResourceCount++;
			}
		}
		pNewDesc = &dm_desc;
	}

	LogDebug("  pNewDesc array_size = %i stereo mode = %i \n", pNewDesc->ArraySize, _rt_stereo_mode);
	// Actual creation:
	hr = mOrigDevice1->CreateTexture2D(pNewDesc, pNewInitialData, &pTexture2D);
	// Register texture. Every one seen.
	if (hr == S_OK && ppTexture2D)
	{
		hook_resource(pTexture2D);
		if (createMode != SurfaceCreateMode::Mono || _rt_stereo_mode == RenderTargetStereoMode::Array)// || (pDesc->ArraySize == 1 && pNewDesc->BindFlags & D3D11_BIND_UNORDERED_ACCESS))
		{
			HackerTexture2D* pWrappedTexture = new HackerTexture2D(pTexture2D, mHackerDevice, pDesc, pNewDesc, _rt_stereo_mode, _stereo, right_tex, createMode != SurfaceCreateMode::Mono, false, false);
			*ppTexture2D = pWrappedTexture;
			if (_rendertarget && !_stereo && createMode != SurfaceCreateMode::Mono && possibly_stereo_resource(pNewDesc->Width, pNewDesc->Height)) {
				EnterCriticalSectionPretty(&mHackerDevice->mCSPossiblyStereoResources);
				mHackerDevice->mPossiblyStereoResources.emplace_back(pWrappedTexture);
				pWrappedTexture->m_possibly_stereo = true;
				LeaveCriticalSection(&mHackerDevice->mCSPossiblyStereoResources);
			}
		}
		else
			*ppTexture2D = pTexture2D;
	}
	else
		LogDebug("  failed to create texture, result = %x \n", hr);

	return hr;
}

HRESULT __stdcall HackerDeviceDirectModeProxy::CreateVertexShader(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11VertexShader** ppVertexShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl)
{
	return ProcessShader<ID3D11VertexShader, &ID3D11Device::CreateVertexShader, &HackerDeviceDirectModeProxy::CreateHackerVertexShader>(pShaderBytecode, BytecodeLength, pClassLinkage, ppVertexShader, patch, fileName, pFileTime, L"vs", hlsl);
}

HRESULT __stdcall HackerDeviceDirectModeProxy::CreateGeometryShader(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11GeometryShader** ppGeometryShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl)
{
	return ProcessShader<ID3D11GeometryShader, &ID3D11Device::CreateGeometryShader, &HackerDeviceDirectModeProxy::CreateHackerGeometryShader>(pShaderBytecode, BytecodeLength, pClassLinkage, ppGeometryShader, patch, fileName, pFileTime, L"gs", hlsl);
}

HRESULT __stdcall HackerDeviceDirectModeProxy::CreatePixelShader(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11PixelShader** ppPixelShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl)
{
	return ProcessShader<ID3D11PixelShader, &ID3D11Device::CreatePixelShader, &HackerDeviceDirectModeProxy::CreateHackerPixelShader>(pShaderBytecode, BytecodeLength, pClassLinkage, ppPixelShader, patch, fileName, pFileTime, L"ps", hlsl);
}

HRESULT __stdcall HackerDeviceDirectModeProxy::CreateHullShader(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11HullShader** ppHullShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl)
{
	return ProcessShader<ID3D11HullShader, &ID3D11Device::CreateHullShader, &HackerDeviceDirectModeProxy::CreateHackerHullShader>(pShaderBytecode, BytecodeLength, pClassLinkage, ppHullShader, patch, fileName, pFileTime, L"hs", hlsl);
}

HRESULT __stdcall HackerDeviceDirectModeProxy::CreateDomainShader(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11DomainShader** ppDomainShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl)
{
	return ProcessShader<ID3D11DomainShader, &ID3D11Device::CreateDomainShader, &HackerDeviceDirectModeProxy::CreateHackerDomainShader>(pShaderBytecode, BytecodeLength, pClassLinkage, ppDomainShader, patch, fileName, pFileTime, L"ds", hlsl);
}

HRESULT __stdcall HackerDeviceDirectModeProxy::CreateComputeShader(const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11ComputeShader** ppComputeShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl)
{
	return ProcessShader<ID3D11ComputeShader, &ID3D11Device::CreateComputeShader, &HackerDeviceDirectModeProxy::CreateHackerComputeShader>(pShaderBytecode, BytecodeLength, pClassLinkage, ppComputeShader, patch, fileName, pFileTime, L"cs", hlsl);

}
