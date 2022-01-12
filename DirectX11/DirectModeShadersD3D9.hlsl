
sampler2D doubleWidthTex: register(s0);
void SampleLeftPS(
	float4 pos : VPOS0,
	float2 uv : TEXCOORD0,
	out float4 result : COLOR0)
{
	//result = tex2D(doubleWidthTex, float2(tpos.x / 2, tpos.y));
	result = float4 (0,0,0,1);
	result += tex2D(doubleWidthTex, float2(uv.x / 2, uv.y));
	//result = tex2D(doubleWidthTex, float2(0.5, 0.5));
	//result.w = 1;
	
	//result = float4(0.5, 0.5, 0.5, 1.0);
	//result = tex2D(doubleWidthTex, float2(uv.x / 2, uv.y));
}

void SampleRightPS(
	float4 pos : VPOS0,
	float2 uv : TEXCOORD0,
	out float4 result : COLOR0)
{
	result = float4 (0,0,0,1);
	//result += tex2D(doubleWidthTex, float2(uv.x / 2, uv.y));
	result += tex2D(doubleWidthTex, float2((uv.x / 2) + 0.5, uv.y));
	//result = tex2D(doubleWidthTex, float2(0.5, 0.5));
	//result = tex2D(doubleWidthTex, float2((tpos.x / 2) + 0.5, tpos.y));
	//result.w = 1;
	//result = float4(0.5, 0.5, 0.5, 1.0);
	//result = tex2D(doubleWidthTex, float2((uv.x / 2) + 0.5, uv.y));
}
float4 dimensions : register(c0);
void FullScreenQuadD3D9(in float2 inpos : POSITION, out float4 outpos : POSITION0, out float2 uv : TEXCOORD0)
{
	float width, height;
	width = dimensions.x;
	height = dimensions.y;
	outpos = float4(inpos.x, inpos.y, 0, 1);
	outpos.xy += float2(-1.0f / width, 1.0f / height);
	uv = inpos * float2(0.5, -0.5) + 0.5;
}
