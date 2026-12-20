#pragma once

#include <Windows.h>
#include <d3d11.h>
#include <d3d11shadertracing.h>
#include <d3dcompiler.h>

#ifdef __cplusplus
extern "C" {	// To avoid name mangling of exports to override
#endif

	// -----------------------------------------------------------------------------
	// DXGI.dll 
	// -----------------------------------------------------------------------------

	// --- Legacy D3DKMT & Compatibility Exports ---
	HRESULT WINAPI D3DKMTCloseAdapter();
	HRESULT WINAPI D3DKMTDestroyAllocation();
	HRESULT WINAPI D3DKMTDestroyContext();
	HRESULT WINAPI D3DKMTDestroyDevice();
	HRESULT WINAPI D3DKMTDestroySynchronizationObject();
	HRESULT WINAPI D3DKMTSetDisplayPrivateDriverFormat();
	HRESULT WINAPI D3DKMTSignalSynchronizationObject();
	HRESULT WINAPI D3DKMTUnlock();
	HRESULT WINAPI D3DKMTWaitForSynchronizationObject();
	HRESULT WINAPI D3DKMTCreateAllocation();
	HRESULT WINAPI D3DKMTCreateContext();
	HRESULT WINAPI D3DKMTCreateDevice();
	HRESULT WINAPI D3DKMTCreateSynchronizationObject();
	HRESULT WINAPI D3DKMTEscape();
	HRESULT WINAPI D3DKMTGetContextSchedulingPriority();
	HRESULT WINAPI D3DKMTGetDisplayModeList();
	HRESULT WINAPI D3DKMTGetMultisampleMethodList();
	HRESULT WINAPI D3DKMTGetRuntimeData();
	HRESULT WINAPI D3DKMTGetSharedPrimaryHandle();
	HRESULT WINAPI D3DKMTLock();
	HRESULT WINAPI D3DKMTPresent();
	HRESULT WINAPI D3DKMTQueryAllocationResidency();
	HRESULT WINAPI D3DKMTRender();
	HRESULT WINAPI D3DKMTSetAllocationPriority();
	HRESULT WINAPI D3DKMTSetContextSchedulingPriority();
	HRESULT WINAPI D3DKMTSetDisplayMode();
	HRESULT WINAPI D3DKMTSetGammaRamp();
	HRESULT WINAPI D3DKMTSetVidPnSourceOwner();
	HRESULT WINAPI D3DKMTWaitForVerticalBlankEvent();
	HRESULT WINAPI D3DKMTQueryAdapterInfo(struct _D3DKMT_QUERYADAPTERINFO* info);
	HRESULT WINAPI OpenAdapter10(struct D3D10DDIARG_OPENADAPTER* adapter);
	HRESULT WINAPI OpenAdapter10_2(struct D3D10DDIARG_OPENADAPTER* adapter);
	int WINAPI D3DKMTGetDeviceState(int a);
	int WINAPI D3DKMTOpenAdapterFromHdc(int a);
	int WINAPI D3DKMTOpenResource(int a);
	int WINAPI D3DKMTQueryResourceInfo(int a);

	// --- Core DXGI Exports ---
	HRESULT WINAPI CreateDXGIFactory(REFIID riid, void** ppFactory);
	HRESULT WINAPI CreateDXGIFactory1(REFIID riid, void** ppFactory);
	HRESULT WINAPI CreateDXGIFactory2(UINT Flags, REFIID riid, void** ppFactory);
	void WINAPI DXGIDumpJournal(void(__stdcall* function)(const char*));
	HRESULT WINAPI DXGID3D10CreateDevice(HMODULE d3d10core, struct IDXGIFactory* factory, struct IDXGIAdapter* adapter, UINT flags, void* unknown0, void** device);
	HRESULT WINAPI DXGID3D10CreateLayeredDevice(int a, int b, int c, int d, int e);
	HRESULT WINAPI DXGID3D10GetLayeredDeviceSize(const void* pLayers, UINT NumLayers);
	HRESULT WINAPI DXGID3D10RegisterLayers(const struct dxgi_device_layer* layers, UINT layer_count);
	HRESULT WINAPI DXGIReportAdapterConfiguration(int a);

	// --- Modern Windows 10 & Windows 11 Exports ---
	HRESULT WINAPI ApplyCompatResolutionQuirking(UINT* p1, UINT* p2);
	HRESULT WINAPI CompatString(const char* p1, DWORD* p2, char* p3, bool p4);
	HRESULT WINAPI CompatValue(const char* p1, UINT64* p2);
	HRESULT WINAPI DXGID3D10ETWRundown();
	HRESULT WINAPI DXGIGetDebugInterface1(UINT Flags, REFIID riid, void** pDebug);
	HRESULT WINAPI DXGIRevertToSxS();
	HRESULT WINAPI PIXBeginCapture(UINT p1, void* p2);
	HRESULT WINAPI PIXEndCapture();
	HRESULT WINAPI PIXGetCaptureState();
	HRESULT WINAPI SetAppCompatStringPointer(SIZE_T p1, const char* p2);
	HRESULT WINAPI UpdateHMDEmulationStatus(bool p1);
	HRESULT WINAPI DXGIDeclareAdapterRemovalSupport();
	HRESULT WINAPI DXGIDisableVBlankVirtualization();

	// -----------------------------------------------------------------------------
	// d3dcompiler_*.dll (35 unique exports across _33.._47, grouped by first version)
	// -----------------------------------------------------------------------------

	// D3DCompiler_33 - _37 (verified: 10 total exports; first 6 removed in _40,
	// last 4 carried forward into _40.._47)
	HRESULT WINAPI D3DCompileFromMemory(LPCVOID pSrcData, SIZE_T SrcDataSize, LPCSTR pSourceName, CONST D3D_SHADER_MACRO* pDefines, ID3DInclude* pInclude, LPCSTR pEntrypoint, LPCSTR pTarget, UINT Flags1, UINT Flags2, ID3DBlob** ppCode, ID3DBlob** ppErrorMsgs);
	HRESULT WINAPI D3DDisassembleCode(LPCVOID pSrcData, SIZE_T SrcDataSize, UINT Flags, struct SOutputContext* context, ID3DBlob** ppDisassembly);
	HRESULT WINAPI D3DDisassembleEffect(interface ID3D10Effect* pEffect, UINT Flags, ID3DBlob** ppDisassembly);
	HRESULT WINAPI D3DGetCodeDebugInfo(LPCVOID pSrcData, SIZE_T SrcDataSize, ID3DBlob** ppDebugInfo);
	HRESULT WINAPI D3DPreprocessFromMemory(LPCVOID pSrcData, SIZE_T SrcDataSize, LPCSTR pSourceName, CONST D3D_SHADER_MACRO* pDefines, ID3DInclude* pInclude, ID3DBlob** ppCodeText, ID3DBlob** ppErrorMsgs);
	HRESULT WINAPI D3DReflectCode(GUID* interfaceId, INT unknown, LPCVOID pSrcData, SIZE_T SrcDataSize);
	HRESULT WINAPI D3DGetInputAndOutputSignatureBlob(LPCVOID pSrcData, SIZE_T SrcDataSize, ID3DBlob** ppSignatureBlob);
	HRESULT WINAPI D3DGetInputSignatureBlob(LPCVOID pSrcData, SIZE_T SrcDataSize, ID3DBlob** ppSignatureBlob);
	HRESULT WINAPI D3DGetOutputSignatureBlob(LPCVOID pSrcData, SIZE_T SrcDataSize, ID3DBlob** ppSignatureBlob);
	void WINAPI DebugSetMute(void);

	// D3DCompiler_38 - _39 (verified: 11 total exports; adds 1 over _37, carried forward)
	HRESULT WINAPI D3DReturnFailure1(int a, int b, int c);

	// D3DCompiler_40 (verified: 12 total exports; drops the 6 legacy _39 functions,
	// keeps the 5 shared functions above, adds 7 new)
	HRESULT WINAPI D3DCompile(LPCVOID pSrcData, SIZE_T SrcDataSize, LPCSTR pSourceName, CONST D3D_SHADER_MACRO* pDefines, ID3DInclude* pInclude, LPCSTR pEntrypoint, LPCSTR pTarget, UINT Flags1, UINT Flags2, ID3DBlob** ppCode, ID3DBlob** ppErrorMsgs);
	HRESULT WINAPI D3DDisassemble(LPCVOID pSrcData, SIZE_T SrcDataSize, UINT Flags, LPCSTR szComments, ID3DBlob** ppDisassembly);
	HRESULT WINAPI D3DDisassemble10Effect(interface ID3D10Effect* pEffect, UINT Flags, ID3DBlob** ppDisassembly);
	HRESULT WINAPI D3DGetDebugInfo(LPCVOID pSrcData, SIZE_T SrcDataSize, ID3DBlob** ppDebugInfo);
	HRESULT WINAPI D3DPreprocess(LPCVOID pSrcData, SIZE_T SrcDataSize, LPCSTR pSourceName, CONST D3D_SHADER_MACRO* pDefines, ID3DInclude* pInclude, ID3DBlob** ppCodeText, ID3DBlob** ppErrorMsgs);
	HRESULT WINAPI D3DReflect(LPCVOID pSrcData, SIZE_T SrcDataSize, REFIID pInterface, void** ppReflector);
	HRESULT WINAPI D3DStripShader(LPCVOID pShaderBytecode, SIZE_T BytecodeLength, UINT uStripFlags, ID3DBlob** ppStrippedBlob);

	// D3DCompiler_41 - _42 (verified: 13 total exports; adds 1 over _40, _42 identical to _41)
	HRESULT WINAPI D3DAssemble(LPCVOID data, SIZE_T datasize, LPCSTR filename, const D3D_SHADER_MACRO* defines, ID3DInclude* include, UINT flags, ID3DBlob** shader, ID3DBlob** error_messages);

	// D3DCompiler_43 (verified: 17 total exports; adds 4 over _42) - DirectX SDK (June 2010)
	HRESULT WINAPI D3DCompressShaders(UINT uNumShaders, D3D_SHADER_DATA* pShaderData, UINT uFlags, ID3DBlob** ppCompressedData);
	HRESULT WINAPI D3DCreateBlob(SIZE_T Size, ID3DBlob** ppBlob);
	HRESULT WINAPI D3DDecompressShaders(LPCVOID pSrcData, SIZE_T SrcDataSize, UINT uNumShaders, UINT uStartIndex, UINT* pIndices, UINT uFlags, ID3DBlob** ppShaders, UINT* pTotalShaders);
	HRESULT WINAPI D3DGetBlobPart(LPCVOID pSrcData, SIZE_T SrcDataSize, D3D_BLOB_PART Part, UINT Flags, ID3DBlob** ppPart);

	// D3DCompiler_44 and _45 were internal versions, not shipped.

	// D3DCompiler_46 (verified: 25 total exports; adds 8 over _43) - Windows 8.0 SDK
	HRESULT WINAPI D3DCompile2(LPCVOID pSrcData, SIZE_T SrcDataSize, LPCSTR pSourceName, CONST D3D_SHADER_MACRO* pDefines, ID3DInclude* pInclude, LPCSTR pEntrypoint, LPCSTR pTarget, UINT Flags1, UINT Flags2, UINT SecondaryDataFlags, LPCVOID pSecondaryData, SIZE_T SecondaryDataSize, ID3DBlob** ppCode, ID3DBlob** ppErrorMsgs);
	HRESULT WINAPI D3DCompileFromFile(LPCWSTR pFileName, CONST D3D_SHADER_MACRO* pDefines, ID3DInclude* pInclude, LPCSTR pEntrypoint, LPCSTR pTarget, UINT Flags1, UINT Flags2, ID3DBlob** ppCode, ID3DBlob** ppErrorMsgs);
	HRESULT WINAPI D3DDisassemble11Trace(LPCVOID pSrcData, SIZE_T SrcDataSize, ID3D11ShaderTrace* pTrace, UINT StartStep, UINT NumSteps, UINT Flags, ID3DBlob** ppDisassembly);
	HRESULT WINAPI D3DDisassembleRegion(LPCVOID pSrcData, SIZE_T SrcDataSize, UINT Flags, LPCSTR szComments, SIZE_T StartByteOffset, SIZE_T NumInsts, SIZE_T* pFinishByteOffset, ID3DBlob** ppDisassembly);
	HRESULT WINAPI D3DGetTraceInstructionOffsets(LPCVOID pSrcData, SIZE_T SrcDataSize, UINT Flags, SIZE_T StartInstIndex, SIZE_T NumInsts, SIZE_T* pOffsets, SIZE_T* pTotalInsts);
	HRESULT WINAPI D3DReadFileToBlob(LPCWSTR pFileName, ID3DBlob** ppContents);
	HRESULT WINAPI D3DSetBlobPart(LPCVOID pSrcData, SIZE_T SrcDataSize, D3D_BLOB_PART Part, UINT Flags, LPCVOID pPart, SIZE_T PartSize, ID3DBlob** ppNewShader);
	HRESULT WINAPI D3DWriteBlobToFile(ID3DBlob* pBlob, LPCWSTR pFileName, BOOL bOverwrite);

	// D3DCompiler_47 (verified: 29 total exports; adds 4 over _46) - Windows 8.1+ SDK
	HRESULT WINAPI D3DCreateFunctionLinkingGraph(UINT uFlags, interface ID3D11FunctionLinkingGraph** ppFunctionLinkingGraph);
	HRESULT WINAPI D3DCreateLinker(interface ID3D11Linker** ppLinker);
	HRESULT WINAPI D3DLoadModule(LPCVOID pSrcData, SIZE_T cbSrcDataSize, interface ID3D11Module** ppModule);
	HRESULT WINAPI D3DReflectLibrary(LPCVOID pSrcData, SIZE_T SrcDataSize, REFIID riid, LPVOID* ppReflector);

#ifdef __cplusplus
}
#endif
