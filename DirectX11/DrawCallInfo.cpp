#include "DrawCallInfo.h"
#include "HackerContext.h"
#include "HackerShader.h"
#include "HackerDevice.h"
#include "HackerBuffer.h"
DrawCallInfoDM::DrawCallInfoDM(HackerBuffer* pHackerBuffer) :
	other_eye(Eye::Right), stereo_inputs(false), possibly_hud(true), resources_bound(false), duplicate(false), force_transform(0), dmPerDrawBufferSwitchCount(0),
eyeBufferPair(nullptr), transformShader(nullptr)
, stereo_uav_outputs(false), mono_uav_outputs(0), rasterShaderCount(0), monoEyeBufferPair(nullptr), dmPerDrawMonoBufferSwitchCount(0)
, mHackerBuffer(pHackerBuffer), forced_mono_read_write_uavs(false), mono_read_write_uavs(false)//, hud_aspect_ratio(false), hud_render_target(false)
, copied_matrix_rel_address(nullptr)//, hud_aspect_ratio_only(false), hud_render_target_only(false)
, hud_orig_dsv(nullptr)
, hud_orig_bs(nullptr)
, hud_duplicate(false)
{

}
DrawCallInfoDM::DrawCallInfoDM(Eye eye, HackerBuffer* pHackerBuffer)
	: other_eye(eye == Eye::Left ? Eye::Right : Eye::Left), stereo_inputs(false), possibly_hud(true), resources_bound(false), duplicate(false), force_transform(0), dmPerDrawBufferSwitchCount(0)
, eyeBufferPair(nullptr), transformShader(nullptr)
, stereo_uav_outputs(false), mono_uav_outputs(0), rasterShaderCount(0), monoEyeBufferPair(nullptr), dmPerDrawMonoBufferSwitchCount(0)
, mHackerBuffer(pHackerBuffer), forced_mono_read_write_uavs(false), mono_read_write_uavs(false)//, hud_aspect_ratio(false), hud_render_target(false)//, hud_aspect_ratio_only(false), hud_render_target_only(false)
, copied_matrix_rel_address(nullptr)
, hud_orig_dsv(nullptr)
, hud_orig_bs(nullptr)
, hud_duplicate(false)
{

}

DispatchCallInfoDM::DispatchCallInfoDM(HackerBuffer* pHackerBuffer) :
	other_eye(Eye::Right), stereo_inputs(false), resources_bound(false), duplicate(false),
	eyeBufferPair(nullptr)
	, stereo_uav_outputs(false), mono_uav_outputs(0)
	, mHackerBuffer(pHackerBuffer)
{

}
DispatchCallInfoDM::DispatchCallInfoDM(Eye eye, HackerBuffer* pHackerBuffer)
	: other_eye(eye == Eye::Left ? Eye::Right : Eye::Left), stereo_inputs(false), resources_bound(false), duplicate(false)
	, eyeBufferPair(nullptr)
	, stereo_uav_outputs(false), mono_uav_outputs(0)
	, mHackerBuffer(pHackerBuffer)
{

}
