struct VSOutput
{

};
struct GSInput
{
	VSOutput vsOutput;
	//float4 passthrough : TEXCOORD31;
};
struct GSOutput
{
	VSOutput vsOutput;
	uint slice : SV_RenderTargetArrayIndex;
};
cbuffer eye_stereo_params : register(b13)
{
	float final_separation;
	uint eye;
};
//cbuffer GS_NS_CONSTANT_BUFFER : register(b12)
//{
//	uint slice_modifier;
//};

GSOutput element(GSInput input)
{
	GSOutput element;
	element.vsOutput = input.vsOutput;
	//if (element.vsOutput.pos.w != 1.0)
		//element.vsOutput.pos.x += (separation * (element.vsOutput.pos.w - convergence));
	element.slice = eye;// stereo_params.Load(int2(0, 0)).w;// eye;// passthrough.x;// *slice_modifier;
	return element;
};

//VSOutput element(GSInput input)
//{
//	VSOutput element;
//	element = input.vsOutput;
//	//if (element.pos.w != 1.0)
//		//element.pos.x += (separation * (element.pos.w - convergence));
//	return element;
//};
//
////pointlist_Slice
//[maxvertexcount(1)]
//void GS_PointList_Slice(
//	point GSInput input[1],
//	inout PointStream< GSOutput > output
//)
//{
//	output.Append(element_slice(input[0]));
//}
//
////linestrip_Slice
//[maxvertexcount(2)]
//void GS_LineStrip_Slice(
//	line GSInput input[2],
//	inout LineStream< GSOutput > output
//)
//{
//	for (uint i = 0; i < 2; i++)
//	{
//		output.Append(element_slice(input[i]));
//	}
//}
////lineadjstrip_Slice
//[maxvertexcount(4)]
//void GS_LineAdjStrip_Slice(
//	lineadj GSInput input[4],
//	inout LineStream< GSOutput > output
//)
//{
//	for (uint i = 0; i < 4; i++)
//	{
//		output.Append(element_slice(input[i]));
//	}
//}
////trianglestrip_Slice
//[maxvertexcount(3)]
//void GS_TriangleStrip_Slice(
//	triangle GSInput input[3],
//	inout TriangleStream< GSOutput > output
//)
//{
//	for (uint i = 0; i < 3; i++)
//	{
//		output.Append(element_slice(input[i]));
//	}
//}
////triangleadjstrip_Slice
//[maxvertexcount(6)]
//void GS_TriangleAdjStrip_Slice(
//	triangleadj GSInput input[6],
//	inout TriangleStream< GSOutput > output
//)
//{
//	for (uint i = 0; i < 6; i++)
//	{
//		output.Append(element_slice(input[i]));
//	}
//}
////linelist_Slice
//[maxvertexcount(2)]
//void GS_LineList_Slice(
//	line GSInput input[2],
//	inout LineStream< GSOutput > output
//)
//{
//	for (uint i = 0; i < 2; i++)
//	{
//		output.Append(element_slice(input[i]));
//	}
//	output.RestartStrip();
//}
////lineadjlist_Slice
//[maxvertexcount(4)]
//void GS_LineAdjList_Slice(
//	lineadj GSInput input[4],
//	inout LineStream< GSOutput > output
//)
//{
//	for (uint i = 0; i < 4; i++)
//	{
//		output.Append(element_slice(input[i]));
//	}
//	output.RestartStrip();
//}
////trianglelist_Slice
//[maxvertexcount(3)]
//void GS_TriangleList_Slice(
//	triangle GSInput input[3],
//	inout TriangleStream< GSOutput > output
//)
//{
//	for (uint i = 0; i < 3; i++)
//	{
//		output.Append(element_slice(input[i]));
//	}
//	output.RestartStrip();
//}
////triangleadjlist_Slice
//[maxvertexcount(6)]
//void GS_TriangleAdjList_Slice(
//	triangleadj GSInput input[6],
//	inout TriangleStream< GSOutput > output
//)
//{
//	for (uint i = 0; i < 6; i++)
//	{
//		output.Append(element_slice(input[i]));
//	}
//	output.RestartStrip();
//}

//pointlist
[maxvertexcount(1)]
void GS_PointList(
	point GSInput input[1],
	inout PointStream< GSOutput > output
)
{
	output.Append(element(input[0]));
}

//linestrip
[maxvertexcount(2)]
void GS_LineStrip(
	line GSInput input[2],
	inout LineStream< GSOutput > output
)
{
	for (uint i = 0; i < 2; i++)
	{
		output.Append(element(input[i]));
	}
}
//lineadjstrip
[maxvertexcount(4)]
void GS_LineAdjStrip(
	lineadj GSInput input[4],
	inout LineStream< GSOutput > output
)
{
	for (uint i = 0; i < 4; i++)
	{
		output.Append(element(input[i]));
	}
}
//trianglestrip
[maxvertexcount(3)]
void GS_TriangleStrip(
	triangle GSInput input[3],
	inout TriangleStream< GSOutput > output
)
{
	for (uint i = 0; i < 3; i++)
	{
		output.Append(element(input[i]));
	}
}
//triangleadjstrip
[maxvertexcount(6)]
void GS_TriangleAdjStrip(
	triangleadj GSInput input[6],
	inout TriangleStream< GSOutput > output
)
{
	for (uint i = 0; i < 6; i++)
	{
		output.Append(element(input[i]));
	}
}
//linelist
[maxvertexcount(2)]
void GS_LineList(
	line GSInput input[2],
	inout LineStream< GSOutput > output
)
{
	for (uint i = 0; i < 2; i++)
	{
		output.Append(element(input[i]));
	}
	output.RestartStrip();
}
//lineadjlist
[maxvertexcount(4)]
void GS_LineAdjList(
	lineadj GSInput input[4],
	inout LineStream< GSOutput > output
)
{
	for (uint i = 0; i < 4; i++)
	{
		output.Append(element(input[i]));
	}
	output.RestartStrip();
}
//trianglelist
[maxvertexcount(3)]
void GS_TriangleList(
	triangle GSInput input[3],
	inout TriangleStream< GSOutput > output
)
{
	for (uint i = 0; i < 3; i++)
	{
		output.Append(element(input[i]));
	}
	output.RestartStrip();
}
//triangleadjlist
[maxvertexcount(6)]
void GS_TriangleAdjList(
	triangleadj GSInput input[6],
	inout TriangleStream< GSOutput > output
)
{
	for (uint i = 0; i < 6; i++)
	{
		output.Append(element(input[i]));
	}
	output.RestartStrip();
}