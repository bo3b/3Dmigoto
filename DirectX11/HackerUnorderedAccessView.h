//#pragma once
//#include <d3d11_1.h>
//#include "HackerContext.h"
#include "HackerView.h"
class HackerUnorderedAccessView : public ID3D11UnorderedAccessView, public HackerView
{
//private:
	//ID3D11UnorderedAccessView *mRight;
//protected:
	//void Delete() override;
public:
	void Delete();
	void deferred_stereoize();

	//D3D11_UNORDERED_ACCESS_VIEW_DESC right_desc;
	ID3D11UnorderedAccessView* get(Eye eye, UAVAccess access);

	ID3D11UnorderedAccessView* get(Eye eye);
	ID3D11UnorderedAccessView* get_right();

	void deferredStereoizeCreate();
	//UINT mono_bound;
	//void deferred_stereoize();
	//void stereoize();
	//BoundEye mEyeLastBoundAsInput;
	ID3D11UnorderedAccessView *mOrigUnorderedAccessView;
	ID3D11UnorderedAccessView *mRightUnorderedAccessView;
	
	ID3D11UnorderedAccessView *mLeftWindow;
	ID3D11UnorderedAccessView* mRightWindow;
	//ID3D11UnorderedAccessView* get(Eye eye);
	//ID3D11UnorderedAccessView* left_eye();
	//ID3D11UnorderedAccessView* right_eye();
	//ID3D11UnorderedAccessView* orig();

	HackerUnorderedAccessView(ID3D11UnorderedAccessView *pUnorderedAccessView, HackerDeviceDirectMode* pHackerDevice, HackerResource *pHackerResource, ID3D11UnorderedAccessView *pRightWindow, ID3D11UnorderedAccessView *pLeftWindow);// D3D11_UNORDERED_ACCESS_VIEW_DESC *pRightDesc);//HackerTexture2D *pStereoTexture2D, const D3D11_UNORDERED_ACCESS_VIEW_DESC *pDesc = nullptr);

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
		_Out_  D3D11_UNORDERED_ACCESS_VIEW_DESC *pDesc);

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
	//	_Out_  D3D11_UNORDERED_ACCESS_VIEW_DESC *pDesc);

	//ID3D11View* rightView() override;
	//ID3D11View* origView() override;

//	ID3D11UnorderedAccessView* rightUAV();


};