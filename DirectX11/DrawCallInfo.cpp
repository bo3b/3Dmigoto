#include "DrawCallInfo.h"
#include "HackerContext.h"
#include "HackerShader.h"
#include "HackerDevice.h"
#include "HackerBuffer.h"
DrawCallInfoDM::DrawCallInfoDM(HackerResource* pHackerBuffer) :
	other_eye(Eye::Right), stereo_inputs(false), resources_bound(false), duplicate(false), force_transform(0), dmPerDrawBufferSwitchCount(0),
eyeBufferPair(nullptr), transformShader(nullptr)
, stereo_uav_outputs(false), mono_uav_outputs(0), rasterShaderCount(0), monoEyeBufferPair(nullptr), dmPerDrawMonoBufferSwitchCount(0)
, mHackerBuffer(pHackerBuffer), forced_mono_read_write_uavs(false), mono_read_write_uavs(false)
{

}
DrawCallInfoDM::DrawCallInfoDM(Eye eye, HackerResource* pHackerBuffer)
	: other_eye(eye == Eye::Left ? Eye::Right : Eye::Left), stereo_inputs(false), resources_bound(false), duplicate(false), force_transform(0), dmPerDrawBufferSwitchCount(0)
, eyeBufferPair(nullptr), transformShader(nullptr)
, stereo_uav_outputs(false), mono_uav_outputs(0), rasterShaderCount(0), monoEyeBufferPair(nullptr), dmPerDrawMonoBufferSwitchCount(0)
, mHackerBuffer(pHackerBuffer), forced_mono_read_write_uavs(false), mono_read_write_uavs(false)

{

}

DispatchCallInfoDM::DispatchCallInfoDM(HackerResource* pHackerBuffer) :
	other_eye(Eye::Right), stereo_inputs(false), resources_bound(false), duplicate(false),
	eyeBufferPair(nullptr)
	, stereo_uav_outputs(false), mono_uav_outputs(0)
	, mHackerBuffer(pHackerBuffer)
{

}
DispatchCallInfoDM::DispatchCallInfoDM(Eye eye, HackerResource* pHackerBuffer)
	: other_eye(eye == Eye::Left ? Eye::Right : Eye::Left), stereo_inputs(false), resources_bound(false), duplicate(false)
	, eyeBufferPair(nullptr)
	, stereo_uav_outputs(false), mono_uav_outputs(0)
	, mHackerBuffer(pHackerBuffer)
{

}
