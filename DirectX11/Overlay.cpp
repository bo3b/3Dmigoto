// This Overlay class is to encapsulate all the on-screen drawing code,
// including creating and using the DirectXTK code.

#include "Overlay.h"

#include <DirectXColors.h>
//#include <StrSafe.h>
#include "SpriteBatch.h"

#include "log.h"
#include "version.h"
#include "D3D11Wrapper.h"
//#include "nvapi.h"
#include "Globals.h"
#include "profiling.h"

#include "HackerDevice.h"
#include "HackerContext.h"
#include "HackerShader.h"

#include "D3DFont.h"
//#include <gdiplus.h>
#include "FPSMonitor.h"
#include "HackerTexture2D.h"
#include "HackerDXGI.h"

#include <locale> 
#include <codecvt>
#include "OverlayIMGUITruGame.h"

#define MAX_SIMULTANEOUS_NOTICES 10

static unsigned notice_cleared_frame = 0;
bool has_notice = false;
static class Notices
{
public:
	std::vector<OverlayNotice> notices[NUM_LOG_LEVELS];
	CRITICAL_SECTION lock;

	Notices()
	{
		InitializeCriticalSectionPretty(&lock);
	}

	~Notices()
	{
		DeleteCriticalSection(&lock);
	}
} notices;
// Side note: Not really stoked with C++ string handling.  There are like 4 or
// 5 different ways to do things, all partly compatible, none a clear winner in
// terms of simplicity and clarity.  Generally speaking we'd want to use C++
// wstring and string, but there are no good output formatters.  Maybe the 
// newer iostream based pieces, but we'd still need to convert.
//
// The philosophy here and in other files, is to use whatever the API that we
// are using wants.  In this case it's a wchar_t* for DrawString, so we'll not
// do a lot of conversions and different formats, we'll just use wchar_t and its
// formatters.
//
// In particular, we also want to avoid 5 different libraries for string handling,
// Microsoft has way too many variants.  We'll use the regular C library from
// the standard c runtime, but use the _s safe versions.

using namespace DirectX::SimpleMath;

// The active shader will show where we are in each list. / 0 / 0 will mean that we are not 
// actively searching. 

static void AppendShaderText(wchar_t *fullLine, wchar_t *type, int pos, size_t size)
{
	if (size == 0)
		return;

	// The position is zero based, so we'll make it +1 for the humans.
	if (++pos == 0)
		size = 0;

	// Format: "VS:1/15"
	wchar_t append[maxstring];
	swprintf_s(append, maxstring, L"%ls:%d/%Iu ", type, pos, size);

	wcscat_s(fullLine, maxstring, append);
}
static void AppendShaderText(char* fullLine, char* type, int pos, size_t size)
{
	if (size == 0)
		return;

	// The position is zero based, so we'll make it +1 for the humans.
	if (++pos == 0)
		size = 0;

	// Format: "VS:1/15"
	char append[maxstring];
	sprintf_s(append, maxstring, "%s:%d/%Iu ", type, pos, size);

	strcat_s(fullLine, maxstring, append);
}

// We also want to show the count of active vertex, pixel, compute, geometry, domain, hull
// shaders, that are active in the frame.  Any that have a zero count will be stripped, to
// keep it from being too busy looking.

static void CreateShaderCountString(wchar_t *counts)
{
	const wchar_t *marking_mode;

	wcscpy_s(counts, maxstring, L"");
	// The order here more or less follows how important these are for
	// shaderhacking. VS and PS are the absolute most important, CS is
	// pretty important, GS and DS show up from time to time and HS is not
	// important at all since we have never needed to fix one.
	AppendShaderText(counts, L"VS", G->mSelectedVertexShaderPos, G->mVisitedVertexShaders.size());
	AppendShaderText(counts, L"PS", G->mSelectedPixelShaderPos, G->mVisitedPixelShaders.size());
	AppendShaderText(counts, L"CS", G->mSelectedComputeShaderPos, G->mVisitedComputeShaders.size());
	AppendShaderText(counts, L"GS", G->mSelectedGeometryShaderPos, G->mVisitedGeometryShaders.size());
	AppendShaderText(counts, L"DS", G->mSelectedDomainShaderPos, G->mVisitedDomainShaders.size());
	AppendShaderText(counts, L"HS", G->mSelectedHullShaderPos, G->mVisitedHullShaders.size());
	if (G->mSelectedVertexBuffer != -1)
		AppendShaderText(counts, L"VB", G->mSelectedVertexBufferPos, G->mVisitedVertexBuffers.size());
	if (G->mSelectedIndexBuffer != -1)
		AppendShaderText(counts, L"IB", G->mSelectedIndexBufferPos, G->mVisitedIndexBuffers.size());
	if (G->mSelectedRenderTarget != (ID3D11Resource *)-1)
		AppendShaderText(counts, L"RT", G->mSelectedRenderTargetPos, G->mVisitedRenderTargets.size());

	marking_mode = lookup_enum_name(MarkingModeNames, G->marking_mode);
	if (marking_mode)
		wcscat_s(counts, maxstring, marking_mode);
}
void CreateShaderCountString(char* counts)
{
	char marking_mode[maxstring];
	const wchar_t* _marking_mode;

	strcpy_s(counts, maxstring, "");
	// The order here more or less follows how important these are for
	// shaderhacking. VS and PS are the absolute most important, CS is
	// pretty important, GS and DS show up from time to time and HS is not
	// important at all since we have never needed to fix one.
	AppendShaderText(counts, "VS", G->mSelectedVertexShaderPos, G->mVisitedVertexShaders.size());
	AppendShaderText(counts, "PS", G->mSelectedPixelShaderPos, G->mVisitedPixelShaders.size());
	AppendShaderText(counts, "CS", G->mSelectedComputeShaderPos, G->mVisitedComputeShaders.size());
	AppendShaderText(counts, "GS", G->mSelectedGeometryShaderPos, G->mVisitedGeometryShaders.size());
	AppendShaderText(counts, "DS", G->mSelectedDomainShaderPos, G->mVisitedDomainShaders.size());
	AppendShaderText(counts, "HS", G->mSelectedHullShaderPos, G->mVisitedHullShaders.size());
	if (G->mSelectedVertexBuffer != -1)
		AppendShaderText(counts, "VB", G->mSelectedVertexBufferPos, G->mVisitedVertexBuffers.size());
	if (G->mSelectedIndexBuffer != -1)
		AppendShaderText(counts, "IB", G->mSelectedIndexBufferPos, G->mVisitedIndexBuffers.size());
	if (G->mSelectedRenderTarget != (ID3D11Resource*)-1)
		AppendShaderText(counts, "RT", G->mSelectedRenderTargetPos, G->mVisitedRenderTargets.size());

	_marking_mode = lookup_enum_name(MarkingModeNames, G->marking_mode);
	if (_marking_mode) {
		wcstombs(marking_mode, _marking_mode, maxstring);
		strcat_s(counts, maxstring, marking_mode);
	}
}

// Need to convert from the current selection, mSelectedVertexShader as hash, and
// find the OriginalShaderInfo that matches.  This is a linear search instead of a
// hash lookup, because we don't have the ID3D11DeviceChild*.

static bool FindInfoText(wchar_t *info, UINT64 selectedShader)
{
	for each (HackerShader *loaded in G->mReloadedShaders)
	{
		if ((loaded->mHash == selectedShader) && !loaded->infoText.empty())
		{
			// We now use wcsncat_s instead of wcscat_s here,
			// because the later will terminate us if the resulting
			// string would overflow the destination buffer (or
			// fail with EINVAL if we change the parameter
			// validation so it doesn't terminate us). wcsncat_s
			// has a _TRUNCATE option that tells it to fill up as
			// much of the buffer as possible without overflowing
			// and will still NULL terminate the resulting string,
			// which will work fine for this case since that will
			// be more than we can fit on the screen anyway.
			// wcsncat would also work, but its count field is
			// silly (maxstring-strlen(info)-1) and VS complains.
			//
			// Skip past first two characters, which will always be //
			wcsncat_s(info, maxstring, loaded->infoText.c_str() + 2, _TRUNCATE);
			return true;
		}
	}
	return false;
}
static bool FindInfoText(char* info, UINT64 selectedShader)
{
	for each (HackerShader * loaded in G->mReloadedShaders)
	{
		if ((loaded->mHash == selectedShader) && !loaded->infoText.empty())
		{
			// We now use wcsncat_s instead of wcscat_s here,
			// because the later will terminate us if the resulting
			// string would overflow the destination buffer (or
			// fail with EINVAL if we change the parameter
			// validation so it doesn't terminate us). wcsncat_s
			// has a _TRUNCATE option that tells it to fill up as
			// much of the buffer as possible without overflowing
			// and will still NULL terminate the resulting string,
			// which will work fine for this case since that will
			// be more than we can fit on the screen anyway.
			// wcsncat would also work, but its count field is
			// silly (maxstring-strlen(info)-1) and VS complains.
			//
			// Skip past first two characters, which will always be //
			using convert_type = std::codecvt_utf8<wchar_t>;
			std::wstring_convert<convert_type, wchar_t> converter;
			std::string converted_str = converter.to_bytes(loaded->infoText);
			strncat_s(info, maxstring, converted_str.c_str() + 2, _TRUNCATE);
			return true;
		}
	}
	return false;
}
// Create a string for display on the bottom edge of the screen, that contains the current
// stereo info of separation and convergence. 
// Desired format: "Sep:85  Conv:4.5"
static void _CreateStereoInfoString(wchar_t* info)
{
	// Rather than draw graphic bars, this will just be numeric.  Because
	// convergence is essentially an arbitrary number.

	float separation, convergence;
	bool stereo;

	stereo = G->dm_stereo_enabled;
	separation = G->dm_actual_separation;
	convergence = G->dm_actual_convergence;

	if (stereo) {
		if (G->dm_auto_convergence > 0)
			swprintf_s(info, maxstring, L"Sep:%.0f  Conv:%.2f  Pop:%.3f", separation, convergence, G->dm_actual_popout_bias);
		else
			swprintf_s(info, maxstring, L"Sep:%.0f  Conv:%.2f", separation, convergence);
	}
	else
		swprintf_s(info, maxstring, L"Stereo disabled");
}
static void _CreateStereoInfoString(char* info)
{
	// Rather than draw graphic bars, this will just be numeric.  Because
	// convergence is essentially an arbitrary number.

	float separation, convergence;
	bool stereo;

	stereo = G->dm_stereo_enabled;
	separation = G->dm_actual_separation;
	convergence = G->dm_actual_convergence;

	if (stereo) {
		if (G->dm_auto_convergence > 0)
			sprintf_s(info, maxstring, "Sep:%.0f  Conv:%.2f  Pop:%.3f", separation, convergence, G->dm_actual_popout_bias);
		else
			sprintf_s(info, maxstring, "Sep:%.0f  Conv:%.2f", separation, convergence);
	}
	else
		sprintf_s(info, maxstring, "Stereo disabled");
}
static void _CreateStereoInfoString(StereoHandle stereoHandle, wchar_t *info)
{
	// Rather than draw graphic bars, this will just be numeric.  Because
	// convergence is essentially an arbitrary number.

	float separation, convergence;
	NvU8 stereo;
	//if (G->gForceStereo != 2)
//	{
		stereo = !!stereoHandle;
		if (stereo)
		{
			NvAPIOverride();
			Profiling::NvAPI_Stereo_IsEnabled(&stereo);
			if (stereo)
			{
				NvAPIOverride();
				Profiling::NvAPI_Stereo_IsActivated(stereoHandle, &stereo);
				if (stereo)
				{
					Profiling::NvAPI_Stereo_GetSeparation(stereoHandle, &separation);
					Profiling::NvAPI_Stereo_GetConvergence(stereoHandle, &convergence);
				}
			}
		}
	//}
	//else {
//		stereo = G->dm_stereo_enabled;
//		separation = G->dm_separation;
//		convergence = G->dm_convergence;
//	}
	if (stereo)
		swprintf_s(info, maxstring, L"Sep:%.0f  Conv:%.2f", separation, convergence);
	else
		swprintf_s(info, maxstring, L"Stereo disabled");
}

BaseOverlay::BaseOverlay(HackerDevice * pDevice, HackerContext* pContext, ID3D11Device1 *pOrigDevice, ID3D11DeviceContext1* pOrigContext, IDXGISwapChain1* pSwapChain) //: state(_state(pContext->UAVSlotCount))
	: coord_x_offset(0.0f)
{
	LogInfo("Overlay::Overlay created for %p\n", pSwapChain);
	LogInfo("  on HackerDevice: %p, HackerContext: %p\n", pDevice, pContext);

	// Drawing environment for this swap chain. This is the game environment.
	// These should specifically avoid Hacker* objects, to avoid object
	// callbacks or other problems. We just want to draw here, nothing tricky.
	// The only exception being that we need the HackerDevice in order to
	// draw the current stereoparams.
	mHackerDevice = pDevice;
	mHackerContext = pContext;
	mOrigSwapChain = pSwapChain;
	mOrigDevice = pOrigDevice;
	mOrigContext = pOrigContext;
}
BaseOverlay::~BaseOverlay()
{
	LogInfo("Overlay::~Overlay deleted for SwapChain %p\n", mOrigSwapChain);
	// We Release the same interface we called AddRef on, and we use the
	// Hacker interfaces to make sure that our cleanup code is run if this
	// is the last reference.
	//mHackerContext->Release();
	if (G->gForceStereo != 2)
		mHackerDevice->Release();
}
template<class O>
void Overlay::DrawOverlay(void)
{
	Profiling::State profiling_state;
	HRESULT hr;

	if (!(*G->show_stereo_params->get_pval()) && !G->show_fps_monitor && G->hunting != HUNTING_MODE_ENABLED && !has_notice && Profiling::mode == Profiling::Mode::NONE)
		return;

	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::start(&profiling_state);

	// Since some games did not like having us change their drawing state from
	// SpriteBatch, we now save and restore all state information for the GPU
	// around our drawing.  
	reinterpret_cast<O*>(this)->SaveState();
	{
		hr = reinterpret_cast<O*>(this)->InitDrawState();
		if (FAILED(hr))
			goto fail_restore;

		reinterpret_cast<O*>(this)->_DrawOverlay();
		//DirectMode();
	}
fail_restore:
	reinterpret_cast<O*>(this)->RestoreState();

	reinterpret_cast<O*>(this)->PostDrawOverlay();

	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::end(&profiling_state, &Profiling::overlay_overhead);
}
template<class Overlay>
void OverlayIMGUI::DrawOverlay(void)
{
	Profiling::State profiling_state;
	HRESULT hr;

	if (!(*G->show_stereo_params->get_pval()) && !G->show_osd_change_indicator && !G->show_fps_monitor && G->hunting != HUNTING_MODE_ENABLED && !has_notice && Profiling::mode == Profiling::Mode::NONE)
		return;

	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::start(&profiling_state);

	{
		hr = reinterpret_cast<Overlay*>(this)->InitDrawState();
		if (FAILED(hr))
			goto fail_restore;

		ImguiInit(mOrigDevice, mOrigContext);
		if (!mFont || (scale != mOutputDimensions.y / 2160.0f)) {
			scale = mOutputDimensions.y / 2160.0f;
			reinterpret_cast<Overlay*>(this)->CreateDeviceObjects();
			ImGui_ImplDX11_InvalidateDeviceObjects();
			ImGui_ImplDX11_CreateDeviceObjects();
		}

		reinterpret_cast<Overlay*>(this)->_DrawOverlay();
		//DirectMode();
	}
fail_restore:
	reinterpret_cast<Overlay*>(this)->PostDrawOverlay();

	if (Profiling::mode == Profiling::Mode::SUMMARY)
		Profiling::end(&profiling_state, &Profiling::overlay_overhead);
}
bool BaseOverlay::osd(char * type, UINT64 selectedShader, float * y, bool shader, wchar_t * osdString)
{
	if (shader) {
		if (selectedShader == -1)
			return false;

		if (G->verbose_overlay)
			swprintf_s(osdString, maxstring, L"%S %016llx:", type, selectedShader);
		else
			swprintf_s(osdString, maxstring, L"%S:", type);

		if (!FindInfoText(osdString, selectedShader) && !G->verbose_overlay)
			return false;
	}
	else {
		if (selectedShader == 0xffffffff || !G->verbose_overlay)
			return false;

		swprintf_s(osdString, maxstring, L"%S %08llx", type, selectedShader);
	}
	return true;
}
template<class Overlay>
void BaseOverlay::DrawShaderInfoLines(float *y)
{
	// Order is the same as the pipeline... Not quite the same as the count
	// summary line, which is sorted by "the order in which we added them"
	// (which to be fair, is pretty much their order of importance for our
	// purposes). Since these only show up while hunting, it is better to
	// have them reflect the actual order that they are run in. The summary
	// line can stay in order of importance since it is always shown.
	reinterpret_cast<Overlay*>(this)->DrawShaderInfoLine("VB", G->mSelectedVertexBuffer, y, false);
	reinterpret_cast<Overlay*>(this)->DrawShaderInfoLine("IB", G->mSelectedIndexBuffer, y, false);
	reinterpret_cast<Overlay*>(this)->DrawShaderInfoLine("VS", G->mSelectedVertexShader, y, true);
	reinterpret_cast<Overlay*>(this)->DrawShaderInfoLine("HS", G->mSelectedHullShader, y, true);
	reinterpret_cast<Overlay*>(this)->DrawShaderInfoLine("DS", G->mSelectedDomainShader, y, true);
	reinterpret_cast<Overlay*>(this)->DrawShaderInfoLine("GS", G->mSelectedGeometryShader, y, true);
	reinterpret_cast<Overlay*>(this)->DrawShaderInfoLine("PS", G->mSelectedPixelShader, y, true);
	reinterpret_cast<Overlay*>(this)->DrawShaderInfoLine("CS", G->mSelectedComputeShader, y, true);
	// FIXME? This one is stored as a handle, not a hash:
	if (G->mSelectedRenderTarget != (ID3D11Resource *)-1)
		reinterpret_cast<Overlay*>(this)->DrawShaderInfoLine("RT", GetOrigResourceHash(G->mSelectedRenderTarget), y, false);
}
template<class Overlay, class Vector2>
void BaseOverlay::DrawNotices(float *y)
{
	std::vector<OverlayNotice>::iterator notice;
	DWORD time = GetTickCount();
	Vector2 textPosition;
	//Vector2 strSize;
	int level, displayed = 0;

	EnterCriticalSectionPretty(&notices.lock);

	has_notice = false;
	for (level = 0; level < NUM_LOG_LEVELS; level++) {
		if (log_levels[level].hide_in_release && G->hunting == HUNTING_MODE_DISABLED)
			continue;

		for (notice = notices.notices[level].begin(); notice != notices.notices[level].end() && displayed < MAX_SIMULTANEOUS_NOTICES; ) {
			if (!notice->timestamp) {
				// Set the timestamp on the first present call
				// that we display the message after it was
				// issued. Means messages won't be missed if
				// they exceed the maximum we can display
				// simultaneously, and helps combat messages
				// disappearing too quickly if there have been
				// no present calls for a while after they were
				// issued.
				notice->timestamp = time;
			}
			else if ((time - notice->timestamp) > log_levels[level].duration) {
				notice = notices.notices[level].erase(notice);
				continue;
			}

			reinterpret_cast<Overlay*>(this)->DrawNotice(notice._Ptr, level, y);

			has_notice = true;
			notice++;
			displayed++;
		}
	}

	LeaveCriticalSection(&notices.lock);
}
void BaseOverlay::DrawProfiling(float * y)
{
	Profiling::update_txt();
}

void BaseOverlay::DrawFPS(float * y)
{
	updateFPS();
}

void BaseOverlay::PostDrawOverlay()
{
}

// -----------------------------------------------------------------------------

#ifdef NTDDI_WIN10
#include <d3d11on12.h>
#include <dxgi1_4.h>
static ID3D11Texture2D* get_11on12_backbuffer(HackerDevice *pHackerDevice, IDXGISwapChain *mOrigSwapChain)
{
	ID3D12Resource *d3d12_bb = NULL;
	ID3D11Texture2D *d3d11_bb = NULL;
	ID3D11On12Device *d3d11on12_dev = NULL;
	IDXGISwapChain3 *swap_chain_3 = NULL;
	D3D11_RESOURCE_FLAGS flags = { D3D11_BIND_RENDER_TARGET };
	UINT bb_idx;
	HRESULT hr;

	if (FAILED(pHackerDevice->GetPassThroughOrigDevice1()->QueryInterface(IID_ID3D11On12Device, (void**)&d3d11on12_dev)))
		return NULL;
	LogDebug("  ID3D11On12Device: %p\n", d3d11on12_dev);

	// In D3D12 we need to make sure we are writing to the correct back
	// buffer for the current frame, and failing to do this will lead to a
	// DXGI_ERROR_ACCESS_DENIED. This differs from DX11 where index 0
	// always points to the current back buffer. We need the SwapChain3
	// interface to determine which back buffer is currently active:
	if (FAILED(mOrigSwapChain->QueryInterface(IID_IDXGISwapChain3, (void**)&swap_chain_3)))
		goto out;
	bb_idx = swap_chain_3->GetCurrentBackBufferIndex();
	LogDebug("  Current Back Buffer Index: %i\n", bb_idx);

	if (FAILED(mOrigSwapChain->GetBuffer(bb_idx, IID_ID3D12Resource, (void**)&d3d12_bb)))
		goto out;
	LogDebug("  ID3D12Resource: %p\n", d3d12_bb);

	// At the moment I'm creating a wrapped resource every frame, though
	// the 11on12 sample code does this once for every back buffer index
	// and uses AcquireWrappedResources() instead each frame. The sample
	// code also doesn't cope with resizing swap chains on alt+enter, so
	// I'm not at all confident that following it to the letter would work.
	// We know holding a reference to a back buffer will prevent alt+enter
	// from working - maybe Acquire gets around that, but I don't trust it.
	//
	// I'm specifying RT -> PRESENT state transitions here, which follows
	// the 11to12 sample code, but I don't think this is strictly correct -
	// surely the game should have already transitioned the back buffer to
	// the PRESENT state before calling Present(), in which case shouldn't
	// our in state be PRESENT, not RT? However, while both cases seem to
	// work just fine, in Fifa 2018 the debug layer seems to indicate both
	// are wrong - RT->PRESENT says the barrier doesn't match the current
	// resource state of RT, and PRESENT->PRESENT says it doesn't match the
	// previous barrier transitioning it to RT.
	//
	// ... I don't even ...
	//
	// ... What? ...
	//
	// ... That doesn't make sense!!! Maybe they have a game bug and left
	// it as RT by mistake, but that still doesn't make sense!!! I'm either
	// misinterpreting one of the debug messages or I'm missing something.
	//
	// AFAICT there's no way to query the current "state" to answer this
	// correctly, because despite the name there is actually no "state"
	// anywhere outside of the debug layer. D3D11 tracked this stuff and
	// automatically submitted the correct memory barrier type to the GPU,
	// but DX12 saves some CPU cycles and doesn't track anything, leaving
	// it up to the application to know which barrier to use, and the
	// "state transition" is really just a way to assist an inexperienced
	// developer in choosing the right one (that's actually kind of clever
	// - memory barriers are really easy to mess up and not realise) - so,
	// this isn't a state transition at all, it's a memory barrier.
	//
	// Okay, so it's a memory barrier - knowing that, what would be the
	// safest thing to do? Well, if the game already transitioned to
	// PRESENT, then they already did a memory barrier of their own, and so
	// long as we do another after we finish writing to the back buffer it
	// should be fine, and shouldn't matter if we start writing to it now
	// without another barrier to transition it back to RT. If the game
	// didn't transition it to PRESENT, and the last barrier they did left
	// it as RT, then (they have a bug) it won't matter if we start writing
	// to it immediately as is, but we should still do a memory barrier
	// once we are finished. Ok, either way I don't think it actually
	// matters unless they have done something very weird and we need a
	// different barrier altogether, or I haven't considered some subtlty -
	// let's go with RT->PRESENT for now and see how it goes in practice:
	hr = d3d11on12_dev->CreateWrappedResource(d3d12_bb, &flags,
		D3D12_RESOURCE_STATE_RENDER_TARGET, /* in "state" */
		D3D12_RESOURCE_STATE_PRESENT, /* out "state" */
		IID_ID3D11Texture2D, (void**)&d3d11_bb);
	LogDebug("  ID3D11Texture2D: %p, result: 0x%x\n", d3d11_bb, hr);
	//if (!FAILED(hr))
		//pHackerDevice->migotoResourceCount++;

out:
	if (d3d12_bb)
		d3d12_bb->Release();
	if (swap_chain_3)
		swap_chain_3->Release();
	if (d3d11on12_dev)
		d3d11on12_dev->Release();

	return d3d11_bb;
}

static void flush_d3d11on12(ID3D11Device *mOrigDevice, ID3D11DeviceContext *mOrigContext)
{
	ID3D11On12Device *d3d11on12_dev = NULL;

	if (FAILED(mOrigDevice->QueryInterface(IID_ID3D11On12Device, (void**)&d3d11on12_dev)))
		return;

	// We need to tell 11on12 to release the resources it is wrapping,
	// otherwise it will still hold a reference to the back buffer which
	// will prevent alt+enter from working. This should also transition the
	// D3D12 resource state from RENDER_TARGET to PRESENT. We haven't
	// bothered keeping our own reference to the back buffer, so just have
	// it release all of them - that should be fine unless the game or
	// another overlay is also using 11on12 and for some reason did not
	// release a resource and isn't expecting to have to re-acquire it:
	d3d11on12_dev->ReleaseWrappedResources(NULL, 0);
	d3d11on12_dev->Release();

	// D3D11 Immediate context must be flushed before any further D3D12
	// work can be performed. This should be done as late as possible to
	// ensure no commands are queued up, and in particular needs to be done
	// after we have released any references to the back buffer, including
	// unbinding it from the pipeline, and after ReleaseWrappedResources(),
	// since all the releases can be delayed:
	mOrigContext->Flush();
}

#else

static ID3D11Texture2D* get_11on12_backbuffer(ID3D11Device *mOrigDevice, IDXGISwapChain *mOrigSwapChain)
{
	return NULL;
}

static void flush_d3d11on12(ID3D11Device *mOrigDevice, ID3D11DeviceContext *mOrigContext)
{
}

#endif
Overlay::Overlay(HackerDevice *pDevice, HackerContext *pContext, IDXGISwapChain1 *pSwapChain)
	: Overlay(pDevice, pContext, pDevice->GetPassThroughOrigDevice1(), pContext->GetActualPassThroughOrigContext1(), pSwapChain)
{
	mHackerDevice->AddRef();
	mHackerContext->AddRef();
}

HRESULT Overlay::InitDrawState()
{
	HRESULT hr;
	D3D11_TEXTURE2D_DESC description;
		ID3D11Texture2D *pBackBuffer;
		hr = mOrigSwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (LPVOID*)&pBackBuffer);
		if (FAILED(hr)) {
			// The back buffer doesn't support the D3D11 Texture2D
			// interface. Maybe this is DX12 - if we have been built with
			// the Win 10 SDK we can handle that via 11On12:
			pBackBuffer = get_11on12_backbuffer(mHackerDevice, mOrigSwapChain);
			if (!pBackBuffer)
				return hr;
		}

		ID3D11RenderTargetView *backbuffer;
		// use the back buffer address to create the render target
		hr = mOrigDevice->CreateRenderTargetView(pBackBuffer, NULL, &backbuffer);

	//	// By doing this every frame, we are always up to date with correct size,
	//// and we need the address of the BackBuffer anyway, so this is low cost.
	//	D3D11_TEXTURE2D_DESC description;
	//	pBackBuffer->GetDesc(&description);
	//	mResolution = DirectX::XMUINT2(description.Width, description.Height);

		pBackBuffer->Release();

		if (FAILED(hr))
			return hr;

		// By doing this every frame, we are always up to date with correct size,
	// and we need the address of the BackBuffer anyway, so this is low cost.

		pBackBuffer->GetDesc(&description);
		
		//mHackerDevice->migotoResourceCount++;

		// set the first render target as the back buffer, with no stencil
		mOrigContext->OMSetRenderTargets(1, &backbuffer, NULL);

		// Holding onto a view of the back buffer can cause a crash on
		// ResizeBuffers, so it is very important we release it here - it will
		// still have a reference so long as it is bound to the pipeline -
		// i.e. until RestoreState() unbinds it. Holding onto this view caused
		// a crash in Mass Effect Andromeda when toggling full screen if the
		// hunting overlay had ever been displayed since launch.
		backbuffer->Release();

		mOutputDimensions = DirectX::XMUINT2(description.Width, description.Height);
	// Make sure there is at least one open viewport for DirectXTK to use.
	D3D11_VIEWPORT openView = CD3D11_VIEWPORT(0.0, 0.0, float(mOutputDimensions.x), float(mOutputDimensions.y));
	mOrigContext->RSSetViewports(1, &openView);

	return S_OK;
}
template<class Overlay>
HRESULT OverlayDM<Overlay>::InitDrawState()
{
	mOutputDimensions = DirectX::XMUINT2(mHackerDeviceDM->GetHackerSwapChain()->mHackerBackBuffers[0]->new_desc.Width, mHackerDeviceDM->GetHackerSwapChain()->mHackerBackBuffers[0]->new_desc.Height);
	mViewportDimensions = mOutputDimensions;
	mOrigContext->OMSetRenderTargets(1, &mHackerDeviceDM->GetHackerSwapChain()->mOverlayRTVLeft, NULL);
	//mResolution = DirectX::XMUINT2(description.Width, description.Height);

	// Make sure there is at least one open viewport for DirectXTK to use.
	D3D11_VIEWPORT openView = CD3D11_VIEWPORT(0.0, 0.0, float(mOutputDimensions.x), float(mOutputDimensions.y));
	mOrigContext->RSSetViewports(1, &openView);

	return S_OK;
}
void OverlayDM<Overlay>::_DrawOverlay(void)
{
	Overlay::__DrawOverlay<OverlayDM<Overlay>>();
	mOrigContext->OMSetRenderTargets(1, &mHackerDeviceDM->GetHackerSwapChain()->mOverlayRTVRight, NULL);
	Overlay::__DrawOverlay<OverlayDM<Overlay>>();
}
void OverlayDM<OverlayIMGUI>::_DrawOverlay(void)
{
	__DrawOverlay();
	mOrigContext->OMSetRenderTargets(1, &mHackerDeviceDM->GetHackerSwapChain()->mOverlayRTVRight, NULL);
	__DrawOverlay();
}
void OverlayDM<OverlayIMGUITruGame>::_DrawOverlay(void)
{
	__DrawOverlay();
	mOrigContext->OMSetRenderTargets(1, &mHackerDeviceDM->GetHackerSwapChain()->mOverlayRTVRight, NULL);
	__DrawOverlay();
}
template<class Overlay>
void OverlayDM<Overlay>::CreateStereoInfoString(wchar_t* info)
{
	_CreateStereoInfoString(info);
}
void OverlayDM1::SaveState()
{
	memset(&state, 0, sizeof(state));
	//state.RSNumViewPorts = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
	//mOrigContext->RSGetViewports(&state.RSNumViewPorts, state.pViewPorts);

	mOrigContext->OMGetBlendState(&state.pBlendState, state.BlendFactor, &state.SampleMask);
	mOrigContext->OMGetDepthStencilState(&state.pDepthStencilState, &state.StencilRef);
	mOrigContext->RSGetState(&state.pRasterizerState);
	mOrigContext->PSGetSamplers(0, 1, state.samplers);
	mOrigContext->IAGetPrimitiveTopology(&state.topology);
	mOrigContext->IAGetInputLayout(&state.pInputLayout);
	mOrigContext->IAGetVertexBuffers(0, 1, state.pVertexBuffers, state.Strides, state.Offsets);
	mOrigContext->IAGetIndexBuffer(&state.IndexBuffer, &state.Format, &state.Offset);
	mOrigContext->VSGetConstantBuffers(0, 1, state.pVSConstantBuffers);
	mOrigContext->PSGetConstantBuffers(0, 1, state.pPSConstantBuffers);
	mOrigContext->PSGetShaderResources(0, 1, state.pShaderResourceViews);
}
void OverlayDM1::RestoreState()
{
	unsigned i;

	//mOrigContext->RSSetViewports(state.RSNumViewPorts, state.pViewPorts);

	mOrigContext->OMSetBlendState(state.pBlendState, state.BlendFactor, state.SampleMask);
	if (state.pBlendState)
		state.pBlendState->Release();

	mOrigContext->OMSetDepthStencilState(state.pDepthStencilState, state.StencilRef);
	if (state.pDepthStencilState)
		state.pDepthStencilState->Release();

	mOrigContext->RSSetState(state.pRasterizerState);
	if (state.pRasterizerState)
		state.pRasterizerState->Release();

	mOrigContext->PSSetSamplers(0, 1, state.samplers);
	if (state.samplers[0])
		state.samplers[0]->Release();

	mOrigContext->IASetPrimitiveTopology(state.topology);

	mOrigContext->IASetInputLayout(state.pInputLayout);
	if (state.pInputLayout)
		state.pInputLayout->Release();

	mOrigContext->IASetVertexBuffers(0, 1, state.pVertexBuffers, state.Strides, state.Offsets);
	if (state.pVertexBuffers[0])
		state.pVertexBuffers[0]->Release();

	mOrigContext->IASetIndexBuffer(state.IndexBuffer, state.Format, state.Offset);
	if (state.IndexBuffer)
		state.IndexBuffer->Release();

	mOrigContext->VSSetConstantBuffers(0, 1, state.pVSConstantBuffers);
	if (state.pVSConstantBuffers[0])
		state.pVSConstantBuffers[0]->Release();

	mOrigContext->PSSetConstantBuffers(0, 1, state.pPSConstantBuffers);
	if (state.pPSConstantBuffers[0])
		state.pPSConstantBuffers[0]->Release();

	mOrigContext->PSSetShaderResources(0, 1, state.pShaderResourceViews);
	if (state.pShaderResourceViews[0])
		state.pShaderResourceViews[0]->Release();
}
// Expected to be called at DXGI::Present() to be the last thing drawn.

// Notes:
	//1) Active PS location(probably x / N format)
	//2) Active VS location(x / N format)
	//3) Current convergence and separation. (convergence, a must)
	//4) Error state of reload(syntax errors go red or something)
	//5) Duplicate Mark(maybe yellow text for location, red if Decompile failed)

	//Maybe:
	//5) Other state, like show_original active.
	//6) Active toggle override.


// We need to save off everything that DirectTK will clobber and
// restore it before returning to the application. This is necessary
// to prevent rendering issues in some games like The Long Dark, and
// helps avoid introducing pipeline errors in other games like The
// Witcher 3.
// Only saving and restoring the first RenderTarget, as the only one
// we change for drawing overlay.

//void BaseOverlay::SaveState()
//{
//	memset(&state, 0, sizeof(state));
//	state.om_state = OMState(mHackerContext->UAVSlotCount);
//	save_om_state(mOrigContext, &state.om_state);
//	state.RSNumViewPorts = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
//	mOrigContext->RSGetViewports(&state.RSNumViewPorts, state.pViewPorts);
//
//	mOrigContext->OMGetBlendState(&state.pBlendState, state.BlendFactor, &state.SampleMask);
//	mOrigContext->OMGetDepthStencilState(&state.pDepthStencilState, &state.StencilRef);
//	mOrigContext->RSGetState(&state.pRasterizerState);
//	mOrigContext->PSGetSamplers(0, 1, state.samplers);
//	mOrigContext->IAGetPrimitiveTopology(&state.topology);
//	mOrigContext->IAGetInputLayout(&state.pInputLayout);
//	mOrigContext->VSGetShader(&state.pVertexShader, state.pVSClassInstances, &state.VSNumClassInstances);
//	mOrigContext->PSGetShader(&state.pPixelShader, state.pPSClassInstances, &state.PSNumClassInstances);
//	mOrigContext->IAGetVertexBuffers(0, 1, state.pVertexBuffers, state.Strides, state.Offsets);
//	mOrigContext->IAGetIndexBuffer(&state.IndexBuffer, &state.Format, &state.Offset);
//	mOrigContext->VSGetConstantBuffers(0, 1, state.pVSConstantBuffers);
//	mOrigContext->PSGetConstantBuffers(0, 1, state.pPSConstantBuffers);
//	mOrigContext->PSGetShaderResources(0, 1, state.pShaderResourceViews);
//}

//void BaseOverlay::RestoreState()
//{
//	unsigned i;
//
//	restore_om_state(mOrigContext, &state.om_state);
//
//	mOrigContext->RSSetViewports(state.RSNumViewPorts, state.pViewPorts);
//
//	mOrigContext->OMSetBlendState(state.pBlendState, state.BlendFactor, state.SampleMask);
//	if (state.pBlendState)
//		state.pBlendState->Release();
//
//	mOrigContext->OMSetDepthStencilState(state.pDepthStencilState, state.StencilRef);
//	if (state.pDepthStencilState)
//		state.pDepthStencilState->Release();
//
//	mOrigContext->RSSetState(state.pRasterizerState);
//	if (state.pRasterizerState)
//		state.pRasterizerState->Release();
//
//	mOrigContext->PSSetSamplers(0, 1, state.samplers);
//	if (state.samplers[0])
//		state.samplers[0]->Release();
//
//	mOrigContext->IASetPrimitiveTopology(state.topology);
//
//	mOrigContext->IASetInputLayout(state.pInputLayout);
//	if (state.pInputLayout)
//		state.pInputLayout->Release();
//
//	mOrigContext->VSSetShader(state.pVertexShader, state.pVSClassInstances, state.VSNumClassInstances);
//	if (state.pVertexShader)
//		state.pVertexShader->Release();
//	for (i = 0; i < state.VSNumClassInstances; i++)
//		state.pVSClassInstances[i]->Release();
//
//	mOrigContext->PSSetShader(state.pPixelShader, state.pPSClassInstances, state.PSNumClassInstances);
//	if (state.pPixelShader)
//		state.pPixelShader->Release();
//	for (i = 0; i < state.PSNumClassInstances; i++)
//		state.pPSClassInstances[i]->Release();
//
//	mOrigContext->IASetVertexBuffers(0, 1, state.pVertexBuffers, state.Strides, state.Offsets);
//	if (state.pVertexBuffers[0])
//		state.pVertexBuffers[0]->Release();
//
//	mOrigContext->IASetIndexBuffer(state.IndexBuffer, state.Format, state.Offset);
//	if (state.IndexBuffer)
//		state.IndexBuffer->Release();
//
//	mOrigContext->VSSetConstantBuffers(0, 1, state.pVSConstantBuffers);
//	if (state.pVSConstantBuffers[0])
//		state.pVSConstantBuffers[0]->Release();
//
//	mOrigContext->PSSetConstantBuffers(0, 1, state.pPSConstantBuffers);
//	if (state.pPSConstantBuffers[0])
//		state.pPSConstantBuffers[0]->Release();
//
//	mOrigContext->PSSetShaderResources(0, 1, state.pShaderResourceViews);
//	if (state.pShaderResourceViews[0])
//		state.pShaderResourceViews[0]->Release();
//}

// We can't trust the game to have a proper drawing environment for DirectXTK.
//
// For two games we know of (Batman Arkham Knight and Project Cars) we were not
// getting an overlay, because apparently the rendertarget was left in an odd
// state.  This adds an init to be certain that the rendertarget is the backbuffer
// so that the overlay is drawn. 

void Overlay::DrawRectangle(float x, float y, float w, float h, float r, float g, float b, float opacity)
{
	DirectX::XMVECTORF32 colour = {r, g, b, opacity};

	mOrigContext->OMSetBlendState(mStates->AlphaBlend(), nullptr, 0xFFFFFFFF);
	mOrigContext->OMSetDepthStencilState(mStates->DepthNone(), 0);
	mOrigContext->RSSetState(mStates->CullNone());

	// Use pixel coordinates to match SpriteBatch:
	Matrix proj = Matrix::CreateScale(2.0f / mOutputDimensions.x, -2.0f / mOutputDimensions.y, 1)
		* Matrix::CreateTranslation(-1, 1, 0);
	mEffect->SetProjection(proj);

	// This call will change VS + PS + constant buffer state:
	mEffect->Apply(mOrigContext);

	mOrigContext->IASetInputLayout(mInputLayout.Get());

	mPrimitiveBatch->Begin();

	// DirectXTK is using 0,1,2 0,2,3, so layout the vectors clockwise:
	DirectX::VertexPositionColor v1(Vector3(x  , y  , 0), colour);
	DirectX::VertexPositionColor v2(Vector3(x+w, y  , 0), colour);
	DirectX::VertexPositionColor v3(Vector3(x+w, y+h, 0), colour);
	DirectX::VertexPositionColor v4(Vector3(x  , y+h, 0), colour);

	mPrimitiveBatch->DrawQuad(v1, v2, v3, v4);

	mPrimitiveBatch->End();
}

void Overlay::DrawOutlinedString(DirectX::SpriteFont *font, wchar_t const *text, DirectX::XMFLOAT2 const &position, DirectX::FXMVECTOR color)
{
	font->DrawString(mSpriteBatch.get(), text, OffsetCoords(position + Vector2(-1, 0)), DirectX::Colors::Black);
	font->DrawString(mSpriteBatch.get(), text, OffsetCoords(position + Vector2( 1, 0)), DirectX::Colors::Black);
	font->DrawString(mSpriteBatch.get(), text, OffsetCoords(position + Vector2( 0,-1)), DirectX::Colors::Black);
	font->DrawString(mSpriteBatch.get(), text, OffsetCoords(position + Vector2( 0, 1)), DirectX::Colors::Black);
	font->DrawString(mSpriteBatch.get(), text, OffsetCoords(position), color);
}

void Overlay3DMigoto::DrawOverlay(void)
{
	Overlay::DrawOverlay<Overlay3DMigoto>();
}

void Overlay::CreateStereoInfoString(wchar_t* info)
{
	_CreateStereoInfoString(mHackerDevice->mStereoHandle, info);
}

DirectX::XMFLOAT2 Overlay::OffsetCoords(DirectX::XMFLOAT2 pos)
{
	return pos;
}
// This is for a line of text as info about the currently selected shader.
// The line is pulled out of the header of the HLSL text file, and can be
// anything. Since there can be multiple shaders selected, VS and PS and HS for
// example, we'll show one line for each, but only those that are present
// in ShaderFixes and have something other than a blank line at the top.

void Overlay::DrawShaderInfoLine(char *type, UINT64 selectedShader, float *y, bool shader)
{
	wchar_t osdString[maxstring];
	if (!osd(type, selectedShader, y, shader, osdString))
		return;
	Vector2 strSize;
	Vector2 textPosition;
	float x = 0;

	strSize = mFont->MeasureString(osdString);

	if (!G->verbose_overlay)
		x = max(float(mOutputDimensions.x - strSize.x) / 2, 0);

	textPosition = Vector2(x, *y);
	*y += strSize.y;
	DrawOutlinedString(mFont.get(), osdString, textPosition, DirectX::Colors::LimeGreen);
}
void Overlay::DrawNotice(OverlayNotice * notice, int level, float *y)
{
	Vector2 strSize = logFont(log_levels[level].font)->MeasureString(notice->message.c_str());

	DrawRectangle(0, *y, strSize.x + 3, strSize.y, 0, 0, 0, 0.75);

	logFont(log_levels[level].font)->DrawString(mSpriteBatch.get(), notice->message.c_str(), OffsetCoords(Vector2(0, *y)), logColour(log_levels[level].colour));
	
	if (strSize.y > 0)
		*y += strSize.y + 5;
}

void Overlay::DrawProfiling(float *y)
{
	BaseOverlay::DrawProfiling(y);

	Vector2 strSize = mFontProfiling->MeasureString(Profiling::text.c_str());
	DrawRectangle(0, *y, strSize.x + 3, strSize.y, 0, 0, 0, 0.75);

	mFontProfiling->DrawString(mSpriteBatch.get(), Profiling::text.c_str(), OffsetCoords(Vector2(0, *y)), DirectX::Colors::Goldenrod);
}
void Overlay::DrawFPS(float * y)
{
	BaseOverlay::DrawFPS(y);
	DrawOutlinedString(mFontFPS.get(), FPSText.c_str(), Vector2(0, *y), DirectX::Colors::LimeGreen);

	Vector2 strSize = mFontFPS->MeasureString(FPSText.c_str());
	if (strSize.y > 0)
		*y += strSize.y + 5;
}
Overlay::Overlay(HackerDevice* pDevice, HackerContext* pContext, ID3D11Device1* pOrigDevice, ID3D11DeviceContext1* pOrigContext, IDXGISwapChain1* pSwapChain )
	:BaseOverlay(pDevice, pContext, pOrigDevice, pOrigContext, pSwapChain)
{

	// We are actively using the Device and Context, so we need to make
	// sure they do not get Released without us.  This happened in FFXIV.
	//
	// We do not hold a reference on the swap chain, as that would prevent
	// the swap chain from being released until the overlay is deleted, but
	// the overlay will not be deleted until the swap chain is released,
	// and since the overlay also holds references to the device and
	// context this would prevent everything from being released. So long
	// as the overlay exists we know the swap chain hasn't been released
	// yet, so this is safe.
	//
	// Alternatively, we could forgo holding pointers to these at all,
	// since we can always get access to the device and immediate context
	// via SwapChain->GetParent(ID3D11Device) and GetImmediateContext(),
	// but that would mean extra calls in a fast path.
	//
	// Note that the swap chain itself also holds references to these two
	// now, so this is technically unecessary, but since the overlay code
	// still accesses these it is more safer to leave this in place (more
	// resistant to code changes in the swap chain breaking this).

	// The courierbold.spritefont is now included as binary resource data attached
	// to the d3d11.dll.  We can fetch that resource and pass it to new SpriteFont
	// to avoid having to drag around the font file. We get the module
	// handle by address to ensure we don't get some other d3d11.dll, which
	// is of particular importance when we are injected into a Windows
	// Store app and may not even be called that ourselves.
	HMODULE handle = NULL;
	GetModuleHandleEx(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS
		| GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
		(LPCWSTR)LogOverlay, &handle);
	HRSRC rc = FindResource(handle, MAKEINTRESOURCE(IDR_COURIERBOLD), MAKEINTRESOURCE(SPRITEFONT));
	HGLOBAL rcData = LoadResource(handle, rc);
	DWORD fontSize = SizeofResource(handle, rc);
	uint8_t const* fontBlob = static_cast<const uint8_t*>(LockResource(rcData));

	// We want to use the original device and original context here, because
	// these will be used by DirectXTK to generate VertexShaders and PixelShaders
	// to draw the text, and we don't want to intercept those.
	mFont.reset(new DirectX::SpriteFont(pOrigDevice, fontBlob, fontSize));
	mFont->SetDefaultCharacter(L'?');

	mFontFPS.reset(new DirectX::SpriteFont(pOrigDevice, fontBlob, fontSize));
	mFontFPS->SetDefaultCharacter(L'?');

	// Courier is a nice choice for hunting status lines, and showing the
	// shader hashes since it is monospace, but for arbitrary notifications
	// we want something a little smaller, and variable width. Liberation
	// Sans has essentially the same metrics as Arial,
	// but is not encumbered.
	rc = FindResource(handle, MAKEINTRESOURCE(IDR_ARIAL), MAKEINTRESOURCE(SPRITEFONT));
	rcData = LoadResource(handle, rc);
	fontSize = SizeofResource(handle, rc);
	fontBlob = static_cast<const uint8_t*>(LockResource(rcData));

	mFontNotifications.reset(new DirectX::SpriteFont(pOrigDevice, fontBlob, fontSize));
	mFontNotifications->SetDefaultCharacter(L'?');

	// Smaller monospaced font for profiling text
	rc = FindResource(handle, MAKEINTRESOURCE(IDR_COURIERSMALL), MAKEINTRESOURCE(SPRITEFONT));
	rcData = LoadResource(handle, rc);
	fontSize = SizeofResource(handle, rc);
	fontBlob = static_cast<const uint8_t*>(LockResource(rcData));

	mFontProfiling.reset(new DirectX::SpriteFont(pOrigDevice, fontBlob, fontSize));
	mFontProfiling->SetDefaultCharacter(L'?');

	mSpriteBatch.reset(new DirectX::SpriteBatch(pOrigContext));
	// For dark background behind notification text, following
	// https://github.com/Microsoft/DirectXTK/wiki/Simple-rendering
	mStates.reset(new DirectX::CommonStates(pOrigDevice));

	mEffect.reset(new DirectX::BasicEffect(pOrigDevice));

	void const* shaderByteCode;
	size_t byteCodeLength;

	mEffect->SetVertexColorEnabled(true);
	mEffect->GetVertexShaderBytecode(&shaderByteCode, &byteCodeLength);

	HRESULT hr = pOrigDevice->CreateInputLayout(DirectX::VertexPositionColor::InputElements,
		DirectX::VertexPositionColor::InputElementCount,
		shaderByteCode, byteCodeLength,
		mInputLayout.ReleaseAndGetAddressOf());
	if (FAILED(hr))
		throw std::runtime_error("CreateInputLayout failed");

	mPrimitiveBatch.reset(new DirectX::PrimitiveBatch<DirectX::VertexPositionColor>(pOrigContext));
}
void Overlay::_DrawOverlay(void)
{
	__DrawOverlay<Overlay>();
}
//void Overlay::DirectMode(void)
//{
//	if (G->gForceStereo == 2)
//	{
//		if (G->gDirectMode >= 2)
//		{
//			// set the first render target as the back buffer, with no stencil
//			mOrigContext->OMSetRenderTargets(1, &mHackerDevice->mFakeBackBufferRTVRight, NULL);
//
//			// Holding onto a view of the back buffer can cause a crash on
//			// ResizeBuffers, so it is very important we release it here - it will
//			// still have a reference so long as it is bound to the pipeline -
//			// i.e. until RestoreState() unbinds it. Holding onto this view caused
//			// a crash in Mass Effect Andromeda when toggling full screen if the
//			// hunting overlay had ever been displayed since launch.
//			//mFakeRightRTV->Release();
//
//			_DrawOverlay();
//		}
//		//else {
//			//TO DO - nvapi set left/right and draw overlay again
//		//}
//		
//	}
//}
void Overlay::PostDrawOverlay()
{
	flush_d3d11on12(mOrigDevice, mOrigContext);
}
Overlay::~Overlay()
{
	////LogInfo("Overlay::~Overlay deleted for SwapChain %p\n", mOrigSwapChain);
	if (G->gForceStereo != 2) {
	//	//mHackerDevice->Release();
		mHackerContext->Release();
	}
	//mHackerDevice->migotoResourceCount -= 16;
	////mFont.release();
	////mFontNotifications.release();
	////mFontProfiling.release();
	////mFontFPS.release();

	////mSpriteBatch.release();
	////mStates.release();
	////mEffect.release();
	////mPrimitiveBatch.release();
	//mInputLayout->Release();
	//mInputLayout.Get()->Release();
}
DirectX::FXMVECTOR Overlay::logColour(LogColour colour)
{
	switch (colour)
	{
	case LogColour::LogInfo:
		return DirectX::Colors::LimeGreen;
	case LogColour::LogNotice:
		return DirectX::Colors::Orange;
	case LogColour::LogWarning:
		return DirectX::Colors::OrangeRed;
	case LogColour::LogDire:
		return DirectX::Colors::Red;
	};
}
DirectX::SpriteFont* Overlay::logFont(LogFont font)
{
	switch (font)
	{
	case LogFont::LogFontProfiling:
		return mFontProfiling.get();
	case LogFont::LogFontNotifications:
		return mFontNotifications.get();
	}
}
OverlayNotice::OverlayNotice(std::wstring message) :
	message(message),
	timestamp(0)
{
}

void ClearNotices()
{
	int level;

	if (notice_cleared_frame == G->frame_no)
		return;

	EnterCriticalSectionPretty(&notices.lock);

	for (level = 0; level < NUM_LOG_LEVELS; level++)
		notices.notices[level].clear();

	notice_cleared_frame = G->frame_no;
	has_notice = false;

	LeaveCriticalSection(&notices.lock);
}

void LogOverlayW(LogLevel level, const wchar_t *fmt, ...)
{
	wchar_t msg[maxstring];
	va_list ap;

	va_start(ap, fmt);
	vLogInfoW(fmt, ap);

	// Using _vsnwprintf_s so we don't crash if the message is too long for
	// the buffer, and truncate it instead - unless we can automatically
	// wrap the message, which DirectXTK doesn't appear to support, who
	// cares if it gets cut off somewhere off screen anyway?
	_vsnwprintf_s(msg, maxstring, _TRUNCATE, fmt, ap);

	EnterCriticalSectionPretty(&notices.lock);

	notices.notices[level].emplace_back(msg);
	has_notice = true;

	LeaveCriticalSection(&notices.lock);

	va_end(ap);
}

// ASCII version of the above. DirectXTK only understands wide strings, so we
// need to convert it to that, but we can't just convert the format and hand it
// to LogOverlayW, because that would reverse the meaning of %s and %S in the
// format string. Instead we do our own vLogInfo and _vsnprintf_s to handle the
// format string correctly and convert the result to a wide string.
void LogOverlay(LogLevel level, char *fmt, ...)
{
	char amsg[maxstring];
	wchar_t wmsg[maxstring];
	va_list ap;

	va_start(ap, fmt);
	vLogInfo(fmt, ap);

	if (!log_levels[level].hide_in_release || G->hunting) {
		// Using _vsnprintf_s so we don't crash if the message is too long for
		// the buffer, and truncate it instead - unless we can automatically
		// wrap the message, which DirectXTK doesn't appear to support, who
		// cares if it gets cut off somewhere off screen anyway?
		_vsnprintf_s(amsg, maxstring, _TRUNCATE, fmt, ap);
		mbstowcs(wmsg, amsg, maxstring);

		EnterCriticalSectionPretty(&notices.lock);

		notices.notices[level].emplace_back(wmsg);
		has_notice = true;

		LeaveCriticalSection(&notices.lock);
	}

	va_end(ap);
}

OverlayDM<Overlay>::OverlayDM(HackerDeviceDirectMode* pDevice, HackerContextDirectMode *pContext, IDXGISwapChain1* pSwapChain)
	: Overlay(pDevice, pContext, pDevice->GetPassThroughOrigDevice1(), pContext->GetActualPassThroughOrigContext1(), pSwapChain), mHackerDeviceDM(pDevice)
{
}

OverlayDM<OverlayIMGUI>::OverlayDM(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain)
	: OverlayIMGUI(pDevice, pContext, pDevice->GetPassThroughOrigDevice1(), pContext->GetActualPassThroughOrigContext1(), pSwapChain), mHackerDeviceDM(pDevice)
{

}
OverlayDM<OverlayIMGUITruGame>::OverlayDM(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain)
	: OverlayIMGUITruGame(pDevice, pContext, pSwapChain), mHackerDeviceDM(pDevice)
{

}
static char iniFilename[MAX_PATH];
OverlayIMGUI::OverlayIMGUI(HackerDevice* pDevice, HackerContext* pContext, ID3D11Device1* pOrigDevice, ID3D11DeviceContext1* pOrigContext, IDXGISwapChain1* pSwapChain)
	: BaseOverlay(pDevice, pContext, pOrigDevice, pOrigContext, pSwapChain)//, state(_state(pContext->UAVSlotCount))
	, primaryColour(ImGui::Colors::LimeGreen), scale(0.0f), _imgui_init(false)//, mWindowPadding(FLT_MAX, FLT_MAX)
{
	Init(pDevice->GetPassThroughOrigDevice1(), pContext->GetActualPassThroughOrigContext1());
	// The courierbold.spritefont is now included as binary resource data attached
	// to the d3d11.dll.  We can fetch that resource and pass it to new SpriteFont
	// to avoid having to drag around the font file. We get the module
	// handle by address to ensure we don't get some other d3d11.dll, which
	// is of particular importance when we are injected into a Windows
	// Store app and may not even be called that ourselves.
	if (G->BASE_PATH_OVERRIDE[0] != 0)
	{
		wcstombs(iniFilename, G->BASE_PATH_OVERRIDE, MAX_PATH);
		strcat(iniFilename, "imgui.ini");
		ImGui::GetIO().IniFilename = iniFilename;
	}
}
static float IMGUIMargin = 20.0f;
void OverlayIMGUI::AddText(const ImFont* font, float font_size, const ImVec2& pos, ImU32 col, const char* text_begin, const char* text_end, float wrap_width, const ImVec4* cpu_fine_clip_rect)
{
	ImGui::GetForegroundDrawList()->AddText(font, font_size, OffsetCoords(ImVec2((pos.x * ((ImGui::GetIO().DisplaySize.x - IMGUIMargin) / ImGui::GetIO().DisplaySize.x)) + IMGUIMargin, (pos.y * ((ImGui::GetIO().DisplaySize.y - IMGUIMargin) / ImGui::GetIO().DisplaySize.y)) + IMGUIMargin)), col, text_begin, text_end, wrap_width, cpu_fine_clip_rect);
}

void OverlayIMGUI::AddRect(const ImVec2& p_min, const ImVec2& p_max, ImU32 col, float rounding, ImDrawFlags flags, float thickness)
{
	ImGui::GetForegroundDrawList()->AddRect(OffsetCoords(ImVec2((p_min.x * ((ImGui::GetIO().DisplaySize.x - IMGUIMargin) / ImGui::GetIO().DisplaySize.x)) + IMGUIMargin, (p_min.y * ((ImGui::GetIO().DisplaySize.y - IMGUIMargin) / ImGui::GetIO().DisplaySize.y)) + IMGUIMargin)), OffsetCoords(ImVec2((p_max.x * ((ImGui::GetIO().DisplaySize.x - IMGUIMargin) / ImGui::GetIO().DisplaySize.x)) + IMGUIMargin, (p_max.y * ((ImGui::GetIO().DisplaySize.y - IMGUIMargin) / ImGui::GetIO().DisplaySize.y)) + IMGUIMargin)), col, rounding, flags, thickness);
}

void OverlayIMGUI::AddRectFilled(const ImVec2& p_min, const ImVec2& p_max, ImU32 col, float rounding, ImDrawFlags flags)
{
	ImGui::GetForegroundDrawList()->AddRectFilled(OffsetCoords(ImVec2((p_min.x * ((ImGui::GetIO().DisplaySize.x - IMGUIMargin) / ImGui::GetIO().DisplaySize.x)) + IMGUIMargin, (p_min.y * ((ImGui::GetIO().DisplaySize.y - IMGUIMargin) / ImGui::GetIO().DisplaySize.y)) + IMGUIMargin)), OffsetCoords(ImVec2((p_max.x * ((ImGui::GetIO().DisplaySize.x - IMGUIMargin) / ImGui::GetIO().DisplaySize.x)) + IMGUIMargin, (p_max.y * ((ImGui::GetIO().DisplaySize.y - IMGUIMargin) / ImGui::GetIO().DisplaySize.y)) + IMGUIMargin)), col, rounding, flags);
}

ImVec2 OverlayIMGUI::ScaleCoords(ImVec2 pos)
{
	return ImVec2(ceil(pos.x* scale), ceil(pos.y* scale));
}

ImVec2 OverlayIMGUI::OffsetCoords(ImVec2 pos)
{
	return ImVec2(ceil(pos.x* scale), ceil(pos.y* scale));
}

void OverlayIMGUI::CreateDeviceObjects()
{
	if (mFont) {
		mFont.release();
		mFont = nullptr;
	}
	if (mFontNotifications) {
		mFontNotifications.release();
		mFontNotifications = nullptr;
	}
	if (mFontProfiling) {
		mFontProfiling.release();
		mFontProfiling = nullptr;
	}
	ImGuiIO& io = ImGui::GetIO();
	HMODULE handle = NULL;
	GetModuleHandleEx(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS
		| GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
		(LPCWSTR)LogOverlay, &handle);
	HRSRC rc = FindResource(handle, MAKEINTRESOURCE(4), L"TTF");
	HGLOBAL rcData = LoadResource(handle, rc);
	DWORD fontSize = SizeofResource(handle, rc);
	LPVOID fontBlob = LockResource(rcData);

	ImFontConfig cfg;
	cfg.FontDataOwnedByAtlas = false;
	mFont.reset(io.Fonts->AddFontFromMemoryTTF((void*)fontBlob, fontSize, 72.0f * scale, &cfg));

	// Courier is a nice choice for hunting status lines, and showing the
	// shader hashes since it is monospace, but for arbitrary notifications
	// we want something a little smaller, and variable width. Liberation
	// Sans has essentially the same metrics as Arial,
	// but is not encumbered.
	rc = FindResource(handle, MAKEINTRESOURCE(134), L"TTF");
	rcData = LoadResource(handle, rc);
	fontSize = SizeofResource(handle, rc);
	fontBlob = LockResource(rcData);

	mFontNotifications.reset(io.Fonts->AddFontFromMemoryTTF((void*)fontBlob, fontSize, 48.0f * scale, &cfg));

	//	// Smaller monospaced font for profiling text
	rc = FindResource(handle, MAKEINTRESOURCE(133), L"TTF");
	rcData = LoadResource(handle, rc);
	fontSize = SizeofResource(handle, rc);
	fontBlob = LockResource(rcData);

	mFontProfiling.reset(io.Fonts->AddFontFromMemoryTTF((void*)fontBlob, fontSize, 36.0f * scale, &cfg));
}

bool OverlayIMGUI::IMGUIIsInit()
{
	return _imgui_init;
}

bool OverlayIMGUI::osd(char* type, UINT64 selectedShader, float* y, bool shader, char* osdString)
{
	if (shader) {
		if (selectedShader == -1)
			return false;

		if (G->verbose_overlay)
			sprintf_s(osdString, maxstring, "%s %016llx:", type, selectedShader);
		else
			sprintf_s(osdString, maxstring, "%s:", type);

		if (!FindInfoText(osdString, selectedShader) && !G->verbose_overlay)
			return false;
	}
	else {
		if (selectedShader == 0xffffffff || !G->verbose_overlay)
			return false;

		sprintf_s(osdString, maxstring, "%s %08llx", type, selectedShader);
	}
	return true;
}
OverlayIMGUI::OverlayIMGUI(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain)
	: OverlayIMGUI(pDevice, pContext, pDevice->GetPassThroughOrigDevice1(), pContext->GetActualPassThroughOrigContext1(), pSwapChain)
{
	
}

OverlayIMGUI::OverlayIMGUI(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain, ImColor primaryColour)
	: BaseOverlay(pDevice, pContext, pDevice->GetPassThroughOrigDevice1(), pContext->GetActualPassThroughOrigContext1(), pSwapChain)//, state(_state(pContext->UAVSlotCount))
	, primaryColour(primaryColour), mFont(nullptr), mFontNotifications(nullptr), mFontProfiling(nullptr), _imgui_init(false)
{
}

void OverlayIMGUI::DrawShaderInfoLine(char* type, UINT64 selectedShader, float* y, bool shader)
{
	char osdString[maxstring];
	if (!osd(type, selectedShader, y, shader, osdString))
		return;
	ImVec2 strSize;
	ImVec2 textPosition;
	float x = 0;

	strSize = mFont->CalcTextSizeA(mFont->FontSize / scale, FLT_MAX, 0.0f, osdString);

	if (!G->verbose_overlay)
		x = max(float(3840 - strSize.x) / 2, 0);

	textPosition = ImVec2(x, *y);
	*y += strSize.y;
	DrawOutlinedString(mFont.get(), osdString, textPosition, ImGui::Colors::LimeGreen);
}

void OverlayIMGUI::DrawProfiling(float* y)
{
	BaseOverlay::DrawProfiling(y);
	using convert_type = std::codecvt_utf8<wchar_t>;
	std::wstring_convert<convert_type, wchar_t> converter;
	std::string converted_str = converter.to_bytes(Profiling::text);
	ImVec2 strSize = mFontProfiling->CalcTextSizeA(mFontProfiling->FontSize / scale, FLT_MAX, 0.0f, converted_str.c_str());
	DrawRectangle(0, *y, strSize.x + 6, strSize.y, 0, 0, 0, 0.75);
	AddText(mFontProfiling.get(), mFontProfiling->FontSize, ImVec2(0, *y), ImGui::Colors::Goldenrod, converted_str.c_str(), 0, 0.0f, 0);
}

void OverlayIMGUI::DrawFPS(float* y)
{
	BaseOverlay::DrawFPS(y);
	using convert_type = std::codecvt_utf8<wchar_t>;
	std::wstring_convert<convert_type, wchar_t> converter;
	std::string converted_str = converter.to_bytes(FPSText);
	DrawOutlinedString(mFont.get(), converted_str.c_str(), ImVec2(0, *y), primaryColour);

	ImVec2 strSize = mFont->CalcTextSizeA(mFont->FontSize / scale, FLT_MAX, 0.0f, converted_str.c_str());
	if (strSize.y > 0)
		*y += strSize.y + 10;
}

void OverlayIMGUI::DrawRectangle(float x, float y, float w, float h, float r, float g, float b, float opacity)
{
	ImColor colour = ImColor(r, g, b, opacity);
	AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h), colour, 5.0f, ImDrawFlags_RoundCornersAll);
}

void OverlayIMGUI::DrawNotice(OverlayNotice* notice, int level, float *y)
{
	using convert_type = std::codecvt_utf8<wchar_t>;
	std::wstring_convert<convert_type, wchar_t> converter;
	std::string converted_str = converter.to_bytes(notice->message);
	ImFont *font = logFont(log_levels[level].font);
	ImVec2 strSize = font->CalcTextSizeA(font->FontSize / scale, FLT_MAX, 0.0f, converted_str.c_str());
	DrawRectangle(0, *y, strSize.x + 6, strSize.y, 0, 0, 0, 0.75);

	ImColor colour = logColour(log_levels[level].colour);
	AddText(font, font->FontSize, ImVec2(0, *y), colour, converted_str.c_str(), 0, 0.0f, 0);

	if (strSize.y > 0)
		*y += strSize.y + 10;
}

void OverlayIMGUI::PostDrawOverlay()
{
	flush_d3d11on12(mOrigDevice, mOrigContext);
}

void OverlayIMGUI::DrawOutlinedString(ImFont* font, char const* text, ImVec2 const& position, ImColor color)
{
	ImVec2 offset_position = OffsetCoords(ImVec2((position.x * ((ImGui::GetIO().DisplaySize.x - IMGUIMargin) / ImGui::GetIO().DisplaySize.x)) + IMGUIMargin, (position.y * ((ImGui::GetIO().DisplaySize.y - IMGUIMargin) / ImGui::GetIO().DisplaySize.y)) + IMGUIMargin));
	ImGui::GetForegroundDrawList()->AddText(font, font->FontSize, ImVec2(offset_position.x - 1, offset_position.y), ImColor(IM_COL32_BLACK), text, 0, 0.0f, 0);
	ImGui::GetForegroundDrawList()->AddText(font, font->FontSize, ImVec2(offset_position.x + 1, offset_position.y), ImColor(IM_COL32_BLACK), text, 0, 0.0f, 0);
	ImGui::GetForegroundDrawList()->AddText(font, font->FontSize, ImVec2(offset_position.x, offset_position.y - 1), ImColor(IM_COL32_BLACK), text, 0, 0.0f, 0);
	ImGui::GetForegroundDrawList()->AddText(font, font->FontSize, ImVec2(offset_position.x, offset_position.y + 1), ImColor(IM_COL32_BLACK), text, 0, 0.0f, 0);

	ImGui::GetForegroundDrawList()->AddText(font, font->FontSize, ImVec2(offset_position.x + 1, offset_position.y + 1), ImColor(IM_COL32_BLACK), text, 0, 0.0f, 0);
	ImGui::GetForegroundDrawList()->AddText(font, font->FontSize, ImVec2(offset_position.x - 1, offset_position.y - 1), ImColor(IM_COL32_BLACK), text, 0, 0.0f, 0);
	ImGui::GetForegroundDrawList()->AddText(font, font->FontSize, ImVec2(offset_position.x + 1, offset_position.y - 1), ImColor(IM_COL32_BLACK), text, 0, 0.0f, 0);
	ImGui::GetForegroundDrawList()->AddText(font, font->FontSize, ImVec2(offset_position.x - 1, offset_position.y + 1), ImColor(IM_COL32_BLACK), text, 0, 0.0f, 0);

	for (int i = 2; i < ((int)ceil(scale * 2) + 1); i++)
	{
		ImGui::GetForegroundDrawList()->AddText(font, font->FontSize, ImVec2(offset_position.x - i, offset_position.y), ImColor(IM_COL32_BLACK), text, 0, 0.0f, 0);
		ImGui::GetForegroundDrawList()->AddText(font, font->FontSize, ImVec2(offset_position.x + i, offset_position.y), ImColor(IM_COL32_BLACK), text, 0, 0.0f, 0);
		ImGui::GetForegroundDrawList()->AddText(font, font->FontSize, ImVec2(offset_position.x, offset_position.y - i), ImColor(IM_COL32_BLACK), text, 0, 0.0f, 0);
		ImGui::GetForegroundDrawList()->AddText(font, font->FontSize, ImVec2(offset_position.x, offset_position.y + i), ImColor(IM_COL32_BLACK), text, 0, 0.0f, 0);

		ImGui::GetForegroundDrawList()->AddText(font, font->FontSize, ImVec2(offset_position.x + i, offset_position.y + i), ImColor(IM_COL32_BLACK), text, 0, 0.0f, 0);
		ImGui::GetForegroundDrawList()->AddText(font, font->FontSize, ImVec2(offset_position.x - i, offset_position.y - i), ImColor(IM_COL32_BLACK), text, 0, 0.0f, 0);
		ImGui::GetForegroundDrawList()->AddText(font, font->FontSize, ImVec2(offset_position.x + i, offset_position.y - i), ImColor(IM_COL32_BLACK), text, 0, 0.0f, 0);
		ImGui::GetForegroundDrawList()->AddText(font, font->FontSize, ImVec2(offset_position.x - i, offset_position.y + i), ImColor(IM_COL32_BLACK), text, 0, 0.0f, 0);
	}

	ImGui::GetForegroundDrawList()->AddText(font, font->FontSize, offset_position, color, text, 0, 0.0f, 0);
}
void OverlayIMGUI::CreateStereoInfoString(char* info)
{
	_CreateStereoInfoString(info);
}
void OverlayIMGUI::LayoutOverlay()
{
	char osdString[maxstring];
	ImVec2 strSize;
	ImVec2 textPosition;
	float y = 20.0f;

	if (G->hunting == HUNTING_MODE_ENABLED) {
		float _y = y;
		// Top of screen
		CreateShaderCountString(osdString);
		strSize = mFont->CalcTextSizeA(mFont->FontSize / scale, FLT_MAX, 0.0f, osdString);
		//MeasureString(osdString);
		textPosition = ImVec2(float(3840 - strSize.x) / 2, y);
		DrawOutlinedString(mFont.get(), osdString, textPosition, ImGui::Colors::LimeGreen);

		if (G->show_fps_monitor)
			DrawFPS(&y);     
		if (y == _y)
			y += strSize.y + 10;
		DrawShaderInfoLines<OverlayIMGUI>(&_y);

		// Bottom of screen
		CreateStereoInfoString(osdString);
		strSize = mFont->CalcTextSizeA(mFont->FontSize / scale, FLT_MAX, 0.0f, osdString);
		textPosition = ImVec2(float(3840 - strSize.x) / 2, float(2160 - strSize.y - 20));
		DrawOutlinedString(mFont.get(), osdString, textPosition, ImGui::Colors::LimeGreen);
	}
	else if ((*G->show_stereo_params->get_pval()))
	{
		if (G->show_fps_monitor)
			DrawFPS(&y);
		// Bottom of screen
		CreateStereoInfoString(osdString);
		strSize = mFont->CalcTextSizeA(mFont->FontSize / scale, FLT_MAX, 0.0f, osdString);
		textPosition = ImVec2(float(3840 - strSize.x) / 2, float(2160 - strSize.y - 20));
		DrawOutlinedString(mFont.get(), osdString, textPosition, ImGui::Colors::LimeGreen);
	}
	else {
		if (G->show_fps_monitor)
			DrawFPS(&y);
	}

	if (has_notice)
		DrawNotices<OverlayIMGUI, ImVec2>(&y);

	if (Profiling::mode != Profiling::Mode::NONE)
		DrawProfiling(&y);
}
OverlayIMGUI::~OverlayIMGUI()
{
	if (mFont)
		mFont.release();
	if (mFontProfiling)
		mFontProfiling.release();
	if (mFontNotifications)
		mFontNotifications.release();
	//ImGui::PopStyleColor();
	//if (_imgui_init) {
	//	ImGui_ImplDX11_Shutdown();
	//	wndProcOverlay = nullptr;
	//}
	//ImGui_ImplWin32_Shutdown();
	//ImGui::DestroyContext();
}
void OverlayIMGUI::Init(ID3D11Device1* pOrigDevice, ID3D11DeviceContext1* pOrigContext)
{
	//if (imgui_init)
	//{
	//	ImGui::PopStyleColor();
	//	ImGui_ImplDX11_Shutdown();
	//	ImGui_ImplWin32_Shutdown();
	//	ImGui::DestroyContext();
	//	scale = 0.0f;
	//}

	//ImGui::CreateContext();
	//ImGuiIO& io = ImGui::GetIO();

	/*if (G->BASE_PATH_OVERRIDE[0] != 0)
	{
		wcstombs(iniFilename, G->BASE_PATH_OVERRIDE, MAX_PATH);
		strcat(iniFilename, "imgui.ini");
		io.IniFilename = iniFilename;
	}*/
	//io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
	// Initialize Platform + Renderer backends (here: using imgui_impl_win32.cpp + imgui_impl_dx11.cpp)
	//ImGui_ImplWin32_Init(G->hWnd);
	//ImGui_ImplDX11_Init(pOrigDevice, pOrigContext);
	//imgui_init = true;

	// We are actively using the Device and Context, so we need to make
	// sure they do not get Released without us.  This happened in FFXIV.
	//
	// We do not hold a reference on the swap chain, as that would prevent
	// the swap chain from being released until the overlay is deleted, but
	// the overlay will not be deleted until the swap chain is released,
	// and since the overlay also holds references to the device and
	// context this would prevent everything from being released. So long
	// as the overlay exists we know the swap chain hasn't been released
	// yet, so this is safe.
	//
	// Alternatively, we could forgo holding pointers to these at all,
	// since we can always get access to the device and immediate context
	// via SwapChain->GetParent(ID3D11Device) and GetImmediateContext(),
	// but that would mean extra calls in a fast path.
	//
	// Note that the swap chain itself also holds references to these two
	// now, so this is technically unecessary, but since the overlay code
	// still accesses these it is more safer to leave this in place (more
	// resistant to code changes in the swap chain breaking this).
	//ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
}
ImColor OverlayIMGUI::logColour(LogColour colour)
{
	switch (colour)
	{
	case LogColour::LogInfo:
		return ImGui::Colors::LimeGreen;
	case LogColour::LogNotice:
		return ImGui::Colors::Orange;
	case LogColour::LogWarning:
		return ImGui::Colors::OrangeRed;
	case LogColour::LogDire:
		return ImGui::Colors::Red;
	};
}
ImFont* OverlayIMGUI::logFont(LogFont font)
{
	switch (font)
	{
	case LogFont::LogFontNotifications:
		return mFontNotifications.get();
	case LogFont::LogFontProfiling:
		return mFontProfiling.get();
	}
}
void OverlayIMGUI::__DrawOverlay(void)
{
	ImGui_ImplDX11_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGuiIO& io = ImGui::GetIO();
	io.DisplaySize = ImVec2(mViewportDimensions.x, mViewportDimensions.y);
	ImGui::NewFrame();
	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);  
	ImGui::Begin("Geo11", reinterpret_cast<bool*>(true), ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoInputs);
	ImGui::SetWindowPos(ImVec2(0, 0), ImGuiCond_Always);
	ImGui::SetWindowSize(ImVec2(mViewportDimensions.x, mViewportDimensions.y), ImGuiCond_Always);

	LayoutOverlay();

	ImGui::End();
	ImGui::PopStyleVar(3);

	ImGui::Render();
	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}
template<class _Overlay>
void Overlay::__DrawOverlay(void)
{
	mSpriteBatch->Begin();
	{
		wchar_t osdString[maxstring];
		Vector2 strSize;
		Vector2 textPosition;
		float y = 10.0f;

		if (G->hunting == HUNTING_MODE_ENABLED) {
			float _y = y;
			// Top of screen
			CreateShaderCountString(osdString);
			strSize = mFont->MeasureString(osdString);
			textPosition = Vector2(float(mOutputDimensions.x - strSize.x) / 2, y);
			DrawOutlinedString(mFont.get(), osdString, textPosition, DirectX::Colors::LimeGreen);
			if (G->show_fps_monitor)
				DrawFPS(&y);
			if (y == _y)     
				y += strSize.y + 5;
			DrawShaderInfoLines<Overlay>(&_y);

			// Bottom of screen
			reinterpret_cast<_Overlay*>(this)->CreateStereoInfoString(osdString);
			strSize = mFont->MeasureString(osdString);
			textPosition = Vector2(float(mOutputDimensions.x - strSize.x) / 2, float(mOutputDimensions.y - strSize.y - 10));
			DrawOutlinedString(mFont.get(), osdString, textPosition, DirectX::Colors::LimeGreen);
		}
		else if ((*G->show_stereo_params->get_pval()))
		{
			if (G->show_fps_monitor)
				DrawFPS(&y);

			// Bottom of screen
			reinterpret_cast<_Overlay*>(this)->CreateStereoInfoString(osdString);
			strSize = mFont->MeasureString(osdString);
			textPosition = Vector2(float(mOutputDimensions.x - strSize.x) / 2, float(mOutputDimensions.y - strSize.y - 10));

			DrawOutlinedString(mFont.get(), osdString, textPosition, DirectX::Colors::LimeGreen);
		}
		else {
			if (G->show_fps_monitor)
				DrawFPS(&y);
		}

		if (has_notice)
			DrawNotices<Overlay, Vector2>(&y);

		if (Profiling::mode != Profiling::Mode::NONE)
			DrawProfiling(&y);
	}
	mSpriteBatch->End();
}

Overlay3DMigoto::Overlay3DMigoto(HackerDevice* pDevice, HackerContext* pContext, IDXGISwapChain1* pSwapChain)
	: Overlay(pDevice, pContext, pSwapChain), state(_state(pContext->UAVSlotCount))
{
}

void Overlay3DMigoto::SaveState()
{
	memset(&state, 0, sizeof(state));
	state.om_state = OMState(mHackerContext->UAVSlotCount);
	save_om_state(mOrigContext, &state.om_state);
	state.RSNumViewPorts = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
	mOrigContext->RSGetViewports(&state.RSNumViewPorts, state.pViewPorts);

	mOrigContext->OMGetBlendState(&state.pBlendState, state.BlendFactor, &state.SampleMask);
	mOrigContext->OMGetDepthStencilState(&state.pDepthStencilState, &state.StencilRef);
	mOrigContext->RSGetState(&state.pRasterizerState);
	mOrigContext->PSGetSamplers(0, 1, state.samplers);
	mOrigContext->IAGetPrimitiveTopology(&state.topology);
	mOrigContext->IAGetInputLayout(&state.pInputLayout);
	mOrigContext->VSGetShader(&state.pVertexShader, state.pVSClassInstances, &state.VSNumClassInstances);
	mOrigContext->PSGetShader(&state.pPixelShader, state.pPSClassInstances, &state.PSNumClassInstances);
	mOrigContext->IAGetVertexBuffers(0, 1, state.pVertexBuffers, state.Strides, state.Offsets);
	mOrigContext->IAGetIndexBuffer(&state.IndexBuffer, &state.Format, &state.Offset);
	mOrigContext->VSGetConstantBuffers(0, 1, state.pVSConstantBuffers);
	mOrigContext->PSGetConstantBuffers(0, 1, state.pPSConstantBuffers);
	mOrigContext->PSGetShaderResources(0, 1, state.pShaderResourceViews);
}

void Overlay3DMigoto::RestoreState()
{
	unsigned i;

	restore_om_state(mOrigContext, &state.om_state);

	mOrigContext->RSSetViewports(state.RSNumViewPorts, state.pViewPorts);

	mOrigContext->OMSetBlendState(state.pBlendState, state.BlendFactor, state.SampleMask);
	if (state.pBlendState)
		state.pBlendState->Release();

	mOrigContext->OMSetDepthStencilState(state.pDepthStencilState, state.StencilRef);
	if (state.pDepthStencilState)
		state.pDepthStencilState->Release();

	mOrigContext->RSSetState(state.pRasterizerState);
	if (state.pRasterizerState)
		state.pRasterizerState->Release();

	mOrigContext->PSSetSamplers(0, 1, state.samplers);
	if (state.samplers[0])
		state.samplers[0]->Release();

	mOrigContext->IASetPrimitiveTopology(state.topology);

	mOrigContext->IASetInputLayout(state.pInputLayout);
	if (state.pInputLayout)
		state.pInputLayout->Release();

	mOrigContext->VSSetShader(state.pVertexShader, state.pVSClassInstances, state.VSNumClassInstances);
	if (state.pVertexShader)
		state.pVertexShader->Release();
	for (i = 0; i < state.VSNumClassInstances; i++)
		state.pVSClassInstances[i]->Release();

	mOrigContext->PSSetShader(state.pPixelShader, state.pPSClassInstances, state.PSNumClassInstances);
	if (state.pPixelShader)
		state.pPixelShader->Release();
	for (i = 0; i < state.PSNumClassInstances; i++)
		state.pPSClassInstances[i]->Release();

	mOrigContext->IASetVertexBuffers(0, 1, state.pVertexBuffers, state.Strides, state.Offsets);
	if (state.pVertexBuffers[0])
		state.pVertexBuffers[0]->Release();

	mOrigContext->IASetIndexBuffer(state.IndexBuffer, state.Format, state.Offset);
	if (state.IndexBuffer)
		state.IndexBuffer->Release();

	mOrigContext->VSSetConstantBuffers(0, 1, state.pVSConstantBuffers);
	if (state.pVSConstantBuffers[0])
		state.pVSConstantBuffers[0]->Release();

	mOrigContext->PSSetConstantBuffers(0, 1, state.pPSConstantBuffers);
	if (state.pPSConstantBuffers[0])
		state.pPSConstantBuffers[0]->Release();

	mOrigContext->PSSetShaderResources(0, 1, state.pShaderResourceViews);
	if (state.pShaderResourceViews[0])
		state.pShaderResourceViews[0]->Release();
}

OverlayDM1::OverlayDM1(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain)
	: OverlayDM<Overlay>(pDevice, pContext, pSwapChain)//, state(_state(pContext->UAVSlotCount))
{
}
//void Overlay::DrawOverlay()
//{
//	Overlay::DrawOverlay<Overlay>();
//}
void OverlayDM1::DrawOverlay()
{
	Overlay::DrawOverlay<OverlayDM1>();
}
//void OverlayIMGUI::DrawOverlay()
//{
//	OverlayIMGUI::DrawOverlay<OverlayIMGUI>();
//}

OverlayDMIMGUI::OverlayDMIMGUI(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain)
	: OverlayDM<OverlayIMGUI>(pDevice, pContext, pSwapChain)
{
}

void OverlayDMIMGUI::DrawOverlay()
{
	OverlayIMGUI::DrawOverlay<OverlayDMIMGUI>();
}
OverlayDMIMGUITruGame::OverlayDMIMGUITruGame(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain)
	: OverlayDM<OverlayIMGUITruGame>(pDevice, pContext, pSwapChain)
{
}

void OverlayDMIMGUITruGame::DrawOverlay()
{
	if (!(*G->show_stereo_params->get_pval()))
	{
		G->osd_override_cursor = false;
		if (real_GetCursor() == mOSDCursor)
			SetCurrentCursor();
	}
	OverlayIMGUI::DrawOverlay<OverlayDMIMGUITruGame>();
}

HRESULT OverlayDMIMGUITruGame::InitDrawState()
{
	mOutputDimensions = DirectX::XMUINT2(mHackerDeviceDM->GetHackerSwapChain()->mActualBBWidth, mHackerDeviceDM->GetHackerSwapChain()->mActualBBHeight);
	if (G->stereo_osd) {
		mViewportDimensions = DirectX::XMUINT2(mOutputDimensions.x * 2, mOutputDimensions.y);
		mOrigContext->OMSetRenderTargets(1, &mHackerDeviceDM->GetHackerSwapChain()->mOverlayRTVLeft, NULL);
		D3D11_VIEWPORT openView = CD3D11_VIEWPORT(0.0, 0.0, float(mOutputDimensions.x * 2), float(mOutputDimensions.y));
		mOrigContext->RSSetViewports(1, &openView);
	}
	else
		mViewportDimensions = DirectX::XMUINT2(mOutputDimensions.x, mOutputDimensions.y);
	
	return S_OK;
}

void OverlayDMIMGUITruGame::_DrawOverlay(void)
{
	if (imgui_init)
		wndProcOverlay = this;
	__DrawOverlay();
}
//ImVec2 OverlayDoubleWidthOutputIMGUI::OffsetCoords(ImVec2 pos)
//{
//	return ImVec2(ceil(coord_x_offset + (pos.x * scale)), ceil(pos.y* scale));
//}
//template<class O>
//OverlayDM3DV<O>::OverlayDM3DV(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain)
//	: O(pDevice, pContext, pSwapChain)
//{
//}
//template<class O>
//void OverlayDM3DV<O>::DrawOverlay()
//{
//	Profiling::State profiling_state;
//	HRESULT hr;
//
//	if (!G->show_stereo_params && !G->show_fps_monitor && G->hunting != HUNTING_MODE_ENABLED && !has_notice && Profiling::mode == Profiling::Mode::NONE)
//		return;
//
//	if (Profiling::mode == Profiling::Mode::SUMMARY)
//		Profiling::start(&profiling_state);
//
//	// Since some games did not like having us change their drawing state from
//	// SpriteBatch, we now save and restore all state information for the GPU
//	// around our drawing.  
//	reinterpret_cast<O*>(this)->SaveState();
//	{
//		hr = reinterpret_cast<O*>(this)->InitDrawState();
//		if (FAILED(hr))
//			goto end;
//
//		reinterpret_cast<O*>(this)->__DrawOverlay<O>();
//	}
//end:
//	if (Profiling::mode == Profiling::Mode::SUMMARY)
//		Profiling::end(&profiling_state, &Profiling::overlay_overhead);
//}
//void OverlayDM3DV<OverlayDMIMGUI>::DrawOverlay()
//{
//
//	Profiling::State profiling_state;
//	HRESULT hr;
//
//	if (!G->show_stereo_params && !G->show_fps_monitor && G->hunting != HUNTING_MODE_ENABLED && !has_notice && Profiling::mode == Profiling::Mode::NONE)
//		return;
//
//	if (Profiling::mode == Profiling::Mode::SUMMARY)
//		Profiling::start(&profiling_state);
// 
//	hr = reinterpret_cast<OverlayDMIMGUI*>(this)->InitDrawState();
//	if (FAILED(hr))
//		goto end;
//
//	if (scale != mOutputDimensions.y / 2160.0f) {
//		scale = mOutputDimensions.y / 2160.0f;
//		ImGui_ImplDX11_InvalidateDeviceObjects();
//		CreateFonts();
//		ImGui_ImplDX11_CreateDeviceObjects();
//	}
//
//	reinterpret_cast<OverlayDMIMGUI*>(this)->__DrawOverlay();
//end:
//	if (Profiling::mode == Profiling::Mode::SUMMARY)
//		Profiling::end(&profiling_state, &Profiling::overlay_overhead);
//
//}
//template<class O>
//void OverlayDM3DV<O>::DrawOverlayRight()
//{
//	Profiling::State profiling_state;
//	HRESULT hr;
//
//	if (!G->show_stereo_params && !G->show_fps_monitor && G->hunting != HUNTING_MODE_ENABLED && !has_notice && Profiling::mode == Profiling::Mode::NONE)
//		return;
//
//	if (Profiling::mode == Profiling::Mode::SUMMARY)
//		Profiling::start(&profiling_state);
//
//	reinterpret_cast<O*>(this)->__DrawOverlay<O>();
//
//fail_restore:
//	reinterpret_cast<O*>(this)->RestoreState();
//
//	reinterpret_cast<O*>(this)->PostDrawOverlay();
//
//	if (Profiling::mode == Profiling::Mode::SUMMARY)
//		Profiling::end(&profiling_state, &Profiling::overlay_overhead);
//}
//void OverlayDM3DV<OverlayDMIMGUI>::DrawOverlayRight()
//{
//	Profiling::State profiling_state;
//	HRESULT hr;
//
//	if (!G->show_stereo_params && !G->show_fps_monitor && G->hunting != HUNTING_MODE_ENABLED && !has_notice && Profiling::mode == Profiling::Mode::NONE)
//		return;
//
//	if (Profiling::mode == Profiling::Mode::SUMMARY)
//		Profiling::start(&profiling_state);
//
//	__DrawOverlay();
//
//fail_restore:
//
//	PostDrawOverlay();
//
//	if (Profiling::mode == Profiling::Mode::SUMMARY)
//		Profiling::end(&profiling_state, &Profiling::overlay_overhead);
//}
//OverlayDM13DV::OverlayDM13DV(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain)
//	: OverlayDM3DV<OverlayDM1>(pDevice, pContext ,pSwapChain)
//{
//}
//
//OverlayDMIMGUI3DV::OverlayDMIMGUI3DV(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain)
//	: OverlayDM3DV<OverlayDMIMGUI>(pDevice, pContext, pSwapChain)
//{
//}
//template<class O>
//OverlayDoubleWidthOutput<O>::OverlayDoubleWidthOutput(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain)
//	: OverlayDM<O>(pDevice, pContext, pSwapChain)
//{
//}
//template<class O>
//void OverlayDoubleWidthOutput<O>::_DrawOverlay(void)
//{
//	OverlayDM<O>::__DrawOverlay();
//	coord_x_offset = mOutputDimensions.xmout
//	OverlayDM<O>::__DrawOverlay();
//}
//
//template<class O>
//HRESULT OverlayDoubleWidthOutput<O>::InitDrawState()
//{
//	mOutputDimensions = DirectX::XMUINT2(mHackerDeviceDM->GetHackerSwapChain()->mActualBBWidth, mHackerDeviceDM->GetHackerSwapChain()->mActualBBHeight);
//	mViewportDimensions = DirectX::XMUINT2(mOutputDimensions.x * 2, mOutputDimensions.y);
//	mOrigContext->OMSetRenderTargets(1, &mHackerDeviceDM->mOverlayRTVLeft, NULL);
//	D3D11_VIEWPORT openView = CD3D11_VIEWPORT(0.0, 0.0, float(mOutputDimensions.x * 2), float(mOutputDimensions.y));
//	mOrigContext->RSSetViewports(1, &openView);
//	return S_OK;
//}
//
//OverlayDoubleWidthOutputIMGUI::OverlayDoubleWidthOutputIMGUI(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain)
//	: OverlayDoubleWidthOutput<OverlayIMGUI>(pDevice, pContext, pSwapChain)
//{
//}

//ImVec2 OverlayDoubleWidthOutputIMGUI::ScaleCoords(ImVec2 pos)
//{
//	ImVec2(coord_x_offset + (pos.x * scaleX), pos.y * scaleY);
//}
