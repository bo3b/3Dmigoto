#pragma once
#include "HackerDeviceDirectMode.h"

class HackerDeviceDirectMode3DV : public HackerDeviceDirectMode
{
public:
	HackerDeviceDirectMode3DV(ID3D11Device1* pDevice1, ID3D11DeviceContext1* pContext1, UINT UAVSlotCount);
	Eye nvapi_set_eye;

	HRESULT STDMETHODCALLTYPE CreateBuffer(
		/* [annotation] */
		_In_  const D3D11_BUFFER_DESC* pDesc,
		/* [annotation] */
		_In_opt_  const D3D11_SUBRESOURCE_DATA* pInitialData,
		/* [annotation] */
		_Out_opt_  ID3D11Buffer** ppBuffer);

	HRESULT STDMETHODCALLTYPE CreateTexture1D(
		/* [annotation] */
		_In_  const D3D11_TEXTURE1D_DESC* pDesc,
		/* [annotation] */
		_In_reads_opt_(_Inexpressible_(pDesc->MipLevels* pDesc->ArraySize))  const D3D11_SUBRESOURCE_DATA* pInitialData,
		/* [annotation] */
		_Out_opt_  ID3D11Texture1D** ppTexture1D);

	HRESULT STDMETHODCALLTYPE CreateTexture2D(
		/* [annotation] */
		_In_  const D3D11_TEXTURE2D_DESC* pDesc,
		/* [annotation] */
		_In_reads_opt_(_Inexpressible_(pDesc->MipLevels* pDesc->ArraySize))  const D3D11_SUBRESOURCE_DATA* pInitialData,
		/* [annotation] */
		_Out_opt_  ID3D11Texture2D** ppTexture2D);

	HRESULT STDMETHODCALLTYPE CreateTexture3D(
		/* [annotation] */
		_In_  const D3D11_TEXTURE3D_DESC* pDesc,
		/* [annotation] */
		_In_reads_opt_(_Inexpressible_(pDesc->MipLevels))  const D3D11_SUBRESOURCE_DATA* pInitialData,
		/* [annotation] */
		_Out_opt_  ID3D11Texture3D** ppTexture3D);

	HRESULT STDMETHODCALLTYPE CreateVertexShader(
		/* [annotation] */
		_In_  const void* pShaderBytecode,
		/* [annotation] */
		_In_  SIZE_T BytecodeLength,
		/* [annotation] */
		_In_opt_  ID3D11ClassLinkage* pClassLinkage,
		/* [annotation] */
		_Out_opt_  ID3D11VertexShader** ppVertexShader);

	HRESULT STDMETHODCALLTYPE CreateGeometryShader(
		/* [annotation] */
		_In_  const void* pShaderBytecode,
		/* [annotation] */
		_In_  SIZE_T BytecodeLength,
		/* [annotation] */
		_In_opt_  ID3D11ClassLinkage* pClassLinkage,
		/* [annotation] */
		_Out_opt_  ID3D11GeometryShader** ppGeometryShader);

	HRESULT STDMETHODCALLTYPE CreateGeometryShaderWithStreamOutput(
		/* [annotation] */
		_In_  const void* pShaderBytecode,
		/* [annotation] */
		_In_  SIZE_T BytecodeLength,
		/* [annotation] */
		_In_reads_opt_(NumEntries)  const D3D11_SO_DECLARATION_ENTRY* pSODeclaration,
		/* [annotation] */
		_In_range_(0, D3D11_SO_STREAM_COUNT* D3D11_SO_OUTPUT_COMPONENT_COUNT)  UINT NumEntries,
		/* [annotation] */
		_In_reads_opt_(NumStrides)  const UINT* pBufferStrides,
		/* [annotation] */
		_In_range_(0, D3D11_SO_BUFFER_SLOT_COUNT)  UINT NumStrides,
		/* [annotation] */
		_In_  UINT RasterizedStream,
		/* [annotation] */
		_In_opt_  ID3D11ClassLinkage* pClassLinkage,
		/* [annotation] */
		_Out_opt_  ID3D11GeometryShader** ppGeometryShader);

	HRESULT STDMETHODCALLTYPE CreatePixelShader(
		/* [annotation] */
		_In_  const void* pShaderBytecode,
		/* [annotation] */
		_In_  SIZE_T BytecodeLength,
		/* [annotation] */
		_In_opt_  ID3D11ClassLinkage* pClassLinkage,
		/* [annotation] */
		_Out_opt_  ID3D11PixelShader** ppPixelShader);

	HRESULT STDMETHODCALLTYPE CreateHullShader(
		/* [annotation] */
		_In_  const void* pShaderBytecode,
		/* [annotation] */
		_In_  SIZE_T BytecodeLength,
		/* [annotation] */
		_In_opt_  ID3D11ClassLinkage* pClassLinkage,
		/* [annotation] */
		_Out_opt_  ID3D11HullShader** ppHullShader);

	HRESULT STDMETHODCALLTYPE CreateDomainShader(
		/* [annotation] */
		_In_  const void* pShaderBytecode,
		/* [annotation] */
		_In_  SIZE_T BytecodeLength,
		/* [annotation] */
		_In_opt_  ID3D11ClassLinkage* pClassLinkage,
		/* [annotation] */
		_Out_opt_  ID3D11DomainShader** ppDomainShader);

	HRESULT STDMETHODCALLTYPE CreateComputeShader(
		/* [annotation] */
		_In_  const void* pShaderBytecode,
		/* [annotation] */
		_In_  SIZE_T BytecodeLength,
		/* [annotation] */
		_In_opt_  ID3D11ClassLinkage* pClassLinkage,
		/* [annotation] */
		_Out_opt_  ID3D11ComputeShader** ppComputeShader);
};