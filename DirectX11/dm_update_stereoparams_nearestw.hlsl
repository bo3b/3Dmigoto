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
struct auto_convergence_uav_gpu
{
	float max_convergence_soft;
	float max_convergence_hard;
	float min_convergence;
	float popout_bias;
	float instant_convergence_threshold;
	float anti_judder_threshold;
	float slow_convergence_threshold_near;
	float slow_convergence_threshold_far;
	float slow_convergence_rate;

	float max_convergence_soft_absolute_override;
	float max_convergence_hard_absolute_override;
	float min_convergence_absolute_override;
	float instant_convergence_threshold_absolute_override;
	float anti_judder_threshold_absolute_override;
	float slow_convergence_threshold_near_absolute_override;
	float slow_convergence_threshold_far_absolute_override;
	float slow_convergence_rate_absolute_override;

	float auto_hud_offset_min;
	float auto_hud_offset_max;
	float auto_hud_offset_instant_threshold;
	float auto_hud_offset_slow_rate;
	float auto_hud_offset_slow_threshold_near;
	float auto_hud_offset_slow_threshold_far;
	float current_hud_offset;
	float new_auto_hud_offset;

	float user_popout_bias;
	float user_convergence_delta;
	float4 last_calculated_convergence;
	float new_convergence;
	float current_scale;
	float prev_time;
	float judder_time;
	bool judder;

	float avg_nearest_w_sum;
	float avg_nearest_w_count;

	float4x4 last_working_matrix;
};
RWStructuredBuffer<struct auto_convergence_uav_gpu> state : register(u6);
RWStructuredBuffer<struct stereoParams> stereo_buffers : register(u7);
[numthreads(4, 1, 1)]
void update_stereoparams_nearestw( uint3 DTid : SV_DispatchThreadID )
{
	//float hud_offset = max(min((final_separation * (stereo_buffers[3].nearest_w - convergence) / stereo_buffers[3].nearest_w), auto_hud_offset_max), auto_hud_offset_min);
	if (DTid.x % 2 == 0)
	{
		stereo_buffers[DTid.x].separation = -final_separation;
		stereo_buffers[DTid.x].raw_separation = -raw_separation;
		//stereo_buffers[DTid.x].hud_offset = -hud_offset;
		stereo_buffers[DTid.x].hud_offset = final_separation == 0.0f ? 0.0f : -state[0].current_hud_offset;

		stereo_buffers[DTid.x].prev_convergence = prev_convergence;
		stereo_buffers[DTid.x].prev_final_separation = -prev_final_separation;

		stereo_buffers[DTid.x].convergence = convergence;
	}
	else {
		stereo_buffers[DTid.x].separation = final_separation;
		stereo_buffers[DTid.x].raw_separation = raw_separation;
		//stereo_buffers[DTid.x].hud_offset = hud_offset;
		stereo_buffers[DTid.x].hud_offset = final_separation == 0.0f ? 0.0f : state[0].current_hud_offset;

		stereo_buffers[DTid.x].prev_convergence = prev_convergence;
		stereo_buffers[DTid.x].prev_final_separation = prev_final_separation;

		stereo_buffers[DTid.x].convergence = convergence;
	}
}