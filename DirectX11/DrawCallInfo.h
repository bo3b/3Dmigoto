#pragma once

#include <d3d11_1.h>
#include <vector>
#include <unordered_map>
class HackerContext;
class HackerRasterizerShader;
class HackerBuffer;
struct EyeBufferPair;
struct DispatchEyeBufferPair;
struct CopiedMatrixRelAddress;
enum Eye;
// These values can now be exposed through draw_type and their values should
// not be changed. Any additions should be added to the end of the list.
enum class DrawCall {
	Invalid                      = 0,
	Draw                         = 1,
	DrawIndexed                  = 2,
	DrawInstanced                = 3,
	DrawIndexedInstanced         = 4,
	DrawInstancedIndirect        = 5,
	DrawIndexedInstancedIndirect = 6,
	DrawAuto                     = 7,
	Dispatch                     = 8,
	DispatchIndirect             = 9,
};
struct DrawCallInfo
{
	DrawCall type;

	UINT VertexCount, IndexCount, InstanceCount;
	UINT FirstVertex, FirstIndex, FirstInstance;
	UINT ThreadGroupCountX, ThreadGroupCountY, ThreadGroupCountZ;

	ID3D11Buffer **indirect_buffer;
	UINT args_offset;

	bool skip, hunting_skip;

	DrawCallInfo() :
		type(DrawCall::Invalid),
		VertexCount(0),
		IndexCount(0),
		InstanceCount(0),
		FirstVertex(0),
		FirstIndex(0),
		FirstInstance(0),
		ThreadGroupCountX(0),
		ThreadGroupCountY(0),
		ThreadGroupCountZ(0),
		indirect_buffer(NULL),
		args_offset(0),
		skip(false),
		hunting_skip(false)
	{}

	DrawCallInfo(DrawCall type,
			UINT VertexCount, UINT IndexCount, UINT InstanceCount,
			UINT FirstVertex, UINT FirstIndex, UINT FirstInstance,
			ID3D11Buffer **indirect_buffer, UINT args_offset, 
			UINT ThreadGroupCountX = 0, UINT ThreadGroupCountY = 0, UINT ThreadGroupCountZ = 0) :
		type(type),
		VertexCount(VertexCount),
		IndexCount(IndexCount),
		InstanceCount(InstanceCount),
		FirstVertex(FirstVertex),
		FirstIndex(FirstIndex),
		FirstInstance(FirstInstance),
		ThreadGroupCountX(ThreadGroupCountX),
		ThreadGroupCountY(ThreadGroupCountY),
		ThreadGroupCountZ(ThreadGroupCountZ),
		indirect_buffer(indirect_buffer),
		args_offset(args_offset),
		skip(false),
		hunting_skip(false)
	{}
};
struct DrawCallInfoDM
{
	UINT rasterShaderCount;
	UINT dmPerDrawBufferSwitchCount;
	UINT dmPerDrawMonoBufferSwitchCount;
	DrawCallInfoDM(HackerBuffer* pHackerBuffer);
	DrawCallInfoDM(Eye eye, HackerBuffer* pHackerBuffer);
	bool resources_bound;
	bool duplicate;
	bool stereo_inputs;
	bool possibly_hud;
	bool stereo_uav_outputs;
	bool mono_read_write_uavs;
	bool forced_mono_read_write_uavs;
	UINT mono_uav_outputs;
	Eye other_eye;
	int force_transform;
	HackerRasterizerShader* transformShader;
	EyeBufferPair* eyeBufferPair;
	EyeBufferPair* monoEyeBufferPair;
	HackerBuffer* mHackerBuffer;
	//bool hud_render_target;
	//bool hud_aspect_ratio;
	CopiedMatrixRelAddress *copied_matrix_rel_address;
	bool hud_duplicate;
	ID3D11DepthStencilView* hud_orig_dsv;
	ID3D11BlendState* hud_orig_bs;
	FLOAT hud_orig_bf[4];
	UINT hud_orig_sm;
	//bool hud_render_target_only;
	//bool hud_aspect_ratio_only;
};
struct DispatchCallInfoDM
{
	DispatchCallInfoDM(HackerBuffer* pHackerBuffer);
	DispatchCallInfoDM(Eye eye, HackerBuffer* pHackerBuffer);
	bool resources_bound;
	bool duplicate;
	bool stereo_inputs;
	bool stereo_uav_outputs;
	UINT mono_uav_outputs;
	Eye other_eye;
	DispatchEyeBufferPair* eyeBufferPair;
	HackerBuffer* mHackerBuffer;
};
