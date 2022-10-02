#pragma once

#include <unordered_map>
#include <unordered_set>
#include <d3d11_1.h>
#include <INITGUID.h>

#include <set>
#include <array>

#include "nvstereo.h"
//#include "HackerDXGI.h"
#include "ShaderRegex.h"
#include "DirectModeShaderPatch.h"
#include <mutex>       
#include <condition_variable>
DEFINE_GUID(IID_HackerDevice,
0x83ffd841, 0xa5c9, 0x46f4, 0x81, 0x9, 0xbc, 0x25, 0x95, 0x58, 0xfe, 0xf4);

// Forward declaration to allow circular reference between HackerContext and HackerDevice. 
// We need this to allow each to reference the other as needed.

class HackerContext;
class HackerSwapChain;
class HackerVertexShader;
class HackerShader;
class HackerHullShader;
class HackerVertexShader;
class HackerPixelShader;
class HackerGeometryShader;
class HackerDomainShader;
class HackerComputeShader;
class HackerShaderResourceView;
class HackerTexture2D;
struct ShaderOverride;
template <typename DescType>
bool is_square_surface(DescType* desc);
bool is_square_surface(D3D11_TEXTURE2D_DESC* desc);
bool is_square_surface(D3D11_TEXTURE3D_DESC* desc);
bool check_texture_override_iteration(TextureOverride* textureOverride);
void override_resource_desc(D3D11_BUFFER_DESC* desc, TextureOverride* textureOverride);
void override_resource_desc(D3D11_TEXTURE1D_DESC* desc, TextureOverride* textureOverride);
void override_resource_desc(D3D11_TEXTURE2D_DESC* desc, TextureOverride* textureOverride);
void override_resource_desc(D3D11_TEXTURE3D_DESC* desc, TextureOverride* textureOverride);

enum SurfaceCreateMode
{
	Auto = 0,
	Stereo = 1,
	Mono = 2
};
bool LoadCachedShader(wchar_t* binPath, const wchar_t* pShaderType,
	__out char*& pCode, SIZE_T& pCodeSize, string& pShaderModel, FILETIME& pTimeStamp);
class HackerDevice : public ID3D11Device1
{
protected:
	void Delete();
	UINT64 hash_shader(const void* pShaderBytecode, SIZE_T BytecodeLength);
	// Utility routine
	char* _ReplaceShaderFromShaderFixes(UINT64 hash, const wchar_t* shaderType, const void* pShaderBytecode,
		SIZE_T BytecodeLength, SIZE_T& pCodeSize, string& foundShaderModel, FILETIME& timeStamp,
		wstring& headerLine, const char* overrideShaderModel, wchar_t* shader_path, wchar_t* shader_cache_path, bool* pHLSL = nullptr);
	bool NeedOriginalShader(ShaderOverride* pShaderOverride);
	void RegisterForReload(HackerShader* ppShader, UINT64 hash, wstring shaderType, string shaderModel,
		ID3D11ClassLinkage* pClassLinkage, ID3DBlob* byteCode, FILETIME timeStamp, wstring text, bool deferred_replacement_candidate);
	bool PossibleGameResDepthStencilCreated(UINT Height, UINT Width);
	bool PossibleGameResDepthStencilCreatedAspectRatio(UINT Height, UINT Width);
	ID3D11Device1* mOrigDevice1;
	ID3D11Device1* mRealOrigDevice1;
	ID3D11DeviceContext1* mOrigContext1;

private:
	IUnknown *mUnknown;

	HackerContext *mHackerContext;
	HackerSwapChain *mHackerSwapChain;

	template <class ID3D11Shader,
		HRESULT(__stdcall ID3D11Device::* OrigCreateShader)(THIS_
			__in const void* pShaderBytecode,
			__in SIZE_T BytecodeLength,
			__in_opt ID3D11ClassLinkage* pClassLinkage,
			__out_opt ID3D11Shader** ppShader)
	>
		ID3D11Shader* KeepOriginalShader(UINT64 hash, ShaderOverride* pShaderOverride, const wchar_t* shaderType,
			const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage);

	template <class ID3D11Shader, class ID3D11ShaderWrapper,
		HRESULT(__stdcall ID3D11Device::*OrigCreateShader)(THIS_
			__in const void *pShaderBytecode,
			__in SIZE_T BytecodeLength,
			__in_opt ID3D11ClassLinkage *pClassLinkage,
			__out_opt ID3D11Shader **ppShader),
		HRESULT(HackerDevice::*ReplaceShader)(
			UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
			ID3D11ClassLinkage *pClassLinkage, ShaderOverride *pShaderOverride, ID3D11Shader *pOrigShader, ID3D11ShaderWrapper **ppShaderWrapper)>
	HRESULT ReplaceShaderFromShaderFixes(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, wchar_t *shaderType, ID3D11ShaderWrapper **ppShaderWrapper);
	
	HRESULT ReplaceShaderFromShaderFixesVertex(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride *pShaderOverride, ID3D11VertexShader *pOrigShader, HackerVertexShader **ppShaderWrapper);
	HRESULT ReplaceShaderFromShaderFixesPixel(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride *pShaderOverride, ID3D11PixelShader *pOrigShader, HackerPixelShader **ppShaderWrapper);
	HRESULT ReplaceShaderFromShaderFixesDomain(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride *pShaderOverride, ID3D11DomainShader *pOrigShader, HackerDomainShader **ppShaderWrapper);
	HRESULT ReplaceShaderFromShaderFixesHull(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride *pShaderOverride, ID3D11HullShader *pOrigShader, HackerHullShader **ppShaderWrapper);
	HRESULT ReplaceShaderFromShaderFixesCompute(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride *pShaderOverride, ID3D11ComputeShader *pOrigShader, HackerComputeShader **ppShaderWrapper);
	HRESULT ReplaceShaderFromShaderFixesGeometry(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride *pShaderOverride, ID3D11GeometryShader *pOrigShader, HackerGeometryShader **ppShaderWrapper);
	
	template <class ID3D11Shader, class ID3D11ShaderWrapper, HRESULT(__stdcall ID3D11Device::* OrigCreateShader)(THIS_
		__in const void* pShaderBytecode,
		__in SIZE_T BytecodeLength,
		__in_opt ID3D11ClassLinkage* pClassLinkage,
		__out_opt ID3D11Shader** ppShader)
		, HRESULT(HackerDevice::* ProcessShader)(
			UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength,
			ID3D11ClassLinkage* pClassLinkage, ShaderOverride** ppShaderOverride, ShaderByteCode* pBytecodeOut,
			SIZE_T* pBytecodeSizeOut, std::wstring* pInfoText, ID3D11ShaderWrapper** ppShaderWrapper)>
		HRESULT ProcessShaderNotFoundInShaderFixes(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength,
			ID3D11ClassLinkage* pClassLinkage, wchar_t* shaderType, ID3D11ShaderWrapper** ppShaderWrapper);

	HRESULT ProcessShaderNotFoundInShaderFixesVertex(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride **ppShaderOverride, ShaderByteCode* pBytecodeOut,
		SIZE_T* pBytecodeSizeOut, std::wstring* pInfoText, HackerVertexShader **ppShaderWrapper);
	HRESULT ProcessShaderNotFoundInShaderFixesPixel(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride **ppShaderOverride, ShaderByteCode* pBytecodeOut,
		SIZE_T* pBytecodeSizeOut, std::wstring* pInfoText, HackerPixelShader **ppShaderWrapper);
	HRESULT ProcessShaderNotFoundInShaderFixesGeometry(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride **ppShaderOverride, ShaderByteCode* pBytecodeOut,
		SIZE_T* pBytecodeSizeOut, std::wstring* pInfoText, HackerGeometryShader **ppShaderWrapper);
	HRESULT ProcessShaderNotFoundInShaderFixesHull(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride **ppShaderOverride, ShaderByteCode* pBytecodeOut,
		SIZE_T* pBytecodeSizeOut, std::wstring* pInfoText, HackerHullShader **ppShaderWrapper);
	HRESULT ProcessShaderNotFoundInShaderFixesDomain(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride **ppShaderOverride, ShaderByteCode* pBytecodeOut,
		SIZE_T* pBytecodeSizeOut, std::wstring* pInfoText, HackerDomainShader **ppShaderWrapper);
	HRESULT ProcessShaderNotFoundInShaderFixesCompute(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride **ppShaderOverride, ShaderByteCode* pBytecodeOut,
		SIZE_T* pBytecodeSizeOut, std::wstring* pInfoText, HackerComputeShader **ppShaderWrapper);

	HRESULT CreateStereoParamResources();
	void CreatePinkHuntingResources();
	HRESULT SetGlobalNVSurfaceCreationMode();

	template <class ID3D11Shader, class ID3D11ShaderWrapper, HRESULT(__stdcall ID3D11Device::*OrigCreateShader)(THIS_
		__in const void *pShaderBytecode,
		__in SIZE_T BytecodeLength,
		__in_opt ID3D11ClassLinkage *pClassLinkage,
		__out_opt ID3D11Shader **ppShader),
		HRESULT(HackerDevice::*ProcessShader)(
		UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride **ppShaderOverride, ShaderByteCode* pBytecodeOut,
			SIZE_T* pBytecodeSizeOut, std::wstring* pInfoText, ID3D11ShaderWrapper **ppShaderWrapper),
		HRESULT(HackerDevice::*ReplaceShader)(
			UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
			ID3D11ClassLinkage *pClassLinkage, ShaderOverride *pShaderOverride, ID3D11Shader *pOrigShader, ID3D11ShaderWrapper **ppShaderWrapper)>
	STDMETHODIMP CreateShader(THIS_
		/* [annotation] */
		__in  const void *pShaderBytecode,
		/* [annotation] */
		__in  SIZE_T BytecodeLength,
		/* [annotation] */
		__in_opt  ID3D11ClassLinkage *pClassLinkage,
		/* [annotation] */
		__out_opt  ID3D11Shader **ppShader,
		wchar_t *shaderType);

	void PossibleGameResDepthStencilDeleted(UINT Height, UINT Width);

public:
	HackerTexture2D* depth_buffer;
	UINT UAVSlotCount;
	std::atomic<UINT> mCreateShaderCount;
	std::atomic<bool> mShaderOverrideReload;
	bool CreatingShadersComplete();
	bool ShaderOverridesReloadingComplete();
	std::mutex mShaderOverrideReloadMtx;
	std::condition_variable mShaderOverrideReloadCv;
	std::condition_variable mCreateShaderCv;

	CRITICAL_SECTION mHackerShadersCS;
	std::vector<HackerShader*> mHackerShaders;
	void ReverseStereoBlit(ID3D11Resource* dst_resource, ID3D11Resource* src_resource, CommandListState<HackerDevice, HackerContext>* state);
	//ID3D11ShaderResourceView* stereoParamSRV();
	//ID3D11Resource* stereoParamsRes();
	CRITICAL_SECTION csAutoScissorBytecodePS;
	CRITICAL_SECTION csAutoScissorBytecodeGS;
	CRITICAL_SECTION csAutoScissorBytecodeHS;
	CRITICAL_SECTION csAutoScissorBytecodeDS;
	std::unordered_map<std::size_t, std::unordered_map<std::size_t, ID3DBlob*>> mAutoScissorBytecodePS;
	std::unordered_map<std::size_t, std::unordered_map<std::size_t, ID3DBlob*>> mAutoScissorBytecodeGS;
	std::unordered_map<std::size_t, std::unordered_map<std::size_t, ID3DBlob*>> mAutoScissorBytecodeHS;
	std::unordered_map<std::size_t, std::unordered_map<std::size_t, ID3DBlob*>> mAutoScissorBytecodeDS;
	bool PostShaderRegexDMPatching(bool all_dm, vector<byte>* pPatched_bytecode, ShaderByteCode* pBytecodeOut, SIZE_T* pBytecodeSize, const wchar_t* shaderType, bool contains2DUAV);
	bool PostShaderRegexDMPatchingRasterizer(bool all_dm, vector<byte>* pPatched_bytecode, ShaderByteCode* pBytecodeOut, SIZE_T* pBytecodeSize, int maxReg, int vPosReg, bool containsRTArrayIndex, const wchar_t* shaderType, int CBNumber, bool contains2DUAV);
	bool PostShaderRegexDMPatchingCompute(bool all_dm, vector<byte>* pPatched_bytecode, ShaderByteCode* pBytecodeOut, SIZE_T* pBytecodeSize, const wchar_t* shaderType, bool contains2DUAV);
	bool ShaderReplacementRegEx(const void* pBytecode, SIZE_T byteCodeLength, UINT64 hash, ShaderOverride** ppShaderOverride, const wchar_t* shaderType, std::string* shader_model, std::wstring* pInfoText, vector<byte>* pPatched_bytecode, ShaderRegexCache* pCacheRes);

	ID3D11ShaderResourceView* mStereoParams;
	ID3D11Resource* mStereoParamsRes;

	//bool heuristic_could_be_possible_resolution(unsigned width, unsigned height);
	UINT migotoResourceCount;

	StereoHandle mStereoHandle;
	nv::stereo::ParamTextureManagerD3D11 mParamTextureManager;
	ID3D11Texture2D *mStereoTexture;
	ID3D11ShaderResourceView *mStereoResourceView;

	ID3D11ShaderResourceView *mZBufferResourceView;
	ID3D11Texture1D *mIniTexture;
	ID3D11ShaderResourceView *mIniResourceView;
	HackerShaderResourceView* mHackerIniResourceView;
	
	HackerDevice(ID3D11Device1 *pDevice1, ID3D11DeviceContext1 *pContext1, UINT UAVSlotCount);

	HRESULT CreateIniParamResources();
	void Create3DMigotoResourcesCommon();
	void Create3DMigotoResources();
	void SetHackerContext(HackerContext *pHackerContext);
	void SetHackerSwapChain(HackerSwapChain *pHackerSwapChain);

	HackerContext* GetHackerContext();
	HackerSwapChain* GetHackerSwapChain();
	ID3D11Device1* GetPossiblyHookedOrigDevice1();
	ID3D11Device1* GetPassThroughOrigDevice1();
	ID3D11DeviceContext1* GetPossiblyHookedOrigContext1();
	ID3D11DeviceContext1* GetPassThroughOrigContext1();
	IUnknown* GetIUnknown();
	void HookDevice();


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
		_Out_opt_  ID3D11VertexShader** ppVertexShader, bool patch, const wchar_t* fileName);

	HRESULT STDMETHODCALLTYPE CreateGeometryShader(
		/* [annotation] */
		_In_  const void* pShaderBytecode,
		/* [annotation] */
		_In_  SIZE_T BytecodeLength,
		/* [annotation] */
		_In_opt_  ID3D11ClassLinkage* pClassLinkage,
		/* [annotation] */
		_Out_opt_  ID3D11GeometryShader** ppGeometryShader, bool patch, const wchar_t* fileName);

	HRESULT STDMETHODCALLTYPE CreatePixelShader(
		/* [annotation] */
		_In_  const void* pShaderBytecode,
		/* [annotation] */
		_In_  SIZE_T BytecodeLength,
		/* [annotation] */
		_In_opt_  ID3D11ClassLinkage* pClassLinkage,
		/* [annotation] */
		_Out_opt_  ID3D11PixelShader** ppPixelShader, bool patch, const wchar_t* fileName);

	HRESULT STDMETHODCALLTYPE CreateHullShader(
		/* [annotation] */
		_In_  const void* pShaderBytecode,
		/* [annotation] */
		_In_  SIZE_T BytecodeLength,
		/* [annotation] */
		_In_opt_  ID3D11ClassLinkage* pClassLinkage,
		/* [annotation] */
		_Out_opt_  ID3D11HullShader** ppHullShader, bool patch, const wchar_t* fileName);

	HRESULT STDMETHODCALLTYPE CreateDomainShader(
		/* [annotation] */
		_In_  const void* pShaderBytecode,
		/* [annotation] */
		_In_  SIZE_T BytecodeLength,
		/* [annotation] */
		_In_opt_  ID3D11ClassLinkage* pClassLinkage,
		/* [annotation] */
		_Out_opt_  ID3D11DomainShader** ppDomainShader, bool patch, const wchar_t* fileName);

	HRESULT STDMETHODCALLTYPE CreateComputeShader(
		/* [annotation] */
		_In_  const void* pShaderBytecode,
		/* [annotation] */
		_In_  SIZE_T BytecodeLength,
		/* [annotation] */
		_In_opt_  ID3D11ClassLinkage* pClassLinkage,
		/* [annotation] */
		_Out_opt_  ID3D11ComputeShader** ppComputeShader, bool patch, const wchar_t *fileName);
};

HackerDevice* lookup_hacker_device(IUnknown *unknown);
