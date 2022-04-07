#include "DrawCallInfo.h"
#include "HackerContext.h"
#include "HackerShader.h"
#include "HackerDevice.h"
DrawCallInfoDM::DrawCallInfoDM() :
	other_eye(Eye::Right), stereo_inputs(false), resources_bound(false), duplicate(false), force_transform(0), dmPerDrawBufferSwitchCount(0),
eyeBufferPair(nullptr), transformShader(nullptr)
, stereo_uav_outputs(false), mono_uav_outputs(0), rasterShaderCount(0), monoEyeBufferPair(nullptr), dmPerDrawMonoBufferSwitchCount(0)
{

}
DrawCallInfoDM::DrawCallInfoDM(Eye eye)
	: other_eye(eye == Eye::Left ? Eye::Right : Eye::Left), stereo_inputs(false), resources_bound(false), duplicate(false), force_transform(0), dmPerDrawBufferSwitchCount(0)
, eyeBufferPair(nullptr), transformShader(nullptr)
, stereo_uav_outputs(false), mono_uav_outputs(0), rasterShaderCount(0), monoEyeBufferPair(nullptr), dmPerDrawMonoBufferSwitchCount(0)

{

}

DispatchCallInfoDM::DispatchCallInfoDM() :
	other_eye(Eye::Right), stereo_inputs(false), resources_bound(false), duplicate(false),
	eyeBufferPair(nullptr)
	, stereo_uav_outputs(false), mono_uav_outputs(0)
{

}
DispatchCallInfoDM::DispatchCallInfoDM(Eye eye)
	: other_eye(eye == Eye::Left ? Eye::Right : Eye::Left), stereo_inputs(false), resources_bound(false), duplicate(false)
	, eyeBufferPair(nullptr)
	, stereo_uav_outputs(false), mono_uav_outputs(0)

{

}
