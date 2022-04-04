////#pragma once
//////#include <d3d11_1.h>
//#include "HackerTexture.h"
//class HackerTexture3D : public HackerTexture
//{
////private:
//	//ID3D11Texture3D *mOrigTexture3D;
//public:
//	//ID3D11Texture3D* orig();
//	ID3D11Texture3D *mOrigTexture3D;
//	HackerTexture3D(ID3D11Texture3D *pOrigTexture3D, HackerDevice *pHackerDevice);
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
//		_Out_  D3D11_TEXTURE3D_DESC *pDesc);
//
//};
#include "HackerResource.h"
class HackerTexture3D : public ID3D11Texture3D, public HackerResource
{
private:
	void Delete();
public:
//	UINT mip_levels;
	ID3D11Texture3D* mOrigTexture3D;
	ID3D11Texture3D* mRightTexture3D;
	D3D11_TEXTURE3D_DESC orig_desc;
	D3D11_TEXTURE3D_DESC new_desc;
	HackerTexture3D(ID3D11Texture3D* pOrigTexture3D, HackerDeviceDirectMode* pHackerDevice, const D3D11_TEXTURE3D_DESC* pOrigDesc, ID3D11Texture3D* pRightTex);

	HRESULT STDMETHODCALLTYPE QueryInterface(
		/* [in] */ REFIID riid,
		/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR* __RPC_FAR* ppvObject);

	ULONG STDMETHODCALLTYPE AddRef(void);

	ULONG STDMETHODCALLTYPE Release(void);

	void STDMETHODCALLTYPE GetDevice(
		/* [annotation] */
		_Outptr_  ID3D11Device** ppDevice);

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

	void STDMETHODCALLTYPE GetType(
		/* [annotation] */
		_Out_  D3D11_RESOURCE_DIMENSION* pResourceDimension);

	void STDMETHODCALLTYPE SetEvictionPriority(
		/* [annotation] */
		_In_  UINT EvictionPriority);

	UINT STDMETHODCALLTYPE GetEvictionPriority(void);

	void STDMETHODCALLTYPE GetDesc(
		/* [annotation] */
		_Out_  D3D11_TEXTURE3D_DESC* pDesc);

	void deferred_stereoize(HackerContextDirectMode* pContext) override;

	//ID3D11Resource* origResource() override;
	//ID3D11Resource* rightResource() override;

	//ID3D11Resource* wrappedRealResource() override;
	//HackerResource* hackerResourceDerived() override;
};