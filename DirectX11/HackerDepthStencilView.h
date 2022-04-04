#pragma once
//#include <d3d11_1.h>
//#include "HackerContext.h"
#include "HackerView.h"
#include "HackerTexture2D.h"

//{73fa5fa8 - 7099 - 40e8 - be94 - 256116de130c}
DEFINE_GUID(IID_HackerDepthStencilView,
	0x73fa5fa8, 0x7099, 0x40e8, 0xbe, 0x94, 0x25, 0x61, 0x16, 0xde, 0x13, 0x0c);

class HackerDepthStencilView : public ID3D11DepthStencilView, public HackerView
{
//protected:
	//void Delete() override;
private:
	//HackerDevice *mHackerDevice;
	//D3D11_COMPARISON_FUNC _last_depth_func;
	//D3D11_COMPARISON_FUNC _depth_func;
	void Delete();
public:
	HackerTexture2D* mHackerTexture2D;
	void deferred_stereoize(HackerContextDirectMode *pContext);
	void deferredStereoizeCreate();
	//CRITICAL_SECTION multiple_depth_funcs_cs;
	////void deferred_stereoize();
	////void stereoize();
	//D3D11_COMPARISON_FUNC last_calculated_depth_func;
	//D3D11_COMPARISON_FUNC depth_func();
	////ULONG bound_count;
	//bool possible_depth_buffer;
	//depth_source_info depth_info;
	////D3D11_COMPARISON_FUNC last_depth_func;
	////std::unordered_map<D3D11_COMPARISON_FUNC, draw_stats> multiple_depth_funcs_stats;
	//bool multiple_depth_funcs;
	//bool multiple_depth_funcs_next_frame;
	//bool depth_func_this_frame;
	////UINT current_clear_index;
	//UINT width, height;
	//bool depth_buffer_multisampled;
	////bool depth_buffer_resolved_by_game_this_frame;
	//bool depth_buffer_copied_by_game_this_frame;
	//bool depth_buffer_copied_this_frame;
	//bool depth_buffer_preserved_this_frame;
	////bool depth_buffer_preserved;
	////D3D11_TEXTURE2D_DESC tex_desc;
	//D3D11_SHADER_RESOURCE_VIEW_DESC shader_res_desc;
	////bool depth_buffer_preserved_this_frame;
	////bool depth_buffer_direct_sample;
	//ID3D11UnorderedAccessView *depth_buffer_resolved_unordered_access_view;
	//ID3D11Texture2D *depth_buffer_resolved;
	////ID3D11ShaderResourceView *depth_buffer_resolved_shader_resource;
	//ID3D11Texture2D *depth_buffer_shader_resource;
	//ID3D11ShaderResourceView *depth_buffer_shader_resource_view;

	//ID3D11ShaderResourceView *depth_buffer_to_resolve_shader_resource;
	//ID3D11Texture2D *depth_buffer_to_resolve;
	//void depthBufferCleanUp();

	////ID3D11DepthStencilView *depth_buffer_replacement;
	////ID3D11Texture2D *depth_buffer_resolved_by_game;
	//ID3D11Texture2D *depth_buffer_copied_by_game;
	//ID3D11ShaderResourceView *depth_buffer_copied_by_game_shader_resource;
	//ID3D11ShaderResourceView *last_depth_buffer_copied_by_game_shader_resource;

	////D3D11_COMPARISON_FUNC depth_func;

	////void CopyDepthBuffer();
	//void GetDepthBufferSRV(ID3D11ShaderResourceView **ppResourceView);
	//void GetDepthBufferViewAndResource(ID3D11ShaderResourceView **ppResourceView, ID3D11Resource **ppTexture);
	//void PreserveDepthBuffer(HackerContext *pContext);

	//ID3D11DepthStencilView* get(Eye eye);
	//ID3D11DepthStencilView* left_eye();
	//ID3D11DepthStencilView* right_eye();
	//ID3D11DepthStencilView* orig();
	ID3D11DepthStencilView *mOrigDepthStencilView;
	ID3D11DepthStencilView *mRightDepthStencilView;

	ID3D11DepthStencilView* mLeftWindow;
	ID3D11DepthStencilView* mRightWindow;

	ID3D11DepthStencilView* get_right();

	HackerDepthStencilView(ID3D11DepthStencilView *pDepthStencilView, HackerDeviceDirectMode *pHackerDevice, HackerResource *pHackerResource, ID3D11DepthStencilView* pRightWindow, ID3D11DepthStencilView* pLeftWindow);// const D3D11_DEPTH_STENCIL_VIEW_DESC *p_desc);// StereoTexture2D *pStereoTexture2D, const D3D11_DEPTH_STENCIL_VIEW_DESC *pDesc = nullptr);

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

	void STDMETHODCALLTYPE GetResource(
		/* [annotation] */
		_Outptr_  ID3D11Resource **ppResource);

	void STDMETHODCALLTYPE GetDesc(
		/* [annotation] */
		_Out_  D3D11_DEPTH_STENCIL_VIEW_DESC *pDesc);

	//STDMETHOD(QueryInterface)(THIS_ REFIID riid, void** ppvObj);
	//STDMETHOD_(ULONG, AddRef)(THIS);
	//STDMETHOD_(ULONG, Release)(THIS);

	//STDMETHOD_(void, GetDevice)(THIS_ /* [annotation] */
	//	_Outptr_  ID3D11Device **ppDevice);

	//STDMETHOD(GetPrivateData)(THIS_
	//	_In_  REFGUID guid,
	//	/* [annotation] */
	//	_Inout_  UINT *pDataSize,
	//	/* [annotation] */
	//	_Out_writes_bytes_opt_(*pDataSize)  void *pData);

	//STDMETHOD(SetPrivateData)(THIS_
	//	//HRESULT STDMETHODCALLTYPE SetPrivateData(
	//		/* [annotation] */
	//	_In_  REFGUID guid,
	//	/* [annotation] */
	//	_In_  UINT DataSize,
	//	/* [annotation] */
	//	_In_reads_bytes_opt_(DataSize)  const void *pData);

	//STDMETHOD(SetPrivateDataInterface)(THIS_
	//	//	HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(
	//			/* [annotation] */
	//	_In_  REFGUID guid,
	//	/* [annotation] */
	//	_In_opt_  const IUnknown *pData);

	//STDMETHOD_(void, GetResource)(THIS_
	//	//void STDMETHODCALLTYPE GetResource(
	//		/* [annotation] */
	//	_Outptr_  ID3D11Resource **ppResource);

	//STDMETHOD_(void, GetDesc)(THIS_
	//	/* [annotation] */
	//	_Out_  D3D11_DEPTH_STENCIL_VIEW_DESC *pDesc);

	//ID3D11View* rightView() override;
	//ID3D11View* origView() override;

};