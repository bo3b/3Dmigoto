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
RWStructuredBuffer<struct stereoParams> stereo_buffers : register(u3);
struct auto_conv_result
{
	uint matrix_fail;
};
RWStructuredBuffer<struct auto_conv_result> result : register(u1);
cbuffer cbMatrix : register(b12)
{
	float4x4 mMatrix : packoffset(c0);
};
cbuffer cbMatrixInfo : register(b11)
{
	float mDP4;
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
	//float hud_depth_max_offset_in;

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

	//float last_working_near;
	//float last_working_far;
};
RWStructuredBuffer<struct auto_convergence_uav_gpu> state : register(u2);
Texture2D<float> zbuffer : register(t110);
struct Plane
{
	float a, b, c, d;
};
struct w_depth_info
{
	float w;
	//float one_percent_near_far;
	float3 origin;
	float near_dist;
	//float half_z_dist;
	float far_dist;
	float partialfar_dist;
	//float partial_far_height;
	//float fovy;
	//float near_height;
	//float far_height;
};
static float FLT_MAX = 3.402823466e+38F;
bool IsNaN(float x)
{
	return (asuint(x) & 0x7fffffff) > 0x7f800000;
}
bool IsInf(float x)
{
	return (min(x, FLT_MAX) != x || max(x, -FLT_MAX) != x);
}
float4x4 inverse(float4x4 m) {
	float n11 = m[0][0], n12 = m[1][0], n13 = m[2][0], n14 = m[3][0];
	float n21 = m[0][1], n22 = m[1][1], n23 = m[2][1], n24 = m[3][1];
	float n31 = m[0][2], n32 = m[1][2], n33 = m[2][2], n34 = m[3][2];
	float n41 = m[0][3], n42 = m[1][3], n43 = m[2][3], n44 = m[3][3];

	float t11 = n23 * n34 * n42 - n24 * n33 * n42 + n24 * n32 * n43 - n22 * n34 * n43 - n23 * n32 * n44 + n22 * n33 * n44;
	float t12 = n14 * n33 * n42 - n13 * n34 * n42 - n14 * n32 * n43 + n12 * n34 * n43 + n13 * n32 * n44 - n12 * n33 * n44;
	float t13 = n13 * n24 * n42 - n14 * n23 * n42 + n14 * n22 * n43 - n12 * n24 * n43 - n13 * n22 * n44 + n12 * n23 * n44;
	float t14 = n14 * n23 * n32 - n13 * n24 * n32 - n14 * n22 * n33 + n12 * n24 * n33 + n13 * n22 * n34 - n12 * n23 * n34;

	float det = n11 * t11 + n21 * t12 + n31 * t13 + n41 * t14;
	float idet = 1.0f / det;

	float4x4 ret;

	ret[0][0] = t11 * idet;
	ret[0][1] = (n24 * n33 * n41 - n23 * n34 * n41 - n24 * n31 * n43 + n21 * n34 * n43 + n23 * n31 * n44 - n21 * n33 * n44) * idet;
	ret[0][2] = (n22 * n34 * n41 - n24 * n32 * n41 + n24 * n31 * n42 - n21 * n34 * n42 - n22 * n31 * n44 + n21 * n32 * n44) * idet;
	ret[0][3] = (n23 * n32 * n41 - n22 * n33 * n41 - n23 * n31 * n42 + n21 * n33 * n42 + n22 * n31 * n43 - n21 * n32 * n43) * idet;

	ret[1][0] = t12 * idet;
	ret[1][1] = (n13 * n34 * n41 - n14 * n33 * n41 + n14 * n31 * n43 - n11 * n34 * n43 - n13 * n31 * n44 + n11 * n33 * n44) * idet;
	ret[1][2] = (n14 * n32 * n41 - n12 * n34 * n41 - n14 * n31 * n42 + n11 * n34 * n42 + n12 * n31 * n44 - n11 * n32 * n44) * idet;
	ret[1][3] = (n12 * n33 * n41 - n13 * n32 * n41 + n13 * n31 * n42 - n11 * n33 * n42 - n12 * n31 * n43 + n11 * n32 * n43) * idet;

	ret[2][0] = t13 * idet;
	ret[2][1] = (n14 * n23 * n41 - n13 * n24 * n41 - n14 * n21 * n43 + n11 * n24 * n43 + n13 * n21 * n44 - n11 * n23 * n44) * idet;
	ret[2][2] = (n12 * n24 * n41 - n14 * n22 * n41 + n14 * n21 * n42 - n11 * n24 * n42 - n12 * n21 * n44 + n11 * n22 * n44) * idet;
	ret[2][3] = (n13 * n22 * n41 - n12 * n23 * n41 - n13 * n21 * n42 + n11 * n23 * n42 + n12 * n21 * n43 - n11 * n22 * n43) * idet;

	ret[3][0] = t14 * idet;
	ret[3][1] = (n13 * n24 * n31 - n14 * n23 * n31 + n14 * n21 * n33 - n11 * n24 * n33 - n13 * n21 * n34 + n11 * n23 * n34) * idet;
	ret[3][2] = (n14 * n22 * n31 - n12 * n24 * n31 - n14 * n21 * n32 + n11 * n24 * n32 + n12 * n21 * n34 - n11 * n22 * n34) * idet;
	ret[3][3] = (n12 * n23 * n31 - n13 * n22 * n31 + n13 * n21 * n32 - n11 * n23 * n32 - n12 * n21 * n33 + n11 * n22 * n33) * idet;

	return ret;
};
float z_to_w_nearfar(float z, bool reversed, float near, float far)
{
	float _z = z;
	if (reversed)
		_z = 1.0f - _z;
	return (near * far) / (far - _z * (far - near));
}

w_depth_info z_to_w(float z, bool reversed, float4x4 mat)
{
	w_depth_info depth_info;
	Plane near_plane;
	Plane left_plane;
	Plane right_plane;
	Plane top_plane;
	float mag;
	float4 pos;
	float4 near_pos;
	//	float4 near_top_pos;
		//float4 half_z_pos;
	float4 far_pos;
	float4 partialfar_pos;

	//float4 far_top_pos;
	//float4 partial_far_top_pos;

	if (mDP4)
	{
		//Left clipping plane
		left_plane.a = mat._14 + mat._11;
		left_plane.b = mat._24 + mat._21;
		left_plane.c = mat._34 + mat._31;
		left_plane.d = mat._44 + mat._41;
		mag = sqrt(left_plane.a * left_plane.a + left_plane.b * left_plane.b + left_plane.c * left_plane.c);
		left_plane.a = left_plane.a / mag;
		left_plane.b = left_plane.b / mag;
		left_plane.c = left_plane.c / mag;
		left_plane.d = left_plane.d / mag;
		// Right clipping plane
		right_plane.a = mat._14 - mat._11;
		right_plane.b = mat._24 - mat._21;
		right_plane.c = mat._34 - mat._31;
		right_plane.d = mat._44 - mat._41;
		mag = sqrt(right_plane.a * right_plane.a + right_plane.b * right_plane.b + right_plane.c * right_plane.c);
		right_plane.a = right_plane.a / mag;
		right_plane.b = right_plane.b / mag;
		right_plane.c = right_plane.c / mag;
		right_plane.d = right_plane.d / mag;
		//Top clipping plane
		top_plane.a = mat._14 - mat._12;
		top_plane.b = mat._24 - mat._22;
		top_plane.c = mat._34 - mat._32;
		top_plane.d = mat._44 - mat._42;
		mag = sqrt(top_plane.a * top_plane.a + top_plane.b * top_plane.b + top_plane.c * top_plane.c);
		top_plane.a = top_plane.a / mag;
		top_plane.b = top_plane.b / mag;
		top_plane.c = top_plane.c / mag;
		top_plane.d = top_plane.d / mag;

		if (reversed)
		{
			depth_info.far_dist = -(mat._43 / ((mat._33 * mat._34)));
			if (IsInf(depth_info.far_dist)) {
				depth_info.far_dist = -(mat._43 / ((mat._33 * mat._34) - 0.0001));
			}
			depth_info.near_dist = (depth_info.far_dist * mat._43) / (mat._43 + depth_info.far_dist);
		}
		else {
			depth_info.far_dist = -(mat._43 / ((mat._33 * mat._34) - 1));
			if (IsInf(depth_info.far_dist)) {
				depth_info.far_dist = -(mat._43 / ((mat._33 * mat._34) - 0.9999));
			}
			depth_info.near_dist = (depth_info.far_dist * mat._43) / (mat._43 - depth_info.far_dist);
		}
	}
	else {
		//Left clipping plane
		left_plane.a = mat._41 + mat._11;
		left_plane.b = mat._42 + mat._12;
		left_plane.c = mat._43 + mat._13;
		left_plane.d = mat._44 + mat._14;
		mag = sqrt(left_plane.a * left_plane.a + left_plane.b * left_plane.b + left_plane.c * left_plane.c);
		left_plane.a = left_plane.a / mag;
		left_plane.b = left_plane.b / mag;
		left_plane.c = left_plane.c / mag;
		left_plane.d = left_plane.d / mag;
		// Right clipping plane
		right_plane.a = mat._41 - mat._11;
		right_plane.b = mat._42 - mat._12;
		right_plane.c = mat._43 - mat._13;
		right_plane.d = mat._44 - mat._14;
		mag = sqrt(right_plane.a * right_plane.a + right_plane.b * right_plane.b + right_plane.c * right_plane.c);
		right_plane.a = right_plane.a / mag;
		right_plane.b = right_plane.b / mag;
		right_plane.c = right_plane.c / mag;
		right_plane.d = right_plane.d / mag;
		//Top clipping plane
		top_plane.a = mat._41 - mat._21;
		top_plane.b = mat._42 - mat._22;
		top_plane.c = mat._43 - mat._23;
		top_plane.d = mat._44 - mat._24;
		mag = sqrt(top_plane.a * top_plane.a + top_plane.b * top_plane.b + top_plane.c * top_plane.c);
		top_plane.a = top_plane.a / mag;
		top_plane.b = top_plane.b / mag;
		top_plane.c = top_plane.c / mag;
		top_plane.d = top_plane.d / mag;

		if (reversed)
		{
			depth_info.far_dist = -(mat._34 / ((mat._33 * mat._43)));
			if (IsInf(depth_info.far_dist)) {
				depth_info.far_dist = -(mat._34 / ((mat._33 * mat._43) - 0.0001));
			}
			depth_info.near_dist = (depth_info.far_dist * mat._34) / (mat._34 + depth_info.far_dist);
		}
		else {
			depth_info.far_dist = -(mat._34 / ((mat._33 * mat._43) - 1));
			if (IsInf(depth_info.far_dist)) {
				depth_info.far_dist = -(mat._34 / ((mat._33 * mat._43) - 0.9999));
			}
			depth_info.near_dist = (depth_info.far_dist * mat._34) / (mat._34 - depth_info.far_dist);
		}
	}

	float a = left_plane.a;
	float b = left_plane.b;
	float c = left_plane.c;
	float d = left_plane.d;
	float e = right_plane.a;
	float f = right_plane.b;
	float g = right_plane.c;
	float h = right_plane.d;
	float i = top_plane.a;
	float j = top_plane.b;
	float k = top_plane.c;
	float l = top_plane.d;
	depth_info.origin.x = -((b * (h * k - g * l) + c * (f * l - h * j) + d * (g * j - f * k)) / (a * (g * j - f * k) + b * (e * k - g * i) + c * (f * i - e * j)));
	if (IsInf(depth_info.origin.x))
	{
		//float fovy = 2 * atan(1 / mMatrix._11);
		//depth_info.near_height = 2 * (tan(fovy / 2) * depth_info.near_dist);
		depth_info.w = z_to_w_nearfar(z, reversed, depth_info.near_dist, depth_info.far_dist);
		//depth_info.one_percent_near_far = (depth_info.far_dist - depth_info.near_dist) / 100.f;
		return depth_info;
	}
	depth_info.origin.y = -((((g * i - e * k) * depth_info.origin.x) + (g * l - h * k)) / (g * j - f * k));
	depth_info.origin.z = -(((j * depth_info.origin.y) + (i * depth_info.origin.x) + l) / k);

	if (mDP4)
	{
		float4x4 mInverse = inverse(mat);
		if (IsInf(mInverse[0][0]) || IsNaN(mInverse[0][0]))
		{
			//float fovy = 2 * atan(1 / mMatrix._11);
			//depth_info.near_height = 2 * (tan(fovy / 2) * depth_info.near_dist);
			depth_info.w = z_to_w_nearfar(z, reversed, depth_info.near_dist, depth_info.far_dist);
			//depth_info.one_percent_near_far = (depth_info.far_dist - depth_info.near_dist) / 100.f;
			return depth_info;
		}
		pos.x = mInverse[2][0] * z + mInverse[3][0];
		pos.y = mInverse[2][1] * z + mInverse[3][1];
		pos.z = mInverse[2][2] * z + mInverse[3][2];
		pos.w = mInverse[2][3] * z + mInverse[3][3];

		if (reversed)
		{
			near_pos.x = mInverse[2][0] + mInverse[3][0];
			near_pos.y = mInverse[2][1] + mInverse[3][1];
			near_pos.z = mInverse[2][2] + mInverse[3][2];
			near_pos.w = mInverse[2][3] + mInverse[3][3];

			//near_top_pos.x = mInverse[1][0] + mInverse[2][0] + mInverse[3][0];
			//near_top_pos.y = mInverse[1][1] + mInverse[2][1] + mInverse[3][1];
			//near_top_pos.z = mInverse[1][2] + mInverse[2][2] + mInverse[3][2];
			//near_top_pos.w = mInverse[1][3] + mInverse[2][3] + mInverse[3][3];

			//half_z_pos.x = mInverse[2][0] * 0.2 + mInverse[3][0];
			//half_z_pos.y = mInverse[2][1] * 0.2 + mInverse[3][1];
			//half_z_pos.z = mInverse[2][2] * 0.2 + mInverse[3][2];
			//half_z_pos.w = mInverse[2][3] * 0.2 + mInverse[3][3];

			partialfar_pos.x = mInverse[2][0] * 0.0001 + mInverse[3][0];
			partialfar_pos.y = mInverse[2][1] * 0.0001 + mInverse[3][1];
			partialfar_pos.z = mInverse[2][2] * 0.0001 + mInverse[3][2];
			partialfar_pos.w = mInverse[2][3] * 0.0001 + mInverse[3][3];

			//partial_far_top_pos.x = mInverse[1][0] + mInverse[2][0] * 0.0001 + mInverse[3][0];
			//partial_far_top_pos.y = mInverse[1][1] + mInverse[2][1] * 0.0001 + mInverse[3][1];
			//partial_far_top_pos.z = mInverse[1][2] + mInverse[2][2] * 0.0001 + mInverse[3][2];
			//partial_far_top_pos.w = mInverse[1][3] + mInverse[2][3] * 0.0001 + mInverse[3][3];

			far_pos.x = mInverse[3][0];
			far_pos.y = mInverse[3][1];
			far_pos.z = mInverse[3][2];
			far_pos.w = mInverse[3][3];

			//far_top_pos.x = mInverse[1][0] + mInverse[3][0];
			//far_top_pos.y = mInverse[1][1] + mInverse[3][1];
			//far_top_pos.z = mInverse[1][2] + mInverse[3][2];
			//far_top_pos.w = mInverse[1][3] + mInverse[3][3];

		}
		else {
			near_pos.x = mInverse[3][0];
			near_pos.y = mInverse[3][1];
			near_pos.z = mInverse[3][2];
			near_pos.w = mInverse[3][3];

			/*near_top_pos.x = mInverse[1][0] + mInverse[3][0];
			near_top_pos.y = mInverse[1][1] + mInverse[3][1];
			near_top_pos.z = mInverse[1][2] + mInverse[3][2];
			near_top_pos.w = mInverse[1][3] + mInverse[3][3];

			half_z_pos.x = mInverse[2][0] * 0.8 + mInverse[3][0];
			half_z_pos.y = mInverse[2][1] * 0.8 + mInverse[3][1];
			half_z_pos.z = mInverse[2][2] * 0.8 + mInverse[3][2];
			half_z_pos.w = mInverse[2][3] * 0.8 + mInverse[3][3];*/

			partialfar_pos.x = mInverse[2][0] * 0.9999 + mInverse[3][0];
			partialfar_pos.y = mInverse[2][1] * 0.9999 + mInverse[3][1];
			partialfar_pos.z = mInverse[2][2] * 0.9999 + mInverse[3][2];
			partialfar_pos.w = mInverse[2][3] * 0.9999 + mInverse[3][3];

			/*	partial_far_top_pos.x = mInverse[1][0] + mInverse[2][0] * 0.9999 + mInverse[3][0];
				partial_far_top_pos.y = mInverse[1][1] + mInverse[2][1] * 0.9999 + mInverse[3][1];
				partial_far_top_pos.z = mInverse[1][2] + mInverse[2][2] * 0.9999 + mInverse[3][2];
				partial_far_top_pos.w = mInverse[1][3] + mInverse[2][3] * 0.9999 + mInverse[3][3];*/

			far_pos.x = mInverse[2][0] + mInverse[3][0];
			far_pos.y = mInverse[2][1] + mInverse[3][1];
			far_pos.z = mInverse[2][2] + mInverse[3][2];
			far_pos.w = mInverse[2][3] + mInverse[3][3];

			//far_top_pos.x = mInverse[1][0] + mInverse[2][0] + mInverse[3][0];
			//far_top_pos.y = mInverse[1][1] + mInverse[2][1] + mInverse[3][1];
			//far_top_pos.z = mInverse[1][2] + mInverse[2][2] + mInverse[3][2];
			//far_top_pos.w = mInverse[1][3] + mInverse[2][3] + mInverse[3][3];
		}
	}
	else {

		float4x4 mInverse = inverse(mat);
		if (IsInf(mInverse[0][0]) || IsNaN(mInverse[0][0]))
		{
			//float fovy = 2 * atan(1 / mMatrix._11);
			//depth_info.near_height = 2 * (tan(fovy / 2) * depth_info.near_dist);
			depth_info.w = z_to_w_nearfar(z, reversed, depth_info.near_dist, depth_info.far_dist);
			//depth_info.one_percent_near_far = (depth_info.far_dist - depth_info.near_dist) / 100.f;
			return depth_info;
		}
		pos.x = mInverse[0][2] * z + mInverse[0][3];
		pos.y = mInverse[1][2] * z + mInverse[1][3];
		pos.z = mInverse[2][2] * z + mInverse[2][3];
		pos.w = mInverse[3][2] * z + mInverse[3][3];

		if (reversed)
		{
			near_pos.x = mInverse[0][2] + mInverse[0][3];
			near_pos.y = mInverse[1][2] + mInverse[1][3];
			near_pos.z = mInverse[2][2] + mInverse[2][3];
			near_pos.w = mInverse[3][2] + mInverse[3][3];

			//near_top_pos.x = mInverse[0][1] + mInverse[0][2] + mInverse[0][3];
			//near_top_pos.y = mInverse[1][1] + mInverse[1][2] + mInverse[1][3];
			//near_top_pos.z = mInverse[2][1] + mInverse[2][2] + mInverse[2][3];
			//near_top_pos.w = mInverse[3][1] + mInverse[3][2] + mInverse[3][3];

			//half_z_pos.x = mInverse[0][2] * 0.2 + mInverse[0][3];
			//half_z_pos.y = mInverse[1][2] * 0.2 + mInverse[1][3];
			//half_z_pos.z = mInverse[2][2] * 0.2 + mInverse[2][3];
			//half_z_pos.w = mInverse[3][2] * 0.2 + mInverse[3][3];

			partialfar_pos.x = mInverse[0][2] * 0.0001 + mInverse[0][3];
			partialfar_pos.y = mInverse[1][2] * 0.0001 + mInverse[1][3];
			partialfar_pos.z = mInverse[2][2] * 0.0001 + mInverse[2][3];
			partialfar_pos.w = mInverse[3][2] * 0.0001 + mInverse[3][3];

			//partial_far_top_pos.x = mInverse[0][1] + mInverse[0][2] * 0.0001 + mInverse[0][3];
			//partial_far_top_pos.y = mInverse[1][1] + mInverse[1][2] * 0.0001 + mInverse[1][3];
			//partial_far_top_pos.z = mInverse[2][1] + mInverse[2][2] * 0.0001 + mInverse[2][3];
			//partial_far_top_pos.w = mInverse[3][1] + mInverse[3][2] * 0.0001 + mInverse[3][3];

			far_pos.x = mInverse[0][3];
			far_pos.y = mInverse[1][3];
			far_pos.z = mInverse[2][3];
			far_pos.w = mInverse[3][3];

			//far_top_pos.x = mInverse[0][1] + mInverse[0][3];
			//far_top_pos.y = mInverse[1][1] + mInverse[1][3];
			//far_top_pos.z = mInverse[2][1] + mInverse[2][3];
			//far_top_pos.w = mInverse[3][1] + mInverse[3][3];
		}
		else {
			near_pos.x = mInverse[0][3];
			near_pos.y = mInverse[1][3];
			near_pos.z = mInverse[2][3];
			near_pos.w = mInverse[3][3];

			//near_top_pos.x = mInverse[0][1] + mInverse[0][3];
			//near_top_pos.y = mInverse[1][1] + mInverse[1][3];
			//near_top_pos.z = mInverse[2][1] + mInverse[2][3];
			//near_top_pos.w = mInverse[3][1] + mInverse[3][3];

			//half_z_pos.x = mInverse[0][2] * 0.8 + mInverse[0][3];
			//half_z_pos.y = mInverse[1][2] * 0.8 + mInverse[1][3];
			//half_z_pos.z = mInverse[2][2] * 0.8 + mInverse[2][3];
			//half_z_pos.w = mInverse[3][2] * 0.8 + mInverse[3][3];

			partialfar_pos.x = mInverse[0][2] * 0.9999 + mInverse[0][3];
			partialfar_pos.y = mInverse[1][2] * 0.9999 + mInverse[1][3];
			partialfar_pos.z = mInverse[2][2] * 0.9999 + mInverse[2][3];
			partialfar_pos.w = mInverse[3][2] * 0.9999 + mInverse[3][3];

			//partial_far_top_pos.x = mInverse[0][1] + mInverse[0][2] * 0.9999 + mInverse[0][3];
			//partial_far_top_pos.y = mInverse[1][1] + mInverse[1][2] * 0.9999 + mInverse[1][3];
			//partial_far_top_pos.z = mInverse[2][1] + mInverse[2][2] * 0.9999 + mInverse[2][3];
			//partial_far_top_pos.w = mInverse[3][1] + mInverse[3][2] * 0.9999 + mInverse[3][3];

			far_pos.x = mInverse[0][2] + mInverse[0][3];
			far_pos.y = mInverse[1][2] + mInverse[1][3];
			far_pos.z = mInverse[2][2] + mInverse[2][3];
			far_pos.w = mInverse[3][2] + mInverse[3][3];

			//far_top_pos.x = mInverse[0][1] + mInverse[0][2] + mInverse[0][3];
			//far_top_pos.y = mInverse[1][1] + mInverse[1][2] + mInverse[1][3];
			//far_top_pos.z = mInverse[2][1] + mInverse[2][2] + mInverse[2][3];
			//far_top_pos.w = mInverse[3][1] + mInverse[3][2] + mInverse[3][3];
		}
	}

	near_pos.xyz /= near_pos.w;
	float3 near_dif;
	near_dif.x = depth_info.origin.x - near_pos.x;
	near_dif.y = depth_info.origin.y - near_pos.y;
	near_dif.z = depth_info.origin.z - near_pos.z;
	float _near_dist = sqrt((near_dif.x * near_dif.x) + (near_dif.y * near_dif.y));
	depth_info.near_dist = sqrt((_near_dist * _near_dist) + (near_dif.z * near_dif.z));

	//half_z_pos.xyz /= half_z_pos.w;
	//float3 half_z_dif;
	//half_z_dif.x = depth_info.origin.x - half_z_pos.x;
	//half_z_dif.y = depth_info.origin.y - half_z_pos.y;
	//half_z_dif.z = depth_info.origin.z - half_z_pos.z;
	//float _half_z_dist = sqrt((half_z_dif.x * half_z_dif.x) + (half_z_dif.y * half_z_dif.y));
	//depth_info.half_z_dist = sqrt((_half_z_dist * _half_z_dist) + (half_z_dif.z * half_z_dif.z));

	//near_top_pos.xyz /= near_top_pos.w;
	//float3 near_top_dif;
	//near_top_dif.x = near_pos.x - near_top_pos.x;
	//near_top_dif.y = near_pos.y - near_top_pos.y;
	//near_top_dif.z = near_pos.z - near_top_pos.z;
	//float _near_top_dist = sqrt((near_top_dif.x * near_top_dif.x) + (near_top_dif.y * near_top_dif.y));
	//depth_info.near_height = 2 * (sqrt((_near_top_dist * _near_top_dist) + (near_top_dif.z * near_top_dif.z)));

	//depth_info.fovy = degrees(2 * (atan((depth_info.near_height / 2) / depth_info.near_dist)));

	far_pos.xyz /= far_pos.w;
	float3 far_dif;
	far_dif.x = depth_info.origin.x - far_pos.x;
	far_dif.y = depth_info.origin.y - far_pos.y;
	far_dif.z = depth_info.origin.z - far_pos.z;
	float _far_dist = sqrt((far_dif.x * far_dif.x) + (far_dif.y * far_dif.y));
	depth_info.far_dist = sqrt((_far_dist * _far_dist) + (far_dif.z * far_dif.z));

	partialfar_pos.xyz /= partialfar_pos.w;
	float3 partialfar_dif;
	partialfar_dif.x = depth_info.origin.x - partialfar_pos.x;
	partialfar_dif.y = depth_info.origin.y - partialfar_pos.y;
	partialfar_dif.z = depth_info.origin.z - partialfar_pos.z;
	float _partialfar_dist = sqrt((partialfar_dif.x * partialfar_dif.x) + (partialfar_dif.y * partialfar_dif.y));
	depth_info.partialfar_dist = sqrt((_partialfar_dist * _partialfar_dist) + (partialfar_dif.z * partialfar_dif.z));

	/*partial_far_top_pos.xyz /= partial_far_top_pos.w;
	float3 partialfar_top_dif;
	partialfar_top_dif.x = partialfar_pos.x - partial_far_top_pos.x;
	partialfar_top_dif.y = partialfar_pos.y - partial_far_top_pos.y;
	partialfar_top_dif.z = partialfar_pos.z - partial_far_top_pos.z;
	float _partialfar_top_dist = sqrt((partialfar_top_dif.x * partialfar_top_dif.x) + (partialfar_top_dif.y * partialfar_top_dif.y));
	depth_info.partial_far_height = 2 * (sqrt((_partialfar_top_dist * _partialfar_top_dist) + (partialfar_top_dif.z * partialfar_top_dif.z)));*/

	//far_top_pos.xyz /= far_top_pos.w;
	//float3 far_top_dif;
	//far_top_dif.x = far_pos.x - far_top_pos.x;
	//far_top_dif.y = far_pos.y - far_top_pos.y;
	//far_top_dif.z = far_pos.z - far_top_pos.z;
	//float _far_top_dist = sqrt((far_top_dif.x * far_top_dif.x) + (far_top_dif.y * far_top_dif.y));
	//depth_info.far_height = 2 * (sqrt((_far_top_dist * _far_top_dist) + (far_top_dif.z * far_top_dif.z)));

	if (IsNaN(depth_info.far_dist) || IsInf(depth_info.far_dist) || depth_info.far_dist <= depth_info.near_dist)
		depth_info.far_dist = depth_info.partialfar_dist;

	//if (isnan(depth_info.far_height) || isinf(depth_info.far_height) || depth_info.far_height <= depth_info.near_height)
		//depth_info.far_height = depth_info.partial_far_height;

	//depth_info.one_percent_near_far = (depth_info.far_dist - depth_info.near_dist) / 100.f;

	pos.xyz /= pos.w;
	float3 dif;
	dif.x = depth_info.origin.x - pos.x;
	dif.y = depth_info.origin.y - pos.y;
	dif.z = depth_info.origin.z - pos.z;
	float _dist = sqrt((dif.x * dif.x) + (dif.y * dif.y));
	depth_info.w = sqrt((_dist * _dist) + (dif.z * dif.z));
	return depth_info;
};