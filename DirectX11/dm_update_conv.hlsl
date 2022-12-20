struct stereoParams
{
	float separation;
	float convergence;
	uint eye;
	float transform;
	float nearest_w;
	float hud_offset;
	float raw_separation;
	float unused1;
	float prev_final_separation;
	float prev_convergence;
};
RWStructuredBuffer<struct stereoParams> stereo_buffers : register(u7);
cbuffer update_conv_data : register(b13)
{
	float convergence;
	//float auto_hud_offset_min;
	//float auto_hud_offset_max;
};
[numthreads(4, 1, 1)]
void update_conv(uint3 DTid : SV_DispatchThreadID)
{
	//float hud_offset = max(min((stereo_buffers[3].separation * (stereo_buffers[3].nearest_w - convergence) / stereo_buffers[3].nearest_w), auto_hud_offset_max), auto_hud_offset_min);
	stereo_buffers[DTid.x].convergence = convergence;
	/*if (DTid.x % 2 == 0)
	{
		stereo_buffers[DTid.x].hud_offset = -hud_offset;
	}
	else {
		stereo_buffers[DTid.x].hud_offset = hud_offset;
	}*/
}