#include "dm_depth_info_common.fx"
cbuffer params : register(b13)
{
	uint depth_buffer_func;
};
void downscale_half_max(float4 pos : SV_Position0, out float result : SV_Target0)
{
	float x = floor(pos.x) * 2;
	float y = floor(pos.y) * 2;
	if (depth_buffer_func == 5 || depth_buffer_func == 7)
	{
		result = zbuffer.Load(float3(x + 0, y + 0, 0));
		result = max(zbuffer.Load(float3(x + 1, y + 0, 0)), result);
		result = max(zbuffer.Load(float3(x + 0, y + 1, 0)), result);
		result = max(zbuffer.Load(float3(x + 1, y + 1, 0)), result);
	}
	else {
		result = zbuffer.Load(float3(x + 0, y + 0, 0));
		result = min(zbuffer.Load(float3(x + 1, y + 0, 0)), result);
		result = min(zbuffer.Load(float3(x + 0, y + 1, 0)), result);
		result = min(zbuffer.Load(float3(x + 1, y + 1, 0)), result);
	}
};
cbuffer auto_convergence_uav_cpu : register(b10)
{
	float final_separation;
	float raw_separation;
	uint depth_buffer_func_uav;
	float time;
	float prev_final_separation;
};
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
float auto_convergence(float new_convergence, float convergence_difference, float scale, float current_convergence)
{
	if (new_convergence < 0.0f) {
		result[0].matrix_fail = 1;
		return current_convergence;
	}
	if (state[0].judder) {
		return current_convergence;
	}

	float _slow_convergence_threshold_near = state[0].slow_convergence_threshold_far_absolute_override != -1 ? state[0].slow_convergence_threshold_far_absolute_override : scale * state[0].slow_convergence_threshold_near;
	float _slow_convergence_threshold_far = state[0].slow_convergence_threshold_far_absolute_override != -1 ? state[0].slow_convergence_threshold_far_absolute_override : scale * state[0].slow_convergence_threshold_far;
	float _slow_convergence_rate = state[0].slow_convergence_rate_absolute_override != -1 ? state[0].slow_convergence_rate_absolute_override : scale * state[0].slow_convergence_rate;

	float adjusted_convergence;
	float diff = _slow_convergence_rate * (time - state[0].prev_time);

	if (-convergence_difference > _slow_convergence_threshold_near) {
		adjusted_convergence = max(new_convergence, current_convergence - diff);
	}
	else if (convergence_difference > _slow_convergence_threshold_far) {
		adjusted_convergence = min(new_convergence, current_convergence + diff);
	}
	else {
		adjusted_convergence = current_convergence;
	}
	//pDevice->judder = false;
	return adjusted_convergence;

}
bool any(float new_convergence, float _anti_judder_threshold)
{
	if (abs(new_convergence - state[0].last_calculated_convergence.x) < _anti_judder_threshold)
		return true;
	if (abs(new_convergence - state[0].last_calculated_convergence.y) < _anti_judder_threshold)
		return true;
	if (abs(new_convergence - state[0].last_calculated_convergence.z) < _anti_judder_threshold)
		return true;
	if (abs(new_convergence - state[0].last_calculated_convergence.w) < _anti_judder_threshold)
		return true;

	return false;
}
float auto_convergence(float w, float _scale, w_depth_info depth_info, float current_convergence)
{
	//float _scale = corner_dist / 0.115;
	state[0].current_scale = _scale;

	float _max_convergence_soft = state[0].max_convergence_soft_absolute_override != -1 ? state[0].max_convergence_soft_absolute_override : _scale * state[0].max_convergence_soft;
	float _max_convergence_hard = state[0].max_convergence_hard_absolute_override != -1 ? state[0].max_convergence_hard_absolute_override : _scale * state[0].max_convergence_hard;
	float _min_convergence = state[0].min_convergence_absolute_override != -1 ? state[0].min_convergence_absolute_override : _scale * state[0].min_convergence;
	float _pop_bias = state[0].popout_bias;// pDevice->scale * G->dm_popout_bias;

	float target_convergence, convergence_difference, target_popout_bias;

	//raw_separation = separation * 0.01f;
	target_convergence = min(w, _max_convergence_soft);

	if (state[0].user_convergence_delta) {
		target_popout_bias = (final_separation * (current_convergence - target_convergence) / (raw_separation * w));
		target_popout_bias = min(max(target_popout_bias, -1), 1) - _pop_bias;
		state[0].user_popout_bias = target_popout_bias;
	}

	float new_convergence = w * (_pop_bias + state[0].user_popout_bias) * raw_separation / final_separation + target_convergence;
	if (IsNaN(new_convergence) || IsInf(new_convergence) || new_convergence <= depth_info.near_dist || new_convergence >= depth_info.far_dist) {
		result[0].matrix_fail = 1;
		return auto_convergence(state[0].new_convergence, state[0].new_convergence - stereo_buffers[3].convergence, state[0].current_scale, stereo_buffers[3].convergence);
	}

	new_convergence = min(max(new_convergence, _min_convergence), _max_convergence_hard);

	state[0].new_convergence = new_convergence;

	convergence_difference = new_convergence - current_convergence;

	// The anti-judder countermeasure aims to detect situations
	// where the auto-convergence makes an adjustment that moves
	// something on or off screen, that in turn triggers another
	// auto-convergence correction causing an oscillation between
	// two or more convergence values. In this situation we want to
	// stop trying to set the convergence back to a value it
	// recently was, but we also have to choose which state we stop
	// in. To try to avoid the camera being obscured, we try to
	// stop in the lower convergence state
	float _instant_convergence_threshold = state[0].instant_convergence_threshold_absolute_override != -1 ? state[0].instant_convergence_threshold_absolute_override : _scale * state[0].instant_convergence_threshold;
	if (abs(convergence_difference) >= _instant_convergence_threshold) {

		float _anti_judder_threshold = state[0].anti_judder_threshold_absolute_override != -1 ? state[0].anti_judder_threshold_absolute_override : _scale * state[0].anti_judder_threshold;

		if (any(new_convergence, _anti_judder_threshold)) {
			state[0].judder = true;
			state[0].judder_time = time;
			state[0].last_calculated_convergence = float4(new_convergence, state[0].last_calculated_convergence.x, state[0].last_calculated_convergence.y, state[0].last_calculated_convergence.z);
			if (new_convergence < current_convergence)
				return new_convergence;
			else
				return current_convergence;
		}
		else {
			state[0].judder = false;
			state[0].last_calculated_convergence = float4(new_convergence, state[0].last_calculated_convergence.x, state[0].last_calculated_convergence.y, state[0].last_calculated_convergence.z);
			return new_convergence;
		}
	}
	else {
		state[0].judder = false;
		state[0].last_calculated_convergence = float4(new_convergence, state[0].last_calculated_convergence.x, state[0].last_calculated_convergence.y, state[0].last_calculated_convergence.z);
		return auto_convergence(new_convergence, convergence_difference, _scale, current_convergence);
	}
}
void auto_convergence_auto_hud_uav()
{
	float zr, zl, z;

	stereo_buffers[0].prev_final_separation = -prev_final_separation;
	stereo_buffers[0].separation = -final_separation;
	stereo_buffers[0].raw_separation = -raw_separation;
	stereo_buffers[0].prev_convergence = stereo_buffers[3].convergence;

	stereo_buffers[1].prev_final_separation = prev_final_separation;
	stereo_buffers[1].separation = final_separation;
	stereo_buffers[1].raw_separation = raw_separation;
	stereo_buffers[1].prev_convergence = stereo_buffers[3].convergence;

	stereo_buffers[2].prev_final_separation = -prev_final_separation;
	stereo_buffers[2].separation = -final_separation;
	stereo_buffers[2].raw_separation = -raw_separation;
	stereo_buffers[2].prev_convergence = stereo_buffers[3].convergence;

	stereo_buffers[3].prev_final_separation = prev_final_separation;
	stereo_buffers[3].separation = final_separation;
	stereo_buffers[3].raw_separation = raw_separation;
	stereo_buffers[3].prev_convergence = stereo_buffers[3].convergence;

	result[0].matrix_fail = 0;
	float convergence;
	if (!any(mMatrix) || mMatrix._44 == 1.0f)
	{
		result[0].matrix_fail = 1;
		convergence = auto_convergence(state[0].new_convergence, state[0].new_convergence - stereo_buffers[3].convergence, state[0].current_scale, stereo_buffers[3].convergence);
		state[0].current_hud_offset = _auto_hud_depth(state[0].new_auto_hud_offset, state[0].new_auto_hud_offset - state[0].current_hud_offset, time);
	}
	else {
		zr = zbuffer.Load(int3(0, 0, 0));
		zl = zbuffer.Load(int3(1, 0, 0));

		bool reversed = false;
		if (depth_buffer_func_uav == 5 || depth_buffer_func_uav == 7) 
		{
			z = (zl ? max(zl, zr) : zr);
			reversed = true;
		}
		else {
			z = (zl < 1 ? min(zl, zr) : zr);
		}
		//stereo_buffers[0].nearest_w = z;
		//stereo_buffers[1].nearest_w = z;
		//stereo_buffers[2].nearest_w = z;
		//stereo_buffers[3].nearest_w = z;
		
		if (z > 1.0f || z < 0.0f || (reversed ? z <= 0.0001f : z >= 0.9999))
		{
			convergence = auto_convergence(state[0].new_convergence, state[0].new_convergence - stereo_buffers[3].convergence, state[0].current_scale, stereo_buffers[3].convergence);
			state[0].current_hud_offset = _auto_hud_depth(state[0].new_auto_hud_offset, state[0].new_auto_hud_offset - state[0].current_hud_offset, time);
		}
		else {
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
				/*if (state[0].last_working_near > 0.0f && state[0].last_working_far > 0.0f)
				{
					depth_info.near_dist = state[0].last_working_near;
					depth_info.far_dist = state[0].last_working_far;
					depth_info.w = z_to_w_nearfar(z, reversed, depth_info.near_dist, depth_info.far_dist);
				}*/
			}
			if (IsNaN(depth_info.w) || IsInf(depth_info.w) || depth_info.w <= 0 || depth_info.near_dist >= depth_info.far_dist || depth_info.w < depth_info.near_dist || depth_info.w >= depth_info.far_dist || depth_info.far_dist == 0.0f || depth_info.near_dist == 0.0f || depth_info.near_dist >= 10000 || IsNaN(depth_info.near_dist) || IsInf(depth_info.near_dist) || IsNaN(depth_info.far_dist) || IsInf(depth_info.far_dist))
			{
				convergence = auto_convergence(state[0].new_convergence, state[0].new_convergence - stereo_buffers[3].convergence, state[0].current_scale, stereo_buffers[3].convergence);
				state[0].current_hud_offset = _auto_hud_depth(state[0].new_auto_hud_offset, state[0].new_auto_hud_offset - state[0].current_hud_offset, time);
			}
			else {
				if (depth_info.w >= (depth_info.far_dist * 0.9f) || depth_info.w >= 100000)
				{
					convergence = auto_convergence(state[0].new_convergence, state[0].new_convergence - stereo_buffers[3].convergence, state[0].current_scale, stereo_buffers[3].convergence);
					state[0].current_hud_offset = _auto_hud_depth(state[0].new_auto_hud_offset, state[0].new_auto_hud_offset - state[0].current_hud_offset, time);
				}
				else {
					if (result[0].matrix_fail == 0 && state[0].avg_nearest_w_count < 7200 && z != 0.0f && z != 1.0f && depth_info.w > (depth_info.near_dist * 1.01) && (depth_info.w * depth_info.near_dist) < 1000000)
					{
						state[0].avg_nearest_w_count += 1.0f;
						state[0].avg_nearest_w_sum += (depth_info.w * depth_info.near_dist * depth_info.near_dist);
					}
					float scale = 1.0f;
					float avg_nearest_w = state[0].avg_nearest_w_sum / state[0].avg_nearest_w_count;
					if (avg_nearest_w > 10.0f) {
						scale = 100.0f;
					}
					//if (result[0].matrix_fail == 0) {
					//	state[0].last_working_near = depth_info.near_dist;
					//	state[0].last_working_far = depth_info.far_dist;
					//}
					if (result[0].matrix_fail == 0)
					{
						state[0].last_working_matrix = mMatrix;
					}
					convergence = auto_convergence(depth_info.w, scale, depth_info, stereo_buffers[3].convergence);
					stereo_buffers[0].nearest_w = depth_info.w;
					stereo_buffers[1].nearest_w = depth_info.w;
					stereo_buffers[2].nearest_w = depth_info.w;
					stereo_buffers[3].nearest_w = depth_info.w;
					state[0].current_hud_offset = auto_hud_depth(depth_info.w, state[0].new_convergence, time);
				}
			}
		}
	}

	//float hud_offset = min((final_separation * (stereo_buffers[3].nearest_w - state[0].new_convergence) / stereo_buffers[3].nearest_w), state[0].hud_depth_max_offset_in);
	//zr = zbuffer.Load(int3(0, 0, 0));
	//zl = zbuffer.Load(int3(1, 0, 0));
	//
	stereo_buffers[0].convergence = convergence;
	stereo_buffers[0].hud_offset = -state[0].current_hud_offset;
	stereo_buffers[1].convergence = convergence;
	stereo_buffers[1].hud_offset = state[0].current_hud_offset;
	stereo_buffers[2].convergence = convergence;
	stereo_buffers[2].hud_offset = -state[0].current_hud_offset;
	stereo_buffers[3].convergence = convergence;
	stereo_buffers[3].hud_offset = state[0].current_hud_offset;

	state[0].prev_time = time;
};
void auto_convergence_uav()
{
	float zr, zl, z;

	stereo_buffers[0].prev_final_separation = -prev_final_separation;
	stereo_buffers[0].separation = -final_separation;
	stereo_buffers[0].raw_separation = -raw_separation;
	stereo_buffers[0].prev_convergence = stereo_buffers[3].convergence;

	stereo_buffers[1].prev_final_separation = prev_final_separation;
	stereo_buffers[1].separation = final_separation;
	stereo_buffers[1].raw_separation = raw_separation;
	stereo_buffers[1].prev_convergence = stereo_buffers[3].convergence;

	stereo_buffers[2].prev_final_separation = -prev_final_separation;
	stereo_buffers[2].separation = -final_separation;
	stereo_buffers[2].raw_separation = -raw_separation;
	stereo_buffers[2].prev_convergence = stereo_buffers[3].convergence;

	stereo_buffers[3].prev_final_separation = prev_final_separation;
	stereo_buffers[3].separation = final_separation;
	stereo_buffers[3].raw_separation = raw_separation;
	stereo_buffers[3].prev_convergence = stereo_buffers[3].convergence;

	float convergence;
	result[0].matrix_fail = 0;
	if (!any(mMatrix) || mMatrix._44 == 1.0f)
	{
		result[0].matrix_fail = 1;
		convergence = auto_convergence(state[0].new_convergence, state[0].new_convergence - stereo_buffers[3].convergence, state[0].current_scale, stereo_buffers[3].convergence);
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
		//stereo_buffers[0].nearest_w = z;
		//stereo_buffers[1].nearest_w = z;
		//stereo_buffers[2].nearest_w = z;
		//stereo_buffers[3].nearest_w = z;
		if ((reversed ? z <= 0.0001f : z >= 0.9999) || z < 0.0f || z > 1.0f)
		{
			convergence = auto_convergence(state[0].new_convergence, state[0].new_convergence - stereo_buffers[3].convergence, state[0].current_scale, stereo_buffers[3].convergence);
		}
		else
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
			//if (state[0].last_working_near > 0.0f && state[0].last_working_far > 0.0f)
			//{
			//	depth_info.near_dist = state[0].last_working_near;
			//	depth_info.far_dist = state[0].last_working_far;
			//	depth_info.w = z_to_w_nearfar(z, reversed, depth_info.near_dist, depth_info.far_dist);
			//}
			if (IsNaN(depth_info.w) || IsInf(depth_info.w) || depth_info.w <= 0 || depth_info.near_dist >= depth_info.far_dist || depth_info.w < depth_info.near_dist || depth_info.w >= depth_info.far_dist || depth_info.far_dist == 0.0f || depth_info.near_dist == 0.0f || depth_info.near_dist >= 10000 || IsNaN(depth_info.near_dist) || IsInf(depth_info.near_dist) || IsNaN(depth_info.far_dist) || IsInf(depth_info.far_dist)) 
			{
				convergence = auto_convergence(state[0].new_convergence, state[0].new_convergence - stereo_buffers[3].convergence, state[0].current_scale, stereo_buffers[3].convergence);
			}
			else {
				if (depth_info.w >= (depth_info.far_dist * 0.9f) || depth_info.w >= 100000)
				{
					convergence = auto_convergence(state[0].new_convergence, state[0].new_convergence - stereo_buffers[3].convergence, state[0].current_scale, stereo_buffers[3].convergence);
				}
				else {
					if (result[0].matrix_fail == 0 && state[0].avg_nearest_w_count < 7200 && z != 0.0f && z != 1.0f && depth_info.w > (depth_info.near_dist * 1.01) && (depth_info.w * depth_info.near_dist) < 1000000)
					{
						state[0].avg_nearest_w_count += 1.0f;
						state[0].avg_nearest_w_sum += (depth_info.w * depth_info.near_dist * depth_info.near_dist);
					}
					float scale = 1.0f;
					float avg_nearest_w = state[0].avg_nearest_w_sum / state[0].avg_nearest_w_count;
					if (avg_nearest_w > 10.0f) {
						scale = 100.0f;
					}
					/*if (result[0].matrix_fail == 0) {
						state[0].last_working_near = depth_info.near_dist;
						state[0].last_working_far = depth_info.far_dist;
					}*/
					if (result[0].matrix_fail == 0) {
						state[0].last_working_matrix = mMatrix;
					}
					convergence = auto_convergence(depth_info.w, scale, depth_info, stereo_buffers[3].convergence);
					stereo_buffers[0].nearest_w = depth_info.w;
					stereo_buffers[1].nearest_w = depth_info.w;
					stereo_buffers[2].nearest_w = depth_info.w;
					stereo_buffers[3].nearest_w = depth_info.w;
				}
			}
		}
	}

	stereo_buffers[0].convergence = convergence;
	stereo_buffers[1].convergence = convergence;
	stereo_buffers[2].convergence = convergence;
	stereo_buffers[3].convergence = convergence;

	state[0].prev_time = time;
};
Buffer<float4> stereoParameters : register(t125);
//void nearest_w_auto_hud(out float3 depth_info : SV_Target0)
//{
//	float zr, zl, z;
//	depth_info.y = 1.0;
//	depth_info.z = 0;
//	if (!any(mMatrix) || mMatrix._44 == 1.0f)
//	{
//		depth_info.z = 1;
//		depth_info.x = 1.#QNAN;
//		state[0].current_hud_offset = _auto_hud_depth(state[0].new_auto_hud_offset, state[0].new_auto_hud_offset - state[0].current_hud_offset, time);
//	}
//	else
//	{
//		zr = zbuffer.Load(int3(0, 0, 0));
//		zl = zbuffer.Load(int3(1, 0, 0));
//		bool reversed = false;
//		if (depth_buffer_func == 5 || depth_buffer_func == 7)
//		{
//			reversed = true;
//			z = (zl ? max(zl, zr) : zr);
//		}
//		else {
//			z = (zl < 1 ? min(zl, zr) : zr);
//		}
//
//		if ((reversed ? z <= 0.0001f : z >= 0.9999) || z < 0.0f || z > 1.0f)
//		{
//			depth_info.x = 1.#QNAN;
//			state[0].current_hud_offset = _auto_hud_depth(state[0].new_auto_hud_offset, state[0].new_auto_hud_offset - state[0].current_hud_offset, time);
//		}
//		else
//		{
//			w_depth_info _w_depth_info = z_to_w(z, reversed);
//			depth_info.x = _w_depth_info.w;
//			if (isnan(_w_depth_info.w) || isinf(_w_depth_info.w) || _w_depth_info.w <= 0 || _w_depth_info.near_dist >= _w_depth_info.far_dist || _w_depth_info.w < _w_depth_info.near_dist || _w_depth_info.w >= _w_depth_info.far_dist)
//			{
//				depth_info.z = 1;
//				depth_info.x = 1.#QNAN;
//				state[0].current_hud_offset = _auto_hud_depth(state[0].new_auto_hud_offset, state[0].new_auto_hud_offset - state[0].current_hud_offset, time);
//				/*float scale = 1.0f;
//				float rnd = round(_w_depth_info.near_dist * 100) / 100;
//				if (rnd >= 1.0f)
//				{
//					int n = 2;
//					while (scale == 1.0f && n <= 6)
//					{
//						if ((floor(rnd / pow(10, n)) == 0))
//						{
//							scale = pow(10, n);
//						}
//						n++;
//					}
//				}*/
//				/*float scale = 1.0f;
//				if (_w_depth_info.near_height >= 0.6)
//				{
//					scale = 100.f;
//					float height = 5.0f;
//					while (_w_depth_info.near_height > height)
//					{
//						height *= 10.0f;
//						scale *= 10.f;
//					}
//				}*/
//				if (state[0].avg_nearest_w_count < 18000)
//				{
//					state[0].avg_nearest_w_count += 1;
//					state[0].avg_nearest_w = state[0].avg_nearest_w + _w_depth_info.w / state[0].avg_nearest_w_count;
//				}
//				float scale = 1.0f;
//				if (state[0].avg_nearest_w > 10)
//					scale = 100.0f;
//				depth_info.y = scale;
//			}
//			else
//			{
//				float4 params = stereoParameters.Load(float4(0, 0, 0, 0));
//				state[0].current_hud_offset = auto_hud_depth(depth_info.x, params.y, time);
//				depth_info.y = state[0].current_scale;
//			}
//		}
//	}
//	state[0].prev_time = time;
//};

void nearest_w(out float4 depth_info : SV_Target0)
{
	float zr, zl, z;
	depth_info.y = 0.0;
	depth_info.z = 1.#QNAN;
	depth_info.w = 1.#QNAN;
	if (!any(mMatrix) || mMatrix._44 == 1.0f)
	{
		depth_info.x = 1.#QNAN;
		depth_info.y = 1.0;
	}
	else
	{
		zr = zbuffer.Load(int3(0, 0, 0));
		zl = zbuffer.Load(int3(1, 0, 0));
		bool reversed = false;
		if (depth_buffer_func == 5 || depth_buffer_func == 7)
		{
			reversed = true;
			z = (zl ? max(zl, zr) : zr);
		}
		else {
			z = (zl < 1 ? min(zl, zr) : zr);
		}
		depth_info.z = z;
		if ((reversed ? z <= 0.0001f : z >= 0.9999) || z < 0.0f || z > 1.0f)
		{
			depth_info.x = 1.#QNAN;
		}
		else {
			w_depth_info _w_depth_info = z_to_w(z, reversed, mMatrix);
			depth_info.x = 1.#QNAN;
			if (IsNaN(_w_depth_info.w) || IsInf(_w_depth_info.w) || _w_depth_info.w <= 0 || _w_depth_info.near_dist >= _w_depth_info.far_dist || _w_depth_info.w < _w_depth_info.near_dist || _w_depth_info.w >= _w_depth_info.far_dist || _w_depth_info.far_dist == 0.0f || _w_depth_info.near_dist == 0.0f || _w_depth_info.near_dist >= 10000 || IsNaN(_w_depth_info.near_dist) || IsInf(_w_depth_info.near_dist) || IsNaN(_w_depth_info.far_dist) || IsInf(_w_depth_info.far_dist))
			{
				depth_info.y = 1.0f;
				//if (any(state[0].mLastWorkingMatrix))
				//{
					_w_depth_info = z_to_w(z, reversed, state[0].last_working_matrix);
				//}
				//if (state[0].last_working_near > 0.0f && state[0].last_working_far > 0.0f)
				//{
				//	_w_depth_info.near_dist = state[0].last_working_near;
				//	_w_depth_info.far_dist = state[0].last_working_far;
				//	_w_depth_info.w = z_to_w_nearfar(z, reversed, _w_depth_info.near_dist, _w_depth_info.far_dist);
				//}
			}
			if (!IsNaN(_w_depth_info.w) && !IsInf(_w_depth_info.w) && _w_depth_info.w > 0 && _w_depth_info.near_dist < _w_depth_info.far_dist && _w_depth_info.w >= _w_depth_info.near_dist && _w_depth_info.w < _w_depth_info.far_dist && _w_depth_info.far_dist != 0.0f && _w_depth_info.near_dist != 0.0f && _w_depth_info.near_dist < 10000 && !IsNaN(_w_depth_info.near_dist) && !IsInf(_w_depth_info.near_dist) && !IsNaN(_w_depth_info.far_dist) && !IsInf(_w_depth_info.far_dist))
			{
				if (_w_depth_info.w < (_w_depth_info.far_dist * 0.9f) && _w_depth_info.w < 100000)
				{
					depth_info.x = _w_depth_info.w;
					if (depth_info.y == 0.0f)
					{
						state[0].last_working_matrix = mMatrix;
						depth_info.w = _w_depth_info.near_dist;
					}
					//if (depth_info.y == 0.0f) {
					//	state[0].last_working_near = _w_depth_info.near_dist;
					//	state[0].last_working_far = _w_depth_info.far_dist;
					//}
				}
			}
			/*if (state[0].avg_nearest_w_count < 18000)
			{
				state[0].avg_nearest_w_count += 1;
				state[0].avg_nearest_w = state[0].avg_nearest_w + _w_depth_info.w / state[0].avg_nearest_w_count;
			}
			float scale = 1.0f;
			if (state[0].avg_nearest_w > 10)
				scale = 100.0f;*/
			//depth_info.y = scale;
		}
	}
};
void downscale_half_max_uav(float4 pos : SV_Position0, out float result : SV_Target0)
{
	float x = floor(pos.x) * 2;
	float y = floor(pos.y) * 2;
	if (depth_buffer_func_uav == 5 || depth_buffer_func_uav == 7)
	{
		result = zbuffer.Load(float3(x + 0, y + 0, 0));
		result = max(zbuffer.Load(float3(x + 1, y + 0, 0)), result);
		result = max(zbuffer.Load(float3(x + 0, y + 1, 0)), result);
		result = max(zbuffer.Load(float3(x + 1, y + 1, 0)), result);
	}
	else {
		result = zbuffer.Load(float3(x + 0, y + 0, 0));
		result = min(zbuffer.Load(float3(x + 1, y + 0, 0)), result);
		result = min(zbuffer.Load(float3(x + 0, y + 1, 0)), result);
		result = min(zbuffer.Load(float3(x + 1, y + 1, 0)), result);
	}
}

//void auto_convergence_depth_blend_vs(
//	out float4 pos : SV_Position0,
//	out float depth : TEXCOORD0,
//	uint vertex : SV_VertexID)
//{
//	float2 TexSize;
//	//float elements;
//	zbuffer.GetDimensions(TexSize.x, TexSize.y);
//	float y = floor(vertex / TexSize.x);
//	float x = vertex - (y * TexSize.x);
//	depth = zbuffer.Load(float3(x, y, 0));
//	pos = float4(0, 0, 0, 1);
//};
//void auto_convergence_depth_blend_ps(float4 pos : SV_Position0, float depth : TEXCOORD0, out float result : SV_Target0)
//{
//	result = depth;
//};

RWTexture2D<float> buffer : register(u7);
groupshared float sdata_32_16[32][16];
[numthreads(32, 16, 1)]
void auto_convergence_min_32_16(uint3 groupID : SV_GroupID, uint3 groupThreadID: SV_GroupThreadID, uint3 dispatchThreadId : SV_DispatchThreadID)
{
	float result;
	float x = dispatchThreadId.x * 2;
	float y = dispatchThreadId.y * 2;
	result = buffer.Load(int2(x, y));
	result = min(buffer.Load(int2(x + 1, y + 0)), result);
	result = min(buffer.Load(int2(x + 0, y + 1)), result);
	result = min(buffer.Load(int2(x + 1, y + 1)), result);
	sdata_32_16[groupThreadID.x][groupThreadID.y] = result;
	GroupMemoryBarrierWithGroupSync();

	if (groupThreadID.x < 16 && groupThreadID.y < 8)
	{
		x = groupThreadID.x * 2;
		y = groupThreadID.y * 2;
		result = sdata_32_16[x][y];
		result = min(sdata_32_16[x + 1][y + 0], result);
		result = min(sdata_32_16[x + 0][y + 1], result);
		result = min(sdata_32_16[x + 1][y + 1], result);
		sdata_32_16[groupThreadID.x][groupThreadID.y] = result;
	}
	GroupMemoryBarrierWithGroupSync();

	if (groupThreadID.x < 8 && groupThreadID.y < 4)
	{
		x = groupThreadID.x * 2;
		y = groupThreadID.y * 2;
		result = sdata_32_16[x][y];
		result = min(sdata_32_16[x + 1][y + 0], result);
		result = min(sdata_32_16[x + 0][y + 1], result);
		result = min(sdata_32_16[x + 1][y + 1], result);
		sdata_32_16[groupThreadID.x][groupThreadID.y] = result;
	}
	GroupMemoryBarrierWithGroupSync();

	if (groupThreadID.x < 4 && groupThreadID.y < 2)
	{
		x = groupThreadID.x * 2;
		y = groupThreadID.y * 2;
		result = sdata_32_16[x][y];
		result = min(sdata_32_16[x + 1][y + 0], result);
		result = min(sdata_32_16[x + 0][y + 1], result);
		result = min(sdata_32_16[x + 1][y + 1], result);
		sdata_32_16[groupThreadID.x][groupThreadID.y] = result;
	}
	GroupMemoryBarrierWithGroupSync();

	if (groupThreadID.x < 2 && groupThreadID.y == 0)
	{
		x = groupThreadID.x * 2;
		y = groupThreadID.y * 2;
		result = sdata_32_16[x][y];
		result = min(sdata_32_16[x + 1][y + 0], result);
		result = min(sdata_32_16[x + 0][y + 1], result);
		result = min(sdata_32_16[x + 1][y + 1], result);
		buffer[int2((2 * groupID.x) + groupThreadID.x, groupID.y)] = result;
	}
};
groupshared float sdata_4_2[4][2];
[numthreads(4, 2, 1)]
void auto_convergence_min_4_2(uint3 groupID : SV_GroupID, uint3 groupThreadID : SV_GroupThreadID, uint3 dispatchThreadId : SV_DispatchThreadID)
{
	float result;
	float x = dispatchThreadId.x * 2;
	float y = dispatchThreadId.y * 2;
	result = buffer.Load(int2(x, y));
	result = min(buffer.Load(int2(x + 1, y + 0)), result);
	result = min(buffer.Load(int2(x + 0, y + 1)), result);
	result = min(buffer.Load(int2(x + 1, y + 1)), result);
	sdata_4_2[groupThreadID.x][groupThreadID.y] = result;
	GroupMemoryBarrierWithGroupSync();

	if (groupThreadID.x < 2 && groupThreadID.y == 0)
	{
		x = groupThreadID.x * 2;
		y = groupThreadID.y * 2;
		result = sdata_4_2[x][y];
		result = min(sdata_4_2[x + 1][y + 0], result);
		result = min(sdata_4_2[x + 0][y + 1], result);
		result = min(sdata_4_2[x + 1][y + 1], result);
		buffer[int2((2 * groupID.x) + groupThreadID.x, groupID.y)] = result;
	}
};
[numthreads(32, 16, 1)]
void auto_convergence_max_32_16(uint3 groupID : SV_GroupID, uint3 groupThreadID : SV_GroupThreadID, uint3 dispatchThreadId : SV_DispatchThreadID)
{
	float result;
	float x = dispatchThreadId.x * 2;
	float y = dispatchThreadId.y * 2;
	result = buffer.Load(int2(x, y));
	result = max(buffer.Load(int2(x + 1, y + 0)), result);
	result = max(buffer.Load(int2(x + 0, y + 1)), result);
	result = max(buffer.Load(int2(x + 1, y + 1)), result);
	sdata_32_16[groupThreadID.x][groupThreadID.y] = result;
	GroupMemoryBarrierWithGroupSync();

	if (groupThreadID.x < 16 && groupThreadID.y < 8)
	{
		x = groupThreadID.x * 2;
		y = groupThreadID.y * 2;
		result = sdata_32_16[x][y];
		result = max(sdata_32_16[x + 1][y + 0], result);
		result = max(sdata_32_16[x + 0][y + 1], result);
		result = max(sdata_32_16[x + 1][y + 1], result);
		sdata_32_16[groupThreadID.x][groupThreadID.y] = result;
	}
	GroupMemoryBarrierWithGroupSync();

	if (groupThreadID.x < 8 && groupThreadID.y < 4)
	{
		x = groupThreadID.x * 2;
		y = groupThreadID.y * 2;
		result = sdata_32_16[x][y];
		result = max(sdata_32_16[x + 1][y + 0], result);
		result = max(sdata_32_16[x + 0][y + 1], result);
		result = max(sdata_32_16[x + 1][y + 1], result);
		sdata_32_16[groupThreadID.x][groupThreadID.y] = result;
	}
	GroupMemoryBarrierWithGroupSync();

	if (groupThreadID.x < 4 && groupThreadID.y < 2)
	{
		x = groupThreadID.x * 2;
		y = groupThreadID.y * 2;
		result = sdata_32_16[x][y];
		result = max(sdata_32_16[x + 1][y + 0], result);
		result = max(sdata_32_16[x + 0][y + 1], result);
		result = max(sdata_32_16[x + 1][y + 1], result);
		sdata_32_16[groupThreadID.x][groupThreadID.y] = result;
	}
	GroupMemoryBarrierWithGroupSync();

	if (groupThreadID.x < 2 && groupThreadID.y == 0)
	{
		x = groupThreadID.x * 2;
		y = groupThreadID.y * 2;
		result = sdata_32_16[x][y];
		result = max(sdata_32_16[x + 1][y + 0], result);
		result = max(sdata_32_16[x + 0][y + 1], result);
		result = max(sdata_32_16[x + 1][y + 1], result);
		buffer[int2((2 * groupID.x) + groupThreadID.x, groupID.y)] = result;
	}
};
[numthreads(4, 2, 1)]
void auto_convergence_max_4_2(uint3 groupID : SV_GroupID, uint3 groupThreadID : SV_GroupThreadID, uint3 dispatchThreadId : SV_DispatchThreadID)
{
	float result;
	float x = dispatchThreadId.x * 2;
	float y = dispatchThreadId.y * 2;
	result = buffer.Load(int2(x, y));
	result = max(buffer.Load(int2(x + 1, y + 0)), result);
	result = max(buffer.Load(int2(x + 0, y + 1)), result);
	result = max(buffer.Load(int2(x + 1, y + 1)), result);
	sdata_4_2[groupThreadID.x][groupThreadID.y] = result;
	GroupMemoryBarrierWithGroupSync();

	if (groupThreadID.x < 2 && groupThreadID.y == 0)
	{
		x = groupThreadID.x * 2;
		y = groupThreadID.y * 2;
		result = sdata_4_2[x][y];
		result = max(sdata_4_2[x + 1][y + 0], result);
		result = max(sdata_4_2[x + 0][y + 1], result);
		result = max(sdata_4_2[x + 1][y + 1], result);
		buffer[int2((2 * groupID.x) + groupThreadID.x, groupID.y)] = result;
	}
};





//RWTexture2D<float> buffer : register(u7);
//groupshared float sdata_32_16[128][64];
//[numthreads(32, 16, 1)]
//void auto_convergence_min_32_16(uint3 groupID : SV_GroupID, uint3 groupThreadID : SV_GroupThreadID, uint3 dispatchThreadId : SV_DispatchThreadID)
//{
//	float result;
//	float x = dispatchThreadId.x * 2;
//	float y = dispatchThreadId.y * 2;
//	result = buffer.Load(float3(x + 0, y + 0, 0));
//	result = min(buffer.Load(float3(x + 1, y + 0, 0)), result);
//	result = min(buffer.Load(float3(x + 0, y + 1, 0)), result);
//	result = min(buffer.Load(float3(x + 1, y + 1, 0)), result);
//	sdata_32_16[dispatchThreadId.x][dispatchThreadId.y] = result;
//	GroupMemoryBarrierWithGroupSync();
//
//	if (groupThreadID.x < 16 && groupThreadID.y < 8)
//	{
//		x = dispatchThreadId.x * 2;
//		y = dispatchThreadId.y * 2;
//		result = sdata_32_16[x][y];
//		result = min(sdata_32_16[x + 1][y + 0], result);
//		result = min(sdata_32_16[x + 0][y + 1], result);
//		result = min(sdata_32_16[x + 1][y + 1], result);
//		sdata_32_16[dispatchThreadId.x][dispatchThreadId.y] = result;
//	}
//	GroupMemoryBarrierWithGroupSync();
//
//	if (groupThreadID.x < 8 && groupThreadID.y < 4)
//	{
//		x = dispatchThreadId.x * 2;
//		y = dispatchThreadId.y * 2;
//		result = sdata_32_16[x][y];
//		result = min(sdata_32_16[x + 1][y + 0], result);
//		result = min(sdata_32_16[x + 0][y + 1], result);
//		result = min(sdata_32_16[x + 1][y + 1], result);
//		sdata_32_16[dispatchThreadId.x][dispatchThreadId.y] = result;
//	}
//	GroupMemoryBarrierWithGroupSync();
//
//	if (groupThreadID.x < 4 && groupThreadID.y < 2)
//	{
//		x = dispatchThreadId.x * 2;
//		y = dispatchThreadId.y * 2;
//		result = sdata_32_16[x][y];
//		result = min(sdata_32_16[x + 1][y + 0], result);
//		result = min(sdata_32_16[x + 0][y + 1], result);
//		result = min(sdata_32_16[x + 1][y + 1], result);
//		sdata_32_16[dispatchThreadId.x][dispatchThreadId.y] = result;
//	}
//	GroupMemoryBarrierWithGroupSync();
//
//	if (groupThreadID.x < 2 && groupThreadID.y == 0)
//	{
//		x = dispatchThreadId.x * 2;
//		y = dispatchThreadId.y * 2;
//		result = sdata_32_16[x][y];
//		result = min(sdata_32_16[x + 1][y + 0], result);
//		result = min(sdata_32_16[x + 0][y + 1], result);
//		result = min(sdata_32_16[x + 1][y + 1], result);
//		buffer[float2(dispatchThreadId.x, dispatchThreadId.y)] = result;
//		//buffer[float2((2 * groupID.x) + groupThreadID.x, groupID.y)] = result;
//	}
//};
////void auto_convergence_min_32_16(uint3 groupID : SV_GroupID, uint3 groupThreadID: SV_GroupThreadID, uint3 dispatchThreadId : SV_DispatchThreadID)
////{
////	float result;
////	float x = dispatchThreadId.x * 2;
////	float y = dispatchThreadId.y * 2;
////	result = buffer.Load(float3(x + 0, y + 0, 0));
////	result = min(buffer.Load(float3(x + 1, y + 0, 0)), result);
////	result = min(buffer.Load(float3(x + 0, y + 1, 0)), result);
////	result = min(buffer.Load(float3(x + 1, y + 1, 0)), result);
////	sdata_32_16[groupThreadID.x][groupThreadID.y] = result;
////	GroupMemoryBarrierWithGroupSync();
////
////	if (groupThreadID.x < 16 && groupThreadID.y < 8)
////	{
////		x = groupThreadID.x * 2;
////		y = groupThreadID.y * 2;
////		result = sdata_32_16[x][y];
////		result = min(sdata_32_16[x + 1][y + 0], result);
////		result = min(sdata_32_16[x + 0][y + 1], result);
////		result = min(sdata_32_16[x + 1][y + 1], result);
////		sdata_32_16[groupThreadID.x][groupThreadID.y] = result;
////	}
////	GroupMemoryBarrierWithGroupSync();
////
////	if (groupThreadID.x < 8 && groupThreadID.y < 4)
////	{
////		x = groupThreadID.x * 2;
////		y = groupThreadID.y * 2;
////		result = sdata_32_16[x][y];
////		result = min(sdata_32_16[x + 1][y + 0], result);
////		result = min(sdata_32_16[x + 0][y + 1], result);
////		result = min(sdata_32_16[x + 1][y + 1], result);
////		sdata_32_16[groupThreadID.x][groupThreadID.y] = result;
////	}
////	GroupMemoryBarrierWithGroupSync();
////
////	if (groupThreadID.x < 4 && groupThreadID.y < 2)
////	{
////		x = groupThreadID.x * 2;
////		y = groupThreadID.y * 2;
////		result = sdata_32_16[x][y];
////		result = min(sdata_32_16[x + 1][y + 0], result);
////		result = min(sdata_32_16[x + 0][y + 1], result);
////		result = min(sdata_32_16[x + 1][y + 1], result);
////		sdata_32_16[groupThreadID.x][groupThreadID.y] = result;
////	}
////	GroupMemoryBarrierWithGroupSync();
////
////	if (groupThreadID.x < 2 && groupThreadID.y == 0)
////	{
////		x = groupThreadID.x * 2;
////		y = groupThreadID.y * 2;
////		result = sdata_32_16[x][y];
////		result = min(sdata_32_16[x + 1][y + 0], result);
////		result = min(sdata_32_16[x + 0][y + 1], result);
////		result = min(sdata_32_16[x + 1][y + 1], result);
////		buffer[float2((2 * groupID.x) + groupThreadID.x, groupID.y)] = result;
////	}
////};
//groupshared float sdata_4_2[4][2];
////[numthreads(4, 2, 1)]
////void auto_convergence_min_4_2(uint3 groupID : SV_GroupID, uint3 groupThreadID : SV_GroupThreadID, uint3 dispatchThreadId : SV_DispatchThreadID)
////{
////	float result;
////	float x = dispatchThreadId.x * 2;
////	float y = dispatchThreadId.y * 2;
////	result = buffer.Load(float3(x + 0, y + 0, 0));
////	result = min(buffer.Load(float3(x + 1, y + 0, 0)), result);
////	result = min(buffer.Load(float3(x + 0, y + 1, 0)), result);
////	result = min(buffer.Load(float3(x + 1, y + 1, 0)), result);
////	sdata_4_2[groupThreadID.x][groupThreadID.y] = result;
////	GroupMemoryBarrierWithGroupSync();
////
////	if (groupThreadID.x < 2 && groupThreadID.y == 0)
////	{
////		x = groupThreadID.x * 2;
////		y = groupThreadID.y * 2;
////		result = sdata_4_2[x][y];
////		result = min(sdata_4_2[x + 1][y + 0], result);
////		result = min(sdata_4_2[x + 0][y + 1], result);
////		result = min(sdata_4_2[x + 1][y + 1], result);
////		buffer[float2((2 * groupID.x) + groupThreadID.x, groupID.y)] = result;
////	}
////};
//[numthreads(4, 2, 1)]
//void auto_convergence_min_4_2(uint3 groupID : SV_GroupID, uint3 groupThreadID : SV_GroupThreadID, uint3 dispatchThreadId : SV_DispatchThreadID)
//{
//	float result;
//	float x = dispatchThreadId.x * 2;
//	float y = dispatchThreadId.y * 2;
//	result = buffer.Load(float3(x + 0, y + 0, 0));
//	result = min(buffer.Load(float3(x + 1, y + 0, 0)), result);
//	result = min(buffer.Load(float3(x + 0, y + 1, 0)), result);
//	result = min(buffer.Load(float3(x + 1, y + 1, 0)), result);
//	sdata_4_2[dispatchThreadId.x][dispatchThreadId.y] = result;
//	GroupMemoryBarrierWithGroupSync();
//
//	if (groupThreadID.x < 2 && groupThreadID.y == 0)
//	{
//		x = dispatchThreadId.x * 2;
//		y = dispatchThreadId.y * 2;
//		result = sdata_4_2[x][y];
//		result = min(sdata_4_2[x + 1][y + 0], result);
//		result = min(sdata_4_2[x + 0][y + 1], result);
//		result = min(sdata_4_2[x + 1][y + 1], result);
//		buffer[float2(dispatchThreadId.x, dispatchThreadId.y)] = result;
//		//buffer[float2((2 * groupID.x) + groupThreadID.x, groupID.y)] = result;
//	}
//};
//[numthreads(32, 16, 1)]
//void auto_convergence_max_32_16(uint3 groupID : SV_GroupID, uint3 groupThreadID : SV_GroupThreadID, uint3 dispatchThreadId : SV_DispatchThreadID)
//{
//	float result;
//	float x = dispatchThreadId.x * 2;
//	float y = dispatchThreadId.y * 2;
//	result = buffer.Load(float3(x + 0, y + 0, 0));
//	result = max(buffer.Load(float3(x + 1, y + 0, 0)), result);
//	result = max(buffer.Load(float3(x + 0, y + 1, 0)), result);
//	result = max(buffer.Load(float3(x + 1, y + 1, 0)), result);
//	sdata_32_16[dispatchThreadId.x][dispatchThreadId.y] = result;
//	GroupMemoryBarrierWithGroupSync();
//
//	if (groupThreadID.x < 16 && groupThreadID.y < 8)
//	{
//		x = dispatchThreadId.x * 2;
//		y = dispatchThreadId.y * 2;
//		result = sdata_32_16[x][y];
//		result = max(sdata_32_16[x + 1][y + 0], result);
//		result = max(sdata_32_16[x + 0][y + 1], result);
//		result = max(sdata_32_16[x + 1][y + 1], result);
//		sdata_32_16[dispatchThreadId.x][dispatchThreadId.y] = result;
//	}
//	GroupMemoryBarrierWithGroupSync();
//
//	if (groupThreadID.x < 8 && groupThreadID.y < 4)
//	{
//		x = dispatchThreadId.x * 2;
//		y = dispatchThreadId.y * 2;
//		result = sdata_32_16[x][y];
//		result = max(sdata_32_16[x + 1][y + 0], result);
//		result = max(sdata_32_16[x + 0][y + 1], result);
//		result = max(sdata_32_16[x + 1][y + 1], result);
//		sdata_32_16[dispatchThreadId.x][dispatchThreadId.y] = result;
//	}
//	GroupMemoryBarrierWithGroupSync();
//
//	if (groupThreadID.x < 4 && groupThreadID.y < 2)
//	{
//		x = dispatchThreadId.x * 2;
//		y = dispatchThreadId.y * 2;
//		result = sdata_32_16[x][y];
//		result = max(sdata_32_16[x + 1][y + 0], result);
//		result = max(sdata_32_16[x + 0][y + 1], result);
//		result = max(sdata_32_16[x + 1][y + 1], result);
//		sdata_32_16[dispatchThreadId.x][dispatchThreadId.y] = result;
//	}
//	GroupMemoryBarrierWithGroupSync();
//
//	if (groupThreadID.x < 2 && groupThreadID.y == 0)
//	{
//		x = dispatchThreadId.x * 2;
//		y = dispatchThreadId.y * 2;
//		result = sdata_32_16[x][y];
//		result = max(sdata_32_16[x + 1][y + 0], result);
//		result = max(sdata_32_16[x + 0][y + 1], result);
//		result = max(sdata_32_16[x + 1][y + 1], result);
//		buffer[float2(dispatchThreadId.x, dispatchThreadId.y)] = result;
//		//buffer[float2((2 * groupID.x) + groupThreadID.x, groupID.y)] = result;
//	}
//};
//[numthreads(4, 2, 1)]
//void auto_convergence_max_4_2(uint3 groupID : SV_GroupID, uint3 groupThreadID : SV_GroupThreadID, uint3 dispatchThreadId : SV_DispatchThreadID)
//{
//	float result;
//	float x = dispatchThreadId.x * 2;
//	float y = dispatchThreadId.y * 2;
//	result = buffer.Load(float3(x + 0, y + 0, 0));
//	result = max(buffer.Load(float3(x + 1, y + 0, 0)), result);
//	result = max(buffer.Load(float3(x + 0, y + 1, 0)), result);
//	result = max(buffer.Load(float3(x + 1, y + 1, 0)), result);
//	sdata_4_2[dispatchThreadId.x][dispatchThreadId.y] = result;
//	GroupMemoryBarrierWithGroupSync();
//
//	if (groupThreadID.x < 2 && groupThreadID.y == 0)
//	{
//		x = dispatchThreadId.x * 2;
//		y = dispatchThreadId.y * 2;
//		result = sdata_4_2[x][y];
//		result = max(sdata_4_2[x + 1][y + 0], result);
//		result = max(sdata_4_2[x + 0][y + 1], result);
//		result = max(sdata_4_2[x + 1][y + 1], result);
//		buffer[float2(dispatchThreadId.x, dispatchThreadId.y)] = result;
//		//buffer[float2((2 * groupID.x) + groupThreadID.x, groupID.y)] = result;
//	}
//};