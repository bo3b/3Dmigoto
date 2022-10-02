Texture2DArray<float> zbuffer_array : register(t110);
void downscale_coarse(
		float4 pos : SV_Position0,
		float4 spos : TEXCOORD0,
		float2 tpos : TEXCOORD1,
		out float result : SV_Target0)
{
	float tex_width, tex_height, elements;

	// First pass just does a nearest type downscale - we don't care about
	// quality, we just need enough samples that we don't miss any major
	// object.

	zbuffer_array.GetDimensions(tex_width, tex_height, elements);

	float y = tpos.y * tex_height;
	if (tpos.x < 0.5)
	{
		float x = tpos.x * 2 * tex_width;
		result = zbuffer_array.Load(int4(x, y, 0, 0));
	}
	else {
		float x = (tpos.x - 0.5) * 2 * tex_width;
		result = zbuffer_array.Load(int4(x, y, 1, 0));
	}
}
