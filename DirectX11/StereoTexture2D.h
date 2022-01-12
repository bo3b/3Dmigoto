//#pragma once
//#include "HackerContext.h"
////{9517ae58-6c99-476e-931c-dd57eb60f209}
//DEFINE_GUID(IID_StereoTexture2D,
//	0x9517ae58, 0x6c99, 0x476e, 0x93, 0x1c, 0xdd, 0x57, 0xeb, 0x60, 0xf2, 0x09);
////static bool should_stereoize(const D3D11_TEXTURE2D_DESC *pDesc)
////{
////	if (((pDesc->BindFlags & D3D11_BIND_RENDER_TARGET) || (pDesc->BindFlags & D3D11_BIND_DEPTH_STENCIL)) && pDesc->Height >= (UINT)G->mResolutionInfo.height && pDesc->Width >= (UINT)G->mResolutionInfo.width && pDesc->Height != pDesc->Width)
////		return true;
////	return false;
////}
//class StereoTexture2D : public ID3D11Texture2D
//{
//public:
//	UINT height;
//	UINT width;
//	void Delete();
//	ID3D11Texture2D *mOrigTexture2D;
//	HackerDevice *mHackerDevice;
//	ID3D11Texture2D *mRightTexture2D;
//	ID3D11Texture2D* get(Eye eye);
//	ID3D11Texture2D* left_eye();
//	ID3D11Texture2D* right_eye();
//	StereoTexture2D(ID3D11Texture2D *pOrigTexture2D, HackerDevice *pHackerDevice, const D3D11_TEXTURE2D_DESC * pDesc = nullptr, const D3D11_SUBRESOURCE_DATA *pInitialData = nullptr);
//
//	HRESULT STDMETHODCALLTYPE QueryInterface(
//		/* [in] */ REFIID riid,
//		/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject);
//
//	ULONG STDMETHODCALLTYPE AddRef(void);
//
//	ULONG STDMETHODCALLTYPE Release(void);
//
//	void STDMETHODCALLTYPE GetDevice(
//		/* [annotation] */
//		_Outptr_  ID3D11Device **ppDevice);
//
//	HRESULT STDMETHODCALLTYPE GetPrivateData(
//		/* [annotation] */
//		_In_  REFGUID guid,
//		/* [annotation] */
//		_Inout_  UINT *pDataSize,
//		/* [annotation] */
//		_Out_writes_bytes_opt_(*pDataSize)  void *pData);
//
//	HRESULT STDMETHODCALLTYPE SetPrivateData(
//		/* [annotation] */
//		_In_  REFGUID guid,
//		/* [annotation] */
//		_In_  UINT DataSize,
//		/* [annotation] */
//		_In_reads_bytes_opt_(DataSize)  const void *pData);
//
//	HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(
//		/* [annotation] */
//		_In_  REFGUID guid,
//		/* [annotation] */
//		_In_opt_  const IUnknown *pData);
//
//	void STDMETHODCALLTYPE GetType(
//		/* [annotation] */
//		_Out_  D3D11_RESOURCE_DIMENSION *pResourceDimension);
//
//	void STDMETHODCALLTYPE SetEvictionPriority(
//		/* [annotation] */
//		_In_  UINT EvictionPriority);
//
//	UINT STDMETHODCALLTYPE GetEvictionPriority(void);
//
//	void STDMETHODCALLTYPE GetDesc(
//		/* [annotation] */
//		_Out_  D3D11_TEXTURE2D_DESC *pDesc);
//
//};