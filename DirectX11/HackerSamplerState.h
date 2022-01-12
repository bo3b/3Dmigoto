#pragma once
#include <d3d11_1.h>
#include "HackerDevice.h"
enum AddressMode
{
	ClampBorderWrap,
	Mirror
};
class HackerSamplerState : public ID3D11SamplerState
{
protected:
	HackerDevice *mHackerDevice;
	ID3D11SamplerState *mRealOrigSamplerState;
public:
	AddressMode v_address_mode;
	ID3D11SamplerState *mOrigSamplerState;
	HackerSamplerState(HackerDevice *pHackerDevice, ID3D11SamplerState *pSamplerState, const D3D11_SAMPLER_DESC *pSamplerDesc);

	HRESULT STDMETHODCALLTYPE QueryInterface(
		/* [in] */ REFIID riid,
		/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject);

	ULONG STDMETHODCALLTYPE AddRef(void);

	ULONG STDMETHODCALLTYPE Release(void);

	void STDMETHODCALLTYPE GetDevice(
		/* [annotation] */
		_Out_  ID3D11Device **ppDevice);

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

	void STDMETHODCALLTYPE GetDesc(
		/* [annotation] */
		_Out_  D3D11_SAMPLER_DESC *pDesc) ;
};