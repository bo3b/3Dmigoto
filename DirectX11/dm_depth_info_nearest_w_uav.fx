#include "dm_depth_info_common.fx"
cbuffer nearestw_uav_cpu : register(b10)
{
	float final_separation;
	float raw_separation;
	float convergence;
	uint depth_buffer_func_uav;
	float time;
	float prev_final_separation;
	float prev_convergence;
};
Buffer<float4> stereoParameters : register(t125);
float _auto_hud_depth(float new_offset, float offset_difference, float time)
{
	//if (new_depth < 0.0f)
		//return state[0].current_hud_depth;
	if (final_separation == 0.0f)
		return 0.0f;

	float _slow_threshold_near = state[0].auto_hud_offset_slow_threshold_near;
	float _slow_threshold_far = state[0].auto_hud_offset_slow_threshold_far;
	float _slow_rate = state[0].auto_hud_offset_slow_rate;

	float adjusted_hud_offset;
	float diff = _slow_rate * (time - state[0].prev_time);

	if (-offset_difference > _slow_threshold_near) {
		adjusted_hud_offset = max(new_offset, state[0].current_hud_offset - diff);
	}
	else if (offset_difference > _slow_threshold_far) {
		adjusted_hud_offset = min(new_offset, state[0].current_hud_offset + diff);
	}
	else {
		adjusted_hud_offset = state[0].current_hud_offset;
	}
	return adjusted_hud_offset;
}
float auto_hud_depth(float w, float convergence, float time)
{
	if (IsNaN(w))
		return _auto_hud_depth(state[0].new_auto_hud_offset, state[0].new_auto_hud_offset - state[0].current_hud_offset, time);
	else
	{
		if (final_separation == 0.0f)
			return 0.0f;
		float target_hud_offset, hud_offset_difference;
		target_hud_offset = max(min((final_separation * (w - convergence) / w), state[0].auto_hud_offset_max), state[0].auto_hud_offset_min);

		state[0].new_auto_hud_offset = target_hud_offset;

		hud_offset_difference = target_hud_offset - state[0].current_hud_offset;

		// The anti-judder countermeasure aims to detect situations
		// where the auto-convergence makes an adjustment that moves
		// something on or off screen, that in turn triggers another
		// auto-convergence correction causing an oscillation between
		// two or more convergence values. In this situation we want to
		// stop trying to set the convergence back to a value it
		// recently was, but we also have to choose which state we stop
		// in. To try to avoid the camera being obscured, we try to
		// stop in the lower convergence state
		float _hud_offset_instant_threshold = state[0].auto_hud_offset_instant_threshold;
		if (abs(hud_offset_difference) >= _hud_offset_instant_threshold)
			return target_hud_offset;
		else
			return _auto_hud_depth(target_hud_offset, hud_offset_difference, time);
	}
}
void nearest_w_auto_hud_uav()
{
	float zr, zl, z;

	stereo_buffers[0].prev_final_separation = -prev_final_separation;
	stereo_buffers[0].prev_convergence = prev_convergence;
	stereo_buffers[0].convergence = convergence;
	stereo_buffers[0].separation = -final_separation;
	stereo_buffers[0].raw_separation = -raw_separation;

	stereo_buffers[1].prev_final_separation = prev_final_separation;
	stereo_buffers[1].prev_convergence = prev_convergence;
	stereo_buffers[1].convergence = convergence;
	stereo_buffers[1].separation = final_separation;
	stereo_buffers[1].raw_separation = raw_separation;

	stereo_buffers[2].prev_final_separation = -prev_final_separation;
	stereo_buffers[2].prev_convergence = prev_convergence;
	stereo_buffers[2].convergence = convergence;
	stereo_buffers[2].separation = -final_separation;
	stereo_buffers[2].raw_separation = -raw_separation;

	stereo_buffers[3].prev_final_separation = prev_final_separation;
	stereo_buffers[3].prev_convergence = prev_convergence;
	stereo_buffers[3].convergence = convergence;
	stereo_buffers[3].separation = final_separation;
	stereo_buffers[3].raw_separation = raw_separation;

	result[0].matrix_fail = 0;
	if (!any(mMatrix) || mMatrix._44 == 1.0f)
	{
		result[0].matrix_fail = 1;
		state[0].current_hud_offset = _auto_hud_depth(state[0].new_auto_hud_offset, state[0].new_auto_hud_offset - state[0].current_hud_offset, time);
	}
	else {
		zr = zbuffer.Load(int3(0, 0, 0));
		zl = zbuffer.Load(int3(1, 0, 0));

		bool reversed = false;
		if (depth_buffer_func_uav == 5 || depth_buffer_func_uav == 7) {
			z = (zl ? max(zl, zr) : zr);
			reversed = true;
		}
		else {
			z = (zl < 1 ? min(zl, zr) : zr);
		}
		if ((reversed ? z > 0.0001f : z < 0.9999) && z >= 0.0f && z <= 1.0f)
		{
			w_depth_info depth_info = z_to_w(z, reversed, mMatrix);
			if (IsNaN(depth_info.w) || IsInf(depth_info.w) || depth_info.w <= 0 || depth_info.near_dist >= depth_info.far_dist || depth_info.w < depth_info.near_dist || depth_info.w >= depth_info.far_dist || depth_info.far_dist == 0.0f || depth_info.near_dist == 0.0f || depth_info.near_dist >= 10000 || IsNaN(depth_info.near_dist) || IsInf(depth_info.near_dist) || IsNaN(depth_info.far_dist) || IsInf(depth_info.far_dist))
			{
				if (z != 0.0f && z != 1.0f)
				{
					result[0].matrix_fail = 1;
				}
				//if (any(state[0].mLastWorkingMatrix))
				//{
					depth_info = z_to_w(z, reversed, state[0].last_working_matrix);
				//}
				//if (state[0].last_working_near > 0.0f && state[0].last_working_far > 0.0f)
				//{
				//	depth_info.near_dist = state[0].last_working_near;
				//	depth_info.far_dist = state[0].last_working_far;
				//	depth_info.w = z_to_w_nearfar(z, reversed, depth_info.near_dist, depth_info.far_dist);
				//}
			}
			if (IsNaN(depth_info.w) || IsInf(depth_info.w) || depth_info.w <= 0 || depth_info.near_dist >= depth_info.far_dist || depth_info.w < depth_info.near_dist || depth_info.w >= depth_info.far_dist || depth_info.far_dist == 0.0f || depth_info.near_dist == 0.0f || depth_info.near_dist >= 10000 || IsNaN(depth_info.near_dist) || IsInf(depth_info.near_dist) || IsNaN(depth_info.far_dist) || IsInf(depth_info.far_dist)) 
			{
				state[0].current_hud_offset = _auto_hud_depth(state[0].new_auto_hud_offset, state[0].new_auto_hud_offset - state[0].current_hud_offset, time);
			}
			else {
				if (depth_info.w < (depth_info.far_dist * 0.9f) && depth_info.w < 100000)
				{
					//if (result[0].matrix_fail == 0) {
					//	state[0].last_working_near = depth_info.near_dist;
					//	state[0].last_working_far = depth_info.far_dist;
					//}
					if (result[0].matrix_fail == 0) {
						state[0].last_working_matrix = mMatrix;
					}
					stereo_buffers[0].nearest_w = depth_info.w;
					stereo_buffers[1].nearest_w = depth_info.w;
					stereo_buffers[2].nearest_w = depth_info.w;
					stereo_buffers[3].nearest_w = depth_info.w;
					float4 params = stereoParameters.Load(float4(0, 0, 0, 0));
					state[0].current_hud_offset = auto_hud_depth(depth_info.w, params.y, time);
				}
			}
		}
	}

	stereo_buffers[0].hud_offset = -state[0].current_hud_offset;
	stereo_buffers[1].hud_offset = state[0].current_hud_offset;
	stereo_buffers[2].hud_offset = -state[0].current_hud_offset;
	stereo_buffers[3].hud_offset = state[0].current_hud_offset;

	state[0].prev_time = time;
};
void nearest_w_uav()
{
	float zr, zl, z;

	stereo_buffers[0].prev_final_separation = -prev_final_separation;
	stereo_buffers[0].prev_convergence = prev_convergence;
	stereo_buffers[0].convergence = convergence;
	stereo_buffers[0].separation = -final_separation;
	stereo_buffers[0].raw_separation = -raw_separation;

	stereo_buffers[1].prev_final_separation = prev_final_separation;
	stereo_buffers[1].prev_convergence = prev_convergence;
	stereo_buffers[1].convergence = convergence;
	stereo_buffers[1].separation = final_separation;
	stereo_buffers[1].raw_separation = raw_separation;

	stereo_buffers[2].prev_final_separation = -prev_final_separation;
	stereo_buffers[2].prev_convergence = prev_convergence;
	stereo_buffers[2].convergence = convergence;
	stereo_buffers[2].separation = -final_separation;
	stereo_buffers[2].raw_separation = -raw_separation;

	stereo_buffers[3].prev_final_separation = prev_final_separation;
	stereo_buffers[3].prev_convergence = prev_convergence;
	stereo_buffers[3].convergence = convergence;
	stereo_buffers[3].separation = final_separation;
	stereo_buffers[3].raw_separation = raw_separation;

	result[0].matrix_fail = 0;
	if (!any(mMatrix) || mMatrix._44 == 1.0f)
	{
		result[0].matrix_fail = 1;
	}
	else
	{
		zr = zbuffer.Load(int3(0, 0, 0));
		zl = zbuffer.Load(int3(1, 0, 0));

		bool reversed = false;
		if (depth_buffer_func_uav == 5 || depth_buffer_func_uav == 7) {
			z = (zl ? max(zl, zr) : zr);
			reversed = true;
		}
		else {
			z = (zl < 1 ? min(zl, zr) : zr);
		}
		if ((reversed ? z > 0.0001f : z < 0.9999) && z >= 0.0f && z <= 1.0f)
		{
			w_depth_info depth_info = z_to_w(z, reversed, mMatrix);

			if (IsNaN(depth_info.w) || IsInf(depth_info.w) || depth_info.w <= 0 || depth_info.near_dist >= depth_info.far_dist || depth_info.w < depth_info.near_dist || depth_info.w >= depth_info.far_dist || depth_info.far_dist == 0.0f || depth_info.near_dist == 0.0f || depth_info.near_dist >= 10000 || IsNaN(depth_info.near_dist) || IsInf(depth_info.near_dist) || IsNaN(depth_info.far_dist) || IsInf(depth_info.far_dist))
			{
				if (z != 0.0f && z != 1.0f)
				{
					result[0].matrix_fail = 1;
				}
				//if (any(state[0].mLastWorkingMatrix))
				//{
					depth_info = z_to_w(z, reversed, state[0].last_working_matrix);
				//}
				//if (state[0].last_working_near > 0.0f && state[0].last_working_far > 0.0f)
				//{
				//	depth_info.near_dist = state[0].last_working_near;
				//	depth_info.far_dist = state[0].last_working_far;
				//	depth_info.w = z_to_w_nearfar(z, reversed, depth_info.near_dist, depth_info.far_dist);
				//}
			}
			if (!IsNaN(depth_info.w) && !IsInf(depth_info.w) && depth_info.w > 0 && depth_info.near_dist < depth_info.far_dist && depth_info.w >= depth_info.near_dist && depth_info.w < depth_info.far_dist && depth_info.far_dist != 0.0f && depth_info.near_dist != 0.0f && depth_info.near_dist < 10000 && !IsNaN(depth_info.near_dist) && !IsInf(depth_info.near_dist) && !IsNaN(depth_info.far_dist) && !IsInf(depth_info.far_dist))
			{
				if (depth_info.w < (depth_info.far_dist * 0.9f) && depth_info.w < 100000)
				{
					//if (result[0].matrix_fail == 0.0f) {
					//	state[0].last_working_near = depth_info.near_dist;
					//	state[0].last_working_far = depth_info.far_dist;
					//}
					if (result[0].matrix_fail == 0) {
						state[0].last_working_matrix = mMatrix;
					}
					stereo_buffers[0].nearest_w = depth_info.w;
					stereo_buffers[1].nearest_w = depth_info.w;
					stereo_buffers[2].nearest_w = depth_info.w;
					stereo_buffers[3].nearest_w = depth_info.w;
				}
			}
		}
	}
};