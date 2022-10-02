//#pragma once
//#include <d3d11_1.h>
//#include "HackerContext.h"
#include "HackerView.h"
class HackerShaderResourceView : public ID3D11ShaderResourceView, public HackerView
{
//private:
//protected:
	//void Delete() override;
public:
	void Delete();
	//void deferred_stereoize(HackerTexture2D *pHackerTexture2D);
	//BoundEye mEyeLastBoundAsInput;
	D3D11_SHADER_RESOURCE_VIEW_DESC right_desc;

	//bool hud_aspect_ratio;
	//bool hud_aspect_ratio_only;
	//bool hud_render_target;
	//bool hud_render_target_only;

	ID3D11ShaderResourceView* get(Eye eye);
	ID3D11ShaderResourceView* get_right();

	void deferredStereoizeCreate();
	//ID3D11ShaderResourceView* left_eye();
	//ID3D11ShaderResourceView* right_eye();
	//ID3D11ShaderResourceView* orig();
	ID3D11ShaderResourceView *mOrigShaderResourceView;
	ID3D11ShaderResourceView *mRightShaderResourceView;
	//ID3D11ShaderResourceView* binding(HackerContext *hackerContext, UINT slot, Eye eye);

	HackerShaderResourceView(ID3D11ShaderResourceView *pShaderResourceView, HackerDeviceDirectMode *pHackerDevice, HackerResource *pHackerResource, ID3D11ShaderResourceView *pRightShaderResourceView, D3D11_SHADER_RESOURCE_VIEW_DESC *pRightDesc);// , const D3D11_SHADER_RESOURCE_VIEW_DESC *pDesc = nullptr);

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
		_Out_  D3D11_SHADER_RESOURCE_VIEW_DESC *pDesc);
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
	//_Out_  D3D11_SHADER_RESOURCE_VIEW_DESC *pDesc);

	//ID3D11View* rightView() override;
	//ID3D11View* origView() override;

};