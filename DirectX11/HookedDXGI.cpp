// Object			OS				DXGI version	Feature level
// IDXGIFactory		Win7			1.0				11.0
// IDXGIFactory1	Win7			1.0				11.0
// IDXGIFactory2	Platform update	1.2				11.1
// IDXGIFactory3	Win8.1			1.3
// IDXGIFactory4					1.4
// IDXGIFactory5					1.5
//
// IDXGISwapChain	Win7			1.0				11.0
// IDXGISwapChain1	Platform update	1.2				11.1
// IDXGISwapChain2	Win8.1			1.3
// IDXGISwapChain3	Win10			1.4
// IDXGISwapChain4					1.5

#include <d3d11_1.h>

#include "HookedDXGI.h"
#include "HackerDXGI.h"

#include "DLLMainHook.h"
#include "log.h"
#include "util.h"
#include "D3D11Wrapper.h"

#include <d3d9.h>
#include "FrameAnalysis.h"

#include "cursor.h"
//#include <mfapi.h>


// This class is for a different approach than the wrapping of the system objects
// like we do with ID3D11Device for example.  When we wrap a COM object like that,
// it's not a real C++ object, and consequently cannot use the superclass normally,
// and requires boilerplate call-throughs for every interface to the object.  We
// may only care about a 5 calls, but we have to wrap all 150 calls. 
//
// Rather than do that with DXGI, this approach will be to singly hook the calls we
// are interested in, using the Nektra In-Proc hooking.  We'll still create
// objects for encapsulation where necessary, by returning HackerDXGIFactory1
// and HackerDXGIFactory2 when platform_update is set.  We won't ever return
// HackerDXGIFactory because the minimum on Win7 is IDXGIFactory1.
//
// For our hooks:
// It is worth noting, since it took me 3 days to figure it out, than even though
// they are defined C style, that we must use STDMETHODCALLTYPE (or__stdcall) 
// because otherwise the stack is broken by the different calling conventions.
//
// In normal method calls, the 'this' parameter is implicitly added.  Since we are
// using the C style dxgi interface though, we are declaring these routines differently.
//
// Since we want to allow reentrancy for the calls, we need to use the returned
// fnOrig* to call the original, instead of the alternate approach offered by
// Deviare.

#ifdef NTDDI_WIN10
// 3DMigoto was built with the Win 10 SDK (vs2015 branch) - we can use the
// 11On12 compatibility mode to enable some 3DMigoto functionality on DX12 to
// get the overlay working and display a warning. This won't be enough to
// enable hunting or replace shaders or anything, and the only noteworthy call
// from the game we will be intercepting is Present().
#include <d3d11on12.h>

static HackerDevice* prepare_devices_for_dx12_warning(IUnknown *unknown_device)
{
	ID3D12CommandQueue *d3d12_queue = NULL;
	ID3D12Device *d3d12_device = NULL;
	ID3D11Device *d3d11_device = NULL;
	ID3D11DeviceContext *d3d11_context = NULL;
	HackerDevice *dev_wrap = NULL;
	HackerContext *context_wrap = NULL;
	HRESULT hr;

	if (FAILED(unknown_device->QueryInterface(IID_ID3D12CommandQueue, (void**)&d3d12_queue)))
		goto out;

	LogInfo("Preparing to enable D3D11On12 compatibility mode for overlay...\n");

	if (FAILED(d3d12_queue->GetDevice(IID_ID3D12Device, (void**)&d3d12_device)))
		goto out;

	LogInfo(" ID3D12Device: %p\n", d3d12_device);

	// If you need the debug layer, force it in dxcpl.exe instead of here,
	// since we won't have enabled it on the D3D12 device, and doing so now
	// would reset it. If the game has used the flag to prevent the control
	// panel's registry key override we'd need to go to more heroics.
	hr = (*_D3D11On12CreateDevice)(d3d12_device,
			0, /* flags */
			NULL, 0, /* feature levels */
			(IUnknown**)&d3d12_queue,
			1, /* num queues */
			0, /* node mask */
			&d3d11_device, &d3d11_context, NULL);
	if (FAILED(hr)) {
		LogInfo("D3D11On12CreateDevice failed: 0x%x\n", hr);
		goto out;
	}

	LogInfo(" ID3D11Device: %p\n", d3d11_device);
	LogInfo(" ID3D11DeviceContext: %p\n", d3d11_context);

	/*if (G->gForceStereo == 2)
	{
		HackerDeviceDirectMode *dev_wrap_dm = new HackerDeviceDirectMode((ID3D11Device1*)d3d11_device, (ID3D11DeviceContext1*)d3d11_context, D3D11_1_UAV_SLOT_COUNT);
		HackerContextDirectMode *context_wrap_dm = HackerContextFactoryDM((ID3D11Device1*)d3d11_device, (ID3D11DeviceContext1*)d3d11_context, D3D11_1_UAV_SLOT_COUNT);

		LogInfo(" HackerDevice: %p\n", dev_wrap_dm);
		LogInfo(" HackerContext: %p\n", context_wrap_dm);

		dev_wrap_dm->SetHackerContext(context_wrap_dm);
		context_wrap_dm->SetHackerDevice(dev_wrap_dm);
		dev_wrap_dm->Create3DMigotoResources();
		context_wrap_dm->Bind3DMigotoResources();

		dev_wrap = dev_wrap_dm;
		context_wrap = context_wrap_dm;
	}
	else {*/
		dev_wrap = new HackerDevice((ID3D11Device1*)d3d11_device, (ID3D11DeviceContext1*)d3d11_context, D3D11_1_UAV_SLOT_COUNT);
		context_wrap = HackerContextFactory((ID3D11Device1*)d3d11_device, (ID3D11DeviceContext1*)d3d11_context, D3D11_1_UAV_SLOT_COUNT);

		LogInfo(" HackerDevice: %p\n", dev_wrap);
		LogInfo(" HackerContext: %p\n", context_wrap);

		dev_wrap->SetHackerContext(context_wrap);
		context_wrap->SetHackerDevice(dev_wrap);
		dev_wrap->Create3DMigotoResources();
		context_wrap->Bind3DMigotoResources();
	//}
	// We're going to intentionally leak the D3D11 objects, because we have
	// nothing to manage the reference to them and keep them alive - the
	// Hacker wrappers don't, because they expect the game to.

out:
	if (d3d12_device)
		d3d12_device->Release();
	if (d3d12_queue)
		d3d12_queue->Release();

	return dev_wrap;
}

#else

static HackerDevice* prepare_devices_for_dx12_warning(IUnknown *unknown_device)
{
	return NULL;
}

#endif

// Takes an IUnknown device and finds the corresponding HackerDevice and
// DirectX device interfaces. The passed in IUnknown may be modified to point
// to the real DirectX device so ensure that it will be safe to pass to the
// original CreateSwapChain call.
static HackerDevice* sort_out_swap_chain_device_mess(IUnknown **device)
{
	HackerDevice *hackerDevice;

	// pDevice could be one of several different things:
	// - It could be a HackerDevice, if the game called CreateSwapChain()
	//   with the HackerDevice we returned from CreateDevice().
	// - It could be the original ID3D11Device if we have hooking enabled,
	//   as this has hooks to call into our code instead of being wrapped.
	// - It could be an IDXGIDevice if the game is being tricky (e.g. UE4
	//   finds this from QueryInterface on the ID3D11Device). This is
	//   legal, as an IDXGIDevice is just an interface to a D3D Device,
	//   same as ID3D11Device is an interface to a D3D Device.
	// - Since we have hooked this function, CreateDeviceAndSwapChain()
	//   could also call in here straight from the real d3d11.dll with an
	//   ID3D11Device that we haven't seen or wrapped yet. We avoid this
	//   case by re-implementing CreateDeviceAndSwapChain() ourselves, so
	//   now we will get a HackerDevice in that case.
	// - It could be an ID3D10Device
	// - It could be an ID3D12CommandQueue
	// - It could be some other thing we haven't heard of yet
	//
	// We call lookup_hacker_device to look it up from the IUnknown,
	// relying on COM's guarantee that IUnknown will match for different
	// interfaces to the same object, and noting that this call will bump
	// the refcount on hackerDevice:
	hackerDevice = lookup_hacker_device(*device);
	if (hackerDevice) {
		// Ensure that pDevice points to the real DX device before
		// passing it into DX for safety. We can probably get away
		// without this since it's an IUnknown and DX will have to
		// QueryInterface() it, but let's not tempt fate:
		*device = (hackerDevice)->GetPossiblyHookedOrigDevice1();
	} else {
		LogInfo("WARNING: Could not locate HackerDevice for %p\n", *device);
		analyse_iunknown(*device);

		if (check_interface_supported(*device, IID_ID3D11Device)) {
			// If we do end up in another situation where we are
			// seeing a device for the first time (like
			// CreateDeviceAndSwapChain calling back into us), we
			// could consider creating our HackerDevice here. But
			// for now we aren't expecting this to happen, so treat
			// it as fatal if it does.
			//
			// D3D11On12CreateDevice() could possibly lead us here,
			// depending on how that works.
			LogInfo("BUG: Unwrapped ID3D11Device!\n");
			DoubleBeepExit();
		}

		LogInfo("FATAL: Unsupported DirectX Version!\n");

		// Normally we flush the log file on the Present() call, but if
		// we didn't wrap the swap chain that will probably never
		// happen. Flush it now to ensure the above message shows up so
		// we know why:
		fflush(LogFile);

		// The swap chain is being created with a device that does NOT
		// support the DX11 API. 3DMigoto is probably doomed to fail at
		// this point, unless the game is about to retry with a
		// different device. Maybe we are better off just doing a
		// DoubleBeepExit(), but let's try to make sure we at least
		// don't crash things, which may be important if an application
		// uses mixed APIs for some reason - I've certainly seen the
		// Origin overlay try to init every DX version under the sun,
		// though I don't think it actually tried creating swap chains
		// for them. Still issue an audible warning as a hint at what
		// has happened:
		hackerDevice = prepare_devices_for_dx12_warning(*device);
		if (hackerDevice)
			LogOverlayW(LOG_DIRE, L"3DMigoto does not support DirectX 12\nPlease set the game to use DirectX 11\n");
		else
			BeepProfileFail();
	}

	return hackerDevice;
}
void ForceDisplayMode(DXGI_MODE_DESC* BufferDesc)
{
	// Historically we have only forced the refresh rate when full-screen.
// I don't know if we ever had a good reason for that, but it
// complicates forcing the refresh rate in games that start windowed
// and later switch to full screen, so now forcing it unconditionally
// to see how that goes. Helps Unity games work with 3D TV Play.
//
// UE4 does SetFullscreenState -> ResizeBuffers -> ResizeTarget
// Unity does ResizeTarget -> SetFullscreenState -> ResizeBuffers
	if (G->SCREEN_REFRESH >= 0)
	{
		// FIXME: This may disable flipping (and use blitting instead)
		// if the forced numerator and denominator does not exactly
		// match a mode enumerated on the output. e.g. We would force
		// 60Hz as 60/1, but the display might actually use 60000/1001
		// for 60Hz and we would lose flipping and degrade performance.
		BufferDesc->RefreshRate.Numerator = G->SCREEN_REFRESH;
		BufferDesc->RefreshRate.Denominator = 1;
		LogInfo("->Forcing refresh rate to = %f\n",
			(float)BufferDesc->RefreshRate.Numerator / (float)BufferDesc->RefreshRate.Denominator);
	}
	if (G->SCREEN_UPSCALING > 0)
	{
		if (G->SCREEN_WIDTH >= 0)
		{
			BufferDesc->Width = G->SCREEN_WIDTH;
			LogInfo("->Forcing Width to = %d\n", BufferDesc->Width);
		}
		if (G->SCREEN_HEIGHT >= 0)
		{
			BufferDesc->Height = G->SCREEN_HEIGHT;
			LogInfo("->Forcing Height to = %d\n", BufferDesc->Height);
		}
	}
}

void ForceDisplayMode(DXGI_SWAP_CHAIN_DESC* pDesc)
{
	// Historically we have only forced the refresh rate when full-screen.
	// I don't know if we ever had a good reason for that, but it
	// complicates forcing the refresh rate in games that start windowed
	// and later switch to full screen, so now forcing it unconditionally
	// to see how that goes. Helps Unity games work with 3D TV Play.
	//
	// UE4 does SetFullscreenState -> ResizeBuffers -> ResizeTarget
	// Unity does ResizeTarget -> SetFullscreenState -> ResizeBuffers
	if (G->SCREEN_REFRESH >= 0)
	{
		// FIXME: This may disable flipping (and use blitting instead)
		// if the forced numerator and denominator does not exactly
		// match a mode enumerated on the output. e.g. We would force
		// 60Hz as 60/1, but the display might actually use 60000/1001
		// for 60Hz and we would lose flipping and degrade performance.
		pDesc->BufferDesc.RefreshRate.Numerator = G->SCREEN_REFRESH;
		pDesc->BufferDesc.RefreshRate.Denominator = 1;
		LogInfo("->Forcing refresh rate to = %f\n",
			(float)pDesc->BufferDesc.RefreshRate.Numerator / (float)pDesc->BufferDesc.RefreshRate.Denominator);
	}
	if (G->SCREEN_UPSCALING > 0)
	{
		if (G->SCREEN_WIDTH >= 0)
		{
			pDesc->BufferDesc.Width = G->SCREEN_WIDTH;
			LogInfo("->Forcing Width to = %d\n", pDesc->BufferDesc.Width);
		}
		if (G->SCREEN_HEIGHT >= 0)
		{
			pDesc->BufferDesc.Height = G->SCREEN_HEIGHT;
			LogInfo("->Forcing Height to = %d\n", pDesc->BufferDesc.Height);
		}
	}
}
// -----------------------------------------------------------------------------
// This tweaks the parameters passed to the real CreateSwapChain, to change behavior.
// These global parameters come originally from the d3dx.ini, so the user can
// change them.
//
// There is now also ForceDisplayParams1 which has some overlap.

static void ForceDisplayParams(DXGI_SWAP_CHAIN_DESC *pDesc)
{
	if (pDesc == NULL)
		return;

	LogInfo("     Windowed = %d\n", pDesc->Windowed);
	LogInfo("     Width = %d\n", pDesc->BufferDesc.Width);
	LogInfo("     Height = %d\n", pDesc->BufferDesc.Height);
	LogInfo("     Refresh rate = %f\n",
		(float)pDesc->BufferDesc.RefreshRate.Numerator / (float)pDesc->BufferDesc.RefreshRate.Denominator);
	LogInfo("     BufferCount = %d\n", pDesc->BufferCount);
	LogInfo("     SwapEffect = %d\n", pDesc->SwapEffect);
	LogInfo("     Flags = 0x%x\n", pDesc->Flags);

	if (G->SCREEN_UPSCALING > 0) {
		// For the upscaling case, fullscreen has to be set after swap chain is created
		pDesc->Windowed = true;
		pDesc->BufferDesc.Scaling = DXGI_MODE_SCALING::DXGI_MODE_SCALING_UNSPECIFIED;
	}
	else if (G->SCREEN_FULLSCREEN > 0)
	{
		pDesc->Windowed = false;
		LogInfo("->Forcing Windowed to = %d\n", pDesc->Windowed);
	}
	if (G->SCREEN_UPSCALING > 0)
	{
		if (!fOrigWndProc)
			fOrigWndProc = (WNDPROC)real_GetWindowLongPtrW(G->hWnd, GWLP_WNDPROC);
		SetWindowLongPtr(G->hWnd, GWLP_WNDPROC, (LONG_PTR)DefWindowProc);
		//get_tls()->bypass_orig_wndproc = true;
		GetWindowRgn(G->hWnd, G->GAME_WINDOW_REGION);
		SetWindowPos(G->hWnd, NULL, 0, 0, G->SCREEN_WIDTH, G->SCREEN_HEIGHT, SWP_FRAMECHANGED | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_NOSENDCHANGING);
		SetWindowRgn(G->hWnd, NULL, TRUE);
		//get_tls()->bypass_orig_wndproc = false;
		SetWindowLongPtr(G->hWnd, GWLP_WNDPROC, (LONG_PTR)fProxyWndProc);
		// We install this hook on demand to avoid any possible
		// issues with hooking the call when we don't need it:
		// Unconfirmed, but possibly related to:
		// https://forums.geforce.com/default/topic/685657/3d-vision/3dmigoto-now-open-source-/post/4801159/#4801159

		InstallWindowPosHooks();
	}
	else if (G->SCREEN_FULLSCREEN == 2)
		InstallWindowPosHooks();

	ForceDisplayMode(pDesc);
}

// Different variant for the CreateSwapChainForHwnd.
//
// We absolutely need the force full screen in order to enable 3D.  
// Batman Telltale needs this.
// The rest of the variants are less clear.

static void ForceDisplayParams1(DXGI_SWAP_CHAIN_DESC1 *pDesc, DXGI_SWAP_CHAIN_FULLSCREEN_DESC *pFullscreenDesc)
{
	if (pFullscreenDesc) {
		LogInfo("     Windowed = %d\n", pFullscreenDesc->Windowed);
		LogInfo("     Refresh rate = %f\n",
			(float)pFullscreenDesc->RefreshRate.Numerator / (float)pFullscreenDesc->RefreshRate.Denominator);
		if (G->SCREEN_UPSCALING > 0) {
			// For the upscaling case, fullscreen has to be set after swap chain is created
			pFullscreenDesc->Windowed = true;
			pFullscreenDesc->Scaling = DXGI_MODE_SCALING::DXGI_MODE_SCALING_UNSPECIFIED;
		}
		else if(G->SCREEN_FULLSCREEN > 0)
		{
			pFullscreenDesc->Windowed = false;
			LogInfo("->Forcing Windowed to = %d\n", pFullscreenDesc->Windowed);
		}

		if (G->SCREEN_REFRESH >= 0)
		{
			// Historically we have only forced the refresh rate when full-screen.
			// I don't know if we ever had a good reason for that, but it
			// complicates forcing the refresh rate in games that start windowed
			// and later switch to full screen, so now forcing it unconditionally
			// to see how that goes. Helps Unity games work with 3D TV Play.
			//
			// UE4 does SetFullscreenState -> ResizeBuffers -> ResizeTarget
			// Unity does ResizeTarget -> SetFullscreenState -> ResizeBuffers
			pFullscreenDesc->RefreshRate.Numerator = G->SCREEN_REFRESH;
			pFullscreenDesc->RefreshRate.Denominator = 1;
			LogInfo("->Forcing refresh rate to = %f\n",
				(float)pFullscreenDesc->RefreshRate.Numerator / (float)pFullscreenDesc->RefreshRate.Denominator);
		}
	}
	if (G->SCREEN_UPSCALING > 0)
	{
		if (!fOrigWndProc)
			fOrigWndProc = (WNDPROC)real_GetWindowLongPtrW(G->hWnd, GWLP_WNDPROC);
		SetWindowLongPtr(G->hWnd, GWLP_WNDPROC, (LONG_PTR)DefWindowProc);
		//get_tls()->bypass_orig_wndproc = true;
		GetWindowRgn(G->hWnd, G->GAME_WINDOW_REGION);
		SetWindowPos(G->hWnd, NULL, 0, 0, G->SCREEN_WIDTH, G->SCREEN_HEIGHT, SWP_FRAMECHANGED | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_NOSENDCHANGING);
		SetWindowRgn(G->hWnd, NULL, TRUE);
		//get_tls()->bypass_orig_wndproc = false;
		SetWindowLongPtr(G->hWnd, GWLP_WNDPROC, (LONG_PTR)fProxyWndProc);
		// We install this hook on demand to avoid any possible
		// issues with hooking the call when we don't need it:
		// Unconfirmed, but possibly related to:

		// https://forums.geforce.com/default/topic/685657/3d-vision/3dmigoto-now-open-source-/post/4801159/#4801159

		InstallWindowPosHooks();
	}else if (G->SCREEN_FULLSCREEN == 2)
		InstallWindowPosHooks();

	if (pDesc)
	{
		LogInfo("     Width = %d\n", pDesc->Width);
		LogInfo("     Height = %d\n", pDesc->Height);
		LogInfo("     BufferCount = %d\n", pDesc->BufferCount);
		LogInfo("     SwapEffect = %d\n", pDesc->SwapEffect);
		LogInfo("     Flags = 0x%x\n", pDesc->Flags);
		if (G->SCREEN_UPSCALING > 0)
		{
			pDesc->Scaling = DXGI_SCALING::DXGI_SCALING_NONE;
			if (G->SCREEN_WIDTH > 0)
			{
				pDesc->Width = G->SCREEN_WIDTH;
				LogInfo("->Forcing Width to = %d\n", pDesc->Width);
			}
			if (G->SCREEN_HEIGHT > 0)
			{
				pDesc->Height = G->SCREEN_HEIGHT;
				LogInfo("->Forcing Height to = %d\n", pDesc->Height);
			}
		}
	}
}

// If we ever restored D3D11CreateDeviceAndSwapChain to call through to the
// original it would need to call these two functions that have been refactored
// out of CreateSwapChain. The factory 2 variants have their own override /
// wrap helpers refactored out for now, because there are a few small
// differences between the two, and we currently lack upscaling on the factory
// 2 variants - we could likely go further and share more code if we wanted
// though.
//bool format_support_type_uav(DXGI_FORMAT format)
//{
//	switch (format)
//	{
//	case DXGI_FORMAT_R32G32B32A32_FLOAT:
//	case DXGI_FORMAT_R32G32B32A32_UINT:
//	case DXGI_FORMAT_R32G32B32A32_SINT:
//	case DXGI_FORMAT_R16G16B16A16_FLOAT:
//	case DXGI_FORMAT_R16G16B16A16_UNORM:
//	case DXGI_FORMAT_R16G16B16A16_UINT:
//	case DXGI_FORMAT_R16G16B16A16_SNORM:
//	case DXGI_FORMAT_R16G16B16A16_SINT:
//	case DXGI_FORMAT_R32G32_FLOAT:
//	case DXGI_FORMAT_R32G32_UINT:
//	case DXGI_FORMAT_R32G32_SINT:
//	case DXGI_FORMAT_R10G10B10A2_UNORM:
//	case DXGI_FORMAT_R10G10B10A2_UINT:
//	case DXGI_FORMAT_R11G11B10_FLOAT:
//	case DXGI_FORMAT_R8G8B8A8_UNORM:
//	case DXGI_FORMAT_R8G8B8A8_UINT:
//	case DXGI_FORMAT_R8G8B8A8_SNORM:
//	case DXGI_FORMAT_R8G8B8A8_SINT:
//	case DXGI_FORMAT_R16G16_FLOAT:
//	case DXGI_FORMAT_R16G16_UNORM:
//	case DXGI_FORMAT_R16G16_UINT:
//	case DXGI_FORMAT_R16G16_SNORM:
//	case DXGI_FORMAT_R16G16_SINT:
//	case DXGI_FORMAT_R32_FLOAT:
//	case DXGI_FORMAT_R32_UINT:
//	case DXGI_FORMAT_R32_SINT:
//	case DXGI_FORMAT_R8G8_UNORM:
//	case DXGI_FORMAT_R8G8_UINT:
//	case DXGI_FORMAT_R8G8_SNORM:
//	case DXGI_FORMAT_R8G8_SINT:
//	case DXGI_FORMAT_R16_FLOAT:
//	case DXGI_FORMAT_R16_UNORM:
//	case DXGI_FORMAT_R16_UINT:
//	case DXGI_FORMAT_R16_SNORM:
//	case DXGI_FORMAT_R16_SINT:
//	case DXGI_FORMAT_R8_UNORM:
//	case DXGI_FORMAT_R8_UINT:
//	case DXGI_FORMAT_R8_SNORM:
//	case DXGI_FORMAT_R8_SINT:
//		return true;
//	default:
//		return false;
//	}
//}
void override_swap_chain(DXGI_SWAP_CHAIN_DESC *pDesc, DXGI_SWAP_CHAIN_DESC *origSwapChainDesc, ID3D11Device *pDevice, bool dm)
{
	get_tls()->upscaling_hooks_armed = false;
	if (pDesc == nullptr)
		return;

	// Save window handle so we can translate mouse coordinates to the window:
	G->hWnd = pDesc->OutputWindow;
	RECT rect;
	real_GetClientRect(G->hWnd, &rect);
	UINT actualWidth = (pDesc && pDesc->BufferDesc.Width) ? pDesc->BufferDesc.Width : rect.right - rect.left;
	UINT actualHeight = (pDesc && pDesc->BufferDesc.Height) ? pDesc->BufferDesc.Height : rect.bottom - rect.top;

	if (pDesc->Flags & DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH)
	{
		G->GAME_CLIENTRECT_WIDTH = actualWidth;
		G->GAME_CLIENTRECT_HEIGHT = actualHeight;
	}
	else {
		G->GAME_CLIENTRECT_WIDTH = rect.right - rect.left;
		G->GAME_CLIENTRECT_HEIGHT = rect.bottom - rect.top;
	}
	
	WINDOWINFO wi;
	real_GetWindowInfo(G->hWnd, &wi);

	G->WINDOWED_GAME_WINDOW_LEFT = wi.rcWindow.left;
	G->WINDOWED_GAME_WINDOW_TOP = wi.rcWindow.top;

	//G->WINDOWED_GAME_WINDOW_STYLE = wi.dwStyle;
	//G->WINDOWED_GAME_WINDOW_STYLEEX = wi.dwExStyle;

	//G->GAME_WINDOW_STYLE = wi.dwStyle;
	//G->GAME_WINDOW_STYLEEX = wi.dwExStyle;
	//G->window_style_known = G->GAME_WINDOW_STYLE != 0;
	//G->window_styleex_known = G->GAME_WINDOW_STYLEEX != 0;

	if (origSwapChainDesc->Windowed)
	{
		G->GAME_WINDOW_LEFT = G->WINDOWED_GAME_WINDOW_LEFT;
		G->GAME_WINDOW_TOP = G->WINDOWED_GAME_WINDOW_TOP;
		G->GAME_WINDOW_WIDTH = G->GAME_CLIENTRECT_WIDTH + (wi.rcClient.left - wi.rcWindow.left) + (wi.rcWindow.right - wi.rcClient.right);
		G->GAME_WINDOW_HEIGHT = G->GAME_CLIENTRECT_HEIGHT + (wi.rcClient.top - wi.rcWindow.top) + (wi.rcWindow.bottom - wi.rcClient.bottom);
		//G->GAME_CLIENTRECT_LEFT = G->WINDOWED_GAME_CLIENTRECT_LEFT;
		//G->GAME_CLIENTRECT_TOP = G->WINDOWED_GAME_CLIENTRECT_TOP;

		G->GAME_CLIENTRECT_LEFT = wi.rcClient.left - wi.rcWindow.left;
		G->GAME_CLIENTRECT_TOP = wi.rcClient.top - wi.rcWindow.top;
		G->GAME_CLIENTRECT_RIGHT = wi.rcWindow.right - wi.rcClient.right;
		G->GAME_CLIENTRECT_BOTTOM = wi.rcWindow.bottom - wi.rcClient.bottom;
	}
	else {
		G->GAME_WINDOW_LEFT = 0;
		G->GAME_WINDOW_TOP = 0;
		G->GAME_WINDOW_WIDTH = G->GAME_CLIENTRECT_WIDTH;
		G->GAME_WINDOW_HEIGHT = G->GAME_CLIENTRECT_HEIGHT;
		G->GAME_CLIENTRECT_LEFT = 0;
		G->GAME_CLIENTRECT_TOP = 0;
		G->GAME_CLIENTRECT_RIGHT = 0;
		G->GAME_CLIENTRECT_BOTTOM = 0;

		G->WINDOWED_GAME_WINDOW_STYLE = wi.dwStyle;
		G->WINDOWED_GAME_WINDOW_STYLEEX = wi.dwExStyle;
	}
	InternalDimensionsSet();
	if ((G->mResolutionInfo.width <= 0 || G->mResolutionInfo.height <= 0) || heuristic_could_be_possible_resolution(actualWidth, actualHeight))
	{
		if (G->mResolutionInfo.from == GetResolutionFrom::SWAP_CHAIN)
		{
			// TODO: Use a helper class to track *all* different resolutions
			G->mResolutionInfo.width = actualWidth;
			G->mResolutionInfo.height = actualHeight;
			LogInfo("  Got resolution from swap chain: %ix%i\n",
				G->mResolutionInfo.width, G->mResolutionInfo.height);
		}
		else if (G->mResolutionInfo.from == GetResolutionFrom::LARGE_2D_DEPTH_STENCIL_IF_SWAP_CHAIN_NATIVE)
		{
			G->mResolutionInfo.lastSeenSwapChainWidth = actualWidth;
			G->mResolutionInfo.lastSeenSwapChainHeight = actualHeight;
		}
	}

	// Copy input swap chain desc in case it's modified
	memcpy(origSwapChainDesc, pDesc, sizeof(DXGI_SWAP_CHAIN_DESC));
	if (dm) {
		if (G->gDirectMode > 1 && G->dm_single_frame_compute_shader_if_possible && G->gDirectMode != Spatial_Labs) {
			if (pDevice)
			{
				UINT formatSupport = 0;
				pDevice->CheckFormatSupport(pDesc->BufferDesc.Format, &formatSupport);
				if (formatSupport & D3D11_FORMAT_SUPPORT_TYPED_UNORDERED_ACCESS_VIEW)
					pDesc->BufferUsage |= DXGI_USAGE_UNORDERED_ACCESS;
			}
			else //if (format_support_type_uav(pDesc->BufferDesc.Format))
				pDesc->BufferUsage |= DXGI_USAGE_UNORDERED_ACCESS;
		}
		pDesc->BufferUsage &= ~DXGI_USAGE_SHADER_INPUT;
	}

	ForceDisplayParams(pDesc);
}

static void override_factory2_swap_chain(
		_In_ const DXGI_SWAP_CHAIN_DESC1 *pDesc,
		_In_ DXGI_SWAP_CHAIN_DESC1 * pOverrideDesc,
		_In_opt_ DXGI_SWAP_CHAIN_FULLSCREEN_DESC *fullscreenCopy, 
		ID3D11Device *pDevice, bool dm)
{
	get_tls()->upscaling_hooks_armed = false;
	RECT rect;
	real_GetClientRect(G->hWnd, &rect);
	UINT actualWidth = (pDesc && pDesc->Width) ? pDesc->Width : rect.right - rect.left;
	UINT actualHeight = (pDesc && pDesc->Height) ? pDesc->Height : rect.bottom - rect.top;
	if (pDesc->Flags & DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH)
	{
		G->GAME_CLIENTRECT_WIDTH = actualWidth;
		G->GAME_CLIENTRECT_HEIGHT = actualHeight;
	}
	else {
		G->GAME_CLIENTRECT_WIDTH = rect.right - rect.left;
		G->GAME_CLIENTRECT_HEIGHT = rect.bottom - rect.top;
	}
	WINDOWINFO wi;
	real_GetWindowInfo(G->hWnd, &wi);

	G->WINDOWED_GAME_WINDOW_LEFT = wi.rcWindow.left;
	G->WINDOWED_GAME_WINDOW_TOP = wi.rcWindow.top;

	//G->WINDOWED_GAME_WINDOW_STYLE = wi.dwStyle;
	//G->WINDOWED_GAME_WINDOW_STYLEEX = wi.dwExStyle;

	//G->GAME_WINDOW_STYLE = wi.dwStyle;
	//G->GAME_WINDOW_STYLEEX = wi.dwExStyle;
	//G->window_style_known = G->GAME_WINDOW_STYLE != 0;
	//G->window_styleex_known = G->GAME_WINDOW_STYLEEX != 0;

	if (!fullscreenCopy || fullscreenCopy->Windowed)
	{
		G->GAME_WINDOW_LEFT = G->WINDOWED_GAME_WINDOW_LEFT;
		G->GAME_WINDOW_TOP = G->WINDOWED_GAME_WINDOW_TOP;
		G->GAME_WINDOW_WIDTH = G->GAME_CLIENTRECT_WIDTH + (wi.rcClient.left - wi.rcWindow.left) + (wi.rcWindow.right - wi.rcClient.right);
		G->GAME_WINDOW_HEIGHT = G->GAME_CLIENTRECT_HEIGHT + (wi.rcClient.top - wi.rcWindow.top) + (wi.rcWindow.bottom - wi.rcClient.bottom);
		//G->GAME_CLIENTRECT_LEFT = G->WINDOWED_GAME_CLIENTRECT_LEFT;
		//G->GAME_CLIENTRECT_TOP = G->WINDOWED_GAME_CLIENTRECT_TOP;

		G->GAME_CLIENTRECT_LEFT = wi.rcClient.left - wi.rcWindow.left;
		G->GAME_CLIENTRECT_TOP = wi.rcClient.top - wi.rcWindow.top;
		G->GAME_CLIENTRECT_RIGHT = wi.rcWindow.right - wi.rcClient.right;
		G->GAME_CLIENTRECT_BOTTOM = wi.rcWindow.bottom - wi.rcClient.bottom;
	}
	else {
		G->GAME_WINDOW_LEFT = 0;
		G->GAME_WINDOW_TOP = 0;
		G->GAME_WINDOW_WIDTH = G->GAME_CLIENTRECT_WIDTH;
		G->GAME_WINDOW_HEIGHT = G->GAME_CLIENTRECT_HEIGHT;
		G->GAME_CLIENTRECT_LEFT = 0;
		G->GAME_CLIENTRECT_TOP = 0;
		G->GAME_CLIENTRECT_RIGHT = 0;
		G->GAME_CLIENTRECT_BOTTOM = 0;

		G->WINDOWED_GAME_WINDOW_STYLE = wi.dwStyle;
		G->WINDOWED_GAME_WINDOW_STYLEEX = wi.dwExStyle;
	}
	InternalDimensionsSet();
	if ((G->mResolutionInfo.width <= 0 || G->mResolutionInfo.height <= 0) || heuristic_could_be_possible_resolution(actualWidth, actualHeight))
	{
		if (G->mResolutionInfo.from == GetResolutionFrom::SWAP_CHAIN)
		{
			// TODO: Use a helper class to track *all* different resolutions
			G->mResolutionInfo.width = actualWidth;
			G->mResolutionInfo.height = actualHeight;
			LogInfo("  Got resolution from swap chain: %ix%i\n",
				G->mResolutionInfo.width, G->mResolutionInfo.height);
		}
		else if (G->mResolutionInfo.from == GetResolutionFrom::LARGE_2D_DEPTH_STENCIL_IF_SWAP_CHAIN_NATIVE)
		{
			G->mResolutionInfo.lastSeenSwapChainWidth = actualWidth;
			G->mResolutionInfo.lastSeenSwapChainHeight = actualHeight;
		}
	}
	if (pDesc != nullptr)
	{
		//memcpy(descCopy, *ppDesc, sizeof(DXGI_SWAP_CHAIN_DESC1));
		*pOverrideDesc = *pDesc;
		if (dm) {
			if (G->gDirectMode > 1 && G->dm_single_frame_compute_shader_if_possible && G->gDirectMode != Spatial_Labs) {
				if (pDevice)
				{
					UINT formatSupport = 0;
					pDevice->CheckFormatSupport(pOverrideDesc->Format, &formatSupport);
					if (formatSupport & D3D11_FORMAT_SUPPORT_TYPED_UNORDERED_ACCESS_VIEW)
						pOverrideDesc->BufferUsage |= DXGI_USAGE_UNORDERED_ACCESS;
				}
				else //if (format_support_type_uav(descCopy->Format))
					pOverrideDesc->BufferUsage |= DXGI_USAGE_UNORDERED_ACCESS;
			}
			pOverrideDesc->BufferUsage &= ~DXGI_USAGE_SHADER_INPUT;
		}
		ForceDisplayParams1(pOverrideDesc, fullscreenCopy);
		//*ppDesc = descCopy;
	}
}

void wrap_swap_chain(HackerDevice *hackerDevice,
		IDXGISwapChain **ppSwapChain,
		DXGI_SWAP_CHAIN_DESC *overrideSwapChainDesc,
		DXGI_SWAP_CHAIN_DESC *origSwapChainDesc)
{
	HackerContext *hackerContext = NULL;
	HackerSwapChain *swapchainWrap = NULL;
	IDXGISwapChain1 *origSwapChain = NULL;

	if (!hackerDevice || !ppSwapChain || !*ppSwapChain)
		return;

	// Always upcast to IDXGISwapChain1 whenever possible.
	// If the upcast fails, that means we have a normal IDXGISwapChain,
	// but we'll still store it as an IDXGISwapChain1.  It's a little
	// weird to reinterpret this way, but should cause no problems in
	// the Win7 no platform_udpate case.
	if (SUCCEEDED((*ppSwapChain)->QueryInterface(IID_PPV_ARGS(&origSwapChain))))
		(*ppSwapChain)->Release();
	else
		origSwapChain = reinterpret_cast<IDXGISwapChain1*>(*ppSwapChain);

	hackerContext = hackerDevice->GetHackerContext();

	UINT actualWidth = origSwapChainDesc->BufferDesc.Width;
	UINT actualHeight = origSwapChainDesc->BufferDesc.Height;
	ActualOrigSwapChainWidthHeight(&actualWidth, &actualHeight, origSwapChain);
	origSwapChainDesc->BufferDesc.Width = actualWidth;
	origSwapChainDesc->BufferDesc.Height = actualHeight;
	if (G->SCREEN_UPSCALING == 0)
	{
		overrideSwapChainDesc->BufferDesc.Width = actualWidth;
		overrideSwapChainDesc->BufferDesc.Height = actualHeight;
	}
	else
	{
		//get_tls()->bypass_orig_wndproc = true;
		//WINDOWINFO wi;
		//real_GetWindowInfo(G->hWnd, &wi);
		//G->GAME_WINDOW_STYLE = wi.dwStyle;
		//G->GAME_WINDOW_STYLEEX = wi.dwExStyle;
		//G->window_style_known = G->GAME_WINDOW_STYLE != 0;
		//G->window_styleex_known = G->GAME_WINDOW_STYLEEX != 0;
		//LONG_PTR lStyle = real_GetWindowLongPtrW(G->hWnd, GWL_STYLE);
		//lStyle &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU);
		//SetWindowLongPtr(G->hWnd, GWL_STYLE, lStyle);
		//LONG_PTR lExStyle = real_GetWindowLongPtrW(G->hWnd, GWL_EXSTYLE);
		//lExStyle &= ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE);
		//SetWindowLongPtr(G->hWnd, GWL_EXSTYLE, lExStyle);
		//get_tls()->bypass_orig_wndproc = false;
		//if (origSwapChainDesc->Windowed)
		//{
		//	WINDOWINFO wi;
		//	real_GetWindowInfo(G->hWnd, &wi);
		//	G->GAME_WINDOW_STYLE = wi.dwStyle;
		//	G->GAME_WINDOW_STYLEEX = wi.dwExStyle;
		//	G->WINDOWED_GAME_WINDOW_STYLE = wi.dwStyle;
		//	G->WINDOWED_GAME_WINDOW_STYLEEX = wi.dwExStyle;
		//	G->window_style_known = G->GAME_WINDOW_STYLE != 0;
		//	G->window_styleex_known = G->GAME_WINDOW_STYLEEX != 0;
		//	if (IsWindowVisible(G->hWnd))
		//	{
		//		G->styles_updated = true;
		//		//get_tls()-z>bypass_orig_wndproc = true;
		//		SetWindowLongPtr(G->hWnd, GWLP_WNDPROC, (LONG_PTR)DefWindowProc);
		//		LONG_PTR lStyle = wi.dwStyle;
		//		lStyle &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU);
		//		SetWindowLongPtrW(G->hWnd, GWL_STYLE, lStyle);
		//		LONG_PTR lExStyle = wi.dwExStyle;
		//		lExStyle &= ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE);
		//		SetWindowLongPtrW(G->hWnd, GWL_EXSTYLE, lExStyle);
		//		//get_tls()->bypass_orig_wndproc = false;
		//		SetWindowLongPtr(G->hWnd, GWLP_WNDPROC, (LONG_PTR)fProxyWndProc);
		//	}
		//}
	}
	//else {
	//	DXGI_MODE_DESC desc;
	//	desc.Format = DXGI_FORMAT_UNKNOWN;
	//	desc.RefreshRate = overrideSwapChainDesc->BufferDesc.RefreshRate;
	//	desc.Scaling = DXGI_MODE_SCALING::DXGI_MODE_SCALING_UNSPECIFIED;
	//	desc.ScanlineOrdering = overrideSwapChainDesc->BufferDesc.ScanlineOrdering;
	//	desc.Height = G->SCREEN_HEIGHT;
	//	desc.Width = G->SCREEN_WIDTH;
	//	//G->upscaling_hooks_armed = false;
	//	if (G->gDirectMode == DirectMode::Nvidia_DX11) {
	//		NvAPIOverride();
	//		if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(hackerDevice->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO))
	//			LogInfo("    failed to force stereo creation mode for direct mode.\n");
	//	}
	//	origSwapChain->ResizeTarget(&desc);
	//	//G->upscaling_hooks_armed = true;
	//	if (G->gDirectMode == DirectMode::Nvidia_DX11) {
	//		NvAPIOverride();
	//		if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(hackerDevice->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO))
	//			LogInfo("    failed to force mono creation mode for direct mode.\n");
	//	}
	//}
	// Original swapchain has been successfully created. Now we want to
	// wrap the returned swapchain as either HackerSwapChain or HackerUpscalingSwapChain.
	if (G->SCREEN_UPSCALING == 0)		// Normal case
	{
		swapchainWrap = new HackerSwapChain(origSwapChain, hackerDevice, hackerContext);
		LogInfo("  HackerSwapChain %p created to wrap %p\n", swapchainWrap, origSwapChain);
	}
	else								// Upscaling case
	{
		/*if (G->SCREEN_UPSCALING == 1) {
			if (G->SCREEN_WIDTH > 0 && G->SCREEN_HEIGHT > 0)
			{
				origSwapChain->SetFullscreenState(TRUE, nullptr);
				origSwapChain->ResizeBuffers(0, G->SCREEN_WIDTH, G->SCREEN_HEIGHT, overrideSwapChainDesc->BufferDesc.Format, overrideSwapChainDesc->Flags);
				overrideSwapChainDesc->BufferDesc.Width = G->SCREEN_WIDTH;
				overrideSwapChainDesc->BufferDesc.Height = G->SCREEN_HEIGHT;
				origSwapChain->SetFullscreenState(FALSE, nullptr);
			}
		}*/
		swapchainWrap = new HackerUpscalingSwapChain(origSwapChain, hackerDevice, hackerContext,
			origSwapChainDesc, overrideSwapChainDesc->BufferDesc.Width, overrideSwapChainDesc->BufferDesc.Height);
		LogInfo("  HackerUpscalingSwapChain %p created to wrap %p.\n", swapchainWrap, origSwapChain);

		if (G->SCREEN_UPSCALING == 2 || !origSwapChainDesc->Windowed)
		{
			if (G->gDirectMode == DirectMode::Nvidia_DX11) {
				NvAPIOverride();
				if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(hackerDevice->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO))
					LogInfo("    failed to force stereo creation mode for direct mode.\n");
			}
			// Some games react very strange (like render nothing) if set full screen state is called here)
			// Other games like The Witcher 3 need the call to ensure entering the full screen on start
			// (seems to be game internal stuff)  ToDo: retest if this is still necessary, lots of changes.
			origSwapChain->SetFullscreenState(TRUE, nullptr);
			if (G->gDirectMode == DirectMode::Nvidia_DX11) {
				NvAPIOverride();
				if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(hackerDevice->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO))
					LogInfo("    failed to force mono creation mode for direct mode.\n");
			}
		}
	}
	

	// For 3DMigoto's crash handler emergency switch to windowed mode function:
	if (overrideSwapChainDesc && !overrideSwapChainDesc->Windowed)
		last_fullscreen_swap_chain = origSwapChain;

	// When creating a new swapchain, we can assume this is the game creating
	// the most important object. Return the wrapped swapchain to the game so it
	// will call our Present.
	*ppSwapChain = swapchainWrap;
	Clip(!origSwapChainDesc->Windowed);
	get_tls()->upscaling_hooks_armed = true;
	LogInfo("-> HackerSwapChain = %p wrapper of ppSwapChain = %p\n", swapchainWrap, origSwapChain);
}
void wrap_swap_chain(HackerDeviceDirectMode* hackerDevice,
	IDXGISwapChain** ppSwapChain,
	DXGI_SWAP_CHAIN_DESC* overrideSwapChainDesc,
	DXGI_SWAP_CHAIN_DESC* origSwapChainDesc)
{
	HackerContextDirectMode* hackerContext = NULL;
	HackerSwapChain* swapchainWrap = NULL;
	IDXGISwapChain1* origSwapChain = NULL;

	if (!hackerDevice || !ppSwapChain || !*ppSwapChain)
		return;

	// Always upcast to IDXGISwapChain1 whenever possible.
	// If the upcast fails, that means we have a normal IDXGISwapChain,
	// but we'll still store it as an IDXGISwapChain1.  It's a little
	// weird to reinterpret this way, but should cause no problems in
	// the Win7 no platform_udpate case.
	if (SUCCEEDED((*ppSwapChain)->QueryInterface(IID_PPV_ARGS(&origSwapChain))))
		(*ppSwapChain)->Release();
	else
		origSwapChain = reinterpret_cast<IDXGISwapChain1*>(*ppSwapChain);

	hackerContext = hackerDevice->GetHackerContext();

	UINT actualWidth = origSwapChainDesc->BufferDesc.Width;
	UINT actualHeight = origSwapChainDesc->BufferDesc.Height;
	ActualOrigSwapChainWidthHeight(&actualWidth, &actualHeight, origSwapChain);
	origSwapChainDesc->BufferDesc.Width = actualWidth;
	origSwapChainDesc->BufferDesc.Height = actualHeight;
	if (G->SCREEN_UPSCALING == 0)
	{
		overrideSwapChainDesc->BufferDesc.Width = actualWidth;
		overrideSwapChainDesc->BufferDesc.Height = actualHeight;
	}
	else {
		//get_tls()->bypass_orig_wndproc = true;
		//WINDOWINFO wi;
		//real_GetWindowInfo(G->hWnd, &wi);
		//G->GAME_WINDOW_STYLE = wi.dwStyle;
		//G->GAME_WINDOW_STYLEEX = wi.dwExStyle;
		//G->window_style_known = G->GAME_WINDOW_STYLE != 0;
		//G->window_styleex_known = G->GAME_WINDOW_STYLEEX != 0;
		//LONG_PTR lStyle = real_GetWindowLongPtrW(G->hWnd, GWL_STYLE);
		//lStyle &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU);
		//SetWindowLongPtr(G->hWnd, GWL_STYLE, lStyle);
		//LONG_PTR lExStyle = real_GetWindowLongPtrW(G->hWnd, GWL_EXSTYLE);
		//lExStyle &= ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE);
		//SetWindowLongPtr(G->hWnd, GWL_EXSTYLE, lExStyle);
		//get_tls()->bypass_orig_wndproc = false;
		//if (origSwapChainDesc->Windowed)
		//{
		//	WINDOWINFO wi;
		//	real_GetWindowInfo(G->hWnd, &wi);
		//	G->GAME_WINDOW_STYLE = wi.dwStyle;
		//	G->GAME_WINDOW_STYLEEX = wi.dwExStyle;
		//	G->WINDOWED_GAME_WINDOW_STYLE = wi.dwStyle;
		//	G->WINDOWED_GAME_WINDOW_STYLEEX = wi.dwExStyle;
		//	G->window_style_known = G->GAME_WINDOW_STYLE != 0;
		//	G->window_styleex_known = G->GAME_WINDOW_STYLEEX != 0;
		//	if (IsWindowVisible(G->hWnd))
		//	{
		//		G->styles_updated = true;
		//		//get_tls()->bypass_orig_wndproc = true;
		//		SetWindowLongPtr(G->hWnd, GWLP_WNDPROC, (LONG_PTR)DefWindowProc);
		//		LONG_PTR lStyle = wi.dwStyle;
		//		lStyle &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU);
		//		SetWindowLongPtrW(G->hWnd, GWL_STYLE, lStyle);
		//		LONG_PTR lExStyle = wi.dwExStyle;
		//		lExStyle &= ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE);
		//		SetWindowLongPtrW(G->hWnd, GWL_EXSTYLE, lExStyle);
		//		SetWindowLongPtr(G->hWnd, GWLP_WNDPROC, (LONG_PTR)fProxyWndProc);
		//		//get_tls()->bypass_orig_wndproc = false;
		//	}
		//}
	}
	//else {
	//	DXGI_MODE_DESC desc;
	//	desc.Format = DXGI_FORMAT_UNKNOWN;
	//	desc.RefreshRate = overrideSwapChainDesc->BufferDesc.RefreshRate;
	//	desc.Scaling = DXGI_MODE_SCALING::DXGI_MODE_SCALING_UNSPECIFIED;
	//	desc.ScanlineOrdering = overrideSwapChainDesc->BufferDesc.ScanlineOrdering;
	//	desc.Height = G->SCREEN_HEIGHT;
	//	desc.Width = G->SCREEN_WIDTH;
	//	//G->upscaling_hooks_armed = false;
	//	if (G->gDirectMode == DirectMode::Nvidia_DX11) {
	//		NvAPIOverride();
	//		if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(hackerDevice->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO))
	//			LogInfo("    failed to force stereo creation mode for direct mode.\n");
	//	}
	//	origSwapChain->ResizeTarget(&desc);
	//	if (G->gDirectMode == DirectMode::Nvidia_DX11) {
	//		NvAPIOverride();
	//		if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(hackerDevice->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO))
	//			LogInfo("    failed to force mono creation mode for direct mode.\n");
	//	}
	//	//get_tls()->upscaling_hooks_armed = true;
	//}
	// Original swapchain has been successfully created. Now we want to
	// wrap the returned swapchain as either HackerSwapChain or HackerUpscalingSwapChain.
	swapchainWrap = new HackerSwapChainDirectMode(origSwapChain, hackerDevice, hackerContext, origSwapChainDesc, origSwapChainDesc->BufferCount, overrideSwapChainDesc->BufferDesc.Width, overrideSwapChainDesc->BufferDesc.Height, overrideSwapChainDesc);
	LogInfo("  HackerSwapChainDirectMode %p created to wrap %p\n", swapchainWrap, origSwapChain);
	if (G->SCREEN_UPSCALING == 2 || (G->SCREEN_UPSCALING > 0 && !origSwapChainDesc->Windowed))
	{
		if (G->gDirectMode == DirectMode::Nvidia_DX11) {
			NvAPIOverride();
			if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(hackerDevice->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO))
				LogInfo("    failed to force stereo creation mode for direct mode.\n");
		}
		// Some games react very strange (like render nothing) if set full screen state is called here)
		// Other games like The Witcher 3 need the call to ensure entering the full screen on start
		// (seems to be game internal stuff)  ToDo: retest if this is still necessary, lots of changes.
		origSwapChain->SetFullscreenState(TRUE, nullptr);
		origSwapChain->ResizeBuffers(overrideSwapChainDesc->BufferCount, overrideSwapChainDesc->BufferDesc.Width, overrideSwapChainDesc->BufferDesc.Height, overrideSwapChainDesc->BufferDesc.Format, overrideSwapChainDesc->Flags);
		if (G->gDirectMode == DirectMode::Nvidia_DX11) {
			NvAPIOverride();
			if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(hackerDevice->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO))
				LogInfo("    failed to force mono creation mode for direct mode.\n");
		}
	}

	// For 3DMigoto's crash handler emergency switch to windowed mode function:
	if (overrideSwapChainDesc && !overrideSwapChainDesc->Windowed)
		last_fullscreen_swap_chain = origSwapChain;

	// When creating a new swapchain, we can assume this is the game creating
	// the most important object. Return the wrapped swapchain to the game so it
	// will call our Present.
	*ppSwapChain = swapchainWrap;
	Clip(!origSwapChainDesc->Windowed);
	get_tls()->upscaling_hooks_armed = true;
	LogInfo("-> HackerSwapChain = %p wrapper of ppSwapChain = %p\n", swapchainWrap, origSwapChain);
}
void wrap_swap_chain_d3d9(
	IDXGIFactory *pFactory,
	HackerDeviceDirectMode *hackerDevice,
	IDirect3DSwapChain9Ex *pSwapChain,
	DXGI_SWAP_CHAIN_DESC *overrideSwapChainDesc,
	DXGI_SWAP_CHAIN_DESC *origSwapChainDesc, 
	HackerSwapChain **ppHackerSwapChain)
{
	HackerContextDirectMode *hackerContext = NULL;
	HackerSwapChain *swapchainWrap = NULL;
	//IDXGISwapChain1 *origSwapChain = NULL;

	if (!hackerDevice || !pSwapChain || !ppHackerSwapChain)
		return;

	//// Always upcast to IDXGISwapChain1 whenever possible.
	//// If the upcast fails, that means we have a normal IDXGISwapChain,
	//// but we'll still store it as an IDXGISwapChain1.  It's a little
	//// weird to reinterpret this way, but should cause no problems in
	//// the Win7 no platform_udpate case.
	//if (SUCCEEDED((*ppSwapChain)->QueryInterface(IID_PPV_ARGS(&origSwapChain))))
	//	(*ppSwapChain)->Release();
	//else
	//	origSwapChain = reinterpret_cast<IDXGISwapChain1*>(*ppSwapChain);

	hackerContext = hackerDevice->GetHackerContext();

	// Original swapchain has been successfully created. Now we want to
	// wrap the returned swapchain as either HackerSwapChain or HackerUpscalingSwapChain.

	//if (G->SCREEN_UPSCALING == 0)		// Normal case
	//{
		swapchainWrap = new HackerSwapChainDirectModeD3D9(pFactory, pSwapChain, hackerDevice, hackerContext, origSwapChainDesc, origSwapChainDesc->BufferCount, overrideSwapChainDesc->BufferDesc.Width, overrideSwapChainDesc->BufferDesc.Height);
		LogInfo("  HackerSwapChainD3D9 %p created to wrap %p\n", swapchainWrap, pSwapChain);
	//}
	//else								// Upscaling case
	//{
		//TO DO
		//swapchainWrap = new HackerUpscalingSwapChain(origSwapChain, hackerDevice, hackerContext,
		//	origSwapChainDesc, origSwapChainDesc->SwapEffect, origSwapChainDesc->BufferCount, overrideSwapChainDesc->BufferDesc.Width, overrideSwapChainDesc->BufferDesc.Height);
		//LogInfo("  HackerUpscalingSwapChain %p created to wrap %p.\n", swapchainWrap, origSwapChain);

		//if (G->SCREEN_UPSCALING == 2 || !origSwapChainDesc->Windowed)
		//{
		//	// Some games react very strange (like render nothing) if set full screen state is called here)
		//	// Other games like The Witcher 3 need the call to ensure entering the full screen on start
		//	// (seems to be game internal stuff)  ToDo: retest if this is still necessary, lots of changes.
		//	origSwapChain->SetFullscreenState(TRUE, nullptr);
		//}
	//}

	//// For 3DMigoto's crash handler emergency switch to windowed mode function:
	//if (overrideSwapChainDesc && !overrideSwapChainDesc->Windowed)
	//	last_fullscreen_swap_chain = origSwapChain;

	// When creating a new swapchain, we can assume this is the game creating
	// the most important object. Return the wrapped swapchain to the game so it
	// will call our Present.
	*ppHackerSwapChain = swapchainWrap;
	Clip(!origSwapChainDesc->Windowed);
	get_tls()->upscaling_hooks_armed = true;
	LogInfo("-> HackerSwapChain = %p wrapper of ppSwapChain = %p\n", swapchainWrap, pSwapChain);
}
//static void wrap_factory2_swap_chain(
//		_In_ HackerDevice *hackerDevice,
//		_Out_ IDXGISwapChain1 **ppSwapChain,
//		const DXGI_SWAP_CHAIN_DESC1 *pDesc)
//{
//	HackerContext *hackerContext = NULL;
//	HackerSwapChain *hackerSwapChain = NULL;
//	IDXGISwapChain1 *origSwapChain = NULL;
//
//	if (!hackerDevice)
//		return;
//
//	origSwapChain = *ppSwapChain;
//	hackerContext = hackerDevice->GetHackerContext();
//
//	// TODO: Upscaling
//	hackerSwapChain = new HackerSwapChain(origSwapChain, hackerDevice, hackerContext);
//
//	// When creating a new swapchain, we can assume this is the game creating
//	// the most important object, and return the wrapped swapchain to the game
//	// so it will call our Present.
//	*ppSwapChain = hackerSwapChain;
//
//	LogInfo("-> HackerSwapChain = %p wrapper of ppSwapChain = %p\n\n", hackerSwapChain, origSwapChain);
//}
//static void wrap_factory2_swap_chain(
//	_In_ HackerDeviceDirectMode* hackerDevice,
//	_Out_ IDXGISwapChain1** ppSwapChain,
//	DXGI_SWAP_CHAIN_DESC1* overrideSwapChainDesc,
//	DXGI_SWAP_CHAIN_DESC1* origSwapChainDesc)
//{
//	HackerContextDirectMode* hackerContext = NULL;
//	HackerSwapChain* hackerSwapChain = NULL;
//	IDXGISwapChain1* origSwapChain = NULL;
//
//	if (!hackerDevice)
//		return;
//
//	origSwapChain = *ppSwapChain;
//	hackerContext = hackerDevice->GetHackerContext();
//
//	hackerSwapChain = new HackerSwapChainDirectMode(origSwapChain, hackerDevice, hackerContext, origSwapChainDesc, nullptr, origSwapChainDesc->BufferCount, overrideSwapChainDesc->Width, overrideSwapChainDesc->Height, overrideSwapChainDesc);
//	LogInfo("  HackerSwapChainDirectMode %p created to wrap %p\n", hackerSwapChain, origSwapChain);
//
//	//	hackerDevice->AddRef();
//		//test = hackerDevice->Release();
//
//	if (G->SCREEN_UPSCALING == 2)
//	{
//		// Some games react very strange (like render nothing) if set full screen state is called here)
//		// Other games like The Witcher 3 need the call to ensure entering the full screen on start
//		// (seems to be game internal stuff)  ToDo: retest if this is still necessary, lots of changes.
//		origSwapChain->SetFullscreenState(TRUE, nullptr);
//	}
//	// When creating a new swapchain, we can assume this is the game creating
//	// the most important object, and return the wrapped swapchain to the game
//	// so it will call our Present.
//	*ppSwapChain = hackerSwapChain;
//
//	LogInfo("-> HackerSwapChain = %p wrapper of ppSwapChain = %p\n\n", hackerSwapChain, origSwapChain);
//}
static void wrap_factory2_swap_chain_hwd_d3d9(
	_In_ HackerDeviceDirectMode *hackerDevice,
	IDirect3DSwapChain9Ex *pSwapChain,
	DXGI_SWAP_CHAIN_DESC1 *overrideSwapChainDesc,
	DXGI_SWAP_CHAIN_DESC1 *origSwapChainDesc,
	const DXGI_SWAP_CHAIN_FULLSCREEN_DESC *origFullscreenDesc,
	IDXGIFactory *pFactory,
	IDXGIOutput *pRestrictToOutput,
	IUnknown *pCoreWindow,
	HackerSwapChain **ppHackerSwapChain
)
{
	HackerContextDirectMode *hackerContext = NULL;
	HackerSwapChain *hackerSwapChain = NULL;
	//IDirect3DSwapChain9Ex *origSwapChain = NULL;

	if (!hackerDevice)
		return;

	//origSwapChain = *ppSwapChain;
	hackerContext = hackerDevice->GetHackerContext();

	// TODO: Upscaling
	//hackerSwapChain = new HackerSwapChain(origSwapChain, hackerDevice, hackerContext);
	//if (G->SCREEN_UPSCALING == 0)		// Normal case
	//{
		hackerSwapChain = new HackerSwapChainDirectModeD3D9(pFactory, pSwapChain, hackerDevice, hackerContext, origSwapChainDesc, origFullscreenDesc, pRestrictToOutput, pCoreWindow, origSwapChainDesc->BufferCount, overrideSwapChainDesc->Width, overrideSwapChainDesc->Height);
		LogInfo("  HackerSwapChainD3D9 %p created to wrap %p\n", hackerSwapChain, pSwapChain);
	//}
	//else								// Upscaling case
	//{
		//TO DO
		//hackerSwapChain = new HackerUpscalingSwapChain(origSwapChain, hackerDevice, hackerContext,
		//	origSwapChainDesc, origFullscreenDesc, origSwapChainDesc->SwapEffect, origSwapChainDesc->BufferCount, overrideSwapChainDesc->Width, overrideSwapChainDesc->Height);
		//LogInfo("  HackerUpscalingSwapChain %p created to wrap %p.\n", hackerSwapChain, origSwapChain);

		//if (G->SCREEN_UPSCALING == 2 || (origFullscreenDesc && !origFullscreenDesc->Windowed))
		//{
		//	// Some games react very strange (like render nothing) if set full screen state is called here)
		//	// Other games like The Witcher 3 need the call to ensure entering the full screen on start
		//	// (seems to be game internal stuff)  ToDo: retest if this is still necessary, lots of changes.
		//	origSwapChain->SetFullscreenState(TRUE, nullptr);
		//}
	//}

	// For 3DMigoto's crash handler emergency switch to windowed mode function:
	/*if (overrideSwapChainDesc && (origFullscreenDesc && !origFullscreenDesc->Windowed))
		last_fullscreen_swap_chain = origSwapChain;*/

	// When creating a new swapchain, we can assume this is the game creating
	// the most important object, and return the wrapped swapchain to the game
	// so it will call our Present.
	*ppHackerSwapChain = hackerSwapChain;
	Clip(origFullscreenDesc && !origFullscreenDesc->Windowed);
	get_tls()->upscaling_hooks_armed = true;
	LogInfo("-> HackerSwapChain = %p wrapper of ppSwapChain = %p\n\n", hackerSwapChain, pSwapChain);
}
static void wrap_factory2_swap_chain(
	_In_ HackerDevice *hackerDevice,
	_Out_ IDXGISwapChain1 **ppSwapChain,
	DXGI_SWAP_CHAIN_DESC1 *overrideSwapChainDesc,
	DXGI_SWAP_CHAIN_DESC1 *origSwapChainDesc,
	DXGI_SWAP_CHAIN_FULLSCREEN_DESC* overrideFullscreenDesc,
	const DXGI_SWAP_CHAIN_FULLSCREEN_DESC *origFullscreenDesc)
{
	HackerContext *hackerContext = NULL;
	HackerSwapChain *hackerSwapChain = NULL;
	IDXGISwapChain1 *origSwapChain = NULL;

	if (!hackerDevice)
		return;

	origSwapChain = *ppSwapChain;
	hackerContext = hackerDevice->GetHackerContext();

	UINT actualWidth = origSwapChainDesc->Width;
	UINT actualHeight = origSwapChainDesc->Height;
	ActualOrigSwapChainWidthHeight(&actualWidth, &actualHeight, origSwapChain);
	origSwapChainDesc->Width = actualWidth;
	origSwapChainDesc->Height = actualHeight;
	if (G->SCREEN_UPSCALING == 0)
	{
		overrideSwapChainDesc->Width = actualWidth;
		overrideSwapChainDesc->Height = actualHeight;
	}
	else {
		//get_tls()->bypass_orig_wndproc = true;
		//WINDOWINFO wi;
		//real_GetWindowInfo(G->hWnd, &wi);
		//G->GAME_WINDOW_STYLE = wi.dwStyle;
		//G->GAME_WINDOW_STYLEEX = wi.dwExStyle;
		//G->window_style_known = G->GAME_WINDOW_STYLE != 0;
		//G->window_styleex_known = G->GAME_WINDOW_STYLEEX != 0;
		//LONG_PTR lStyle = real_GetWindowLongPtrW(G->hWnd, GWL_STYLE);
		//lStyle &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU);
		//SetWindowLongPtr(G->hWnd, GWL_STYLE, lStyle);
		//LONG_PTR lExStyle = real_GetWindowLongPtrW(G->hWnd, GWL_EXSTYLE);
		//lExStyle &= ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE);
		//SetWindowLongPtr(G->hWnd, GWL_EXSTYLE, lExStyle);
		//get_tls()->bypass_orig_wndproc = false;
		//if (!origFullscreenDesc || origFullscreenDesc->Windowed)
		//{
		//	WINDOWINFO wi;
		//	real_GetWindowInfo(G->hWnd, &wi);
		//	G->GAME_WINDOW_STYLE = wi.dwStyle;
		//	G->GAME_WINDOW_STYLEEX = wi.dwExStyle;
		//	G->WINDOWED_GAME_WINDOW_STYLE = wi.dwStyle;
		//	G->WINDOWED_GAME_WINDOW_STYLEEX = wi.dwExStyle;
		//	G->window_style_known = G->GAME_WINDOW_STYLE != 0;
		//	G->window_styleex_known = G->GAME_WINDOW_STYLEEX != 0;
		//	if (IsWindowVisible(G->hWnd))
		//	{
		//		G->styles_updated = true;
		//		//get_tls()->bypass_orig_wndproc = true;
		//		SetWindowLongPtr(G->hWnd, GWLP_WNDPROC, (LONG_PTR)DefWindowProc);
		//		LONG_PTR lStyle = wi.dwStyle;
		//		lStyle &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU);
		//		SetWindowLongPtrW(G->hWnd, GWL_STYLE, lStyle);
		//		LONG_PTR lExStyle = wi.dwExStyle;
		//		lExStyle &= ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE);
		//		SetWindowLongPtrW(G->hWnd, GWL_EXSTYLE, lExStyle);
		//		SetWindowLongPtr(G->hWnd, GWLP_WNDPROC, (LONG_PTR)fProxyWndProc);
		//		//get_tls()->bypass_orig_wndproc = false;
		//	}
		//}
	}
	//else {
	//	DXGI_MODE_DESC desc;
	//	desc.Format = DXGI_FORMAT_UNKNOWN;
	//	desc.RefreshRate = overrideFullscreenDesc ? overrideFullscreenDesc->RefreshRate : DXGI_RATIONAL{ 0, 0 };
	//	desc.ScanlineOrdering = overrideFullscreenDesc ? overrideFullscreenDesc->ScanlineOrdering : DXGI_MODE_SCANLINE_ORDER::DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
	//	desc.Scaling = DXGI_MODE_SCALING::DXGI_MODE_SCALING_UNSPECIFIED;
	//	desc.Height = G->SCREEN_HEIGHT;
	//	desc.Width = G->SCREEN_WIDTH;
	//	//G->upscaling_hooks_armed = false;
	//	if (G->gDirectMode == DirectMode::Nvidia_DX11) {
	//		NvAPIOverride();
	//		if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(hackerDevice->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO))
	//			LogInfo("    failed to force stereo creation mode for direct mode.\n");
	//	}
	//	origSwapChain->ResizeTarget(&desc);
	//	if (G->gDirectMode == DirectMode::Nvidia_DX11) {
	//		NvAPIOverride();
	//		if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(hackerDevice->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO))
	//			LogInfo("    failed to force mono creation mode for direct mode.\n");
	//	}
	//	//get_tls()->upscaling_hooks_armed = true;
	//}
	if (G->SCREEN_UPSCALING == 0)		// Normal case
	{
		hackerSwapChain = new HackerSwapChain(origSwapChain, hackerDevice, hackerContext);
		LogInfo("  HackerSwapChain %p created to wrap %p\n", hackerSwapChain, origSwapChain);
	}
	else								// Upscaling case
	{
		//if (G->SCREEN_UPSCALING == 1) {
		//	if (G->SCREEN_WIDTH > 0 && G->SCREEN_HEIGHT > 0)
		//	{
		//		origSwapChain->SetFullscreenState(TRUE, nullptr);
		//		origSwapChain->ResizeBuffers(0, G->SCREEN_WIDTH, G->SCREEN_HEIGHT, overrideSwapChainDesc->Format, overrideSwapChainDesc->Flags);
		//		overrideSwapChainDesc->Width = G->SCREEN_WIDTH;
		//		overrideSwapChainDesc->Height = G->SCREEN_HEIGHT;
		//		origSwapChain->SetFullscreenState(FALSE, nullptr);
		//	}
		//}
		hackerSwapChain = new HackerUpscalingSwapChain(origSwapChain, hackerDevice, hackerContext,
			origSwapChainDesc, origFullscreenDesc, overrideSwapChainDesc->Width, overrideSwapChainDesc->Height);
		LogInfo("  HackerUpscalingSwapChain %p created to wrap %p.\n", hackerSwapChain, origSwapChain);

		if (G->SCREEN_UPSCALING == 2 || (origFullscreenDesc && !origFullscreenDesc->Windowed))
		{
			if (G->gDirectMode == DirectMode::Nvidia_DX11) {
				NvAPIOverride();
				if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(hackerDevice->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO))
					LogInfo("    failed to force stereo creation mode for direct mode.\n");
			}
			// Some games react very strange (like render nothing) if set full screen state is called here)
			// Other games like The Witcher 3 need the call to ensure entering the full screen on start
			// (seems to be game internal stuff)  ToDo: retest if this is still necessary, lots of changes.
			origSwapChain->SetFullscreenState(TRUE, nullptr);
			if (G->gDirectMode == DirectMode::Nvidia_DX11) {
				NvAPIOverride();
				if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(hackerDevice->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO))
					LogInfo("    failed to force mono creation mode for direct mode.\n");
			}
		}
	}
	
	

	// For 3DMigoto's crash handler emergency switch to windowed mode function:
	if (overrideSwapChainDesc && (origFullscreenDesc && !origFullscreenDesc->Windowed))
		last_fullscreen_swap_chain = origSwapChain;

	// When creating a new swapchain, we can assume this is the game creating
	// the most important object, and return the wrapped swapchain to the game
	// so it will call our Present.
	*ppSwapChain = hackerSwapChain;
	Clip(origFullscreenDesc && !origFullscreenDesc->Windowed);
	get_tls()->upscaling_hooks_armed = true;
	LogInfo("-> HackerSwapChain = %p wrapper of ppSwapChain = %p\n\n", hackerSwapChain, origSwapChain);
}
static void wrap_factory2_swap_chain(
	_In_ HackerDeviceDirectMode* hackerDevice,
	_Out_ IDXGISwapChain1** ppSwapChain,
	DXGI_SWAP_CHAIN_DESC1* overrideSwapChainDesc,
	DXGI_SWAP_CHAIN_DESC1* origSwapChainDesc,
	DXGI_SWAP_CHAIN_FULLSCREEN_DESC* overrideFullscreenDesc,
	const DXGI_SWAP_CHAIN_FULLSCREEN_DESC* origFullscreenDesc)
{
	HackerContextDirectMode* hackerContext = NULL;
	HackerSwapChain* hackerSwapChain = NULL;
	IDXGISwapChain1* origSwapChain = NULL;

	if (!hackerDevice)
		return;

	origSwapChain = *ppSwapChain;
	hackerContext = hackerDevice->GetHackerContext();

	UINT actualWidth = origSwapChainDesc->Width;
	UINT actualHeight = origSwapChainDesc->Height;
	ActualOrigSwapChainWidthHeight(&actualWidth, &actualHeight, origSwapChain);
	origSwapChainDesc->Width = actualWidth;
	origSwapChainDesc->Height = actualHeight;
	if (G->SCREEN_UPSCALING == 0)
	{
		overrideSwapChainDesc->Width = actualWidth;
		overrideSwapChainDesc->Height = actualHeight;
	}
	else {
		//get_tls()->bypass_orig_wndproc = true;
		//WINDOWINFO wi;
		//real_GetWindowInfo(G->hWnd, &wi);
		//G->GAME_WINDOW_STYLE = wi.dwStyle;
		//G->GAME_WINDOW_STYLEEX = wi.dwExStyle;
		//G->window_style_known = G->GAME_WINDOW_STYLE != 0;
		//G->window_styleex_known = G->GAME_WINDOW_STYLEEX != 0;
		//LONG_PTR lStyle = real_GetWindowLongPtrW(G->hWnd, GWL_STYLE);
		//lStyle &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU);
		//SetWindowLongPtr(G->hWnd, GWL_STYLE, lStyle);
		//LONG_PTR lExStyle = real_GetWindowLongPtrW(G->hWnd, GWL_EXSTYLE);
		//lExStyle &= ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE);
		//SetWindowLongPtr(G->hWnd, GWL_EXSTYLE, lExStyle);
		//get_tls()->bypass_orig_wndproc = false;
		//if (!origFullscreenDesc || origFullscreenDesc->Windowed)
		//{
		//	WINDOWINFO wi;
		//	real_GetWindowInfo(G->hWnd, &wi);
		//	G->GAME_WINDOW_STYLE = wi.dwStyle;
		//	G->GAME_WINDOW_STYLEEX = wi.dwExStyle;
		//	G->WINDOWED_GAME_WINDOW_STYLE = wi.dwStyle;
		//	G->WINDOWED_GAME_WINDOW_STYLEEX = wi.dwExStyle;
		//	G->window_style_known = G->GAME_WINDOW_STYLE != 0;
		//	G->window_styleex_known = G->GAME_WINDOW_STYLEEX != 0;
		//	if (IsWindowVisible(G->hWnd))
		//	{
		//		G->styles_updated = true;
		//		//get_tls()->bypass_orig_wndproc = true;
		//		SetWindowLongPtr(G->hWnd, GWLP_WNDPROC, (LONG_PTR)DefWindowProc);
		//		LONG_PTR lStyle = wi.dwStyle;
		//		lStyle &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU);
		//		SetWindowLongPtrW(G->hWnd, GWL_STYLE, lStyle);
		//		LONG_PTR lExStyle = wi.dwExStyle;
		//		lExStyle &= ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE);
		//		SetWindowLongPtrW(G->hWnd, GWL_EXSTYLE, lExStyle);
		//		SetWindowLongPtr(G->hWnd, GWLP_WNDPROC, (LONG_PTR)fProxyWndProc);
		//		//get_tls()->bypass_orig_wndproc = false;
		//	}
		//}
	}
	//else {
	//	DXGI_MODE_DESC desc;
	//	desc.Format = DXGI_FORMAT_UNKNOWN;
	//	desc.RefreshRate = overrideFullscreenDesc ? overrideFullscreenDesc->RefreshRate : DXGI_RATIONAL{ 0, 0 };
	//	desc.ScanlineOrdering = overrideFullscreenDesc ? overrideFullscreenDesc->ScanlineOrdering : DXGI_MODE_SCANLINE_ORDER::DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
	//	desc.Scaling = DXGI_MODE_SCALING::DXGI_MODE_SCALING_UNSPECIFIED;
	//	desc.Height = G->SCREEN_HEIGHT;
	//	desc.Width = G->SCREEN_WIDTH;
	//	if (G->gDirectMode == DirectMode::Nvidia_DX11) {
	//		NvAPIOverride();
	//		if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(hackerDevice->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO))
	//			LogInfo("    failed to force stereo creation mode for direct mode.\n");
	//	}
	//	//get_tls()->upscaling_hooks_armed = false;
	//	origSwapChain->ResizeTarget(&desc);
	//	//G->upscaling_hooks_armed = true;
	//	if (G->gDirectMode == DirectMode::Nvidia_DX11) {
	//		NvAPIOverride();
	//		if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(hackerDevice->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO))
	//			LogInfo("    failed to force mono creation mode for direct mode.\n");
	//	}
	//}
	hackerSwapChain = new HackerSwapChainDirectMode(origSwapChain, hackerDevice, hackerContext, origSwapChainDesc, origFullscreenDesc, origSwapChainDesc->BufferCount, overrideSwapChainDesc->Width, overrideSwapChainDesc->Height, overrideSwapChainDesc);
	LogInfo("  HackerSwapChainDirectMode %p created to wrap %p\n", hackerSwapChain, origSwapChain);
	
	if (G->SCREEN_UPSCALING == 2 || (G->SCREEN_UPSCALING > 0 && (origFullscreenDesc && !origFullscreenDesc->Windowed)))
	{
		if (G->gDirectMode == DirectMode::Nvidia_DX11) {
			NvAPIOverride();
			if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(hackerDevice->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO))
				LogInfo("    failed to force stereo creation mode for direct mode.\n");
		}
		// Some games react very strange (like render nothing) if set full screen state is called here)
		// Other games like The Witcher 3 need the call to ensure entering the full screen on start
		// (seems to be game internal stuff)  ToDo: retest if this is still necessary, lots of changes.
		origSwapChain->SetFullscreenState(TRUE, nullptr);
		origSwapChain->ResizeBuffers(overrideSwapChainDesc->BufferCount, overrideSwapChainDesc->Width, overrideSwapChainDesc->Height, overrideSwapChainDesc->Format, overrideSwapChainDesc->Flags);
		if (G->gDirectMode == DirectMode::Nvidia_DX11) {
			NvAPIOverride();
			if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(hackerDevice->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO))
				LogInfo("    failed to force mono creation mode for direct mode.\n");
		}
	}

	// For 3DMigoto's crash handler emergency switch to windowed mode function:
	if (overrideSwapChainDesc && (origFullscreenDesc && !origFullscreenDesc->Windowed))
		last_fullscreen_swap_chain = origSwapChain;

	// When creating a new swapchain, we can assume this is the game creating
	// the most important object, and return the wrapped swapchain to the game
	// so it will call our Present.
	*ppSwapChain = hackerSwapChain;
	Clip(origFullscreenDesc && !origFullscreenDesc->Windowed);
	get_tls()->upscaling_hooks_armed = true;
	LogInfo("-> HackerSwapChain = %p wrapper of ppSwapChain = %p\n\n", hackerSwapChain, origSwapChain);
}
static HRESULT d3d9_swap_chain(HackerDeviceDirectMode *pHackerDevice, _In_ const DXGI_SWAP_CHAIN_DESC1* pDesc, DXGI_SWAP_CHAIN_DESC1* pDescCopy, DXGI_SWAP_CHAIN_DESC1* pOrigDescCopy,
	_Out_  IDXGISwapChain1** ppSwapChain, IDXGIFactory* pFactory,
	IDXGIOutput* pRestrictToOutput,
	IUnknown* pCoreWindow)
{
	HRESULT hr;
	D3DPRESENT_PARAMETERS d3dpp;
	ZeroMemory(&d3dpp, sizeof(d3dpp));
	D3DDISPLAYMODEEX d3ddm;
	ZeroMemory(&d3ddm, sizeof(d3ddm));

	d3dpp.BackBufferFormat = D3D9BackBufferFormat(pDesc->Format);
	d3dpp.Windowed = true;
	if (pDesc->SwapEffect == DXGI_SWAP_EFFECT_FLIP_DISCARD)
		d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;
	else
		d3dpp.SwapEffect = D3DSWAPEFFECT_FLIPEX;

	// (D3DFORMAT)MFMapDXGIFormatToDX9Format(pDesc->Format);
	d3dpp.EnableAutoDepthStencil = false;
	d3dpp.BackBufferCount = pDesc->BufferCount;
	d3dpp.BackBufferHeight = pDesc->Height;
	d3dpp.BackBufferWidth = pDesc->Width;// *2;
	if (!d3dpp.Windowed)
		d3dpp.FullScreen_RefreshRateInHz = 120;// pFullscreenDesc->RefreshRate.Numerator / pFullscreenDesc->RefreshRate.Denominator;
	else
		d3dpp.FullScreen_RefreshRateInHz = 0;
	d3dpp.hDeviceWindow = G->hWnd;
	d3dpp.MultiSampleQuality = 0;
	//pDesc->SampleDesc.Quality;
	d3dpp.MultiSampleType = D3DMULTISAMPLE_NONE;// (D3DMULTISAMPLE_TYPE)pDesc->SampleDesc.Count;
	d3dpp.PresentationInterval = D3DPRESENT_INTERVAL_ONE;
	d3dpp.Flags = D3D9PresentFlags(pDesc->Flags);

	hr = pHackerDevice->InitD3D9Ex(G->hWnd, &d3dpp, d3dpp.Windowed ? nullptr : &d3ddm);

	if (FAILED(hr))
	{
		LogInfo("->Failed result %#x\n\n", hr);
		return hr;
		//goto out_release;
	}
	IDirect3DSwapChain9* pSwapChain = nullptr;
	if (FAILED(hr = pHackerDevice->mD3D9Device->GetSwapChain(0, &pSwapChain)))
	{
		LogInfo("->Failed to get d3d9 swapchain, result %#x\n\n", hr);
		return hr;
		//goto out_release;
	}
	pSwapChain->Release();
	HackerSwapChain* pHackerSwapChain = nullptr;
	wrap_factory2_swap_chain_hwd_d3d9(pHackerDevice, reinterpret_cast<IDirect3DSwapChain9Ex*>(pSwapChain), pDescCopy, pOrigDescCopy, nullptr, pFactory, pRestrictToOutput, pCoreWindow, &pHackerSwapChain);
	*ppSwapChain = pHackerSwapChain;
}
// -----------------------------------------------------------------------------
// Actual hook for any IDXGICreateSwapChainForHwnd calls the game makes.
// This can only be called with Win7+platform_update or greater, using
// the IDXGIFactory2.
// 
// This type of SwapChain cannot be made through the CreateDeviceAndSwapChain,
// so there is only one logical path to create this, which is 
// IDXGIFactory2->CreateSwapChainForHwnd.  That means that the Device has
// already been created with CreateDevice, and dereferenced through the 
// chain of QueryInterface calls to get the IDXGIFactory2.

HRESULT(__stdcall *fnOrigCreateSwapChainForHwnd)(
	IDXGIFactory2 * This,
	/* [annotation][in] */
	_In_  IUnknown *pDevice,
	/* [annotation][in] */
	_In_  HWND hWnd,
	/* [annotation][in] */
	_In_  const DXGI_SWAP_CHAIN_DESC1 *pDesc,
	/* [annotation][in] */
	_In_opt_  const DXGI_SWAP_CHAIN_FULLSCREEN_DESC *pFullscreenDesc,
	/* [annotation][in] */
	_In_opt_  IDXGIOutput *pRestrictToOutput,
	/* [annotation][out] */
	_Out_  IDXGISwapChain1 **ppSwapChain) = nullptr;

HRESULT __stdcall Hooked_CreateSwapChainForHwnd(
	IDXGIFactory2 * This,
	/* [annotation][in] */
	_In_  IUnknown *pDevice,
	/* [annotation][in] */
	_In_  HWND hWnd,
	/* [annotation][in] */
	_In_  const DXGI_SWAP_CHAIN_DESC1 *pDesc,
	/* [annotation][in] */
	_In_opt_  const DXGI_SWAP_CHAIN_FULLSCREEN_DESC *pFullscreenDesc,
	/* [annotation][in] */
	_In_opt_  IDXGIOutput *pRestrictToOutput,
	/* [annotation][out] */
	_Out_  IDXGISwapChain1 **ppSwapChain)
{
	if (get_tls()->hooking_quirk_protection) {
		LogInfo("Hooking Quirk: Unexpected call back into IDXGIFactory2::CreateSwapChainForHwnd, passing through\n");
		// No known cases
		return fnOrigCreateSwapChainForHwnd(This, pDevice, hWnd, pDesc, pFullscreenDesc, pRestrictToOutput, ppSwapChain);
	}

	HackerDevice *hackerDevice = NULL;
	DXGI_SWAP_CHAIN_DESC1 overrideDesc = { 0 };
	DXGI_SWAP_CHAIN_FULLSCREEN_DESC fullscreenCopy = { 0 };
	DXGI_SWAP_CHAIN_DESC1 origDescCopy = { 0 };
	
	LogInfo("*** Hooked IDXGIFactory2::CreateSwapChainForHwnd(%p) called\n", This);
	LogInfo("  Device = %p\n", pDevice);
	LogInfo("  SwapChain = %p\n", ppSwapChain);
	LogInfo("  Description1 = %p\n", pDesc);
	LogInfo("  AlphaMode = %i\n", pDesc->AlphaMode);
	LogInfo("  BufferCount = %i\n", pDesc->BufferCount);
	LogInfo("  BufferUsage = %i\n", pDesc->BufferUsage);
	/*LogInfo("  BufferUsage DXGI_USAGE_BACK_BUFFER = %i \n", pDesc->BufferUsage & DXGI_USAGE_BACK_BUFFER);
	LogInfo("  BufferUsage DXGI_USAGE_UNORDERED_ACCESS = %i \n", pDesc->BufferUsage & DXGI_USAGE_UNORDERED_ACCESS);
	LogInfo("  BufferUsage DXGI_USAGE_SHARED = %i \n", pDesc->BufferUsage & DXGI_USAGE_SHARED);
	LogInfo("  BufferUsage DXGI_USAGE_SHADER_INPUT = %i \n", pDesc->BufferUsage & DXGI_USAGE_SHADER_INPUT);
	LogInfo("  BufferUsage DXGI_USAGE_RENDER_TARGET_OUTPUT = %i \n", pDesc->BufferUsage & DXGI_USAGE_RENDER_TARGET_OUTPUT);
	LogInfo("  BufferUsage DXGI_USAGE_READ_ONLY = %i \n", pDesc->BufferUsage & DXGI_USAGE_READ_ONLY);
	LogInfo("  BufferUsage DXGI_USAGE_DISCARD_ON_PRESENT = %i \n", pDesc->BufferUsage & DXGI_USAGE_DISCARD_ON_PRESENT);
	LogInfo("  BufferUsage DXGI_CPU_ACCESS_NONE = %i \n", pDesc->BufferUsage & DXGI_CPU_ACCESS_NONE);
	LogInfo("  BufferUsage DXGI_CPU_ACCESS_DYNAMIC = %i \n", pDesc->BufferUsage & DXGI_CPU_ACCESS_DYNAMIC);
	LogInfo("  BufferUsage DXGI_CPU_ACCESS_READ_WRITE = %i \n", pDesc->BufferUsage & DXGI_CPU_ACCESS_READ_WRITE);
	LogInfo("  BufferUsage DXGI_CPU_ACCESS_SCRATCH = %i \n", pDesc->BufferUsage & DXGI_CPU_ACCESS_SCRATCH);
	LogInfo("  BufferUsage DXGI_CPU_ACCESS_FIELD = %i \n", pDesc->BufferUsage & DXGI_CPU_ACCESS_FIELD);*/
	//DXGI_FORMAT_R8G8B8A8_UNORM_SRGB
	LogInfo("  Flags = %i\n", pDesc->Flags);
	LogInfo("  Format = %i\n", pDesc->Format);
	LogInfo("  Height = %i\n", pDesc->Height);
	LogInfo("  Width = %i\n", pDesc->Width);
	LogInfo("  SwapEffect = %i\n", pDesc->SwapEffect);
	LogInfo("  Scaling = %i\n", pDesc->Scaling);
	LogInfo("  Stereo = %i\n", pDesc->Stereo);
	LogInfo("  FullScreenDescription = %p\n", pFullscreenDesc);
	LogInfo("  RestrictToOutput = %p\n", pRestrictToOutput);

	if (pFullscreenDesc)
	{
		LogInfo("  Windowed = %i\n", pFullscreenDesc->Windowed);
		LogInfo("  Scaling = %i\n", pFullscreenDesc->Scaling);
		LogInfo("  RefreshRate.Denominator = %f\n", pFullscreenDesc->RefreshRate.Denominator);
		LogInfo("  RefreshRate.Numerator = %f\n", pFullscreenDesc->RefreshRate.Numerator);
	}

	// Save window handle so we can translate mouse coordinates to the window:
	G->hWnd = hWnd;
	HWND window = G->hWnd;

	hackerDevice = sort_out_swap_chain_device_mess(&pDevice);

	// The game may pass in NULL for pFullscreenDesc, but we may still want
	// to override it. To keep things simpler we always use our own full
	// screen struct, which is either a copy of the one the game passed in,
	// or specifies windowed mode, which should be equivelent to NULL.
	fullscreenCopy.Windowed = true;
	if (pFullscreenDesc)
		memcpy(&fullscreenCopy, pFullscreenDesc, sizeof(DXGI_SWAP_CHAIN_FULLSCREEN_DESC));

	memcpy(&origDescCopy, pDesc, sizeof(DXGI_SWAP_CHAIN_DESC1));

	ID3D11Device* pDev = nullptr;
	bool dm = (G->gForceStereo == 2 && !FAILED(pDevice->QueryInterface(IID_ID3D11Device, (void**)&pDev)) && pDev && pDev->GetFeatureLevel() >= D3D_FEATURE_LEVEL_11_0 && pDev->GetFeatureLevel() < 0xc000);

	override_factory2_swap_chain(pDesc, &overrideDesc, &fullscreenCopy, hackerDevice->GetPossiblyHookedOrigDevice1(), dm);
	HRESULT hr;
	if (dm)
	{
		if (G->gDirectMode == DirectMode::Nvidia_DX9)
		{
			D3DPRESENT_PARAMETERS d3dpp;
			ZeroMemory(&d3dpp, sizeof(d3dpp));
			D3DDISPLAYMODEEX d3ddm;
			ZeroMemory(&d3ddm, sizeof(d3ddm));

			d3dpp.BackBufferFormat = D3D9BackBufferFormat(pDesc->Format);
			if (pFullscreenDesc)
			{
				d3dpp.Windowed = pFullscreenDesc->Windowed;
				if (!d3dpp.Windowed)
				{
					d3ddm.Size = sizeof(D3DDISPLAYMODEEX);
					d3ddm.Height = pDesc->Height;
					d3ddm.Width = pDesc->Width;
					d3ddm.Format = d3dpp.BackBufferFormat;// D3D9DisplayModeFormat(pDesc->Format);
						//(D3DFORMAT)MFMapDXGIFormatToDX9Format(pDesc->Format);
					d3ddm.RefreshRate = 120;// pFullscreenDesc->RefreshRate.Numerator / pFullscreenDesc->RefreshRate.Denominator;
					d3ddm.ScanLineOrdering = D3DSCANLINEORDERING_PROGRESSIVE;
				}
			}
			else
				d3dpp.Windowed = true;
			if (pDesc->SwapEffect == DXGI_SWAP_EFFECT_FLIP_DISCARD)
				d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;
			else
				d3dpp.SwapEffect = D3DSWAPEFFECT_FLIPEX;

			// (D3DFORMAT)MFMapDXGIFormatToDX9Format(pDesc->Format);
			d3dpp.EnableAutoDepthStencil = false;
			d3dpp.BackBufferCount = pDesc->BufferCount;
			d3dpp.BackBufferHeight = pDesc->Height;
			d3dpp.BackBufferWidth = pDesc->Width;// *2;
			if (!d3dpp.Windowed)
				d3dpp.FullScreen_RefreshRateInHz = 120;// pFullscreenDesc->RefreshRate.Numerator / pFullscreenDesc->RefreshRate.Denominator;
			else
				d3dpp.FullScreen_RefreshRateInHz = 0;
			d3dpp.hDeviceWindow = G->hWnd;
			d3dpp.MultiSampleQuality = 0;
			//pDesc->SampleDesc.Quality;
			d3dpp.MultiSampleType = D3DMULTISAMPLE_NONE;// (D3DMULTISAMPLE_TYPE)pDesc->SampleDesc.Count;
			d3dpp.PresentationInterval = D3DPRESENT_INTERVAL_ONE;
			d3dpp.Flags = D3D9PresentFlags(pDesc->Flags);

			hr = reinterpret_cast<HackerDeviceDirectMode*>(hackerDevice)->InitD3D9Ex(G->hWnd, &d3dpp, d3dpp.Windowed ? nullptr : &d3ddm);

			if (FAILED(hr))
			{
				LogInfo("->Failed result %#x\n\n", hr);
				goto out_release;
			}
			IDirect3DSwapChain9* pSwapChain = nullptr;
			if (FAILED(hr = reinterpret_cast<HackerDeviceDirectMode*>(hackerDevice)->mD3D9Device->GetSwapChain(0, &pSwapChain)))
			{
				LogInfo("->Failed to get d3d9 swapchain, result %#x\n\n", hr);
				goto out_release;
			}
			pSwapChain->Release();
			HackerSwapChain* pHackerSwapChain = nullptr;
			wrap_factory2_swap_chain_hwd_d3d9(reinterpret_cast<HackerDeviceDirectMode*>(hackerDevice), reinterpret_cast<IDirect3DSwapChain9Ex*>(pSwapChain), pDesc ? &overrideDesc : nullptr, &origDescCopy, pFullscreenDesc, This, pRestrictToOutput, nullptr, &pHackerSwapChain);
			*ppSwapChain = pHackerSwapChain;
			/*WNDCLASSEX wndClass;
			LPCWSTR className = L"3Dmigoto";
			wndClass.cbSize = sizeof(wndClass);
			wndClass.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
			wndClass.lpfnWndProc = (WNDPROC)GetWindowLong(G->hWnd, GWLP_WNDPROC);
			wndClass.cbClsExtra = 0;
			wndClass.cbWndExtra = 0;
			wndClass.hInstance = GetModuleHandle(0);
			wndClass.hIcon = 0;
			wndClass.hCursor = NULL;
			wndClass.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
			wndClass.lpszMenuName = NULL;
			wndClass.lpszClassName = className;
			wndClass.hIconSm = 0;
			wndClass.hIconSm = 0;
			HRESULT rhr = RegisterClassEx(&wndClass);
			window = CreateWindow(className, L"3Dmigoto hidden", WS_OVERLAPPEDWINDOW, 0, 0, pDesc->Width,
				pDesc->Height, GetDesktopWindow(), NULL, GetModuleHandle(0), NULL);
			fullscreenCopy.Windowed = true;*/
		}
		else
		{
			if (G->gDirectMode == DirectMode::Nvidia_DX11) {
				NvAPIOverride();
				if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(hackerDevice->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO))
					LogInfo("    failed to force stereo creation mode for direct mode.\n");
			}
			get_tls()->hooking_quirk_protection = true;
			hr = fnOrigCreateSwapChainForHwnd(This, pDevice, window, pDesc ? &overrideDesc : nullptr, &fullscreenCopy, pRestrictToOutput, ppSwapChain);
			get_tls()->hooking_quirk_protection = false;
			if (G->gDirectMode == DirectMode::Nvidia_DX11) {
				NvAPIOverride();
				if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(hackerDevice->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO))
					LogInfo("    failed to force mono creation mode for direct mode.\n");
			}
			if (FAILED(hr))
			{
				LogInfo("->Failed result %#x\n\n", hr);
				goto out_release;
			}

			wrap_factory2_swap_chain(reinterpret_cast<HackerDeviceDirectMode*>(hackerDevice), ppSwapChain, pDesc ? &overrideDesc : nullptr, &origDescCopy, &fullscreenCopy, pFullscreenDesc);
		}
	}
	else {
		get_tls()->hooking_quirk_protection = true;
		hr = fnOrigCreateSwapChainForHwnd(This, pDevice, window, pDesc ? &overrideDesc : nullptr, &fullscreenCopy, pRestrictToOutput, ppSwapChain);
		get_tls()->hooking_quirk_protection = false;

		if (FAILED(hr))
		{
			LogInfo("->Failed result %#x\n\n", hr);
			goto out_release;
		}

		wrap_factory2_swap_chain(hackerDevice, ppSwapChain, pDesc ? &overrideDesc : nullptr, &origDescCopy, &fullscreenCopy, pFullscreenDesc);
	}

	
	/*if (G->gForceStereo == 2 && G->gDirectMode == 0)
	{
		IDXGIDevice1* pDXGIDevice;
		hr = hackerDevice->GetPassThroughOrigDevice1()->QueryInterface(__uuidof(IDXGIDevice1), (void **)&pDXGIDevice);
		UINT latency;
		pDXGIDevice->GetMaximumFrameLatency(&latency);
		if (latency < 2)
			pDXGIDevice->SetMaximumFrameLatency(2);
	}*/

	LogInfo("->return result %#x\n", hr);
out_release:
	if (hackerDevice)
		hackerDevice->Release();
	return hr;
}

// This is used for Windows Store apps:

HRESULT(__stdcall *fnOrigCreateSwapChainForCoreWindow)(
	IDXGIFactory2 * This,
	/* [annotation][in] */
	_In_  IUnknown *pDevice,
	/* [annotation][in] */
	_In_  IUnknown *pWindow,
	/* [annotation][in] */
	_In_  const DXGI_SWAP_CHAIN_DESC1 *pDesc,
	/* [annotation][in] */
	_In_opt_  IDXGIOutput *pRestrictToOutput,
	/* [annotation][out] */
	_COM_Outptr_  IDXGISwapChain1 **ppSwapChain) = nullptr;

HRESULT __stdcall Hooked_CreateSwapChainForCoreWindow(
	IDXGIFactory2 * This,
	/* [annotation][in] */
	_In_  IUnknown *pDevice,
	/* [annotation][in] */
	_In_  IUnknown *pWindow,
	/* [annotation][in] */
	_In_  const DXGI_SWAP_CHAIN_DESC1 *pDesc,
	/* [annotation][in] */
	_In_opt_  IDXGIOutput *pRestrictToOutput,
	/* [annotation][out] */
	_COM_Outptr_  IDXGISwapChain1 **ppSwapChain)
{
	if (get_tls()->hooking_quirk_protection) {
		LogInfo("Hooking Quirk: Unexpected call back into IDXGIFactory2::CreateSwapChainForCoreWindow, passing through\n");
		// No known cases
		return fnOrigCreateSwapChainForCoreWindow(This, pDevice, pWindow, pDesc, pRestrictToOutput, ppSwapChain);
	}
	HRESULT hr;
	HackerDevice *hackerDevice = NULL;
	DXGI_SWAP_CHAIN_DESC1 overrideDesc = { 0 };
	DXGI_SWAP_CHAIN_DESC1 origDescCopy = { 0 };

	LogInfo("*** Hooked IDXGIFactory2::CreateSwapChainForCoreWindow(%p) called\n", This);
	LogInfo("  Device = %p\n", pDevice);
	LogInfo("  SwapChain = %p\n", ppSwapChain);
	LogInfo("  Description1 = %p\n", pDesc);

	memcpy(&origDescCopy, pDesc, sizeof(DXGI_SWAP_CHAIN_DESC1));

	// FIXME: Need the hWnd for mouse support

	//ICoreWindowInterop::get_WindowHandle

	hackerDevice = sort_out_swap_chain_device_mess(&pDevice);

	ID3D11Device* pDev = nullptr;
	bool dm = (G->gForceStereo == 2 && !FAILED(pDevice->QueryInterface(IID_ID3D11Device, (void**)&pDev)) && pDev && pDev->GetFeatureLevel() >= D3D_FEATURE_LEVEL_11_0 && pDev->GetFeatureLevel() < 0xc000);

	override_factory2_swap_chain(pDesc, &overrideDesc, NULL, hackerDevice->GetPossiblyHookedOrigDevice1(), dm);

	if (dm)
	{
		if (G->gDirectMode == DirectMode::Nvidia_DX9) {
			if (FAILED(d3d9_swap_chain(reinterpret_cast<HackerDeviceDirectMode*>(hackerDevice), pDesc, pDesc ? &overrideDesc : nullptr, &origDescCopy, ppSwapChain, This, pRestrictToOutput, pWindow)))
				goto out_release;
		}
		else
		{
			get_tls()->hooking_quirk_protection = true;
			HRESULT hr = fnOrigCreateSwapChainForCoreWindow(This, pDevice, pWindow, pDesc ? &overrideDesc : nullptr, pRestrictToOutput, ppSwapChain);
			get_tls()->hooking_quirk_protection = false;

			if (FAILED(hr))
			{
				LogInfo("->Failed result %#x\n\n", hr);
				goto out_release;
			}
			//wrap_factory2_swap_chain(reinterpret_cast<HackerDeviceDirectMode*>(hackerDevice), ppSwapChain, pDesc);
			wrap_factory2_swap_chain(reinterpret_cast<HackerDeviceDirectMode*>(hackerDevice), ppSwapChain, pDesc ? &overrideDesc : nullptr, &origDescCopy, nullptr, nullptr);
		}
	}
	else {
		if (G->gDirectMode == DirectMode::Nvidia_DX11) {
			NvAPIOverride();
			if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(hackerDevice->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO))
				LogInfo("    failed to force stereo creation mode for direct mode.\n");
		}
		get_tls()->hooking_quirk_protection = true;
		HRESULT hr = fnOrigCreateSwapChainForCoreWindow(This, pDevice, pWindow, pDesc ? &overrideDesc : nullptr, pRestrictToOutput, ppSwapChain);
		get_tls()->hooking_quirk_protection = false;
		if (G->gDirectMode == DirectMode::Nvidia_DX11) {
			NvAPIOverride();
			if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(hackerDevice->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO))
				LogInfo("    failed to force mono creation mode for direct mode.\n");
		}
		if (FAILED(hr))
		{
			LogInfo("->Failed result %#x\n\n", hr);
			goto out_release;
		}
		wrap_factory2_swap_chain(hackerDevice, ppSwapChain, pDesc ? &overrideDesc : nullptr, &origDescCopy, nullptr, nullptr);
	}
	LogInfo("->return result %#x\n", hr);
out_release:
	if (hackerDevice)
		hackerDevice->Release();
	return hr;
}

// Not sure we actually care about anything using DirectComposition, but for
// completeness do so anyway, since it is virtually identical to the last two
// anyway, just with no window.

HRESULT(__stdcall *fnOrigCreateSwapChainForComposition)(
	IDXGIFactory2 * This,
	/* [annotation][in] */
	_In_  IUnknown *pDevice,
	/* [annotation][in] */
	_In_  const DXGI_SWAP_CHAIN_DESC1 *pDesc,
	/* [annotation][in] */
	_In_opt_  IDXGIOutput *pRestrictToOutput,
	/* [annotation][out] */
	_COM_Outptr_  IDXGISwapChain1 **ppSwapChain) = nullptr;

HRESULT __stdcall Hooked_CreateSwapChainForComposition(
	IDXGIFactory2 * This,
	/* [annotation][in] */
	_In_  IUnknown *pDevice,
	/* [annotation][in] */
	_In_  const DXGI_SWAP_CHAIN_DESC1 *pDesc,
	/* [annotation][in] */
	_In_opt_  IDXGIOutput *pRestrictToOutput,
	/* [annotation][out] */
	_COM_Outptr_  IDXGISwapChain1 **ppSwapChain)
{
	if (get_tls()->hooking_quirk_protection) {
		LogInfo("Hooking Quirk: Unexpected call back into IDXGIFactory2::CreateSwapChainForComposition, passing through\n");
		// No known cases
		return fnOrigCreateSwapChainForComposition(This, pDevice, pDesc, pRestrictToOutput, ppSwapChain);
	}

	HRESULT hr;
	HackerDevice* hackerDevice = NULL;
	DXGI_SWAP_CHAIN_DESC1 overrideDesc = { 0 };
	DXGI_SWAP_CHAIN_DESC1 origDescCopy = { 0 };

	LogInfo("*** Hooked IDXGIFactory2::CreateSwapChainForComposition(%p) called\n", This);
	LogInfo("  Device = %p\n", pDevice);
	LogInfo("  SwapChain = %p\n", ppSwapChain);
	LogInfo("  Description1 = %p\n", pDesc);

	// FIXME: Need the hWnd for mouse support

	hackerDevice = sort_out_swap_chain_device_mess(&pDevice);

	ID3D11Device* pDev = nullptr;
	bool dm = (G->gForceStereo == 2 && !FAILED(pDevice->QueryInterface(IID_ID3D11Device, (void**)&pDev)) && pDev && pDev->GetFeatureLevel() >= D3D_FEATURE_LEVEL_11_0 && pDev->GetFeatureLevel() < 0xc000);

	override_factory2_swap_chain(pDesc, &overrideDesc, NULL, hackerDevice->GetPossiblyHookedOrigDevice1(), dm);
	memcpy(&origDescCopy, pDesc, sizeof(DXGI_SWAP_CHAIN_DESC1));

	// FIXME: Need the hWnd for mouse support

	/*hackerDevice = sort_out_swap_chain_device_mess(&pDevice);

	override_factory2_swap_chain(&pDesc, &descCopy, NULL, hackerDevice->GetPossiblyHookedOrigDevice1());*/

	if (dm)
	{
		if (G->gDirectMode == DirectMode::Nvidia_DX9) {
			if (FAILED(d3d9_swap_chain(reinterpret_cast<HackerDeviceDirectMode*>(hackerDevice), pDesc, pDesc ? &overrideDesc : nullptr, &origDescCopy, ppSwapChain, This, pRestrictToOutput, nullptr)))
				goto out_release;
		}
		else
		{
			get_tls()->hooking_quirk_protection = true;
			HRESULT hr = fnOrigCreateSwapChainForComposition(This, pDevice, pDesc ? &overrideDesc : nullptr, pRestrictToOutput, ppSwapChain);
			get_tls()->hooking_quirk_protection = false;

			if (FAILED(hr))
			{
				LogInfo("->Failed result %#x\n\n", hr);
				goto out_release;
			}
			//wrap_factory2_swap_chain(reinterpret_cast<HackerDeviceDirectMode*>(hackerDevice), ppSwapChain, pDesc);
			wrap_factory2_swap_chain(reinterpret_cast<HackerDeviceDirectMode*>(hackerDevice), ppSwapChain, pDesc ? &overrideDesc : nullptr, &origDescCopy, nullptr, nullptr);
		}
	}
	else {
		if (G->gDirectMode == DirectMode::Nvidia_DX11) {
			NvAPIOverride();
			if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(hackerDevice->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO))
				LogInfo("    failed to force stereo creation mode for direct mode.\n");
		}
		get_tls()->hooking_quirk_protection = true;
		HRESULT hr = fnOrigCreateSwapChainForComposition(This, pDevice, pDesc ? &overrideDesc : nullptr, pRestrictToOutput, ppSwapChain);
		get_tls()->hooking_quirk_protection = false;
		if (G->gDirectMode == DirectMode::Nvidia_DX11) {
			NvAPIOverride();
			if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(hackerDevice->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO))
				LogInfo("    failed to mono stereo creation mode for direct mode.\n");
		}
		if (FAILED(hr))
		{
			LogInfo("->Failed result %#x\n\n", hr);
			goto out_release;
		}
		wrap_factory2_swap_chain(hackerDevice, ppSwapChain, pDesc ? &overrideDesc : nullptr, &origDescCopy, nullptr, nullptr);
	}
	LogInfo("->return result %#x\n", hr);

	//get_tls()->hooking_quirk_protection = true;
	//HRESULT hr = fnOrigCreateSwapChainForComposition(This, pDevice, pDesc, pRestrictToOutput, ppSwapChain);
	//get_tls()->hooking_quirk_protection = false;
	//if (FAILED(hr))
	//{
	//	LogInfo("->Failed result %#x\n\n", hr);
	//	goto out_release;
	//}

	//if (G->gForceStereo == 2)
	//	wrap_factory2_swap_chain(reinterpret_cast<HackerDeviceDirectMode*>(hackerDevice), ppSwapChain, pDesc);
	//else
	//	wrap_factory2_swap_chain(hackerDevice, ppSwapChain, pDesc);

	//LogInfo("->return result %#x\n", hr);
out_release:
	if (hackerDevice)
		hackerDevice->Release();
	return hr;
}

// -----------------------------------------------------------------------------
// This hook should work in all variants, including the CreateSwapChain1
// and CreateSwapChainForHwnd

static void HookFactory2CreateSwapChainMethods(IDXGIFactory2* dxgiFactory)
{
	DWORD dwOsErr;
	SIZE_T hook_id;

	LogInfo("*** IDXGIFactory2 creating hooks for CreateSwapChain variants. \n");

	dwOsErr = cHookMgr.Hook(&hook_id, (void**)&fnOrigCreateSwapChainForHwnd,
		lpvtbl_CreateSwapChainForHwnd(dxgiFactory), Hooked_CreateSwapChainForHwnd, 0);

	if (dwOsErr == ERROR_SUCCESS)
		LogInfo("  Successfully installed IDXGIFactory2->CreateSwapChainForHwnd hook.\n");
	else
		LogInfo("  *** Failed install IDXGIFactory2->CreateSwapChainForHwnd hook.\n");


	dwOsErr = cHookMgr.Hook(&hook_id, (void**)&fnOrigCreateSwapChainForCoreWindow,
		lpvtbl_CreateSwapChainForCoreWindow(dxgiFactory), Hooked_CreateSwapChainForCoreWindow, 0);

	if (dwOsErr == ERROR_SUCCESS)
		LogInfo("  Successfully installed IDXGIFactory2->CreateSwapChainForCoreWindow hook.\n");
	else
		LogInfo("  *** Failed install IDXGIFactory2->CreateSwapChainForCoreWindow hook.\n");


	dwOsErr = cHookMgr.Hook(&hook_id, (void**)&fnOrigCreateSwapChainForComposition,
		lpvtbl_CreateSwapChainForComposition(dxgiFactory), Hooked_CreateSwapChainForComposition, 0);

	if (dwOsErr == ERROR_SUCCESS)
		LogInfo("  Successfully installed IDXGIFactory2->CreateSwapChainForComposition hook.\n");
	else
		LogInfo("  *** Failed install IDXGIFactory2->CreateSwapChainForComposition hook.\n");
}

// -----------------------------------------------------------------------------

static HRESULT(__stdcall *fnOrigCreateSwapChain)(
	IDXGIFactory * This,
	/* [annotation][in] */
	_In_  IUnknown *pDevice,
	/* [annotation][in] */
	_In_  DXGI_SWAP_CHAIN_DESC *pDesc,
	/* [annotation][out] */
	_Out_  IDXGISwapChain **ppSwapChain) = nullptr;


// Actual hook for any IDXGICreateSwapChain calls the game makes.
//
// There are two primary paths that can arrive here.
//
// ---1. d3d11->CreateDeviceAndSwapChain
//	This path arrives here with a normal ID3D11Device1 device, not a HackerDevice.
//	This is called implictly from the middle of CreateDeviceAndSwapChain by
//	merit of the fact that we have hooked that call. This is really an
//	implementation detail of DirectX and (nowadays) we explicitly want to
//	ignore this call, which we do via the reentrant hooking quirk
//	detection. Our CreateDeviceAndSwapChain wrapper will handle wrapping
//	the swap chain in this case.
//
//	Note that the Steam overlay is known to rely on this same DirectX
//	implementation detail and in the past we inadvertently bypassed them by
//	redirecting the swap chain creation in CreateDeviceAndSwapChain
//	ourselves in such a way that their hook may never have been called,
//	depending on which tool managed to hook in first (3DMigoto getting in
//	first was the fail case as we could then call the original
//	CreateSwapChain without going through Steam's hook).
//
// 2. IDXGIFactory->CreateSwapChain after CreateDevice
//	This path requires a pDevice passed in, which is a HackerDevice.  This is the
//	secret path, where they take the Device and QueryInterface to get IDXGIDevice
//	up to getting Factory, where they call CreateSwapChain. In this path, we can
//	expect the input pDevice to have already been setup as a HackerDevice.
//
//	It's not really secret, given the procedure is readily documented on MSDN:
//	https://docs.microsoft.com/en-gb/windows/desktop/api/dxgi/nn-dxgi-idxgifactory#remarks
//	  -DSS
//
//
// In prior code, we were looking for possible IDXGIDevice's as the pDevice input.
// That should not be a problem now, because we are specifically trying to cast
// that input into an ID3D11Device1 using QueryInterface.  Leaving the original
// code commented out at the bottom of the file, for reference.

HRESULT __stdcall Hooked_CreateSwapChain(
	IDXGIFactory * This,
	/* [annotation][in] */
	_In_  IUnknown *pDevice,
	/* [annotation][in] */
	_In_  DXGI_SWAP_CHAIN_DESC *pDesc,
	/* [annotation][out] */
	_Out_  IDXGISwapChain **ppSwapChain)
{
	if (get_tls()->hooking_quirk_protection) {
		LogInfo("Hooking Quirk: Unexpected call back into IDXGIFactory::CreateSwapChain, passing through\n");
		// Known case: DirectX implements D3D11CreateDeviceAndSwapChain
		//             by calling DXGIFactory::CreateSwapChain (if
		//             ppSwapChain is not NULL), triggering this if we
		//             call the former and have hooked the later.
		//             Note that the Steam overlay depends on this.
		return fnOrigCreateSwapChain(This, pDevice, pDesc, ppSwapChain);
	}

	LogInfo("\n*** Hooked IDXGIFactory::CreateSwapChain(%p) called\n", This);
	LogInfo("  Device = %p\n", pDevice);
	LogInfo("  SwapChain = %p\n", ppSwapChain);
	LogInfo("  Description = %p\n", pDesc);

	HackerDevice *hackerDevice = NULL;
	DXGI_SWAP_CHAIN_DESC origSwapChainDesc = *pDesc;

	//pDevice->AddRef();
	//ULONG test = pDevice->Release();

	hackerDevice = sort_out_swap_chain_device_mess(&pDevice);

	//pDevice->AddRef();
	//test = pDevice->Release();
	ID3D11Device* pDev = nullptr;
	bool dm = (G->gForceStereo == 2 && !FAILED(pDevice->QueryInterface(IID_ID3D11Device, (void**)&pDev)) && pDev && pDev->GetFeatureLevel() >= D3D_FEATURE_LEVEL_11_0 && pDev->GetFeatureLevel() < 0xc000);

	override_swap_chain(pDesc, &origSwapChainDesc, hackerDevice->GetPossiblyHookedOrigDevice1(), dm);
	HRESULT hr;
	if (dm)
	{
		if (G->gDirectMode == DirectMode::Nvidia_DX9)
		{
			D3DPRESENT_PARAMETERS d3dpp;
			ZeroMemory(&d3dpp, sizeof(d3dpp));
			D3DDISPLAYMODEEX d3ddm;
			ZeroMemory(&d3ddm, sizeof(d3ddm));
			d3dpp.Windowed = pDesc->Windowed;
			d3dpp.BackBufferFormat = D3D9BackBufferFormat(pDesc->BufferDesc.Format);
			if (!pDesc->Windowed)
			{
				d3dpp.FullScreen_RefreshRateInHz = 120;// pDesc->BufferDesc.RefreshRate.Numerator / pDesc->BufferDesc.RefreshRate.Denominator;

				d3ddm.Size = sizeof(D3DDISPLAYMODEEX);
				d3ddm.Height = pDesc->BufferDesc.Height;
				d3ddm.Width = pDesc->BufferDesc.Width;
				d3ddm.Format = d3dpp.BackBufferFormat;// D3D9DisplayModeFormat(pDesc->BufferDesc.Format);
				d3ddm.RefreshRate = 120;// pDesc->BufferDesc.RefreshRate.Numerator / pDesc->BufferDesc.RefreshRate.Denominator;
				d3ddm.ScanLineOrdering = D3DSCANLINEORDERING_PROGRESSIVE;
			}
			else
				d3dpp.FullScreen_RefreshRateInHz = 0;
			if (pDesc->SwapEffect == DXGI_SWAP_EFFECT_FLIP_DISCARD)
				d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;
			else
				d3dpp.SwapEffect = D3DSWAPEFFECT_FLIPEX;

			d3dpp.EnableAutoDepthStencil = false;
			d3dpp.BackBufferCount = pDesc->BufferCount;
			d3dpp.BackBufferHeight = pDesc->BufferDesc.Height;
			d3dpp.BackBufferWidth = pDesc->BufferDesc.Width;// *2;

			d3dpp.hDeviceWindow = G->hWnd;
			d3dpp.MultiSampleQuality = 0;// pDesc->SampleDesc.Quality;
			d3dpp.MultiSampleType = D3DMULTISAMPLE_NONE;// (D3DMULTISAMPLE_TYPE)pDesc->SampleDesc.Count;
			d3dpp.PresentationInterval = D3DPRESENT_INTERVAL_ONE;
			d3dpp.Flags = D3D9PresentFlags(pDesc->Flags);

			hr = reinterpret_cast<HackerDeviceDirectMode*>(hackerDevice)->InitD3D9Ex(G->hWnd, &d3dpp, d3dpp.Windowed ? nullptr : &d3ddm);

			if (FAILED(hr))
			{
				LogInfo("->Failed result %#x\n\n", hr);
				goto out_release;
			}
			IDirect3DSwapChain9* pSwapChain = nullptr;
			if (FAILED(hr = reinterpret_cast<HackerDeviceDirectMode*>(hackerDevice)->mD3D9Device->GetSwapChain(0, &pSwapChain)))
			{
				LogInfo("->Failed to get d3d9 swapchain, result %#x\n\n", hr);
				goto out_release;
			}
			pSwapChain->Release();

			IDXGISwapChain* retChain = ppSwapChain ? *ppSwapChain : nullptr;
			LogInfo("  CreateSwapChain returned handle = %p\n", retChain);
			analyse_iunknown(retChain);

			HackerSwapChain* pHackerSwapChain = nullptr;
			wrap_swap_chain_d3d9(This, reinterpret_cast<HackerDeviceDirectMode*>(hackerDevice), reinterpret_cast<IDirect3DSwapChain9Ex*>(pSwapChain), pDesc, &origSwapChainDesc, &pHackerSwapChain);
			*ppSwapChain = pHackerSwapChain;
		}
		else {
			if (G->gDirectMode == DirectMode::Nvidia_DX11) {
				NvAPIOverride();
				if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(hackerDevice->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO))
					LogInfo("    failed to force stereo creation mode for direct mode.\n");
			}
			get_tls()->hooking_quirk_protection = true;
			hr = fnOrigCreateSwapChain(This, pDevice, pDesc, ppSwapChain);
			get_tls()->hooking_quirk_protection = false;
			if (G->gDirectMode == DirectMode::Nvidia_DX11) {
				NvAPIOverride();
				if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(hackerDevice->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO))
					LogInfo("    failed to force mono creation mode for direct mode.\n");
			}
			if (FAILED(hr))
			{
				LogInfo("->Failed result %#x\n\n", hr);
				goto out_release;
			}

			IDXGISwapChain* retChain = ppSwapChain ? *ppSwapChain : nullptr;
			LogInfo("  CreateSwapChain returned handle = %p\n", retChain);
			analyse_iunknown(retChain);

			wrap_swap_chain(reinterpret_cast<HackerDeviceDirectMode*>(hackerDevice), ppSwapChain, pDesc, &origSwapChainDesc);
		}
	}
	else {
	
		get_tls()->hooking_quirk_protection = true;
		hr = fnOrigCreateSwapChain(This, pDevice, pDesc, ppSwapChain);
		get_tls()->hooking_quirk_protection = false;
		if (FAILED(hr))
		{
			LogInfo("->Failed result %#x\n\n", hr);
			goto out_release;
		}

		IDXGISwapChain *retChain = ppSwapChain ? *ppSwapChain : nullptr;
		LogInfo("  CreateSwapChain returned handle = %p\n", retChain);
		analyse_iunknown(retChain);

		wrap_swap_chain(hackerDevice, ppSwapChain, pDesc, &origSwapChainDesc);

	}
	LogInfo("->IDXGIFactory::CreateSwapChain return result %#x\n\n", hr);
out_release:
	*pDesc = origSwapChainDesc;
	if (hackerDevice)
		hackerDevice->Release();
	return hr;
}


// -----------------------------------------------------------------------------
// This hook should work in all variants, including the CreateSwapChain1
// and CreateSwapChainForHwnd

static void HookCreateSwapChain(void* factory)
{
	LogInfo("*** IDXGIFactory creating hook for CreateSwapChain. \n");

	IDXGIFactory* dxgiFactory = reinterpret_cast<IDXGIFactory*>(factory);

	SIZE_T hook_id;
	DWORD dwOsErr = cHookMgr.Hook(&hook_id, (void**)&fnOrigCreateSwapChain,
		lpvtbl_CreateSwapChain(dxgiFactory), Hooked_CreateSwapChain, 0);

	if (dwOsErr == ERROR_SUCCESS)
		LogInfo("  Successfully installed IDXGIFactory->CreateSwapChain hook.\n");
	else
		LogInfo("  *** Failed install IDXGIFactory->CreateSwapChain hook.\n");
}


// -----------------------------------------------------------------------------
// Actual function called by the game for every CreateDXGIFactory they make.
// This is only called for the in-process game, not system wide.
//
// We are going to always upcast to an IDXGIFactory2 for any calls here.
// The only time we'll not use Factory2 is on Win7 without the evil update.

HRESULT(__stdcall *fnOrigCreateDXGIFactory)(
	REFIID riid,
	_Out_ void   **ppFactory
	) = CreateDXGIFactory;

HRESULT __stdcall Hooked_CreateDXGIFactory(REFIID riid, void **ppFactory)
{
	LogInfo("*** Hooked_CreateDXGIFactory called with riid: %s\n", NameFromIID(riid).c_str());

	// If this happens to be first call from the game, let's make sure to load
	// up our d3d11.dll and the .ini file.
	InitD311();

	// If we are being requested to create a DXGIFactory2, lie and say it's not possible.
	if (riid == __uuidof(IDXGIFactory2) && !G->enable_platform_update)
	{
		LogInfo("  returns E_NOINTERFACE as error for IDXGIFactory2.\n");
		*ppFactory = NULL;
		return E_NOINTERFACE;
	}

	HRESULT hr = fnOrigCreateDXGIFactory(riid, ppFactory);
	if (FAILED(hr))
	{
		LogInfo("->failed with HRESULT=%x\n", hr);
		return hr;
	}

	if (!fnOrigCreateSwapChain)
		HookCreateSwapChain(*ppFactory);

	// With the addition of the platform_update, we need to allow for specifically
	// creating a DXGIFactory2 instead of DXGIFactory1.  We want to always upcast
	// the highest supported object for each scenario, to properly suppport
	// QueryInterface and GetParent upcasts.

	IUnknown* factoryUnknown = reinterpret_cast<IUnknown*>(*ppFactory);
	IDXGIFactory2* dxgiFactory = reinterpret_cast<IDXGIFactory2*>(*ppFactory);
	HRESULT res = factoryUnknown->QueryInterface(IID_PPV_ARGS(&dxgiFactory));
	if (SUCCEEDED(res))
	{
		factoryUnknown->Release();
		*ppFactory = (void*)dxgiFactory;
		LogInfo("  Upcast QueryInterface(IDXGIFactory2) returned result = %x, factory = %p\n", res, dxgiFactory);

		if (!fnOrigCreateSwapChainForHwnd)
			HookFactory2CreateSwapChainMethods(dxgiFactory);
	}

	LogInfo("  CreateDXGIFactory returned factory = %p, result = %x\n", *ppFactory, hr);
	return hr;
}


// -----------------------------------------------------------------------------
//
// We are going to always upcast to an IDXGIFactory2 for any calls here.
// The only time we'll not use Factory2 is on Win7 without the evil update.
//
// ToDo: It is probably possible for a game to fetch a Factory2 via QueryInterface,
//  and we might need to hook that as well.  However, in order to Query, they
//  need a Factory or Factory1 to do so, which will call us here anyway.  At least
//  until Win10, where the d3d11.dll also then includes CreateDXGIFactory2. We only 
//  really care about installing a hook for CreateSwapChain which will still get done.

HRESULT(__stdcall *fnOrigCreateDXGIFactory1)(
	REFIID riid,
	_Out_ void   **ppFactory
	) = CreateDXGIFactory1;

HRESULT __stdcall Hooked_CreateDXGIFactory1(REFIID riid, void **ppFactory1)
{
	LogInfo("*** Hooked_CreateDXGIFactory1 called with riid: %s\n", NameFromIID(riid).c_str());

	// If this happens to be first call from the game, let's make sure to load
	// up our d3d11.dll and the .ini file.
	InitD311();

	// If we are being requested to create a DXGIFactory2, lie and say it's not possible.
	if (riid == __uuidof(IDXGIFactory2) && !G->enable_platform_update)
	{
		LogInfo("  returns E_NOINTERFACE as error for IDXGIFactory2.\n");
		*ppFactory1 = NULL;
		return E_NOINTERFACE;
	}

	// Call original factory, regardless of what they requested, to keep the
	// same expected sequence from their perspective.  (Which includes refcounts)
	HRESULT hr = fnOrigCreateDXGIFactory1(riid, ppFactory1);
	if (FAILED(hr))
	{
		LogInfo("->failed with HRESULT=%x\n", hr);
		return hr;
	}

	if (!fnOrigCreateSwapChain)
		HookCreateSwapChain(*ppFactory1);

	// With the addition of the platform_update, we need to allow for specifically
	// creating a DXGIFactory2 instead of DXGIFactory1.  We want to always upcast
	// the highest supported object for each scenario, to properly suppport
	// QueryInterface and GetParent upcasts.

	IUnknown* factoryUnknown = reinterpret_cast<IUnknown*>(*ppFactory1);
	IDXGIFactory2* dxgiFactory = reinterpret_cast<IDXGIFactory2*>(*ppFactory1);
	HRESULT res = factoryUnknown->QueryInterface(IID_PPV_ARGS(&dxgiFactory));
	if (SUCCEEDED(res))
	{
		factoryUnknown->Release();
		*ppFactory1 = (void*)dxgiFactory;
		LogInfo("  Upcast QueryInterface(IDXGIFactory2) returned result = %x, factory = %p\n", res, dxgiFactory);

		if (!fnOrigCreateSwapChainForHwnd)
			HookFactory2CreateSwapChainMethods(dxgiFactory);
	}

	LogInfo("  CreateDXGIFactory1 returned factory = %p, result = %x\n", *ppFactory1, hr);
	return hr;
}

// We cannot statically initialise this, since the function doesn't exist until
// Win 8.1, and refering to it would prevent the dynamic linker from loading us
// on Win 7 (this warning is only applicable to the vs2015 branch with newer
// Windows SDKs, since it is not possible to refer to this on the older SDK):
HRESULT(__stdcall *fnOrigCreateDXGIFactory2)(
	UINT Flags,
	REFIID riid,
	_Out_ void   **ppFactory
	) = nullptr;

HRESULT __stdcall Hooked_CreateDXGIFactory2(UINT Flags, REFIID riid, void **ppFactory2)
{
	LogInfo("*** Hooked_CreateDXGIFactory2 called with riid: %s\n", NameFromIID(riid).c_str());

	// If this happens to be first call from the game, let's make sure to load
	// up our d3d11.dll and the .ini file.
	InitD311();

	// If we are being requested to create a DXGIFactory2, lie and say it's not possible.
	if (riid == __uuidof(IDXGIFactory2) && !G->enable_platform_update)
	{
		LogInfo("  returns E_NOINTERFACE as error for IDXGIFactory2.\n");
		*ppFactory2 = NULL;
		return E_NOINTERFACE;
	}

	// Call original factory, regardless of what they requested, to keep the
	// same expected sequence from their perspective.  (Which includes refcounts)
	HRESULT hr = fnOrigCreateDXGIFactory2(Flags, riid, ppFactory2);
	if (FAILED(hr))
	{
		LogInfo("->failed with HRESULT=%x\n", hr);
		return hr;
	}

	if (!fnOrigCreateSwapChain)
		HookCreateSwapChain(*ppFactory2);

	// We still upcast, even in CreateDXGIFactory2, because the game could
	// have passed a lower version riid, and this way is safer. The version
	// of this function isn't actually strongly related to the interface
	// version it returns at all - CreateFactory2 is for DXGI 1.3, but
	// really it just has an extra flags field compared to the previous
	// version. There's also a Factory 4, 5 and 6, but no CreateFactory 4,
	// 5 or 6 - the version numbers aren't related.

	IUnknown* factoryUnknown = reinterpret_cast<IUnknown*>(*ppFactory2);
	IDXGIFactory2* dxgiFactory = reinterpret_cast<IDXGIFactory2*>(*ppFactory2);
	HRESULT res = factoryUnknown->QueryInterface(IID_PPV_ARGS(&dxgiFactory));
	if (SUCCEEDED(res))
	{
		factoryUnknown->Release();
		*ppFactory2 = (void*)dxgiFactory;
		LogInfo("  Upcast QueryInterface(IDXGIFactory2) returned result = %x, factory = %p\n", res, dxgiFactory);

		if (!fnOrigCreateSwapChainForHwnd)
			HookFactory2CreateSwapChainMethods(dxgiFactory);
	}

	LogInfo("  CreateDXGIFactory2 returned factory = %p, result = %x\n", *ppFactory2, hr);
	return hr;
}

// -----------------------------------------------------------------------------

// Some partly obsolete comments, but still maybe worthwhile as thoughts on DXGI.

// The hooks need to be installed late, and cannot be installed during DLLMain, because
// they need to be installed in the COM object vtable itself, and the order cannot be
// defined that early.  Because the documentation says it's not viable at DLLMain time,
// we'll install these hooks at InitD311() time, essentially the first call of D3D11.
// 
// The piece we care about in DXGI is the swap chain, and we don't otherwise have a
// good way to access it.  It can be created directly via DXGI, and not through 
// CreateDeviceAndSwapChain.
//
// Not certain, but it seems likely that we only need to hook a given instance of the
// calls we want, because they are not true objects with attached vtables, they have
// a non-standard vtable/indexing system, and the main differentiator is the object
// passed in as 'this'.  
//
// After much experimentation and study, it seems clear that we should use the in-proc
// version of Deviare. I tried to see if Deviare2 would be a match, but they have a 
// funny event callback mechanism that requires an ATL object connection, and is not
// really suited for same-process operations.  It's really built with separate
// processes in mind.

// For this object, we want to use the CINTERFACE, not the C++ interface.
// The reason is that it allows us easy access to the COM object vtable, which
// we need to hook in order to override the functions.  Once we include dxgi.h
// it will be defined with C headers instead.
//
// This is a little odd, but it's the way that Detours hooks COM objects, and
// thus it seems superior to the Nektra approach of groping the vtable directly
// using constants and void* pointers.
// 
// This is only used for .cpp file here, not the .h file, because otherwise other
// units get compiled with this CINTERFACE, which wrecks their calling out.


// -----------------------------------------------------------------------------
// Functionality removed during refactoring.
// 
// These are here, because our HackerDXGI is only HackerSwapChain now.
// If we want these calls, we'll need to add further hooks here.


//STDMETHODIMP HackerDXGIFactory::MakeWindowAssociation(THIS_
//	HWND WindowHandle,
//	UINT Flags)
//{
//	if (LogFile)
//	{
//		LogInfo("HackerDXGIFactory::MakeWindowAssociation(%s@%p) called with WindowHandle = %p, Flags = %x\n", type_name(this), this, WindowHandle, Flags);
//		if (Flags) LogInfoNoNL("  Flags =");
//		if (Flags & DXGI_MWA_NO_WINDOW_CHANGES) LogInfoNoNL(" DXGI_MWA_NO_WINDOW_CHANGES(no monitoring)");
//		if (Flags & DXGI_MWA_NO_ALT_ENTER) LogInfoNoNL(" DXGI_MWA_NO_ALT_ENTER");
//		if (Flags & DXGI_MWA_NO_PRINT_SCREEN) LogInfoNoNL(" DXGI_MWA_NO_PRINT_SCREEN");
//		if (Flags) LogInfo("\n");
//	}
//
//	if (G->SCREEN_ALLOW_COMMANDS && Flags)
//	{
//		LogInfo("  overriding Flags to allow all window commands\n");
//
//		Flags = 0;
//	}
//	HRESULT hr = mOrigFactory->MakeWindowAssociation(WindowHandle, Flags);
//	LogInfo("  returns result = %x\n", hr);
//
//	return hr;
//}
//
//

//
//static bool FilterRate(int rate)
//{
//	if (!G->FILTER_REFRESH[0]) return false;
//	int i = 0;
//	while (G->FILTER_REFRESH[i] && G->FILTER_REFRESH[i] != rate)
//		++i;
//	return G->FILTER_REFRESH[i] == 0;
//}
//
//STDMETHODIMP HackerDXGIOutput::GetDisplayModeList(THIS_
//	/* [in] */ DXGI_FORMAT EnumFormat,
//	/* [in] */ UINT Flags,
//	/* [annotation][out][in] */
//	__inout  UINT *pNumModes,
//	/* [annotation][out] */
//	__out_ecount_part_opt(*pNumModes, *pNumModes)  DXGI_MODE_DESC *pDesc)
//{
//	LogInfo("HackerDXGIOutput::GetDisplayModeList(%s@%p) called\n", type_name(this), this);
//
//	HRESULT ret = mOrigOutput->GetDisplayModeList(EnumFormat, Flags, pNumModes, pDesc);
//	if (ret == S_OK && pDesc)
//	{
//		for (UINT j = 0; j < *pNumModes; ++j)
//		{
//			int rate = pDesc[j].RefreshRate.Numerator / pDesc[j].RefreshRate.Denominator;
//			if (FilterRate(rate))
//			{
//				LogInfo("  Skipping mode: width=%d, height=%d, refresh rate=%f\n", pDesc[j].Width, pDesc[j].Height,
//					(float)pDesc[j].RefreshRate.Numerator / (float)pDesc[j].RefreshRate.Denominator);
//				// ToDo: Does this work?  I have no idea why setting width and height to 8 would matter.
//				pDesc[j].Width = 8; pDesc[j].Height = 8;
//			}
//			else
//			{
//				LogInfo("  Mode detected: width=%d, height=%d, refresh rate=%f\n", pDesc[j].Width, pDesc[j].Height,
//					(float)pDesc[j].RefreshRate.Numerator / (float)pDesc[j].RefreshRate.Denominator);
//			}
//		}
//	}
//
//	return ret;
//}
//
//STDMETHODIMP HackerDXGIOutput::FindClosestMatchingMode(THIS_
//	/* [annotation][in] */
//	__in  const DXGI_MODE_DESC *pModeToMatch,
//	/* [annotation][out] */
//	__out  DXGI_MODE_DESC *pClosestMatch,
//	/* [annotation][in] */
//	__in_opt  IUnknown *pConcernedDevice)
//{
//	if (pModeToMatch) LogInfo("HackerDXGIOutput::FindClosestMatchingMode(%s@%p) called: width=%d, height=%d, refresh rate=%f\n", type_name(this), this,
//		pModeToMatch->Width, pModeToMatch->Height, (float)pModeToMatch->RefreshRate.Numerator / (float)pModeToMatch->RefreshRate.Denominator);
//
//	HRESULT hr = mOrigOutput->FindClosestMatchingMode(pModeToMatch, pClosestMatch, pConcernedDevice);
//
//	if (pClosestMatch && G->SCREEN_REFRESH >= 0)
//	{
//		pClosestMatch->RefreshRate.Numerator = G->SCREEN_REFRESH;
//		pClosestMatch->RefreshRate.Denominator = 1;
//	}
//	if (pClosestMatch && G->SCREEN_WIDTH >= 0) pClosestMatch->Width = G->SCREEN_WIDTH;
//	if (pClosestMatch && G->SCREEN_HEIGHT >= 0) pClosestMatch->Height = G->SCREEN_HEIGHT;
//	if (pClosestMatch) LogInfo("  returning width=%d, height=%d, refresh rate=%f\n",
//		pClosestMatch->Width, pClosestMatch->Height, (float)pClosestMatch->RefreshRate.Numerator / (float)pClosestMatch->RefreshRate.Denominator);
//
//	LogInfo("  returns hr=%x\n", hr);
//	return hr;
//}
//
//
