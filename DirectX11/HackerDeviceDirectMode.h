#pragma once

#include <d3d9.h>
#include "ShutterGlasses.h"
#include <SurfaceQueue.h>
#include <atomic>
#include "HackerDeviceDirectModeProxy.h"
#include "HackerContextDirectModeProxy.h"
#include "HackerDevice.h"

class HackerSwapChainDirectMode;
class HackerContextDirectMode;
class HackerDepthStencilView;

class HackerResource;
class HackerBuffer;

struct per_context_params
{
	float scissor_rect_left;
	float scissor_rect_top;
	float scissor_rect_right;
	float scissor_rect_bottom;
	float vp_width;
	float vp_x;
};
struct stereoParams
{
	float separation;
	float convergence;
	//<direct mode
	UINT eye;
	float transform;
	float nearest_w;
	float hud_offset;
	//direct mode/>
	//for backwards compatibility
	float rawSeparation;
	float unused1;
	float prev_final_separation;
	float prev_convergence;
	//float unused2;

	//float _separation;
	//float _convergence;
	//<direct mode
	//UINT _eye;
	//float _transform;
	//float _nearest;
	//direct mode/>
	//for backwards compatibility
	//float _rawSeparation;
	//float _unused1;
	//float _unused2;
};
struct depth_info_params
{
	UINT depth_buffer_func;
};
struct auto_convergence_uav_cpu
{
	float final_separation;
	float raw_separation;
	UINT depth_buffer_func;
	float time;
	float prev_final_separation;
};
struct update_sep_data
{
	float final_separation;
	float raw_separation;
};
struct update_stereo_data
{
	float final_separation;
	float raw_separation;
	float prev_final_separation;
};
struct update_stereo_data_nearestw
{
	float final_separation;
	float raw_separation;
	float prev_final_separation;
	float convergence;
	float prev_convergence;
};
struct update_conv_data
{
	float convergence;
};
struct nearest_w_uav_cpu
{
	float final_separation;
	float raw_separation;
	float convergence;
	UINT depth_buffer_func;
	float time;
	float prev_final_separation;
	float prev_convergence;
};
struct auto_convergence_uav_gpu
{
	float max_convergence_soft;
	float max_convergence_hard;
	float min_convergence;
	float popout_bias;
	float instant_convergence_threshold;
	float anti_judder_threshold;
	float slow_convergence_threshold_near;
	float slow_convergence_threshold_far;
	float slow_convergence_rate;
	//float hud_depth_max_offset_in;

	float max_convergence_soft_absolute_override;
	float max_convergence_hard_absolute_override;
	float min_convergence_absolute_override;
	float instant_convergence_threshold_absolute_override;
	float anti_judder_threshold_absolute_override;
	float slow_convergence_threshold_near_absolute_override;
	float slow_convergence_threshold_far_absolute_override;
	float slow_convergence_rate_absolute_override;

	float auto_hud_offset_min;
	float auto_hud_offset_max;
	float auto_hud_offset_instant_threshold;
	float auto_hud_offset_slow_rate;
	float auto_hud_offset_slow_threshold_near;
	float auto_hud_offset_slow_threshold_far;
	float current_hud_offset;
	float new_auto_hud_offset;

	float user_popout_bias;
	float user_convergence_delta;
	DirectX::XMFLOAT4 last_calculated_convergence;
	float new_convergence;
	float current_scale;
	float prev_time;
	float judder_time;
	bool judder;

	float avg_nearest_w;
	float avg_nearest_w_count;

	DirectX::XMFLOAT4X4 last_working_matrix;
	//float last_working_near;
	//float last_working_far;
};
struct nearest_w_state
{
	float avg_nearest_w;
	float avg_nearest_w_count;
};
struct auto_convergence_uav_gpu_update
{
	float max_convergence_soft;
	float max_convergence_hard;
	float min_convergence;
	float popout_bias;
	float instant_convergence_threshold;
	float anti_judder_threshold;
	float slow_convergence_threshold_near;
	float slow_convergence_threshold_far;
	float slow_convergence_rate;
	//float hud_depth_max_offset_in;

	float max_convergence_soft_absolute_override;
	float max_convergence_hard_absolute_override;
	float min_convergence_absolute_override;
	float instant_convergence_threshold_absolute_override;
	float anti_judder_threshold_absolute_override;
	float slow_convergence_threshold_near_absolute_override;
	float slow_convergence_threshold_far_absolute_override;
	float slow_convergence_rate_absolute_override;

	float auto_hud_offset_min;
	float auto_hud_offset_max;
	float auto_hud_offset_instant_threshold;
	float auto_hud_offset_slow_rate;
	float auto_hud_offset_slow_threshold_near;
	float auto_hud_offset_slow_threshold_far;
	float current_hud_offset;
	float new_auto_hud_offset;
};
struct depth_info_output
{
	float nearest_w;
	float scale;
	float z;
	float near_dist;
};
struct depth_info {
	DirectX::XMFLOAT3 origin;
	bool row_vector;
};
struct auto_conv_result
{
	UINT matrix_fail;
};
//struct pair_hash
//{
//	template <class T1, class T2>
//	std::size_t operator() (const std::pair<T1, T2> &pair) const {
//		return std::hash<T1>()(pair.first) ^ std::hash<T2>()(pair.second);
//	}
//
//	/*template <class T1, class T2>
//	static std::size_t hash(T1 t1, T2 t2) {
//		return std::hash<T1>()(t1 ^ std::hash<T2>()(t2);
//	}*/
//};

struct EyeBufferPair
{
	ID3D11ShaderResourceView* pCurrent;
	ID3D11ShaderResourceView* pOtherEye;
};
struct DispatchEyeBufferPair
{
	ID3D11Buffer* pCurrent;
	ID3D11Buffer* pOtherEye;
};
DWORD D3D9PresentFlags(UINT D3D11Flags);
D3DFORMAT D3D9BackBufferFormat(DXGI_FORMAT format);
//D3DFORMAT D3D9DisplayModeFormat(DXGI_FORMAT format);
DXGI_FORMAT D3D11_D3D9_BackBufferSharedSurfaceFormat(DXGI_FORMAT format);
//D3DSCANLINEORDERING D3D9ScanlineOrdering(DXGI_MODE_SCANLINE_ORDER ScanlineOrdering);
//struct HudDepthTexDesc
//{
//	DXGI_FORMAT format;
//	DXGI_SAMPLE_DESC sampleDesc;
//	HudDepthTexDesc() : format(DXGI_FORMAT::DXGI_FORMAT_R32G32B32A32_FLOAT), sampleDesc(DXGI_SAMPLE_DESC()) {};
//};
//struct HudDepthTex
//{
//	ID3D11Texture2D* tex;
//	ID3D11ShaderResourceView* srv;
//	ID3D11RenderTargetView* rtv;
//	HudDepthTex() : tex(nullptr), srv(nullptr), rtv(nullptr) {};
//};
struct HudRTVDesc
{
	DXGI_FORMAT format;
	int width;
	int height;

	HudRTVDesc(DXGI_FORMAT format, int width, int height) : format(format), width(width), height(height) {};
	HudRTVDesc() : format(DXGI_FORMAT::DXGI_FORMAT_UNKNOWN), width(-1), height(-1) {};

	bool operator==(const HudRTVDesc& desc) const
	{
		return (format == desc.format && width == desc.width && height == desc.height);
	}
};
namespace std {

	template <>
	struct hash<HudRTVDesc>
	{
		std::size_t operator()(const HudRTVDesc& desc) const
		{
			std::size_t res = 0;
			hash_combine(res, desc.format);
			hash_combine(res, desc.height);
			hash_combine(res, desc.width);
			return res;
		}
	};
};
void dm_shader_replacement_analysis_vertex(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, wchar_t* shaderType, std::vector<UINT>* pBound2DTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool* pContains2DUAV, int* pVPosReg, int* pMaxOutputReg, bool* pContainsRTArrayIndex, std::vector<UINT>* pOutputTargetRegs, int* pOutputDepthReg, bool* pUniformTarget, bool* pUniformDepth);
void dm_shader_replacement_analysis_pixel(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, wchar_t* shaderType, std::vector<UINT>* pBound2DTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool* pContains2DUAV, int* pVPosReg, int* pMaxOutputReg, bool* pContainsRTArrayIndex, std::vector<UINT>* pOutputTargetRegs, int* pOutputDepthReg, bool* pUniformTarget, bool* pUniformDepth);
void dm_shader_replacement_analysis_rasterizer(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, wchar_t* shaderType, std::vector<UINT>* pBound2DTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool* pContains2DUAV, int* pVPosReg, int* pMaxOutputReg, bool* pContainsRTArrayIndex, std::vector<UINT>* pOutputTargetRegs, int* pOutputDepthReg, bool* pUniformTarget, bool* pUniformDepth);
void dm_shader_replacement_analysis_geometry(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, wchar_t* shaderType, std::vector<UINT>* pBound2DTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool* pContains2DUAV, int* pVPosReg, int* pMaxOutputReg, bool* pContainsRTArrayIndex, std::vector<UINT>* pOutputTargetRegs, int* pOutputDepthReg, bool* pUniformTarget, bool* pUniformDepth);
void dm_shader_replacement_analysis(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, wchar_t* shaderType, std::vector<UINT>* pBound2DTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool* pContains2DUAV, int* pVPosReg, int* pMaxOutputReg, bool* pContainsRTArrayIndex, std::vector<UINT>* pOutputTargetRegs, int* pOutputDepthReg, bool* pUniformTarget, bool* pUniformDepth);
void _writeToShaderFixes(UINT64 hash, ShaderByteCode* pBytecode, SIZE_T bytecodeSize, const wchar_t* shaderType, std::wstring tagline, FILETIME* pFtWrite, Geo11GPShaderFixes* pShaderFixes, bool hlsl);
void _writeToShaderFixes(UINT64 hash, ShaderByteCode* pBytecode, SIZE_T bytecodeSize, const wchar_t* shaderType, std::wstring tagline, FILETIME* pFtWrite, bool hlsl);

class HackerDeviceDirectMode : public HackerDevice
{
protected:
	void PossibleDepthBuffer(HackerTexture2D* pHackerTex);
	char* _ReplaceShaderFromShaderFixesDM(UINT64 hash, const wchar_t* shaderType, const void* pShaderBytecode,
		SIZE_T BytecodeLength, SIZE_T& pCodeSize, string& foundShaderModel, FILETIME& timeStamp,
		wstring& headerLine, const char* overrideShaderModel, Geo11GPShaderFixes* pShaderFixes, std::vector<byte>* pVec, bool* pHLSL = nullptr);
	char* _ReplaceShaderFromShaderFixes(UINT64 hash, const wchar_t* shaderType, const void* pShaderBytecode,
		SIZE_T BytecodeLength, SIZE_T& pCodeSize, string& foundShaderModel, FILETIME& timeStamp,
		wstring& headerLine, const char* overrideShaderModel, Geo11GPShaderFixes* pShaderFixes, std::vector<byte>* pVec, bool* pHLSL = nullptr);
	bool GPHlslTxt(UINT64 hash, const wchar_t* shaderType, const void* pShaderBytecode,
		SIZE_T BytecodeLength, SIZE_T& pCodeSize, wstring& headerLine, const char* overrideShaderModel, const uint8_t *pData, SIZE_T dataSize, std::vector<byte>* pVec);
	bool GPAsmTxt(UINT64 hash, const wchar_t* shaderType, const void* pShaderBytecode,
		SIZE_T BytecodeLength, SIZE_T& pCodeSize, wstring& headerLine, const char* overrideShaderModel, const uint8_t* pData, SIZE_T dataSize, std::vector<byte>* pVec);
private:
	//ID3D11Device1 *mOrigDevice1;
	//ID3D11Device1 *mRealOrigDevice1;
	//ID3D11DeviceContext1 *mOrigContext1;
	HackerContextDirectMode* mHackerContextDM;
	//IUnknown *mUnknown;
	//HackerContext *mHackerContext;
	HackerSwapChainDirectMode *mHackerSwapChainDM;

	HRESULT CreateNearestWResources(D3D11_SUBRESOURCE_DATA InitData);
	HRESULT CreateDepthInfoResources(D3D11_SUBRESOURCE_DATA InitData);
	template< void(* Analysis)(
		UINT64 hash, const void* pOrigShaderBytecode, SIZE_T OrigBytecodeLength, wchar_t* shaderType, std::vector<UINT>* pBound2DTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool* pContains2DUAV, int* pVPosReg, int* pMaxOutputReg, bool* pContainsRTArrayIndex, std::vector<UINT>* pOutputTargetRegs, int* pOutputDepthReg, bool* pUniformTarget, bool* pUniformDepth)>
		bool convert_shader_fix_dm(UINT64 hash,
			const void* pShaderBytecode, SIZE_T BytecodeLength, wchar_t* shaderType, string& shaderModel, FILETIME& ftWrite, wstring& headerLine, const char*& overrideShaderModel, ShaderByteCode& bytecodeOut, SIZE_T& bytecodeSizeOut, std::vector<UINT>* pBound2DTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool* pContains2DUAV, int* pVPosReg, int CBNumber, std::vector<UINT>* pOutputTargetRegs, int* pOutputDepthReg, bool* pUniformTarget, bool* pUniformDepth, Geo11GPShaderFixes* pShaderFixes, bool *hlsl);
	
	template <class ID3D11Shader, class ID3D11ShaderWrapper,
		HRESULT(__stdcall ID3D11Device::* OrigCreateShader)(THIS_
			__in const void* pShaderBytecode,
			__in SIZE_T BytecodeLength,
			__in_opt ID3D11ClassLinkage* pClassLinkage,
			__out_opt ID3D11Shader** ppShader),
		void(* Analysis)(
			UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, wchar_t* shaderType, std::vector<UINT>* pBound2DTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool* pContains2DUAV, int* pVPosReg, int* pMaxOutputReg, bool* pContainsRTArrayIndex, std::vector<UINT>* pOutputTargetRegs, int* pOutputDepthReg, bool* pUniformTarget, bool* pUniformDepth),
		HRESULT(HackerDeviceDirectMode::* ReplaceShader)(
			UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength,  const void* pOrigShaderBytecode, SIZE_T origBytecodeLength,
			ID3D11ClassLinkage* pClassLinkage, ShaderOverride* pShaderOverride, ID3D11Shader* pOrigShader, std::vector<UINT>* pBound2DTextures, std::vector<UINT>* pBound2DTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV, int vPosReg, std::vector<UINT>* pOutputTargetRegs, int outputDepthReg, bool uniformTarget, bool uniformDepth, ID3D11ShaderWrapper** ppShaderWrapper, bool hlsl),
		HRESULT(HackerDeviceDirectMode::* CreateOriginalShader)(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11Shader** ppShader, std::vector<UINT>* boundResources, std::vector<std::pair<UINT, UAVAccess>>* uavs)>
	HRESULT ReplaceShaderFromShaderFixes(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, wchar_t *shaderType, ID3D11ShaderWrapper **ppShaderWrapper, int CBNumber, Geo11GPShaderFixes *pShaderFixes);
	
	HRESULT ReplaceShaderFromShaderFixesVertex(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength, const void* pOrigShaderBytecode, SIZE_T origBytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride *pShaderOverride, ID3D11VertexShader *pOrigShader, std::vector<UINT> *pBound2DTextures, std::vector<UINT>* pBound2DTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV, int vPosReg, std::vector<UINT>* pOutputTargetRegs, int outputDepthReg, bool uniformTarget, bool uniformDepth, HackerVertexShader **ppShaderWrapper, bool hlsl);
	HRESULT ReplaceShaderFromShaderFixesPixel(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength, const void* pOrigShaderBytecode, SIZE_T origBytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride *pShaderOverride, ID3D11PixelShader *pOrigShader, std::vector<UINT> *pBound2DTextures, std::vector<UINT>* pBound2DTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV, int vPosReg, std::vector<UINT>* pOutputTargetRegs, int outputDepthReg, bool uniformTarget, bool uniformDepth, HackerPixelShader **ppShaderWrapper, bool hlsl);
	HRESULT ReplaceShaderFromShaderFixesDomain(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength, const void* pOrigShaderBytecode, SIZE_T origBytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride *pShaderOverride, ID3D11DomainShader *pOrigShader, std::vector<UINT> *pBound2DTextures, std::vector<UINT>* pBound2DTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV, int vPosReg, std::vector<UINT>* pOutputTargetRegs, int outputDepthReg, bool uniformTarget, bool uniformDepth, HackerDomainShader **ppShaderWrapper, bool hlsl);
	HRESULT ReplaceShaderFromShaderFixesHull(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength, const void* pOrigShaderBytecode, SIZE_T origBytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride *pShaderOverride, ID3D11HullShader *pOrigShader, std::vector<UINT> *pBound2DTextures, std::vector<UINT>* pBound2DTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV, int vPosReg, std::vector<UINT>* pOutputTargetRegs, int outputDepthReg, bool uniformTarget, bool uniformDepth, HackerHullShader **ppShaderWrapper, bool hlsl);
	HRESULT ReplaceShaderFromShaderFixesCompute(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength, const void* pOrigShaderBytecode, SIZE_T origBytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride *pShaderOverride, ID3D11ComputeShader *pOrigShader, std::vector<UINT> *pBound2DTextures, std::vector<UINT>* pBound2DTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV, int vPosReg, std::vector<UINT>* pOutputTargetRegs, int outputDepthReg, bool uniformTarget, bool uniformDepth, HackerComputeShader **ppShaderWrapper, bool hlsl);
	HRESULT ReplaceShaderFromShaderFixesGeometry(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength, const void* pOrigShaderBytecode, SIZE_T origBytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride *pShaderOverride, ID3D11GeometryShader *pOrigShader, std::vector<UINT> *pBound2DTextures, std::vector<UINT>* pBound2DTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV, int vPosReg, std::vector<UINT>* pOutputTargetRegs, int outputDepthReg, bool uniformTarget, bool uniformDepth, HackerGeometryShader **ppShaderWrapper, bool hlsl);
	
	template <class ID3D11Shader, class ID3D11ShaderWrapper, HRESULT(__stdcall ID3D11Device::*OrigCreateShader)(THIS_
					 __in const void *pShaderBytecode,
					 __in SIZE_T BytecodeLength,
					 __in_opt ID3D11ClassLinkage *pClassLinkage,
					 __out_opt ID3D11Shader **ppShader)
		,HRESULT(HackerDeviceDirectMode::*ProcessShader)(
		UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride **ppShaderOverride, ShaderByteCode *pBytecodeOut,
			SIZE_T *pBytecodeSizeOut, bool *pDeferPatch, std::wstring* pInfoText, ID3D11ShaderWrapper **ppShaderWrapper)>
	HRESULT ProcessShaderNotFoundInShaderFixes(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
			ID3D11ClassLinkage *pClassLinkage, wchar_t *shaderType, ID3D11ShaderWrapper **ppShaderWrapper);

	HRESULT ProcessShaderNotFoundInShaderFixesVertex(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride **ppShaderOverride, ShaderByteCode *pBytecodeOut,
	SIZE_T *pBytecodeSizeOut, bool *pDeferPatch, std::wstring* pInfoText, HackerVertexShader **ppShaderWrapper);
	HRESULT ProcessShaderNotFoundInShaderFixesPixel(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride **ppShaderOverride, ShaderByteCode *pBytecodeOut,
		SIZE_T *pBytecodeSizeOut, bool *pDeferPatch, std::wstring* pInfoText, HackerPixelShader **ppShaderWrapper);
	HRESULT ProcessShaderNotFoundInShaderFixesGeometry(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride **ppShaderOverride, ShaderByteCode *pBytecodeOut,
		SIZE_T *pBytecodeSizeOut, bool *pDeferPatch, std::wstring* pInfoText, HackerGeometryShader **ppShaderWrapper);
	HRESULT ProcessShaderNotFoundInShaderFixesHull(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride **ppShaderOverride, ShaderByteCode *pBytecodeOut,
		SIZE_T *pBytecodeSizeOut, bool *pDeferPatch, std::wstring* pInfoText, HackerHullShader **ppShaderWrapper);
	HRESULT ProcessShaderNotFoundInShaderFixesDomain(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride **ppShaderOverride, ShaderByteCode *pBytecodeOut,
		SIZE_T *pBytecodeSizeOut, bool *pDeferPatch, std::wstring* pInfoText, HackerDomainShader **ppShaderWrapper);
	HRESULT ProcessShaderNotFoundInShaderFixesCompute(UINT64 hash, const void *pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage *pClassLinkage, ShaderOverride **ppShaderOverride, ShaderByteCode *pBytecodeOut,
		SIZE_T *pBytecodeSizeOut, bool *pDeferPatch, std::wstring* pInfoText, HackerComputeShader **ppShaderWrapper);
	HRESULT CreateStereoParamResources();

	template <class ID3D11Shader, class ID3D11ShaderWrapper, HRESULT(__stdcall ID3D11Device::* OrigCreateShader)(THIS_
		__in const void* pShaderBytecode,
		__in SIZE_T BytecodeLength,
		__in_opt ID3D11ClassLinkage* pClassLinkage,
		__out_opt ID3D11Shader** ppShader),
		HRESULT(HackerDeviceDirectMode::* ProcessShader)(
			UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength,
			ID3D11ClassLinkage* pClassLinkage, ShaderOverride** ppShaderOverride, ShaderByteCode* pBytecodeOut,
			SIZE_T* pBytecodeSizeOut, bool* pDeferPatch, std::wstring* pInfoText, ID3D11ShaderWrapper** ppShaderWrapper),
		void(* Analysis)(
			UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, wchar_t* shaderType, std::vector<UINT>* pBound2DTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool* pContains2DUAV, int* pVPosReg, int* pMaxOutputReg, bool* pContainsRTArrayIndex, std::vector<UINT>* pOutputTargetRegs, int* pOutputDepthReg, bool* pUniformTarget, bool* pUniformDepth),
		HRESULT(HackerDeviceDirectMode::* ReplaceShader)(
			UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, const void* pOrigShaderBytecode, SIZE_T origBytecodeLength,
			ID3D11ClassLinkage* pClassLinkage, ShaderOverride* pShaderOverride, ID3D11Shader* pOrigShader, std::vector<UINT>* pBound2DTextures, std::vector<UINT>* pBound2DTexturesOrig, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig, bool contains2DUAV, int vPosReg, std::vector<UINT>* pOutputTargetRegs, int outputDepthReg, bool uniformTarget, bool uniformDepth, ID3D11ShaderWrapper** ppShaderWrapper, bool hlsl),
		HRESULT(HackerDeviceDirectMode::* CreateOriginalShader)(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, ID3D11Shader** ppShader, std::vector<UINT>* boundResources, std::vector<std::pair<UINT, UAVAccess>>* uavs)>
	STDMETHODIMP CreateShader(THIS_
		/* [annotation] */
		__in  const void *pShaderBytecode,
		/* [annotation] */
		__in  SIZE_T BytecodeLength,
		/* [annotation] */
		__in_opt  ID3D11ClassLinkage *pClassLinkage,
		/* [annotation] */
		__out_opt  ID3D11Shader **ppShader,
		wchar_t *shaderType, 
		int CBNumber, 
		Geo11GPShaderFixes* pShaderFixes);

	HackerBuffer* mStereoParamsBuf;
	HackerShaderResourceView* mStereoParamsSRV;

	HRESULT CreateOriginalVertexShader(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage* pClassLinkage, ID3D11VertexShader** ppShader, std::vector<UINT>* boundResources, std::vector<std::pair<UINT, UAVAccess>>* uavs);
	HRESULT CreateOriginalPixelShader(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage* pClassLinkage, ID3D11PixelShader** ppShader, std::vector<UINT>* boundResources, std::vector<std::pair<UINT, UAVAccess>>* uavs);
	HRESULT CreateOriginalDomainShader(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage* pClassLinkage, ID3D11DomainShader** ppShader, std::vector<UINT>* boundResources, std::vector<std::pair<UINT, UAVAccess>>* uavs);
	HRESULT CreateOriginalHullShader(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage* pClassLinkage, ID3D11HullShader** ppShader, std::vector<UINT>* boundResources, std::vector<std::pair<UINT, UAVAccess>>* uavs);
	HRESULT CreateOriginalGeometryShader(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage* pClassLinkage, ID3D11GeometryShader** ppShader, std::vector<UINT>* boundResources, std::vector<std::pair<UINT, UAVAccess>>* uavs);
	HRESULT CreateOriginalComputeShader(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage* pClassLinkage, ID3D11ComputeShader** ppShader, std::vector<UINT>* boundResources, std::vector<std::pair<UINT, UAVAccess>>* uavs);
public:

	ID3D11Texture1D* mIniTextureStaging;
	ID3D11UnorderedAccessView* mIniTextureStagingUAV;
	ID3D11Buffer* mUpdateIniParamsDataBuf;
	ID3D11ShaderResourceView* mUpdateIniParamsDataBufSRV;
	ID3D11ComputeShader* mUpdateIniParamsCS;

	stereoParams leftData;
	stereoParams rightData;
	stereoParams leftMonoData;
	stereoParams rightMonoData;

	std::unordered_map< ID3D11RasterizerState*, HackerRasterizerState*> mRasterStates;
	std::unordered_map< ID3D11RasterizerState1*, HackerRasterizerState*> mRasterStates1;
	CRITICAL_SECTION mRasterStatesCS;
	CRITICAL_SECTION mRasterStatesCS1;

	void UpdateCBParams();

	CRITICAL_SECTION mHudRTVDescsCS;
	std::unordered_map<HudRTVDesc, UINT> mHudRTVDescs;
	UINT *mHudMostUsedHudRTVDescCount;
	HudRTVDesc mHudMostUsedHudRTVDesc;

	ID3D11Texture2D* mHudTex;
	ID3D11ShaderResourceView* mHudSRV;
	ID3D11RenderTargetView* mHudRTV;
	bool mCreateHudTex;
	ID3D11BlendState* mHudBS;

	HRESULT CreateNonFixedVertexShader(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage* pClassLinkage, ID3D11VertexShader** ppShader, int vPosReg, int maxReg, bool containsRTArrayIndex, bool containsUAV2D);
	HRESULT CreateNonFixedDomainShader(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage* pClassLinkage, ID3D11DomainShader** ppShader, int vPosReg, int maxReg, bool containsRTArrayIndex, bool containsUAV2D);
	HRESULT CreateNonFixedPixelShader(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage* pClassLinkage, ID3D11PixelShader** ppShader, bool containsUAV2D);
	HRESULT CreateNonFixedHullShader(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage* pClassLinkage, ID3D11HullShader** ppShader, bool containsUAV2D);
	HRESULT CreateNonFixedComputeShader(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage* pClassLinkage, ID3D11ComputeShader** ppShader, bool containsUAV2D);
	HRESULT CreateNonFixedGeometryShader(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength,
		ID3D11ClassLinkage* pClassLinkage, ID3D11GeometryShader** ppShader, int vPosReg, int maxReg, bool containsRTArrayIndex, bool containsUAV2D);

	HRESULT CreateHudVertexShader(UINT64 hash, std::unordered_map<MatrixBinding, MatrixInfo> &matrices, const void* pOrigShaderBytecode, SIZE_T origBytecodeLength, int maxReg, bool contains2DUAV, int vPosReg, int maxInputReg, PosMatrixRelAddress posMatrixRelAddress, ID3D11ClassLinkage * pClassLinkage, ID3D11VertexShader **pphud_vertex_shader, ID3DBlob** ppHudBytecode);

	//std::unordered_map<std::pair<UINT, UINT>, HudDepthTex, pair_hash> mHudDepthStencilGameRes;
	//std::unordered_map<std::pair<UINT, UINT>, HudDepthTex, pair_hash> mHudDepthStencilBackBuffer;
	//HudDepthTex mHudDepthStencilBackBuffer;
	
	/*CRITICAL_SECTION mHudDepthBuffersCS;
	std::unordered_map<HackerTexture2D*, int> mHudDepthBuffers;
	HackerTexture2D* mHudDepthBuffer;
	int mMaxHudDepthBufferCount;*/

	template <class ID3D11Shader,
		HRESULT(HackerDeviceDirectMode::* CreateOriginalShader)(UINT64 hash, const void* pShaderBytecode, SIZE_T BytecodeLength,
			ID3D11ClassLinkage* pClassLinkage, ID3D11Shader** ppShader, std::vector<UINT>* boundResources, std::vector<std::pair<UINT, UAVAccess>>* uavs)>
		ID3D11Shader* KeepOriginalShader(UINT64 hash, ShaderOverride* pShaderOverride, const wchar_t* shaderType,
			const void* pShaderBytecode, SIZE_T BytecodeLength, ID3D11ClassLinkage* pClassLinkage, std::vector<UINT>** boundResources, std::vector<std::pair<UINT, UAVAccess>>** uavs);
	
	bool PossibleGameResDepthStencilCreatedAspectRatio(UINT Height, UINT Width);
	void PossibleGameResDepthStencilDeleted(UINT Height, UINT Width);
	void ReverseStereoBlit(ID3D11Resource* dst_resource, ID3D11Resource* src_resource, CommandListState<HackerDeviceDirectMode, HackerContextDirectMode>* state);
	//ID3D11ShaderResourceView* stereoParamSRV() override;
	//ID3D11Resource* stereoParamsRes() override;
	//HRESULT CreateStereoParamResources();
	void Create3DMigotoResources();

	float nearest_w;
	ID3D11Buffer* matrix_copied_buffer;

	//ID3D11Buffer* last_working_matrix_copied_buffer;
	//ID3D11UnorderedAccessView* last_working_matrix_copied_buffer_uav;

	//ID3D11Buffer* matrix_copied_buffer_staging;
	//ID3D11Buffer* matrix_copied_constant_buffer;
	//DirectX::XMFLOAT4X4 copied_f4x4;
	//HackerVertexShader* copied_matrix_vs;
	//HackerVertexShader* copied_matrix_result_vs;
	UINT64 copied_matrix_vs_hash;
	UINT64 copied_matrix_result_vs_hash;
	std::unordered_set<UINT64> skip_next_copied_matrix_vs_hashes;

	CRITICAL_SECTION copied_matrix_cs;
	int copied_matrix_strictness;
	float matrix_near_plane;

	void UpdateAutoConvParams();

	EyeBufferPair left_right;
	EyeBufferPair right_left;
	EyeBufferPair mono_left_right;
	EyeBufferPair mono_right_left;

	DispatchEyeBufferPair mono_left_right_cb;
	DispatchEyeBufferPair mono_right_left_cb;

	bool sliEnabled;
	NV_GET_CURRENT_SLI_STATE sliState;
	bool afrSpecific;


	bool depthFunc(D3D11_COMPARISON_FUNC func);
	D3D11_COMPARISON_FUNC _depthFunc;

	void DMWritePatchFailure(ID3DBlob *pBytecode, const wchar_t *fullName);
	void DMWritePatchFailure(string* asmText, const wchar_t* fullName);
	void writeToShaderFixes(const wchar_t *file, ShaderByteCode* pBytecode, SIZE_T bytecodeSize, const wchar_t* shaderType, FILETIME* pFileTime, bool hlsl);
	
	bool mDMMappedStereoEnabled;
	float mDMMappedConvergence;
	float mDMMappedSeparation;
	float mDMMappedPrevSeparation;
	float mDMMappedPrevConvergence;
	float mDMMappedNearestW;
	float mDMMappedHudOffset;
	
	ID3D11VertexShader *mFullscreenQuadVS;
	ID3D11PixelShader *mSamplePS;
	//ID3D11VertexShader *mSbstnbinterlacedVS;

	//ID3D11PixelShader *mtnbPS;
	//ID3D11PixelShader *mtnbscaledPS;

	ID3D11ComputeShader *mtnbscaledCS;
	ID3D11PixelShader* mScaleFromArrayTNBPS;

	ID3D11ComputeShader* msbsscaledCS;
	ID3D11PixelShader* mScaleFromArraySBSPS;

	ID3D11PixelShader* mScaleFromArrayTNBPS3DV;
	ID3D11PixelShader* mScaleFromArraySBSPS3DV;

	ID3D11ComputeShader* mtnbscaledCS3DV;
	ID3D11ComputeShader* msbsscaledCS3DV;

	ID3D11PixelShader* mScaleFromArrayTNBReversedPS;
	ID3D11PixelShader* mScaleFromArrayTNBReversedPS3DV;
	ID3D11PixelShader* mScaleFromArraySBSReversedPS;
	ID3D11PixelShader* mScaleFromArraySBSReversedPS3DV;

	ID3D11PixelShader* mScaleFromArrayInterlacedPS;
	ID3D11PixelShader* mScaleFromArrayInterlacedPS3DV;

	ID3D11PixelShader* mScaleFromArrayInterlacedReversedPS;
	ID3D11PixelShader* mScaleFromArrayInterlacedReversedPS3DV;

	ID3D11ComputeShader* mtnbreversedscaledCS;
	ID3D11ComputeShader* msbsreversedscaledCS;
	ID3D11ComputeShader* mtnbreversedscaledCS3DV;
	ID3D11ComputeShader* msbsreversedscaledCS3DV;

	ID3D11ComputeShader* minterlacedscaledCS;
	ID3D11ComputeShader* minterlacedscaledCS3DV;

	ID3D11ComputeShader* minterlacedreversedscaledCS;
	ID3D11ComputeShader* minterlacedreversedscaledCS3DV;

	ID3D11PixelShader* mScaleFromArrayCheckerboardPS;
	ID3D11PixelShader* mScaleFromArrayCheckerboardPS3DV;
	ID3D11PixelShader* mScaleFromArrayCheckerboardReversedPS;
	ID3D11PixelShader* mScaleFromArrayCheckerboardReversedPS3DV;

	ID3D11ComputeShader* mcheckerboardscaledCS;
	ID3D11ComputeShader* mcheckerboardreversedscaledCS;
	ID3D11ComputeShader* mcheckerboardscaledCS3DV;
	ID3D11ComputeShader* mcheckerboardreversedscaledCS3DV;
	//ID3D11PixelShader *mtnbreversedPS;
	//ID3D11PixelShader *msbsPS;
	//ID3D11PixelShader *msbsreversedPS;
	//ID3D11PixelShader *minterlacedPS;
	//ID3D11PixelShader *minterlacedreversedPS;

	//ID3D11PixelShader *mtnbMSPS;
	//ID3D11PixelShader *mtnbscaledMSPS;
	//ID3D11PixelShader *mtnbreversedMSPS;
	//ID3D11PixelShader *msbsMSPS;
	//ID3D11PixelShader *msbsreversedMSPS;
	//ID3D11PixelShader *minterlacedMSPS;
	//ID3D11PixelShader *minterlacedreversedMSPS;
	ID3D11PixelShader *mArrayToDoubleWidthPS;
	ID3D11PixelShader *mArrayToDoubleWidthMSPS;
	ID3D11PixelShader* mArrayToDoubleWidthPS3DV;
	ID3D11PixelShader* mArrayToDoubleWidthMSPS3DV;

	ID3D11VertexShader *mScaleVS;
	ID3D11PixelShader *mScalePS;

	ID3D11PixelShader *mAutoConvergenceDownscale;
	ID3D11PixelShader *mAutoConvergenceDownscaleHalfMax;
	ID3D11PixelShader* mAutoConvergenceDownscaleHalfMaxUAV;
	ID3D11PixelShader* mAutoConvergenceAutoHudUAV;
	ID3D11PixelShader* mAutoConvergenceUAV;

	ID3D11ComputeShader* mUpdateSep;
	ID3D11ComputeShader* mUpdateStereoParams;
	ID3D11ComputeShader* mUpdateStereoParamsNearestW;
	ID3D11ComputeShader* mUpdateConv;

	ID3D11ComputeShader* mAutoConvergenceUAVMinCS_32_16;
	ID3D11ComputeShader* mAutoConvergenceUAVMaxCS_32_16;
	ID3D11ComputeShader* mAutoConvergenceUAVMinCS_4_2;
	ID3D11ComputeShader* mAutoConvergenceUAVMaxCS_4_2;

	ID3D11PixelShader *mNearestWPS;
	//ID3D11PixelShader* mNearestWAutoHudPS;

	ID3D11PixelShader* mNearestWUAVPS;
	ID3D11PixelShader* mNearestWAutoHudUAVPS;

	ID3D11RenderTargetView *mRealBackBufferRenderTargetView;
	ID3D11ShaderResourceView *mFakeBackBufferShaderResourceViewLeft;
	ID3D11ShaderResourceView *mFakeBackBufferShaderResourceViewRight;
	ID3D11ShaderResourceView *mFakeBackBufferShaderResourceView;

	ID3D11RenderTargetView *mOverlayRTVLeft;
	ID3D11RenderTargetView* mOverlayRTVRight;
	ID3D11UnorderedAccessView *mRealBackBufferUnorderedAccessView;
	ID3D11SamplerState *mLinearSampler;

	ID3D11Texture2D *mRealBackBuffer;

	//UINT migotoResourceCount;

	//float current_time;
	float prev_time;
	float new_convergence;
	float scale;
	float user_popout_bias;
	DirectX::XMFLOAT4 last_calculated_convergence;
	float user_convergence_delta;
	bool judder;
	float judder_time;
	bool staging;

	float new_auto_hud_offset;
	float hud_offset;
	float avg_nearest_w_count;
	float avg_nearest_w_sum;

	CRITICAL_SECTION csAutoPatchVS;
	CRITICAL_SECTION csAutoPatchGS;
	CRITICAL_SECTION csAutoPatchHS;
	CRITICAL_SECTION csAutoPatchDS;
	std::unordered_map<std::size_t, ID3D11PixelShader*> mAutoPatchVS;
	std::unordered_map<std::size_t, ID3D11GeometryShader*> mAutoPatchGS;
	std::unordered_map<std::size_t, ID3D11HullShader*> mAutoPatchHS;
	std::unordered_map<std::size_t, ID3D11DomainShader*> mAutoPatchDS;

	CRITICAL_SECTION csAutoScissorDeferredPS;
	std::unordered_map<std::size_t, ID3D11PixelShader*> mAAutoScissorDeferredPS;

	CRITICAL_SECTION csAutoScissorVS;
	CRITICAL_SECTION csAutoScissorPS;
	CRITICAL_SECTION csAutoScissorGS;
	CRITICAL_SECTION csAutoScissorHS;
	CRITICAL_SECTION csAutoScissorDS;
	std::unordered_map<std::size_t, ID3D11PixelShader*> mAutoScissorVS;
	std::unordered_map<std::size_t, ID3D11PixelShader*> mAutoScissorPS;
	std::unordered_map<std::size_t, ID3D11GeometryShader*> mAutoScissorGS;
	std::unordered_map<std::size_t, ID3D11HullShader*> mAutoScissorHS;
	std::unordered_map<std::size_t, ID3D11DomainShader*> mAutoScissorDS;

	//bool prev_auto_convergence_enabled;
	void cacheBytecode(char *pCode, SIZE_T &pCodeSize, wchar_t *fullpath);
	template<class ID3D11Shader,
			HRESULT(__stdcall ID3D11Device::*OrigCreateShader)(THIS_
				__in const void *pShaderBytecode,
				__in SIZE_T BytecodeLength,
				__in_opt ID3D11ClassLinkage *pClassLinkage,
				__out_opt ID3D11Shader **ppShader)>
	void loadDeferredAutoScissorBytecode(char *pCode, SIZE_T pCodeSize, UINT64 shaderHash, std::size_t signatureHash, std::unordered_map<std::size_t, ID3D11Shader*> *pAutoScissorMap, std::unordered_map<std::size_t, std::unordered_map<std::size_t, ID3DBlob*>> *pAutoScissorBytecodeMap);

	void uav_desc(D3D11_TEXTURE2D_DESC *pOrigResDesc, const D3D11_UNORDERED_ACCESS_VIEW_DESC* pDesc, D3D11_UNORDERED_ACCESS_VIEW_DESC* pOrigDesc, const D3D11_UNORDERED_ACCESS_VIEW_DESC** ppNewDesc, D3D11_UNORDERED_ACCESS_VIEW_DESC* pNewDesc, bool typeless_back_buffer);
	D3D11_RENDER_TARGET_VIEW_DESC rtv_desc(const D3D11_RENDER_TARGET_VIEW_DESC *pDesc, HackerResource *pHackerRes);
	D3D11_DEPTH_STENCIL_VIEW_DESC dsv_desc(const D3D11_DEPTH_STENCIL_VIEW_DESC *pDesc, HackerResource*pHackerRes);
	//D3D11_UNORDERED_ACCESS_VIEW_DESC uav_desc(const D3D11_UNORDERED_ACCESS_VIEW_DESC *pDesc, HackerResource * pHackerRes);
	bool ShaderReplacementRegEx(const void * pBytecode, SIZE_T byteCodeLength, UINT64 hash, ShaderOverride **ppShaderOverride, const wchar_t *shaderType, std::string *shader_model, std::wstring *pInfoText, vector<byte> *pPatched_bytecode, bool *pAll_dm, ShaderRegexCache *pCacheRes, Geo11GPShaderCaches* pShaderCache);
	bool ShaderReplacementRegExAsync(const void* pBytecode, SIZE_T byteCodeLength, UINT64 hash, ShaderOverride** ppShaderOverride, const wchar_t* shaderType, std::string* shader_model, std::wstring* pInfoText, vector<byte>* pPatched_bytecode, bool* pAll_dm, ShaderRegexCache* pCacheRes, std::vector<UINT64> *pInProcess,  bool *deferred_replacement_async_posted, Geo11GPShaderCaches* pShaderCache);
	void ShaderReplacementRegExAsync(const void* pBytecode, SIZE_T byteCodeLength, UINT64 hash, const wchar_t* shaderType, std::vector<UINT64>* pInProcess, Geo11GPShaderCaches* pShaderCache);
	void ShaderReplacementRegExAsyncCompute(const void* pBytecode, SIZE_T byteCodeLength, UINT64 hash, std::vector<UINT64>* pInProcess,  Geo11GPShaderCaches* pShaderCache);
	void ShaderReplacementRegExAsyncRasterizer(const void* pBytecode, SIZE_T byteCodeLength, UINT64 hash, const wchar_t* shaderType, std::vector<UINT64>* pInProcess,  int maxReg, int vPosReg, bool containsRTArrayIndex, int cbNumber, Geo11GPShaderCaches* pShaderCache);
	//bool ShaderReplacementRegExAsyncCompute(const void* pBytecode, SIZE_T byteCodeLength, UINT64 hash, ShaderOverride** ppShaderOverride, const wchar_t* shaderType, std::string* shader_model, std::wstring* pInfoText, vector<byte>* pPatched_bytecode, bool* pAll_dm, ShaderRegexCache* pCacheRes, std::vector<UINT64>* pInProcess);

	ID3D11Buffer* mono_right;
	ID3D11Buffer* mono_left;
	ID3D11Buffer* right;
	ID3D11Buffer* left;
	ID3D11Buffer* buffers_staging;

	ID3D11Buffer* mono_right_cb;
	ID3D11Buffer* mono_left_cb;
	bool mono_cb_dirty;
	ID3D11Buffer* lastUpdatedBuf;

	ID3D11ShaderResourceView* monoRightSRV;
	ID3D11ShaderResourceView* monoLeftSRV;
	ID3D11ShaderResourceView* rightSRV;
	ID3D11ShaderResourceView* leftSRV;
	ID3D11Buffer *auto_convergence_buf;
	ID3D11Buffer *auto_convergence_staging_buf;
	ID3D11RenderTargetView *auto_convergence_rtv;
	ID3D11Buffer* nearest_w_uav_buf;
	ID3D11Buffer* auto_convergence_uav_buf;
	ID3D11Buffer* auto_convergence_uav_cpu_buf;
	ID3D11Buffer* auto_convergence_uav_gpu_buf;
	ID3D11Buffer* auto_convergence_uav_gpu_update_buf;
	ID3D11Buffer* auto_convergence_uav_staging_buf;
	ID3D11Buffer* nearest_w_uav_staging_buf;

	ID3D11Buffer* auto_convergence_uav_result_buf;
	ID3D11UnorderedAccessView* auto_convergence_uav_result;
	ID3D11Buffer* auto_convergence_uav_result_staging_buf;

	ID3D11Buffer* update_sep_buf;
	ID3D11Buffer* update_stereoparams_buf;
	ID3D11Buffer* update_stereoparams_nearestw_buf;
	ID3D11Buffer* update_conv_buf;

	ID3D11UnorderedAccessView* auto_convergence_uav_gpu_uav;
	ID3D11UnorderedAccessView* auto_convergence_uav;

	ID3D11Buffer *depth_info_params_buf;
	ID3D11Buffer *depth_input_buf;
	//ID3D11UnorderedAccessView *depth_input_uav;

	ID3D11UnorderedAccessView* auto_convergence_cs_uav;
	ID3D11RenderTargetView* auto_convergence_cs_rtv;
	ID3D11ShaderResourceView* auto_convergence_cs_srv;
	ID3D11Texture2D* auto_convergence_downscale128_cs;

	ID3D11Texture2D* auto_convergence_cs_4_2;
	ID3D11UnorderedAccessView* auto_convergence_cs_4_2_uav;
	
	ID3D11Texture2D *auto_convergence_downscale128;
	ID3D11Texture2D *auto_convergence_downscale64;
	ID3D11Texture2D *auto_convergence_downscale32;
	ID3D11Texture2D *auto_convergence_downscale16;
	ID3D11Texture2D *auto_convergence_downscale8;
	ID3D11Texture2D *auto_convergence_downscale4;
	ID3D11Texture2D *auto_convergence_downscale2;
	ID3D11Texture2D *auto_convergence_downscale1;

	ID3D11ShaderResourceView *auto_convergence_downscale128_srv;
	ID3D11ShaderResourceView *auto_convergence_downscale64_srv;
	ID3D11ShaderResourceView *auto_convergence_downscale32_srv;
	ID3D11ShaderResourceView *auto_convergence_downscale16_srv;
	ID3D11ShaderResourceView *auto_convergence_downscale8_srv;
	ID3D11ShaderResourceView *auto_convergence_downscale4_srv;
	ID3D11ShaderResourceView *auto_convergence_downscale2_srv;
	ID3D11ShaderResourceView *auto_convergence_downscale1_srv;

	ID3D11RenderTargetView *auto_convergence_downscale128_rtv;
	ID3D11RenderTargetView *auto_convergence_downscale64_rtv;
	ID3D11RenderTargetView *auto_convergence_downscale32_rtv;
	ID3D11RenderTargetView *auto_convergence_downscale16_rtv;
	ID3D11RenderTargetView *auto_convergence_downscale8_rtv;
	ID3D11RenderTargetView *auto_convergence_downscale4_rtv;
	ID3D11RenderTargetView *auto_convergence_downscale2_rtv;
	ID3D11RenderTargetView *auto_convergence_downscale1_rtv;
	
	CRITICAL_SECTION csDepthSources;
	std::vector<HackerTexture2D*> depth_sources;
	UINT prev_clear_count;
	UINT best_clear_count;
	UINT clear_index;
	UINT next_preserve_index;
	UINT preserve_index;
	CRITICAL_SECTION preserve_clear_cs;
	CRITICAL_SECTION stats_cs;
	bool preserve_depth_buffers;

	UINT depth_clear_index_override;
	void DetectDepthBuffer(bool *detect_ran, bool *changed);
	void DepthBufferPostCommandList(bool detect_ran, bool changed);
	bool DepthBufferCopy(HackerTexture2D *depthBuffer);
	ID3D11ComputeShader *mResolveShaderMin;
	ID3D11ComputeShader *mResolveShaderMax;
	ID3D11ComputeShader *mResolveShaderArrayMin;
	ID3D11ComputeShader *mResolveShaderArrayMax;

	ID3D11ComputeShader* mResolveShaderAvg;
	ID3D11ComputeShader* mResolveShaderArrayAvg;

	//ID3D11ComputeShader* mResolveShaderMin2;
	//ID3D11ComputeShader* mResolveShaderMax2;
	//ID3D11ComputeShader* mResolveShaderArrayMin2;
	//ID3D11ComputeShader* mResolveShaderArrayMax2;

	ID3D11ComputeShader* mResolveShaderAvg2;
	ID3D11ComputeShader* mResolveShaderArrayAvg2;

	//ID3D11ComputeShader* mResolveShaderMin3;
	//ID3D11ComputeShader* mResolveShaderMax3;
	//ID3D11ComputeShader* mResolveShaderArrayMin3;
	//ID3D11ComputeShader* mResolveShaderArrayMax3;

	ID3D11ComputeShader* mResolveShaderAvg3;
	ID3D11ComputeShader* mResolveShaderArrayAvg3;

	//ID3D11ComputeShader* mResolveShaderMin4;
	//ID3D11ComputeShader* mResolveShaderMax4;
	//ID3D11ComputeShader* mResolveShaderArrayMin4;
	//ID3D11ComputeShader* mResolveShaderArrayMax4;

	ID3D11ComputeShader* mResolveShaderAvg4;
	ID3D11ComputeShader* mResolveShaderArrayAvg4;

	void ProcessResources();

	CRITICAL_SECTION mCSPossiblyStereoResources;
	std::vector<HackerResource*> mPossiblyStereoResources;
	void ProcessPossiblyStereoResources();

	CRITICAL_SECTION mCSDeferredPossibleDepthBuffers;
	std::vector<HackerTexture2D*> mDeferredPossibleDepthBuffers;
	void ProcessDeferredPossibleDepthBuffers();

	bool IsPossibleDepthBuffer(HackerTexture2D *pHackerTex);
	//void CreateResolveViews(D3D11_TEXTURE2D_DESC* pDesc, ID3D11Texture2D* src, ID3D11Texture2D* dst, ID3D11ShaderResourceView** pMSAAResourceView, ID3D11UnorderedAccessView** pResolvedResourceView);
	//void ResolveTex2DMin(D3D11_TEXTURE2D_DESC *pDesc,  ID3D11ShaderResourceView* pMSAAResourceView, ID3D11UnorderedAccessView* pResolvedResourceView);
	//void ResolveTex2DMax(D3D11_TEXTURE2D_DESC* pDesc, ID3D11ShaderResourceView* pMSAAResourceView, ID3D11UnorderedAccessView* pResolvedResourceView);

	ID3D11Buffer *matrix_copied_buffer_info;
	bool matrix_copied_buffer_dp4;
	bool matrix_buffer_copied_this_frame;
	MatrixBinding matrix_copied;
	//CRITICAL_SECTION matrix_buffer_cs;

	void copy_matrix_buffer(MatrixBinding *pBinding, bool DP4, HackerContextDirectMode *pContext);
	CRITICAL_SECTION matrices_cs;
	std::unordered_map<std::string, UINT> m_matrices;
	std::string m_most_used_matrix;
	UINT m_most_used_matrix_count;
	void ShaderAnalyzer(const void* pShaderBytecode, SIZE_T BytecodeLength, std::unordered_map<MatrixBinding, MatrixInfo>* pMatrices, std::unordered_map<std::pair<uint32_t, uint32_t>, MatrixDef, pair_hash>* pMatrixDefs, std::vector<uint32_t>* pCBsPossibleMatricesRelAddress, PosMatrixRelAddress* pPosMatrixRelAddress, bool* pVPosXYScaled, MatrixBinding* pPosMatrix, MatrixInfo* pPosMatrixInfo, bool* pPosMatrixDP4, bool* pPosMatrixStandardPattern, bool* pPosMatrixFound, std::vector<UINT>* pBoundTextures = nullptr, std::vector<std::pair<UINT, UAVAccess>>* pUAVs = nullptr, bool *pContains2DUAV = nullptr, std::vector<output_param>* pOutput_signature = nullptr, int* pOutputVPosReg = nullptr, int* pOutputVPosIndex = nullptr, int* pOutputMaxReg = nullptr, bool* pContainsRTArrayIndex = nullptr, int* pInputMaxReg = nullptr);

	HackerDeviceDirectMode(ID3D11Device1 *pDevice1, ID3D11DeviceContext1 *pContext1, UINT UAVSlotCount);
	HackerDeviceDirectModeProxy* mDeviceProxy;
	//HackerContextDirectModeProxy* mContextProxy;

	void SetHackerContext(HackerContextDirectMode *pHackerContext);
	void SetHackerSwapChain(HackerSwapChainDirectMode *pHackerSwapChain);

	HackerContextDirectMode* GetHackerContext();
	HackerSwapChainDirectMode* GetHackerSwapChain();
	//ID3D11Device1* GetPossiblyHookedOrigDevice1();
//	ID3D11Device1* GetPassThroughOrigDevice1();
//	ID3D11DeviceContext1* GetPossiblyHookedOrigContext1();
//	ID3D11DeviceContext1* GetPassThroughOrigContext1();
//	IUnknown* GetIUnknown();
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
		_Out_opt_  ID3D11VertexShader** ppVertexShader, bool patch, const wchar_t* fileName, FILETIME* pFileTime, bool hlsl);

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
		_Out_opt_  ID3D11ComputeShader** ppComputeShader, bool patch, const wchar_t *fileName, FILETIME* pFileTime, bool hlsl);
};

