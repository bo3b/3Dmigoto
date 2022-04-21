struct stereoParams
{
	float separation;
	float convergence;
	uint eye;
	float transform;
	float nearest_w;
	float nearest_offset;
	float raw_separation;
};
RWStructuredBuffer<struct stereoParams> stereo_buffers : register(u7);
cbuffer update_sep_data : register(b13)
{
	float final_separation;
	float raw_separation;
	float hud_depth_max_offset_in;
};
[numthreads(4, 1, 1)]
void update_sep( uint3 DTid : SV_DispatchThreadID )
{
	float nearest_offset = min((final_separation * (stereo_buffers[3].nearest_w - stereo_buffers[3].convergence) / stereo_buffers[3].nearest_w), hud_depth_max_offset_in);
	if (DTid.x % 2 == 0)
	{
		stereo_buffers[DTid.x].separation = -final_separation;
		stereo_buffers[DTid.x].raw_separation = -raw_separation;
		stereo_buffers[DTid.x].nearest_offset = -nearest_offset;
	}
	else {
		stereo_buffers[DTid.x].separation = final_separation;
		stereo_buffers[DTid.x].raw_separation = raw_separation;
		stereo_buffers[DTid.x].nearest_offset = nearest_offset;
	}
}