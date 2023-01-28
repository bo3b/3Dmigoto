#pragma once

#include <unordered_map>
#include <unordered_set>
#include <d3d11_1.h>
#include <d3d9.h>
#include <INITGUID.h>

#include <set>
#include <array>

#include "nvstereo.h"
//#include "HackerContext.h"
//#include "HackerDXGI.h"
#include "DirectModeShaderPatch.h"
#include "ShutterGlasses.h"
#include <SurfaceQueue.h>
#include <atomic>
#include "ShaderRegex.h"
//#include "nvapi.h"
//#include <thread>
// {83FFD841-A5C9-46F4-8109-BC259558FEF4}
// Forward declaration to allow circular reference between HackerContext and HackerDeviceDirectModeProxy. 
// We need this to allow each to reference the other as needed.
class HackerDeviceDirectMode;
class HackerContextDirectMode;
class HackerSwapChainDirectMode;
class HackerDepthStencilView;
//class HackerShaderResourceView;
class HackerVertexShader;
class HackerShader;
class HackerHullShader;
class HackerVertexShader;
class HackerPixelShader;
class HackerGeometryShader;
class HackerDomainShader;
class HackerComputeShader;
class HackerTexture2D;
class HackerResource;
struct ShaderOverride;

enum SurfaceCreateMode;
class HackerDeviceDirectModeProxy : public ID3D11Device1
{
private:
	//ID3D11Device1 *mRealOrigDevice1;
	//ID3D11DeviceContext1 *mOrigContext1;
	//IUnknown *mUnknown;

	//HackerContext *mHackerContext;
	//HackerSwapChain *mHackerSwapChain;

	template <class ID3D11Shader, HRESULT(__stdcall ID3D11Device::* OrigCreateShader)(THIS_
		__in const void* pShaderBytecode,
		__in SIZE_T BytecodeLength,
		__in_opt ID3D11ClassLinkage* pClassLinkage,
		__out_opt ID3D11Shader** ppShader),
		HRESULT(HackerDeviceDirectModeProxy::*CreateHackerShader)(
			const void* pShaderBytecode, SIZE_T BytecodeLength,
				ID3D11ClassLinkage* pClassLinkage, ID3D11Shader** ppShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl)
		>
	HRESULT ProcessShader(const void *pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ID3D11Shader**ppShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, wchar_t* shaderType, bool hlsl);
	
	HRESULT CreateHackerVertexShader(const void *pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ID3D11VertexShader **ppShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl);
	HRESULT CreateHackerPixelShader(const void* pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage* pClassLinkage, ID3D11PixelShader** ppShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl);
	HRESULT CreateHackerDomainShader(const void* pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage* pClassLinkage, ID3D11DomainShader** ppShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl);
	HRESULT CreateHackerHullShader(const void* pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage* pClassLinkage, ID3D11HullShader** ppShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl);
	HRESULT CreateHackerGeometryShader(const void* pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage* pClassLinkage, ID3D11GeometryShader** ppShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl);
	HRESULT CreateHackerComputeShader(const void* pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage* pClassLinkage, ID3D11ComputeShader** ppShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl);

	//char* LoadPatchedShader(const wchar_t* fileName, const wchar_t* shaderType, const void* pShaderBytecode,
		//SIZE_T BytecodeLength, SIZE_T& pCodeSize);

public:
	HackerDeviceDirectMode* mHackerDevice;
	HackerDeviceDirectModeProxy(ID3D11Device1 *pDevice1, ID3D11DeviceContext1 *pContext1, HackerDeviceDirectMode* pHackerDevice);
	
	ID3D11Device1* mOrigDevice1;
	//void SetHackerContext(HackerContext *pHackerContext);
	//void SetHackerSwapChain(HackerSwapChain *pHackerSwapChain);

	//HackerContext* GetHackerContext();
	//HackerSwapChain* GetHackerSwapChain();
	//ID3D11Device1* GetPossiblyHookedOrigDevice1();
	ID3D11Device1* GetPassThroughOrigDevice1();
//	ID3D11DeviceContext1* GetPossiblyHookedOrigContext1();/
	//ID3D11DeviceContext1* GetPassThroughOrigContext1();
	//IUnknown* GetIUnknown();
	//void HookDevice();

	/*** IUnknown methods ***/

	HRESULT STDMETHODCALLTYPE QueryInterface(
		/* [in] */ REFIID riid,
		/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject);

	ULONG STDMETHODCALLTYPE AddRef(void);

	ULONG STDMETHODCALLTYPE Release(void);


	/*** ID3D11Device methods ***/

	HRESULT STDMETHODCALLTYPE CreateBuffer(
		/* [annotation] */
		_In_  const D3D11_BUFFER_DESC *pDesc,
		/* [annotation] */
		_In_opt_  const D3D11_SUBRESOURCE_DATA *pInitialData,
		/* [annotation] */
		_Out_opt_  ID3D11Buffer **ppBuffer);

	HRESULT STDMETHODCALLTYPE CreateTexture1D(
		/* [annotation] */
		_In_  const D3D11_TEXTURE1D_DESC *pDesc,
		/* [annotation] */
		_In_reads_opt_(_Inexpressible_(pDesc->MipLevels * pDesc->ArraySize))  const D3D11_SUBRESOURCE_DATA *pInitialData,
		/* [annotation] */
		_Out_opt_  ID3D11Texture1D **ppTexture1D);

	HRESULT STDMETHODCALLTYPE CreateTexture2D(
		/* [annotation] */
		_In_  const D3D11_TEXTURE2D_DESC *pDesc,
		/* [annotation] */
		_In_reads_opt_(_Inexpressible_(pDesc->MipLevels * pDesc->ArraySize))  const D3D11_SUBRESOURCE_DATA *pInitialData,
		/* [annotation] */
		_Out_opt_  ID3D11Texture2D **ppTexture2D);

	HRESULT STDMETHODCALLTYPE CreateTexture3D(
		/* [annotation] */
		_In_  const D3D11_TEXTURE3D_DESC *pDesc,
		/* [annotation] */
		_In_reads_opt_(_Inexpressible_(pDesc->MipLevels))  const D3D11_SUBRESOURCE_DATA *pInitialData,
		/* [annotation] */
		_Out_opt_  ID3D11Texture3D **ppTexture3D);

	HRESULT STDMETHODCALLTYPE CreateShaderResourceView(
		/* [annotation] */
		_In_  ID3D11Resource *pResource,
		/* [annotation] */
		_In_opt_  const D3D11_SHADER_RESOURCE_VIEW_DESC *pDesc,
		/* [annotation] */
		_Out_opt_  ID3D11ShaderResourceView **ppSRView);

	HRESULT STDMETHODCALLTYPE CreateUnorderedAccessView(
		/* [annotation] */
		_In_  ID3D11Resource *pResource,
		/* [annotation] */
		_In_opt_  const D3D11_UNORDERED_ACCESS_VIEW_DESC *pDesc,
		/* [annotation] */
		_Out_opt_  ID3D11UnorderedAccessView **ppUAView);

	HRESULT STDMETHODCALLTYPE CreateRenderTargetView(
		/* [annotation] */
		_In_  ID3D11Resource *pResource,
		/* [annotation] */
		_In_opt_  const D3D11_RENDER_TARGET_VIEW_DESC *pDesc,
		/* [annotation] */
		_Out_opt_  ID3D11RenderTargetView **ppRTView);

	HRESULT STDMETHODCALLTYPE CreateDepthStencilView(
		/* [annotation] */
		_In_  ID3D11Resource *pResource,
		/* [annotation] */
		_In_opt_  const D3D11_DEPTH_STENCIL_VIEW_DESC *pDesc,
		/* [annotation] */
		_Out_opt_  ID3D11DepthStencilView **ppDepthStencilView);

	HRESULT STDMETHODCALLTYPE CreateInputLayout(
		/* [annotation] */
		_In_reads_(NumElements)  const D3D11_INPUT_ELEMENT_DESC *pInputElementDescs,
		/* [annotation] */
		_In_range_(0, D3D11_IA_VERTEX_INPUT_STRUCTURE_ELEMENT_COUNT)  UINT NumElements,
		/* [annotation] */
		_In_  const void *pShaderBytecodeWithInputSignature,
		/* [annotation] */
		_In_  SIZE_T BytecodeLength,
		/* [annotation] */
		_Out_opt_  ID3D11InputLayout **ppInputLayout);

	HRESULT STDMETHODCALLTYPE CreateVertexShader(
		/* [annotation] */
		_In_  const void *pShaderBytecode,
		/* [annotation] */
		_In_  SIZE_T BytecodeLength,
		/* [annotation] */
		_In_opt_  ID3D11ClassLinkage *pClassLinkage,
		/* [annotation] */
		_Out_opt_  ID3D11VertexShader **ppVertexShader);

	HRESULT STDMETHODCALLTYPE CreateGeometryShader(
		/* [annotation] */
		_In_  const void *pShaderBytecode,
		/* [annotation] */
		_In_  SIZE_T BytecodeLength,
		/* [annotation] */
		_In_opt_  ID3D11ClassLinkage *pClassLinkage,
		/* [annotation] */
		_Out_opt_  ID3D11GeometryShader **ppGeometryShader);

	HRESULT STDMETHODCALLTYPE CreateGeometryShaderWithStreamOutput(
		/* [annotation] */
		_In_  const void *pShaderBytecode,
		/* [annotation] */
		_In_  SIZE_T BytecodeLength,
		/* [annotation] */
		_In_reads_opt_(NumEntries)  const D3D11_SO_DECLARATION_ENTRY *pSODeclaration,
		/* [annotation] */
		_In_range_(0, D3D11_SO_STREAM_COUNT * D3D11_SO_OUTPUT_COMPONENT_COUNT)  UINT NumEntries,
		/* [annotation] */
		_In_reads_opt_(NumStrides)  const UINT *pBufferStrides,
		/* [annotation] */
		_In_range_(0, D3D11_SO_BUFFER_SLOT_COUNT)  UINT NumStrides,
		/* [annotation] */
		_In_  UINT RasterizedStream,
		/* [annotation] */
		_In_opt_  ID3D11ClassLinkage *pClassLinkage,
		/* [annotation] */
		_Out_opt_  ID3D11GeometryShader **ppGeometryShader);

	HRESULT STDMETHODCALLTYPE CreatePixelShader(
		/* [annotation] */
		_In_  const void *pShaderBytecode,
		/* [annotation] */
		_In_  SIZE_T BytecodeLength,
		/* [annotation] */
		_In_opt_  ID3D11ClassLinkage *pClassLinkage,
		/* [annotation] */
		_Out_opt_  ID3D11PixelShader **ppPixelShader);

	HRESULT STDMETHODCALLTYPE CreateHullShader(
		/* [annotation] */
		_In_  const void *pShaderBytecode,
		/* [annotation] */
		_In_  SIZE_T BytecodeLength,
		/* [annotation] */
		_In_opt_  ID3D11ClassLinkage *pClassLinkage,
		/* [annotation] */
		_Out_opt_  ID3D11HullShader **ppHullShader);

	HRESULT STDMETHODCALLTYPE CreateDomainShader(
		/* [annotation] */
		_In_  const void *pShaderBytecode,
		/* [annotation] */
		_In_  SIZE_T BytecodeLength,
		/* [annotation] */
		_In_opt_  ID3D11ClassLinkage *pClassLinkage,
		/* [annotation] */
		_Out_opt_  ID3D11DomainShader **ppDomainShader);

	HRESULT STDMETHODCALLTYPE CreateComputeShader(
		/* [annotation] */
		_In_  const void *pShaderBytecode,
		/* [annotation] */
		_In_  SIZE_T BytecodeLength,
		/* [annotation] */
		_In_opt_  ID3D11ClassLinkage *pClassLinkage,
		/* [annotation] */
		_Out_opt_  ID3D11ComputeShader **ppComputeShader);

	HRESULT STDMETHODCALLTYPE CreateClassLinkage(
		/* [annotation] */
		_Out_  ID3D11ClassLinkage **ppLinkage);

	HRESULT STDMETHODCALLTYPE CreateBlendState(
		/* [annotation] */
		_In_  const D3D11_BLEND_DESC *pBlendStateDesc,
		/* [annotation] */
		_Out_opt_  ID3D11BlendState **ppBlendState);

	HRESULT STDMETHODCALLTYPE CreateDepthStencilState(
		/* [annotation] */
		_In_  const D3D11_DEPTH_STENCIL_DESC *pDepthStencilDesc,
		/* [annotation] */
		_Out_opt_  ID3D11DepthStencilState **ppDepthStencilState);

	HRESULT STDMETHODCALLTYPE CreateRasterizerState(
		/* [annotation] */
		_In_  const D3D11_RASTERIZER_DESC *pRasterizerDesc,
		/* [annotation] */
		_Out_opt_  ID3D11RasterizerState **ppRasterizerState);

	HRESULT STDMETHODCALLTYPE CreateSamplerState(
		/* [annotation] */
		_In_  const D3D11_SAMPLER_DESC *pSamplerDesc,
		/* [annotation] */
		_Out_opt_  ID3D11SamplerState **ppSamplerState);

	HRESULT STDMETHODCALLTYPE CreateQuery(
		/* [annotation] */
		_In_  const D3D11_QUERY_DESC *pQueryDesc,
		/* [annotation] */
		_Out_opt_  ID3D11Query **ppQuery);

	HRESULT STDMETHODCALLTYPE CreatePredicate(
		/* [annotation] */
		_In_  const D3D11_QUERY_DESC *pPredicateDesc,
		/* [annotation] */
		_Out_opt_  ID3D11Predicate **ppPredicate);

	HRESULT STDMETHODCALLTYPE CreateCounter(
		/* [annotation] */
		_In_  const D3D11_COUNTER_DESC *pCounterDesc,
		/* [annotation] */
		_Out_opt_  ID3D11Counter **ppCounter);

	HRESULT STDMETHODCALLTYPE CreateDeferredContext(
		UINT ContextFlags,
		/* [annotation] */
		_Out_opt_  ID3D11DeviceContext **ppDeferredContext);

	HRESULT STDMETHODCALLTYPE OpenSharedResource(
		/* [annotation] */
		_In_  HANDLE hResource,
		/* [annotation] */
		_In_  REFIID ReturnedInterface,
		/* [annotation] */
		_Out_opt_  void **ppResource);

	HRESULT STDMETHODCALLTYPE CheckFormatSupport(
		/* [annotation] */
		_In_  DXGI_FORMAT Format,
		/* [annotation] */
		_Out_  UINT *pFormatSupport);

	HRESULT STDMETHODCALLTYPE CheckMultisampleQualityLevels(
		/* [annotation] */
		_In_  DXGI_FORMAT Format,
		/* [annotation] */
		_In_  UINT SampleCount,
		/* [annotation] */
		_Out_  UINT *pNumQualityLevels);

	void STDMETHODCALLTYPE CheckCounterInfo(
		/* [annotation] */
		_Out_  D3D11_COUNTER_INFO *pCounterInfo);

	HRESULT STDMETHODCALLTYPE CheckCounter(
		/* [annotation] */
		_In_  const D3D11_COUNTER_DESC *pDesc,
		/* [annotation] */
		_Out_  D3D11_COUNTER_TYPE *pType,
		/* [annotation] */
		_Out_  UINT *pActiveCounters,
		/* [annotation] */
		_Out_writes_opt_(*pNameLength)  LPSTR szName,
		/* [annotation] */
		_Inout_opt_  UINT *pNameLength,
		/* [annotation] */
		_Out_writes_opt_(*pUnitsLength)  LPSTR szUnits,
		/* [annotation] */
		_Inout_opt_  UINT *pUnitsLength,
		/* [annotation] */
		_Out_writes_opt_(*pDescriptionLength)  LPSTR szDescription,
		/* [annotation] */
		_Inout_opt_  UINT *pDescriptionLength);

	HRESULT STDMETHODCALLTYPE CheckFeatureSupport(
		D3D11_FEATURE Feature,
		/* [annotation] */
		_Out_writes_bytes_(FeatureSupportDataSize)  void *pFeatureSupportData,
		UINT FeatureSupportDataSize);

	HRESULT STDMETHODCALLTYPE GetPrivateData(
		/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_Inout_  UINT *pDataSize,
		/* [annotation] */
		_Out_writes_bytes_opt_(*pDataSize)  void *pData);

	HRESULT STDMETHODCALLTYPE SetPrivateData(
		/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_In_  UINT DataSize,
		/* [annotation] */
		_In_reads_bytes_opt_(DataSize)  const void *pData);

	HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(
		/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_In_opt_  const IUnknown *pData);

	D3D_FEATURE_LEVEL STDMETHODCALLTYPE GetFeatureLevel(void);

	UINT STDMETHODCALLTYPE GetCreationFlags(void);

	HRESULT STDMETHODCALLTYPE GetDeviceRemovedReason(void);

	void STDMETHODCALLTYPE GetImmediateContext(
		/* [annotation] */
		_Out_  ID3D11DeviceContext **ppImmediateContext);

	HRESULT STDMETHODCALLTYPE SetExceptionMode(
		UINT RaiseFlags);

	UINT STDMETHODCALLTYPE GetExceptionMode(void);


	/*** ID3D11Device1 methods ***/

	void STDMETHODCALLTYPE GetImmediateContext1(
		/* [annotation] */
		_Out_  ID3D11DeviceContext1 **ppImmediateContext);

	HRESULT STDMETHODCALLTYPE CreateDeferredContext1(
		UINT ContextFlags,
		/* [annotation] */
		_Out_opt_  ID3D11DeviceContext1 **ppDeferredContext);

	HRESULT STDMETHODCALLTYPE CreateBlendState1(
		/* [annotation] */
		_In_  const D3D11_BLEND_DESC1 *pBlendStateDesc,
		/* [annotation] */
		_Out_opt_  ID3D11BlendState1 **ppBlendState);

	HRESULT STDMETHODCALLTYPE CreateRasterizerState1(
		/* [annotation] */
		_In_  const D3D11_RASTERIZER_DESC1 *pRasterizerDesc,
		/* [annotation] */
		_Out_opt_  ID3D11RasterizerState1 **ppRasterizerState);

	HRESULT STDMETHODCALLTYPE CreateDeviceContextState(
		UINT Flags,
		/* [annotation] */
		_In_reads_(FeatureLevels)  const D3D_FEATURE_LEVEL *pFeatureLevels,
		UINT FeatureLevels,
		UINT SDKVersion,
		REFIID EmulatedInterface,
		/* [annotation] */
		_Out_opt_  D3D_FEATURE_LEVEL *pChosenFeatureLevel,
		/* [annotation] */
		_Out_opt_  ID3DDeviceContextState **ppContextState);

	HRESULT STDMETHODCALLTYPE OpenSharedResource1(
		/* [annotation] */
		_In_  HANDLE hResource,
		/* [annotation] */
		_In_  REFIID returnedInterface,
		/* [annotation] */
		_Out_  void **ppResource);

	HRESULT STDMETHODCALLTYPE OpenSharedResourceByName(
		/* [annotation] */
		_In_  LPCWSTR lpName,
		/* [annotation] */
		_In_  DWORD dwDesiredAccess,
		/* [annotation] */
		_In_  REFIID returnedInterface,
		/* [annotation] */
		_Out_  void **ppResource); 

	HRESULT STDMETHODCALLTYPE CreateBuffer(THIS_
		/* [annotation] */
		__in  const D3D11_BUFFER_DESC* pDesc,
		/* [annotation] */
		__in_opt  const D3D11_SUBRESOURCE_DATA* pInitialData,
		/* [annotation] */
		__out_opt  ID3D11Buffer** ppBuffer, SurfaceCreateMode createMode);

	HRESULT STDMETHODCALLTYPE CreateTexture1D(
		/* [annotation] */
		_In_  const D3D11_TEXTURE1D_DESC* pDesc,
		/* [annotation] */
		_In_reads_opt_(_Inexpressible_(pDesc->MipLevels* pDesc->ArraySize))  const D3D11_SUBRESOURCE_DATA* pInitialData,
		/* [annotation] */
		_Out_opt_  ID3D11Texture1D** ppTexture1D, SurfaceCreateMode createMode);

	HRESULT STDMETHODCALLTYPE CreateTexture2D(
		/* [annotation] */
		_In_  const D3D11_TEXTURE2D_DESC* pDesc,
		/* [annotation] */
		_In_reads_opt_(_Inexpressible_(pDesc->MipLevels* pDesc->ArraySize))  const D3D11_SUBRESOURCE_DATA* pInitialData,
		/* [annotation] */
		_Out_opt_  ID3D11Texture2D** ppTexture2D, SurfaceCreateMode createMode);

	HRESULT STDMETHODCALLTYPE CreateTexture3D(
		/* [annotation] */
		_In_  const D3D11_TEXTURE3D_DESC* pDesc,
		/* [annotation] */
		_In_reads_opt_(_Inexpressible_(pDesc->MipLevels))  const D3D11_SUBRESOURCE_DATA* pInitialData,
		/* [annotation] */
		_Out_opt_  ID3D11Texture3D** ppTexture3D, SurfaceCreateMode createMode);

	HRESULT STDMETHODCALLTYPE CreateVertexShader(
		/* [annotation] */
		_In_  const void* pShaderBytecode,
		/* [annotation] */
		_In_  SIZE_T BytecodeLength,
		/* [annotation] */
		_In_opt_  ID3D11ClassLinkage* pClassLinkage,
		/* [annotation] */
		_Out_opt_  ID3D11VertexShader** ppVertexShader, bool patch, const wchar_t* fileName, FILETIME *pFileTime, bool hlsl);

	HRESULT STDMETHODCALLTYPE CreateGeometryShader(
		/* [annotation] */
		_In_  const void* pShaderBytecode,
		/* [annotation] */
		_In_  SIZE_T BytecodeLength,
		/* [annotation] */
		_In_opt_  ID3D11ClassLinkage* pClassLinkage,
		/* [annotation] */
		_Out_opt_  ID3D11GeometryShader** ppGeometryShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl);

	HRESULT STDMETHODCALLTYPE CreatePixelShader(
		/* [annotation] */
		_In_  const void* pShaderBytecode,
		/* [annotation] */
		_In_  SIZE_T BytecodeLength,
		/* [annotation] */
		_In_opt_  ID3D11ClassLinkage* pClassLinkage,
		/* [annotation] */
		_Out_opt_  ID3D11PixelShader** ppPixelShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl);

	HRESULT STDMETHODCALLTYPE CreateHullShader(
		/* [annotation] */
		_In_  const void* pShaderBytecode,
		/* [annotation] */
		_In_  SIZE_T BytecodeLength,
		/* [annotation] */
		_In_opt_  ID3D11ClassLinkage* pClassLinkage,
		/* [annotation] */
		_Out_opt_  ID3D11HullShader** ppHullShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl);

	HRESULT STDMETHODCALLTYPE CreateDomainShader(
		/* [annotation] */
		_In_  const void* pShaderBytecode,
		/* [annotation] */
		_In_  SIZE_T BytecodeLength,
		/* [annotation] */
		_In_opt_  ID3D11ClassLinkage* pClassLinkage,
		/* [annotation] */
		_Out_opt_  ID3D11DomainShader** ppDomainShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl);

	HRESULT STDMETHODCALLTYPE CreateComputeShader(
		/* [annotation] */
		_In_  const void* pShaderBytecode,
		/* [annotation] */
		_In_  SIZE_T BytecodeLength,
		/* [annotation] */
		_In_opt_  ID3D11ClassLinkage* pClassLinkage,
		/* [annotation] */
		_Out_opt_  ID3D11ComputeShader** ppComputeShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl);
};
