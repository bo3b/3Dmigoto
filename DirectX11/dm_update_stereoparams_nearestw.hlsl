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
cbuffer update_stereo_data_nearestw : register(b13)
{
	float final_separation;
	float raw_separation;
	//float auto_hud_offset_min;
	//float auto_hud_offset_max;
	float prev_final_separation;
	float convergence;
	float prev_convergence;
};
[numthreads(4, 1, 1)]
void update_stereoparams_nearestw( uint3 DTid : SV_DispatchThreadID )
{
	//float hud_offset = max(min((final_separation * (stereo_buffers[3].nearest_w - convergence) / stereo_buffers[3].nearest_w), auto_hud_offset_max), auto_hud_offset_min);
	if (DTid.x % 2 == 0)
	{
		stereo_buffers[DTid.x].separation = -final_separation;
		stereo_buffers[DTid.x].raw_separation = -raw_separation;
		//stereo_buffers[DTid.x].hud_offset = -hud_offset;

		stereo_buffers[DTid.x].prev_convergence = prev_convergence;
		stereo_buffers[DTid.x].prev_final_separation = -prev_final_separation;

		stereo_buffers[DTid.x].convergence = convergence;
	}
	else {
		stereo_buffers[DTid.x].separation = final_separation;
		stereo_buffers[DTid.x].raw_separation = raw_separation;
		//stereo_buffers[DTid.x].hud_offset = hud_offset;

		stereo_buffers[DTid.x].prev_convergence = prev_convergence;
		stereo_buffers[DTid.x].prev_final_separation = prev_final_separation;

		stereo_buffers[DTid.x].convergence = convergence;
	}
}