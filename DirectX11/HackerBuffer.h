//#pragma once
////#include <d3d11_1.h>
//#include "HackerResource.h"
//class HackerBuffer : public HackerResource
//{
////private:
//	//ID3D11Buffer *mOrigBuffer;
//public:
//	//ID3D11Buffer* orig();
//	ID3D11Buffer *mOrigBuffer;
//	HackerBuffer(ID3D11Buffer *pOrigBuffer, HackerDevice *pHackerDevice);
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
//		_Out_  D3D11_BUFFER_DESC *pDesc);
//
//};
#include "HackerResource.h"
#include "BoundHackerBuffer.h"
class HackerBuffer : public ID3D11Buffer, public HackerResource
{
private:
	CComPtr<BoundHackerBuffer> boundBuffer;
public:
	CComPtr<BoundHackerBuffer> getBuffer() { return boundBuffer; }
	void Delete();
	ID3D11Buffer* mOrigBuffer;
	ID3D11Buffer* mRightBuffer;
	D3D11_BUFFER_DESC orig_desc;
	D3D11_BUFFER_DESC new_desc;
	HackerBuffer(ID3D11Buffer* pOrigBuffer, HackerDeviceDirectMode* pHackerDevice, const D3D11_BUFFER_DESC* pOrigDesc, ID3D11Buffer *pRightBuffer);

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
		_Out_  D3D11_BUFFER_DESC* pDesc);

	void deferred_stereoize(HackerContextDirectMode* pContext) override;
	//ID3D11Resource* origResource() override;
	//ID3D11Resource* rightResource() override;

	//ID3D11Resource* wrappedRealResource() override;
	//HackerResource* hackerResourceDerived() override;
};

class HackerBufferReleaseTracker : public IUnknown
{
	std::atomic_ulong ref;
	HackerBuffer* buffer;

public:
	HackerBufferReleaseTracker(HackerBuffer* buffer);

	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, _COM_Outptr_ void** ppvObject);
	ULONG STDMETHODCALLTYPE AddRef(void);
	ULONG STDMETHODCALLTYPE Release(void);
};