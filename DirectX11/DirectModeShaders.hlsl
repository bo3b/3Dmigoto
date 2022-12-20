void FullscreenQuadVS(
	out float4 pos : SV_Position0,
	out float4 spos : TEXCOORD0,
	out float2 tpos : TEXCOORD1,
	uint vertex : SV_VertexID)
{
		switch (vertex) {
			case 0:
				pos.xy = float2(-1, -1);
			break;
			case 1:
				pos.xy = float2(-1, 1);
			break;
			case 2:
				pos.xy = float2(1, -1);
			break;
			case 3:
				pos.xy = float2(1, 1);
			break;
			default:
				pos.xy = 0;
			break;
		};
		pos.zw = float2(0, 1);
		spos = pos;
		tpos = pos.xy * float2(0.5, -0.5) + 0.5;
};

Texture2D<float4> t100 : register(t100);
SamplerState s_linear_clamp_sampler
{
	Filter = MIN_MAG_MIP_LINEAR;
	AddressU = Clamp;
	AddressV = Clamp;
};
float4 Bilinear(float2 UV)
{
	return t100.Sample(s_linear_clamp_sampler, UV);
};
void SamplePS(
float4 pos : SV_Position0,
float4 spos : TEXCOORD0,
float2 tpos : TEXCOORD1,
out float4 result : SV_Target0)
{
	result = Bilinear(float2(tpos.x, tpos.y));
	//result = Bilinear(float2(tpos.x, tpos.y / 2));
};
//#ifdef VERTEX_SHADER
void ScaleVS(
	out float4 _pos : SV_Position0,
	out float2 inUV : TEXCOORD0,
	out uint InstanceId : SV_InstanceID,
	uint vertex : SV_VertexID,
	uint instance : SV_InstanceID)
{
	// Not using vertex buffers so manufacture our own coordinates.
	switch (vertex) {
	case 0:
		_pos.xy = float2(-1, -1);
		inUV.xy = float2(0, 1);
		break;
	case 1:
		_pos.xy = float2(-1, 1);
		inUV.xy = float2(0, 0);
		break;
	case 2:
		_pos.xy = float2(1, -1);
		inUV.xy = float2(1, 1);
		break;
	case 3:
		_pos.xy = float2(1, 1);
		inUV.xy = float2(1, 0);
		break;
	default:
		_pos.xy = 0;
		inUV.xy = float2(0, 0);
		break;
	};
	_pos.zw = float2(0, 1);
	InstanceId = instance;
}
//#endif /* VERTEX_SHADER */
//#ifdef PIXEL_SHADER
//Texture2D<float4> t100 : register(t100);
//SamplerState s_linear_clamp_sampler
//{
//	Filter = MIN_MAG_MIP_LINEAR;
//	AddressU = Clamp;
//	AddressV = Clamp;
//};
//float4 Bilinear(float2 UV)
//{
//	return t100.Sample(s_linear_clamp_sampler, UV);
//}
void WeightedAcc(float4 value, float weight, inout float4 accumulated, inout float accumulated_weight)
{
	accumulated += weight * value;
	accumulated_weight += weight;
}

// https://en.wikipedia.org/wiki/Lanczos_resampling
// TODO: Revisit derivation.
static const float PI = 3.1415926535897932384626433832795;
void ScalePS(float4 _pos : SV_Position0, float2 inUV : TEXCOORD0, out float4 result : SV_Target0)
{
	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;
	
	t100.GetDimensions(TexSize.x, TexSize.y);
	TexSize.x *= 2;
	//TexSize.y *= 2;
	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = inUV * TexSize;
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)* TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x  * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0*sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(Bilinear(float2(UV_2.x, UV0.y)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float2(UV_1.x, UV_1.y)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float2(UV_1.x, UV0.y)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float2(UV_1.x, UV2.y)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float2(UV0.x, UV_2.y)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float2(UV0.x, UV_1.y)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float2(UV0.x, UV0.y)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float2(UV0.x, UV2.y)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float2(UV0.x, UV3.y)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float2(UV2.x, UV_1.y)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float2(UV2.x, UV0.y)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float2(UV2.x, UV2.y)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float2(UV3.x, UV0.y)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	result = colorAccumulation /= weightAccumulation;
}
//#endif /* PIXEL_SHADER */
//Texture2D<float4> StereoParams : register(t125);
//Texture1D<float4> IniParams : register(t120);

//#define mode IniParams[0].x

//#ifdef VERTEX_SHADER

Texture2DArray<float4> t100Array : register(t100);
Texture2DArray<float4> t101Array : register(t101);
RWTexture2DArray<float4> output_array : register(u0);
RWTexture2DArray<float4> scale_output_array : register(u7);
float4 Bilinear(float3 UV)
{
	return t100Array.Sample(s_linear_clamp_sampler, UV);
};
float4 Bilinear3DV(float3 UV)
{
	if (UV.z == 0)
		return t100Array.Sample(s_linear_clamp_sampler, UV);
	else
		return t101Array.Sample(s_linear_clamp_sampler, float3(UV.x, UV.y, 0));
};
//[numthreads(16, 16, 2)]
//void ScaleCS(uint3 dispatchThreadId : SV_DispatchThreadID)
//{
//	float2 TexSize;
//	float elementCount;
//	t100Array.GetDimensions(TexSize.x, TexSize.y, elementCount);
//	float2 inUV = float2(dispatchThreadId.x / TexSize.x, dispatchThreadId.y / TexSize.y);
//
//	// Lanczos 3
//	const float a = 3.0;
//
//	float elements;
//
//	TexSize.x *= 2;
//	//TexSize.y *= 2;
//	float2 TexelSize = rcp(TexSize);
//	float2 texelLoc = inUV * TexSize;
//	float2 center = floor(texelLoc - 0.5) + 0.5;
//
//	float2 x = texelLoc - center + (a - 1.0);
//	float2 xPI = x * PI;
//
//	// Note lanczos weights are sinc(x)*sinc(x/a)
//	float2 sinXPI = sin(xPI);
//	float2 sinXPIOverA = sin(xPI / a);
//	float2 cosXPIOverA = cos(xPI / a);
//
//	float2 sinLancz = sinXPI * sinXPIOverA;
//
//	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
//	// But we're never going to use cosXPIOverA as is.
//	const float sqrtA = 1.73205080757;
//	cosXPIOverA *= sqrtA;
//	float2 sinXCosXOverA = cosXPIOverA * sinXPI;
//
//	// Find UVs
//	float2 UV_2 = (center - 2) * TexelSize;
//	float2 UV_1 = (center - 1) * TexelSize;
//	float2 UV0 = (center)* TexelSize;
//	float2 UV2 = (center + 2) * TexelSize;
//	float2 UV3 = (center + 3) * TexelSize;
//
//	// Find weights.
//	float2 xMin1 = x - 1.0;
//	float2 xMin2 = x - 2.0;
//	float2 xMin3 = x - 3.0;
//	float2 xMin4 = x - 4.0;
//	float2 xMin5 = x - 5.0;
//
//	float2 w14 = -sinLancz + sinXCosXOverA;
//	float2 w25 = -sinLancz - sinXCosXOverA;
//
//	float2 weight0 = sinLancz / (x  * x);
//	float2 weight1 = w14 / (xMin1 * xMin1);
//	float2 weight2 = w25 / (xMin2 * xMin2);
//	float2 weight3 = (2.0*sinLancz) / (xMin3 * xMin3);
//	float2 weight4 = w14 / (xMin4 * xMin4);
//	float2 weight5 = w25 / (xMin5 * xMin5);
//
//	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.
//
//	// Correct UV to account for bilinear adjustment
//	UV0 += (weight3 / weight23) * TexelSize;
//
//	float4 colorAccumulation = 0;
//	float weightAccumulation = 0;
//
//	WeightedAcc(Bilinear(float3(UV_2.x, UV0.y, dispatchThreadId.y)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(Bilinear(float3(UV_1.x, UV_1.y, dispatchThreadId.y)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(Bilinear(float3(UV_1.x, UV0.y, dispatchThreadId.y)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(Bilinear(float3(UV_1.x, UV2.y, dispatchThreadId.y)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(Bilinear(float3(UV0.x, UV_2.y, dispatchThreadId.y)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(Bilinear(float3(UV0.x, UV_1.y, dispatchThreadId.y)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(Bilinear(float3(UV0.x, UV0.y, dispatchThreadId.y)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(Bilinear(float3(UV0.x, UV2.y, dispatchThreadId.y)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(Bilinear(float3(UV0.x, UV3.y, dispatchThreadId.y)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(Bilinear(float3(UV2.x, UV_1.y, dispatchThreadId.y)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(Bilinear(float3(UV2.x, UV0.y, dispatchThreadId.y)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(Bilinear(float3(UV2.x, UV2.y, dispatchThreadId.y)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(Bilinear(float3(UV3.x, UV0.y, dispatchThreadId.y)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);
//
//	output_array[dispatchThreadId.xyz] = colorAccumulation /= weightAccumulation;
//}

void ScaleArrayPS(float4 _pos : SV_Position0, float2 inUV : TEXCOORD0, uint InstanceId : SV_InstanceID)
{
	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;
	float elements;
	t100Array.GetDimensions(TexSize.x, TexSize.y, elements);
	TexSize.x *= 2;
	//TexSize.y *= 2;
	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = inUV * TexSize;
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)* TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x  * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0*sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(Bilinear(float3(UV_2.x, UV0.y, InstanceId)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV_1.y, InstanceId)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV0.y, InstanceId)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV2.y, InstanceId)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV_2.y, InstanceId)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV_1.y, InstanceId)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV0.y, InstanceId)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV2.y, InstanceId)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV3.y, InstanceId)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV_1.y, InstanceId)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV0.y, InstanceId)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV2.y, InstanceId)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV3.x, UV0.y, InstanceId)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	//result = colorAccumulation /= weightAccumulation;
	scale_output_array[float3(_pos.x, _pos.y, InstanceId)] = colorAccumulation /= weightAccumulation;
}
Texture2DArray<float4> rendertarget : register(t100);
Texture2DMSArray<float4> rendertargetMS : register(t100);
Texture2DArray<float4> rendertargetRight : register(t101);
Texture2DMSArray<float4> rendertargetMSRight : register(t101);
RWTexture2D<float4> output : register(u7);
Texture2DArray<float4> inputArray : register(t127);
Texture2DArray<float4> inputArrayRight : register(t126);
SamplerState c_sampler : register(s15);
float4 BilinearCS(float3 UV)
{
	return inputArray.SampleLevel(c_sampler, UV, 0);
};
float4 BilinearCS3DV(float3 UV)
{
	if (UV.z == 0)
		return inputArray.SampleLevel(c_sampler, UV, 0);
	else
		return inputArrayRight.SampleLevel(c_sampler, float3(UV.x, UV.y, 0), 0);
};
[numthreads(16, 8, 2)]
void ComputeTNBScaled(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	float2 output_dim;
	output.GetDimensions(output_dim.x, output_dim.y);

	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;
	float elements;
	inputArray.GetDimensions(TexSize.x, TexSize.y, elements);
	TexSize.x *= 2;
	//TexSize.y *= 2;
	//TexSize.y /= 2;
	float eye = dispatchThreadId.z ? 1.0f : 0.0f;

	float2 pos;
	pos.x = (float)dispatchThreadId.x;
	pos.y = (float)dispatchThreadId.y + (eye * 0.5f * output_dim.y);
	//pos.y = (float)dispatchThreadId.y + ((float)dispatchThreadId.z * 0.5 * output_dim.y);
	float2 inUV;
	inUV.x = (((float)dispatchThreadId.x + 1.0f)  / output_dim.x);// *(1920.0f / 2560.0f);
	inUV.y = (((float)dispatchThreadId.y + 1.0f) / (output_dim.y / 2.0f));//  *(1080.0f / 1440.0f);

	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = inUV * TexSize;
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(BilinearCS(float3(UV_2.x, UV0.y, (float)dispatchThreadId.z)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV_1.x, UV_1.y, (float)dispatchThreadId.z)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV_1.x, UV0.y, (float)dispatchThreadId.z)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV_1.x, UV2.y, (float)dispatchThreadId.z)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV_2.y, (float)dispatchThreadId.z)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV_1.y, (float)dispatchThreadId.z)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV0.y, (float)dispatchThreadId.z)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV2.y, (float)dispatchThreadId.z)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV3.y, (float)dispatchThreadId.z)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV2.x, UV_1.y, (float)dispatchThreadId.z)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV2.x, UV0.y, (float)dispatchThreadId.z)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV2.x, UV2.y, (float)dispatchThreadId.z)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV3.x, UV0.y, (float)dispatchThreadId.z)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	output[pos] = (colorAccumulation /= weightAccumulation);
};
[numthreads(16, 8, 2)]
void ComputeTNBReversedScaled(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	float2 output_dim;
	output.GetDimensions(output_dim.x, output_dim.y);

	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;
	float elements;
	inputArray.GetDimensions(TexSize.x, TexSize.y, elements);
	TexSize.x *= 2;
	//TexSize.y *= 2;
	//TexSize.y /= 2;
	float eye = dispatchThreadId.z ? 1.0f : 0.0f;

	float2 pos;
	pos.x = (float)dispatchThreadId.x;
	pos.y = (float)dispatchThreadId.y + ((eye == 0.0f) * 0.5f * output_dim.y);
	//pos.y = (float)dispatchThreadId.y + ((float)dispatchThreadId.z * 0.5 * output_dim.y);
	float2 inUV;
	inUV.x = (((float)dispatchThreadId.x + 1.0f) / output_dim.x);// *(1920.0f / 2560.0f);
	inUV.y = (((float)dispatchThreadId.y + 1.0f) / (output_dim.y / 2.0f));//  *(1080.0f / 1440.0f);

	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = inUV * TexSize;
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(BilinearCS(float3(UV_2.x, UV0.y, (float)dispatchThreadId.z)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV_1.x, UV_1.y, (float)dispatchThreadId.z)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV_1.x, UV0.y, (float)dispatchThreadId.z)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV_1.x, UV2.y, (float)dispatchThreadId.z)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV_2.y, (float)dispatchThreadId.z)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV_1.y, (float)dispatchThreadId.z)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV0.y, (float)dispatchThreadId.z)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV2.y, (float)dispatchThreadId.z)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV3.y, (float)dispatchThreadId.z)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV2.x, UV_1.y, (float)dispatchThreadId.z)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV2.x, UV0.y, (float)dispatchThreadId.z)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV2.x, UV2.y, (float)dispatchThreadId.z)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV3.x, UV0.y, (float)dispatchThreadId.z)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	output[pos] = (colorAccumulation /= weightAccumulation);
};
[numthreads(16, 8, 2)]
void ComputeInterlacedScaled(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	float2 output_dim;
	output.GetDimensions(output_dim.x, output_dim.y);

	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;
	float elements;
	inputArray.GetDimensions(TexSize.x, TexSize.y, elements);
	TexSize.x *= 2;
	//TexSize.y *= 2;
	//TexSize.y /= 2;
	float eye = dispatchThreadId.z ? 1.0f : 0.0f;

	float2 pos;
	pos.x = (float)dispatchThreadId.x;
	pos.y = ((float)dispatchThreadId.y * 2.0f) + eye;
	//pos.y = (float)dispatchThreadId.y + ((float)dispatchThreadId.z * 0.5 * output_dim.y);
	float2 inUV;
	inUV.x = (((float)dispatchThreadId.x + 1.0f) / output_dim.x);// *(1920.0f / 2560.0f);
	inUV.y = (((float)dispatchThreadId.y + 1.0f) / (output_dim.y / 2.0f));//  *(1080.0f / 1440.0f);

	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = inUV * TexSize;
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(BilinearCS(float3(UV_2.x, UV0.y, (float)dispatchThreadId.z)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV_1.x, UV_1.y, (float)dispatchThreadId.z)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV_1.x, UV0.y, (float)dispatchThreadId.z)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV_1.x, UV2.y, (float)dispatchThreadId.z)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV_2.y, (float)dispatchThreadId.z)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV_1.y, (float)dispatchThreadId.z)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV0.y, (float)dispatchThreadId.z)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV2.y, (float)dispatchThreadId.z)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV3.y, (float)dispatchThreadId.z)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV2.x, UV_1.y, (float)dispatchThreadId.z)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV2.x, UV0.y, (float)dispatchThreadId.z)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV2.x, UV2.y, (float)dispatchThreadId.z)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV3.x, UV0.y, (float)dispatchThreadId.z)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	output[pos] = (colorAccumulation /= weightAccumulation);
};
[numthreads(16, 16, 1)]
void ComputeCheckerboardScaled(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	float2 output_dim;
	output.GetDimensions(output_dim.x, output_dim.y);

	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;
	float elements;
	inputArray.GetDimensions(TexSize.x, TexSize.y, elements);
	TexSize.x *= sqrt(2);
	TexSize.y *= sqrt(2);

	float2 pos;
	pos.x = (float)dispatchThreadId.x;
	pos.y = (float)dispatchThreadId.y;
	float eye = 0.0f;
	if (floor(pos.y - (float)floor(pos.y / 2.0f) * (float)2.0f) != floor(pos.x - (float)floor(pos.x / 2.0f) * (float)2.0f))
	{
		eye = 1.0f;
	}
	float2 inUV;
	inUV.x = (((float)dispatchThreadId.x + 1.0f) / (output_dim.x));
	inUV.y = (((float)dispatchThreadId.y + 1.0f) / (output_dim.y));

	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = inUV * TexSize;
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(BilinearCS(float3(UV_2.x, UV0.y, eye)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV_1.x, UV_1.y, eye)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV_1.x, UV0.y, eye)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV_1.x, UV2.y, eye)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV_2.y, eye)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV_1.y, eye)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV0.y, eye)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV2.y, eye)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV3.y, eye)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV2.x, UV_1.y, eye)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV2.x, UV0.y, eye)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV2.x, UV2.y, eye)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV3.x, UV0.y, eye)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	output[pos] = (colorAccumulation /= weightAccumulation);
};
[numthreads(16, 16, 1)]
void ComputeCheckerboardReversedScaled(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	float2 output_dim;
	output.GetDimensions(output_dim.x, output_dim.y);

	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;
	float elements;
	inputArray.GetDimensions(TexSize.x, TexSize.y, elements);
	TexSize.x *= sqrt(2);
	TexSize.y *= sqrt(2);

	float2 pos;
	pos.x = (float)dispatchThreadId.x;
	pos.y = (float)dispatchThreadId.y;
	float eye = 1.0f;
	if (floor(pos.y - (float)floor(pos.y / 2.0f) * (float)2.0f) != floor(pos.x - (float)floor(pos.x / 2.0f) * (float)2.0f))
	{
		eye = 0.0f;
	}
	float2 inUV;
	inUV.x = (((float)dispatchThreadId.x + 1.0f) / output_dim.x);
	inUV.y = (((float)dispatchThreadId.y + 1.0f) / output_dim.y);

	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = inUV * TexSize;
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(BilinearCS(float3(UV_2.x, UV0.y, eye)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV_1.x, UV_1.y, eye)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV_1.x, UV0.y, eye)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV_1.x, UV2.y, eye)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV_2.y, eye)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV_1.y, eye)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV0.y, eye)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV2.y, eye)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV3.y, eye)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV2.x, UV_1.y, eye)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV2.x, UV0.y, eye)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV2.x, UV2.y, eye)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV3.x, UV0.y, eye)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	output[pos] = (colorAccumulation /= weightAccumulation);
};
[numthreads(16, 16, 1)]
void ComputeCheckerboardScaled3DV(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	float2 output_dim;
	output.GetDimensions(output_dim.x, output_dim.y);

	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;
	float elements;
	inputArray.GetDimensions(TexSize.x, TexSize.y, elements);
	TexSize.x *= sqrt(2);
	TexSize.y *= sqrt(2);

	float2 pos;
	pos.x = (float)dispatchThreadId.x;
	pos.y = (float)dispatchThreadId.y;
	float eye = 0.0f;
	if (floor(pos.y - (float)floor(pos.y / 2.0f) * (float)2.0f) != floor(pos.x - (float)floor(pos.x / 2.0f) * (float)2.0f))
	{
		eye = 1.0f;
	}
	float2 inUV;
	inUV.x = (((float)dispatchThreadId.x + 1.0f) / output_dim.x);
	inUV.y = (((float)dispatchThreadId.y + 1.0f) / output_dim.y);

	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = inUV * TexSize;
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(BilinearCS3DV(float3(UV_2.x, UV0.y, eye)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV_1.y, eye)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV0.y, eye)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV2.y, eye)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV_2.y, eye)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV_1.y, eye)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV0.y, eye)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV2.y, eye)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV3.y, eye)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV_1.y, eye)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV0.y, eye)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV2.y, eye)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV3.x, UV0.y, eye)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	output[pos] = (colorAccumulation /= weightAccumulation);
};
[numthreads(16, 16, 1)]
void ComputeCheckerboardReversedScaled3DV(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	float2 output_dim;
	output.GetDimensions(output_dim.x, output_dim.y);

	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;
	float elements;
	inputArray.GetDimensions(TexSize.x, TexSize.y, elements);
	TexSize.x *= sqrt(2);
	TexSize.y *= sqrt(2);

	float2 pos;
	pos.x = (float)dispatchThreadId.x;
	pos.y = (float)dispatchThreadId.y;
	float eye = 1.0f;
	if (floor(pos.y - (float)floor(pos.y / 2.0f) * (float)2.0f) != floor(pos.x - (float)floor(pos.x / 2.0f) * (float)2.0f))
	{
		eye = 0.0f;
	}
	float2 inUV;
	inUV.x = (((float)dispatchThreadId.x + 1.0f) / output_dim.x);
	inUV.y = (((float)dispatchThreadId.y + 1.0f) / output_dim.y);

	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = inUV * TexSize;
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(BilinearCS3DV(float3(UV_2.x, UV0.y, eye)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV_1.y, eye)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV0.y, eye)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV2.y, eye)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV_2.y, eye)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV_1.y, eye)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV0.y, eye)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV2.y, eye)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV3.y, eye)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV_1.y, eye)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV0.y, eye)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV2.y, eye)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV3.x, UV0.y, eye)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	output[pos] = (colorAccumulation /= weightAccumulation);
};
[numthreads(16, 8, 2)]
void ComputeInterlacedReversedScaled(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	float2 output_dim;
	output.GetDimensions(output_dim.x, output_dim.y);

	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;
	float elements;
	inputArray.GetDimensions(TexSize.x, TexSize.y, elements);
	TexSize.x *= 2;
	//TexSize.y *= 2;
	//TexSize.y /= 2;
	float eye = dispatchThreadId.z ? 1.0f : 0.0f;

	float2 pos;
	pos.x = (float)dispatchThreadId.x;
	pos.y = ((float)dispatchThreadId.y * 2.0f) + (eye == 0.0f);
	//pos.y = (float)dispatchThreadId.y + ((float)dispatchThreadId.z * 0.5 * output_dim.y);
	float2 inUV;
	inUV.x = (((float)dispatchThreadId.x + 1.0f) / output_dim.x);// *(1920.0f / 2560.0f);
	inUV.y = (((float)dispatchThreadId.y + 1.0f) / (output_dim.y / 2.0f));//  *(1080.0f / 1440.0f);

	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = inUV * TexSize;
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(BilinearCS(float3(UV_2.x, UV0.y, (float)dispatchThreadId.z)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV_1.x, UV_1.y, (float)dispatchThreadId.z)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV_1.x, UV0.y, (float)dispatchThreadId.z)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV_1.x, UV2.y, (float)dispatchThreadId.z)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV_2.y, (float)dispatchThreadId.z)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV_1.y, (float)dispatchThreadId.z)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV0.y, (float)dispatchThreadId.z)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV2.y, (float)dispatchThreadId.z)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV3.y, (float)dispatchThreadId.z)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV2.x, UV_1.y, (float)dispatchThreadId.z)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV2.x, UV0.y, (float)dispatchThreadId.z)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV2.x, UV2.y, (float)dispatchThreadId.z)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV3.x, UV0.y, (float)dispatchThreadId.z)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	output[pos] = (colorAccumulation /= weightAccumulation);
};
[numthreads(16, 8, 2)]
void ComputeTNBScaled3DV(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	float2 output_dim;
	output.GetDimensions(output_dim.x, output_dim.y);

	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;
	float elements;
	inputArray.GetDimensions(TexSize.x, TexSize.y, elements);
	TexSize.x *= 2;
	//TexSize.y *= 2;
	//TexSize.y /= 2;
	float eye = dispatchThreadId.z ? 1.0f : 0.0f;

	float2 pos;
	pos.x = (float)dispatchThreadId.x;
	pos.y = (float)dispatchThreadId.y + (eye * 0.5f * output_dim.y);
	//pos.y = (float)dispatchThreadId.y + ((float)dispatchThreadId.z * 0.5 * output_dim.y);
	float2 inUV;
	inUV.x = (((float)dispatchThreadId.x + 1.0f) / output_dim.x);// *(1920.0f / 2560.0f);
	inUV.y = (((float)dispatchThreadId.y + 1.0f) / (output_dim.y / 2.0f));//  *(1080.0f / 1440.0f);

	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = inUV * TexSize;
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(BilinearCS3DV(float3(UV_2.x, UV0.y, (float)dispatchThreadId.z)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV_1.y, (float)dispatchThreadId.z)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV0.y, (float)dispatchThreadId.z)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV2.y, (float)dispatchThreadId.z)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV_2.y, (float)dispatchThreadId.z)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV_1.y, (float)dispatchThreadId.z)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV0.y, (float)dispatchThreadId.z)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV2.y, (float)dispatchThreadId.z)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV3.y, (float)dispatchThreadId.z)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV_1.y, (float)dispatchThreadId.z)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV0.y, (float)dispatchThreadId.z)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV2.y, (float)dispatchThreadId.z)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV3.x, UV0.y, (float)dispatchThreadId.z)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	output[pos] = (colorAccumulation /= weightAccumulation);
};
[numthreads(16, 8, 2)]
void ComputeTNBReversedScaled3DV(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	float2 output_dim;
	output.GetDimensions(output_dim.x, output_dim.y);

	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;
	float elements;
	inputArray.GetDimensions(TexSize.x, TexSize.y, elements);
	TexSize.x *= 2;
	//TexSize.y *= 2;
	//TexSize.y /= 2;
	float eye = dispatchThreadId.z ? 1.0f : 0.0f;

	float2 pos;
	pos.x = (float)dispatchThreadId.x;
	pos.y = (float)dispatchThreadId.y + ((eye == 0.0f) * 0.5f * output_dim.y);
	//pos.y = (float)dispatchThreadId.y + ((float)dispatchThreadId.z * 0.5 * output_dim.y);
	float2 inUV;
	inUV.x = (((float)dispatchThreadId.x + 1.0f) / output_dim.x);// *(1920.0f / 2560.0f);
	inUV.y = (((float)dispatchThreadId.y + 1.0f) / (output_dim.y / 2.0f));//  *(1080.0f / 1440.0f);

	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = inUV * TexSize;
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(BilinearCS3DV(float3(UV_2.x, UV0.y, (float)dispatchThreadId.z)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV_1.y, (float)dispatchThreadId.z)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV0.y, (float)dispatchThreadId.z)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV2.y, (float)dispatchThreadId.z)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV_2.y, (float)dispatchThreadId.z)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV_1.y, (float)dispatchThreadId.z)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV0.y, (float)dispatchThreadId.z)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV2.y, (float)dispatchThreadId.z)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV3.y, (float)dispatchThreadId.z)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV_1.y, (float)dispatchThreadId.z)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV0.y, (float)dispatchThreadId.z)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV2.y, (float)dispatchThreadId.z)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV3.x, UV0.y, (float)dispatchThreadId.z)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	output[pos] = (colorAccumulation /= weightAccumulation);
};
[numthreads(16, 8, 2)]
void ComputeInterlacedScaled3DV(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	float2 output_dim;
	output.GetDimensions(output_dim.x, output_dim.y);

	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;
	float elements;
	inputArray.GetDimensions(TexSize.x, TexSize.y, elements);
	TexSize.x *= 2;
	//TexSize.y *= 2;
	//TexSize.y /= 2;
	float eye = dispatchThreadId.z ? 1.0f : 0.0f;

	float2 pos;
	pos.x = (float)dispatchThreadId.x;
	pos.y = ((float)dispatchThreadId.y * 2.0f) + eye;
	//pos.y = (float)dispatchThreadId.y + ((float)dispatchThreadId.z * 0.5 * output_dim.y);
	float2 inUV;
	inUV.x = (((float)dispatchThreadId.x + 1.0f) / output_dim.x);// *(1920.0f / 2560.0f);
	inUV.y = (((float)dispatchThreadId.y + 1.0f) / (output_dim.y / 2.0f));//  *(1080.0f / 1440.0f);

	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = inUV * TexSize;
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(BilinearCS3DV(float3(UV_2.x, UV0.y, (float)dispatchThreadId.z)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV_1.y, (float)dispatchThreadId.z)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV0.y, (float)dispatchThreadId.z)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV2.y, (float)dispatchThreadId.z)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV_2.y, (float)dispatchThreadId.z)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV_1.y, (float)dispatchThreadId.z)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV0.y, (float)dispatchThreadId.z)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV2.y, (float)dispatchThreadId.z)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV3.y, (float)dispatchThreadId.z)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV_1.y, (float)dispatchThreadId.z)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV0.y, (float)dispatchThreadId.z)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV2.y, (float)dispatchThreadId.z)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV3.x, UV0.y, (float)dispatchThreadId.z)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	output[pos] = (colorAccumulation /= weightAccumulation);
};
[numthreads(16, 8, 2)]
void ComputeInterlacedReversedScaled3DV(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	float2 output_dim;
	output.GetDimensions(output_dim.x, output_dim.y);

	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;
	float elements;
	inputArray.GetDimensions(TexSize.x, TexSize.y, elements);
	TexSize.x *= 2;
	//TexSize.y *= 2;
	//TexSize.y /= 2;
	float eye = dispatchThreadId.z ? 1.0f : 0.0f;

	float2 pos;
	pos.x = (float)dispatchThreadId.x;
	pos.y = ((float)dispatchThreadId.y * 2.0f) + (eye == 0.0f);
	//pos.y = (float)dispatchThreadId.y + ((float)dispatchThreadId.z * 0.5 * output_dim.y);
	float2 inUV;
	inUV.x = (((float)dispatchThreadId.x + 1.0f) / output_dim.x);// *(1920.0f / 2560.0f);
	inUV.y = (((float)dispatchThreadId.y + 1.0f) / (output_dim.y / 2.0f));//  *(1080.0f / 1440.0f);

	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = inUV * TexSize;
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(BilinearCS3DV(float3(UV_2.x, UV0.y, (float)dispatchThreadId.z)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV_1.y, (float)dispatchThreadId.z)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV0.y, (float)dispatchThreadId.z)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV2.y, (float)dispatchThreadId.z)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV_2.y, (float)dispatchThreadId.z)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV_1.y, (float)dispatchThreadId.z)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV0.y, (float)dispatchThreadId.z)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV2.y, (float)dispatchThreadId.z)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV3.y, (float)dispatchThreadId.z)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV_1.y, (float)dispatchThreadId.z)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV0.y, (float)dispatchThreadId.z)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV2.y, (float)dispatchThreadId.z)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV3.x, UV0.y, (float)dispatchThreadId.z)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	output[pos] = (colorAccumulation /= weightAccumulation);
};
void ArrayToDoubleWidthPS(
	float4 pos : SV_Position0,
	float4 spos : TEXCOORD0,
	float2 tpos : TEXCOORD1,
	out float4 result : SV_Target0)
{
	float x = pos.x;
	float y = pos.y;

	float width, height, elements;

	rendertarget.GetDimensions(width, height, elements);

	if (x < (float)width)
	{
		result = rendertarget.Load(float4(x, y, 0, 0));
	}
	else {
		//result = float4(0.9, 0.1, 0.1, 0.9);
			
		result = rendertarget.Load(float4(x - width, y, 1, 0));
	}

	result.w = 1;

}

void ArrayToDoubleWidthMSPS(
	float4 pos : SV_Position0,
	float4 spos : TEXCOORD0,
	float2 tpos : TEXCOORD1,
	out float4 result : SV_Target0)
{
	float x = pos.x;
	float y = pos.y;

	uint width, height, elements, sample_count;
	rendertargetMS.GetDimensions(width, height, elements, sample_count);

	if (x < (float)width)
	{
		for (uint i = 0; i < sample_count; ++i)
		{
			result += rendertargetMS.Load(float3(x, y, 0), i);
		}
		result /= sample_count;
	}
	else {
		for (uint i = 0; i < sample_count; ++i)
		{
			result += rendertargetMS.Load(float3(x - width, y, 1), i);
		}
		result /= sample_count;
	}

	result.w = 1;

}
void ArrayToDoubleWidthPS3DV(
	float4 pos : SV_Position0,
	float4 spos : TEXCOORD0,
	float2 tpos : TEXCOORD1,
	out float4 result : SV_Target0)
{
	float x = pos.x;
	float y = pos.y;

	float width, height, elements;

	rendertarget.GetDimensions(width, height, elements);

	if (x < (float)width)
	{
		result = rendertarget.Load(float4(x, y, 0, 0));
	}
	else {
		result = rendertargetRight.Load(float4(x, y, 0, 0));
	}

	result.w = 1;

}

void ArrayToDoubleWidthMSPS3DV(
	float4 pos : SV_Position0,
	float4 spos : TEXCOORD0,
	float2 tpos : TEXCOORD1,
	out float4 result : SV_Target0)
{
	float x = pos.x;
	float y = pos.y;

	uint width, height, elements, sample_count;
	rendertargetMS.GetDimensions(width, height, elements, sample_count);

	if (x < (float)width)
	{
		for (uint i = 0; i < sample_count; ++i)
		{
			result += rendertargetMS.Load(float3(x, y, 0), i);
		}
		result /= sample_count;
	}
	else {
		for (uint i = 0; i < sample_count; ++i)
		{
			result += rendertargetMSRight.Load(float3(x, y, 0), i);
		}
		result /= sample_count;
	}

	result.w = 1;

}
//void WeightedAcc(float4 value, float weight, inout float4 accumulated, inout float accumulated_weight)
//{
//	accumulated += weight * value;
//	accumulated_weight += weight;
//}

// https://en.wikipedia.org/wiki/Lanczos_resampling
// TODO: Revisit derivation.
//static const float PI = 3.1415926535897932384626433832795;
void ScaleFromArrayTNBPS(float4 _pos : SV_Position0, float4 spos : TEXCOORD0,
	float2 tpos : TEXCOORD1, out float4 result : SV_Target0)
{
	float eye = tpos.y > 0.5f ? 1.0f : 0.0f;
	tpos.y = eye ? (tpos.y - 0.5f) * 2.0f : tpos.y * 2.0f;
	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;

	float elements;
	t100Array.GetDimensions(TexSize.x, TexSize.y, elements);
	TexSize.x *= 2;
	//TexSize.y *= 2;
	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = tpos * (TexSize + 1.0f);
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(Bilinear(float3(UV_2.x, UV0.y, eye)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV_1.y, eye)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV0.y, eye)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV2.y, eye)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV_2.y, eye)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV_1.y, eye)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV0.y, eye)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV2.y, eye)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV3.y, eye)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV_1.y, eye)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV0.y, eye)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV2.y, eye)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV3.x, UV0.y, eye)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	result = (colorAccumulation /= weightAccumulation);
};
void ScaleFromArrayTNBReversedPS(float4 _pos : SV_Position0, float4 spos : TEXCOORD0,
	float2 tpos : TEXCOORD1, out float4 result : SV_Target0)
{
	float eye = tpos.y < 0.5f ? 1.0f : 0.0f;
	tpos.y = eye ? tpos.y * 2.0f : (tpos.y - 0.5f) * 2.0f;
	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;

	float elements;
	t100Array.GetDimensions(TexSize.x, TexSize.y, elements);
	TexSize.x *= 2;
	//TexSize.y *= 2;
	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = tpos * (TexSize + 1.0f);
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(Bilinear(float3(UV_2.x, UV0.y, eye)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV_1.y, eye)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV0.y, eye)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV2.y, eye)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV_2.y, eye)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV_1.y, eye)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV0.y, eye)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV2.y, eye)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV3.y, eye)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV_1.y, eye)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV0.y, eye)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV2.y, eye)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV3.x, UV0.y, eye)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	result = (colorAccumulation /= weightAccumulation);
};
void ScaleFromArrayInterlacedPS(float4 _pos : SV_Position0, float4 spos : TEXCOORD0,
	float2 tpos : TEXCOORD1, out float4 result : SV_Target0)
{
	float eye = floor(_pos.y - (float)floor(_pos.y / 2.0f) * (float)2.0f);

	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;

	float elements;
	t100Array.GetDimensions(TexSize.x, TexSize.y, elements);
	TexSize.x *= 2;
	//TexSize.y *= 2;
	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = tpos * (TexSize + 1.0f);
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(Bilinear(float3(UV_2.x, UV0.y, eye)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV_1.y, eye)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV0.y, eye)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV2.y, eye)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV_2.y, eye)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV_1.y, eye)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV0.y, eye)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV2.y, eye)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV3.y, eye)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV_1.y, eye)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV0.y, eye)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV2.y, eye)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV3.x, UV0.y, eye)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	result = (colorAccumulation /= weightAccumulation);
};
void ScaleFromArrayCheckerboardPS(float4 _pos : SV_Position0, float4 spos : TEXCOORD0,
	float2 tpos : TEXCOORD1, out float4 result : SV_Target0)
{
	float eye = 0.0f;
	if (floor(_pos.y - (float)floor(_pos.y / 2.0f) * (float)2.0f) != floor(_pos.x - (float)floor(_pos.x / 2.0f) * (float)2.0f))
	{
		eye = 1.0f;
	}

	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;

	float elements;
	t100Array.GetDimensions(TexSize.x, TexSize.y, elements);
	//TexSize.x *= 2;
	//TexSize.y *= 2;
	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = tpos * (TexSize + 1.0f);
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(Bilinear(float3(UV_2.x, UV0.y, eye)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV_1.y, eye)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV0.y, eye)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV2.y, eye)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV_2.y, eye)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV_1.y, eye)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV0.y, eye)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV2.y, eye)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV3.y, eye)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV_1.y, eye)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV0.y, eye)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV2.y, eye)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV3.x, UV0.y, eye)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	result = (colorAccumulation /= weightAccumulation);
};
void ScaleFromArrayCheckerboardReversedPS(float4 _pos : SV_Position0, float4 spos : TEXCOORD0,
	float2 tpos : TEXCOORD1, out float4 result : SV_Target0)
{
	float eye = 1.0f;
	if (floor(_pos.y - (float)floor(_pos.y / 2.0f) * (float)2.0f) != floor(_pos.x - (float)floor(_pos.x / 2.0f) * (float)2.0f))
	{
		eye = 0.0f;
	}

	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;

	float elements;
	t100Array.GetDimensions(TexSize.x, TexSize.y, elements);
	//TexSize.x *= 2;
	//TexSize.y *= 2;
	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = tpos * (TexSize + 1.0f);
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(Bilinear(float3(UV_2.x, UV0.y, eye)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV_1.y, eye)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV0.y, eye)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV2.y, eye)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV_2.y, eye)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV_1.y, eye)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV0.y, eye)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV2.y, eye)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV3.y, eye)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV_1.y, eye)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV0.y, eye)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV2.y, eye)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV3.x, UV0.y, eye)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	result = (colorAccumulation /= weightAccumulation);
};
void ScaleFromArrayCheckerboardPS3DV(float4 _pos : SV_Position0, float4 spos : TEXCOORD0,
	float2 tpos : TEXCOORD1, out float4 result : SV_Target0)
{
	float eye = 0.0f;
	if (floor(_pos.y - (float)floor(_pos.y / 2.0f) * (float)2.0f) != floor(_pos.x - (float)floor(_pos.x / 2.0f) * (float)2.0f))
	{
		eye = 1.0f;
	}

	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;

	float elements;
	t100Array.GetDimensions(TexSize.x, TexSize.y, elements);
	//TexSize.x *= 2;
	//TexSize.y *= 2;
	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = tpos * (TexSize + 1.0f);
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(Bilinear3DV(float3(UV_2.x, UV0.y, eye)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV_1.y, eye)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV0.y, eye)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV2.y, eye)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV_2.y, eye)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV_1.y, eye)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV0.y, eye)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV2.y, eye)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV3.y, eye)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV2.x, UV_1.y, eye)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV2.x, UV0.y, eye)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV2.x, UV2.y, eye)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV3.x, UV0.y, eye)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	result = (colorAccumulation /= weightAccumulation);
};
void ScaleFromArrayCheckerboardReversedPS3DV(float4 _pos : SV_Position0, float4 spos : TEXCOORD0,
	float2 tpos : TEXCOORD1, out float4 result : SV_Target0)
{
	float eye = 1.0f;
	if (floor(_pos.y - (float)floor(_pos.y / 2.0f) * (float)2.0f) != floor(_pos.x - (float)floor(_pos.x / 2.0f) * (float)2.0f))
	{
		eye = 0.0f;
	}

	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;

	float elements;
	t100Array.GetDimensions(TexSize.x, TexSize.y, elements);
	//TexSize.x *= 2;
	//TexSize.y *= 2;
	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = tpos * (TexSize + 1.0f);
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(Bilinear3DV(float3(UV_2.x, UV0.y, eye)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV_1.y, eye)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV0.y, eye)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV2.y, eye)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV_2.y, eye)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV_1.y, eye)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV0.y, eye)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV2.y, eye)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV3.y, eye)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV2.x, UV_1.y, eye)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV2.x, UV0.y, eye)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV2.x, UV2.y, eye)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV3.x, UV0.y, eye)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	result = (colorAccumulation /= weightAccumulation);
};
void ScaleFromArrayInterlacedReversedPS(float4 _pos : SV_Position0, float4 spos : TEXCOORD0,
	float2 tpos : TEXCOORD1, out float4 result : SV_Target0)
{
	float eye = (floor(_pos.y - (float)floor(_pos.y / 2.0f) * (float)2.0f) == 0.0f);

	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;

	float elements;
	t100Array.GetDimensions(TexSize.x, TexSize.y, elements);
	TexSize.x *= 2;
	//TexSize.y *= 2;
	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = tpos * (TexSize + 1.0f);
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(Bilinear(float3(UV_2.x, UV0.y, eye)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV_1.y, eye)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV0.y, eye)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV2.y, eye)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV_2.y, eye)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV_1.y, eye)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV0.y, eye)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV2.y, eye)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV3.y, eye)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV_1.y, eye)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV0.y, eye)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV2.y, eye)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV3.x, UV0.y, eye)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	result = (colorAccumulation /= weightAccumulation);
};
void ScaleFromArrayTNBPS3DV(float4 _pos : SV_Position0, float4 spos : TEXCOORD0,
	float2 tpos : TEXCOORD1, out float4 result : SV_Target0)
{
	float eye = tpos.y > 0.5f ? 1.0f : 0.0f;
	tpos.y = eye ? (tpos.y - 0.5f) * 2.0f : tpos.y * 2.0f;
	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;

	float elements;
	t100Array.GetDimensions(TexSize.x, TexSize.y, elements);
	TexSize.x *= 2;
	//TexSize.y *= 2;
	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = tpos * (TexSize + 1.0f);
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(Bilinear3DV(float3(UV_2.x, UV0.y, eye)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV_1.y, eye)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV0.y, eye)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV2.y, eye)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV_2.y, eye)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV_1.y, eye)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV0.y, eye)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV2.y, eye)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV3.y, eye)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV2.x, UV_1.y, eye)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV2.x, UV0.y, eye)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV2.x, UV2.y, eye)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV3.x, UV0.y, eye)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	result = (colorAccumulation /= weightAccumulation);
};
void ScaleFromArrayTNBReversedPS3DV(float4 _pos : SV_Position0, float4 spos : TEXCOORD0,
	float2 tpos : TEXCOORD1, out float4 result : SV_Target0)
{
	float eye = tpos.y < 0.5f ? 1.0f : 0.0f;
	tpos.y = eye ? tpos.y * 2.0f : (tpos.y - 0.5f) * 2.0f;
	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;

	float elements;
	t100Array.GetDimensions(TexSize.x, TexSize.y, elements);
	TexSize.x *= 2;
	//TexSize.y *= 2;
	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = tpos * (TexSize + 1.0f);
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(Bilinear3DV(float3(UV_2.x, UV0.y, eye)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV_1.y, eye)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV0.y, eye)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV2.y, eye)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV_2.y, eye)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV_1.y, eye)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV0.y, eye)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV2.y, eye)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV3.y, eye)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV2.x, UV_1.y, eye)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV2.x, UV0.y, eye)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV2.x, UV2.y, eye)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV3.x, UV0.y, eye)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	result = (colorAccumulation /= weightAccumulation);
};
void ScaleFromArrayInterlacedPS3DV(float4 _pos : SV_Position0, float4 spos : TEXCOORD0,
	float2 tpos : TEXCOORD1, out float4 result : SV_Target0)
{
	float eye = floor(_pos.y - (float)floor(_pos.y / 2.0f) * (float)2.0f);

	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;

	float elements;
	t100Array.GetDimensions(TexSize.x, TexSize.y, elements);
	TexSize.x *= 2;
	//TexSize.y *= 2;
	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = tpos * (TexSize + 1.0f);
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(Bilinear3DV(float3(UV_2.x, UV0.y, eye)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV_1.y, eye)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV0.y, eye)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV2.y, eye)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV_2.y, eye)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV_1.y, eye)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV0.y, eye)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV2.y, eye)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV3.y, eye)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV2.x, UV_1.y, eye)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV2.x, UV0.y, eye)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV2.x, UV2.y, eye)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV3.x, UV0.y, eye)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	result = (colorAccumulation /= weightAccumulation);
};
void ScaleFromArrayInterlacedReversedPS3DV(float4 _pos : SV_Position0, float4 spos : TEXCOORD0,
	float2 tpos : TEXCOORD1, out float4 result : SV_Target0)
{
	float eye = (floor(_pos.y - (float)floor(_pos.y / 2.0f) * (float)2.0f) == 0.0f);

	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;

	float elements;
	t100Array.GetDimensions(TexSize.x, TexSize.y, elements);
	TexSize.x *= 2;
	//TexSize.y *= 2;
	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = tpos * (TexSize + 1.0f);
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(Bilinear3DV(float3(UV_2.x, UV0.y, eye)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV_1.y, eye)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV0.y, eye)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV2.y, eye)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV_2.y, eye)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV_1.y, eye)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV0.y, eye)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV2.y, eye)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV3.y, eye)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV2.x, UV_1.y, eye)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV2.x, UV0.y, eye)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV2.x, UV2.y, eye)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV3.x, UV0.y, eye)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	result = (colorAccumulation /= weightAccumulation);
};
void ScaleFromArraySBSPS(float4 _pos : SV_Position0, float4 spos : TEXCOORD0,
	float2 tpos : TEXCOORD1, out float4 result : SV_Target0)
{
	float eye = tpos.x > 0.5f ? 1.0f : 0.0f;
	tpos.x = eye ? (tpos.x - 0.5f) * 2.0f : tpos.x * 2.0f;
	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;

	float elements;
	t100Array.GetDimensions(TexSize.x, TexSize.y, elements);
	//TexSize.x *= 2;
	TexSize.y *= 2;
	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = tpos * (TexSize + 1.0f);
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(Bilinear(float3(UV_2.x, UV0.y, eye)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV_1.y, eye)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV0.y, eye)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV2.y, eye)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV_2.y, eye)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV_1.y, eye)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV0.y, eye)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV2.y, eye)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV3.y, eye)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV_1.y, eye)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV0.y, eye)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV2.y, eye)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV3.x, UV0.y, eye)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	result = (colorAccumulation /= weightAccumulation);
};
void ScaleFromArraySBSReversedPS(float4 _pos : SV_Position0, float4 spos : TEXCOORD0,
	float2 tpos : TEXCOORD1, out float4 result : SV_Target0)
{
	float eye = tpos.x < 0.5f ? 1.0f : 0.0f;
	tpos.x = eye ? tpos.x * 2.0f : (tpos.x - 0.5f) * 2.0f;

	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;

	float elements;
	t100Array.GetDimensions(TexSize.x, TexSize.y, elements);
	//TexSize.x *= 2;
	TexSize.y *= 2;
	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = tpos * (TexSize + 1.0f);
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(Bilinear(float3(UV_2.x, UV0.y, eye)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV_1.y, eye)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV0.y, eye)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV_1.x, UV2.y, eye)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV_2.y, eye)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV_1.y, eye)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV0.y, eye)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV2.y, eye)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV0.x, UV3.y, eye)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV_1.y, eye)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV0.y, eye)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV2.x, UV2.y, eye)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear(float3(UV3.x, UV0.y, eye)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	result = (colorAccumulation /= weightAccumulation);
};
void ScaleFromArraySBSPS3DV(float4 _pos : SV_Position0, float4 spos : TEXCOORD0,
	float2 tpos : TEXCOORD1, out float4 result : SV_Target0)
{
	float eye = tpos.x > 0.5f ? 1.0f : 0.0f;
	tpos.x = eye ? (tpos.x - 0.5f) * 2.0f : tpos.x * 2.0f;
	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;

	float elements;
	t100Array.GetDimensions(TexSize.x, TexSize.y, elements);
	//TexSize.x *= 2;
	TexSize.y *= 2;
	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = tpos * (TexSize + 1.0f);
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(Bilinear3DV(float3(UV_2.x, UV0.y, eye)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV_1.y, eye)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV0.y, eye)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV2.y, eye)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV_2.y, eye)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV_1.y, eye)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV0.y, eye)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV2.y, eye)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV3.y, eye)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV2.x, UV_1.y, eye)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV2.x, UV0.y, eye)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV2.x, UV2.y, eye)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV3.x, UV0.y, eye)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	result = (colorAccumulation /= weightAccumulation);
};
void ScaleFromArraySBSReversedPS3DV(float4 _pos : SV_Position0, float4 spos : TEXCOORD0,
	float2 tpos : TEXCOORD1, out float4 result : SV_Target0)
{
	float eye = tpos.x < 0.5f ? 1.0f : 0.0f;
	tpos.x = eye ? tpos.x * 2.0f : (tpos.x - 0.5f) * 2.0f;
	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;

	float elements;
	t100Array.GetDimensions(TexSize.x, TexSize.y, elements);
	//TexSize.x *= 2;
	TexSize.y *= 2;
	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = tpos * (TexSize + 1.0f);
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(Bilinear3DV(float3(UV_2.x, UV0.y, eye)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV_1.y, eye)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV0.y, eye)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV2.y, eye)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV_2.y, eye)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV_1.y, eye)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV0.y, eye)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV2.y, eye)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV0.x, UV3.y, eye)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV2.x, UV_1.y, eye)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV2.x, UV0.y, eye)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV2.x, UV2.y, eye)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(Bilinear3DV(float3(UV3.x, UV0.y, eye)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	result = (colorAccumulation /= weightAccumulation);
};
[numthreads(8, 16, 2)]
void ComputeSBSScaled(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	float2 output_dim;
	output.GetDimensions(output_dim.x, output_dim.y);

	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;
	float elements;
	inputArray.GetDimensions(TexSize.x, TexSize.y, elements);
	//TexSize.x *= 2;
	TexSize.y *= 2;
	float eye = dispatchThreadId.z ? 1.0f : 0.0f;

	float2 pos;
	pos.x = (float)dispatchThreadId.x + (eye * 0.5f * output_dim.x);
	pos.y = (float)dispatchThreadId.y;// +(eye * 0.5 * output_dim.y);
	//pos.y = (float)dispatchThreadId.y + ((float)dispatchThreadId.z * 0.5 * output_dim.y);
	float2 inUV;
	inUV.x = ((float)dispatchThreadId.x + 1.0f) / (output_dim.x / 2.0f);
	inUV.y = ((float)dispatchThreadId.y + 1.0f) / output_dim.y;

	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = inUV * TexSize;
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(BilinearCS(float3(UV_2.x, UV0.y, (float)dispatchThreadId.z)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV_1.x, UV_1.y, (float)dispatchThreadId.z)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV_1.x, UV0.y, (float)dispatchThreadId.z)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV_1.x, UV2.y, (float)dispatchThreadId.z)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV_2.y, (float)dispatchThreadId.z)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV_1.y, (float)dispatchThreadId.z)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV0.y, (float)dispatchThreadId.z)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV2.y, (float)dispatchThreadId.z)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV3.y, (float)dispatchThreadId.z)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV2.x, UV_1.y, (float)dispatchThreadId.z)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV2.x, UV0.y, (float)dispatchThreadId.z)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV2.x, UV2.y, (float)dispatchThreadId.z)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV3.x, UV0.y, (float)dispatchThreadId.z)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	output[pos] = (colorAccumulation /= weightAccumulation);
};
[numthreads(8, 16, 2)]
void ComputeSBSReversedScaled(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	float2 output_dim;
	output.GetDimensions(output_dim.x, output_dim.y);

	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;
	float elements;
	inputArray.GetDimensions(TexSize.x, TexSize.y, elements);
	//TexSize.x *= 2;
	TexSize.y *= 2;
	float eye = dispatchThreadId.z ? 1.0f : 0.0f;

	float2 pos;
	pos.x = (float)dispatchThreadId.x + ((eye == 0.0f) * 0.5f * output_dim.x);
	pos.y = (float)dispatchThreadId.y;// +(eye * 0.5 * output_dim.y);
	//pos.y = (float)dispatchThreadId.y + ((float)dispatchThreadId.z * 0.5 * output_dim.y);
	float2 inUV;
	inUV.x = ((float)dispatchThreadId.x + 1.0f) / (output_dim.x / 2.0f);
	inUV.y = ((float)dispatchThreadId.y + 1.0f) / output_dim.y;

	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = inUV * TexSize;
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(BilinearCS(float3(UV_2.x, UV0.y, (float)dispatchThreadId.z)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV_1.x, UV_1.y, (float)dispatchThreadId.z)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV_1.x, UV0.y, (float)dispatchThreadId.z)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV_1.x, UV2.y, (float)dispatchThreadId.z)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV_2.y, (float)dispatchThreadId.z)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV_1.y, (float)dispatchThreadId.z)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV0.y, (float)dispatchThreadId.z)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV2.y, (float)dispatchThreadId.z)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV0.x, UV3.y, (float)dispatchThreadId.z)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV2.x, UV_1.y, (float)dispatchThreadId.z)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV2.x, UV0.y, (float)dispatchThreadId.z)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV2.x, UV2.y, (float)dispatchThreadId.z)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS(float3(UV3.x, UV0.y, (float)dispatchThreadId.z)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	output[pos] = (colorAccumulation /= weightAccumulation);
};
[numthreads(8, 16, 2)]
void ComputeSBSScaled3DV(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	float2 output_dim;
	output.GetDimensions(output_dim.x, output_dim.y);

	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;
	float elements;
	inputArray.GetDimensions(TexSize.x, TexSize.y, elements);
	//TexSize.x *= 2;
	TexSize.y *= 2;
	float eye = dispatchThreadId.z ? 1.0f : 0.0f;

	float2 pos;
	pos.x = (float)dispatchThreadId.x + (eye * 0.5f * output_dim.x);
	pos.y = (float)dispatchThreadId.y;// +(eye * 0.5 * output_dim.y);
	//pos.y = (float)dispatchThreadId.y + ((float)dispatchThreadId.z * 0.5 * output_dim.y);
	float2 inUV;
	inUV.x = ((float)dispatchThreadId.x + 1.0f) / (output_dim.x / 2.0f);
	inUV.y = ((float)dispatchThreadId.y + 1.0f) / output_dim.y;

	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = inUV * TexSize;
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(BilinearCS3DV(float3(UV_2.x, UV0.y, (float)dispatchThreadId.z)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV_1.y, (float)dispatchThreadId.z)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV0.y, (float)dispatchThreadId.z)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV2.y, (float)dispatchThreadId.z)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV_2.y, (float)dispatchThreadId.z)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV_1.y, (float)dispatchThreadId.z)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV0.y, (float)dispatchThreadId.z)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV2.y, (float)dispatchThreadId.z)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV3.y, (float)dispatchThreadId.z)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV_1.y, (float)dispatchThreadId.z)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV0.y, (float)dispatchThreadId.z)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV2.y, (float)dispatchThreadId.z)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV3.x, UV0.y, (float)dispatchThreadId.z)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	output[pos] = (colorAccumulation /= weightAccumulation);
};
[numthreads(8, 16, 2)]
void ComputeSBSReversedScaled3DV(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	float2 output_dim;
	output.GetDimensions(output_dim.x, output_dim.y);

	// Lanczos 3
	const float a = 3.0;

	float2 TexSize;
	float elements;
	inputArray.GetDimensions(TexSize.x, TexSize.y, elements);
	//TexSize.x *= 2;
	TexSize.y *= 2;
	float eye = dispatchThreadId.z ? 1.0f : 0.0f;

	float2 pos;
	pos.x = (float)dispatchThreadId.x + ((eye == 0.0f) * 0.5f * output_dim.x);
	pos.y = (float)dispatchThreadId.y;// +(eye * 0.5 * output_dim.y);
	//pos.y = (float)dispatchThreadId.y + ((float)dispatchThreadId.z * 0.5 * output_dim.y);
	float2 inUV;
	inUV.x = ((float)dispatchThreadId.x + 1.0f) / (output_dim.x / 2.0f);
	inUV.y = ((float)dispatchThreadId.y + 1.0f) / output_dim.y;

	float2 TexelSize = rcp(TexSize);
	float2 texelLoc = inUV * TexSize;
	float2 center = floor(texelLoc - 0.5) + 0.5;

	float2 x = texelLoc - center + (a - 1.0);
	float2 xPI = x * PI;

	// Note lanczos weights are sinc(x)*sinc(x/a)
	float2 sinXPI = sin(xPI);
	float2 sinXPIOverA = sin(xPI / a);
	float2 cosXPIOverA = cos(xPI / a);

	float2 sinLancz = sinXPI * sinXPIOverA;

	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
	// But we're never going to use cosXPIOverA as is.
	const float sqrtA = 1.73205080757;
	cosXPIOverA *= sqrtA;
	float2 sinXCosXOverA = cosXPIOverA * sinXPI;

	// Find UVs
	float2 UV_2 = (center - 2) * TexelSize;
	float2 UV_1 = (center - 1) * TexelSize;
	float2 UV0 = (center)*TexelSize;
	float2 UV2 = (center + 2) * TexelSize;
	float2 UV3 = (center + 3) * TexelSize;

	// Find weights.
	float2 xMin1 = x - 1.0;
	float2 xMin2 = x - 2.0;
	float2 xMin3 = x - 3.0;
	float2 xMin4 = x - 4.0;
	float2 xMin5 = x - 5.0;

	float2 w14 = -sinLancz + sinXCosXOverA;
	float2 w25 = -sinLancz - sinXCosXOverA;

	float2 weight0 = sinLancz / (x * x);
	float2 weight1 = w14 / (xMin1 * xMin1);
	float2 weight2 = w25 / (xMin2 * xMin2);
	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
	float2 weight4 = w14 / (xMin4 * xMin4);
	float2 weight5 = w25 / (xMin5 * xMin5);

	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.

	// Correct UV to account for bilinear adjustment
	UV0 += (weight3 / weight23) * TexelSize;

	float4 colorAccumulation = 0;
	float weightAccumulation = 0;

	WeightedAcc(BilinearCS3DV(float3(UV_2.x, UV0.y, (float)dispatchThreadId.z)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV_1.y, (float)dispatchThreadId.z)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV0.y, (float)dispatchThreadId.z)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV2.y, (float)dispatchThreadId.z)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV_2.y, (float)dispatchThreadId.z)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV_1.y, (float)dispatchThreadId.z)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV0.y, (float)dispatchThreadId.z)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV2.y, (float)dispatchThreadId.z)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV3.y, (float)dispatchThreadId.z)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV_1.y, (float)dispatchThreadId.z)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV0.y, (float)dispatchThreadId.z)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV2.y, (float)dispatchThreadId.z)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
	WeightedAcc(BilinearCS3DV(float3(UV3.x, UV0.y, (float)dispatchThreadId.z)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);

	output[pos] = (colorAccumulation /= weightAccumulation);
};

//[numthreads(8, 16, 2)]
//void ScaleArrayCS(uint3 dispatchThreadId : SV_DispatchThreadID)
//{
//	float2 output_dim;
//	float elements;
//	scale_output_array.GetDimensions(output_dim.x, output_dim.y, elements);
//
//	// Lanczos 3
//	const float a = 3.0;
//
//	float2 TexSize;
//	inputArray.GetDimensions(TexSize.x, TexSize.y, elements);
//	//TexSize.x *= 2;
//	TexSize.y *= 2;
//	float eye = dispatchThreadId.z ? 1.0f : 0.0f;
//
//	float2 pos;
//	pos.x = (float)dispatchThreadId.x + ((eye == 0.0f) * 0.5f * output_dim.x);
//	pos.y = (float)dispatchThreadId.y;// +(eye * 0.5 * output_dim.y);
//	//pos.y = (float)dispatchThreadId.y + ((float)dispatchThreadId.z * 0.5 * output_dim.y);
//	float2 inUV;
//	inUV.x = ((float)dispatchThreadId.x + 1.0f) / (output_dim.x / 2.0f);
//	inUV.y = ((float)dispatchThreadId.y + 1.0f) / output_dim.y;
//
//	float2 TexelSize = rcp(TexSize);
//	float2 texelLoc = inUV * TexSize;
//	float2 center = floor(texelLoc - 0.5) + 0.5;
//
//	float2 x = texelLoc - center + (a - 1.0);
//	float2 xPI = x * PI;
//
//	// Note lanczos weights are sinc(x)*sinc(x/a)
//	float2 sinXPI = sin(xPI);
//	float2 sinXPIOverA = sin(xPI / a);
//	float2 cosXPIOverA = cos(xPI / a);
//
//	float2 sinLancz = sinXPI * sinXPIOverA;
//
//	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
//	// But we're never going to use cosXPIOverA as is.
//	const float sqrtA = 1.73205080757;
//	cosXPIOverA *= sqrtA;
//	float2 sinXCosXOverA = cosXPIOverA * sinXPI;
//
//	// Find UVs
//	float2 UV_2 = (center - 2) * TexelSize;
//	float2 UV_1 = (center - 1) * TexelSize;
//	float2 UV0 = (center)*TexelSize;
//	float2 UV2 = (center + 2) * TexelSize;
//	float2 UV3 = (center + 3) * TexelSize;
//
//	// Find weights.
//	float2 xMin1 = x - 1.0;
//	float2 xMin2 = x - 2.0;
//	float2 xMin3 = x - 3.0;
//	float2 xMin4 = x - 4.0;
//	float2 xMin5 = x - 5.0;
//
//	float2 w14 = -sinLancz + sinXCosXOverA;
//	float2 w25 = -sinLancz - sinXCosXOverA;
//
//	float2 weight0 = sinLancz / (x * x);
//	float2 weight1 = w14 / (xMin1 * xMin1);
//	float2 weight2 = w25 / (xMin2 * xMin2);
//	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
//	float2 weight4 = w14 / (xMin4 * xMin4);
//	float2 weight5 = w25 / (xMin5 * xMin5);
//
//	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.
//
//	// Correct UV to account for bilinear adjustment
//	UV0 += (weight3 / weight23) * TexelSize;
//
//	float4 colorAccumulation = 0;
//	float weightAccumulation = 0;
//
//	WeightedAcc(BilinearCS(float3(UV_2.x, UV0.y, (float)dispatchThreadId.z)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(BilinearCS(float3(UV_1.x, UV_1.y, (float)dispatchThreadId.z)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(BilinearCS(float3(UV_1.x, UV0.y, (float)dispatchThreadId.z)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(BilinearCS(float3(UV_1.x, UV2.y, (float)dispatchThreadId.z)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(BilinearCS(float3(UV0.x, UV_2.y, (float)dispatchThreadId.z)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(BilinearCS(float3(UV0.x, UV_1.y, (float)dispatchThreadId.z)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(BilinearCS(float3(UV0.x, UV0.y, (float)dispatchThreadId.z)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(BilinearCS(float3(UV0.x, UV2.y, (float)dispatchThreadId.z)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(BilinearCS(float3(UV0.x, UV3.y, (float)dispatchThreadId.z)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(BilinearCS(float3(UV2.x, UV_1.y, (float)dispatchThreadId.z)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(BilinearCS(float3(UV2.x, UV0.y, (float)dispatchThreadId.z)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(BilinearCS(float3(UV2.x, UV2.y, (float)dispatchThreadId.z)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(BilinearCS(float3(UV3.x, UV0.y, (float)dispatchThreadId.z)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);
//
//	//output[pos] = (colorAccumulation /= weightAccumulation);
//	scale_output_array[float3(pos.x, pos.y, dispatchThreadId.z)] = colorAccumulation /= weightAccumulation;
//};
//
//[numthreads(16, 16, 1)]
//void ScaleArrayCS3DV(uint3 dispatchThreadId : SV_DispatchThreadID)
//{
//	float2 output_dim;
//	float elements;
//	scale_output_array.GetDimensions(output_dim.x, output_dim.y, elements);
//
//	// Lanczos 3
//	const float a = 3.0;
//
//	float2 TexSize;
//	inputArray.GetDimensions(TexSize.x, TexSize.y, elements);
//	TexSize.x *= sqrt(2);
//	TexSize.y *= sqrt(2);
//
//	float2 pos;
//	pos.x = (float)dispatchThreadId.x;
//	pos.y = (float)dispatchThreadId.y;
//	float eye = 0.0f;
//	if (floor(pos.y - (float)floor(pos.y / 2.0f) * (float)2.0f) != floor(pos.x - (float)floor(pos.x / 2.0f) * (float)2.0f))
//	{
//		eye = 1.0f;
//	}
//	float2 inUV;
//	inUV.x = (((float)dispatchThreadId.x + 1.0f) / output_dim.x);
//	inUV.y = (((float)dispatchThreadId.y + 1.0f) / output_dim.y);
//
//	float2 TexelSize = rcp(TexSize);
//	float2 texelLoc = inUV * TexSize;
//	float2 center = floor(texelLoc - 0.5) + 0.5;
//
//	float2 x = texelLoc - center + (a - 1.0);
//	float2 xPI = x * PI;
//
//	// Note lanczos weights are sinc(x)*sinc(x/a)
//	float2 sinXPI = sin(xPI);
//	float2 sinXPIOverA = sin(xPI / a);
//	float2 cosXPIOverA = cos(xPI / a);
//
//	float2 sinLancz = sinXPI * sinXPIOverA;
//
//	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
//	// But we're never going to use cosXPIOverA as is.
//	const float sqrtA = 1.73205080757;
//	cosXPIOverA *= sqrtA;
//	float2 sinXCosXOverA = cosXPIOverA * sinXPI;
//
//	// Find UVs
//	float2 UV_2 = (center - 2) * TexelSize;
//	float2 UV_1 = (center - 1) * TexelSize;
//	float2 UV0 = (center)*TexelSize;
//	float2 UV2 = (center + 2) * TexelSize;
//	float2 UV3 = (center + 3) * TexelSize;
//
//	// Find weights.
//	float2 xMin1 = x - 1.0;
//	float2 xMin2 = x - 2.0;
//	float2 xMin3 = x - 3.0;
//	float2 xMin4 = x - 4.0;
//	float2 xMin5 = x - 5.0;
//
//	float2 w14 = -sinLancz + sinXCosXOverA;
//	float2 w25 = -sinLancz - sinXCosXOverA;
//
//	float2 weight0 = sinLancz / (x * x);
//	float2 weight1 = w14 / (xMin1 * xMin1);
//	float2 weight2 = w25 / (xMin2 * xMin2);
//	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
//	float2 weight4 = w14 / (xMin4 * xMin4);
//	float2 weight5 = w25 / (xMin5 * xMin5);
//
//	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.
//
//	// Correct UV to account for bilinear adjustment
//	UV0 += (weight3 / weight23) * TexelSize;
//
//	float4 colorAccumulation = 0;
//	float weightAccumulation = 0;
//
//	WeightedAcc(BilinearCS3DV(float3(UV_2.x, UV0.y, eye)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV_1.y, eye)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV0.y, eye)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(BilinearCS3DV(float3(UV_1.x, UV2.y, eye)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV_2.y, eye)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV_1.y, eye)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV0.y, eye)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV2.y, eye)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(BilinearCS3DV(float3(UV0.x, UV3.y, eye)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV_1.y, eye)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV0.y, eye)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(BilinearCS3DV(float3(UV2.x, UV2.y, eye)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(BilinearCS3DV(float3(UV3.x, UV0.y, eye)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);
//
//	//output[pos] = (colorAccumulation /= weightAccumulation);
//	scale_output_array[float3(pos.x, pos.y, dispatchThreadId.z)] = colorAccumulation /= weightAccumulation;
//
//};
//void ScaleArrayPS3DV(float4 _pos : SV_Position0, float2 inUV : TEXCOORD0, uint InstanceId : SV_InstanceID)
//{
//	// Lanczos 3
//	const float a = 3.0;
//
//	float2 TexSize;
//	float elements;
//	t100Array.GetDimensions(TexSize.x, TexSize.y, elements);
//	TexSize.x *= 2;
//	//TexSize.y *= 2;
//	float2 TexelSize = rcp(TexSize);
//	float2 texelLoc = inUV * TexSize;
//	float2 center = floor(texelLoc - 0.5) + 0.5;
//
//	float2 x = texelLoc - center + (a - 1.0);
//	float2 xPI = x * PI;
//
//	// Note lanczos weights are sinc(x)*sinc(x/a)
//	float2 sinXPI = sin(xPI);
//	float2 sinXPIOverA = sin(xPI / a);
//	float2 cosXPIOverA = cos(xPI / a);
//
//	float2 sinLancz = sinXPI * sinXPIOverA;
//
//	// This is really cosXPIOverA * sqrt(a) [We need this following trig derivation starting from pythogorean identities / angle additions].
//	// But we're never going to use cosXPIOverA as is.
//	const float sqrtA = 1.73205080757;
//	cosXPIOverA *= sqrtA;
//	float2 sinXCosXOverA = cosXPIOverA * sinXPI;
//
//	// Find UVs
//	float2 UV_2 = (center - 2) * TexelSize;
//	float2 UV_1 = (center - 1) * TexelSize;
//	float2 UV0 = (center)*TexelSize;
//	float2 UV2 = (center + 2) * TexelSize;
//	float2 UV3 = (center + 3) * TexelSize;
//
//	// Find weights.
//	float2 xMin1 = x - 1.0;
//	float2 xMin2 = x - 2.0;
//	float2 xMin3 = x - 3.0;
//	float2 xMin4 = x - 4.0;
//	float2 xMin5 = x - 5.0;
//
//	float2 w14 = -sinLancz + sinXCosXOverA;
//	float2 w25 = -sinLancz - sinXCosXOverA;
//
//	float2 weight0 = sinLancz / (x * x);
//	float2 weight1 = w14 / (xMin1 * xMin1);
//	float2 weight2 = w25 / (xMin2 * xMin2);
//	float2 weight3 = (2.0 * sinLancz) / (xMin3 * xMin3);
//	float2 weight4 = w14 / (xMin4 * xMin4);
//	float2 weight5 = w25 / (xMin5 * xMin5);
//
//	float2 weight23 = weight2 + weight3; // Readapt since we are leveraging bilinear.
//
//	// Correct UV to account for bilinear adjustment
//	UV0 += (weight3 / weight23) * TexelSize;
//
//	float4 colorAccumulation = 0;
//	float weightAccumulation = 0;
//
//	WeightedAcc(Bilinear3DV(float3(UV_2.x, UV0.y, InstanceId)), weight0.x * weight23.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV_1.y, InstanceId)), weight1.x * weight1.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV0.y, InstanceId)), weight1.x * weight23.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(Bilinear3DV(float3(UV_1.x, UV2.y, InstanceId)), weight1.x * weight4.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(Bilinear3DV(float3(UV0.x, UV_2.y, InstanceId)), weight23.x * weight0.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(Bilinear3DV(float3(UV0.x, UV_1.y, InstanceId)), weight23.x * weight1.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(Bilinear3DV(float3(UV0.x, UV0.y, InstanceId)), weight23.x * weight23.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(Bilinear3DV(float3(UV0.x, UV2.y, InstanceId)), weight23.x * weight4.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(Bilinear3DV(float3(UV0.x, UV3.y, InstanceId)), weight23.x * weight5.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(Bilinear3DV(float3(UV2.x, UV_1.y, InstanceId)), weight4.x * weight1.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(Bilinear3DV(float3(UV2.x, UV0.y, InstanceId)), weight4.x * weight23.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(Bilinear3DV(float3(UV2.x, UV2.y, InstanceId)), weight4.x * weight4.y, colorAccumulation, weightAccumulation);
//	WeightedAcc(Bilinear3DV(float3(UV3.x, UV0.y, InstanceId)), weight5.x * weight23.y, colorAccumulation, weightAccumulation);
//
//	//result = colorAccumulation /= weightAccumulation;
//	scale_output_array[float3(_pos.x, _pos.y, InstanceId)] = colorAccumulation /= weightAccumulation;
//};