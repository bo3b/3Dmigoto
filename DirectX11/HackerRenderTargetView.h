//#pragma once
//#include <d3d11_1.h>
//#include "HackerContext.h"
#include "HackerView.h"
class HackerRenderTargetView : public ID3D11RenderTargetView, public HackerView
{
//private:
	//UINT boundCount;
//protected:
	//void Delete() override;
public:
	void Delete();
	//void Bound();
	//void Unbound();
	//void deferred_stereoize();
	void deferred_stereoize(HackerContextDirectMode* pContext);
	void deferredStereoizeCreate();
	//UINT mono_bound;
//	UINT render_target_height;
	//D3D11_RENDER_TARGET_VIEW_DESC desc;
	//UINT orig_array_size;
	ID3D11RenderTargetView *mOrigRenderTargetView;
	ID3D11RenderTargetView *mRightRenderTargetView;

	ID3D11RenderTargetView* mLeftWindow;
	ID3D11RenderTargetView* mRightWindow;
	//ID3D11RenderTargetView *mRightRenderTarget;
	//ID3D11RenderTargetView* get(Eye eye);
	//ID3D11RenderTargetView* left_eye();
	//ID3D11RenderTargetView* right_eye();
	//ID3D11RenderTargetView* orig() ;
	//ID3D11RenderTargetView* bind(Eye eye, UINT slot, HackerContext *pContext) override;

	ID3D11RenderTargetView* get_right();

	HackerRenderTargetView(ID3D11RenderTargetView *pRenderTargetView, HackerDeviceDirectMode *pHackerDevice, HackerResource *pHackerResource, ID3D11RenderTargetView* pRightWindow, ID3D11RenderTargetView* pLeftWindow);// const D3D11_RENDER_TARGET_VIEW_DESC *p_desc);// , const D3D11_RENDER_TARGET_VIEW_DESC *pDesc = nullptr);

	//STDMETHOD(QueryInterface)(THIS_ REFIID riid, void** ppvObj);
	//STDMETHOD_(ULONG, AddRef)(THIS);
	//STDMETHOD_(ULONG, Release)(THIS);

	HRESULT STDMETHODCALLTYPE QueryInterface(
		/* [in] */ REFIID riid,
		/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject);

	ULONG STDMETHODCALLTYPE AddRef(void);

	ULONG STDMETHODCALLTYPE Release(void);

	//STDMETHOD_(void, GetDevice)(THIS_ /* [annotation] */
	//	_Outptr_  ID3D11Device **ppDevice);

	void STDMETHODCALLTYPE GetDevice(
		/* [annotation] */
		_Outptr_  ID3D11Device **ppDevice);

	//STDMETHOD(GetPrivateData)(THIS_
	//	_In_  REFGUID guid,
	//	/* [annotation] */
	//	_Inout_  UINT *pDataSize,
	//	/* [annotation] */
	//	_Out_writes_bytes_opt_(*pDataSize)  void *pData);

//	STDMETHOD(SetPrivateData)(THIS_
//	//HRESULT STDMETHODCALLTYPE SetPrivateData(
//		/* [annotation] */
//		_In_  REFGUID guid,
//		/* [annotation] */
//		_In_  UINT DataSize,
//		/* [annotation] */
//		_In_reads_bytes_opt_(DataSize)  const void *pData);
//
//	STDMETHOD(SetPrivateDataInterface)(THIS_
////	HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(
//		/* [annotation] */
//		_In_  REFGUID guid,
//		/* [annotation] */
//		_In_opt_  const IUnknown *pData);
//
//	STDMETHOD_(void, GetResource)(THIS_
//	//void STDMETHODCALLTYPE GetResource(
//		/* [annotation] */
//		_Outptr_  ID3D11Resource **ppResource);
//
//	STDMETHOD_(void, GetDesc)(THIS_
//	//void STDMETHODCALLTYPE GetDesc(
//		/* [annotation] */
//		_Out_  D3D11_RENDER_TARGET_VIEW_DESC *pDesc);
	HRESULT STDMETHODCALLTYPE GetPrivateData(
		/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_Inout_  UINT* pDataSize,
		/* [annotation] */
		_Out_writes_bytes_opt_(*pDataSize)  void* pData);

	HRESULT STDMETHODCALLTYPE SetPrivateData(
		/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_In_  UINT DataSize,
		/* [annotation] */
		_In_reads_bytes_opt_(DataSize)  const void* pData);

	HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(
		/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_In_opt_  const IUnknown* pData);

	void STDMETHODCALLTYPE GetResource(
		/* [annotation] */
		_Outptr_  ID3D11Resource** ppResource);

	void STDMETHODCALLTYPE GetDesc(
		/* [annotation] */
		_Out_  D3D11_RENDER_TARGET_VIEW_DESC* pDesc);

	//ID3D11View* rightView() override;
	//ID3D11View* origView() override;

};