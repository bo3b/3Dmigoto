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
#include "HackerResource.h"
static bool stereo_rendertarget(const D3D11_TEXTURE2D_DESC *pDesc)
{
	//if (((pDesc->BindFlags & D3D11_BIND_RENDER_TARGET) || (pDesc->BindFlags & D3D11_BIND_DEPTH_STENCIL) || (pDesc->BindFlags & D3D11_BIND_UNORDERED_ACCESS)) && pDesc->Height >= (UINT)G->mResolutionInfo.height && pDesc->Width >= (UINT)G->mResolutionInfo.width)// && pDesc->Height != pDesc->Width)
	//if (((pDesc->BindFlags & D3D11_BIND_RENDER_TARGET) || (pDesc->BindFlags & D3D11_BIND_DEPTH_STENCIL) || (pDesc->BindFlags & D3D11_BIND_UNORDERED_ACCESS)) && pDesc->Height >= (UINT)G->mResolutionInfo.height && pDesc->Width >= (UINT)G->mResolutionInfo.width && pDesc->Height != pDesc->Width)
	//if (!(pDesc->BindFlags & D3D11_BIND_UNORDERED_ACCESS) && (((pDesc->BindFlags & D3D11_BIND_DEPTH_STENCIL)) && pDesc->Height >= (UINT)G->mResolutionInfo.height && pDesc->Width >= (UINT)G->mResolutionInfo.width && pDesc->Height != pDesc->Width))
	//if (((pDesc->BindFlags & D3D11_BIND_RENDER_TARGET) || (pDesc->BindFlags & D3D11_BIND_DEPTH_STENCIL) || (pDesc->BindFlags & D3D11_BIND_UNORDERED_ACCESS)) && ((((G->mResolutionInfo.width / G->mResolutionInfo.height) == (pDesc->Width / pDesc->Height)) && (G->mResolutionInfo.width / pDesc->Width <= 4)) || (pDesc->Height >= (UINT)G->mResolutionInfo.height && pDesc->Width >= (UINT)G->mResolutionInfo.width && pDesc->Height != pDesc->Width)))
	//if ((pDesc->BindFlags & D3D11_BIND_RENDER_TARGET) && pDesc->Height == (UINT)G->mResolutionInfo.height && pDesc->Width == (UINT)G->mResolutionInfo.width && pDesc->Height != pDesc->Width)
	//if ((((pDesc->BindFlags & D3D11_BIND_RENDER_TARGET) || (pDesc->BindFlags & D3D11_BIND_DEPTH_STENCIL) || (pDesc->BindFlags & D3D11_BIND_UNORDERED_ACCESS)) && (!(pDesc->BindFlags & D3D11_BIND_SHADER_RESOURCE) || ((pDesc->Height >= (UINT)G->mResolutionInfo.height && pDesc->Width >= (UINT)G->mResolutionInfo.width) && pDesc->Height != pDesc->Width))))
	//if ((((pDesc->BindFlags & D3D11_BIND_RENDER_TARGET) || (pDesc->BindFlags & D3D11_BIND_DEPTH_STENCIL) || (pDesc->BindFlags & D3D11_BIND_UNORDERED_ACCESS)) && (!(pDesc->BindFlags & D3D11_BIND_SHADER_RESOURCE) || pDesc->Height != pDesc->Width)))
	if (pDesc->Height >= (UINT)G->mResolutionInfo.height && pDesc->Width >= (UINT)G->mResolutionInfo.width && pDesc->Height != pDesc->Width && (pDesc->Height * 4) != pDesc->Width && (pDesc->Width * 4) != pDesc->Height)
		return true;
	return false;
}

class HackerTexture2D : public ID3D11Texture2D, public HackerResource
{
private:
	D3D11_COMPARISON_FUNC _last_depth_func;
	D3D11_COMPARISON_FUNC _depth_func;
	//bool m_is_stereo;

	//UINT mBoundCount;
	//bool mZeroRef;
	void Delete();
	//bool m_is_shader_resource;
	//ID3D11Texture1D *m_stereo_marker;
	//bool _dm_game_3dvision_fix_stereo_sig;
	SurfaceCreateMode mCreateMode;
public:
	
	//bool possibleDepthBuffer;
	//void Bound();
	//void Unbound();
	bool possibleGameResolution;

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
	HackerTexture2D(ID3D11Texture2D *pOrigTexture2D, HackerDeviceDirectMode*pHackerDevice, const D3D11_TEXTURE2D_DESC * pOrigDesc, const D3D11_TEXTURE2D_DESC * pNewDesc, RenderTargetStereoMode rt_stereo_mode, bool is_stereo, ID3D11Texture2D *pRightTexture2D, SurfaceCreateMode createMode, bool possibleGameResolution = false, bool dm_game_3dvision_fix_stereo_sig = false);// , bool stereoRecreate);// , bool unknown_game_res_possibly_stereo);// , bool is_stereo);// , bool shader_resource);// , const D3D11_TEXTURE2D_DESC * pDesc = nullptr, const D3D11_SUBRESOURCE_DATA *pInitialData = nullptr);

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

	void deferred_stereoize() override;
	//HRESULT CreateUnorderedAccessView(const D3D11_UNORDERED_ACCESS_VIEW_DESC* pDesc, ID3D11UnorderedAccessView** ppUAV, ID3D11UnorderedAccessView** ppUAVLeft, ID3D11UnorderedAccessView** ppsUAVRight) override;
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

	ID3D11ShaderResourceView *depth_buffer_to_resolve_shader_resource;
	ID3D11Texture2D *depth_buffer_to_resolve;
	void depthBufferCleanUp();

	//ID3D11DepthStencilView *depth_buffer_replacement;
	//ID3D11Texture2D *depth_buffer_resolved_by_game;
	ID3D11Texture2D *depth_buffer_copied_by_game;
	ID3D11ShaderResourceView *depth_buffer_copied_by_game_shader_resource;
	ID3D11ShaderResourceView *last_depth_buffer_copied_by_game_shader_resource;

	//D3D11_COMPARISON_FUNC depth_func;

	//void CopyDepthBuffer();
	void GetDepthBufferSRV(ID3D11ShaderResourceView **ppResourceView);
	void GetDepthBufferViewAndResource(ID3D11ShaderResourceView **ppResourceView, ID3D11Resource **ppTexture);
	void PreserveDepthBuffer(HackerContext *pContext);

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