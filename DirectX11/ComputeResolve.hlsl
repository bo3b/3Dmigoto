RWTexture2D<float> output : register(u7);
Texture2DMS<float> input : register(t127);
RWTexture2DArray<float> output_array : register(u7);
Texture2DMSArray<float> input_array : register(t127);
RWTexture2D<float2> output2 : register(u7);
Texture2DMS<float2> input2 : register(t127);
RWTexture2DArray<float2> output_array2 : register(u7);
Texture2DMSArray<float2> input_array2 : register(t127);
RWTexture2D<float3> output3 : register(u7);
Texture2DMS<float3> input3 : register(t127);
RWTexture2DArray<float3> output_array3 : register(u7);
Texture2DMSArray<float3> input_array3 : register(t127);
RWTexture2D<float4> output4 : register(u7);
Texture2DMS<float4> input4 : register(t127);
RWTexture2DArray<float4> output_array4 : register(u7);
Texture2DMSArray<float4> input_array4 : register(t127);
[numthreads(16, 16, 1)]
void ResolveMax(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	uint2 dim;
	uint sampleCount;
	input.GetDimensions(dim.x, dim.y, sampleCount);
	float result = 0;
	for (uint i = 0; i < sampleCount; ++i)
	{
		result = max(result, input.Load(dispatchThreadId.xy, i).r);
	}
	output[dispatchThreadId.xy] = result;
}
[numthreads(16, 16, 1)]
void ResolveMin(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	uint2 dim;
	uint sampleCount;
	input.GetDimensions(dim.x, dim.y, sampleCount);
	float result = 1;
	for (uint i = 0; i < sampleCount; ++i)
	{
		result = min(result, input.Load(dispatchThreadId.xy, i).r);
	}
	output[dispatchThreadId.xy] = result;
}
[numthreads(16, 16, 1)]
void ResolveAvg(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	uint2 dim;
	uint sampleCount;
	input.GetDimensions(dim.x, dim.y, sampleCount);
	float result = 1;
	for (uint i = 0; i < sampleCount; ++i)
	{
		result += input.Load(dispatchThreadId.xy, i).r;
	}
	output[dispatchThreadId.xy] = (result / sampleCount);
}
[numthreads(16, 16, 1)]
void ResolveArrayMax(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	uint2 dim;
	uint elementCount;
	uint sampleCount;
	input_array.GetDimensions(dim.x, dim.y, elementCount, sampleCount);
	float result = 0;
	for (uint e = 0; e < elementCount; ++e)
	{
		int3 location = int3(dispatchThreadId.x, dispatchThreadId.y, e);
		for (uint i = 0; i < sampleCount; ++i)
		{
			result = max(result, input_array.Load(location, i).r);
		}
		output_array[location] = result;
	}
}
[numthreads(16, 16, 1)]
void ResolveArrayMin(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	uint2 dim;
	uint elementCount;
	uint sampleCount;
	input_array.GetDimensions(dim.x, dim.y, elementCount, sampleCount);
	float result = 1;
	for (uint e = 0; e < elementCount; ++e)
	{
		int3 location = int3(dispatchThreadId.x, dispatchThreadId.y, e);
		for (uint i = 0; i < sampleCount; ++i)
		{
			result = min(result, input_array.Load(location, i).r);
		}
		output_array[location] = result;
	}
}
[numthreads(16, 16, 1)]
void ResolveArrayAvg(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	uint2 dim;
	uint elementCount;
	uint sampleCount;
	input_array.GetDimensions(dim.x, dim.y, elementCount, sampleCount);
	float result = 1;
	for (uint e = 0; e < elementCount; ++e)
	{
		int3 location = int3(dispatchThreadId.x, dispatchThreadId.y, e);
		for (uint i = 0; i < sampleCount; ++i)
		{
			result += input_array.Load(location, i).r;
		}
		output_array[location] = (result / sampleCount);
	}
}
[numthreads(16, 16, 1)]
void ResolveAvg2(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	uint2 dim;
	uint sampleCount;
	input2.GetDimensions(dim.x, dim.y, sampleCount);
	float2 result = float2(0.0f, 0.0f);
	for (uint i = 0; i < sampleCount; ++i)
	{
		result += input2.Load(dispatchThreadId.xy, i);
	}
	output2[dispatchThreadId.xy] = (result / sampleCount);
}
[numthreads(16, 16, 1)]
void ResolveArrayAvg2(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	uint2 dim;
	uint elementCount;
	uint sampleCount;
	input_array2.GetDimensions(dim.x, dim.y, elementCount, sampleCount);
	float2 result = float2(0.0f, 0.0f);
	for (uint e = 0; e < elementCount; ++e)
	{
		int3 location = int3(dispatchThreadId.x, dispatchThreadId.y, e);
		for (uint i = 0; i < sampleCount; ++i)
		{
			result += input_array2.Load(location, i);
		}
		output_array2[location] = (result / sampleCount);
	}
}
[numthreads(16, 16, 1)]
void ResolveAvg3(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	uint2 dim;
	uint sampleCount;
	input3.GetDimensions(dim.x, dim.y, sampleCount);
	float3 result = float3(0.0f, 0.0f, 0.0f);
	for (uint i = 0; i < sampleCount; ++i)
	{
		result += input3.Load(dispatchThreadId.xy, i);
	}
	output3[dispatchThreadId.xy] = (result / sampleCount);
}
[numthreads(16, 16, 1)]
void ResolveArrayAvg3(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	uint2 dim;
	uint elementCount;
	uint sampleCount;
	input_array3.GetDimensions(dim.x, dim.y, elementCount, sampleCount);
	float3 result = float3(0.0f, 0.0f, 0.0f);
	for (uint e = 0; e < elementCount; ++e)
	{
		int3 location = int3(dispatchThreadId.x, dispatchThreadId.y, e);
		for (uint i = 0; i < sampleCount; ++i)
		{
			result += input_array3.Load(location, i);
		}
		output_array3[location] = (result / sampleCount);
	}
}
[numthreads(16, 16, 1)]
void ResolveAvg4(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	uint2 dim;
	uint sampleCount;
	input4.GetDimensions(dim.x, dim.y, sampleCount);
	float4 result = float4(0.0f, 0.0f, 0.0f, 0.0f);
	for (uint i = 0; i < sampleCount; ++i)
	{
		result += input4.Load(dispatchThreadId.xy, i);
	}
	output4[dispatchThreadId.xy] = (result / sampleCount);
}
[numthreads(16, 16, 1)]
void ResolveArrayAvg4(uint3 dispatchThreadId : SV_DispatchThreadID)
{
	uint2 dim;
	uint elementCount;
	uint sampleCount;
	input_array4.GetDimensions(dim.x, dim.y, elementCount, sampleCount);
	float4 result = float4(0.0f, 0.0f, 0.0f, 0.0f);
	for (uint e = 0; e < elementCount; ++e)
	{
		int3 location = int3(dispatchThreadId.x, dispatchThreadId.y, e);
		for (uint i = 0; i < sampleCount; ++i)
		{
			result += input_array4.Load(location, i);
		}
		output_array4[location] = (result / sampleCount);
	}
}