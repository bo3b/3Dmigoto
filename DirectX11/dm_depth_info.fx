cbuffer params : register(b13)
{
	uint depth_buffer_func;
};
cbuffer cbMatrix : register(b12)
{
	float4x4 mMatrix : packoffset(c0);
};
//cbuffer cbMatrixLastWorking : register(b11)
//{
//	float4x4 mLastWorkingMatrix : packoffset(c0);
//};
//RWStructuredBuffer<float4x4> mLastWorkingMatrix : register(u4);
cbuffer cbMatrixInfo : register(b11)
{
	float mDP4;
};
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
static float FLT_MAX = 3.402823466e+38F;
bool IsNaN(float x)
{
	return (asuint(x) & 0x7fffffff) > 0x7f800000;
}
bool IsInf(float x)
{
	return (min(x, FLT_MAX) != x || max(x, -FLT_MAX) != x);
}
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
}
Texture2D<float> zbuffer : register(t110);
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
struct stereoParams
{
	float separation;
	float convergence;
	uint eye;
	float transform;
	float nearest_w;
	float hud_offset;
	float raw_separation;
};
RWStructuredBuffer<struct stereoParams> stereo_buffers : register(u3);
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
cbuffer auto_convergence_uav_cpu : register(b10)
{
	float final_separation;
	float raw_separation;
	uint depth_buffer_func_uav;
	float time;
};
struct auto_conv_result
{
	uint matrix_fail;
};
RWStructuredBuffer<struct auto_conv_result> result : register(u1);
float _auto_hud_depth(float new_offset, float offset_difference, float time)
{
	//if (new_depth < 0.0f)
		//return state[0].current_hud_depth;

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

	stereo_buffers[0].separation = -final_separation;
	stereo_buffers[0].raw_separation = -raw_separation;

	stereo_buffers[1].separation = final_separation;
	stereo_buffers[1].raw_separation = raw_separation;

	stereo_buffers[2].separation = -final_separation;
	stereo_buffers[2].raw_separation = -raw_separation;

	stereo_buffers[3].separation = final_separation;
	stereo_buffers[3].raw_separation = raw_separation;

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

	stereo_buffers[0].separation = -final_separation;
	stereo_buffers[0].raw_separation = -raw_separation;

	stereo_buffers[1].separation = final_separation;
	stereo_buffers[1].raw_separation = raw_separation;

	stereo_buffers[2].separation = -final_separation;
	stereo_buffers[2].raw_separation = -raw_separation;

	stereo_buffers[3].separation = final_separation;
	stereo_buffers[3].raw_separation = raw_separation;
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
void nearest_w_auto_hud_uav()
{
	float zr, zl, z;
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