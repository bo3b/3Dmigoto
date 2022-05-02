RWTexture1D<float4> iniParamsUpdated : register(u7);
struct iniParamUpdate
{
	uint pixel;
	uint componentMask[4];
	float values[4];
};
StructuredBuffer<struct iniParamUpdate> update : register(t99);
[numthreads(1, 1, 1)]
void update_inparams(uint3 DTid : SV_DispatchThreadID)
{
	float x = update[DTid.x].componentMask[0] ? update[DTid.x].values[0] : iniParamsUpdated[update[DTid.x].pixel].x;
	float y = update[DTid.x].componentMask[1] ? update[DTid.x].values[1] : iniParamsUpdated[update[DTid.x].pixel].y;
	float z = update[DTid.x].componentMask[2] ? update[DTid.x].values[2] : iniParamsUpdated[update[DTid.x].pixel].z;
	float w = update[DTid.x].componentMask[3] ? update[DTid.x].values[3] : iniParamsUpdated[update[DTid.x].pixel].w;
	iniParamsUpdated[update[DTid.x].pixel] = float4(x, y, z, w);
}