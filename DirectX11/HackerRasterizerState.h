#pragma once
#include <d3d11_1.h>
#include "HackerDeviceDirectMode.h"
class HackerRasterizerState : public ID3D11RasterizerState1
{
protected:
	HackerDeviceDirectMode*mHackerDevice;
	ID3D11RasterizerState *mRealOrigRasterizerState;
public:
	ID3D11RasterizerState* mOrigRasterizerStateScissorDisabled;
	std::unordered_map<CustomShader*, ID3D11RasterizerState*> mMergedRasterStates;
	bool mOrigScissorEnabled;
	ID3D11RasterizerState *mOrigRasterizerState;
	ID3D11RasterizerState1 *mOrigRasterizerState1;
	D3D11_RASTERIZER_DESC mOrigDesc;
	D3D11_RASTERIZER_DESC1 mOrigDesc1;
	//bool mState1;
	HackerRasterizerState(HackerDeviceDirectMode* pHackerDevice, ID3D11RasterizerState * pRasterizerState, D3D11_RASTERIZER_DESC *pOrigDesc);
	HackerRasterizerState(HackerDeviceDirectMode* pHackerDevice, ID3D11RasterizerState1 * pRasterizerState, D3D11_RASTERIZER_DESC1 *pOrigDesc);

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

	void STDMETHODCALLTYPE GetDesc(
		/* [annotation] */
		_Out_  D3D11_RASTERIZER_DESC *pDesc);

	void STDMETHODCALLTYPE GetDesc1(
		/* [annotation] */
		_Out_  D3D11_RASTERIZER_DESC1 *pDesc);
};