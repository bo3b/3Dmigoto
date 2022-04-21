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
cbuffer update_conv_data : register(b13)
{
	float convergence;
	float hud_depth_max_offset_in;
};
[numthreads(4, 1, 1)]
void update_conv(uint3 DTid : SV_DispatchThreadID)
{
	float nearest_offset = min((stereo_buffers[3].separation * (stereo_buffers[3].nearest_w - convergence) / stereo_buffers[3].nearest_w), hud_depth_max_offset_in);
	stereo_buffers[DTid.x].convergence = convergence;
	if (DTid.x % 2 == 0)
	{
		stereo_buffers[DTid.x].nearest_offset = -nearest_offset;
	}
	else {
		stereo_buffers[DTid.x].nearest_offset = nearest_offset;
	}
}