//cbuffer stereo_params : register(b11) {
//	float convergence;
//	float nearest_object_separation;
//	float final_separation;
//	//float raw_separation;
//	uint eye;
//};
//Texture1D<float4> stereo_params : register(t125);

cbuffer params : register(b13)
{
	uint depth_buffer_func;
};
//struct depth_info {
//	float3 origin;
//	bool row_vector;
//};
//RWStructuredBuffer<struct depth_info> depth_output : register(u1);
cbuffer cbMatrix : register(b12)
{
	float4x4 mMatrix : packoffset(c0);
};
cbuffer cbMatrixInfo : register(b11)
{
	//float mMatrixIsRowMajor;
	//float mMatrixPreMultiplied;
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
struct Plane
{
	float a, b, c, d;
};
//struct w_depth_info
//{
//	float w;
//	depth_info _depth_info;
//};
struct w_near_corner_dist
{
	//w_depth_info _w_depth_info;
	float w;
	float near_corner_dist;
	float3 origin;
};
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
//	//float3 origin;
//	_w_depth_info_near_width._w_depth_info._depth_info.origin.x = -((b * (h * k - g * l) + c * (f * l - h * j) + d * (g * j - f * k)) / (a * (g * j - f * k) + b * (e * k - g * i) + c * (f * i - e * j)));
//	_w_depth_info_near_width._w_depth_info._depth_info.origin.y = -((((g * i - e * k) * _w_depth_info_near_width._w_depth_info._depth_info.origin.x) + (g * l - h * k)) / (g * j - f * k));
//	_w_depth_info_near_width._w_depth_info._depth_info.origin.z = -(((j * _w_depth_info_near_width._w_depth_info._depth_info.origin.y) + (i * _w_depth_info_near_width._w_depth_info._depth_info.origin.x) + l) / k);
//	float4x4 mInverse = inverse(mMatrix);
//	float4 near_pos;
//	near_pos.x = mInverse[3][0];
//	near_pos.y = mInverse[3][1];
//	near_pos.z = mInverse[3][2];
//	near_pos.w = mInverse[3][3];
//	near_pos.xyz /= near_pos.w;
//	float origin_to_near_plane = -near_plane_row.a*_w_depth_info_near_width._w_depth_info._depth_info.origin.x - near_plane_row.b*_w_depth_info_near_width._w_depth_info._depth_info.origin.y - near_plane_row.c*_w_depth_info_near_width._w_depth_info._depth_info.origin.z - near_plane_row.d;
//	float3 near_dif;
//	near_dif.x = _w_depth_info_near_width._w_depth_info._depth_info.origin.x - near_pos.x;
//	near_dif.y = _w_depth_info_near_width._w_depth_info._depth_info.origin.y - near_pos.y;
//	near_dif.z = _w_depth_info_near_width._w_depth_info._depth_info.origin.z - near_pos.z;
//	float _near_dist = sqrt((near_dif.x * near_dif.x) + (near_dif.y * near_dif.y));
//	float near_dist = sqrt((_near_dist * _near_dist) + (near_dif.z * near_dif.z));
//	if (near_dist >= (origin_to_near_plane * 1.01) || near_dist <= (origin_to_near_plane * 0.99))
//	{
//		//column vector
//		_w_depth_info_near_width._w_depth_info._depth_info.row_vector = false;
//		float4x4 mMatrixTrans = transpose(mMatrix);
//		//Left clipping plane
//		left_plane_column.a = mMatrixTrans._14 + mMatrixTrans._11;
//		left_plane_column.b = mMatrixTrans._24 + mMatrixTrans._21;
//		left_plane_column.c = mMatrixTrans._34 + mMatrixTrans._31;
//		left_plane_column.d = mMatrixTrans._44 + mMatrixTrans._41;
//		mag = sqrt(left_plane_column.a * left_plane_column.a + left_plane_column.b * left_plane_column.b + left_plane_column.c * left_plane_column.c);
//		left_plane_column.a = left_plane_column.a / mag;
//		left_plane_column.b = left_plane_column.b / mag;
//		left_plane_column.c = left_plane_column.c / mag;
//		left_plane_column.d = left_plane_column.d / mag;
//		// Right clipping plane
//		right_plane_column.a = mMatrixTrans._14 - mMatrixTrans._11;
//		right_plane_column.b = mMatrixTrans._24 - mMatrixTrans._21;
//		right_plane_column.c = mMatrixTrans._34 - mMatrixTrans._31;
//		right_plane_column.d = mMatrixTrans._44 - mMatrixTrans._41;
//		mag = sqrt(right_plane_column.a * right_plane_column.a + right_plane_column.b * right_plane_column.b + right_plane_column.c * right_plane_column.c);
//		right_plane_column.a = right_plane_column.a / mag;
//		right_plane_column.b = right_plane_column.b / mag;
//		right_plane_column.c = right_plane_column.c / mag;
//		right_plane_column.d = right_plane_column.d / mag;
//		//Top clipping plane
//		top_plane_column.a = mMatrixTrans._14 - mMatrixTrans._12;
//		top_plane_column.b = mMatrixTrans._24 - mMatrixTrans._22;
//		top_plane_column.c = mMatrixTrans._34 - mMatrixTrans._32;
//		top_plane_column.d = mMatrixTrans._44 - mMatrixTrans._42;
//		mag = sqrt(top_plane_column.a * top_plane_column.a + top_plane_column.b * top_plane_column.b + top_plane_column.c * top_plane_column.c);
//		top_plane_column.a = top_plane_column.a / mag;
//		top_plane_column.b = top_plane_column.b / mag;
//		top_plane_column.c = top_plane_column.c / mag;
//		top_plane_column.d = top_plane_column.d / mag;
//		// Near clipping plane
//		near_plane_column.a = mMatrixTrans._13;
//		near_plane_column.b = mMatrixTrans._23;
//		near_plane_column.c = mMatrixTrans._33;
//		near_plane_column.d = mMatrixTrans._43;
//		mag = sqrt(near_plane_column.a * near_plane_column.a + near_plane_column.b * near_plane_column.b + near_plane_column.c * near_plane_column.c);
//		near_plane_column.a = near_plane_column.a / mag;
//		near_plane_column.b = near_plane_column.b / mag;
//		near_plane_column.c = near_plane_column.c / mag;
//		near_plane_column.d = near_plane_column.d / mag;
//		float a = left_plane_column.a;
//		float b = left_plane_column.b;
//		float c = left_plane_column.c;
//		float d = left_plane_column.d;
//		float e = right_plane_column.a;
//		float f = right_plane_column.b;
//		float g = right_plane_column.c;
//		float h = right_plane_column.d;
//		float i = top_plane_column.a;
//		float j = top_plane_column.b;
//		float k = top_plane_column.c;
//		float l = top_plane_column.d;
//		_w_depth_info_near_width._w_depth_info._depth_info.origin.x = -((b * (h * k - g * l) + c * (f * l - h * j) + d * (g * j - f * k)) / (a * (g * j - f * k) + b * (e * k - g * i) + c * (f * i - e * j)));
//		_w_depth_info_near_width._w_depth_info._depth_info.origin.y = -((((g * i - e * k) * _w_depth_info_near_width._w_depth_info._depth_info.origin.x) + (g * l - h * k)) / (g * j - f * k));
//		_w_depth_info_near_width._w_depth_info._depth_info.origin.z = -(((j * _w_depth_info_near_width._w_depth_info._depth_info.origin.y) + (i * _w_depth_info_near_width._w_depth_info._depth_info.origin.x) + l) / k);
//		mInverse = inverse(mMatrixTrans);
//		origin_to_near_plane = -near_plane_column.a*_w_depth_info_near_width._w_depth_info._depth_info.origin.x - near_plane_column.b*_w_depth_info_near_width._w_depth_info._depth_info.origin.y - near_plane_column.c*_w_depth_info_near_width._w_depth_info._depth_info.origin.z - near_plane_column.d;
//		pos.x = mInverse[2][0] + z * mInverse[3][0];
//		pos.y = mInverse[2][1] + z * mInverse[3][1];
//		pos.z = mInverse[2][2] + z * mInverse[3][2];
//		pos.w = mInverse[2][3] + z * mInverse[3][3];
//		near_left_pos.x = mInverse[0][0] - mInverse[3][0];
//		near_left_pos.y = mInverse[0][1] - mInverse[3][1];
//		near_left_pos.z = mInverse[0][2] - mInverse[3][2];
//		near_left_pos.w = mInverse[0][3] - mInverse[3][3];
//		near_left_pos.xyz /= near_left_pos.w;
//		near_right_pos.x = mInverse[0][0] + mInverse[3][0];
//		near_right_pos.y = mInverse[0][1] + mInverse[3][1];
//		near_right_pos.z = mInverse[0][2] + mInverse[3][2];
//		near_right_pos.w = mInverse[0][3] + mInverse[3][3];
//		near_right_pos.xyz /= near_right_pos.w;
//	}
//	else {
//		_w_depth_info_near_width._w_depth_info._depth_info.row_vector = true;
//		pos.x = mInverse[2][0] * z + mInverse[3][0];
//		pos.y = mInverse[2][1] * z + mInverse[3][1];
//		pos.z = mInverse[2][2] * z + mInverse[3][2];
//		pos.w = mInverse[2][3] * z + mInverse[3][3];
//
//		near_left_pos.x = -mInverse[0][0] + mInverse[3][0];
//		near_left_pos.y = -mInverse[0][1] + mInverse[3][1];
//		near_left_pos.z = -mInverse[0][2] + mInverse[3][2];
//		near_left_pos.w = -mInverse[0][3] + mInverse[3][3];
//		near_left_pos.xyz /= near_left_pos.w;
//		near_right_pos.x = mInverse[0][0] + mInverse[3][0];
//		near_right_pos.y = mInverse[0][1] + mInverse[3][1];
//		near_right_pos.z = mInverse[0][2] + mInverse[3][2];
//		near_right_pos.w = mInverse[0][3] + mInverse[3][3];
//		near_right_pos.xyz /= near_right_pos.w;
//	}
//	float3 left_right_dif;
//	left_right_dif.x = near_left_pos.x - near_right_pos.x;
//	left_right_dif.y = near_left_pos.y - near_right_pos.y;
//	left_right_dif.z = near_left_pos.z - near_right_pos.z;
//	float _left_right_dist = sqrt((left_right_dif.x * left_right_dif.x) + (left_right_dif.y * left_right_dif.y));
//	float left_right_dist = sqrt((_left_right_dist * _left_right_dist) + (left_right_dif.z * left_right_dif.z));
//	float near_width = left_right_dist;
//	pos.xyz /= pos.w;
//	float3 dif;
//	dif.x = _w_depth_info_near_width._w_depth_info._depth_info.origin.x - pos.x;
//	dif.y = _w_depth_info_near_width._w_depth_info._depth_info.origin.y - pos.y;
//	dif.z = _w_depth_info_near_width._w_depth_info._depth_info.origin.z - pos.z;
//	float _dist = sqrt((dif.x * dif.x) + (dif.y * dif.y));
//	float dist = sqrt((_dist * _dist) + (dif.z * dif.z));
//	_w_depth_info_near_width.near_width = near_width;
//	_w_depth_info_near_width._w_depth_info.w = dist;
//	return _w_depth_info_near_width;
//}
w_near_corner_dist z_to_w_near_corner_dist(float z, bool reversed)
{
	w_near_corner_dist _w_near_corner_dist;
	Plane near_plane;
	Plane left_plane;
	Plane right_plane;
	Plane top_plane;
	float mag;
	float4 pos;
	float4 corner_pos;

	if (mDP4)
	{
		//Left clipping plane
		left_plane.a = mMatrix._14 + mMatrix._11;
		left_plane.b = mMatrix._24 + mMatrix._21;
		left_plane.c = mMatrix._34 + mMatrix._31;
		left_plane.d = mMatrix._44 + mMatrix._41;
		mag = sqrt(left_plane.a * left_plane.a + left_plane.b * left_plane.b + left_plane.c * left_plane.c);
		left_plane.a = left_plane.a / mag;
		left_plane.b = left_plane.b / mag;
		left_plane.c = left_plane.c / mag;
		left_plane.d = left_plane.d / mag;
		// Right clipping plane
		right_plane.a = mMatrix._14 - mMatrix._11;
		right_plane.b = mMatrix._24 - mMatrix._21;
		right_plane.c = mMatrix._34 - mMatrix._31;
		right_plane.d = mMatrix._44 - mMatrix._41;
		mag = sqrt(right_plane.a * right_plane.a + right_plane.b * right_plane.b + right_plane.c * right_plane.c);
		right_plane.a = right_plane.a / mag;
		right_plane.b = right_plane.b / mag;
		right_plane.c = right_plane.c / mag;
		right_plane.d = right_plane.d / mag;
		//Top clipping plane
		top_plane.a = mMatrix._14 - mMatrix._12;
		top_plane.b = mMatrix._24 - mMatrix._22;
		top_plane.c = mMatrix._34 - mMatrix._32;
		top_plane.d = mMatrix._44 - mMatrix._42;
		mag = sqrt(top_plane.a * top_plane.a + top_plane.b * top_plane.b + top_plane.c * top_plane.c);
		top_plane.a = top_plane.a / mag;
		top_plane.b = top_plane.b / mag;
		top_plane.c = top_plane.c / mag;
		top_plane.d = top_plane.d / mag;
	}
	else {
		//Left clipping plane
		left_plane.a = mMatrix._41 + mMatrix._11;
		left_plane.b = mMatrix._42 + mMatrix._12;
		left_plane.c = mMatrix._43 + mMatrix._13;
		left_plane.d = mMatrix._44 + mMatrix._14;
		mag = sqrt(left_plane.a * left_plane.a + left_plane.b * left_plane.b + left_plane.c * left_plane.c);
		left_plane.a = left_plane.a / mag;
		left_plane.b = left_plane.b / mag;
		left_plane.c = left_plane.c / mag;
		left_plane.d = left_plane.d / mag;
		// Right clipping plane
		right_plane.a = mMatrix._41 - mMatrix._11;
		right_plane.b = mMatrix._42 - mMatrix._12;
		right_plane.c = mMatrix._43 - mMatrix._13;
		right_plane.d = mMatrix._44 - mMatrix._14;
		mag = sqrt(right_plane.a * right_plane.a + right_plane.b * right_plane.b + right_plane.c * right_plane.c);
		right_plane.a = right_plane.a / mag;
		right_plane.b = right_plane.b / mag;
		right_plane.c = right_plane.c / mag;
		right_plane.d = right_plane.d / mag;
		//Top clipping plane
		top_plane.a = mMatrix._41 - mMatrix._21;
		top_plane.b = mMatrix._42 - mMatrix._22;
		top_plane.c = mMatrix._43 - mMatrix._23;
		top_plane.d = mMatrix._44 - mMatrix._24;
		mag = sqrt(top_plane.a * top_plane.a + top_plane.b * top_plane.b + top_plane.c * top_plane.c);
		top_plane.a = top_plane.a / mag;
		top_plane.b = top_plane.b / mag;
		top_plane.c = top_plane.c / mag;
		top_plane.d = top_plane.d / mag;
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
	_w_near_corner_dist.origin.x = -((b * (h * k - g * l) + c * (f * l - h * j) + d * (g * j - f * k)) / (a * (g * j - f * k) + b * (e * k - g * i) + c * (f * i - e * j)));
	_w_near_corner_dist.origin.y = -((((g * i - e * k) * _w_near_corner_dist.origin.x) + (g * l - h * k)) / (g * j - f * k));
	_w_near_corner_dist.origin.z = -(((j * _w_near_corner_dist.origin.y) + (i * _w_near_corner_dist.origin.x) + l) / k);

	if (mDP4)
	{
		float4x4 mInverse = inverse(mMatrix);
		pos.x = mInverse[2][0] * z + mInverse[3][0];
		pos.y = mInverse[2][1] * z + mInverse[3][1];
		pos.z = mInverse[2][2] * z + mInverse[3][2];
		pos.w = mInverse[2][3] * z + mInverse[3][3];

		if (reversed)
		{
			corner_pos.x = mInverse[0][0] + mInverse[1][0] + mInverse[2][0] + mInverse[3][0];
			corner_pos.y = mInverse[0][1] + mInverse[1][1] + mInverse[2][1] + mInverse[3][1];
			corner_pos.z = mInverse[0][2] + mInverse[1][2] + mInverse[2][2] + mInverse[3][2];
			corner_pos.w = mInverse[0][3] + mInverse[1][3] + mInverse[2][3] + mInverse[3][3];

		}
		else {
			corner_pos.x = mInverse[0][0] + mInverse[1][0] + mInverse[3][0];
			corner_pos.y = mInverse[0][1] + mInverse[1][1] + mInverse[3][1];
			corner_pos.z = mInverse[0][2] + mInverse[1][2] + mInverse[3][2];
			corner_pos.w = mInverse[0][3] + mInverse[1][3] + mInverse[3][3];
		}
	}
	else {

		float4x4 mInverse = inverse(mMatrix);
		pos.x = mInverse[0][2] * z + mInverse[0][3];
		pos.y = mInverse[1][2] * z + mInverse[1][3];
		pos.z = mInverse[2][2] * z + mInverse[2][3];
		pos.w = mInverse[3][2] * z + mInverse[3][3];

		if (reversed)
		{
			corner_pos.x = mInverse[0][0] + mInverse[0][1] + mInverse[0][2] + mInverse[0][3];
			corner_pos.y = mInverse[1][0] + mInverse[1][1] + mInverse[1][2] + mInverse[1][3];
			corner_pos.z = mInverse[2][0] + mInverse[2][1] + mInverse[2][2] + mInverse[2][3];
			corner_pos.w = mInverse[3][0] + mInverse[3][1] + mInverse[3][2] + mInverse[3][3];
		}
		else {
			corner_pos.x = mInverse[0][0] + mInverse[0][1] + mInverse[0][3];
			corner_pos.y = mInverse[1][0] + mInverse[1][1] + mInverse[1][3];
			corner_pos.z = mInverse[2][0] + mInverse[2][1] + mInverse[2][3];
			corner_pos.w = mInverse[3][0] + mInverse[3][1] + mInverse[3][3];
		}
	}

	corner_pos.xyz /= corner_pos.w;
	float3 corner_dif;
	corner_dif.x = _w_near_corner_dist.origin.x - corner_pos.x;
	corner_dif.y = _w_near_corner_dist.origin.y - corner_pos.y;
	corner_dif.z = _w_near_corner_dist.origin.z - corner_pos.z;
	float _corner_dist = sqrt((corner_dif.x * corner_dif.x) + (corner_dif.y * corner_dif.y));
	_w_near_corner_dist.near_corner_dist = sqrt((_corner_dist * _corner_dist) + (corner_dif.z * corner_dif.z));

	pos.xyz /= pos.w;
	float3 dif;
	dif.x = _w_near_corner_dist.origin.x - pos.x;
	dif.y = _w_near_corner_dist.origin.y - pos.y;
	dif.z = _w_near_corner_dist.origin.z - pos.z;
	float _dist = sqrt((dif.x * dif.x) + (dif.y * dif.y));
	_w_near_corner_dist.w = sqrt((_dist * _dist) + (dif.z * dif.z));
	return _w_near_corner_dist;
}
//w_depth_info z_to_w_depth_info(float z)
//{
//	w_depth_info _w_depth_info;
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
//	//float4 near_left_pos;
//	//float4 near_right_pos;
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
//	//float3 origin;
//	_w_depth_info._depth_info.origin.x = -((b * (h * k - g * l) + c * (f * l - h * j) + d * (g * j - f * k)) / (a * (g * j - f * k) + b * (e * k - g * i) + c * (f * i - e * j)));
//	_w_depth_info._depth_info.origin.y = -((((g * i - e * k) * _w_depth_info._depth_info.origin.x) + (g * l - h * k)) / (g * j - f * k));
//	_w_depth_info._depth_info.origin.z = -(((j * _w_depth_info._depth_info.origin.y) + (i * _w_depth_info._depth_info.origin.x) + l) / k);
//	float4x4 mInverse = inverse(mMatrix);
//	float4 near_pos;
//	near_pos.x = mInverse[3][0];
//	near_pos.y = mInverse[3][1];
//	near_pos.z = mInverse[3][2];
//	near_pos.w = mInverse[3][3];
//	near_pos.xyz /= near_pos.w;
//	float origin_to_near_plane = -near_plane_row.a*_w_depth_info._depth_info.origin.x - near_plane_row.b*_w_depth_info._depth_info.origin.y - near_plane_row.c*_w_depth_info._depth_info.origin.z - near_plane_row.d;
//	float3 near_dif;
//	near_dif.x = _w_depth_info._depth_info.origin.x - near_pos.x;
//	near_dif.y = _w_depth_info._depth_info.origin.y - near_pos.y;
//	near_dif.z = _w_depth_info._depth_info.origin.z - near_pos.z;
//	float _near_dist = sqrt((near_dif.x * near_dif.x) + (near_dif.y * near_dif.y));
//	float near_dist = sqrt((_near_dist * _near_dist) + (near_dif.z * near_dif.z));
//	if (near_dist >= (origin_to_near_plane * 1.001) || near_dist <= (origin_to_near_plane * 0.999))
//	{
//		//column vector
//		_w_depth_info._depth_info.row_vector = false;
//		float4x4 mMatrixTrans = transpose(mMatrix);
//		//Left clipping plane
//		left_plane_column.a = mMatrixTrans._14 + mMatrixTrans._11;
//		left_plane_column.b = mMatrixTrans._24 + mMatrixTrans._21;
//		left_plane_column.c = mMatrixTrans._34 + mMatrixTrans._31;
//		left_plane_column.d = mMatrixTrans._44 + mMatrixTrans._41;
//		mag = sqrt(left_plane_column.a * left_plane_column.a + left_plane_column.b * left_plane_column.b + left_plane_column.c * left_plane_column.c);
//		left_plane_column.a = left_plane_column.a / mag;
//		left_plane_column.b = left_plane_column.b / mag;
//		left_plane_column.c = left_plane_column.c / mag;
//		left_plane_column.d = left_plane_column.d / mag;
//		// Right clipping plane
//		right_plane_column.a = mMatrixTrans._14 - mMatrixTrans._11;
//		right_plane_column.b = mMatrixTrans._24 - mMatrixTrans._21;
//		right_plane_column.c = mMatrixTrans._34 - mMatrixTrans._31;
//		right_plane_column.d = mMatrixTrans._44 - mMatrixTrans._41;
//		mag = sqrt(right_plane_column.a * right_plane_column.a + right_plane_column.b * right_plane_column.b + right_plane_column.c * right_plane_column.c);
//		right_plane_column.a = right_plane_column.a / mag;
//		right_plane_column.b = right_plane_column.b / mag;
//		right_plane_column.c = right_plane_column.c / mag;
//		right_plane_column.d = right_plane_column.d / mag;
//		//Top clipping plane
//		top_plane_column.a = mMatrixTrans._14 - mMatrixTrans._12;
//		top_plane_column.b = mMatrixTrans._24 - mMatrixTrans._22;
//		top_plane_column.c = mMatrixTrans._34 - mMatrixTrans._32;
//		top_plane_column.d = mMatrixTrans._44 - mMatrixTrans._42;
//		mag = sqrt(top_plane_column.a * top_plane_column.a + top_plane_column.b * top_plane_column.b + top_plane_column.c * top_plane_column.c);
//		top_plane_column.a = top_plane_column.a / mag;
//		top_plane_column.b = top_plane_column.b / mag;
//		top_plane_column.c = top_plane_column.c / mag;
//		top_plane_column.d = top_plane_column.d / mag;
//		// Near clipping plane
//		near_plane_column.a = mMatrixTrans._13;
//		near_plane_column.b = mMatrixTrans._23;
//		near_plane_column.c = mMatrixTrans._33;
//		near_plane_column.d = mMatrixTrans._43;
//		mag = sqrt(near_plane_column.a * near_plane_column.a + near_plane_column.b * near_plane_column.b + near_plane_column.c * near_plane_column.c);
//		near_plane_column.a = near_plane_column.a / mag;
//		near_plane_column.b = near_plane_column.b / mag;
//		near_plane_column.c = near_plane_column.c / mag;
//		near_plane_column.d = near_plane_column.d / mag;
//		float a = left_plane_column.a;
//		float b = left_plane_column.b;
//		float c = left_plane_column.c;
//		float d = left_plane_column.d;
//		float e = right_plane_column.a;
//		float f = right_plane_column.b;
//		float g = right_plane_column.c;
//		float h = right_plane_column.d;
//		float i = top_plane_column.a;
//		float j = top_plane_column.b;
//		float k = top_plane_column.c;
//		float l = top_plane_column.d;
//		_w_depth_info._depth_info.origin.x = -((b * (h * k - g * l) + c * (f * l - h * j) + d * (g * j - f * k)) / (a * (g * j - f * k) + b * (e * k - g * i) + c * (f * i - e * j)));
//		_w_depth_info._depth_info.origin.y = -((((g * i - e * k) * _w_depth_info._depth_info.origin.x) + (g * l - h * k)) / (g * j - f * k));
//		_w_depth_info._depth_info.origin.z = -(((j * _w_depth_info._depth_info.origin.y) + (i * _w_depth_info._depth_info.origin.x) + l) / k);
//		mInverse = inverse(mMatrixTrans);
//		origin_to_near_plane = -near_plane_column.a*_w_depth_info._depth_info.origin.x - near_plane_column.b*_w_depth_info._depth_info.origin.y - near_plane_column.c*_w_depth_info._depth_info.origin.z - near_plane_column.d;
//		pos.x = mInverse[2][0] + z * mInverse[3][0];
//		pos.y = mInverse[2][1] + z * mInverse[3][1];
//		pos.z = mInverse[2][2] + z * mInverse[3][2];
//		pos.w = mInverse[2][3] + z * mInverse[3][3];
//		/*near_left_pos.x = mInverse[0][0] - mInverse[3][0];
//		near_left_pos.y = mInverse[0][1] - mInverse[3][1];
//		near_left_pos.z = mInverse[0][2] - mInverse[3][2];
//		near_left_pos.w = mInverse[0][3] - mInverse[3][3];
//		near_left_pos.xyz /= near_left_pos.w;
//		near_right_pos.x = mInverse[0][0] + mInverse[3][0];
//		near_right_pos.y = mInverse[0][1] + mInverse[3][1];
//		near_right_pos.z = mInverse[0][2] + mInverse[3][2];
//		near_right_pos.w = mInverse[0][3] + mInverse[3][3];
//		near_right_pos.xyz /= near_right_pos.w;*/
//	}
//	else {
//		_w_depth_info._depth_info.row_vector = true;
//		pos.x = mInverse[2][0] * z + mInverse[3][0];
//		pos.y = mInverse[2][1] * z + mInverse[3][1];
//		pos.z = mInverse[2][2] * z + mInverse[3][2];
//		pos.w = mInverse[2][3] * z + mInverse[3][3];
//
//		/*near_left_pos.x = -mInverse[0][0] + mInverse[3][0];
//		near_left_pos.y = -mInverse[0][1] + mInverse[3][1];
//		near_left_pos.z = -mInverse[0][2] + mInverse[3][2];
//		near_left_pos.w = -mInverse[0][3] + mInverse[3][3];
//		near_left_pos.xyz /= near_left_pos.w;
//		near_right_pos.x = mInverse[0][0] + mInverse[3][0];
//		near_right_pos.y = mInverse[0][1] + mInverse[3][1];
//		near_right_pos.z = mInverse[0][2] + mInverse[3][2];
//		near_right_pos.w = mInverse[0][3] + mInverse[3][3];
//		near_right_pos.xyz /= near_right_pos.w;*/
//	}
//	/*float3 left_right_dif;
//	left_right_dif.x = near_left_pos.x - near_right_pos.x;
//	left_right_dif.y = near_left_pos.y - near_right_pos.y;
//	left_right_dif.z = near_left_pos.z - near_right_pos.z;
//	float _left_right_dist = sqrt((left_right_dif.x * left_right_dif.x) + (left_right_dif.y * left_right_dif.y));
//	float left_right_dist = sqrt((_left_right_dist * _left_right_dist) + (left_right_dif.z * left_right_dif.z));
//	float near_width = left_right_dist;*/
//	pos.xyz /= pos.w;
//	float3 dif;
//	dif.x = _w_depth_info._depth_info.origin.x - pos.x;
//	dif.y = _w_depth_info._depth_info.origin.y - pos.y;
//	dif.z = _w_depth_info._depth_info.origin.z - pos.z;
//	float _dist = sqrt((dif.x * dif.x) + (dif.y * dif.y));
//	float dist = sqrt((_dist * _dist) + (dif.z * dif.z));
//	//_w_scale.near_width = near_width;
//	_w_depth_info.w = dist;
//	return _w_depth_info;
//};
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
}
void nearest_w(out float2 depth_info : SV_Target0)
{
	float zr, zl, z;
	depth_info.y = 1.0;
	if (!any(mMatrix))
	{
		depth_info.x = 1.#QNAN;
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

		w_near_corner_dist _w_near_corner_dist = z_to_w_near_corner_dist(z, reversed);
		depth_info.x = _w_near_corner_dist.w;

		if (isinf(depth_info.x) || depth_info.x <= 0 || depth_info.x > 1000)
		{
			depth_info.x = 1.#QNAN;
		}
		depth_info.y = _w_near_corner_dist.near_corner_dist;

		//depth_info.x = zr;
		//depth_info.y = zl;
	}
}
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
cbuffer auto_convergence_uav_cpu : register(b10)
{
	float final_separation;
	float raw_separation;
	uint depth_buffer_func_uav;
	float time;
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
	float hud_depth_max_offset_in;
	float user_popout_bias;
	float user_convergence_delta;
	float4 last_calculated_convergence;
	float new_convergence;
	float current_scale;
	float prev_time;
	float judder_time;
	bool judder;
};
RWStructuredBuffer<struct auto_convergence_uav_gpu> state : register(u1);
float auto_convergence(float new_convergence, float convergence_difference, float scale, float current_convergence)
{
	if (new_convergence < 0.0f || state[0].judder)
		return current_convergence;

	float _slow_convergence_threshold_near = scale * state[0].slow_convergence_threshold_near;
	float _slow_convergence_threshold_far = scale * state[0].slow_convergence_threshold_far;
	float _slow_convergence_rate = scale * state[0].slow_convergence_rate;

	float adjusted_convergence;
	float diff = _slow_convergence_rate * (time - state[0].prev_time);

	if (-convergence_difference > _slow_convergence_threshold_near) {
		adjusted_convergence = max(new_convergence, current_convergence - diff);
	}
	else if (convergence_difference > _slow_convergence_threshold_far) {
		adjusted_convergence = min(new_convergence, current_convergence + diff);
	}
	else {
		adjusted_convergence = new_convergence;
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
float auto_convergence(float w, float corner_dist, float current_convergence)
{
	float _scale = corner_dist / 0.115;
	state[0].current_scale = _scale;

	float _max_convergence_soft = _scale * state[0].max_convergence_soft;
	float _max_convergence_hard = _scale * state[0].max_convergence_hard;
	float _min_convergence = _scale * state[0].min_convergence;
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
	float _instant_convergence_threshold = _scale * state[0].instant_convergence_threshold;
	if (abs(convergence_difference) >= _instant_convergence_threshold) {

		float _anti_judder_threshold = _scale * state[0].anti_judder_threshold;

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
RWStructuredBuffer<struct stereoParams> stereo_buffers : register(u0);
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
	if (!any(mMatrix))
	{
		convergence = auto_convergence(state[0].new_convergence, state[0].new_convergence - stereo_buffers[3].convergence, state[0].current_scale, stereo_buffers[3].convergence);
	}else{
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

		w_near_corner_dist _w_near_corner_dist = z_to_w_near_corner_dist(z, reversed);
		if (isnan(_w_near_corner_dist.w) || isinf(_w_near_corner_dist.w) || _w_near_corner_dist.w <= 0 || _w_near_corner_dist.w > 1000)
		{
			convergence = auto_convergence(state[0].new_convergence, state[0].new_convergence - stereo_buffers[3].convergence, state[0].current_scale, stereo_buffers[3].convergence);
		}
		else {
			convergence = auto_convergence(_w_near_corner_dist.w, _w_near_corner_dist.near_corner_dist, stereo_buffers[3].convergence);
			float nearest_offset = min((final_separation * (_w_near_corner_dist.w - convergence) / _w_near_corner_dist.w), state[0].hud_depth_max_offset_in);
			stereo_buffers[0].nearest_offset = -nearest_offset;
			stereo_buffers[0].nearest_w = _w_near_corner_dist.w;

			stereo_buffers[1].nearest_offset = nearest_offset;
			stereo_buffers[1].nearest_w = _w_near_corner_dist.w;

			stereo_buffers[2].nearest_offset = -nearest_offset;
			stereo_buffers[2].nearest_w = _w_near_corner_dist.w;

			stereo_buffers[3].nearest_offset = nearest_offset;
			stereo_buffers[3].nearest_w = _w_near_corner_dist.w;
		}	
	}

	stereo_buffers[0].convergence = convergence;
	stereo_buffers[1].convergence = convergence;
	stereo_buffers[2].convergence = convergence;
	stereo_buffers[3].convergence = convergence;

	state[0].prev_time = time;
}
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

void auto_convergence_depth_blend_vs(
	out float4 pos : SV_Position0,
	out float depth : TEXCOORD0,
	uint vertex : SV_VertexID)
{
	float2 TexSize;
	//float elements;
	zbuffer.GetDimensions(TexSize.x, TexSize.y);
	float y = floor(vertex / TexSize.x);
	float x = vertex - (y * TexSize.x);
	depth = zbuffer.Load(float3(x, y, 0));
	pos = float4(0, 0, 0, 1);
};
void auto_convergence_depth_blend_ps(float4 pos : SV_Position0, float depth : TEXCOORD0, out float result : SV_Target0)
{
	result = depth;
};

RWTexture2D<float> buffer : register(u7);
groupshared float sdata_32_16[32][16];
[numthreads(32, 16, 1)]
void auto_convergence_min_32_16(uint3 groupID : SV_GroupID, uint3 groupThreadID: SV_GroupThreadID, uint3 dispatchThreadId : SV_DispatchThreadID)
{
	float result;
	float x = dispatchThreadId.x * 2;
	float y = dispatchThreadId.y * 2;
	result = buffer.Load(float3(x + 0, y + 0, 0));
	result = min(buffer.Load(float3(x + 1, y + 0, 0)), result);
	result = min(buffer.Load(float3(x + 0, y + 1, 0)), result);
	result = min(buffer.Load(float3(x + 1, y + 1, 0)), result);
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
		buffer[float2((2 * groupID.x) + groupThreadID.x, groupID.y)] = result;
	}
};
groupshared float sdata_4_2[4][2];
[numthreads(4, 2, 1)]
void auto_convergence_min_4_2(uint3 groupID : SV_GroupID, uint3 groupThreadID : SV_GroupThreadID, uint3 dispatchThreadId : SV_DispatchThreadID)
{
	float result;
	float x = dispatchThreadId.x * 2;
	float y = dispatchThreadId.y * 2;
	result = buffer.Load(float3(x + 0, y + 0, 0));
	result = min(buffer.Load(float3(x + 1, y + 0, 0)), result);
	result = min(buffer.Load(float3(x + 0, y + 1, 0)), result);
	result = min(buffer.Load(float3(x + 1, y + 1, 0)), result);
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
		buffer[float2((2 * groupID.x) + groupThreadID.x, groupID.y)] = result;
	}
};
[numthreads(32, 16, 1)]
void auto_convergence_max_32_16(uint3 groupID : SV_GroupID, uint3 groupThreadID : SV_GroupThreadID, uint3 dispatchThreadId : SV_DispatchThreadID)
{
	float result;
	float x = dispatchThreadId.x * 2;
	float y = dispatchThreadId.y * 2;
	result = buffer.Load(float3(x + 0, y + 0, 0));
	result = max(buffer.Load(float3(x + 1, y + 0, 0)), result);
	result = max(buffer.Load(float3(x + 0, y + 1, 0)), result);
	result = max(buffer.Load(float3(x + 1, y + 1, 0)), result);
	sdata_32_16[groupThreadID.x][groupThreadID.y] = result;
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
		buffer[float2((2 * groupID.x) + groupThreadID.x, groupID.y)] = result;
	}
};
[numthreads(4, 2, 1)]
void auto_convergence_max_4_2(uint3 groupID : SV_GroupID, uint3 groupThreadID : SV_GroupThreadID, uint3 dispatchThreadId : SV_DispatchThreadID)
{
	float result;
	float x = dispatchThreadId.x * 2;
	float y = dispatchThreadId.y * 2;
	result = buffer.Load(float3(x + 0, y + 0, 0));
	result = max(buffer.Load(float3(x + 1, y + 0, 0)), result);
	result = max(buffer.Load(float3(x + 0, y + 1, 0)), result);
	result = max(buffer.Load(float3(x + 1, y + 1, 0)), result);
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
		buffer[float2((2 * groupID.x) + groupThreadID.x, groupID.y)] = result;
	}
};