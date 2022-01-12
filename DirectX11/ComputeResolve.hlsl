RWTexture2D<float> output : register(u7);
Texture2DMS<float> input : register(t127);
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
RWTexture2DArray<float> output_array : register(u7);
Texture2DMSArray<float> input_array : register(t127);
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