//#pragma once
//#include "HackerTexture.h"
//#include "HackerContext.h"
//#include "HookedResource.h"
//DEFINE_GUID(IID_HackerTexture,
//	0x2b14cd85, 0xc04e, 0x4235, 0x86, 0x17, 0x58, 0x98, 0x88, 0x66, 0xa0, 0xb6);
//enum RenderTargetStereoMode		
//{
//	Array,
//	Duplication
//};
#include <d3d11.h>
//used for dlss - if we can't get geo-11 compatible with dlss, could at least use this to tell the user to switch it off
static const GUID Unknown_uuid = {
	0x79d2046c, 0x22ef, 0x451b, {0x9e, 0x74, 0x22, 0x45, 0xd9, 0xc7, 0x60, 0xea} };
#include "HackerResource.h"
class HackerShaderResourceView;
class HackerTexture2D : public ID3D11Texture2D, public HackerResource
{
private:
	D3D11_COMPARISON_FUNC _last_depth_func;
	D3D11_COMPARISON_FUNC _depth_func;
	//bool m_is_stereo;

	//UINT mBoundCount;
	//bool mZeroRef;
	
	//bool m_is_shader_resource;
	//ID3D11Texture1D *m_stereo_marker;
	//bool _dm_game_3dvision_fix_stereo_sig;
	//SurfaceCreateMode mCreateMode;
public:
	//bool containsHud;
	//bool hudInput;
	void Delete();
	//bool possibleDepthBuffer;
	//void Bound();
	//void Unbound();
	bool possibleGameResolution;
	bool typeless_back_buffer;

	//RenderTargetStereoMode m_rt_stereo_mode;
	//bool mStereoRecreate;
	//void StereoRecreate(bool deferred_stereo);

	//UINT mip_levels;
	//bool dirty;
	//ID3D11Texture2D *m_intermediate_resolve;
	//ID3D11Texture2D *m_resolved;
	//bool is_stereo();
	//bool is_shader_resource();
	//UINT orig_array_size;

	//ID3D11Texture2D* get(Eye eye);
	//ID3D11Texture2D* get_right();

	//bool unknown_game_res_possibly_stereo;

	ID3D11Texture2D *mOrigTexture2D;
	ID3D11Texture2D *mRightTexture2D;
	//HackerDevice *mHackerDevice;
	D3D11_TEXTURE2D_DESC orig_desc;
	D3D11_TEXTURE2D_DESC new_desc;
	//UINT subresouce_count;
	//void append_stereo_marker();
	//ID3D11Texture2D* get(Eye eye);
	//ID3D11Texture2D* left_eye();
	//ID3D11Texture2D* right_eye();
	HackerTexture2D(ID3D11Texture2D *pOrigTexture2D, HackerDeviceDirectMode*pHackerDevice, const D3D11_TEXTURE2D_DESC * pOrigDesc, const D3D11_TEXTURE2D_DESC * pNewDesc, RenderTargetStereoMode rt_stereo_mode, bool is_stereo, ID3D11Texture2D *pRightTexture2D, bool stereoAllowed = true, bool possibleGameResolution = false, bool dm_game_3dvision_fix_stereo_sig = false);// , bool stereoRecreate);// , bool unknown_game_res_possibly_stereo);// , bool is_stereo);// , bool shader_resource);// , const D3D11_TEXTURE2D_DESC * pDesc = nullptr, const D3D11_SUBRESOURCE_DATA *pInitialData = nullptr);

	//bool is_stereo();



	//std::vector<HackerRenderTargetView*> rtvs;
	//std::vector<HackerDepthStencilView*> dsvs;
	//std::vector<HackerUnorderedAccessView*> uavs;
	//std::vector<HackerShaderResourceView*> srvs;

	HRESULT STDMETHODCALLTYPE QueryInterface(
		/* [in] */ REFIID riid,
		/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject);

	ULONG STDMETHODCALLTYPE AddRef(void);

	ULONG STDMETHODCALLTYPE Release(void);

	void STDMETHODCALLTYPE GetDevice(
		/* [annotation] */
		_Outptr_  ID3D11Device **ppDevice);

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

	void STDMETHODCALLTYPE GetType(
		/* [annotation] */
		_Out_  D3D11_RESOURCE_DIMENSION *pResourceDimension);

	void STDMETHODCALLTYPE SetEvictionPriority(
		/* [annotation] */
		_In_  UINT EvictionPriority);

	UINT STDMETHODCALLTYPE GetEvictionPriority(void);

	void STDMETHODCALLTYPE GetDesc(
		/* [annotation] */
		_Out_  D3D11_TEXTURE2D_DESC *pDesc);

	void deferred_stereoize(HackerContextDirectMode* pContext) override;
	//HRESULT CreateUnorderedAccessView(const D3D11_UNORDERED_ACCESS_VIEW_DESC* pDesc, ID3D11UnorderedAccessView** ppUAV, ID3D11UnorderedAccessView** ppUAVLeft, ID3D11UnorderedAccessView** ppsUAVRight) override;
	HRESULT CreateUnorderedAccessView(const D3D11_UNORDERED_ACCESS_VIEW_DESC* pDesc, ID3D11UnorderedAccessView** ppUAV, ID3D11UnorderedAccessView** ppUAVRight, D3D11_UNORDERED_ACCESS_VIEW_DESC* pOrigDesc) override;
	HRESULT CreateRenderTargetView(const D3D11_RENDER_TARGET_VIEW_DESC** ppDesc, D3D11_RENDER_TARGET_VIEW_DESC* pNewDesc, ID3D11RenderTargetView** ppRTV, ID3D11RenderTargetView** ppRTVLeft, ID3D11RenderTargetView** ppRTVRight) override;
	HRESULT CreateDepthStencilView(const D3D11_DEPTH_STENCIL_VIEW_DESC** ppDesc, D3D11_DEPTH_STENCIL_VIEW_DESC* pNewDesc, ID3D11DepthStencilView** ppDSV, ID3D11DepthStencilView** ppDSVLeft, ID3D11DepthStencilView** ppDSVRight) override;
	void CreateShaderResourceView(const D3D11_SHADER_RESOURCE_VIEW_DESC** ppDesc, D3D11_SHADER_RESOURCE_VIEW_DESC* pNewDesc, ID3D11Resource** ppOrigResource, ID3D11ShaderResourceView** ppSRVRight, D3D11_SHADER_RESOURCE_VIEW_DESC* pRightDesc) override;
	//bool possibleDepthBuffer() override;
	//HackerTexture2D* hackerTexture2D() override;

	//ID3D11Resource* origResource() override;
	//ID3D11Resource* rightResource() override;

	//ID3D11Resource* wrappedRealResource() override;

	//bool dm_game_3dvision_fix_stereo_sig() override;

	//bool stereoAllowed override;
	//bool deferredViews() override;

	CRITICAL_SECTION multiple_depth_funcs_cs;
	//void deferred_stereoize();
	//void stereoize();
	D3D11_COMPARISON_FUNC last_calculated_depth_func;
	D3D11_COMPARISON_FUNC depth_func();
	//ULONG bound_count;
	//bool possible_depth_buffer;
	depth_source_info depth_info;
	//D3D11_COMPARISON_FUNC last_depth_func;
	//std::unordered_map<D3D11_COMPARISON_FUNC, draw_stats> multiple_depth_funcs_stats;
	bool multiple_depth_funcs;
	bool multiple_depth_funcs_next_frame;
	bool depth_func_this_frame;
	//UINT current_clear_index;
	//UINT width, height;
	//bool depth_buffer_multisampled;
	//bool depth_buffer_resolved_by_game_this_frame;
	bool depth_buffer_copied_by_game_this_frame;
	bool depth_buffer_copied_this_frame;
	bool depth_buffer_copied_this_frame_gameres;
	bool depth_buffer_preserved_this_frame;
	//bool depth_buffer_preserved;
	//D3D11_TEXTURE2D_DESC tex_desc;
	D3D11_SHADER_RESOURCE_VIEW_DESC shader_res_desc;
	//bool depth_buffer_preserved_this_frame;
	//bool depth_buffer_direct_sample;
	ID3D11UnorderedAccessView *depth_buffer_resolved_unordered_access_view;
	ID3D11Texture2D *depth_buffer_resolved;
	//ID3D11ShaderResourceView *depth_buffer_resolved_shader_resource;
	ID3D11Texture2D *depth_buffer_shader_resource;
	ID3D11ShaderResourceView *depth_buffer_shader_resource_view;

	ID3D11Texture2D* depth_buffer_shader_resource_gameres;
	ID3D11ShaderResourceView* depth_buffer_shader_resource_view_gameres;

	ID3D11ShaderResourceView *depth_buffer_to_resolve_shader_resource;
	ID3D11Texture2D *depth_buffer_to_resolve;
	void depthBufferCleanUp();

	//ID3D11DepthStencilView *depth_buffer_replacement;
	//ID3D11Texture2D *depth_buffer_resolved_by_game;
	ID3D11Texture2D *depth_buffer_copied_by_game;
	ID3D11ShaderResourceView *depth_buffer_copied_by_game_shader_resource;
	ID3D11ShaderResourceView *last_depth_buffer_copied_by_game_shader_resource;

	//HackerTexture2D* hacker_depth_buffer_copied_by_game;
	//HackerTexture2D* hacker_depth_buffer_shader_resource;
	//HackerShaderResourceView* hacker_depth_buffer_copied_by_game_shader_resource;
	//HackerShaderResourceView* hacker_depth_buffer_shader_resource_view;
	

	//D3D11_COMPARISON_FUNC depth_func;

	//void CopyDepthBuffer();
	void GetDepthBufferSRV(ID3D11ShaderResourceView **ppResourceView, void (HackerContextDirectMode::*ResolveTex2D)(ID3D11ComputeShader*, ID3D11ShaderResourceView*, ID3D11UnorderedAccessView*, int, int));
	void GetDepthBufferResource(ID3D11Resource **ppResource);
	//void GetDepthBufferSRV(HackerShaderResourceView** ppResourceView);
	//void GetDepthBufferViewAndResource(ID3D11ShaderResourceView **ppResourceView, ID3D11Texture2D **ppTexture);
	//void GetDepthBufferViewAndResourceWrapper(HackerShaderResourceView** ppResourceView, HackerTexture2D** ppTexture);
	//void GetDepthBufferViewAndResource(ID3D11ShaderResourceView** ppResourceView, ID3D11Resource** ppTexture);
	void PreserveDepthBuffer(HackerContextDirectMode *pContext, void (HackerContextDirectMode::* ResolveTex2D)(ID3D11ComputeShader*, ID3D11ShaderResourceView*, ID3D11UnorderedAccessView*, int, int));

};

//class HackerBackBuffer : public HackerTexture2D
//{
//public:
//	ID3D11Texture2D *mOrigBackBuffer;
//
//	ID3D11RenderTargetView *mBackBufferRenderTargetView;
//	ID3D11ShaderResourceView *mBackBufferShaderResourceViewLeft;
//	ID3D11ShaderResourceView *mBackBufferShaderResourceViewRight;
//
//	//ID3D11Texture2D *mOrigBackBufferRight;
//	ID3D11RenderTargetView *mBackBufferRenderTargetViewRight;
//
//
//	HackerBackBuffer(ID3D11Texture2D *pOrigBuffer, ID3D11Texture2D *pOrigTexture2D, HackerDevice *pHackerDevice, const D3D11_TEXTURE2D_DESC * pOrigDesc, const D3D11_TEXTURE2D_DESC * pNewDesc);// , ID3D11Texture2D *pOrigBufferRight = nullptr);
//
//	//ULONG STDMETHODCALLTYPE Release(void);
//};

class HackerBackBuffer : public HackerTexture2D
{
public:
	HackerBackBuffer(ID3D11Texture2D* pOrigTexture2D, HackerDeviceDirectMode* pHackerDevice, const D3D11_TEXTURE2D_DESC* pOrigDesc, const D3D11_TEXTURE2D_DESC* pNewDesc);

	HRESULT STDMETHODCALLTYPE QueryInterface(
		/* [in] */ REFIID riid,
		/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR* __RPC_FAR* ppvObject);
	ULONG STDMETHODCALLTYPE AddRef(void);
	ULONG STDMETHODCALLTYPE Release(void);

	void ReleaseBackBuffer();
};

class HackerBackBuffer3DV : public HackerBackBuffer
{
public:
	HackerBackBuffer3DV(ID3D11Texture2D* pOrigTexture2D, HackerDeviceDirectMode* pHackerDevice, const D3D11_TEXTURE2D_DESC* pOrigDesc, const D3D11_TEXTURE2D_DESC* pNewDesc, ID3D11Texture2D* pRightTexture2D);
};