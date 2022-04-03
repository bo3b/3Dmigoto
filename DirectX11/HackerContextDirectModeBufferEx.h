#pragma once
#include "HackerContextDirectMode.h"

class HackerContextDirectModeBufferEx : public HackerContextDirectMode
{
public:
	HackerContextDirectModeBufferEx(ID3D11Device1* pDevice1, ID3D11DeviceContext1* pContext1, UINT UAVSlotCount);

	std::vector<ID3D11Buffer*> mSetVBs;
	std::vector<ID3D11Buffer*> mLeftVBs;
	//std::vector<ID3D11Buffer*> mRightVBs;

	//Eye VBsEye;
	//bool StereoVBsBound;

	//std::vector<UINT> strides;
	//std::vector<UINT> offsets;

	//void BeforeDrawBufferEx();
	//void SwitchResourcesBufferEx();

	void StateCleared();

	//void STDMETHODCALLTYPE DrawIndexed(
	//	/* [annotation] */
	//	_In_  UINT IndexCount,
	//	/* [annotation] */
	//	_In_  UINT StartIndexLocation,
	//	/* [annotation] */
	//	_In_  INT BaseVertexLocation);

	//void STDMETHODCALLTYPE Draw(
	//	/* [annotation] */
	//	_In_  UINT VertexCount,
	//	/* [annotation] */
	//	_In_  UINT StartVertexLocation);

	//void STDMETHODCALLTYPE DrawIndexedInstanced(
	//	/* [annotation] */
	//	_In_  UINT IndexCountPerInstance,
	//	/* [annotation] */
	//	_In_  UINT InstanceCount,
	//	/* [annotation] */
	//	_In_  UINT StartIndexLocation,
	//	/* [annotation] */
	//	_In_  INT BaseVertexLocation,
	//	/* [annotation] */
	//	_In_  UINT StartInstanceLocation);

	//void STDMETHODCALLTYPE DrawInstanced(
	//	/* [annotation] */
	//	_In_  UINT VertexCountPerInstance,
	//	/* [annotation] */
	//	_In_  UINT InstanceCount,
	//	/* [annotation] */
	//	_In_  UINT StartVertexLocation,
	//	/* [annotation] */
	//	_In_  UINT StartInstanceLocation);

	//void STDMETHODCALLTYPE DrawAuto(void);

	//void STDMETHODCALLTYPE DrawIndexedInstancedIndirect(
	//	/* [annotation] */
	//	_In_  ID3D11Buffer* pBufferForArgs,
	//	/* [annotation] */
	//	_In_  UINT AlignedByteOffsetForArgs);

	//void STDMETHODCALLTYPE DrawInstancedIndirect(
	//	/* [annotation] */
	//	_In_  ID3D11Buffer* pBufferForArgs,
	//	/* [annotation] */
	//	_In_  UINT AlignedByteOffsetForArgs);

	void STDMETHODCALLTYPE ExecuteCommandList(
		/* [annotation] */
		_In_  ID3D11CommandList* pCommandList,
		BOOL RestoreContextState);

	HRESULT STDMETHODCALLTYPE FinishCommandList(
		BOOL RestoreDeferredContextState,
		/* [annotation] */
		_Out_opt_  ID3D11CommandList** ppCommandList);
};