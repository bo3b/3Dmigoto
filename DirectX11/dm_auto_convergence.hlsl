////#include "dm_depth_info.hlsl"
////Texture1D<float4> IniParams : register(t120);
////#include "dm_auto_convergence_state.hlsl"
//struct auto_convergence_state
//{
//	float4 last_convergence;
//	float user_popout_bias;
//	//float last_set_convergence;
//	bool judder;
//	float judder_time;
//	float scale;
//	float new_convergence;
//	float nearest_w;
//};
//RWStructuredBuffer<struct auto_convergence_state> state : register(u3);
////struct update_stereo_params {
////	float nearest_object_separation;
////	float convergence;
////};
////struct GS_S_CONSTANT_BUFFER_TEST
////{
////	float nearest_object_separation;
////	float convergence;
////	float final_separation;
////	float raw_separation;
////	uint eye;
////	float padding1;
////	float padding2;
////	float padding3;
////};
////RWStructuredBuffer<struct GS_S_CONSTANT_BUFFER_TEST> stereo_params_output_left : register(u2);
////RWStructuredBuffer<struct GS_S_CONSTANT_BUFFER_TEST> stereo_params_output_right : register(u3);
////RWStructuredBuffer<struct GS_S_CONSTANT_BUFFER_TEST> stereo_params_output_left_mono : register(u4);
////RWStructuredBuffer<struct GS_S_CONSTANT_BUFFER_TEST> stereo_params_output_right_mono : register(u5);
////RWTexture1D<float4> stereo_params_output_left : register(u2);
////RWTexture1D<float4> stereo_params_output_right : register(u3);
////RWTexture1D<float4> stereo_params_output_left_mono : register(u4);
////RWTexture1D<float4> stereo_params_output_right_mono : register(u5);
//cbuffer auto_convergence_params : register(b13)
//{
//	float min_convergence;
//	float max_convergence_soft;
//	float max_convergence_hard;
//	float ini_popout_bias;
//	float slow_convergence_rate;
//	float slow_convergence_threshold_near;
//	float slow_convergence_threshold_far;
//	float instant_convergence_threshold;
//	float time;
//	float prev_time;
//	float user_convergence_delta;
//	float anti_judder_threshold;
//	//float prev_auto_convergence_enabled;
//	bool auto_convergence_enabled;
//	bool no_z_buffer;
//	unsigned int depth_buffer_func;
//
//	float hud_depth_max_offset_in;
//	float raw_separation;
//};
//Texture2D<float> zbuffer : register(t110);
//struct depth_info {
//	float3 origin;
//	bool row_vector;
//};
//struct auto_convergence
//{
//	float auto_convergence;
//	float nearest_w;
//	depth_info _depth_info;
//};
////w_scale z_to_w_scale(float z)
////{
////	w_scale _w_scale;
////	if (!any(mMatrix))
////	{
////		float n, f;
////		n = 0.1;
////		f = 1000;
////		_w_scale.w = (n * f) / (f - z * (f - n));
////		_w_scale.near_width = n;
////		return _w_scale;
////	}
////	else {
////		Plane near_plane_row;
////		Plane left_plane_row;
////		Plane right_plane_row;
////		Plane top_plane_row;
////		Plane near_plane_column;
////		Plane left_plane_column;
////		Plane right_plane_column;
////		Plane top_plane_column;
////		float mag;
////		float4 pos;
////		float4 near_left_pos;
////		float4 near_right_pos;
////		// Near clipping plane row
////		near_plane_row.a = mMatrix._13;
////		near_plane_row.b = mMatrix._23;
////		near_plane_row.c = mMatrix._33;
////		near_plane_row.d = mMatrix._43;
////		mag = sqrt(near_plane_row.a * near_plane_row.a + near_plane_row.b * near_plane_row.b + near_plane_row.c * near_plane_row.c);
////		near_plane_row.a = near_plane_row.a / mag;
////		near_plane_row.b = near_plane_row.b / mag;
////		near_plane_row.c = near_plane_row.c / mag;
////		near_plane_row.d = near_plane_row.d / mag;
////		//Left clipping plane
////		left_plane_row.a = mMatrix._14 + mMatrix._11;
////		left_plane_row.b = mMatrix._24 + mMatrix._21;
////		left_plane_row.c = mMatrix._34 + mMatrix._31;
////		left_plane_row.d = mMatrix._44 + mMatrix._41;
////		mag = sqrt(left_plane_row.a * left_plane_row.a + left_plane_row.b * left_plane_row.b + left_plane_row.c * left_plane_row.c);
////		left_plane_row.a = left_plane_row.a / mag;
////		left_plane_row.b = left_plane_row.b / mag;
////		left_plane_row.c = left_plane_row.c / mag;
////		left_plane_row.d = left_plane_row.d / mag;
////		// Right clipping plane
////		right_plane_row.a = mMatrix._14 - mMatrix._11;
////		right_plane_row.b = mMatrix._24 - mMatrix._21;
////		right_plane_row.c = mMatrix._34 - mMatrix._31;
////		right_plane_row.d = mMatrix._44 - mMatrix._41;
////		mag = sqrt(right_plane_row.a * right_plane_row.a + right_plane_row.b * right_plane_row.b + right_plane_row.c * right_plane_row.c);
////		right_plane_row.a = right_plane_row.a / mag;
////		right_plane_row.b = right_plane_row.b / mag;
////		right_plane_row.c = right_plane_row.c / mag;
////		right_plane_row.d = right_plane_row.d / mag;
////		//Top clipping plane
////		top_plane_row.a = mMatrix._14 - mMatrix._12;
////		top_plane_row.b = mMatrix._24 - mMatrix._22;
////		top_plane_row.c = mMatrix._34 - mMatrix._32;
////		top_plane_row.d = mMatrix._44 - mMatrix._42;
////		mag = sqrt(top_plane_row.a * top_plane_row.a + top_plane_row.b * top_plane_row.b + top_plane_row.c * top_plane_row.c);
////		top_plane_row.a = top_plane_row.a / mag;
////		top_plane_row.b = top_plane_row.b / mag;
////		top_plane_row.c = top_plane_row.c / mag;
////		top_plane_row.d = top_plane_row.d / mag;
////		float a = left_plane_row.a;
////		float b = left_plane_row.b;
////		float c = left_plane_row.c;
////		float d = left_plane_row.d;
////		float e = right_plane_row.a;
////		float f = right_plane_row.b;
////		float g = right_plane_row.c;
////		float h = right_plane_row.d;
////		float i = top_plane_row.a;
////		float j = top_plane_row.b;
////		float k = top_plane_row.c;
////		float l = top_plane_row.d;
////		float3 origin;
////		origin.x = -((b * (h * k - g * l) + c * (f * l - h * j) + d * (g * j - f * k)) / (a * (g * j - f * k) + b * (e * k - g * i) + c * (f * i - e * j)));
////		origin.y = -((((g * i - e * k) * origin.x) + (g * l - h * k)) / (g * j - f * k));
////		origin.z = -(((j * origin.y) + (i * origin.x) + l) / k);
////		float4x4 mInverse = inverse(mMatrix);
////		float4 near_pos;
////		near_pos.x = mInverse[3][0];
////		near_pos.y = mInverse[3][1];
////		near_pos.z = mInverse[3][2];
////		near_pos.w = mInverse[3][3];
////		near_pos.xyz /= near_pos.w;
////		float origin_to_near_plane = -near_plane_row.a*origin.x - near_plane_row.b*origin.y - near_plane_row.c*origin.z - near_plane_row.d;
////		float3 near_dif;
////		near_dif.x = origin.x - near_pos.x;
////		near_dif.y = origin.y - near_pos.y;
////		near_dif.z = origin.z - near_pos.z;
////		float _near_dist = sqrt((near_dif.x * near_dif.x) + (near_dif.y * near_dif.y));
////		float near_dist = sqrt((_near_dist * _near_dist) + (near_dif.z * near_dif.z));
////		if (near_dist >= (origin_to_near_plane * 1.001) || near_dist <= (origin_to_near_plane * 0.999))
////		{
////			//column vector
////			float4x4 mMatrixTrans = transpose(mMatrix);
////			//Left clipping plane
////			left_plane_column.a = mMatrixTrans._14 + mMatrixTrans._11;
////			left_plane_column.b = mMatrixTrans._24 + mMatrixTrans._21;
////			left_plane_column.c = mMatrixTrans._34 + mMatrixTrans._31;
////			left_plane_column.d = mMatrixTrans._44 + mMatrixTrans._41;
////			mag = sqrt(left_plane_column.a * left_plane_column.a + left_plane_column.b * left_plane_column.b + left_plane_column.c * left_plane_column.c);
////			left_plane_column.a = left_plane_column.a / mag;
////			left_plane_column.b = left_plane_column.b / mag;
////			left_plane_column.c = left_plane_column.c / mag;
////			left_plane_column.d = left_plane_column.d / mag;
////			// Right clipping plane
////			right_plane_column.a = mMatrixTrans._14 - mMatrixTrans._11;
////			right_plane_column.b = mMatrixTrans._24 - mMatrixTrans._21;
////			right_plane_column.c = mMatrixTrans._34 - mMatrixTrans._31;
////			right_plane_column.d = mMatrixTrans._44 - mMatrixTrans._41;
////			mag = sqrt(right_plane_column.a * right_plane_column.a + right_plane_column.b * right_plane_column.b + right_plane_column.c * right_plane_column.c);
////			right_plane_column.a = right_plane_column.a / mag;
////			right_plane_column.b = right_plane_column.b / mag;
////			right_plane_column.c = right_plane_column.c / mag;
////			right_plane_column.d = right_plane_column.d / mag;
////			//Top clipping plane
////			top_plane_column.a = mMatrixTrans._14 - mMatrixTrans._12;
////			top_plane_column.b = mMatrixTrans._24 - mMatrixTrans._22;
////			top_plane_column.c = mMatrixTrans._34 - mMatrixTrans._32;
////			top_plane_column.d = mMatrixTrans._44 - mMatrixTrans._42;
////			mag = sqrt(top_plane_column.a * top_plane_column.a + top_plane_column.b * top_plane_column.b + top_plane_column.c * top_plane_column.c);
////			top_plane_column.a = top_plane_column.a / mag;
////			top_plane_column.b = top_plane_column.b / mag;
////			top_plane_column.c = top_plane_column.c / mag;
////			top_plane_column.d = top_plane_column.d / mag;
////			// Near clipping plane
////			near_plane_column.a = mMatrixTrans._13;
////			near_plane_column.b = mMatrixTrans._23;
////			near_plane_column.c = mMatrixTrans._33;
////			near_plane_column.d = mMatrixTrans._43;
////			mag = sqrt(near_plane_column.a * near_plane_column.a + near_plane_column.b * near_plane_column.b + near_plane_column.c * near_plane_column.c);
////			near_plane_column.a = near_plane_column.a / mag;
////			near_plane_column.b = near_plane_column.b / mag;
////			near_plane_column.c = near_plane_column.c / mag;
////			near_plane_column.d = near_plane_column.d / mag;
////			float a = left_plane_column.a;
////			float b = left_plane_column.b;
////			float c = left_plane_column.c;
////			float d = left_plane_column.d;
////			float e = right_plane_column.a;
////			float f = right_plane_column.b;
////			float g = right_plane_column.c;
////			float h = right_plane_column.d;
////			float i = top_plane_column.a;
////			float j = top_plane_column.b;
////			float k = top_plane_column.c;
////			float l = top_plane_column.d;
////			origin.x = -((b * (h * k - g * l) + c * (f * l - h * j) + d * (g * j - f * k)) / (a * (g * j - f * k) + b * (e * k - g * i) + c * (f * i - e * j)));
////			origin.y = -((((g * i - e * k) * origin.x) + (g * l - h * k)) / (g * j - f * k));
////			origin.z = -(((j * origin.y) + (i * origin.x) + l) / k);
////			mInverse = inverse(mMatrixTrans);
////			origin_to_near_plane = -near_plane_column.a*origin.x - near_plane_column.b*origin.y - near_plane_column.c*origin.z - near_plane_column.d;
////			pos.x = mInverse[2][0] + z * mInverse[3][0];
////			pos.y = mInverse[2][1] + z * mInverse[3][1];
////			pos.z = mInverse[2][2] + z * mInverse[3][2];
////			pos.w = mInverse[2][3] + z * mInverse[3][3];
////			near_left_pos.x = mInverse[0][0] - mInverse[3][0];
////			near_left_pos.y = mInverse[0][1] - mInverse[3][1];
////			near_left_pos.z = mInverse[0][2] - mInverse[3][2];
////			near_left_pos.w = mInverse[0][3] - mInverse[3][3];
////			near_left_pos.xyz /= near_left_pos.w;
////			near_right_pos.x = mInverse[0][0] + mInverse[3][0];
////			near_right_pos.y = mInverse[0][1] + mInverse[3][1];
////			near_right_pos.z = mInverse[0][2] + mInverse[3][2];
////			near_right_pos.w = mInverse[0][3] + mInverse[3][3];
////			near_right_pos.xyz /= near_right_pos.w;
////		}
////		else {
////			pos.x = mInverse[2][0] * z + mInverse[3][0];
////			pos.y = mInverse[2][1] * z + mInverse[3][1];
////			pos.z = mInverse[2][2] * z + mInverse[3][2];
////			pos.w = mInverse[2][3] * z + mInverse[3][3];
////
////			//float4 z_pos = float4(0, 0, z, 1);
////				//pos = mul(z_pos, mInverse);
////
////			near_left_pos.x = -mInverse[0][0] + mInverse[3][0];
////			near_left_pos.y = -mInverse[0][1] + mInverse[3][1];
////			near_left_pos.z = -mInverse[0][2] + mInverse[3][2];
////			near_left_pos.w = -mInverse[0][3] + mInverse[3][3];
////			near_left_pos.xyz /= near_left_pos.w;
////			near_right_pos.x = mInverse[0][0] + mInverse[3][0];
////			near_right_pos.y = mInverse[0][1] + mInverse[3][1];
////			near_right_pos.z = mInverse[0][2] + mInverse[3][2];
////			near_right_pos.w = mInverse[0][3] + mInverse[3][3];
////			near_right_pos.xyz /= near_right_pos.w;
////		}
////		float3 left_right_dif;
////		left_right_dif.x = near_left_pos.x - near_right_pos.x;
////		left_right_dif.y = near_left_pos.y - near_right_pos.y;
////		left_right_dif.z = near_left_pos.z - near_right_pos.z;
////		float _left_right_dist = sqrt((left_right_dif.x * left_right_dif.x) + (left_right_dif.y * left_right_dif.y));
////		float left_right_dist = sqrt((_left_right_dist * _left_right_dist) + (left_right_dif.z * left_right_dif.z));
////		float near_width = left_right_dist;
////		pos.xyz /= pos.w;
////		float3 dif;
////		dif.x = origin.x - pos.x;
////		dif.y = origin.y - pos.y;
////		dif.z = origin.z - pos.z;
////		float _dist = sqrt((dif.x * dif.x) + (dif.y * dif.y));
////		float dist = sqrt((_dist * _dist) + (dif.z * dif.z));
////		_w_scale.near_width = near_width;
////		//_w_scale.w = origin_to_near_plane;
////		_w_scale.w = dist;
////		return _w_scale;
////	}
////}
//RWStructuredBuffer<struct depth_info> depth_output : register(u2);
//cbuffer cbMatrix : register(b12)
//{
//	float4x4 mMatrix : packoffset(c0);
//};
//float4x4 inverse(float4x4 m) {
//	float n11 = m[0][0], n12 = m[1][0], n13 = m[2][0], n14 = m[3][0];
//	float n21 = m[0][1], n22 = m[1][1], n23 = m[2][1], n24 = m[3][1];
//	float n31 = m[0][2], n32 = m[1][2], n33 = m[2][2], n34 = m[3][2];
//	float n41 = m[0][3], n42 = m[1][3], n43 = m[2][3], n44 = m[3][3];
//
//	float t11 = n23 * n34 * n42 - n24 * n33 * n42 + n24 * n32 * n43 - n22 * n34 * n43 - n23 * n32 * n44 + n22 * n33 * n44;
//	float t12 = n14 * n33 * n42 - n13 * n34 * n42 - n14 * n32 * n43 + n12 * n34 * n43 + n13 * n32 * n44 - n12 * n33 * n44;
//	float t13 = n13 * n24 * n42 - n14 * n23 * n42 + n14 * n22 * n43 - n12 * n24 * n43 - n13 * n22 * n44 + n12 * n23 * n44;
//	float t14 = n14 * n23 * n32 - n13 * n24 * n32 - n14 * n22 * n33 + n12 * n24 * n33 + n13 * n22 * n34 - n12 * n23 * n34;
//
//	float det = n11 * t11 + n21 * t12 + n31 * t13 + n41 * t14;
//	float idet = 1.0f / det;
//
//	float4x4 ret;
//
//	ret[0][0] = t11 * idet;
//	ret[0][1] = (n24 * n33 * n41 - n23 * n34 * n41 - n24 * n31 * n43 + n21 * n34 * n43 + n23 * n31 * n44 - n21 * n33 * n44) * idet;
//	ret[0][2] = (n22 * n34 * n41 - n24 * n32 * n41 + n24 * n31 * n42 - n21 * n34 * n42 - n22 * n31 * n44 + n21 * n32 * n44) * idet;
//	ret[0][3] = (n23 * n32 * n41 - n22 * n33 * n41 - n23 * n31 * n42 + n21 * n33 * n42 + n22 * n31 * n43 - n21 * n32 * n43) * idet;
//
//	ret[1][0] = t12 * idet;
//	ret[1][1] = (n13 * n34 * n41 - n14 * n33 * n41 + n14 * n31 * n43 - n11 * n34 * n43 - n13 * n31 * n44 + n11 * n33 * n44) * idet;
//	ret[1][2] = (n14 * n32 * n41 - n12 * n34 * n41 - n14 * n31 * n42 + n11 * n34 * n42 + n12 * n31 * n44 - n11 * n32 * n44) * idet;
//	ret[1][3] = (n12 * n33 * n41 - n13 * n32 * n41 + n13 * n31 * n42 - n11 * n33 * n42 - n12 * n31 * n43 + n11 * n32 * n43) * idet;
//
//	ret[2][0] = t13 * idet;
//	ret[2][1] = (n14 * n23 * n41 - n13 * n24 * n41 - n14 * n21 * n43 + n11 * n24 * n43 + n13 * n21 * n44 - n11 * n23 * n44) * idet;
//	ret[2][2] = (n12 * n24 * n41 - n14 * n22 * n41 + n14 * n21 * n42 - n11 * n24 * n42 - n12 * n21 * n44 + n11 * n22 * n44) * idet;
//	ret[2][3] = (n13 * n22 * n41 - n12 * n23 * n41 - n13 * n21 * n42 + n11 * n23 * n42 + n12 * n21 * n43 - n11 * n22 * n43) * idet;
//
//	ret[3][0] = t14 * idet;
//	ret[3][1] = (n13 * n24 * n31 - n14 * n23 * n31 + n14 * n21 * n33 - n11 * n24 * n33 - n13 * n21 * n34 + n11 * n23 * n34) * idet;
//	ret[3][2] = (n14 * n22 * n31 - n12 * n24 * n31 - n14 * n21 * n32 + n11 * n24 * n32 + n12 * n21 * n34 - n11 * n22 * n34) * idet;
//	ret[3][3] = (n12 * n23 * n31 - n13 * n22 * n31 + n13 * n21 * n32 - n11 * n23 * n32 - n12 * n21 * n33 + n11 * n22 * n33) * idet;
//
//	return ret;
//};
//struct Plane
//{
//	float a, b, c, d;
//};
//struct w_depth_info
//{
//	float w;
//	depth_info _depth_info;
//};
//struct w_depth_info_near_width
//{
//	w_depth_info _w_depth_info;
//	float near_width;
//};
//w_depth_info_near_width z_to_w_depth_info_near_width(float z)
//{
//	w_depth_info_near_width _w_depth_info_near_width;
//	Plane near_plane_row;
//	Plane left_plane_row;
//	Plane right_plane_row;
//	Plane top_plane_row;
//	Plane near_plane_column;
//	Plane left_plane_column;
//	Plane right_plane_column;
//	Plane top_plane_column;
//	float mag;
//	float4 pos;
//	float4 near_left_pos;
//	float4 near_right_pos;
//	// Near clipping plane row
//	near_plane_row.a = mMatrix._13;
//	near_plane_row.b = mMatrix._23;
//	near_plane_row.c = mMatrix._33;
//	near_plane_row.d = mMatrix._43;
//	mag = sqrt(near_plane_row.a * near_plane_row.a + near_plane_row.b * near_plane_row.b + near_plane_row.c * near_plane_row.c);
//	near_plane_row.a = near_plane_row.a / mag;
//	near_plane_row.b = near_plane_row.b / mag;
//	near_plane_row.c = near_plane_row.c / mag;
//	near_plane_row.d = near_plane_row.d / mag;
//	//Left clipping plane
//	left_plane_row.a = mMatrix._14 + mMatrix._11;
//	left_plane_row.b = mMatrix._24 + mMatrix._21;
//	left_plane_row.c = mMatrix._34 + mMatrix._31;
//	left_plane_row.d = mMatrix._44 + mMatrix._41;
//	mag = sqrt(left_plane_row.a * left_plane_row.a + left_plane_row.b * left_plane_row.b + left_plane_row.c * left_plane_row.c);
//	left_plane_row.a = left_plane_row.a / mag;
//	left_plane_row.b = left_plane_row.b / mag;
//	left_plane_row.c = left_plane_row.c / mag;
//	left_plane_row.d = left_plane_row.d / mag;
//	// Right clipping plane
//	right_plane_row.a = mMatrix._14 - mMatrix._11;
//	right_plane_row.b = mMatrix._24 - mMatrix._21;
//	right_plane_row.c = mMatrix._34 - mMatrix._31;
//	right_plane_row.d = mMatrix._44 - mMatrix._41;
//	mag = sqrt(right_plane_row.a * right_plane_row.a + right_plane_row.b * right_plane_row.b + right_plane_row.c * right_plane_row.c);
//	right_plane_row.a = right_plane_row.a / mag;
//	right_plane_row.b = right_plane_row.b / mag;
//	right_plane_row.c = right_plane_row.c / mag;
//	right_plane_row.d = right_plane_row.d / mag;
//	//Top clipping plane
//	top_plane_row.a = mMatrix._14 - mMatrix._12;
//	top_plane_row.b = mMatrix._24 - mMatrix._22;
//	top_plane_row.c = mMatrix._34 - mMatrix._32;
//	top_plane_row.d = mMatrix._44 - mMatrix._42;
//	mag = sqrt(top_plane_row.a * top_plane_row.a + top_plane_row.b * top_plane_row.b + top_plane_row.c * top_plane_row.c);
//	top_plane_row.a = top_plane_row.a / mag;
//	top_plane_row.b = top_plane_row.b / mag;
//	top_plane_row.c = top_plane_row.c / mag;
//	top_plane_row.d = top_plane_row.d / mag;
//	float a = left_plane_row.a;
//	float b = left_plane_row.b;
//	float c = left_plane_row.c;
//	float d = left_plane_row.d;
//	float e = right_plane_row.a;
//	float f = right_plane_row.b;
//	float g = right_plane_row.c;
//	float h = right_plane_row.d;
//	float i = top_plane_row.a;
//	float j = top_plane_row.b;
//	float k = top_plane_row.c;
//	float l = top_plane_row.d;
//	float3 origin;
//	//origin.x = 0;
//	//origin.y = 0;
//	//origin.z = 0;
//	origin.x = -((b * (h * k - g * l) + c * (f * l - h * j) + d * (g * j - f * k)) / (a * (g * j - f * k) + b * (e * k - g * i) + c * (f * i - e * j)));
//	origin.y = -((((g * i - e * k) * origin.x) + (g * l - h * k)) / (g * j - f * k));
//	origin.z = -(((j * origin.y) + (i * origin.x) + l) / k);
//	/*_w_depth_info_near_width._w_depth_info._depth_info.origin.x = -((b * (h * k - g * l) + c * (f * l - h * j) + d * (g * j - f * k)) / (a * (g * j - f * k) + b * (e * k - g * i) + c * (f * i - e * j)));
//	_w_depth_info_near_width._w_depth_info._depth_info.origin.y = -((((g * i - e * k) * _w_depth_info_near_width._w_depth_info._depth_info.origin.x) + (g * l - h * k)) / (g * j - f * k));
//	_w_depth_info_near_width._w_depth_info._depth_info.origin.z = -(((j * _w_depth_info_near_width._w_depth_info._depth_info.origin.y) + (i * _w_depth_info_near_width._w_depth_info._depth_info.origin.x) + l) / k);*/
//	float4x4 mInverse = inverse(mMatrix); //mMatrix;// inverse(mMatrix);
//	float4 near_pos;
//
//	float blah1 = mInverse[3][0];
//	float blah2 = mInverse[3][1];
//	float blah3 = mInverse[3][2];
//	float blah4 = mInverse[3][3];
//
//	near_pos.x = blah1;
//	near_pos.y = blah2;
//	near_pos.z = blah3;
//	near_pos.w = blah4;
//	near_pos.xyz /= near_pos.w;
//	float origin_to_near_plane = -near_plane_row.a*origin.x - near_plane_row.b*origin.y - near_plane_row.c*origin.z - near_plane_row.d;
//	float3 near_dif;
//	near_dif.x = origin.x - near_pos.x;
//	near_dif.y = origin.y - near_pos.y;
//	near_dif.z = origin.z - near_pos.z;
//	float _near_dist = sqrt((near_dif.x * near_dif.x) + (near_dif.y * near_dif.y));
//	float near_dist = sqrt((_near_dist * _near_dist) + (near_dif.z * near_dif.z));
//	//if (near_dist >= (origin_to_near_plane * 1.001) || near_dist <= (origin_to_near_plane * 0.999))
//	//{
//	//	////column vector
//	//	_w_depth_info_near_width._w_depth_info._depth_info.row_vector = false;
//	//	float4x4 mMatrixTrans = transpose(mMatrix);
//	//	//Left clipping plane
//	//	left_plane_column.a = mMatrixTrans._14 + mMatrixTrans._11;
//	//	left_plane_column.b = mMatrixTrans._24 + mMatrixTrans._21;
//	//	left_plane_column.c = mMatrixTrans._34 + mMatrixTrans._31;
//	//	left_plane_column.d = mMatrixTrans._44 + mMatrixTrans._41;
//	//	mag = sqrt(left_plane_column.a * left_plane_column.a + left_plane_column.b * left_plane_column.b + left_plane_column.c * left_plane_column.c);
//	//	left_plane_column.a = left_plane_column.a / mag;
//	//	left_plane_column.b = left_plane_column.b / mag;
//	//	left_plane_column.c = left_plane_column.c / mag;
//	//	left_plane_column.d = left_plane_column.d / mag;
//	//	// Right clipping plane
//	//	right_plane_column.a = mMatrixTrans._14 - mMatrixTrans._11;
//	//	right_plane_column.b = mMatrixTrans._24 - mMatrixTrans._21;
//	//	right_plane_column.c = mMatrixTrans._34 - mMatrixTrans._31;
//	//	right_plane_column.d = mMatrixTrans._44 - mMatrixTrans._41;
//	//	mag = sqrt(right_plane_column.a * right_plane_column.a + right_plane_column.b * right_plane_column.b + right_plane_column.c * right_plane_column.c);
//	//	right_plane_column.a = right_plane_column.a / mag;
//	//	right_plane_column.b = right_plane_column.b / mag;
//	//	right_plane_column.c = right_plane_column.c / mag;
//	//	right_plane_column.d = right_plane_column.d / mag;
//	//	//Top clipping plane
//	//	top_plane_column.a = mMatrixTrans._14 - mMatrixTrans._12;
//	//	top_plane_column.b = mMatrixTrans._24 - mMatrixTrans._22;
//	//	top_plane_column.c = mMatrixTrans._34 - mMatrixTrans._32;
//	//	top_plane_column.d = mMatrixTrans._44 - mMatrixTrans._42;
//	//	mag = sqrt(top_plane_column.a * top_plane_column.a + top_plane_column.b * top_plane_column.b + top_plane_column.c * top_plane_column.c);
//	//	top_plane_column.a = top_plane_column.a / mag;
//	//	top_plane_column.b = top_plane_column.b / mag;
//	//	top_plane_column.c = top_plane_column.c / mag;
//	//	top_plane_column.d = top_plane_column.d / mag;
//	//	// Near clipping plane
//	//	near_plane_column.a = mMatrixTrans._13;
//	//	near_plane_column.b = mMatrixTrans._23;
//	//	near_plane_column.c = mMatrixTrans._33;
//	//	near_plane_column.d = mMatrixTrans._43;
//	//	mag = sqrt(near_plane_column.a * near_plane_column.a + near_plane_column.b * near_plane_column.b + near_plane_column.c * near_plane_column.c);
//	//	near_plane_column.a = near_plane_column.a / mag;
//	//	near_plane_column.b = near_plane_column.b / mag;
//	//	near_plane_column.c = near_plane_column.c / mag;
//	//	near_plane_column.d = near_plane_column.d / mag;
//	//	float a = left_plane_column.a;
//	//	float b = left_plane_column.b;
//	//	float c = left_plane_column.c;
//	//	float d = left_plane_column.d;
//	//	float e = right_plane_column.a;
//	//	float f = right_plane_column.b;
//	//	float g = right_plane_column.c;
//	//	float h = right_plane_column.d;
//	//	float i = top_plane_column.a;
//	//	float j = top_plane_column.b;
//	//	float k = top_plane_column.c;
//	//	float l = top_plane_column.d;
//	//	origin.x = -((b * (h * k - g * l) + c * (f * l - h * j) + d * (g * j - f * k)) / (a * (g * j - f * k) + b * (e * k - g * i) + c * (f * i - e * j)));
//	//	origin.y = -((((g * i - e * k) * origin.x) + (g * l - h * k)) / (g * j - f * k));
//	//	origin.z = -(((j * origin.y) + (i * origin.x) + l) / k);
//	//	mInverse = inverse(mMatrixTrans);
//	//	origin_to_near_plane = -near_plane_column.a*origin.x - near_plane_column.b*origin.y - near_plane_column.c*origin.z - near_plane_column.d;
//	//	pos.x = mInverse[2][0] + z * mInverse[3][0];
//	//	pos.y = mInverse[2][1] + z * mInverse[3][1];
//	//	pos.z = mInverse[2][2] + z * mInverse[3][2];
//	//	pos.w = mInverse[2][3] + z * mInverse[3][3];
//	//	near_left_pos.x = mInverse[0][0] - mInverse[3][0];
//	//	near_left_pos.y = mInverse[0][1] - mInverse[3][1];
//	//	near_left_pos.z = mInverse[0][2] - mInverse[3][2];
//	//	near_left_pos.w = mInverse[0][3] - mInverse[3][3];
//	//	//near_left_pos.xyz /= near_left_pos.w;
//	//	near_right_pos.x = mInverse[0][0] + mInverse[3][0];
//	//	near_right_pos.y = mInverse[0][1] + mInverse[3][1];
//	//	near_right_pos.z = mInverse[0][2] + mInverse[3][2];
//	//	near_right_pos.w = mInverse[0][3] + mInverse[3][3];
//	//	//near_right_pos.xyz /= near_right_pos.w;
//	//}
//	//else {
//		_w_depth_info_near_width._w_depth_info._depth_info.row_vector = true;
//
//		//float blah5 = mInverse[2][0];
//		//float blah6 = mInverse[2][1];
//		//float blah7 = mInverse[2][2];
//		//float blah8 = mInverse[2][3];
//
//		pos.x = z;// blah5 * z + blah1;
//		pos.y = z;// blah6 * z + blah2;
//		pos.z = z;// blah7 * z + blah3;
//		pos.w = 1;// blah8 * z + blah4;
//
//		near_left_pos.x = -mInverse[0][0] + blah1;
//		near_left_pos.y = -mInverse[0][1] + blah2;
//		near_left_pos.z = -mInverse[0][2] + blah3;
//		near_left_pos.w = -mInverse[0][3] + blah4;
//		near_left_pos.xyz /= near_left_pos.w;
//		near_right_pos.x = mInverse[0][0] + blah1;
//		near_right_pos.y = mInverse[0][1] + blah2;
//		near_right_pos.z = mInverse[0][2] + blah3;
//		near_right_pos.w = mInverse[0][3] + blah4;
//		near_right_pos.xyz /= near_right_pos.w;
//	//}
//	float3 left_right_dif;
//	left_right_dif.x = near_left_pos.x - near_right_pos.x;
//	left_right_dif.y = near_left_pos.y - near_right_pos.y;
//	left_right_dif.z = near_left_pos.z - near_right_pos.z;
//	float _left_right_dist = sqrt((left_right_dif.x * left_right_dif.x) + (left_right_dif.y * left_right_dif.y));
//	float left_right_dist = sqrt((_left_right_dist * _left_right_dist) + (left_right_dif.z * left_right_dif.z));
//	float near_width = left_right_dist;
//	pos.xyz /= pos.w;
//	float3 dif;
//	dif.x = origin.x - pos.x;
//	dif.y = origin.y - pos.y;
//	dif.z = origin.z - pos.z;
//	float _dist = sqrt((dif.x * dif.x) + (dif.y * dif.y));
//	float dist = sqrt((_dist * _dist) + (dif.z * dif.z));
//	_w_depth_info_near_width.near_width = near_width;
//	_w_depth_info_near_width._w_depth_info.w = dist;
//	_w_depth_info_near_width._w_depth_info._depth_info.origin = origin;
//	return _w_depth_info_near_width;
//}
//float adjusted_convergence(float new_convergence, float convergence_difference, float scale)
//{
//	float _slow_convergence_threshold_near = scale * slow_convergence_threshold_near;
//	float _slow_convergence_threshold_far = scale * slow_convergence_threshold_far;
//	float _slow_convergence_rate = scale * slow_convergence_rate;
//
//	float adjusted_convergence;
//	float diff = _slow_convergence_rate * (time - prev_time);
//
//	if (-convergence_difference > _slow_convergence_threshold_near) {
//		adjusted_convergence = max(new_convergence, convergence - diff);
//	}
//	else if (convergence_difference > _slow_convergence_threshold_far) {
//		adjusted_convergence = min(new_convergence, convergence + diff);
//	}
//	else {
//		adjusted_convergence = convergence;// new_convergence;
//	}
//	state[0].last_convergence.xyzw = float4(convergence, state[0].last_convergence.xyz);
//	state[0].judder = false;
//	return adjusted_convergence;
//}
//auto_convergence get_auto_convergence()
//{
//	float target_convergence, convergence_difference;
//	float target_popout_bias;
//	float z, zl, zr;// , w;
//
//	//w = -1.0f;
//
//	auto_convergence _auto_convergence;
//	_auto_convergence.auto_convergence = -1.0f;
//	_auto_convergence.nearest_w = -1.0f;
//	_auto_convergence._depth_info.origin.x = 1.#QNAN;
//	_auto_convergence._depth_info.origin.y = 1.#QNAN;
//	_auto_convergence._depth_info.origin.z = 1.#QNAN;
//	_auto_convergence._depth_info.row_vector = true;
//
//	if (!any(mMatrix))
//	{
//		_auto_convergence.auto_convergence = adjusted_convergence(state[0].new_convergence, state[0].new_convergence - convergence, state[0].scale);
//		if (state[0].nearest_w >= 0.0f)
//		{
//			_auto_convergence.nearest_w = state[0].nearest_w;
//		}
//	}
//	else
//	{
//		zr = zbuffer.Load(int3(0, 0, 0));
//		zl = zbuffer.Load(int3(1, 0, 0));
//
//		if (depth_buffer_func == 5 || depth_buffer_func == 7)
//		{
//			z = 1 - (zl ? max(zl, zr) : zr);
//		}
//		else {
//			z = (zl < 1 ? min(zl, zr) : zr);
//		}
//
//		w_depth_info_near_width _w_depth_info_near_width = z_to_w_depth_info_near_width(z);
//		float w = _w_depth_info_near_width._w_depth_info.w;
//
//		if (isnan(w) || isinf(w) || w <= 0 || w > 1000) {
//			_auto_convergence.auto_convergence = adjusted_convergence(state[0].new_convergence, state[0].new_convergence - convergence, state[0].scale);
//			//w = -1.0f;
//			if (state[0].nearest_w >= 0.0f)
//			{
//				_auto_convergence.nearest_w = state[0].nearest_w;
//			}
//		}
//		else {
//			_auto_convergence.nearest_w = w;
//			//w = 0.5f;
//			//w = z;
//			state[0].nearest_w = w;
//			_auto_convergence._depth_info = _w_depth_info_near_width._w_depth_info._depth_info;
//			float scale = _w_depth_info_near_width.near_width / 0.1;
//			state[0].scale = scale;
//
//			float _max_convergence_soft = scale * max_convergence_soft;
//			float _max_convergence_hard = scale * max_convergence_hard;
//			float _min_convergence = scale * min_convergence;
//			float _anti_judder_threshold = scale * anti_judder_threshold;
//
//			target_convergence = min(w, _max_convergence_soft);
//
//			if (user_convergence_delta) {
//				target_popout_bias = (final_separation*(convergence - target_convergence) / (raw_separation*w));
//				target_popout_bias = min(max(target_popout_bias, -1), 1) - ini_popout_bias;
//				state[0].user_popout_bias = target_popout_bias;
//			}
//
//			float new_convergence = w * (ini_popout_bias + state[0].user_popout_bias) * raw_separation / final_separation + target_convergence;
//
//			new_convergence = min(max(new_convergence, _min_convergence), _max_convergence_hard);
//
//			state[0].new_convergence = new_convergence;
//
//			convergence_difference = new_convergence - convergence;
//
//			// The anti-judder countermeasure aims to detect situations
//			// where the auto-convergence makes an adjustment that moves
//			// something on or off screen, that in turn triggers another
//			// auto-convergence correction causing an oscillation between
//			// two or more convergence values. In this situation we want to
//			// stop trying to set the convergence back to a value it
//			// recently was, but we also have to choose which state we stop
//			// in. To try to avoid the camera being obscured, we try to
//			// stop in the lower convergence state
//			float _instant_convergence_threshold = scale * instant_convergence_threshold;
//			if (abs(convergence_difference) >= _instant_convergence_threshold) {
//				if (any(abs(new_convergence - state[0].last_convergence.xyzw) < _anti_judder_threshold)) {
//					state[0].judder = true;
//					state[0].judder_time = time;
//					if (new_convergence < convergence) {
//						_auto_convergence.auto_convergence = new_convergence;
//						state[0].last_convergence.xyzw = float4(convergence, state[0].last_convergence.xyz);
//					}
//					else {
//						_auto_convergence.auto_convergence = convergence;
//					}
//				}
//				else {
//					_auto_convergence.auto_convergence = new_convergence;
//					state[0].last_convergence.xyzw = float4(convergence, state[0].last_convergence.xyz);
//				}
//			}
//			else {
//				_auto_convergence.auto_convergence = adjusted_convergence(new_convergence, convergence_difference, scale);
//			}
//		}		
//	}
//	//_auto_convergence.nearest_w = w;
//	return _auto_convergence;
//};
////auto_convergence get_auto_convergence()
////{
////	float target_convergence, convergence_difference;
////	float current_convergence;
////	float target_popout_bias;
////	float z, zl, zr;// , w;
////
////	auto_convergence _auto_convergence;
////	_auto_convergence.auto_convergence = -1.0f;
////	_auto_convergence.nearest_w = -1.0f;
////	_auto_convergence._depth_info.origin.x = 1.#QNAN;
////	_auto_convergence._depth_info.origin.y = 1.#QNAN;
////	_auto_convergence._depth_info.origin.z = 1.#QNAN;
////	_auto_convergence._depth_info.row_vector = true;
////
////
////	if (!any(mMatrix))
////	{
////		state[0].judder = false;
////		_auto_convergence.auto_convergence = adjusted_convergence(prev_new_convergence, convergence, prev_scale);
////		//return _auto_convergence;
////	}
////	else
////	{
////
////		//float4 stereo = StereoParams.Load(0);
////		//float separation = GS_S_CONSTANT_BUFFER.separation, convergence = GS_S_CONSTANT_BUFFER.convergence, eye = GS_S_CONSTANT_BUFFER.eye;// , raw_sep = stereo.w;
////
////		zr = zbuffer.Load(int3(0, 0, 0));
////		zl = zbuffer.Load(int3(1, 0, 0));
////
////		// stereo2mono will only work in SLI if StereoFlagsDX10=0x00000008 or
////		// the profile supports CM, so we might not have data from the left
////		// eye here and check that it is valid before using it - that way at
////		// least we will have some auto-convergence, but objects that only
////		// obscure the camera in the left eye won't trigger auto-convergence:
////		if (depth_buffer_func == 5 || depth_buffer_func == 7)
////		{
////			z = 1 - (zl ? max(zl, zr) : zr);
////		}
////		else {
////			z = (zl < 1 ? min(zl, zr) : zr);
////		}
////		
////
////		w_depth_info_near_width _w_depth_info_near_width = z_to_w_depth_info_near_width(z);
////		float w = _w_depth_info_near_width._w_depth_info.w;
////
////		if (isinf(w) || w < 0 || w > 10000) {
////			// No depth buffer, auto-convergence cannot work. Bail now,
////			// otherwise we would set the hard maximum convergence limit
////			state[0].judder = false;
////			//return _auto_convergence;
////		}
////		else {
////			_auto_convergence.nearest_w = w;
////			_auto_convergence._depth_info = _w_depth_info_near_width._w_depth_info._depth_info;
////			float w_scale = _w_depth_info_near_width.near_width / 0.1;
////			//auto_convergence.x = z;
////	//auto_convergence.y = w;
////
////	// Since there is some lag between setting the auto-convergence and it
////	// taking effect, the convergence from this frame may not be the
////	// convergence we previously set (which may still be in flight to the
////	// CPU). This can lead to the slow convergence transitions appearing to
////	// stutter, since although we are using the same convergence in the
////	// calculation as last time, the depth buffer (and in particular, the
////	// small subset of points we sample from it) is different and we may
////	// come up with a different result (even sometimes going backwards).
////	// To counter this and eliminate the stutter, if we tried to set a
////	// convergence in the last frame we will use it as a starting point for
////	// the calculations in this frame instead of the current convergence.
////
////			if (prev_auto_convergence_enabled) {
////				current_convergence = state[0].last_set_convergence;
////				if (current_convergence < 0.0)
////					current_convergence = convergence;
////				else
////					state[0].last_set_convergence = -1.0f;
////			}
////			else {
////				current_convergence = convergence;
////				state[0].last_set_convergence = -1.0f;
////				state[0].last_convergence.xyzw = -1.0f;
////			}
////
////			// A lot of the maths below is experimental to try to find a good
////			// auto-convergence algorithm that works well with a wide variety of
////			// screen sizes, seating distances, and varying scenes in the game.
////
////			// Apply the max convergence now, before we apply the popout bias, on
////			// the theory that the max suitable convergence is going to vary based
////			// on screen size
////			float _max_convergence_soft = w_scale * max_convergence_soft;//(w_range * max_convergence_soft) + _wnf.n;
////			float _max_convergence_hard = w_scale * max_convergence_hard;// (w_range * max_convergence_hard) + _wnf.n;
////			float _min_convergence = w_scale * min_convergence;// (w_range * min_convergence) + _wnf.n;
////			float _slow_convergence_rate = w_scale * slow_convergence_rate;// (w_range * slow_convergence_rate);
////			float _instant_convergence_threshold = w_scale * instant_convergence_threshold;// (w_range * instant_convergence_threshold);
////			float _anti_judder_threshold = w_scale * anti_judder_threshold;// (w_range * anti_judder_threshold);
////			float _slow_convergence_threshold_near = w_scale * slow_convergence_threshold_near;// (w_range * slow_convergence_threshold_near);
////			float _slow_convergence_threshold_far = w_scale * slow_convergence_threshold_far;// (w_range * slow_convergence_threshold_far);
////
////			target_convergence = min(_auto_convergence.nearest_w, _max_convergence_soft);
////
////			// Disabling this for now since we want the user popout bias to be
////			// saved in the d3dx_user.ini, meaning we can't calculate it on the
////			// GPU. TODO: Maybe bring this back once able to stage arbitrary buffers.
////			if (user_convergence_delta) {
////				//	// User adjusted the convergence. Convert this to an equivalent
////				//	// popout bias for auto-convergence that we save in a buffer on
////				//	// the GPU. This is the below formula re-arranged:
////				target_popout_bias = (final_separation*(convergence - target_convergence) / (raw_separation*_auto_convergence.nearest_w));
////				//target_popout_bias = ((convergence - target_convergence) / w);
////				target_popout_bias = min(max(target_popout_bias, -1), 1) - ini_popout_bias;
////				state[0].user_popout_bias = target_popout_bias;
////			}
////
////			// Apply the popout bias. This experimental formula is derived by
////			// taking the nvidia formula with the perspective divide and the
////			// original x=0:
////			//
////			//   x' = x + separation * (depth - convergence) / depth
////			//   x' = separation * (depth - convergence) / depth
////			//
////			// That gives us our original stereo corrected X value using a
////			// convergence that would place the closest object at screen depth
////			// (barring the result of capping the convergence). We want to find a
////			// new convergence value that would instead position the object
////			// slightly popped out - to do so in a way that is comfortable
////			// regardless of scene, screen size, and player distance from the
////			// screen we apply the popout bias to the x', call it x''. Because we
////			// are modifying this post-separation, we will need to multiply by the
////			// raw separation value so that it scales with separation (otherwise we
////			// would always end with the full pop-out regardless of separation -
////			// which is actually kind of cool - people who like toyification might
////			// appreciate it, but we do want turning the stereo effect down to
////			// reduce the stereo effect):
////			//
////			//   x'' = x' - (popout_bias * raw_separation)
////			//
////			// Then we rearrange the nvidia formula and substitute in the two
////			// previous formulas to find the new convergence:
////			//
////			//   x'' = separation * (depth - convergence') / depth
////			//   convergence' = depth * (1 - (x'' / separation))
////			//   convergence' = depth * (((popout_bias * raw_separation) - x') / separation + 1)
////			//   convergence' = depth * popout * raw_separation / separation + convergence
////			//
////			//float new_convergence = w * (ini_popout_bias + state[0].user_popout_bias) + target_convergence;
////			float new_convergence = _auto_convergence.nearest_w * (ini_popout_bias + state[0].user_popout_bias) * raw_separation / final_separation + target_convergence;
////			//float new_convergence = w * (ini_popout_bias + state[0].user_popout_bias) * separation + target_convergence;
////			//auto_convergence = new_convergence;
////
////			// Apply the minimum convergence now to ensure we can't go negative
////			// regardless of what the popout bias did, and a hard maximum
////			// convergence to prevent us going near infinity:
////			new_convergence = min(max(new_convergence, _min_convergence), _max_convergence_hard);
////
////			// The *2 here is to compensate for the lag in setting the
////			// convergence due to the asynchronous transfer.
////			float diff = _slow_convergence_rate * (time - prev_time);// *2;
////
////			convergence_difference = new_convergence - current_convergence;
////			if (abs(convergence_difference) >= _instant_convergence_threshold) {
////
////				// The anti-judder countermeasure aims to detect situations
////				// where the auto-convergence makes an adjustment that moves
////				// something on or off screen, that in turn triggers another
////				// auto-convergence correction causing an oscillation between
////				// two or more convergence values. In this situation we want to
////				// stop trying to set the convergence back to a value it
////				// recently was, but we also have to choose which state we stop
////				// in. To try to avoid the camera being obscured, we try to
////				// stop in the lower convergence state
////				if (any(abs(new_convergence - state[0].last_convergence.xyzw) < _anti_judder_threshold)) {
////					state[0].judder = true;
////					state[0].judder_time = time;
////					if (new_convergence < current_convergence) {
////						_auto_convergence.auto_convergence = new_convergence;
////						state[0].last_set_convergence = _auto_convergence.auto_convergence;
////						state[0].last_convergence.xyzw = float4(current_convergence, state[0].last_convergence.xyz);
////						//return _auto_convergence;
////					}
////					//else {
////					//	_auto_convergence.auto_convergence = 1.#SNAN;
////						//return _auto_convergence;
////					//}
////					
////				}
////				else {
////					_auto_convergence.auto_convergence = new_convergence;
////					state[0].last_convergence.xyzw = float4(current_convergence, state[0].last_convergence.xyz);
////					state[0].last_set_convergence = _auto_convergence.auto_convergence;
////					state[0].judder = false;
////				}	
////			}
////			else if (-convergence_difference > _slow_convergence_threshold_near) {
////				_auto_convergence.auto_convergence = max(new_convergence, current_convergence - diff);
////				state[0].last_convergence.xyzw = float4(current_convergence, state[0].last_convergence.xyz);
////				state[0].last_set_convergence = _auto_convergence.auto_convergence;
////				state[0].judder = false;
////			}
////			else if (convergence_difference > _slow_convergence_threshold_far) {
////				_auto_convergence.auto_convergence = min(new_convergence, current_convergence + diff);
////				state[0].last_convergence.xyzw = float4(current_convergence, state[0].last_convergence.xyz);
////				state[0].last_set_convergence = _auto_convergence.auto_convergence;
////				state[0].judder = false;
////			}
////			else {
////				//_auto_convergence.auto_convergence = 1.#QNAN;
////				state[0].last_convergence.xyzw = float4(current_convergence, state[0].last_convergence.xyz);
////				state[0].last_set_convergence = _auto_convergence.auto_convergence;
////				state[0].judder = false;
////			}
////		}
////	}
////	return _auto_convergence;
////};
//struct POutConv
//{
//	float left    : SV_Target0;
//	float right  : SV_Target1;
//};
//POutConv auto_convergence_()
//{	
//	//float4 params = stereo_params.Load(0);
//	POutConv output;
//	/*stereo_params_output_left = params;
//	stereo_params_output_right = params;
//	stereo_params_output_left_mono = params;
//	stereo_params_output_right_mono = params;*/
//	auto_convergence _auto_convergence = get_auto_convergence();
//	if (_auto_convergence.auto_convergence >= 0.0)
//	{
//		output.left = _auto_convergence.auto_convergence;
//		output.right = _auto_convergence.auto_convergence;
//	}
//	else {
//		output.left = convergence;
//		output.right = convergence;
//	}
//
//	//output.left =  0.0;
//	//output.right = 0.0;
//	//else {
//	//	output.left = convergence;
//	//	output.right = convergence;
//	//}
//	/*output.left.x = 0.0f;
//	output.left.y = 0.0f;
//	output.left.z = 0.0f;
//	output.left.w = 0.0f;
//
//	output.right.x = 0.0f;
//	output.right.y = 0.0f;
//	output.right.z = 0.0f;
//	output.right.w = 1.0f;
//
//	output.left_mono.x = 0.0f;
//	output.left_mono.y = 0.0f;
//	output.left_mono.z = 0.0f;
//	output.left_mono.w = 0.0f;
//
//	output.right_mono.x = 0.0f;
//	output.right_mono.y = 0.0f;
//	output.right_mono.z = 0.0f;
//	output.right_mono.w = 1.0f;*/
//
//	return output;
//
//	//stereo_params_output_left[0].nearest_object_separation = nearest_object_separation;
//	//stereo_params_output_right[0].nearest_object_separation = -nearest_object_separation;
//	//stereo_params_output_left_mono[0].nearest_object_separation = nearest_object_separation;
//	//stereo_params_output_right_mono[0].nearest_object_separation = -nearest_object_separation;
//
//	//stereo_params_output_left[0].final_separation = final_separation;
//	//stereo_params_output_right[0].final_separation = -final_separation;
//	//stereo_params_output_left_mono[0].final_separation = final_separation;
//	//stereo_params_output_right_mono[0].final_separation = -final_separation;
//
//	//stereo_params_output_left[0].raw_separation = raw_separation;
//	//stereo_params_output_right[0].raw_separation = -raw_separation;
//	//stereo_params_output_left_mono[0].raw_separation = raw_separation;
//	//stereo_params_output_right_mono[0].raw_separation = -raw_separation;
//
//	//stereo_params_output_left[0].raw_separation = 0.0;
//	//stereo_params_output_right[0].raw_separation = 1.0;
//	//stereo_params_output_left_mono[0].raw_separation = 0.0;
//	//stereo_params_output_right_mono[0].raw_separation = 1.0;
//	//stereo_params_output_left[0].convergence = convergence;
//	//stereo_params_output_right[0].convergence = convergence;
//};
////void auto_convergence_auto_hud(out float4 stereo_params_output_left : SV_Target0, out float4 stereo_params_output_right : SV_Target1, out float4 stereo_params_output_left_mono : SV_Target2, out float4 stereo_params_output_right_mono : SV_Target3)
////{
////	float4 params = stereo_params.Load(0);
////	stereo_params_output_left = params;
////	stereo_params_output_right = params;
////	stereo_params_output_left_mono = params;
////	stereo_params_output_right_mono = params;
////	auto_convergence _auto_convergence = get_auto_convergence();
////	if (_auto_convergence.auto_convergence >= 0.0)
////	{
////		stereo_params_output_left.y = _auto_convergence.auto_convergence;
////		stereo_params_output_right.y = _auto_convergence.auto_convergence;
////		if (_auto_convergence.nearest_w >= 0.0)
////		{
////			float hud_depth_offset_override = min(((params.z * (_auto_convergence.nearest_w - _auto_convergence.auto_convergence)) / _auto_convergence.nearest_w), hud_depth_max_offset_in);
////			stereo_params_output_left.x = hud_depth_offset_override;
////			//stereo_params_output_left_mono[0].nearest_object_separation = hud_depth_offset_override;
////			stereo_params_output_right.x = -hud_depth_offset_override;
////			//stereo_params_output_right_mono[0].nearest_object_separation = -hud_depth_offset_override;
////
////			//stereo_params_output_left[0].nearest_object_separation = nearest_object_separation;
////			//stereo_params_output_left_mono[0].nearest_object_separation = nearest_object_separation;
////			//stereo_params_output_right[0].nearest_object_separation = -nearest_object_separation;
////			//stereo_params_output_right_mono[0].nearest_object_separation = -nearest_object_separation;
////		}
////		//else if (state[0].nearest_w > 0.0)
////		//{
////		//	float hud_depth_offset_override = min(((final_separation * (state[0].nearest_w - _auto_convergence.auto_convergence)) / state[0].nearest_w), hud_depth_max_offset_in);
////
////		//	stereo_params_output_left[0].nearest_object_separation = hud_depth_offset_override;// nearest_object_separation;
////		//	stereo_params_output_left_mono[0].nearest_object_separation = hud_depth_offset_override; //nearest_object_separation;
////		//	stereo_params_output_right[0].nearest_object_separation = -hud_depth_offset_override;//-nearest_object_separation;
////		//	stereo_params_output_right_mono[0].nearest_object_separation = -hud_depth_offset_override;//-nearest_object_separation;
////		//}
////		else {
////			float nearest_object_separation = stereo_params.Load(0).x;
////			stereo_params_output_left.x = nearest_object_separation;
////			//stereo_params_output_left_mono[0].nearest_object_separation = nearest_object_separation;
////			stereo_params_output_right.x = -nearest_object_separation;
////			//stereo_params_output_right_mono[0].nearest_object_separation = -nearest_object_separation;
////		}
////	}
////	else {
////		float convergence = stereo_params.Load(0).y;
////		stereo_params_output_left.y = convergence;
////		stereo_params_output_right.y = convergence;
////		if (_auto_convergence.nearest_w >= 0.0)
////		{
////			float hud_depth_offset_override = min(((params.z * (_auto_convergence.nearest_w - convergence)) / _auto_convergence.nearest_w), hud_depth_max_offset_in);
////			stereo_params_output_left.x = hud_depth_offset_override;
////			//stereo_params_output_left_mono[0].nearest_object_separation = hud_depth_offset_override;
////			stereo_params_output_right.x = -hud_depth_offset_override;
////			//stereo_params_output_right_mono[0].nearest_object_separation = -hud_depth_offset_override;
////		}
////		//else if (state[0].nearest_w > 0.0)
////		//{
////		//	float hud_depth_offset_override = min(((final_separation * (state[0].nearest_w - convergence)) / state[0].nearest_w), hud_depth_max_offset_in);
////		//	stereo_params_output_left[0].nearest_object_separation = hud_depth_offset_override;//nearest_object_separation;
////		//	stereo_params_output_left_mono[0].nearest_object_separation = hud_depth_offset_override;//nearest_object_separation;
////		//	stereo_params_output_right[0].nearest_object_separation = -hud_depth_offset_override;//-nearest_object_separation;
////		//	stereo_params_output_right_mono[0].nearest_object_separation = -hud_depth_offset_override;//-nearest_object_separation;
////		//}
////		else {
////			float nearest_object_separation = stereo_params.Load(0).x;
////			stereo_params_output_left.x = nearest_object_separation;
////			//stereo_params_output_left_mono[0].nearest_object_separation = nearest_object_separation;
////			stereo_params_output_right.x = -nearest_object_separation;
////			//stereo_params_output_right_mono[0].nearest_object_separation = -nearest_object_separation;
////		}
////	}
////
////	stereo_params_output_left.z = params.z;
////	stereo_params_output_left.w = 0.0f;
////
////	stereo_params_output_right.z = -params.z;
////	stereo_params_output_right.w = 1.0f;
////
////	stereo_params_output_left_mono.z = 0.0f;
////	stereo_params_output_left_mono.w = 0.0f;
////
////	stereo_params_output_right_mono.z = 0.0f;
////	stereo_params_output_right_mono.w = 1.0f;
////	/*stereo_params_output_left[0].nearest_object_separation = _auto_convergence.nearest_w;
////	stereo_params_output_left_mono[0].nearest_object_separation = _auto_convergence.nearest_w;
////	stereo_params_output_right[0].nearest_object_separation = -_auto_convergence.nearest_w;
////	stereo_params_output_right_mono[0].nearest_object_separation = -_auto_convergence.nearest_w;*/
////	//stereo_params_output_left[0].convergence = 0.1;
////	//stereo_params_output_right[0].convergence = 0.1;
////};
////void auto_convergence_depth_info(out float4 stereo_params_output_left : SV_Target0, out float4 stereo_params_output_right : SV_Target1, out float4 stereo_params_output_left_mono : SV_Target2, out float4 stereo_params_output_right_mono : SV_Target3)
////{
////	float4 params = stereo_params.Load(0);
////	stereo_params_output_left = params;
////	stereo_params_output_right = params;
////	stereo_params_output_left_mono = params;
////	stereo_params_output_right_mono = params;
////	auto_convergence _auto_convergence = get_auto_convergence();
////	if (_auto_convergence.auto_convergence != 1.#QNAN)
////	{
////		stereo_params_output_left.y = _auto_convergence.auto_convergence;
////		stereo_params_output_right.y = _auto_convergence.auto_convergence;
////	}
////	else {
////		float convergence = stereo_params.Load(0).y;
////		stereo_params_output_left.y = convergence;
////		stereo_params_output_right.y = convergence;
////	}
////
////	stereo_params_output_left.x = params.x;
////	stereo_params_output_left.z = params.z;
////	stereo_params_output_left.w = 0.0f;
////
////	stereo_params_output_right.x = -params.x;
////	stereo_params_output_right.z = -params.z;
////	stereo_params_output_right.w = 1.0f;
////
////	stereo_params_output_left_mono.x = params.x;
////	stereo_params_output_left_mono.z = 0.0f;
////	stereo_params_output_left_mono.w = 0.0f;
////
////	stereo_params_output_right_mono.x = -params.x;
////	stereo_params_output_right_mono.z = 0.0f;
////	stereo_params_output_right_mono.w = 1.0f;
////
////	depth_output[0] = _auto_convergence._depth_info;
////};
////void auto_convergence_auto_hud_depth_info(out float4 stereo_params_output_left : SV_Target0, out float4 stereo_params_output_right : SV_Target1, out float4 stereo_params_output_left_mono : SV_Target2, out float4 stereo_params_output_right_mono : SV_Target3)
////{
////	float4 params = stereo_params.Load(0);
////	stereo_params_output_left = params;
////	stereo_params_output_right = params;
////	stereo_params_output_left_mono = params;
////	stereo_params_output_right_mono = params;
////	auto_convergence _auto_convergence = get_auto_convergence(params.y, params.z);
////	if (_auto_convergence.auto_convergence != 1.#QNAN)
////	{
////		stereo_params_output_left.y = _auto_convergence.auto_convergence;
////		stereo_params_output_right.y = _auto_convergence.auto_convergence;
////		if (_auto_convergence.nearest_w != 1.#QNAN)
////		{
////			float hud_depth_offset_override = min((params.z * (_auto_convergence.nearest_w - _auto_convergence.auto_convergence) / _auto_convergence.nearest_w), hud_depth_max_offset_in);
////			stereo_params_output_left.x = hud_depth_offset_override;
////			//stereo_params_output_left_mono[0].nearest_object_separation = hud_depth_offset_override;
////			stereo_params_output_right.x = -hud_depth_offset_override;
////			//stereo_params_output_right_mono[0].nearest_object_separation = -hud_depth_offset_override;
////		}
////		else {
////			float nearest_object_separation = stereo_params.Load(0).x;
////			stereo_params_output_left.x = nearest_object_separation;
////			//stereo_params_output_left_mono[0].nearest_object_separation = nearest_object_separation;
////			stereo_params_output_right.x = -nearest_object_separation;
////			//stereo_params_output_right_mono[0].nearest_object_separation = -nearest_object_separation;
////		}
////	}
////	else {
////		float convergence = stereo_params.Load(0).y;
////		stereo_params_output_left.y = convergence;
////		stereo_params_output_right.y = convergence;
////		if (_auto_convergence.nearest_w != 1.#QNAN)
////		{
////			float hud_depth_offset_override = min((params.z * (_auto_convergence.nearest_w - _auto_convergence.auto_convergence) / _auto_convergence.nearest_w), hud_depth_max_offset_in);
////			stereo_params_output_left.x = hud_depth_offset_override;
////			//stereo_params_output_left_mono[0].nearest_object_separation = hud_depth_offset_override;
////			stereo_params_output_right.x = -hud_depth_offset_override;
////			//stereo_params_output_right_mono[0].nearest_object_separation = -hud_depth_offset_override;
////		}
////		else {
////			float nearest_object_separation = stereo_params.Load(0).x;
////			stereo_params_output_left.x = nearest_object_separation;
////		//	stereo_params_output_left_mono[0].nearest_object_separation = nearest_object_separation;
////			stereo_params_output_right.x = -nearest_object_separation;
////			//stereo_params_output_right_mono[0].nearest_object_separation = -nearest_object_separation;
////		}
////	}
////
////	stereo_params_output_left.z = params.z;
////	stereo_params_output_left.w = 0.0f;
////
////	stereo_params_output_right.z = -params.z;
////	stereo_params_output_right.w = 1.0f;
////
////	stereo_params_output_left_mono.z = 0.0f;
////	stereo_params_output_left_mono.w = 0.0f;
////
////	stereo_params_output_right_mono.z = 0.0f;
////	stereo_params_output_right_mono.w = 1.0f;
////
////	depth_output[0] = _auto_convergence._depth_info;
////};
//void downscale_half_max(float4 pos : SV_Position0, out float result : SV_Target0)
//{
//	float x = floor(pos.x) * 2;
//	float y = floor(pos.y) * 2;
//	if (depth_buffer_func == 5 || depth_buffer_func == 7)
//	{
//		result = zbuffer.Load(float3(x + 0, y + 0, 0));
//		result = max(zbuffer.Load(float3(x + 1, y + 0, 0)), result);
//		result = max(zbuffer.Load(float3(x + 0, y + 1, 0)), result);
//		result = max(zbuffer.Load(float3(x + 1, y + 1, 0)), result);
//	}
//	else {
//		result = zbuffer.Load(float3(x + 0, y + 0, 0));
//		result = min(zbuffer.Load(float3(x + 1, y + 0, 0)), result);
//		result = min(zbuffer.Load(float3(x + 0, y + 1, 0)), result);
//		result = min(zbuffer.Load(float3(x + 1, y + 1, 0)), result);
//	}
//}