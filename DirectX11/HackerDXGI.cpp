// Object			OS				DXGI version	Feature level
// IDXGIDevice		Win7			1.0				11.0
// IDXGIDevice1		Win7			1.0				11.0
// IDXGIDevice2		Platform update	1.2				11.1
// IDXGIDevice3		Win8.1			1.3
// IDXGIDevice4						1.5
// 
// IDXGIAdapter		Win7			1.0				11.0
// IDXGIAdapter1	Win7			1.0				11.0
// IDXGIAdapter2	Platform update	1.2				11.1
// IDXGIAdapter3					1.3
// 
// IDXGIFactory		Win7			1.0				11.0
// IDXGIFactory1	Win7			1.0				11.0
// IDXGIFactory2	Platform update	1.2				11.1
// IDXGIFactory3	Win8.1			1.3
// IDXGIFactory4					1.4
// IDXGIFactory5					1.5
// 
// IDXGIOutput		Win7			1.0				11.0
// IDXGIOutput1		Platform update	1.2				11.1
// IDXGIOutput2		Win8.1			1.3
// IDXGIOutput3		Win8.1			1.3
// IDXGIOutput4		Win10			1.4
// IDXGIOutput5		Win10			1.5
// 
// IDXGIResource	Win7			1.0				11.0
// IDXGIResource1	Platform update	1.2				11.1
// 
// IDXGISwapChain	Win7			1.0				11.0
// IDXGISwapChain1	Platform update	1.2				11.1
// IDXGISwapChain2	Win8.1			1.3
// IDXGISwapChain3	Win10			1.4
// IDXGISwapChain4	Win10			1.5


// 1-15-18: New approach is keep a strict single-layer policy when wrapping
// objects like IDXGISwapChain1.  Only the top level object we are interested
// in can successfully wrapped, because otherwise the vtable is altered from
// the DX11 definition, which led to crashes.
// 
// Because of this, we are now creating only the HackerSwapChain and no
// other objects.  IDXGIFactory does not need to be wrapped, because it must
// be hooked in order to create the swap chains correctly. Device, Object,
// Adapter, Unknown were only wrapped in order to get us to the swap chain,
// and the new approach is to directly hook the CreateSwapChain and
// CreateSwapChainForHwnd, which saves a lot of complexity.
//
// We are making an IDXGISwapChain1, as the obvious descendant of SwapChain,
// and valid in platform_update scenarios.  It's only created by the
// CreateSwapChainForHwnd, but all our functionality is the same regardless.
// In the situation where the evil platform update is not installed, we will
// only create an IDXGISwapChain, but still reference it via composition in
// the HackerSwapChain.  The model is the same as that used in HackerDevice
// and HackerContext.
//
// 7-18-22: We have a couple of games that are not happy about getting an
// E_NOINTERFACE return result, so for these DXGISwapChains, let's allow a new
// option that flips the handling upside down- where we allow everything
// through without returning errors when allow_platform_update=2.  This is
// only for DXGISwapChain for now, but maybe we add Device and Context later.
// For the Win7 case, we still want to allow that, so even though the object
// we store will be a IDXGISwapChain4, it's OK to store the downlevel version
// there because it won't call through to the non-existent routines.  It only
// knows what it knew at that time, and we handle all those cases fine. Same
// thing will be true on 8.0 and 8.1, they'll allow whatever they knew at
// the time.
// We will still only have a single level of wrapping past IDXGISwapChain4,
// so as far as the game is concerned, the vtable will be normal.

// Include before util.h (or any header that includes util.h) to get pretty
// version of LockResourceCreationMode:
#define NOMINMAX
#include "lock.h"

#include "HackerDXGI.h"
//#include "StereoTexture2D.h"
//#include "HackerTexture2D.h"
#include "HookedDevice.h"
#include "HookedDXGI.h"

#include "HackerDepthStencilView.h"

#include "log.h"
#include "util.h"
#include "globals.h"
#include "Hunting.h"
#include "Override.h"
#include "IniHandler.h"
#include "CommandList.h"
#include "profiling.h"
#include "cursor.h" // For InstallHookLate
#include "D3D11Wrapper.h"

#include "HackerDeviceDirectMode.h"

//#include <mfapi.h>
#include <algorithm>
#include <d3d11_4.h>
#include "HackerRasterizerState.h"
#include "HackerRenderTargetView.h"
#include "HackerUnorderedAccessView.h"
#include "HackerShader.h"
//#include <DirectXMath.h>

// The SR SDK is x64 only, but in that case the SpatialLabs3D.dll
// will be missing, so it's OK to make these common for all builds.
#include "SpatialLabs3D/DataTypes.h"
#ifdef SPATIAL_LABS
#include "SpatialLabs3D/ListenerEyePair.h"
#endif

#include "OverlayIMGUITruGame.h"
#include "ThreadPool.h"
#include "shellscalingapi.h"
//#pragma optimize("", off)
//#pragma comment(lib, "Mfplat.lib")
#pragma comment(lib, "d3d9.lib")

// -----------------------------------------------------------------------------
// SetWindowPos hook, activated by full_screen=2 in d3dx.ini

static BOOL(WINAPI *fnOrigSetWindowPos)(_In_ HWND hWnd, _In_opt_ HWND hWndInsertAfter,
	_In_ int X, _In_ int Y, _In_ int cx, _In_ int cy, _In_ UINT uFlags) = nullptr;

static BOOL(WINAPI* fnOrigMoveWindow)(_In_ HWND hWnd, _In_ int X, _In_ int Y, _In_ int nWidth, _In_ int nHeight, _In_ BOOL bRepaint) = nullptr;

static int(WINAPI* fnOrigSetWindowRgn)(_In_ HWND hWnd, _In_ HRGN hRgn, _In_ BOOL bRedraw) = nullptr;

static int(WINAPI* fnOrigSetWindowPlacement)(
	_In_ HWND hWnd,
	_In_ CONST WINDOWPLACEMENT* lpwndpl) = nullptr;


static BOOL WINAPI Hooked_SetWindowPos(
	_In_ HWND hWnd,
	_In_opt_ HWND hWndInsertAfter,
	_In_ int X,
	_In_ int Y,
	_In_ int cx,
	_In_ int cy,
	_In_ UINT uFlags)
{
	LogDebug("Hooked_SetWindowPos, x - %i, y - %i, width - %i, height - %i \n", X, Y, cx, cy);
	int GAME_CLIENTRECT_WIDTH = G->GAME_CLIENTRECT_WIDTH;
	int GAME_CLIENTRECT_HEIGHT = G->GAME_CLIENTRECT_HEIGHT;
	bool moved = false;
	bool sized = false;
	if (G->hWnd && hWnd == G->hWnd)
	{
		if (G->SCREEN_UPSCALING != 0 || (monitors.size() > 1)) {
			if (get_tls()->upscaling_hooks_armed)
			{
				G->GAME_WINDOW_LEFT_PREV = G->GAME_WINDOW_LEFT;
				G->GAME_WINDOW_TOP_PREV = G->GAME_WINDOW_TOP;
				G->GAME_WINDOW_WIDTH_PREV = G->GAME_WINDOW_WIDTH;
				G->GAME_WINDOW_HEIGHT_PREV = G->GAME_WINDOW_HEIGHT;
				LogDebug("GAME_WINDOW_LEFT - %i, GAME_WINDOW_TOP - %i, GAME_WINDOW_WIDTH - %i, GAME_WINDOW_HEIGHT - %i GAME_CLIENTRECT_WIDTH - %i, GAME_CLIENTRECT_HEIGHT - %i \n", G->GAME_WINDOW_LEFT_PREV, G->GAME_WINDOW_TOP_PREV, G->GAME_WINDOW_WIDTH_PREV, G->GAME_WINDOW_HEIGHT_PREV, GAME_CLIENTRECT_WIDTH, GAME_CLIENTRECT_HEIGHT);
				if (!(uFlags & SWP_NOMOVE)) {
					moved = true;
					G->GAME_WINDOW_LEFT = X;
					G->GAME_WINDOW_TOP = Y;
				}
				if (cx != 0 && cy != 0 && !(uFlags & SWP_NOSIZE))
				{
					sized = true;
					G->GAME_WINDOW_WIDTH = cx;
					G->GAME_WINDOW_HEIGHT = cy;
				}

				//G->GAME_CLIENTRECT_X_OFFSET += (G->GAME_WINDOW_X_OFFSET - GAME_WINDOW_X_OFFSET);
				//G->GAME_CLIENTRECT_Y_OFFSET += (G->GAME_WINDOW_Y_OFFSET - GAME_WINDOW_Y_OFFSET);
				G->GAME_CLIENTRECT_WIDTH += (G->GAME_WINDOW_WIDTH - G->GAME_WINDOW_WIDTH_PREV);
				G->GAME_CLIENTRECT_HEIGHT += (G->GAME_WINDOW_HEIGHT - G->GAME_WINDOW_HEIGHT_PREV);
				InternalDimensionsSet();
				if (G->GAME_CLIENTRECT_HEIGHT != GAME_CLIENTRECT_HEIGHT || G->GAME_CLIENTRECT_WIDTH != GAME_CLIENTRECT_WIDTH)
					UpdateClip();

				if (monitors.size() > 1 && moved && G->target_display_mode == 0)
				{
					MONITORINFO info;
					HMONITOR mon = NearestMonitorFromRect(G->GAME_WINDOW_LEFT + G->GAME_CLIENTRECT_LEFT, G->GAME_WINDOW_TOP + G->GAME_CLIENTRECT_TOP, G->GAME_CLIENTRECT_WIDTH, G->GAME_CLIENTRECT_HEIGHT);
					auto it = monitors.find(mon);
					if (it != monitors.end())
					{
						if (it->second.second.first != outputGame)
						{
							it->second.second.first->AddRef();
							outputGame->Release();
							outputGame = it->second.second.first;
							DXGI_OUTPUT_DESC desc;
							outputGame->GetDesc(&desc);
							G->game_desktop = desc.DesktopCoordinates;
						}
					}
					if (outputOverride != outputGame)
					{
						outputOverride->Release();
						outputOverride = outputGame;
						outputOverride->AddRef();
						G->override_desktop = G->game_desktop;
					}
				}
			}
			// Force desired upscaled resolution (only when desired resolution is provided!)
			if (G->SCREEN_UPSCALING > 0 && G->SCREEN_WIDTH > 0) {
				cx = G->SCREEN_WIDTH;
				cy = G->SCREEN_HEIGHT;
				if (outputOverride)
				{
					if (moved)
					{
						X = G->override_desktop.left;
						Y = G->override_desktop.top;
					}
				}
				else
				{
					X = 0;
					Y = 0;
				}
			}else if (moved && outputOverride && outputGame && outputOverride != outputGame && G->target_display_mode)
			{
				X = G->override_desktop.left + (G->SCREEN_UPSCALING > 0 ? 0 : X - G->game_desktop.left);
				Y = G->override_desktop.top + (G->SCREEN_UPSCALING > 0 ? 0 : Y - G->game_desktop.top);
			}
			//else
			//{
			//	X = 0;
			//	Y = 0;
			//}
		}
		else if (G->SCREEN_FULLSCREEN == 2) {
			// Do nothing - passing this call through could change the game
			// to a borderless window. Needed for The Witness.
			return true;
		}
	}
	bool upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
	get_tls()->upscaling_hooks_armed = false;
	BOOL ret = fnOrigSetWindowPos(hWnd, hWndInsertAfter, X, Y, cx, cy, uFlags);
	get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
	if (G->SCREEN_UPSCALING > 0 && ((moved && (G->GAME_WINDOW_LEFT_PREV != G->GAME_WINDOW_LEFT || G->GAME_WINDOW_TOP_PREV != G->GAME_WINDOW_TOP)) || (sized && (G->GAME_WINDOW_WIDTH_PREV != G->GAME_WINDOW_WIDTH || G->GAME_WINDOW_HEIGHT_PREV != G->GAME_WINDOW_HEIGHT))))
	{
		if (!(uFlags & SWP_FRAMECHANGED))
		{
			WINDOWPOS pos;
			pos.hwnd = G->hWnd;
			pos.hwndInsertAfter = hWndInsertAfter;
			pos.flags = uFlags;
			pos.x = G->GAME_WINDOW_LEFT;
			pos.y = G->GAME_WINDOW_TOP;
			pos.cx = G->GAME_WINDOW_WIDTH;
			pos.cy = G->GAME_WINDOW_HEIGHT;
		
			NCCALCSIZE_PARAMS params;
			params.rgrc[0].left = G->GAME_WINDOW_LEFT;
			params.rgrc[0].top = G->GAME_WINDOW_TOP;
			params.rgrc[0].right = params.rgrc[0].left + G->GAME_WINDOW_WIDTH;
			params.rgrc[0].bottom = params.rgrc[0].top + G->GAME_WINDOW_HEIGHT;
			params.rgrc[1].left = G->GAME_WINDOW_LEFT_PREV;
			params.rgrc[1].top = G->GAME_WINDOW_TOP_PREV;
			params.rgrc[1].right = params.rgrc[0].left + G->GAME_WINDOW_WIDTH_PREV;
			params.rgrc[1].bottom = params.rgrc[0].top + G->GAME_WINDOW_HEIGHT_PREV;
			params.rgrc[2].left = G->GAME_WINDOW_LEFT_PREV + G->GAME_CLIENTRECT_LEFT;
			params.rgrc[2].top = G->GAME_WINDOW_TOP_PREV + G->GAME_CLIENTRECT_TOP;
			params.rgrc[2].right = params.rgrc[0].left + G->GAME_CLIENTRECT_WIDTH;
			params.rgrc[2].bottom = params.rgrc[0].top + G->GAME_CLIENTRECT_HEIGHT;
			params.lppos = &pos;
			SendMessage(G->hWnd, WM_NCCALCSIZE, 1, (LPARAM)&params);
			SendMessage(G->hWnd, WM_WINDOWPOSCHANGED, 0, (LPARAM)&pos);
		}
		//if (moved && (GAME_WINDOW_LEFT != G->GAME_WINDOW_LEFT || GAME_WINDOW_TOP != G->GAME_WINDOW_TOP))
		//	SendMessage(G->hWnd, WM_MOVE, 0, MAKELPARAM(G->GAME_WINDOW_LEFT, G->GAME_WINDOW_TOP));

		//if (sized && (GAME_WINDOW_WIDTH != G->GAME_WINDOW_WIDTH || GAME_WINDOW_HEIGHT != G->GAME_WINDOW_HEIGHT))
		//	SendMessage(G->hWnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM(G->GAME_WINDOW_WIDTH, G->GAME_WINDOW_HEIGHT));
	}
	if (ret != 0)
	{
		G->GAME_WINDOW_LEFT_PREV = G->GAME_WINDOW_LEFT;
		G->GAME_WINDOW_TOP_PREV = G->GAME_WINDOW_TOP;
		G->GAME_WINDOW_WIDTH_PREV = G->GAME_WINDOW_WIDTH;
		G->GAME_WINDOW_HEIGHT_PREV = G->GAME_WINDOW_HEIGHT;
	}
	
	LogDebug("Hooked_SetWindowPos ret - %i, x - %i, y - %i, width - %i, height - %i \n", ret, X, Y, cx, cy);
	return ret;
}
static BOOL WINAPI Hooked_MoveWindow(
	_In_ HWND hWnd,
	_In_ int X,
	_In_ int Y,
	_In_ int nWidth,
	_In_ int nHeight,
	_In_  BOOL bRepaint)
{
	LogDebug("Hooked_MoveWindow, x - %i, y - %i, width - %i, height - %i \n", X, Y, nWidth, nHeight);
	bool sized = false;
	bool moved = false;
	int GAME_CLIENTRECT_WIDTH = G->GAME_CLIENTRECT_WIDTH;
	int GAME_CLIENTRECT_HEIGHT = G->GAME_CLIENTRECT_HEIGHT;
	if (G->hWnd && hWnd == G->hWnd)
	{
		if (G->SCREEN_UPSCALING != 0 || (monitors.size() > 1 && G->target_display_mode)) {
			if (get_tls()->upscaling_hooks_armed)
			{
				G->GAME_WINDOW_LEFT_PREV = G->GAME_WINDOW_LEFT;
				G->GAME_WINDOW_TOP_PREV = G->GAME_WINDOW_TOP;
				G->GAME_WINDOW_WIDTH_PREV = G->GAME_WINDOW_WIDTH;
				G->GAME_WINDOW_HEIGHT_PREV = G->GAME_WINDOW_HEIGHT;
				if (G->GAME_WINDOW_LEFT != X || G->GAME_WINDOW_TOP != Y)
				{
					moved = true;
					G->GAME_WINDOW_LEFT = X;
					G->GAME_WINDOW_TOP = Y;
				}
				if (nWidth != 0 && nHeight != 0)
				{
					sized = true;
					G->GAME_WINDOW_WIDTH = nWidth;
					G->GAME_WINDOW_HEIGHT = nHeight;
				}
			
				G->GAME_CLIENTRECT_WIDTH += (G->GAME_WINDOW_WIDTH - G->GAME_WINDOW_WIDTH_PREV);
				G->GAME_CLIENTRECT_HEIGHT += (G->GAME_WINDOW_HEIGHT - G->GAME_WINDOW_HEIGHT_PREV);

				InternalDimensionsSet();
				if (G->GAME_CLIENTRECT_HEIGHT != GAME_CLIENTRECT_HEIGHT || G->GAME_CLIENTRECT_WIDTH != GAME_CLIENTRECT_WIDTH)
					UpdateClip();

				if (monitors.size() > 1 && moved && G->target_display_mode)
				{
					MONITORINFO info;
					HMONITOR mon = NearestMonitorFromRect(G->GAME_WINDOW_LEFT + G->GAME_CLIENTRECT_LEFT, G->GAME_WINDOW_TOP + G->GAME_CLIENTRECT_TOP, G->GAME_CLIENTRECT_WIDTH, G->GAME_CLIENTRECT_HEIGHT);
					auto it = monitors.find(mon);
					if (it != monitors.end())
					{
						if (it->second.second.first != outputGame)
						{
							it->second.second.first->AddRef();
							outputGame->Release();
							outputGame = it->second.second.first;
							DXGI_OUTPUT_DESC desc;
							outputGame->GetDesc(&desc);
							G->game_desktop = desc.DesktopCoordinates;
						}
					}
				}
			}
			// Force desired upscaled resolution (only when desired resolution is provided!)
			if (G->SCREEN_UPSCALING > 0 && G->SCREEN_WIDTH > 0) {
				nWidth = G->SCREEN_WIDTH;
				nHeight = G->SCREEN_HEIGHT;
				if (outputOverride)
				{
					if (moved) {
						X = G->override_desktop.left;
						Y = G->override_desktop.top;
					}
				}
				else
				{
					X = 0;
					Y = 0;
				}
			}
			else if (moved && outputOverride && outputGame && outputOverride != outputGame && G->target_display_mode)
			{
				X = G->override_desktop.left + (G->SCREEN_UPSCALING > 0 ? 0 : X - G->game_desktop.left);
				Y = G->override_desktop.top + (G->SCREEN_UPSCALING > 0 ? 0 : Y - G->game_desktop.top);
			}
			//else
			//{
			//	X = 0;
			//	Y = 0;
			//}
		}
		else if (G->SCREEN_FULLSCREEN == 2) {
			// Do nothing - passing this call through could change the game
			// to a borderless window. Needed for The Witness.
			return true;
		}
	}
	bool upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
	get_tls()->upscaling_hooks_armed = false;
	BOOL ret = fnOrigMoveWindow(hWnd, X, Y, nWidth, nHeight, bRepaint);
	get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
	if (G->SCREEN_UPSCALING > 0 && ((moved || (sized && (G->GAME_WINDOW_WIDTH_PREV != G->GAME_WINDOW_WIDTH || G->GAME_WINDOW_HEIGHT_PREV != G->GAME_WINDOW_HEIGHT)))))
	{
		WINDOWPOS pos;
		pos.hwnd = G->hWnd;
		pos.hwndInsertAfter = NULL;
		pos.flags = 0;
		pos.x = G->GAME_WINDOW_LEFT;
		pos.y = G->GAME_WINDOW_TOP;
		pos.cx = G->GAME_WINDOW_WIDTH;
		pos.cy = G->GAME_WINDOW_HEIGHT;

		NCCALCSIZE_PARAMS params;
		params.rgrc[0].left = G->GAME_WINDOW_LEFT;
		params.rgrc[0].top = G->GAME_WINDOW_TOP;
		params.rgrc[0].right = params.rgrc[0].left + G->GAME_WINDOW_WIDTH;
		params.rgrc[0].bottom = params.rgrc[0].top + G->GAME_WINDOW_HEIGHT;
		params.rgrc[1].left = G->GAME_WINDOW_LEFT_PREV;
		params.rgrc[1].top = G->GAME_WINDOW_TOP_PREV;
		params.rgrc[1].right = params.rgrc[0].left + G->GAME_WINDOW_WIDTH_PREV;
		params.rgrc[1].bottom = params.rgrc[0].top + G->GAME_WINDOW_HEIGHT_PREV;
		params.rgrc[2].left = G->GAME_WINDOW_LEFT_PREV + G->GAME_CLIENTRECT_LEFT;
		params.rgrc[2].top = G->GAME_WINDOW_TOP_PREV + G->GAME_CLIENTRECT_TOP;
		params.rgrc[2].right = params.rgrc[0].left + G->GAME_CLIENTRECT_WIDTH;
		params.rgrc[2].bottom = params.rgrc[0].top + G->GAME_CLIENTRECT_HEIGHT;
		params.lppos = &pos;
		SendMessage(G->hWnd, WM_NCCALCSIZE, 1, (LPARAM)&params);
		SendMessage(G->hWnd, WM_WINDOWPOSCHANGED, 0, (LPARAM)&pos);

		//if (moved)
		//	SendMessage(G->hWnd, WM_MOVE, 0, MAKELPARAM(G->GAME_WINDOW_LEFT, G->GAME_WINDOW_TOP));

		//if (sized && (GAME_WINDOW_WIDTH != G->GAME_WINDOW_WIDTH || GAME_WINDOW_HEIGHT != G->GAME_WINDOW_HEIGHT))
		//	SendMessage(G->hWnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM(G->GAME_WINDOW_WIDTH, G->GAME_WINDOW_HEIGHT));
	}
	if (ret != 0)
	{
		G->GAME_WINDOW_LEFT_PREV = G->GAME_WINDOW_LEFT;
		G->GAME_WINDOW_TOP_PREV = G->GAME_WINDOW_TOP;
		G->GAME_WINDOW_WIDTH_PREV = G->GAME_WINDOW_WIDTH;
		G->GAME_WINDOW_HEIGHT_PREV = G->GAME_WINDOW_HEIGHT;
	}
	LogDebug("Hooked_MoveWindow ret - %i, x - %i, y - %i, width - %i, height - %i \n", ret, X, Y, nWidth, nHeight);
	return ret;
}
static int WINAPI Hooked_SetWindowRgn(
	_In_ HWND hWnd,
	_In_ HRGN hRgn,
	_In_  BOOL bRedraw)
{
	LogDebug("Hooked_SetWindowRgn \n");
	if (G->hWnd && hWnd == G->hWnd && G->SCREEN_UPSCALING != 0 && get_tls()->upscaling_hooks_armed)
	{
		G->GAME_WINDOW_REGION = hRgn;
		bool upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
		get_tls()->upscaling_hooks_armed = false;
		BOOL ret = fnOrigSetWindowRgn(hWnd, NULL, bRedraw);
		get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
		return ret;
	}
	bool upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
	get_tls()->upscaling_hooks_armed = false;
	BOOL ret = fnOrigSetWindowRgn(hWnd, hRgn, bRedraw);
	get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
	return ret;
}
static int WINAPI Hooked_SetWindowPlacement(
	_In_ HWND hWnd,
	_In_ CONST WINDOWPLACEMENT* lpwndpl)
{
	LogDebug("Hooked_SetWindowPlacement \n");
	if (G->hWnd && hWnd == G->hWnd)
	{
		if (get_tls()->upscaling_hooks_armed)
		{
			if (G->SCREEN_UPSCALING != 0)
			{
				bool upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
				get_tls()->upscaling_hooks_armed = false;
				WINDOWPLACEMENT placement;
				placement.length = sizeof(WINDOWPLACEMENT);
				if (lpwndpl)
					placement = *lpwndpl;
				else
					GetWindowPlacement(G->hWnd, &placement);
				if (outputOverride)
				{
					placement.ptMaxPosition.x = G->override_desktop.left;
					placement.ptMaxPosition.y = G->override_desktop.top;
					//placement.ptMinPosition.x = G->override_desktop.left;
					//placement.ptMinPosition.y = G->override_desktop.top;
					placement.rcNormalPosition.left = G->override_desktop.left;
					placement.rcNormalPosition.top = G->override_desktop.top;
					placement.rcNormalPosition.right = G->override_desktop.left + G->SCREEN_WIDTH;
					placement.rcNormalPosition.bottom = G->override_desktop.top + G->SCREEN_HEIGHT;
				}
				else {
					placement.ptMaxPosition = POINT{ 0, 0 };
					//placement.ptMinPosition = POINT{ 0, 0 };
					placement.rcNormalPosition = RECT{ 0, 0, G->SCREEN_WIDTH, G->SCREEN_HEIGHT };
				}
				BOOL ret = fnOrigSetWindowPlacement(hWnd, &placement);
				get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
				return ret;
			}

			if (outputOverride && outputGame && outputOverride != outputGame && G->target_display_mode)
			{
				WINDOWPLACEMENT placement;
				placement.length = sizeof(WINDOWPLACEMENT);
				if (lpwndpl)
					placement = *lpwndpl;
				else
					GetWindowPlacement(G->hWnd, &placement);
				placement.ptMaxPosition.x = G->override_desktop.left + (placement.ptMaxPosition.x - G->game_desktop.left);
				placement.ptMaxPosition.y = G->override_desktop.top + (placement.ptMaxPosition.y - G->game_desktop.top);
				//placement.ptMinPosition.x = G->override_desktop.left + (placement.ptMinPosition.x - G->game_desktop.left);
				//placement.ptMinPosition.y = G->override_desktop.top + (placement.ptMinPosition.y - G->game_desktop.top);
				int width = placement.rcNormalPosition.right - placement.rcNormalPosition.left;
				int height = placement.rcNormalPosition.bottom - placement.rcNormalPosition.top;
				placement.rcNormalPosition.left = G->override_desktop.left + (placement.rcNormalPosition.left - G->game_desktop.left);
				placement.rcNormalPosition.top = G->override_desktop.top + (placement.rcNormalPosition.top - G->game_desktop.top);
				placement.rcNormalPosition.right = placement.rcNormalPosition.left + width;
				placement.rcNormalPosition.bottom = placement.rcNormalPosition.top + height;

				bool upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
				get_tls()->upscaling_hooks_armed = false;
				BOOL ret = fnOrigSetWindowPlacement(hWnd, &placement);
				get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
				return ret;
			}
		}
	}
	bool upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
	get_tls()->upscaling_hooks_armed = false;
	BOOL ret = fnOrigSetWindowPlacement(hWnd, lpwndpl);
	get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
	return ret;
}
void InstallWindowPosHooks()
{
	HINSTANCE hUser32;
	int fail = 0;

	// Only attempt to hook it once:
	if (fnOrigSetWindowPos != nullptr)
		return;

	hUser32 = NktHookLibHelpers::GetModuleBaseAddress(L"User32.dll");
	fail |= InstallHookLate(hUser32, "SetWindowPos", (void**)&fnOrigSetWindowPos, Hooked_SetWindowPos);

	if (G->SCREEN_UPSCALING > 0) {
		fail |= InstallHookLate(hUser32, "MoveWindow", (void**)&fnOrigMoveWindow, Hooked_MoveWindow);
		fail |= InstallHookLate(hUser32, "SetWindowPlacement", (void**)&fnOrigSetWindowPlacement, Hooked_SetWindowPlacement);
		fail |= InstallHookLate(hUser32, "SetWindowRgn", (void**)&fnOrigSetWindowRgn, Hooked_SetWindowRgn);
	}
	else if (monitors.size() > 1 && G->target_display_mode)
	{
		fail |= InstallHookLate(hUser32, "MoveWindow", (void**)&fnOrigMoveWindow, Hooked_MoveWindow);
		fail |= InstallHookLate(hUser32, "SetWindowPlacement", (void**)&fnOrigSetWindowPlacement, Hooked_SetWindowPlacement);
	}

	if (fail) {
		LogOverlay(LOG_DIRE, "Failed to install window pos hooks\n");
		return;
	}

	LogInfo("Successfully installed window pos hooks\n");
	return;
}

void ActualOrigSwapChainWidthHeight(UINT* pWidth, UINT* pHeight, IDXGISwapChain* pSwapchain)
{
	if (*pWidth > 0 && *pHeight > 0)
		return;
	if (G->SCREEN_UPSCALING == 0)
	{
		if (pSwapchain)
		{
			DXGI_SWAP_CHAIN_DESC desc;
			pSwapchain->GetDesc(&desc);
			*pWidth = desc.BufferDesc.Width;
			*pHeight = desc.BufferDesc.Height;
		}
		else
		{
			RECT rect;
			real_GetClientRect(G->hWnd, &rect);
			*pWidth = rect.right - rect.left;
			*pHeight = rect.bottom - rect.top;
		}
	}
	else
	{
		//if (currentWidth && currentHeight)
		//{
		//	*pWidth = currentWidth;
		//	*pHeight = currentHeight;
		//}
		//else {
			 
			*pWidth = G->GAME_CLIENTRECT_WIDTH;
			*pHeight = G->GAME_CLIENTRECT_HEIGHT;
		//}
	}
}

DXGI_SWAP_CHAIN_DESC desc1ToDesc(DXGI_SWAP_CHAIN_DESC1 *pDesc, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC *pFullscreenDesc)
{
	DXGI_SWAP_CHAIN_DESC mOrigDesc = {};	// Must be zeroed out
	mOrigDesc.BufferCount = pDesc->BufferCount;
	mOrigDesc.BufferDesc.Format = pDesc->Format;
	if (pDesc->Width == 0 || pDesc->Height == 0)
	{
		RECT rect;
		GetClientRect(G->hWnd, &rect);
		if (pDesc->Width == 0)
			mOrigDesc.BufferDesc.Width = rect.right - rect.left;
		if (pDesc->Height == 0)
			mOrigDesc.BufferDesc.Height = rect.bottom - rect.top;
	}
	else {
		mOrigDesc.BufferDesc.Width = pDesc->Width;
		mOrigDesc.BufferDesc.Height = pDesc->Height;
	}
	mOrigDesc.BufferUsage = pDesc->BufferUsage;
	mOrigDesc.Flags = pDesc->Flags;
	mOrigDesc.OutputWindow = G->hWnd;
	mOrigDesc.SampleDesc = pDesc->SampleDesc;
	mOrigDesc.SwapEffect = pDesc->SwapEffect;
	if (pFullscreenDesc)
	{
		//mOrigFullScreenDesc = *pFullscreenDesc;
		mOrigDesc.BufferDesc.RefreshRate = pFullscreenDesc->RefreshRate;
		mOrigDesc.BufferDesc.ScanlineOrdering = pFullscreenDesc->ScanlineOrdering;
		mOrigDesc.BufferDesc.Scaling = pFullscreenDesc->Scaling;
		mOrigDesc.Windowed = pFullscreenDesc->Windowed;
	}
	else
		mOrigDesc.Windowed = true;

	return mOrigDesc;
}
static fnStartSRWeaver		StartSRWeaver = nullptr;
static fnGetRTV				GetRTV = nullptr;
static fnRender				Render = nullptr;
static fnEyeTrackerPredict	EyeTrackerPredict = nullptr;

#ifdef SPATIAL_LABS
void SetupSL3DFunctions()
{
	HMODULE sl3D_dll = LoadLibrary(L"SpatialLabs3D.dll");
	if (sl3D_dll == NULL)
	{
		// Try loading SpatialLabs3D from the same directory as our DLL, for injection cases
		wchar_t sl3d_path[MAX_PATH];
		if (GetModuleFileName(migoto_handle, sl3d_path, MAX_PATH)) {
			wcsrchr(sl3d_path, L'\\')[1] = '\0';
			wcscat(sl3d_path, L"SpatialLabs3D.dll");
			sl3D_dll = LoadLibrary(sl3d_path);
		}
		if (sl3D_dll == NULL)
		{
			LogInfo("SpatialLabs3D.dll failed LoadLibrary.\n");
			return;
		}
	}
	StartSRWeaver = (fnStartSRWeaver)(GetProcAddress(sl3D_dll, "StartSRWeaver"));
	GetRTV = (fnGetRTV)(GetProcAddress(sl3D_dll, "GetRTV"));
	Render = (fnRender)(GetProcAddress(sl3D_dll, "Render"));
	EyeTrackerPredict = (fnEyeTrackerPredict)(GetProcAddress(sl3D_dll, "EyeTrackerPredict"));

	LogInfo("SpatialLabs3D.dll is successfully loaded. StartSRWeaver: %p  GetRTV: %p  Render: %p  EyeTrackerPredict: %p\n", StartSRWeaver, GetRTV, Render, EyeTrackerPredict);
}
#endif
// -----------------------------------------------------------------------------

// In the Elite Dangerous case, they Release the HackerContext objects before creating the 
// swap chain.  That causes problems, because we are not expecting anyone to get here without
// having a valid context.  They later call GetImmediateContext, which will generate a wrapped
// context.  So, since we need the context for our Overlay, let's do that a litte early in
// this case, which will save the reference for their GetImmediateContext call.
void HackerSwapChainDirectMode::dm_wrap_back_buffer(UINT i, UINT Width, UINT Height)
{
	LogInfo("HackerSwapChain::dm_wrap_back_buffer(%s@%p)\n", type_name(this), this);
	LogInfo("  i: %i, Width: %i, Height: %i \n", i, Width, Height);

	ID3D11Texture2D *back_buffer = nullptr;
	//ID3D11Texture2D *back_buffer_right = nullptr;
	HRESULT hr = E_FAIL;

	hr = mOrigSwapChain->GetBuffer(i, __uuidof(ID3D11Texture2D), (void**)&back_buffer);
	if (FAILED(hr)) {
		LogInfo(" failed to get back buffer: \n", hr);
		return;
	}
	HackerBackBuffer* pHackerBackBuffer = nullptr;
	D3D11_TEXTURE2D_DESC bb_desc;
	back_buffer->GetDesc(&bb_desc);
	LogInfo("  back buffer width - %i, height - %i \n", bb_desc.Width, bb_desc.Height);
	bb_desc.Width = Width;
	bb_desc.Height = Height;
	if (!mOrigUAV)
		bb_desc.BindFlags &= ~D3D11_BIND_UNORDERED_ACCESS;
	if (mOrigSRV)
		bb_desc.BindFlags |= D3D11_BIND_SHADER_RESOURCE;

	LogInfo("  back_buffer orig handle = %p, array size = %i,  BindFlags = %i, CPUAccessFlags = %i, Format = %s, Width = %i, Height = %i, MipLevels = %i, SampleDesc.Count = %i, SampleDesc.Quality = %i, Usage = %i\n", 
		back_buffer, bb_desc.ArraySize, bb_desc.BindFlags, bb_desc.CPUAccessFlags, TexFormatStr(bb_desc.Format), Width, Height, bb_desc.MipLevels, bb_desc.SampleDesc.Count, bb_desc.SampleDesc.Quality, bb_desc.Usage);

	D3D11_TEXTURE2D_DESC new_desc = bb_desc;
	ID3D11Texture2D *fake_back_buffer = nullptr;
	ID3D11Texture2D* right_fake_back_buffer = nullptr;
	if (G->dm_game_3dvision_fix_direct_mode)
	{
		if (G->fake_back_buffer_mode != 0)
			new_desc.Format = MakeTypeless(bb_desc.Format);
		new_desc.BindFlags |= D3D11_BIND_SHADER_RESOURCE;
		hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateTexture2D(&new_desc, nullptr, &fake_back_buffer);
		if (FAILED(hr)) {
			LogInfo(" failed to create fake back buffer \n");
			return;
		}
		hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateTexture2D(&new_desc, nullptr, &right_fake_back_buffer);
		if (FAILED(hr)) {
			LogInfo(" failed to create right fake back buffer \n");
			return;
		}
		pHackerBackBuffer = new HackerBackBuffer3DV(fake_back_buffer, mHackerDeviceDM, &bb_desc, &new_desc, right_fake_back_buffer);
	}
	else {
		if (mFakeSwapChain1)
		{
			hr = mFakeSwapChain1->GetBuffer(i, __uuidof(ID3D11Texture2D), (void**)&fake_back_buffer);
			if (FAILED(hr)) {
				LogInfo(" failed to get fake back buffer \n");
				return;
			}
			fake_back_buffer->GetDesc(&new_desc);
			pHackerBackBuffer = new HackerBackBuffer(fake_back_buffer, mHackerDeviceDM, &bb_desc, &new_desc);
		}
		else {
			if (G->fake_back_buffer_mode != 0)
				new_desc.Format = MakeTypeless(bb_desc.Format);
			new_desc.ArraySize *= 2;
			new_desc.BindFlags |= D3D11_BIND_SHADER_RESOURCE;
			hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateTexture2D(&new_desc, nullptr, &fake_back_buffer);
			if (FAILED(hr)) {
				LogInfo(" failed to create fake back buffer \n");
				return;
			}
			pHackerBackBuffer = new HackerBackBuffer(fake_back_buffer, mHackerDeviceDM, &bb_desc, &new_desc);
		}
	}
	
	mHackerDeviceDM->migotoResourceCount++;
	if (i == 0)
	{
		mRealBackBuffer = back_buffer;
		if (G->gDirectMode == Nvidia_DX11 || right_fake_back_buffer)
		{
			D3D11_SHADER_RESOURCE_VIEW_DESC srv_desc_left;
			D3D11_SHADER_RESOURCE_VIEW_DESC srv_desc_right;
			srv_desc_left.Format = MakeNonSRGB(bb_desc.Format);
			if (bb_desc.SampleDesc.Count == 1)
			{
				srv_desc_left.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
				srv_desc_left.Texture2DArray.ArraySize = 1;
				srv_desc_left.Texture2DArray.FirstArraySlice = 0;
				srv_desc_left.Texture2DArray.MipLevels = 1;
				srv_desc_left.Texture2DArray.MostDetailedMip = 0;
				srv_desc_right = srv_desc_left;
				if (!right_fake_back_buffer)
					srv_desc_right.Texture2DArray.FirstArraySlice = 1;
			}
			else {
				srv_desc_left.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DMSARRAY;
				srv_desc_left.Texture2DMSArray.ArraySize = 1;
				srv_desc_left.Texture2DMSArray.FirstArraySlice = 0;
				srv_desc_right = srv_desc_left;
				if (!right_fake_back_buffer)
					srv_desc_right.Texture2DMSArray.FirstArraySlice = 1;
			}
			hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateShaderResourceView(fake_back_buffer, &srv_desc_left, &mFakeBackBufferShaderResourceViewLeft);
			if (FAILED(hr))
				LogInfo(" error creating back buffer shader resource view left: %i \n", hr);
			else
				mHackerDeviceDM->migotoResourceCount++;

			hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateShaderResourceView(right_fake_back_buffer ? right_fake_back_buffer : fake_back_buffer, &srv_desc_right, &mFakeBackBufferShaderResourceViewRight);
			if (FAILED(hr))
				LogInfo(" error creating back buffer shader resource view right: %i \n", hr);
			else
				mHackerDeviceDM->migotoResourceCount++;
		}
		else // other modes need double width ShaderResourceView including nvidia_dx9
		{
			D3D11_SHADER_RESOURCE_VIEW_DESC srv_desc;
			srv_desc.Format = MakeNonSRGB(bb_desc.Format);
			if (bb_desc.SampleDesc.Count == 1)
			{
				srv_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
				srv_desc.Texture2DArray.ArraySize = 2;
				srv_desc.Texture2DArray.FirstArraySlice = 0;
				srv_desc.Texture2DArray.MipLevels = 1;
				srv_desc.Texture2DArray.MostDetailedMip = 0;
			}
			else {
				srv_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DMSARRAY;
				srv_desc.Texture2DMSArray.ArraySize = 2;
				srv_desc.Texture2DMSArray.FirstArraySlice = 0;
			}
			hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateShaderResourceView(fake_back_buffer, &srv_desc, &mFakeBackBufferShaderResourceView);
			if (FAILED(hr))
				LogInfo(" error creating back buffer shader resource view : %i \n", hr);
			else
				mHackerDeviceDM->migotoResourceCount++;
		}

		if (G->gDirectMode == Spatial_Labs && GetRTV != nullptr)
		{
			GetRTV(&mOverlayRTVLeft);
			mOverlayRTVLeft->AddRef();
		}else
		{
			D3D11_RENDER_TARGET_VIEW_DESC left_desc;
			D3D11_RENDER_TARGET_VIEW_DESC right_desc;

			left_desc.Format = MakeNonSRGB(bb_desc.Format);
			if (bb_desc.SampleDesc.Count > 1) {
				left_desc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2DMSARRAY;
				left_desc.Texture2DMSArray.ArraySize = 1;
				left_desc.Texture2DMSArray.FirstArraySlice = 0;

				right_desc = left_desc;
				if (!right_fake_back_buffer)
					right_desc.Texture2DMSArray.FirstArraySlice = 1;
			}
			else {
				left_desc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2DARRAY;
				left_desc.Texture2DArray.ArraySize = 1;
				left_desc.Texture2DArray.FirstArraySlice = 0;
				left_desc.Texture2DArray.MipSlice = 0;

				right_desc = left_desc;
				if (!right_fake_back_buffer)
					right_desc.Texture2DArray.FirstArraySlice = 1;
			}

			hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateRenderTargetView(fake_back_buffer, &left_desc, &mOverlayRTVLeft);
			if (FAILED(hr))
				LogInfo(" error creating fake back buffer left rtv : %i \n", hr);
			else
				mHackerDeviceDM->migotoResourceCount++;

			hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateRenderTargetView(right_fake_back_buffer ? right_fake_back_buffer : fake_back_buffer, &right_desc, &mOverlayRTVRight);
			if (FAILED(hr))
				LogInfo(" error creating fake back buffer right rtv : %i \n", hr);
			else
				mHackerDeviceDM->migotoResourceCount++;
		}

	}
	mHackerBackBuffers.push_back(pHackerBackBuffer);
	back_buffer->Release();
}
void HackerSwapChain::ProcessResolution(UINT Width, UINT Height)
{
	if (G->mResolutionInfo.from == GetResolutionFrom::SWAP_CHAIN)
	{
		G->mResolutionInfo.width = Width;
		G->mResolutionInfo.height = Height;
		LogInfo("  Got resolution from swap chain: %ix%i\n",
			G->mResolutionInfo.width, G->mResolutionInfo.height);
		//mHackerDevice->ProcessResources();
	}
	else if (G->mResolutionInfo.from == GetResolutionFrom::DEPTH_BUFFER_DETECTION)
	{
		G->mResolutionInfo.lastSeenSwapChainWidth = Width;
		G->mResolutionInfo.lastSeenSwapChainHeight = Height;
		EnterCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
		LogDebug("!G->mResolutionInfo.depthStencilSizes.empty() - %i \n", !G->mResolutionInfo.depthStencilSizes.empty());
		if (!mHackerDevice->depth_buffer && !G->mResolutionInfo.depthStencilSizes.empty())
		{
			bool found = false;
			//EnterCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
			for (auto iter = G->mResolutionInfo.depthStencilSizes.rbegin(); iter != G->mResolutionInfo.depthStencilSizes.rend(); ++iter) {
				if (iter->first.y / iter->first.x == (float)G->mResolutionInfo.lastSeenSwapChainWidth / (float)G->mResolutionInfo.lastSeenSwapChainHeight)
				{
					if (iter->first.x != G->mResolutionInfo.height || iter->first.y != G->mResolutionInfo.width)
					{
						G->mResolutionInfo.width = iter->first.y;
						G->mResolutionInfo.height = iter->first.x;
						LogInfo("  Got resolution from large 2d depth/stencil buffer: %ix%i\n",
							G->mResolutionInfo.width, G->mResolutionInfo.height);
						//mHackerDeviceDM->ProcessResources();
					}

					found = true;
					break;
				}
				if (!found)
				{
					if (Height != G->mResolutionInfo.height || Width != G->mResolutionInfo.width)
					{
						G->mResolutionInfo.width = Width;
						G->mResolutionInfo.height = Height;
						LogInfo("  Got resolution from swap chain: %ix%i\n",
							G->mResolutionInfo.width, G->mResolutionInfo.height);
						//mHackerDeviceDM->ProcessResources();
					}
				}
			}
			LeaveCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
		}
		else
			LeaveCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
	}
	else if (G->mResolutionInfo.from == GetResolutionFrom::LARGE_2D_DEPTH_STENCIL_IF_SWAP_CHAIN_NATIVE)
	{
		G->mResolutionInfo.lastSeenSwapChainWidth = Width;
		G->mResolutionInfo.lastSeenSwapChainHeight = Height;
		EnterCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
		LogDebug("!G->mResolutionInfo.depthStencilSizes.empty() - %i \n", !G->mResolutionInfo.depthStencilSizes.empty());
		if (G->SCREEN_WIDTH != Width || G->SCREEN_HEIGHT != Height)
		{
			if (!G->mResolutionInfo.depthStencilSizes.empty())// != -1)
			{
				LeaveCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
				if (G->mResolutionInfo.height != Height || G->mResolutionInfo.width != Width)
				{
					G->mResolutionInfo.width = Width;
					G->mResolutionInfo.height = Height;
					LogInfo("  Got resolution from swap chain: %ix%i\n",
						G->mResolutionInfo.width, G->mResolutionInfo.height);
					//mHackerDeviceDM->ProcessResources();
				}
			}
			else
				LeaveCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
		}
		else if (!G->mResolutionInfo.depthStencilSizes.empty())
		{
			bool found = false;
			//EnterCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
			for (auto iter = G->mResolutionInfo.depthStencilSizes.rbegin(); iter != G->mResolutionInfo.depthStencilSizes.rend(); ++iter) {
				if (iter->first.x <= G->mResolutionInfo.lastSeenSwapChainHeight && iter->first.y <= G->mResolutionInfo.lastSeenSwapChainWidth)
				{
					if (iter->first.x != G->mResolutionInfo.height || iter->first.y != G->mResolutionInfo.width)
					{
						G->mResolutionInfo.width = iter->first.y;
						G->mResolutionInfo.height = iter->first.x;
						LogInfo("  Got resolution from large 2d depth/stencil buffer: %ix%i\n",
							G->mResolutionInfo.width, G->mResolutionInfo.height);
						//mHackerDeviceDM->ProcessResources();
					}

					found = true;
					break;
				}
				if (!found)
				{
					if (Height != G->mResolutionInfo.height || Width != G->mResolutionInfo.width)
					{
						G->mResolutionInfo.width = Width;
						G->mResolutionInfo.height = Height;
						LogInfo("  Got resolution from swap chain: %ix%i\n",
							G->mResolutionInfo.width, G->mResolutionInfo.height);
						//mHackerDeviceDM->ProcessResources();
					}
				}
			}
			LeaveCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
		}
		else
			LeaveCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
	}
}

void HackerSwapChain::Delete()
{
	if (mHackerDevice) {
		if (mHackerDevice->GetHackerSwapChain() == this) {
			LogInfo("  Clearing mHackerDevice->mHackerSwapChain\n");
			mHackerDevice->SetHackerSwapChain(nullptr);
		}
		else
			LogInfo("  mHackerDevice %p not using mHackerSwapchain %p\n", mHackerDevice, this);
		mHackerDevice->Release();
	}
	if (mHackerContext)
		mHackerContext->Release();

	if (last_fullscreen_swap_chain == mOrigSwapChain)
		last_fullscreen_swap_chain = NULL;

	if (mOverlay)
	{
	    delete mOverlay;
        mOverlay = nullptr;
	}
}

HackerSwapChain::HackerSwapChain(IDXGISwapChain *pSwapChain, HackerDevice *pDevice, HackerContext *pContext) : wndProcInit(false)
    //, UINT OrigBufferCount)
	//: mOrigBufferCount(OrigBufferCount)//, mOrigSwapEffect(OrigSwapEffect)
{
	// The swap chains created by the OS are always either IDXGISwapChain or
	// IDXGISwapChain1, which is why it's more convenient to pass those around
	// during constructors. We make all the constructors IDXGISwapChain, because
	// we can rely on IDXGISwapChain1 being a subclass.
	// But for storing the original swap chain, we want to
	// always upcast to the highest level object, so that we can handle any
	// calls into other level objects when allow_platform_update=2. In the
	// non-Win10 and allow_platform_update=0,1 cases, this queryinterface will
	// fail and we can just store the original.
    if (SUCCEEDED(pSwapChain->QueryInterface(IID_PPV_ARGS(&mOrigSwapChain))))
        mOrigSwapChain->Release();
    else
        mOrigSwapChain = static_cast<IDXGISwapChain4*>(pSwapChain);

	mHackerDevice =pDevice;
	mHackerContext =pContext;

	// Bump the refcounts on the device and context to make sure they can't
	// be released as long as the swap chain is alive and we may be
	// accessing them. We probably don't actually need to do this for the
	// device, since the DirectX swap chain should already hold a reference
	// to the DirectX device, but it shouldn't hurt and makes the code more
	// semantically correct since we access the device as well. We could
	// skip both by looking them up on demand, but that would need extra
	// lookups in fast paths and there's no real need.
	//
	// The overlay also bumps these refcounts, which is technically
	// unecessary given we now do so here, but also shouldn't hurt, and is
	// safer in case we ever change this again and forget about it.
	//if (G->gForceStereo != 2)
	//{
		mHackerDevice->AddRef();
		//mHackerDeviceDM->migotoResourceCount++;
		if (mHackerContext) 
			mHackerContext->AddRef();
		else {
			ID3D11DeviceContext* tmpContext = NULL;
			// GetImmediateContext will bump the refcount for us.
			// In the case of hooking, GetImmediateContext will not return
			// a HackerContext, so we don't use it's return directly, but
			// rather just use it to make GetHackerContext valid:
			mHackerDevice->GetImmediateContext(&tmpContext);
			mHackerContext =mHackerDevice->GetHackerContext();
		}
	//}
	//if (!mHackerContextDM) {
	//	ID3D11DeviceContext* tmpContext = NULL;
	//	// GetImmediateContext will bump the refcount for us.
	//	// In the case of hooking, GetImmediateContext will not return
	//	// a HackerContext, so we don't use it's return directly, but
	//	// rather just use it to make GetHackerContext valid:
	//	mHackerDeviceDM->GetImmediateContext(&tmpContext);
	//	mHackerContextDM =mHackerDeviceDM->GetHackerContext();
	//}
	
	//if (G->gForceStereo == 2)
	//{
	//	//bool discard = (mOrigSwapEffect == DXGI_SWAP_EFFECT_DISCARD || mOrigSwapEffect == DXGI_SWAP_EFFECT_FLIP_DISCARD);
	//	//if (discard)
	//	//{
	//		//dm_wrap_back_buffer(0);
	//	//}
	//	//else {
	//		for (UINT i = 0; i < mOrigBufferCount; i++) {
	//			dm_wrap_back_buffer(i);
	//		}
	//	//}
	//}
	

	mHackerDevice->SetHackerSwapChain(this);

	//mHackerDeviceDM->AddRef();
	//ULONG test = mHackerDeviceDM->Release();

	try {
		// Create Overlay class that will be responsible for drawing any text
		// info over the game. Using the Hacker Device and Context we gave the game.
		if (G->overlay != 0)
			mOverlay = new Overlay3DMigoto(mHackerDevice, mHackerContext, mOrigSwapChain);
		else
			mOverlay = NULL;
		//mHackerDeviceDM->migotoResourceCount += 16;
	}
	catch (...) {
		LogInfo("  *** Failed to create Overlay. Exception caught.\n");
		mOverlay = NULL;
	}

	//mHackerDeviceDM->AddRef();
	//ULONG test = mHackerDeviceDM->Release();
}

void HackerSwapChain::DrawOverlay()
{
	mOverlay->DrawOverlay();
}
static float auto_convergence(HackerDeviceDirectMode *pDevice, float new_convergence, float convergence_difference, float scale, float time)
{
	if (new_convergence < 0.0f || pDevice->judder)
		return G->dm_actual_convergence;

	float _slow_convergence_threshold_near = scale * G->dm_slow_convergence_threshold_near;
	float _slow_convergence_threshold_far = scale * G->dm_slow_convergence_threshold_far;
	float _slow_convergence_rate = scale * G->dm_slow_convergence_rate;

	float adjusted_convergence;
	float diff = _slow_convergence_rate * (time - pDevice->prev_time);
	
	if (-convergence_difference > _slow_convergence_threshold_near) {
		adjusted_convergence = std::max(new_convergence, G->dm_actual_convergence - diff);
	}
	else if (convergence_difference > _slow_convergence_threshold_far) {
		adjusted_convergence = std::min(new_convergence, G->dm_actual_convergence + diff);
	}
	else {
		adjusted_convergence = G->dm_actual_convergence;
	}
	//pDevice->judder = false;
	return adjusted_convergence;

}
static bool _any(HackerDeviceDirectMode *pDevice, float new_convergence, float _anti_judder_threshold)
{
	if (abs(new_convergence - pDevice->last_calculated_convergence.x) < _anti_judder_threshold)
		return true;
	if (abs(new_convergence - pDevice->last_calculated_convergence.y) < _anti_judder_threshold)
		return true;
	if (abs(new_convergence - pDevice->last_calculated_convergence.z) < _anti_judder_threshold)
		return true;
	if (abs(new_convergence - pDevice->last_calculated_convergence.w) < _anti_judder_threshold)
		return true;

	return false;
}

static float auto_convergence(HackerDeviceDirectMode *pDevice, float w, float scale, float time)
{
	if (isnan(w))
		return auto_convergence(pDevice, pDevice->new_convergence, pDevice->new_convergence - G->dm_actual_convergence, pDevice->scale, time);
	else
	{
		pDevice->nearest_w = w;
		pDevice->scale = scale;// / 0.115;

		float _max_convergence_soft = G->dm_max_convergence_soft_absolute_override != -1 ? G->dm_max_convergence_soft_absolute_override : pDevice->scale * G->dm_max_convergence_soft;
		float _max_convergence_hard = G->dm_max_convergence_hard_absolute_override != -1 ? G->dm_max_convergence_hard_absolute_override : pDevice->scale * G->dm_max_convergence_hard;
		float _min_convergence = G->dm_min_convergence_absolute_override != -1 ? G->dm_min_convergence_absolute_override : pDevice->scale * G->dm_min_convergence;
		float _pop_bias = G->dm_actual_popout_bias;// pDevice->scale * G->dm_popout_bias;

		float target_convergence, convergence_difference, target_popout_bias, raw_separation;

		raw_separation = G->dm_actual_separation * 0.01f;
		target_convergence = std::min(w, _max_convergence_soft);

		if (pDevice->user_convergence_delta) {
			target_popout_bias = (G->dm_final_separation*(G->dm_actual_convergence - target_convergence) / (raw_separation * w));
			target_popout_bias = std::min(std::max(target_popout_bias, -1.0f), 1.0f) - _pop_bias;
			pDevice->user_popout_bias = target_popout_bias;
		}

		float new_convergence = w * (_pop_bias + pDevice->user_popout_bias) * raw_separation / G->dm_final_separation + target_convergence;

		new_convergence = min(max(new_convergence, _min_convergence), _max_convergence_hard);

		pDevice->new_convergence = new_convergence;

		convergence_difference = new_convergence - G->dm_actual_convergence;

		// The anti-judder countermeasure aims to detect situations
		// where the auto-convergence makes an adjustment that moves
		// something on or off screen, that in turn triggers another
		// auto-convergence correction causing an oscillation between
		// two or more convergence values. In this situation we want to
		// stop trying to set the convergence back to a value it
		// recently was, but we also have to choose which state we stop
		// in. To try to avoid the camera being obscured, we try to
		// stop in the lower convergence state
		float _instant_convergence_threshold = G->dm_instant_convergence_threshold_absolute_override != -1 ? G->dm_instant_convergence_threshold_absolute_override : pDevice->scale * G->dm_instant_convergence_threshold;
		if (abs(convergence_difference) >= _instant_convergence_threshold) {

			float _anti_judder_threshold = G->dm_anti_judder_threshold_absolute_override != -1 ? G->dm_anti_judder_threshold_absolute_override :  pDevice->scale * G->dm_anti_judder_threshold;

			if (_any(pDevice, new_convergence, _anti_judder_threshold)) {
				pDevice->judder = true;
				pDevice->judder_time = time;
				pDevice->last_calculated_convergence = DirectX::XMFLOAT4(new_convergence, pDevice->last_calculated_convergence.x, pDevice->last_calculated_convergence.y, pDevice->last_calculated_convergence.z);
				if (new_convergence < G->dm_actual_convergence) //{
					return new_convergence;
				//}
				else// {
					return G->dm_actual_convergence;
				//}
			}
			else {
				pDevice->judder = false;
				pDevice->last_calculated_convergence = DirectX::XMFLOAT4(new_convergence, pDevice->last_calculated_convergence.x, pDevice->last_calculated_convergence.y, pDevice->last_calculated_convergence.z);
				return new_convergence;
			}
		}
		else {
			pDevice->judder = false;
			pDevice->last_calculated_convergence = DirectX::XMFLOAT4(new_convergence, pDevice->last_calculated_convergence.x, pDevice->last_calculated_convergence.y, pDevice->last_calculated_convergence.z);
			return auto_convergence(pDevice, new_convergence, convergence_difference, pDevice->scale, time);
		}
	}
}
static float nearest_w_scale(HackerDeviceDirectMode* pDevice, float nearest_w, float z, float near_dist)
{
	//float avg_nearest_w = 0.0f;
	//if (pDevice->avg_nearest_w_count < 18000)
	//{
	//	pDevice->avg_nearest_w_count += 1;
	//	pDevice->avg_nearest_w_sum += nearest_w;
	//	avg_nearest_w = pDevice->avg_nearest_w_sum / (float)pDevice->avg_nearest_w_count;
	//}
	//float scale = 1.0f;
	//if (avg_nearest_w > 10.0f)
	//	scale = 100.0f;
	if (pDevice->avg_nearest_w_count < 7200 && z != 0.0f && z != 1.0f && nearest_w > (near_dist * 1.01) && (nearest_w * near_dist) < 1000000)
	{
		pDevice->avg_nearest_w_count += 1.0f;
		pDevice->avg_nearest_w_sum += (nearest_w * near_dist * near_dist);
	//	LogInfo("blah scaling - %f \n", (nearest_w * near_dist * near_dist));
	}
	float scale = 1.0f;
	float avg_nearest_w = pDevice->avg_nearest_w_sum / pDevice->avg_nearest_w_count;
	if (avg_nearest_w > 10.0f) {
		scale = 100.0f;
	}
	return scale;
};
static float auto_hud_depth(HackerDeviceDirectMode* pDevice, float new_offset, float offset_difference, float time)
{
	//if (new_offset < 0.0f)
		//return pDevice->hud_offset;
	if (G->dm_final_separation == 0.0f || !G->dm_stereo_enabled)
		return 0.0f;

	float _slow_threshold_near = G->dm_auto_hud_offset_slow_threshold_near;
	float _slow_threshold_far = G->dm_auto_hud_offset_slow_threshold_far;
	float _slow_rate = G->dm_auto_hud_offset_slow_rate;

	float adjusted_hud_offset;
	float diff = _slow_rate * (time - pDevice->prev_time);

	if (-offset_difference > _slow_threshold_near) {
		adjusted_hud_offset = std::max(new_offset, pDevice->hud_offset - diff);
	}
	else if (offset_difference > _slow_threshold_far) {
		adjusted_hud_offset = std::min(new_offset, pDevice->hud_offset + diff);
	}
	else {
		adjusted_hud_offset = pDevice->hud_offset;
	}
	return adjusted_hud_offset;

}
static float auto_hud_depth(HackerDeviceDirectMode* pDevice, float time)
{
	//if (isnan(w))
	//	return auto_hud_depth(pDevice, pDevice->new_auto_hud_offset, pDevice->new_auto_hud_offset - pDevice->hud_offset, time);
	//else
	//{
		//pDevice->scale = scale;
		//pDevice->nearest_w = w;
		//pDevice->scale = scale / 0.115;
	if (G->dm_final_separation == 0.0f || !G->dm_stereo_enabled)
		return 0.0f;

		float target_hud_offset, hud_offset_difference;
		target_hud_offset = max(min((G->dm_final_separation * (pDevice->nearest_w - (G->dm_auto_convergence > 0 ? pDevice->new_convergence : G->dm_actual_convergence)) / pDevice->nearest_w), G->dm_auto_hud_offset_max), G->dm_auto_hud_offset_min);
		pDevice->new_auto_hud_offset = target_hud_offset;

		hud_offset_difference = target_hud_offset - pDevice->hud_offset;

		// The anti-judder countermeasure aims to detect situations
		// where the auto-convergence makes an adjustment that moves
		// something on or off screen, that in turn triggers another
		// auto-convergence correction causing an oscillation between
		// two or more convergence values. In this situation we want to
		// stop trying to set the convergence back to a value it
		// recently was, but we also have to choose which state we stop
		// in. To try to avoid the camera being obscured, we try to
		// stop in the lower convergence state
		float _hud_offset_instant_threshold = G->dm_auto_hud_offset_instant_threshold;
		if (abs(hud_offset_difference) >= _hud_offset_instant_threshold)
			return target_hud_offset;
		else
			return auto_hud_depth(pDevice, target_hud_offset, hud_offset_difference, time);
	//}
}

// These functions are only used for the SR integration, and will do the
// LoadLibrary/GetProcAddress for the functions in the SpatialLabs3D.dll.
// We do it this way so that the presence of the dll allows us to use the
// direct_mode=spatial_labs type, but without requiring any dlls to be
// loaded when the game is launched.
//
// These become the function pointers to those routines that are typedef
// in DataTypes.h. Initialized once at Init().  If the library is not
// available for non-SL hardware or x32, the functions are skipped.
//struct Point
//{
//	float x;
//	float y;
//	float z;
//	Point(float x, float y, float z) : x(x), y(y), z(z) {};
//};
//Point IntersectPlanes(Plane p1, Plane p2, Plane p3) {
//	DirectX::XMFLOAT3 m1 = DirectX::XMFLOAT3(p1.a, p2.a, p3.a);
//	DirectX::XMFLOAT3 m2 = DirectX::XMFLOAT3(p1.b, p2.b, p3.b);
//	DirectX::XMFLOAT3 m3 = DirectX::XMFLOAT3(p1.c, p2.c, p3.c);
//	DirectX::XMFLOAT3 d = DirectX::XMFLOAT3(p1.d, p2.d, p3.d);
//
//	DirectX::XMVECTOR _m1 = DirectX::XMLoadFloat3(&m1);
//	DirectX::XMVECTOR _m2 = DirectX::XMLoadFloat3(&m2);
//	DirectX::XMVECTOR _m3 = DirectX::XMLoadFloat3(&m3);
//	DirectX::XMVECTOR _d = DirectX::XMLoadFloat3(&d);
//
//	DirectX::XMVECTOR u = DirectX::XMVector3Cross(_m1, _m3);
//	DirectX::XMVECTOR v = DirectX::XMVector3Cross(_m1, _d);
//
//	DirectX::XMVECTOR _denom = DirectX::XMVector3Dot(_m1, u);
//	float denom = 0.0f;
//	DirectX::XMStoreFloat(&denom, _denom);
//
//	if (abs(denom) < std::numeric_limits<float>::epsilon()) {
//		// Planes don't actually intersect in a point
//		// Throw exception maybe?
//		return Point(0, 0, 0);
//	}
//
//	DirectX::XMVECTOR _x = DirectX::XMVector3Dot(_d, u);
//	DirectX::XMVECTOR _y = DirectX::XMVector3Dot(_m3, v);
//	DirectX::XMVECTOR _z = DirectX::XMVector3Dot(_m2, v);
//
//	float x = 0.0f;
//	float y = 0.0f;
//	float z = 0.0f;
//
//	DirectX::XMStoreFloat(&x, _x);
//	DirectX::XMStoreFloat(&y, _y);
//	DirectX::XMStoreFloat(&z, _z);
//
//	return Point(
//		x / denom,
//		y / denom,
//		z / denom
//	);
//}
//int test = 0;
#ifdef SPATIAL_LABS
class EyeTrackerListener : public ListenerEyePair
{
private:
	CRITICAL_SECTION latestFrameCS;
	SR_eyePair latestEyePair;
public:
	EyeTrackerListener()
	{
		InitializeCriticalSection(&latestFrameCS);
		latestEyePair.frameId = 0;
	};
	~EyeTrackerListener()
	{
		DeleteCriticalSection(&latestFrameCS);
	};
	SR_eyePair GetLatestEyePair()
	{
		SR_eyePair eyePair;
		EnterCriticalSection(&latestFrameCS);
		eyePair = latestEyePair;
		LeaveCriticalSection(&latestFrameCS);
		return eyePair;
	};
	//// The accept function can process the eye position data as soon as it becomes available
	virtual void accept(const SR_eyePair& frame) override {
		EnterCriticalSection(&latestFrameCS);
		latestEyePair = frame;
		LeaveCriticalSection(&latestFrameCS);
		std::cout
			<< "Predicted eyepair "
			<< frame.frameId << " "
			<< frame.time << " "
			<< frame.left.x << " " << frame.left.y << " " << frame.left.z << " "
			<< frame.right.x << " " << frame.right.y << " " << frame.right.z << "\n";
	}
};
#endif
void HackerSwapChainDirectMode::FrameActions()
{
    HRESULT hr;

	//get_tls()->upscaling_hooks_armed = false;
	LogDebug("FrameActions \n");

	mHackerContextDM->GetActualPassThroughOrigContext1()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
	mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetState(nullptr);
	mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetBlendState(nullptr, nullptr, 0xffffffff);
	ID3D11SamplerState* savedSampler = nullptr;
			if (G->gDirectMode == DirectMode::Nvidia_DX9)
			{
				// Now done as part of HackerSwapChainD3D9::Present
			}
			else if (G->gDirectMode == DirectMode::Nvidia_DX11)
			{
				LogDebug("gDirectMode nvidia_dx11\n");

				mHackerContextDM->GetActualPassThroughOrigContext1()->PSGetSamplers(15, 1, &savedSampler);
				mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetSamplers(15, 1, &mHackerDeviceDM->mLinearSampler);

				D3D11_VIEWPORT viewport;
				viewport.Width = mActualBBWidth;// mHackerBackBuffers[0]->new_desc.Width;
				viewport.Height = mActualBBHeight;// mHackerBackBuffers[0]->new_desc.Height;
				viewport.TopLeftX = 0;
				viewport.TopLeftY = 0;
				viewport.MinDepth = 0;
				viewport.MaxDepth = 1;
				mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &viewport);

				mHackerContextDM->GetActualPassThroughOrigContext1()->VSSetShader(mHackerDeviceDM->mFullscreenQuadVS, nullptr, 0);
				mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShader(mHackerDeviceDM->mSamplePS, nullptr, 0);
				mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mRealBackBufferRenderTargetView, nullptr);

				NvAPIOverride();
				NvAPI_Status nvret = NvAPI_Stereo_SetActiveEye(mHackerDeviceDM->mStereoHandle, NV_STEREO_ACTIVE_EYE::NVAPI_STEREO_EYE_LEFT);
				if (nvret != NVAPI_OK)
					LogInfo("NvAPI_Stereo_SetActiveEye left failed: %d\n", nvret);
				mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(100, 1, &mFakeBackBufferShaderResourceViewLeft);
				mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

				NvAPIOverride();
				nvret = NvAPI_Stereo_SetActiveEye(mHackerDeviceDM->mStereoHandle, NV_STEREO_ACTIVE_EYE::NVAPI_STEREO_EYE_RIGHT);
				if (nvret != NVAPI_OK)
					LogInfo("NvAPI_Stereo_SetActiveEye right failed: %d\n", nvret);
				mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(100, 1, &mFakeBackBufferShaderResourceViewRight);
				mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

				mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetSamplers(15, 1, &savedSampler);
				if (savedSampler)
					savedSampler->Release();
			}
			else // Not nvidia DM output
			{
				if (mUAV)
				{
					ID3D11ComputeShader* pCSShader = nullptr;
					switch (G->gDirectMode)
					{
					case SBS:
						pCSShader = mFakeBackBufferShaderResourceViewLeft ? mHackerDeviceDM->msbsscaledCS3DV : mHackerDeviceDM->msbsscaledCS;
						break;
					case SBS_Reversed:
						pCSShader = mFakeBackBufferShaderResourceViewLeft ? mHackerDeviceDM->msbsreversedscaledCS3DV : mHackerDeviceDM->msbsreversedscaledCS;
						break;
					case Interlaced:
						pCSShader = mFakeBackBufferShaderResourceViewLeft ? mHackerDeviceDM->minterlacedscaledCS3DV : mHackerDeviceDM->minterlacedscaledCS;
						break;
					case Interlaced_Reversed:
						pCSShader = mFakeBackBufferShaderResourceViewLeft ? mHackerDeviceDM->minterlacedreversedscaledCS3DV : mHackerDeviceDM->minterlacedreversedscaledCS;
						break;
					case Checkerboard:
						pCSShader = mFakeBackBufferShaderResourceViewLeft ? mHackerDeviceDM->mcheckerboardscaledCS3DV : mHackerDeviceDM->mcheckerboardscaledCS;
						break;
					case Checkerboard_Reversed:
						pCSShader = mFakeBackBufferShaderResourceViewLeft ? mHackerDeviceDM->mcheckerboardreversedscaledCS3DV : mHackerDeviceDM->mcheckerboardreversedscaledCS;
						break;
					case TAB_Reversed:
						pCSShader = mFakeBackBufferShaderResourceViewLeft ? mHackerDeviceDM->mtnbreversedscaledCS3DV : mHackerDeviceDM->mtnbreversedscaledCS;
						break;
					default:
						pCSShader = mFakeBackBufferShaderResourceViewLeft ? mHackerDeviceDM->mtnbscaledCS3DV : mHackerDeviceDM->mtnbscaledCS;
					}
					LogDebug("mUAV - 1, mActualBBWidth - %i, mActualBBHeight - %i \n", mActualBBWidth, mActualBBHeight);
					ID3D11RenderTargetView* rtvs[1] = { nullptr };
					mHackerContextDM->GetActualPassThroughOrigContext1()->CSGetSamplers(15, 1, &savedSampler);
					mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, rtvs, nullptr);
					mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetSamplers(15, 1, &mHackerDeviceDM->mLinearSampler);

					mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetUnorderedAccessViews(7, 1, &mRealBackBufferUnorderedAccessView, nullptr);
					mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetShader(pCSShader, nullptr, 0);

					if (mFakeBackBufferShaderResourceViewLeft)
					{
						ID3D11ShaderResourceView* savedSRVRight = nullptr;//
						mHackerContextDM->GetActualPassThroughOrigContext1()->CSGetShaderResources(126, 1, &savedSRVRight);
						ID3D11ShaderResourceView* srvs[2] = { mFakeBackBufferShaderResourceViewRight, mFakeBackBufferShaderResourceViewLeft };
						mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetShaderResources(126, 2, srvs);
						mHackerContextDM->GetActualPassThroughOrigContext1()->Dispatch((UINT)ceil((float)mActualBBWidth / 16.0f), (UINT)ceil((float)mActualBBHeight / 16.0f), 1);

						mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetShaderResources(126, 1, &savedSRVRight);
						if (savedSRVRight)
							savedSRVRight->Release();
					}
					else {
						mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetShaderResources(127, 1, &mFakeBackBufferShaderResourceView);
						mHackerContextDM->GetActualPassThroughOrigContext1()->Dispatch((UINT)ceil((float)mActualBBWidth / 16.0f), (UINT)ceil((float)mActualBBHeight / 16.0f), 1);
					}

					mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetSamplers(15, 1, &savedSampler);
					if (savedSampler)
						savedSampler->Release();
				}
				else
				{
					LogDebug("mUAV - 0, mActualBBWidth - %i, mActualBBHeight - %i \n", mActualBBWidth, mActualBBHeight);

					ID3D11PixelShader* pPSShader = nullptr;
					switch (G->gDirectMode)
					{
					case SBS:
					case Spatial_Labs:
						pPSShader = mFakeBackBufferShaderResourceViewLeft ? mHackerDeviceDM->mScaleFromArraySBSPS3DV : mHackerDeviceDM->mScaleFromArraySBSPS;
						break;
					case SBS_Reversed:
						pPSShader = mFakeBackBufferShaderResourceViewLeft ? mHackerDeviceDM->mScaleFromArraySBSReversedPS3DV : mHackerDeviceDM->mScaleFromArraySBSReversedPS;
						break;
					case Interlaced:
						pPSShader = mFakeBackBufferShaderResourceViewLeft ? mHackerDeviceDM->mScaleFromArrayInterlacedPS3DV : mHackerDeviceDM->mScaleFromArrayInterlacedPS;
						break;
					case Interlaced_Reversed:
						pPSShader = mFakeBackBufferShaderResourceViewLeft ? mHackerDeviceDM->mScaleFromArrayInterlacedReversedPS3DV : mHackerDeviceDM->mScaleFromArrayInterlacedReversedPS;
						break;
					case Checkerboard:
						pPSShader = mFakeBackBufferShaderResourceViewLeft ? mHackerDeviceDM->mScaleFromArrayCheckerboardPS3DV : mHackerDeviceDM->mScaleFromArrayCheckerboardPS;
						break;
					case Checkerboard_Reversed:
						pPSShader = mFakeBackBufferShaderResourceViewLeft ? mHackerDeviceDM->mScaleFromArrayCheckerboardReversedPS3DV : mHackerDeviceDM->mScaleFromArrayCheckerboardReversedPS;
						break;
					case TAB_Reversed:
						pPSShader = mFakeBackBufferShaderResourceViewLeft ? mHackerDeviceDM->mScaleFromArrayTNBReversedPS3DV : mHackerDeviceDM->mScaleFromArrayTNBReversedPS;
						break;
					default:
						pPSShader = mFakeBackBufferShaderResourceViewLeft ? mHackerDeviceDM->mScaleFromArrayTNBPS3DV : mHackerDeviceDM->mScaleFromArrayTNBPS;
					}

					ID3D11ShaderResourceView* saved_tex_right = nullptr;

					D3D11_VIEWPORT viewport;
					viewport.Height = mActualBBHeight;
					viewport.TopLeftX = 0;
					viewport.TopLeftY = 0;
					viewport.MinDepth = 0;
					viewport.MaxDepth = 1;

					mHackerContextDM->GetActualPassThroughOrigContext1()->PSGetSamplers(15, 1, &savedSampler);
					mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetSamplers(15, 1, &mHackerDeviceDM->mLinearSampler);

					if (G->gDirectMode == Spatial_Labs && GetRTV != nullptr)
					{
						ID3D11RenderTargetView* pSpatialLabsRTV = nullptr;
						GetRTV(&pSpatialLabsRTV);
						viewport.Width = mActualBBWidth * 2;
						mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &viewport);
						mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &pSpatialLabsRTV, nullptr);
						//pSpatialLabsRTV->Release();
					}
					else // x32 or missing SpatialLabs3D.dll
					{
						viewport.Width = mActualBBWidth;
						mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &viewport);
						mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mRealBackBufferRenderTargetView, nullptr);
					}

					mHackerContextDM->GetActualPassThroughOrigContext1()->VSSetShader(mHackerDeviceDM->mFullscreenQuadVS, nullptr, 0);
					mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShader(pPSShader, nullptr, 0);

					if (mFakeBackBufferShaderResourceViewLeft)
					{
						mHackerContextDM->GetActualPassThroughOrigContext1()->PSGetShaderResources(101, 1, &saved_tex_right);
						ID3D11ShaderResourceView* srvs[2] = { mFakeBackBufferShaderResourceViewLeft, mFakeBackBufferShaderResourceViewRight };
						mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(100, 2, srvs);
						
						if (G->gDirectMode != Spatial_Labs || GetRTV != nullptr)
							mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);
						else {
							FLOAT cl[4] = {0.0f, 0.0f, 0.0f, 0.0f};
							mHackerContextDM->GetActualPassThroughOrigContext1()->ClearRenderTargetView(mRealBackBufferRenderTargetView, cl);
						}
						mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(101, 1, &saved_tex_right);
						if (saved_tex_right)
							saved_tex_right->Release();
					}
					else {
						mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(100, 1, &mFakeBackBufferShaderResourceView);
						if (G->gDirectMode != Spatial_Labs || GetRTV != nullptr)
							mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);
						else {
							FLOAT cl[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
							mHackerContextDM->GetActualPassThroughOrigContext1()->ClearRenderTargetView(mRealBackBufferRenderTargetView, cl);
						}
					}

					if (G->gDirectMode == Spatial_Labs)
					{
						viewport.Width = mActualBBWidth;
						mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &viewport);
						mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mRealBackBufferRenderTargetView, nullptr);						
						if (Render)
							Render();

						bool draw_overlay = mOverlay && !G->suppress_overlay;
						if (draw_overlay)
							mOverlay->DrawOverlay();
						G->suppress_overlay = false;
#ifdef SPATIAL_LABS
						if (EyeTrackerPredict && mEyeTrackerListener) {
							if (!mLatestEyePairDirty)
							{
								SR_eyePair latestEyePair = mEyeTrackerListener->GetLatestEyePair();
								if (mLatestEyePair.frameId == 0)
									EyeTrackerPredict(80);
								else if (latestEyePair.frameId != mLatestEyePair.frameId) {
									EyeTrackerPredict(80);
									mLatestEyePairDirty = true;
								}
								mLatestEyePair = latestEyePair;
							}
						}
#endif
						//float clear[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
						//mHackerContextDM->GetActualPassThroughOrigContext1()->ClearRenderTargetView(pSpatialLabsRTV, clear);
						//pSpatialLabsRTV->Release();
					}

					mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetSamplers(15, 1, &savedSampler);
					if (savedSampler)
						savedSampler->Release();
				}
			}
		if (!G->dm_auto_convergence_post_present)
			Autoconvergence();
		else if (mHackerDeviceDM->depth_buffer && !mHackerDeviceDM->depth_buffer->depth_buffer_preserved_this_frame)
			mHackerDeviceDM->depth_buffer->PreserveDepthBuffer(mHackerDeviceDM->GetHackerContext(), &HackerContextDirectMode::ResolveTex2DIgnoreState);
		//if (G->dm_hud_detection > 0 && mHackerDeviceDM->matrix_buffer_copied_this_frame)
		//{
		//	D3D11_MAPPED_SUBRESOURCE mapped;
		//	mHackerContextDM->GetActualPassThroughOrigContext1()->Map(mHackerDeviceDM->matrix_copied_buffer_staging, 0, D3D11_MAP_READ, 0, &mapped);
		//	memcpy(&mHackerDeviceDM->copied_f4x4, mapped.pData, sizeof(DirectX::XMFLOAT4X4));
		//	mHackerContextDM->GetActualPassThroughOrigContext1()->Unmap(mHackerDeviceDM->matrix_copied_buffer_staging, 0);
		//	DirectX::XMMATRIX matrix = DirectX::XMLoadFloat4x4(&mHackerDeviceDM->copied_f4x4);

		//	if (mHackerDeviceDM->copied_f4x4._44 == 1.0f)
		//	{
		//		//mHackerDeviceDM->copied_matrix_vs->mPosMatrixStandardPattern = false;
		//		float f = -((mHackerDeviceDM->copied_f4x4._21 - 1) / mHackerDeviceDM->copied_f4x4._22);
		//		float n = (f * mHackerDeviceDM->copied_f4x4._22 - 1) / mHackerDeviceDM->copied_f4x4._22;
		//		float lz = (n* f) / (f - 0.7 * (f - n));
		//		float lz1 = n + 0.7 * (n - f);

		//		LogDebug("near - %i, far - %f , lz - %f, lz1 - %f\n", n, f, lz, lz1);

		//		float f_ = ((mHackerDeviceDM->copied_f4x4._21 - 1) / mHackerDeviceDM->copied_f4x4._22);
		//		float n_ = (f_ * mHackerDeviceDM->copied_f4x4._22 + 1) / mHackerDeviceDM->copied_f4x4._22;
		//		float lz_ = (n_ * f_) / (f_ - 0.7 * (f_ - n_));
		//		float lz1_ = n_ + 0.7 * (n_ - f_);

		//		LogDebug("near - %i, far - %f , lz - %f, lz1_ - %f \n", n_, f_, lz_, lz1_);

		//	}
		//		//mHackerDeviceDM->copied_f4x4_vs->mPosMatrixStandardPattern = false;
		//	matrix = DirectX::XMMatrixTranspose(matrix);
		////	DirectX::XMFLOAT4X4 _matrix;
		////	DirectX::XMStoreFloat4x4(&_matrix, matrix);
		//	Plane near_plane;
		//	Plane far_plane;
		//	Plane left_plane;
		//	Plane right_plane;
		//	Plane top_plane;
		//	float mag;
		//	if (!mHackerDeviceDM->matrix_copied_buffer_dp4)
		//	{
		//		//Left clipping plane
		//		left_plane.a = mHackerDeviceDM->copied_f4x4._14 + mHackerDeviceDM->copied_f4x4._11;
		//		left_plane.b = mHackerDeviceDM->copied_f4x4._24 + mHackerDeviceDM->copied_f4x4._21;
		//		left_plane.c = mHackerDeviceDM->copied_f4x4._34 + mHackerDeviceDM->copied_f4x4._31;
		//		left_plane.d = mHackerDeviceDM->copied_f4x4._44 + mHackerDeviceDM->copied_f4x4._41;
		//		mag = sqrt(left_plane.a * left_plane.a + left_plane.b * left_plane.b + left_plane.c * left_plane.c);
		//		left_plane.a = left_plane.a / mag;
		//		left_plane.b = left_plane.b / mag;
		//		left_plane.c = left_plane.c / mag;
		//		left_plane.d = left_plane.d / mag;
		//		// Right clipping plane
		//		right_plane.a = mHackerDeviceDM->copied_f4x4._14 - mHackerDeviceDM->copied_f4x4._11;
		//		right_plane.b = mHackerDeviceDM->copied_f4x4._24 - mHackerDeviceDM->copied_f4x4._21;
		//		right_plane.c = mHackerDeviceDM->copied_f4x4._34 - mHackerDeviceDM->copied_f4x4._31;
		//		right_plane.d = mHackerDeviceDM->copied_f4x4._44 - mHackerDeviceDM->copied_f4x4._41;
		//		mag = sqrt(right_plane.a * right_plane.a + right_plane.b * right_plane.b + right_plane.c * right_plane.c);
		//		right_plane.a = right_plane.a / mag;
		//		right_plane.b = right_plane.b / mag;
		//		right_plane.c = right_plane.c / mag;
		//		right_plane.d = right_plane.d / mag;
		//		//Top clipping plane
		//		top_plane.a = mHackerDeviceDM->copied_f4x4._14 - mHackerDeviceDM->copied_f4x4._12;
		//		top_plane.b = mHackerDeviceDM->copied_f4x4._24 - mHackerDeviceDM->copied_f4x4._22;
		//		top_plane.c = mHackerDeviceDM->copied_f4x4._34 - mHackerDeviceDM->copied_f4x4._32;
		//		top_plane.d = mHackerDeviceDM->copied_f4x4._44 - mHackerDeviceDM->copied_f4x4._42;
		//		mag = sqrt(top_plane.a * top_plane.a + top_plane.b * top_plane.b + top_plane.c * top_plane.c);
		//		top_plane.a = top_plane.a / mag;
		//		top_plane.b = top_plane.b / mag;
		//		top_plane.c = top_plane.c / mag;
		//		top_plane.d = top_plane.d / mag;


		//		// Near clipping plane
		//		near_plane.a = mHackerDeviceDM->copied_f4x4._13;
		//		near_plane.b = mHackerDeviceDM->copied_f4x4._23;
		//		near_plane.c = mHackerDeviceDM->copied_f4x4._33;
		//		near_plane.d = mHackerDeviceDM->copied_f4x4._43;
		//		mag = sqrt(near_plane.a * near_plane.a + near_plane.b * near_plane.b + near_plane.c * near_plane.c);
		//		near_plane.a = near_plane.a / mag;
		//		near_plane.b = near_plane.b / mag;
		//		near_plane.c = near_plane.c / mag;
		//		near_plane.d = near_plane.d / mag;
		//		
		//		// Far clipping plane
		//		far_plane.a = mHackerDeviceDM->copied_f4x4._14 - mHackerDeviceDM->copied_f4x4._13;
		//		far_plane.b = mHackerDeviceDM->copied_f4x4._24 - mHackerDeviceDM->copied_f4x4._23;
		//		far_plane.c = mHackerDeviceDM->copied_f4x4._34 - mHackerDeviceDM->copied_f4x4._33;
		//		far_plane.d = mHackerDeviceDM->copied_f4x4._44 - mHackerDeviceDM->copied_f4x4._43;
		//		mag = sqrt(far_plane.a * far_plane.a + far_plane.b * far_plane.b + far_plane.c * far_plane.c);
		//		far_plane.a = far_plane.a / mag;
		//		far_plane.b = far_plane.b / mag;
		//		far_plane.c = far_plane.c / mag;
		//		far_plane.d = far_plane.d / mag;
		//	}
		//	else {
		//		//Left clipping plane
		//		left_plane.a = mHackerDeviceDM->copied_f4x4._41 + mHackerDeviceDM->copied_f4x4._11;
		//		left_plane.b = mHackerDeviceDM->copied_f4x4._42 + mHackerDeviceDM->copied_f4x4._12;
		//		left_plane.c = mHackerDeviceDM->copied_f4x4._43 + mHackerDeviceDM->copied_f4x4._13;
		//		left_plane.d = mHackerDeviceDM->copied_f4x4._44 + mHackerDeviceDM->copied_f4x4._14;
		//		mag = sqrt(left_plane.a * left_plane.a + left_plane.b * left_plane.b + left_plane.c * left_plane.c);
		//		left_plane.a = left_plane.a / mag;
		//		left_plane.b = left_plane.b / mag;
		//		left_plane.c = left_plane.c / mag;
		//		left_plane.d = left_plane.d / mag;
		//		// Right clipping plane
		//		right_plane.a = mHackerDeviceDM->copied_f4x4._41 - mHackerDeviceDM->copied_f4x4._11;
		//		right_plane.b = mHackerDeviceDM->copied_f4x4._42 - mHackerDeviceDM->copied_f4x4._12;
		//		right_plane.c = mHackerDeviceDM->copied_f4x4._43 - mHackerDeviceDM->copied_f4x4._13;
		//		right_plane.d = mHackerDeviceDM->copied_f4x4._44 - mHackerDeviceDM->copied_f4x4._14;
		//		mag = sqrt(right_plane.a * right_plane.a + right_plane.b * right_plane.b + right_plane.c * right_plane.c);
		//		right_plane.a = right_plane.a / mag;
		//		right_plane.b = right_plane.b / mag;
		//		right_plane.c = right_plane.c / mag;
		//		right_plane.d = right_plane.d / mag;
		//		//Top clipping plane
		//		top_plane.a = mHackerDeviceDM->copied_f4x4._41 - mHackerDeviceDM->copied_f4x4._21;
		//		top_plane.b = mHackerDeviceDM->copied_f4x4._42 - mHackerDeviceDM->copied_f4x4._22;
		//		top_plane.c = mHackerDeviceDM->copied_f4x4._43 - mHackerDeviceDM->copied_f4x4._23;
		//		top_plane.d = mHackerDeviceDM->copied_f4x4._44 - mHackerDeviceDM->copied_f4x4._24;
		//		mag = sqrt(top_plane.a * top_plane.a + top_plane.b * top_plane.b + top_plane.c * top_plane.c);
		//		top_plane.a = top_plane.a / mag;
		//		top_plane.b = top_plane.b / mag;
		//		top_plane.c = top_plane.c / mag;
		//		top_plane.d = top_plane.d / mag;
		//	}

		//	Point blah = IntersectPlanes(left_plane, right_plane, top_plane);

		//	float a = left_plane.a;
		//	float b = left_plane.b;
		//	float c = left_plane.c;
		//	float d = left_plane.d;
		//	float e = right_plane.a;
		//	float f = right_plane.b;
		//	float g = right_plane.c;
		//	float h = right_plane.d;
		//	float i = top_plane.a;
		//	float j = top_plane.b;
		//	float k = top_plane.c;
		//	float l = top_plane.d;


		//	float X = -((b * (h * k - g * l) + c * (f * l - h * j) + d * (g * j - f * k)) / (a * (g * j - f * k) + b * (e * k - g * i) + c * (f * i - e * j)));
		//	float Y = -((((g * i - e * k) * X) + (g * l - h * k)) / (g * j - f * k));
		//	float Z = -(((j * Y) + (i * X) + l) / k);

		//	//float zfar;
		//	//float znear;

		//	//float m34 = zfar / (znear - zfar);
		//	//float m43 = znear * zfar / (znear - zfar);

		//	//m = f / (n - f);
		//	//p = n * f / (n - f);

		//	//n = pm, f = pm + 1

		//	if (isinf(X) || isnan(X))
		//	{
		//		float m33 = mHackerDeviceDM->copied_f4x4._33;
		//		float m43 = mHackerDeviceDM->copied_f4x4._43;

		//		float m34 = mHackerDeviceDM->copied_f4x4._34;

		//		//float znear = m43 / (m33 + 0.998);

		//		float znear = 0.0f;
		//		float zfar = 0.0f;

		//		float blah2 = -(mHackerDeviceDM->copied_f4x4._43 / ((mHackerDeviceDM->copied_f4x4._33 * mHackerDeviceDM->copied_f4x4._34)));

		//		zfar = -(m43 / ((m33 * m34) - 0.002));
		//		znear = (zfar * m43) / (m43 + zfar);

		//		float _znear = m43 / m33;
		//		float _zfar = m43 / m33;

		//		LogDebug("blah2 - %f, near - %f, far - %f \n", blah2, znear, zfar);
		//	}

		//	

		//	DirectX::XMVECTOR determinant;
		//	DirectX::XMMATRIX inverse = DirectX::XMMatrixInverse(&determinant, matrix);

		//	DirectX::XMFLOAT4X4 _inverse;
		//	DirectX::XMStoreFloat4x4(&_inverse, inverse);

		//	float near_x = 0.0f;
		//	float near_y = 0.0f;
		//	float near_w = 0.0f;
		//	float near_z = 0.0f;

		//	float far_x = 0.0f;
		//	float far_y = 0.0f;
		//	float far_w = 0.0f;
		//	float far_z = 0.0f;
		//	D3D11_COMPARISON_FUNC func = mHackerDeviceDM->depth_buffer->depth_func();
		//	if (!mHackerDeviceDM->matrix_copied_buffer_dp4)
		//	{
		//		if (func == D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER || func == D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER_EQUAL)
		//		{
		//			near_x = _inverse._31 + _inverse._41;
		//			near_y = _inverse._32 + _inverse._42;
		//			near_z = _inverse._33 + _inverse._43;
		//			near_w = _inverse._34 + _inverse._44;

		//			far_x = _inverse._41;
		//			far_y = _inverse._42;
		//			far_z = _inverse._43;
		//			far_w = _inverse._44;


		//		}
		//		else {
		//			near_x = _inverse._41;
		//			near_y = _inverse._42;
		//			near_z = _inverse._43;
		//			near_w = _inverse._44;

		//			far_x = _inverse._31 + _inverse._41;
		//			far_y = _inverse._32 + _inverse._42;
		//			far_z = _inverse._33 + _inverse._43;
		//			far_w = _inverse._34 + _inverse._44;
		//		}
		//	}
		//	else {
		//		if (func == D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER || func == D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER_EQUAL)
		//		{
		//			near_x = _inverse._13 + _inverse._14;
		//			near_y = _inverse._23 + _inverse._24;
		//			near_z = _inverse._33 + _inverse._34;
		//			near_w = _inverse._43 + _inverse._44;

		//			far_x = _inverse._14;
		//			far_y = _inverse._24;
		//			far_z = _inverse._34;
		//			far_w = _inverse._44;
		//		}
		//		else
		//		{
		//			near_x = _inverse._14;
		//			near_y = _inverse._24;
		//			near_z = _inverse._34;
		//			near_w = _inverse._44;

		//			far_x = _inverse._13 + _inverse._14;
		//			far_y = _inverse._23 + _inverse._24;
		//			far_z = _inverse._33 + _inverse._34;
		//			far_w = _inverse._43 + _inverse._44;
		//		}
		//	}

		//	near_x = near_x / near_w;
		//	near_y = near_y / near_w;
		//	near_z = near_z / near_w;

		//	far_x = far_x / far_w;
		//	far_y = far_y / far_w;
		//	far_z = far_z / far_w;

		//	DirectX::XMFLOAT3 dif;
		//	dif.x = X - near_x;
		//	dif.y = Y - near_y;
		//	dif.z = Z - near_z;
		//	float dist = sqrt((dif.x * dif.x) + (dif.y * dif.y));
		//	mHackerDeviceDM->matrix_near_plane = sqrt((dist * dist) + (dif.z * dif.z));

		//	DirectX::XMFLOAT3 dif_far;
		//	dif_far.x = X - far_x;
		//	dif_far.y = Y - far_y;
		//	dif_far.z = Z - far_z;
		//	float far_dist = sqrt((dif_far.x * dif_far.x) + (dif_far.y * dif_far.y));
		//	float _far_dist = sqrt((far_dist * far_dist) + (dif_far.z * dif_far.z));
		//	LogDebug("mHackerDeviceDM->matrix_near_plane - %f , far_plane - %f \n", mHackerDeviceDM->matrix_near_plane, _far_dist);
		//}
		if (mHackerDeviceDM->sliEnabled && G->dm_auto_convergence_afr_specific)
		{
			NvAPI_Status status;
			//NvAPIOverride();
			status = Profiling::NvAPI_D3D_GetCurrentSLIState(mHackerDeviceDM->GetPossiblyHookedOrigDevice1(), &mHackerDeviceDM->sliState);
			if (status != NVAPI_OK) {
				LogInfo("Unable to retrieve SLI state from nvapi\n");
				mHackerDeviceDM->afrSpecific = false;
			}
			else
			{
				LogDebug("numAFRGroups - %i, currentAFRIndex - %i, nextFrameAFRIndex - %i \n ", mHackerDeviceDM->sliState.numAFRGroups, mHackerDeviceDM->sliState.currentAFRIndex, mHackerDeviceDM->sliState.nextFrameAFRIndex);
				if (mHackerDeviceDM->sliState.nextFrameAFRIndex == mHackerDeviceDM->sliState.numAFRGroups - 1)
					mHackerDeviceDM->afrSpecific = true;
				else
					mHackerDeviceDM->afrSpecific = false;
			}
		}
		//get_tls()->upscaling_hooks_armed = true;
}
void HackerSwapChainDirectMode::Init(HackerDeviceDirectMode* pHackerDevice, HackerContextDirectMode* pHackerContext)
{
	mHackerDeviceDM = pHackerDevice;
	mHackerContextDM = pHackerContext;

	// Bump the refcounts on the device and context to make sure they can't
	// be released as long as the swap chain is alive and we may be
	// accessing them. We probably don't actually need to do this for the
	// device, since the DirectX swap chain should already hold a reference
	// to the DirectX device, but it shouldn't hurt and makes the code more
	// semantically correct since we access the device as well. We could
	// skip both by looking them up on demand, but that would need extra
	// lookups in fast paths and there's no real need.
	//
	// The overlay also bumps these refcounts, which is technically
	// unecessary given we now do so here, but also shouldn't hurt, and is
	// safer in case we ever change this again and forget about it.
	mHackerDeviceDM->AddRef();
	if (mHackerContextDM)
		mHackerContextDM->AddRef();
	else {
		ID3D11DeviceContext* tmpContext = NULL;
		// GetImmediateContext will bump the refcount for us.
		// In the case of hooking, GetImmediateContext will not return
		// a HackerContext, so we don't use it's return directly, but
		// rather just use it to make GetHackerContext valid:
		mHackerDeviceDM->GetImmediateContext(&tmpContext);
		mHackerContextDM = mHackerDeviceDM->GetHackerContext();
	}
	mHackerDeviceDM->SetHackerSwapChain(this);

	try {
		// Create Overlay class that will be responsible for drawing any text
		// info over the game. Using the Hacker Device and Context we gave the game.
		if (G->gDirectMode == DirectMode::Spatial_Labs)
			mOverlay = new OverlayDMIMGUITruGame(mHackerDeviceDM, mHackerContextDM, mOrigSwapChain);
		else {
			switch (G->overlay)
			{
			case 1:
				mOverlay = new OverlayDM1(mHackerDeviceDM, mHackerContextDM, mOrigSwapChain);
				break;
			case 2:
				mOverlay = new OverlayDMIMGUI(mHackerDeviceDM, mHackerContextDM, mOrigSwapChain);
				break;
			default:
				mOverlay = NULL;
				break;
			}
		}
	}
	catch (...) {
		LogInfo("  *** Failed to create Overlay. Exception caught.\n");
		mOverlay = NULL;
	}

	start_of_frame_final_sep = G->dm_final_separation;
	start_of_frame_conv = G->dm_actual_convergence;
	mUAVWasStillDrawingCount = 0;
	mUAVUpdateThisFrame = false;
	mPrevConvDirty = false;

#ifdef SPATIAL_LABS
	if (G->gDirectMode == Spatial_Labs)
	{
		mEyeTrackerListener = G->sl_auto_adjust_sep ? new EyeTrackerListener() : nullptr;
		mLatestEyePairDirty = false;
		mLatestEyePair.frameId = 0;
    	// Try to load the SpatialLabs3D.dll.  It's OK if it is missing.
        SetupSL3DFunctions();

		// However, if it is missing or x32, we'd like to notify the user
		// the mode doesn't make sense and is failing.
        if (StartSRWeaver == nullptr)
        {
            LogOverlay(LogLevel::LOG_WARNING, "direct_mode=spatial_labs but SpatialLabs3D.dll could not be loaded.\n");
            LogInfo("*** direct_mode=spatial_labs but SpatialLabs3D.dll could not be loaded. ***\n");
            return;
        }

		// Start the weaver operation via the DLL
        SpatialLabs3D::WeavingInfo info;
        info._device        = mHackerDeviceDM->GetPassThroughOrigDevice1();
        info._deviceContext = mHackerDeviceDM->GetPassThroughOrigContext1();
        info._render_width  = G->SCREEN_WIDTH;
        info._render_height = G->SCREEN_HEIGHT;
		info._window = G->hWnd;
		info._eyeTrackingListener = mEyeTrackerListener;
		
	    StartSRWeaver(info);

	    LogInfo("SpatialLabs Weaver started successfully.\n");
        LogInfo("mActualBBWidth - %i, mActualBBHeight - %i, desktopWidth - %i, desktopHeight - %i \n", mActualBBWidth, mActualBBHeight, G->SCREEN_WIDTH, G->SCREEN_HEIGHT);
	}
#endif
}

HackerSwapChainDirectMode::HackerSwapChainDirectMode(IDXGISwapChain *pSwapChain, HackerDeviceDirectMode *pHackerDeviceDM, HackerContextDirectMode *pHackerContextDM,
	DXGI_SWAP_CHAIN_DESC* pFakeSwapChainDesc, UINT OrigBufferCount, UINT newWidth, UINT newHeight, DXGI_SWAP_CHAIN_DESC* overrideSwapChainDesc, int upscaling)
	: HackerUpscalingSwapChain(pSwapChain, pHackerDeviceDM, pHackerContextDM, pFakeSwapChainDesc, newWidth, newHeight)
	, mUAV(G->gDirectMode != Spatial_Labs && (overrideSwapChainDesc->BufferUsage & DXGI_USAGE_UNORDERED_ACCESS))
	, mOrigUAV(pFakeSwapChainDesc->BufferUsage & DXGI_USAGE_UNORDERED_ACCESS)
	, mOrigSRV(pFakeSwapChainDesc->BufferUsage & DXGI_USAGE_SHADER_INPUT)//, mOrigBufferCount(OrigBufferCount)
	, state(State(pHackerContextDM->UAVSlotCount))
	, mUpscaling(upscaling), 
	mRealBackBufferRenderTargetView(nullptr),
	mFakeBackBufferShaderResourceViewLeft(nullptr),
	mFakeBackBufferShaderResourceViewRight(nullptr),
	mFakeBackBufferShaderResourceView(nullptr),
	mRealBackBufferUnorderedAccessView(nullptr),
	mOverlayRTVLeft(nullptr),
	mOverlayRTVRight(nullptr),
	mRealBackBuffer(nullptr)
{
	Init(pHackerDeviceDM, pHackerContextDM);
	LogDebug(" mUAV - %i \n", mUAV);
	if (G->fake_back_buffer_mode == 2 && G->gDirectMode != Nvidia_DX11)
	{
		IDXGIFactory2* pFactory = nullptr;
		HRESULT hr = mOrigSwapChain->GetParent(IID_PPV_ARGS(&pFactory));
		if (FAILED(hr))
			hr = fnOrigCreateDXGIFactory2(0, IID_PPV_ARGS(&pFactory));
		if (SUCCEEDED(hr))
		{
			HWND fakeHwnd;
			// this struct holds information for the window class
			WNDCLASSEX wc;
			// clear out the window class for use
			ZeroMemory(&wc, sizeof(WNDCLASSEX));
			// fill in the struct with the needed information
			wc.cbSize = sizeof(WNDCLASSEX);
			wc.style = CS_HREDRAW | CS_VREDRAW;
			wc.lpfnWndProc = DefWindowProc;
			wc.hInstance = GetModuleHandle(nullptr);
			wc.hCursor = LoadCursor(NULL, IDC_ARROW);
			wc.hbrBackground = (HBRUSH)COLOR_WINDOW;
			wc.lpszClassName = L"Geo11DummyWindow";

			// register the window class
			RegisterClassEx(&wc);
			UINT actualWidth = pFakeSwapChainDesc->BufferDesc.Width;
			UINT actualHeight = pFakeSwapChainDesc->BufferDesc.Height;
			ActualOrigSwapChainWidthHeight(&actualWidth, &actualHeight, mOrigSwapChain);
			// create the window and use the result as the handle
			fakeHwnd = CreateWindowEx(NULL,
				L"Geo11DummyWindow",    // name of the window class
				L"Geo11DummyWindow",   // title of the window
				WS_OVERLAPPEDWINDOW,    // window style
				0,    // x-position of the window
				0,    // y-position of the window
				1,    // width of the window
				1,    // height of the window
				NULL,    // we have no parent window, NULL
				NULL,    // we aren't using menus, NULL
				GetModuleHandle(nullptr),    // application handle
				NULL);    // used with multiple windows, NULL

			LogDebug("fake swap chain width - %i, height - %i \n", actualWidth, actualHeight);

			DXGI_SWAP_CHAIN_DESC1 fakeDesc;
			fakeDesc.Stereo = true;
			fakeDesc.Width = actualWidth;
			fakeDesc.Height = actualHeight;
			fakeDesc.AlphaMode = DXGI_ALPHA_MODE::DXGI_ALPHA_MODE_UNSPECIFIED;
			fakeDesc.BufferCount = pFakeSwapChainDesc->BufferCount >= 2 ? pFakeSwapChainDesc->BufferCount : 2;
			fakeDesc.BufferUsage = pFakeSwapChainDesc->BufferUsage;
			fakeDesc.BufferUsage |= DXGI_USAGE_SHADER_INPUT;
			fakeDesc.Format = pFakeSwapChainDesc->BufferDesc.Format;
			fakeDesc.SampleDesc = pFakeSwapChainDesc->SampleDesc;
			fakeDesc.Scaling = DXGI_SCALING::DXGI_SCALING_NONE;
			fakeDesc.SwapEffect = DXGI_SWAP_EFFECT::DXGI_SWAP_EFFECT_FLIP_DISCARD;
			fakeDesc.Flags = pFakeSwapChainDesc->Flags;
			fakeDesc.Flags &= ~(DXGI_SWAP_CHAIN_FLAG_NONPREROTATED | DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH | DXGI_SWAP_CHAIN_FLAG_RESTRICTED_CONTENT | DXGI_SWAP_CHAIN_FLAG_RESTRICT_SHARED_RESOURCE_DRIVER | DXGI_SWAP_CHAIN_FLAG_DISPLAY_ONLY | DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT | DXGI_SWAP_CHAIN_FLAG_FOREGROUND_LAYER | DXGI_SWAP_CHAIN_FLAG_HW_PROTECTED | DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING | DXGI_SWAP_CHAIN_FLAG_RESTRICTED_TO_ALL_HOLOGRAPHIC_DISPLAYS);
		
			get_tls()->hooking_quirk_protection = true;
			hr = pFactory->CreateSwapChainForHwnd(mHackerDevice->GetPossiblyHookedOrigDevice1(), fakeHwnd, &fakeDesc, nullptr, NULL, &mFakeSwapChain1);
			get_tls()->hooking_quirk_protection = false;
			if (SUCCEEDED(hr))
				mHackerDevice->migotoResourceCount++;
			LogInfo("HackerSwapChainDirectMode::CreateFakeSwapChain(): result %d\n", hr);
			pFactory->Release();
		}else
			LogInfo("HackerSwapChainDirectMode::Factory2(): result %d\n", hr);
	}
	CreateFakeBackBufferResources(OrigBufferCount, pFakeSwapChainDesc->BufferDesc.Width, pFakeSwapChainDesc->BufferDesc.Height);
	CreateRealBackBufferResources();
}
HackerSwapChainDirectMode::HackerSwapChainDirectMode(IDXGISwapChain *pSwapChain, HackerDeviceDirectMode *pHackerDeviceDM, HackerContextDirectMode *pHackerContextDM,
	DXGI_SWAP_CHAIN_DESC1* pFakeSwapChainDesc, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC *pFakeFullscreenDesc,
	UINT OrigBufferCount, UINT newWidth, UINT newHeight, DXGI_SWAP_CHAIN_DESC1* overrideSwapChainDesc, int upscaling)
	: HackerUpscalingSwapChain(pSwapChain, pHackerDeviceDM, pHackerContextDM, pFakeSwapChainDesc, pFakeFullscreenDesc, newWidth, newHeight)
	, mUAV(G->gDirectMode != Spatial_Labs && (overrideSwapChainDesc->BufferUsage & DXGI_USAGE_UNORDERED_ACCESS))
	, mOrigUAV(pFakeSwapChainDesc->BufferUsage & DXGI_USAGE_UNORDERED_ACCESS)
	, mOrigSRV(pFakeSwapChainDesc->BufferUsage & DXGI_USAGE_SHADER_INPUT)
	, state(State(pHackerContextDM->UAVSlotCount))
	, mUpscaling(upscaling),
	mRealBackBufferRenderTargetView(nullptr),
	mFakeBackBufferShaderResourceViewLeft(nullptr),
	mFakeBackBufferShaderResourceViewRight(nullptr),
	mFakeBackBufferShaderResourceView(nullptr),
	mRealBackBufferUnorderedAccessView(nullptr),
	mOverlayRTVLeft(nullptr),
	mOverlayRTVRight(nullptr),
	mRealBackBuffer(nullptr)
{
	Init(pHackerDeviceDM, pHackerContextDM);
	LogDebug(" mUAV - %i \n", mUAV);
	if (G->fake_back_buffer_mode == 2 && G->gDirectMode != Nvidia_DX11)
	{
		IDXGIFactory2* pFactory = nullptr;
		HRESULT hr = mOrigSwapChain->GetParent(IID_PPV_ARGS(&pFactory));
		if (FAILED(hr))
			hr = fnOrigCreateDXGIFactory2(0, IID_PPV_ARGS(&pFactory));
		if (SUCCEEDED(hr))
		{
			// the handle for the window, filled by a function
			HWND fakeHwnd;
			// this struct holds information for the window class
			WNDCLASSEX wc;
			// clear out the window class for use
			ZeroMemory(&wc, sizeof(WNDCLASSEX));
			// fill in the struct with the needed information
			wc.cbSize = sizeof(WNDCLASSEX);
			wc.style = CS_HREDRAW | CS_VREDRAW;
			wc.lpfnWndProc = DefWindowProc;
			wc.hInstance = GetModuleHandle(nullptr);
			wc.hCursor = LoadCursor(NULL, IDC_ARROW);
			wc.hbrBackground = (HBRUSH)COLOR_WINDOW;
			wc.lpszClassName = L"Geo11DummyWindow";

			// register the window class
			RegisterClassEx(&wc);
			UINT actualWidth = pFakeSwapChainDesc->Width;
			UINT actualHeight = pFakeSwapChainDesc->Height;
			ActualOrigSwapChainWidthHeight(&actualWidth, &actualHeight, mOrigSwapChain);
			// create the window and use the result as the handle
			fakeHwnd = CreateWindowEx(NULL,
				L"Geo11DummyWindow",    // name of the window class
				L"Geo11DummyWindow",   // title of the window
				WS_OVERLAPPEDWINDOW,    // window style
				0,    // x-position of the window
				0,    // y-position of the window
				1,    // width of the window
				1,    // height of the window
				NULL,    // we have no parent window, NULL
				NULL,    // we aren't using menus, NULL
				GetModuleHandle(nullptr),    // application handle
				NULL);    // used with multiple windows, NULL

			LogDebug("fake swap chain width - %i, height - %i \n", actualWidth, actualHeight);

			DXGI_SWAP_CHAIN_DESC1 fakeDesc = *pFakeSwapChainDesc;
			fakeDesc.Stereo = true;
			fakeDesc.Width = actualWidth;
			fakeDesc.Height = actualHeight;
			fakeDesc.BufferCount = fakeDesc.BufferCount >= 2 ? fakeDesc.BufferCount : 2;
			fakeDesc.BufferUsage |= DXGI_USAGE_SHADER_INPUT;
			fakeDesc.Scaling = DXGI_SCALING::DXGI_SCALING_NONE;
			fakeDesc.Flags &= ~(DXGI_SWAP_CHAIN_FLAG_NONPREROTATED | DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH | DXGI_SWAP_CHAIN_FLAG_RESTRICTED_CONTENT | DXGI_SWAP_CHAIN_FLAG_RESTRICT_SHARED_RESOURCE_DRIVER | DXGI_SWAP_CHAIN_FLAG_DISPLAY_ONLY | DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT | DXGI_SWAP_CHAIN_FLAG_FOREGROUND_LAYER | DXGI_SWAP_CHAIN_FLAG_HW_PROTECTED | DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING | DXGI_SWAP_CHAIN_FLAG_RESTRICTED_TO_ALL_HOLOGRAPHIC_DISPLAYS);
			fakeDesc.SwapEffect = DXGI_SWAP_EFFECT::DXGI_SWAP_EFFECT_FLIP_DISCARD;
			get_tls()->hooking_quirk_protection = true;
			hr = pFactory->CreateSwapChainForHwnd(mHackerDevice->GetPossiblyHookedOrigDevice1(), fakeHwnd, &fakeDesc, nullptr, NULL, &mFakeSwapChain1);
			get_tls()->hooking_quirk_protection = false;
			if (SUCCEEDED(hr))
				mHackerDevice->migotoResourceCount++;
			LogInfo("HackerSwapChainDirectMode::CreateFakeSwapChain(): result %d\n", hr);
			pFactory->Release();
		}else
			LogInfo("HackerSwapChainDirectMode::Factory2(): result %d\n", hr);
	}
	CreateFakeBackBufferResources(OrigBufferCount, pFakeSwapChainDesc->Width, pFakeSwapChainDesc->Height);
	CreateRealBackBufferResources();
}

    // Special constructor for D3D9 mode.
    // Not quite clear what all we need here.

HackerSwapChainDirectMode::HackerSwapChainDirectMode(
    IDXGISwapChain*          pSwapChain,
    HackerDeviceDirectMode*  pHackerDeviceDM,
    HackerContextDirectMode* pHackerContextDM,
    DXGI_SWAP_CHAIN_DESC*    pDesc,
    UINT                     width,
    UINT                     height, 
	int upscaling)
    : HackerUpscalingSwapChain(pSwapChain, pHackerDeviceDM, pHackerContextDM, pDesc, width, height),
	state(State(pHackerContextDM->UAVSlotCount)), 
	mUpscaling(upscaling),
	mRealBackBufferRenderTargetView(nullptr),
	mFakeBackBufferShaderResourceViewLeft(nullptr),
	mFakeBackBufferShaderResourceViewRight(nullptr),
	mFakeBackBufferShaderResourceView(nullptr),
	mRealBackBufferUnorderedAccessView(nullptr),
	mOverlayRTVLeft(nullptr),
	mOverlayRTVRight(nullptr),
	mRealBackBuffer(nullptr)
{
	Init(pHackerDeviceDM, pHackerContextDM);

	CreateFakeBackBufferResources(pDesc->BufferCount, pDesc->BufferDesc.Width, pDesc->BufferDesc.Height);
	CreateRealBackBufferResources();
}

void HackerSwapChainDirectMode::DrawOverlay()
{
	mOverlay->DrawOverlay();
}
void HackerSwapChainDirectMode::SaveState()
{
	save_om_state(mHackerDeviceDM->GetPassThroughOrigContext1(), &state.om_state);
	mHackerDeviceDM->GetPassThroughOrigContext1()->RSGetViewports(&state.num_viewports, state.viewports);
	mHackerDeviceDM->GetPassThroughOrigContext1()->RSGetScissorRects(&state.num_scissor_rects, nullptr);
	mHackerDeviceDM->GetPassThroughOrigContext1()->RSGetScissorRects(&state.num_scissor_rects, state.scissor_rects);
	mHackerDeviceDM->GetPassThroughOrigContext1()->OMGetBlendState(&state.blend_state, state.blend_factor, &state.sample_mask);
	mHackerDeviceDM->GetPassThroughOrigContext1()->OMGetDepthStencilState(&state.ds_state, &state.stencil_ref);
	mHackerDeviceDM->GetPassThroughOrigContext1()->IAGetPrimitiveTopology(&state.topology);

	mHackerDeviceDM->GetPassThroughOrigContext1()->VSGetShader(&state.vertex_shader, state.vertex_class_instances, &state.vertex_num_class_instances);
	mHackerDeviceDM->GetPassThroughOrigContext1()->PSGetShader(&state.pixel_shader, state.pixel_class_instances, &state.pixel_num_class_instances);
	mHackerDeviceDM->GetPassThroughOrigContext1()->CSGetShader(&state.compute_shader, state.compute_class_instances, &state.compute_num_class_instances);

	mHackerDeviceDM->GetPassThroughOrigContext1()->PSGetShaderResources(100, 1, &state.pst100);
	mHackerDeviceDM->GetPassThroughOrigContext1()->CSGetShaderResources(127, 1, &state.cst127);
	mHackerDeviceDM->GetPassThroughOrigContext1()->CSGetUnorderedAccessViews(7, 1, &state.u7);

	D3D11_VIEWPORT vp;
	vp.TopLeftX = 0;
	vp.TopLeftY = 0;
	vp.Width = mActualBBWidth;
	vp.Height = mActualBBHeight;
	vp.MinDepth = 0.0f;
	vp.MaxDepth = 1.0f;
	mHackerDeviceDM->GetPassThroughOrigContext1()->RSSetViewports(1, &vp);
	D3D11_RECT scissor;
	scissor.left = 0;
	scissor.top = 0;
	scissor.right = mActualBBWidth;
	scissor.bottom = mActualBBHeight;
	mHackerDeviceDM->GetPassThroughOrigContext1()->RSSetScissorRects(1, &scissor);
	mHackerDeviceDM->GetPassThroughOrigContext1()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

	mHackerDeviceDM->GetPassThroughOrigContext1()->OMSetBlendState(nullptr, nullptr, 0xffffffff);
	mHackerDeviceDM->GetPassThroughOrigContext1()->RSSetState(nullptr);
	mHackerDeviceDM->GetPassThroughOrigContext1()->OMSetDepthStencilState(nullptr, 0);
}

void HackerSwapChainDirectMode::RestoreState()
{
	mHackerDeviceDM->GetPassThroughOrigContext1()->RSSetViewports(state.num_viewports, state.viewports);
	mHackerDeviceDM->GetPassThroughOrigContext1()->RSSetScissorRects(state.num_scissor_rects, state.scissor_rects);
	mHackerDeviceDM->GetPassThroughOrigContext1()->IASetPrimitiveTopology(state.topology);

	mHackerDeviceDM->GetPassThroughOrigContext1()->OMSetBlendState(state.blend_state, state.blend_factor, state.sample_mask);
	mHackerDeviceDM->GetPassThroughOrigContext1()->OMSetDepthStencilState(state.ds_state, state.stencil_ref);
	ID3D11RasterizerState* savedRSState = nullptr;
	if (mHackerContextDM->mHackerRasterizerState)
		savedRSState = mHackerContextDM->mHackerRasterizerState->mOrigRasterizerState;
	mHackerDeviceDM->GetPassThroughOrigContext1()->RSSetState(savedRSState);


	mHackerDeviceDM->GetPassThroughOrigContext1()->VSSetShader(state.vertex_shader, state.vertex_class_instances, state.vertex_num_class_instances);
	mHackerDeviceDM->GetPassThroughOrigContext1()->PSSetShader(state.pixel_shader, state.pixel_class_instances, state.pixel_num_class_instances);
	mHackerDeviceDM->GetPassThroughOrigContext1()->CSSetShader(state.compute_shader, state.compute_class_instances, state.compute_num_class_instances);

	mHackerDeviceDM->GetPassThroughOrigContext1()->PSSetShaderResources(100, 1, &state.pst100);
	mHackerDeviceDM->GetPassThroughOrigContext1()->CSSetShaderResources(127, 1, &state.cst127);
	mHackerDeviceDM->GetPassThroughOrigContext1()->CSSetUnorderedAccessViews(7, 1, &state.u7, (UINT*)mHackerContextDM->uav_initial_counts.data());

	restore_om_state(mHackerDeviceDM->GetPassThroughOrigContext1(), &state.om_state);

	if (state.pst100) {
		state.pst100->Release();
		state.pst100 = nullptr;
	}

	if (state.cst127) {
		state.cst127->Release();
		state.cst127 = nullptr;
	}
	if (state.u7) {
		state.u7->Release();
		state.u7 = nullptr;
	}
	if (state.blend_state) {
		state.blend_state->Release();
		state.blend_state = nullptr;
	}
	if (state.ds_state) {
		state.ds_state->Release();
		state.ds_state = nullptr;
	}

	if (state.vertex_shader) {
		state.vertex_shader->Release();
		state.vertex_shader = nullptr;
	}

	if (state.pixel_shader) {
		state.pixel_shader->Release();
		state.pixel_shader = nullptr;
	}

	if (state.compute_shader) {
		state.compute_shader->Release();
		state.compute_shader = nullptr;
	}

	for (int x = 0; x < state.vertex_num_class_instances; x++)
	{
		if (state.vertex_class_instances[x])
			state.vertex_class_instances[x]->Release();
	}
	state.vertex_num_class_instances = 0;
	for (int x = 0; x < state.pixel_num_class_instances; x++)
	{
		if (state.pixel_class_instances[x])
			state.pixel_class_instances[x]->Release();
	}
	state.pixel_num_class_instances = 0;
	for (int x = 0; x < state.compute_num_class_instances; x++)
	{
		if (state.compute_class_instances[x])
			state.compute_class_instances[x]->Release();
	}
	state.compute_num_class_instances = 0;
}
ULONG __stdcall HackerSwapChainDirectMode::Release(void)
{
	ULONG ulRef = mOrigSwapChain->Release();
	LogInfo("HackerSwapChainDirectMode::Release(%s@%p), counter=%d, this=%p\n", type_name(this), this, ulRef, this);

	if (ulRef <= 0)
	{
		Delete();

		LogInfo("  counter=%d, this=%p, deleting self.\n", ulRef, this);

		delete this;
		return 0L;
	}
	return ulRef;

}

HRESULT __stdcall HackerSwapChainDirectMode::GetDevice(REFIID riid, void** ppDevice)
{
	LogDebug("HackerSwapChainDirectMode::GetDevice(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(riid).c_str());
	if (riid == __uuidof(ID3D11Device))
	{
		if (!(G->enable_hooks & EnableHooks::DEVICE)) {
			// If we are hooking we don't return the wrapped device
			mHackerDeviceDM->GetPassThroughOrigDevice1()->AddRef();
			*ppDevice = mHackerDeviceDM;
			LogDebug("  return HackerDeviceDirectMode(%s@%p) wrapper of %p\n", type_name(mHackerDeviceDM), mHackerDeviceDM, mHackerDeviceDM->GetPossiblyHookedOrigDevice1());
			return S_OK;
		}

	}
	else if (riid == __uuidof(ID3D11Device1))
	{
		// Well, bizarrely, this approach to upcasting to a ID3D11Device1 is supported on Win7, 
		// but only if you have the 'evil update', the platform update installed.  Since that
		// is an optional update, that certainly means that numerous people do not have it 
		// installed. Ergo, a game developer cannot in good faith just assume that it's there,
		// and it's very unlikely they would require it. No performance advantage on Win8.
		// So, that means that a game developer must support a fallback path, even if they
		// actually want Device1 for some reason.
		//
		// Sooo... Current plan is to return an error here, and pretend that the platform
		// update is not installed, or missing feature on Win8.1.  This will force the game
		// to use a more compatible path and make our job easier.
		// This worked in DragonAge, to avoid a crash. Wrapping Device1 also progressed but
		// adds a ton of undesirable complexity, so let's keep it simpler since we don't 
		// seem to lose anything. Not features, not performance.
		//
		// Dishonored 2 is the first known game that lacks a fallback
		// and requires the platform update.

		if (!G->enable_platform_update) {
			LogInfo("  returns E_NOINTERFACE as error for ID3D11Device1 (try allow_platform_update=1 if the game refuses to run).\n");
			*ppDevice = NULL;
			return E_NOINTERFACE;
		}

		if (!(G->enable_hooks & EnableHooks::DEVICE)) {
			// If we are hooking we don't return the wrapped device
			mHackerDeviceDM->GetPassThroughOrigDevice1()->AddRef();
			*ppDevice = mHackerDeviceDM;
			LogDebug("  return HackerDeviceDirectMode(%s@%p) wrapper of %p\n", type_name(mHackerDeviceDM), mHackerDeviceDM, mHackerDeviceDM->GetPossiblyHookedOrigDevice1());
			return S_OK;
		}
	}
	else if (riid == __uuidof(ID3D11Device2) || riid == __uuidof(ID3D11Device3) || riid == __uuidof(ID3D11Device4) || riid == __uuidof(ID3D11Device5))
	{
		if (G->enable_platform_update != 2) {
			LogInfo("  returns E_NOINTERFACE as error for ID3D11DeviceX (try allow_platform_update=2 if the game refuses to run).\n");
			*ppDevice = NULL;
			return E_NOINTERFACE;
		}

		if (!(G->enable_hooks & EnableHooks::DEVICE)) {
			// If we are hooking we don't return the wrapped device
			mHackerDeviceDM->GetPassThroughOrigDevice1()->AddRef();
			*ppDevice = mHackerDeviceDM;
			LogDebug("  return HackerDeviceDirectMode(%s@%p) wrapper of %p\n", type_name(mHackerDeviceDM), mHackerDeviceDM, mHackerDeviceDM->GetPossiblyHookedOrigDevice1());
			return S_OK;
		}
	}
	HRESULT hr = mOrigSwapChain->GetDevice(riid, ppDevice);
	LogDebug("  returns result = %x, handle = %p\n", hr, *ppDevice);
	return hr;
}
STDMETHODIMP HackerSwapChainDirectMode::Present(THIS_
	/* [in] */ UINT SyncInterval,
	/* [in] */ UINT Flags)
{
	LogDebug("HackerSwapChainDirectMode::Present(%s@%p) called with\n", type_name(this), this);
	LogDebug("  SyncInterval = %d\n", SyncInterval);
	LogDebug("  Flags = %d\n", Flags);

	Profiling::State profiling_state = {};
	get_tls()->upscaling_hooks_armed = false;
	bool profiling = false;
	bool depth_buffer_detect_run;
	bool depth_buffer_changed;
    HRESULT hr;
	
	if (!(Flags & DXGI_PRESENT_TEST)) {
		// Profiling::mode may change below, so make a copy
		profiling = Profiling::mode == Profiling::Mode::SUMMARY;
		if (profiling)
			Profiling::start(&profiling_state);

		if (G->auto_detect_depth_buffer)
			mHackerDeviceDM->DetectDepthBuffer(&depth_buffer_detect_run, &depth_buffer_changed);
		// Every presented frame, we want to take some CPU time to run our actions,
		// which enables hunting, and snapshots, and aiming overrides and other inputs
		SaveState();
		RunFrameActions<HackerDeviceDirectMode, HackerContextDirectMode, HackerSwapChainDirectMode>(G->gDirectMode != DirectMode::Spatial_Labs || !GetRTV);
		if (profiling)
			Profiling::end(&profiling_state, &Profiling::present_overhead);
	}
	//get_tls()->upscaling_hooks_armed = false;
    {
        if (G->SYNC_INTERVAL != -1)
            SyncInterval = G->SYNC_INTERVAL;
        if (G->PRESENT_FLAGS != -1)
            Flags = G->PRESENT_FLAGS;

        get_tls()->hooking_quirk_protection = true; // Present may call D3D11CreateDevice, which we may have hooked
        hr = mOrigSwapChain->Present(SyncInterval, Flags);
        get_tls()->hooking_quirk_protection = false;
    }
    //get_tls()->upscaling_hooks_armed = true;
	if (!(Flags & DXGI_PRESENT_TEST)) {
		if (profiling)
			Profiling::start(&profiling_state);

		// Update the stereo params texture just after the present so that 
		// shaders get the new values for the current frame:
		if (G->dm_auto_convergence_post_present)
		{
			Autoconvergence();
		}
		else if (mHackerDeviceDM->depth_buffer && !mHackerDeviceDM->depth_buffer->depth_buffer_preserved_this_frame)
			mHackerDeviceDM->depth_buffer->PreserveDepthBuffer(mHackerDeviceDM->GetHackerContext(), &HackerContextDirectMode::ResolveTex2DIgnoreState);
		UpdateStereoParams();

		G->bb_is_upscaling_bb = !!mUpscaling && G->upscaling_command_list_using_explicit_bb_flip;

		// Run the post present command list now, which can be used to restore
		// state changed in the pre-present command list, or to perform some
		// action at the start of a frame:
		get_tls()->upscaling_hooks_armed = true;
		RunCommandList(mHackerDeviceDM, mHackerContextDM, &G->post_present_command_list, NULL, true);
		get_tls()->upscaling_hooks_armed = false;
		if (G->auto_detect_depth_buffer)
			mHackerDeviceDM->DepthBufferPostCommandList(depth_buffer_detect_run, depth_buffer_changed);
		if (G->matrix_analyzer) {
			if (!mHackerDeviceDM->matrix_buffer_copied_this_frame) {
				if (mHackerDeviceDM->copied_matrix_strictness > 0)
					mHackerDeviceDM->copied_matrix_strictness--;
			}
			else
			{
				mHackerDeviceDM->matrix_buffer_copied_this_frame = false;
				mHackerDeviceDM->copied_matrix_strictness = 2;
			}
		}
		HudDetectionTex();
		//if (G->gForceStereo == 2 && !mHackerDeviceDM->VPAndRTArrayIndexFromAnyShaderFeedingRasterizer) {
		//	mHackerContextDM->GetActualPassThroughOrigContext1()->GSSetShader(pBoundGeometryShader, nullptr, 0);
		//	pBoundGeometryShader->Release();
		//	//float rgba[4] = { 0, 0, 0, 0 };
		//	//mHackerContextDM->GetActualPassThroughOrigContext1()->ClearRenderTargetView(mHackerDeviceDM->mBackBufferRenderTargetView, rgba);
		//}
		RestoreState();
		
		if (profiling)
			Profiling::end(&profiling_state, &Profiling::present_overhead);
	}

	LogDebug("  returns %x\n", hr);
	get_tls()->upscaling_hooks_armed = true;
	return hr;
	//return Present(Flags, [this, SyncInterval, Flags]()->HRESULT {
	//	return mOrigSwapChain->Present(SyncInterval, Flags);
	//	});
}
STDMETHODIMP_(HRESULT __stdcall) HackerSwapChainDirectMode::GetBuffer(UINT Buffer, REFIID riid, void ** ppSurface)
{
	LogDebug("HackerSwapChainDirectMode::GetBuffer(%s@%p) called with IID: %s, buffer = %i\n", type_name(this), this, NameFromIID(riid).c_str(), Buffer);
	HRESULT hr;
	if (Buffer < mHackerBackBuffers.size())
	{
		LogDebug("mHackerBackBuffers.size() = %llu \n", mHackerBackBuffers.size());
		HackerBackBuffer *back_buffer = mHackerBackBuffers[Buffer];
		if (riid == __uuidof(ID3D11Texture2D) || riid == __uuidof(ID3D11Resource))
		{
			LogDebug("returns wrapper handle = %p , orig handle = %p\n", back_buffer, back_buffer->mOrigTexture2D);
			back_buffer->mOrigTexture2D->AddRef();
			*ppSurface = back_buffer;
			return D3D_OK;
		}
		else {
			hr = back_buffer->mOrigTexture2D->QueryInterface(riid, ppSurface);
			if (FAILED(hr))
				hr = mOrigSwapChain->GetBuffer(Buffer, riid, ppSurface);
		}
	}
	else
		hr = mOrigSwapChain->GetBuffer(Buffer, riid, ppSurface);
	LogDebug("  returns %x\n", hr);
	return hr;
}
STDMETHODIMP_(HRESULT __stdcall) HackerSwapChainDirectMode::SetFullscreenState(BOOL Fullscreen, IDXGIOutput * pTarget)
{

	LogInfo("HackerSwapChainDirectMode::SetFullscreenState(%s@%p) called with\n", type_name(this), this);
	LogInfo("  Fullscreen = %d\n", Fullscreen);
	LogInfo("  Target = %p\n", pTarget);
	HRESULT hr = S_OK;
	if (mUpscaling || (monitors.size() > 1 && G->target_display_mode))
		hr = HackerUpscalingSwapChain::SetFullscreenState(Fullscreen, pTarget);
	else
		hr = HackerSwapChain::SetFullscreenState(Fullscreen, pTarget);
	return hr;
}
STDMETHODIMP_(HRESULT __stdcall) HackerSwapChainDirectMode::GetDesc(DXGI_SWAP_CHAIN_DESC * pDesc)
{
	LogDebug("HackerSwapChainDirectMode::GetDesc(%s@%p) \n", type_name(this), this);

	HRESULT hr = HackerSwapChain::GetDesc(pDesc);
	if (!mOrigUAV)
		pDesc->BufferUsage &= ~DXGI_USAGE_UNORDERED_ACCESS;
	if (mOrigSRV)
		pDesc->BufferUsage |= DXGI_USAGE_SHADER_INPUT;
	pDesc->BufferDesc.Width = mHackerBackBuffers[0]->orig_desc.Width;
	pDesc->BufferDesc.Height = mHackerBackBuffers[0]->orig_desc.Height;
	LogDebug("Returning Width - %i, Height - %i \n", mHackerBackBuffers[0]->orig_desc.Width, mHackerBackBuffers[0]->orig_desc.Height);
	return hr;
}
STDMETHODIMP_(HRESULT __stdcall) HackerSwapChainDirectMode::ResizeBuffers(UINT BufferCount, UINT Width, UINT Height, DXGI_FORMAT NewFormat, UINT SwapChainFlags)
{
    LogInfo("HackerSwapChainDirectMode::ResizeBuffers(%s@%p)\n", type_name(this), this);
    LogInfo("  BufferCount - %i, Width - %i, Height - %i, Format - %s, Flags - %i \n", BufferCount, Width, Height, TexFormatStr(NewFormat), SwapChainFlags);
	//UINT currentWidth = mHackerBackBuffers[0]->orig_desc.Width;
	//UINT currentHeight = mHackerBackBuffers[0]->orig_desc.Height;
	if (mUpscaling > 0 && G->SCREEN_WIDTH > 0 && G->SCREEN_HEIGHT > 0)
	{
		UINT actualWidth = Width > 0 ? Width : G->GAME_CLIENTRECT_WIDTH;
		UINT actualHeight = Height > 0 ? Height : G->GAME_CLIENTRECT_HEIGHT;
		G->GAME_WINDOW_WIDTH_PREV = G->GAME_WINDOW_WIDTH;
		G->GAME_WINDOW_HEIGHT_PREV = G->GAME_WINDOW_HEIGHT;
		int GAME_CLIENTRECT_WIDTH = G->GAME_CLIENTRECT_WIDTH;
		int GAME_CLIENTRECT_HEIGHT = G->GAME_CLIENTRECT_HEIGHT;
		if (SwapChainFlags & DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH)
		{
			G->GAME_CLIENTRECT_WIDTH = actualWidth;
			G->GAME_CLIENTRECT_HEIGHT = actualHeight;

			G->GAME_WINDOW_WIDTH += (G->GAME_CLIENTRECT_WIDTH - GAME_CLIENTRECT_WIDTH);
			G->GAME_WINDOW_HEIGHT += (G->GAME_CLIENTRECT_HEIGHT - GAME_CLIENTRECT_HEIGHT);

		}
		ReleaseRealBackBufferResources();
		//if (G->gDirectMode == DirectMode::Nvidia_DX11) {
		//	NvAPIOverride();
		//	if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(mHackerDeviceDM->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO))
		//		LogInfo("    failed to force stereo creation mode for direct mode.\n");
		//}
		get_tls()->upscaling_hooks_armed = false;
		HRESULT hr = mOrigSwapChain->ResizeBuffers(BufferCount, G->SCREEN_WIDTH, G->SCREEN_HEIGHT, NewFormat, SwapChainFlags);
		if (SUCCEEDED(hr))
		{
			if (SwapChainFlags & DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH)
			{
				InternalDimensionsSet();
				if (G->GAME_CLIENTRECT_HEIGHT != GAME_CLIENTRECT_HEIGHT || G->GAME_CLIENTRECT_WIDTH != GAME_CLIENTRECT_WIDTH)
					UpdateClip();
				if (G->GAME_WINDOW_WIDTH_PREV != G->GAME_WINDOW_WIDTH || G->GAME_WINDOW_HEIGHT_PREV != G->GAME_WINDOW_HEIGHT)
				{
					WINDOWPOS pos;
					pos.hwnd = G->hWnd;
					pos.hwndInsertAfter = NULL;
					pos.flags = 0;
					pos.x = G->GAME_WINDOW_LEFT;
					pos.y = G->GAME_WINDOW_TOP;
					pos.cx = G->GAME_WINDOW_WIDTH;
					pos.cy = G->GAME_WINDOW_HEIGHT;

					NCCALCSIZE_PARAMS params;
					params.rgrc[0].left = G->GAME_WINDOW_LEFT;
					params.rgrc[0].top = G->GAME_WINDOW_TOP;
					params.rgrc[0].right = params.rgrc[0].left + G->GAME_WINDOW_WIDTH;
					params.rgrc[0].bottom = params.rgrc[0].top + G->GAME_WINDOW_HEIGHT;
					params.rgrc[1].left = G->GAME_WINDOW_LEFT;
					params.rgrc[1].top = G->GAME_WINDOW_TOP;
					params.rgrc[1].right = params.rgrc[0].left + G->GAME_WINDOW_WIDTH_PREV;
					params.rgrc[1].bottom = params.rgrc[0].top + G->GAME_WINDOW_HEIGHT_PREV;
					params.rgrc[2].left = G->GAME_WINDOW_LEFT + G->GAME_CLIENTRECT_LEFT;
					params.rgrc[2].top = G->GAME_WINDOW_TOP + G->GAME_CLIENTRECT_TOP;
					params.rgrc[2].right = params.rgrc[0].left + G->GAME_CLIENTRECT_WIDTH;
					params.rgrc[2].bottom = params.rgrc[0].top + G->GAME_CLIENTRECT_HEIGHT;
					params.lppos = &pos;
					SendMessage(G->hWnd, WM_NCCALCSIZE, 1, (LPARAM)&params);
					SendMessage(G->hWnd, WM_WINDOWPOSCHANGED, 0, (LPARAM)&pos);
					//SendMessage(G->hWnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM(G->GAME_WINDOW_WIDTH, G->GAME_WINDOW_HEIGHT));
				}
			}
			if (mFakeSwapChain1) {
				hr = ResizeFakeSwapChain(BufferCount, actualWidth, actualHeight, NewFormat, SwapChainFlags);
				if (FAILED(hr))
					CreateFakeBackBufferResources(0, actualWidth, actualHeight);
			}
			else
				ReleaseFakeBackBufferResources();

			G->GAME_WINDOW_LEFT_PREV = G->GAME_WINDOW_LEFT;
			G->GAME_WINDOW_TOP_PREV = G->GAME_WINDOW_TOP;
			G->GAME_WINDOW_WIDTH_PREV = G->GAME_WINDOW_WIDTH;
			G->GAME_WINDOW_HEIGHT_PREV = G->GAME_WINDOW_HEIGHT;
		}
		else {
			G->GAME_WINDOW_WIDTH = G->GAME_WINDOW_WIDTH_PREV;
			G->GAME_WINDOW_HEIGHT = G->GAME_WINDOW_HEIGHT_PREV;
			G->GAME_CLIENTRECT_WIDTH = GAME_CLIENTRECT_WIDTH;
			G->GAME_CLIENTRECT_HEIGHT = GAME_CLIENTRECT_HEIGHT;
		}
		get_tls()->upscaling_hooks_armed = true;
		//if (G->gDirectMode == DirectMode::Nvidia_DX11) {
		//	NvAPIOverride();
		//	if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(mHackerDeviceDM->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO))
		//		LogInfo("    failed to force mono creation mode for direct mode.\n");
		//}
		if (SUCCEEDED(hr))
		{
			//UINT actualWidth = Width;
			//UINT actualHeight = Height;
			ActualOrigSwapChainWidthHeight(&actualWidth, &actualHeight, mOrigSwapChain);
			if (heuristic_could_be_possible_resolution(actualWidth, actualHeight))
			{
				//G->GAME_INTERNAL_WIDTH = actualWidth;
				//G->GAME_INTERNAL_HEIGHT = actualHeight;
				ProcessResolution(actualWidth, actualHeight);
				//InternalDimensionsSet();
			}
			CreateFakeBackBufferResources(BufferCount, actualWidth, actualHeight);
		}
		CreateRealBackBufferResources();
		return hr;
	}
	else {
		RECT rect;
		real_GetClientRect(G->hWnd, &rect);
		UINT actualWidth = Width > 0 ? Width : rect.right;
		UINT actualHeight = Height > 0 ? Height : rect.bottom;
		ReleaseRealBackBufferResources();
		//if (G->gDirectMode == DirectMode::Nvidia_DX11) {
		//	NvAPIOverride();
		//	if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(mHackerDeviceDM->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO))
		//		LogInfo("    failed to force stereo creation mode for direct mode.\n");
		//}
		bool overrideMonitor = monitors.size() > 1 && G->target_display_mode;
		if (overrideMonitor)
			get_tls()->upscaling_hooks_armed = false;
		HRESULT hr = mOrigSwapChain->ResizeBuffers(BufferCount, Width, Height, NewFormat, SwapChainFlags);
		if (overrideMonitor)
			get_tls()->upscaling_hooks_armed = true;
		if (SUCCEEDED(hr))
		{
			if (mFakeSwapChain1) {
				hr = ResizeFakeSwapChain(BufferCount, actualWidth, actualHeight, NewFormat, SwapChainFlags);
				if (FAILED(hr))
					CreateFakeBackBufferResources(0, actualWidth, actualHeight);
			}
			else
				ReleaseFakeBackBufferResources();
		}
		//if (G->gDirectMode == DirectMode::Nvidia_DX11) {
		//	NvAPIOverride();
		//	if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(mHackerDeviceDM->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO))
		//		LogInfo("    failed to force mono creation mode for direct mode.\n");
		//}
		if (SUCCEEDED(hr)) {
			//UINT actualWidth = Width;
			//UINT actualHeight = Height;
			ActualOrigSwapChainWidthHeight(&actualWidth, &actualHeight, mOrigSwapChain);
			//G->GAME_INTERNAL_WIDTH = actualWidth;
			//G->GAME_INTERNAL_HEIGHT = actualHeight;
			ProcessResolution(actualWidth, actualHeight);
			mActualBBWidth = actualWidth;
			mActualBBHeight = actualHeight;
			LogDebug("mActualBBWidth - %i, mActualBBHeight - %i \n", mActualBBWidth, mActualBBHeight);
			CreateFakeBackBufferResources(BufferCount, actualWidth, actualHeight);	
		}
		CreateRealBackBufferResources();
		return hr;
	}
}
STDMETHODIMP_(HRESULT __stdcall) HackerSwapChainDirectMode::ResizeTarget(const DXGI_MODE_DESC * pNewTargetParameters)
{
	LogInfo("HackerSwapChainDirectMode::ResizeTarget(%s@%p) \n", type_name(this), this);
	//if (G->gDirectMode == DirectMode::Nvidia_DX11) {
	//	NvAPIOverride();
	//	if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(mHackerDeviceDM->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO))
	//		LogInfo("    failed to force stereo creation mode for direct mode.\n");
	//}
	HRESULT hr;
	if (mUpscaling > 0)
		hr = HackerUpscalingSwapChain::ResizeTarget(pNewTargetParameters);
	else if (monitors.size() > 1 && G->target_display_mode)
	{
		get_tls()->upscaling_hooks_armed = false;
		hr = HackerSwapChain::ResizeTarget(pNewTargetParameters);
		get_tls()->upscaling_hooks_armed = true;
	}else
		hr = HackerSwapChain::ResizeTarget(pNewTargetParameters);
	//if (G->gDirectMode == DirectMode::Nvidia_DX11) {
	//	NvAPIOverride();
	//	if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(mHackerDeviceDM->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO))
	//		LogInfo("    failed to force mono creation mode for direct mode.\n");
	//}
	return hr;
}
STDMETHODIMP_(HRESULT __stdcall) HackerSwapChainDirectMode::GetDesc1(DXGI_SWAP_CHAIN_DESC1* pDesc)
{
	LogDebug("HackerSwapChainDirectMode::GetDesc1(%s@%p) \n", type_name(this), this);
	HRESULT hr = HackerSwapChain::GetDesc1(pDesc);
	if (!mOrigUAV)
		pDesc->BufferUsage &= ~DXGI_USAGE_UNORDERED_ACCESS;
	if (mOrigSRV)
		pDesc->BufferUsage |= DXGI_USAGE_SHADER_INPUT;
	pDesc->Width = mHackerBackBuffers[0]->orig_desc.Width;
	pDesc->Height = mHackerBackBuffers[0]->orig_desc.Height;
	LogDebug("Returning Width - %i, Height - %i \n", mHackerBackBuffers[0]->orig_desc.Width, mHackerBackBuffers[0]->orig_desc.Height);
	return hr;
}
HRESULT __stdcall HackerSwapChainDirectMode::Present1(UINT SyncInterval, UINT PresentFlags, const DXGI_PRESENT_PARAMETERS* pPresentParameters)
{
	LogDebug("HackerSwapChainDirectMode::Present1(%s@%p) called\n", type_name(this), this);
	LogDebug("  SyncInterval = %d\n", SyncInterval);
	LogDebug("  Flags = %d\n", PresentFlags);

	Profiling::State profiling_state = { 0 };
	get_tls()->upscaling_hooks_armed = false;
	bool profiling = false;
	bool depth_buffer_detect_run;
	bool depth_buffer_changed;
	if (!(PresentFlags & DXGI_PRESENT_TEST)) {
		// Profiling::mode may change below, so make a copy
		profiling = Profiling::mode == Profiling::Mode::SUMMARY;
		if (profiling)
			Profiling::start(&profiling_state);

		if (G->auto_detect_depth_buffer)
			mHackerDeviceDM->DetectDepthBuffer(&depth_buffer_detect_run, &depth_buffer_changed);
		// Every presented frame, we want to take some CPU time to run our actions,
		// which enables hunting, and snapshots, and aiming overrides and other inputs

		SaveState();
		RunFrameActions<HackerDeviceDirectMode, HackerContextDirectMode, HackerSwapChainDirectMode>(G->gDirectMode != DirectMode::Spatial_Labs || !GetRTV);
		if (profiling)
			Profiling::end(&profiling_state, &Profiling::present_overhead);
	}

	HRESULT hr;
	//get_tls()->upscaling_hooks_armed = false;
    {
        if (G->SYNC_INTERVAL != -1)
            SyncInterval = G->SYNC_INTERVAL;
        if (G->PRESENT_FLAGS != -1)
            PresentFlags = G->PRESENT_FLAGS;

        get_tls()->hooking_quirk_protection = true; // Present may call D3D11CreateDevice, which we may have hooked
        hr = mOrigSwapChain->Present1(SyncInterval, PresentFlags, pPresentParameters);
        get_tls()->hooking_quirk_protection = false;
    }
    //get_tls()->upscaling_hooks_armed = true;
	if (!(PresentFlags & DXGI_PRESENT_TEST)) {
		if (profiling)
			Profiling::start(&profiling_state);

		// Update the stereo params texture just after the present so that 
		// shaders get the new values for the current frame:
		if (G->dm_auto_convergence_post_present)
		{
			Autoconvergence();
		}
		UpdateStereoParams();

		G->bb_is_upscaling_bb = !!mUpscaling && G->upscaling_command_list_using_explicit_bb_flip;

		// Run the post present command list now, which can be used to restore
		// state changed in the pre-present command list, or to perform some
		// action at the start of a frame:
		get_tls()->upscaling_hooks_armed = true;
		RunCommandList(mHackerDeviceDM, mHackerContextDM, &G->post_present_command_list, NULL, true);
		get_tls()->upscaling_hooks_armed = false;
		if (G->auto_detect_depth_buffer)
			mHackerDeviceDM->DepthBufferPostCommandList(depth_buffer_detect_run, depth_buffer_changed);
		if (G->matrix_analyzer) {
			if (!mHackerDeviceDM->matrix_buffer_copied_this_frame) {
				if (mHackerDeviceDM->copied_matrix_strictness > 0)
					mHackerDeviceDM->copied_matrix_strictness--;
			}
			else
			{
				mHackerDeviceDM->matrix_buffer_copied_this_frame = false;
				mHackerDeviceDM->copied_matrix_strictness = 2;
			}
		}
		HudDetectionTex();

		RestoreState();
		if (profiling)
			Profiling::end(&profiling_state, &Profiling::present_overhead);
	}
	LogDebug("  returns %x\n", hr);
	get_tls()->upscaling_hooks_armed = true;
	return hr;
}
static bool outputsAreEqual(IDXGIOutput* pOutput1, IDXGIOutput* pOutput2)
{
	DXGI_OUTPUT_DESC desc1;
	pOutput1->GetDesc(&desc1);
	DXGI_OUTPUT_DESC desc2;
	pOutput2->GetDesc(&desc2);
	if (desc1.Monitor == desc2.Monitor)
		return true;
	return false;
}
void HackerSwapChainDirectMode::adjustSwapChainWindow()
{
	bool upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
	get_tls()->upscaling_hooks_armed = false;
	WINDOWINFO pmi;
	real_GetWindowInfo(G->hWnd, &pmi);
	bool adjustment = false;
	if (mUpscaling)
	{
		if ((pmi.rcWindow.right - pmi.rcWindow.left) != G->SCREEN_WIDTH && (pmi.rcWindow.bottom - pmi.rcWindow.top) != G->SCREEN_HEIGHT)
			adjustment = true;
	}
	if (!adjustment && outputOverride)
	{
		if (NearestOutputFromRect(pmi.rcWindow) != outputOverride)
			adjustment = true;
		if (!adjustment)
		{
			BOOL curFullscreen = false;
			IDXGIOutput* pTarget = nullptr;
			mOrigSwapChain->GetFullscreenState(&curFullscreen, &pTarget);
			if (curFullscreen && pTarget)
			{
				if (!outputsAreEqual(pTarget, outputOverride))
					adjustment = true;
			}
			if (pTarget)
				pTarget->Release();
		}
	}
	if (!adjustment) {
		SetForegroundWindow(G->hWnd);
		get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
		return;
	}

	SetWndProc(DefWindowProc);

	BOOL curFullscreen = false;
	mOrigSwapChain->GetFullscreenState(&curFullscreen, NULL);
	if (curFullscreen && G->gDirectMode > 1)
	{
		mOrigSwapChain->SetFullscreenState(FALSE, NULL);
	}

	if (outputOverride && !G->target_display_mode) {
		SetWndProc(mUpscaling ? fProxyUpscalingWndProc : fProxyWndProc);
		G->GAME_WINDOW_LEFT = G->override_desktop.left;
		G->GAME_WINDOW_TOP = G->override_desktop.top;
		G->GAME_WINDOW_LEFT_PREV = G->override_desktop.left;
		G->GAME_WINDOW_TOP_PREV = G->override_desktop.top;
		MoveWindow(G->hWnd, G->override_desktop.left, G->override_desktop.top, pmi.rcWindow.right - pmi.rcWindow.left, pmi.rcWindow.bottom - pmi.rcWindow.top, true);
		SetWndProc(DefWindowProc);
	}

	int X = pmi.rcWindow.left;
	int Y = pmi.rcWindow.top;
	int width = pmi.rcWindow.right - pmi.rcWindow.left;
	int height = pmi.rcWindow.bottom - pmi.rcWindow.top;
	if (mUpscaling)
	{
		width = G->SCREEN_WIDTH;
		height = G->SCREEN_HEIGHT;
		if (outputOverride)
		{
			X = G->override_desktop.left;
			Y = G->override_desktop.top;
		}
	}
	else if (outputOverride && outputGame && outputOverride != outputGame)
	{
		X = G->override_desktop.left + (pmi.rcWindow.left - G->game_desktop.left);
		Y = G->override_desktop.top + (pmi.rcWindow.top - G->game_desktop.top);
	}
	MoveWindow(G->hWnd, X, Y, width, height, true);

	if (mUpscaling) {
		SetWindowRgn(G->hWnd, NULL, TRUE);
	}
	WINDOWPLACEMENT placement;
	placement.length = sizeof(WINDOWPLACEMENT);
	GetWindowPlacement(G->hWnd, &placement);
	placement.ptMaxPosition = POINT{ X, Y };
	//placement.ptMinPosition = POINT{ X, Y };
	placement.rcNormalPosition = RECT{ X, Y, X + width, Y + height };
	SetWindowPlacement(G->hWnd, &placement);

	if (curFullscreen)
	{
		mOrigSwapChain->SetFullscreenState(TRUE, outputOverride);
	}

	if (mUpscaling)
	{
		DXGI_SWAP_CHAIN_DESC desc;
		mOrigSwapChain->GetDesc(&desc);

		DXGI_MODE_DESC tDesc;
		tDesc.Width = width;
		tDesc.Height = height;
		tDesc.Format = desc.BufferDesc.Format;
		tDesc.RefreshRate = desc.BufferDesc.RefreshRate;
		tDesc.Scaling = DXGI_MODE_SCALING::DXGI_MODE_SCALING_UNSPECIFIED;
		tDesc.ScanlineOrdering = desc.BufferDesc.ScanlineOrdering;

		mOrigSwapChain->ResizeTarget(&tDesc);

		SetWndProc(fProxyUpscalingWndProc);
		SetForegroundWindow(G->hWnd);
	}
	else {
		SetWndProc(fProxyWndProc);
		SetForegroundWindow(G->hWnd);
	}
	get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
}

IDXGISwapChain* HackerSwapChain::GetOrigSwapChain()
{
	LogDebug("HackerSwapChain::GetOrigSwapChain returns %p\n", mOrigSwapChain);
	return mOrigSwapChain;
}
#ifdef SPATIAL_LABS
#define M_PI (atan(1) * 4)
float adjustedFOV(float interocularDistance) {
	float avgInterocularDistance = 64; // average interocular distance millimeters
	float avgFOV = 120.0; // average binocular field of view in degrees
	float adjustedFOV = 2.0 * atan2(tan(avgFOV / 2.0 * M_PI / 180.0) * (interocularDistance / avgInterocularDistance), 1.0) * 180.0 / (atan(1) * 4);
	return adjustedFOV;
}
float calculateObjectWidth(float distance, float fov_degrees) {
	float fov_radians = fov_degrees * M_PI / 180.0; // convert FOV from degrees to radians
	float objectWidth = 2 * distance * tan(fov_radians / 2);
	return objectWidth;
}
float calculateEyeSeparation(const SR_eyePair& eyes, HMONITOR hMonitor)
{
	// Distance between the eyes
	float distance_between_eyes = sqrt(pow(eyes.left.x - eyes.right.x, 2) +
		pow(eyes.left.y - eyes.right.y, 2) +
		pow(eyes.left.z - eyes.right.z, 2));
	if (distance_between_eyes <= 45.0f || distance_between_eyes >= 80.0f)
		return G->dm_eye_separation;

	// Calculate midpoint between the eyes
	float midpointX = (eyes.left.x + eyes.right.x) / 2.0f;
	float midpointY = (eyes.left.y + eyes.right.y) / 2.0f;
	float midpointZ = (eyes.left.z + eyes.right.z) / 2.0f;

	UINT dpiX, dpiY;
	GetDpiForMonitor(hMonitor, MDT_RAW_DPI, &dpiX, &dpiY);
	float screen_width_mm = G->SCREEN_WIDTH * 25.4f / dpiX;

	float screen_distance = sqrt(pow(midpointX, 2) + pow(midpointY, 2) + pow(midpointZ, 2));
	float adjusted_fov = adjustedFOV(distance_between_eyes) / 4.0f;
	float normalised_width_mm = calculateObjectWidth(screen_distance, adjusted_fov);
	float scaled_screen_width = (screen_width_mm / normalised_width_mm) * screen_width_mm;

	// Calculate eye separation based on the scaled screen width and distance between the eyes
	return distance_between_eyes / scaled_screen_width;
}
#endif
void HackerSwapChainDirectMode::UpdateStereoParams()
{
#ifdef SPATIAL_LABS
	if (mLatestEyePairDirty)
	{
		IDXGIOutput* pOutput = nullptr;
		mOrigSwapChain->GetContainingOutput(&pOutput);
		if (pOutput)
		{
			DXGI_OUTPUT_DESC desc;
			pOutput->GetDesc(&desc);
			G->dm_eye_separation = calculateEyeSeparation(mLatestEyePair, desc.Monitor);
			G->dm_final_separation = G->dm_eye_separation * G->dm_actual_separation * 0.01f;
			pOutput->Release();
		}
		mLatestEyePairDirty = false;
	}
#endif
		LogInfo("dm_convergence - %f \n", G->dm_actual_convergence);
		LogInfo("dm_eye_separation - %f \n", G->dm_eye_separation);
		LogInfo("dm_final_separation - %f \n", G->dm_final_separation);
		LogInfo("nearest_w - %f \n", mHackerDeviceDM->nearest_w);
		LogInfo("scale - %f \n", mHackerDeviceDM->scale);

		G->dm_prev_final_separation = start_of_frame_final_sep;
		start_of_frame_final_sep = G->dm_final_separation;

		G->dm_prev_convergence = start_of_frame_conv;
		start_of_frame_conv = G->dm_actual_convergence;

		if (G->dm_auto_convergence_uav_buffer_updates && (G->dm_auto_convergence > 0 || G->dm_nearest_w))
		{
			G->dm_final_separation = G->dm_eye_separation * G->dm_actual_separation * 0.01f;
			mHackerDeviceDM->mono_cb_dirty = true;
			mHackerDeviceDM->lastUpdatedBuf = mHackerDeviceDM->auto_convergence_uav_buf;
			if (G->dm_game_3dvision_fix)
			{
				if (mHackerDeviceDM->mDMMappedSeparation != G->dm_actual_separation) {
					LogDebug("Setting nvapi separation - %f \n", G->dm_actual_separation);
					NvAPIOverride();
					NvAPI_Stereo_SetSeparation(mHackerDeviceDM->mStereoHandle, G->dm_actual_separation);
				}
				if (mHackerDeviceDM->mDMMappedConvergence != G->dm_actual_convergence) {
					LogDebug("Setting nvapi convergence - %f \n", G->dm_actual_convergence);
					NvAPIOverride();
					NvAPI_Stereo_SetConvergence(mHackerDeviceDM->mStereoHandle, G->dm_actual_convergence);
				}
			}
			UpdateStereoParamsShader();
			mHackerDeviceDM->mDMMappedStereoEnabled = G->dm_stereo_enabled;
			mHackerDeviceDM->mDMMappedConvergence = G->dm_actual_convergence;
			mHackerDeviceDM->mDMMappedNearestW = mHackerDeviceDM->nearest_w;
			mHackerDeviceDM->mDMMappedSeparation = G->dm_actual_separation;
			mHackerDeviceDM->mDMMappedPrevSeparation = G->dm_prev_final_separation;
			mHackerDeviceDM->mDMMappedPrevConvergence = G->dm_prev_convergence;
			mHackerDeviceDM->mDMMappedHudOffset = mHackerDeviceDM->hud_offset;
			return;
		}
		
		D3D11_MAPPED_SUBRESOURCE mapping;
		if (((mHackerDeviceDM->mDMMappedSeparation != G->dm_actual_separation) && G->dm_stereo_enabled) || (G->dm_stereo_enabled != mHackerDeviceDM->mDMMappedStereoEnabled) || (mHackerDeviceDM->mDMMappedPrevSeparation != G->dm_prev_final_separation) || (mHackerDeviceDM->mDMMappedConvergence != G->dm_actual_convergence) || (mHackerDeviceDM->mDMMappedPrevConvergence != G->dm_prev_convergence) || (mHackerDeviceDM->mDMMappedNearestW != mHackerDeviceDM->nearest_w) || (mHackerDeviceDM->mDMMappedHudOffset != mHackerDeviceDM->hud_offset))
		{
			G->dm_final_separation = G->dm_eye_separation * G->dm_actual_separation * 0.01f;
			mHackerDeviceDM->mono_cb_dirty = true;
			mHackerDeviceDM->lastUpdatedBuf = mHackerDeviceDM->buffers_staging;
			if (G->dm_game_3dvision_fix)
			{
				if (mHackerDeviceDM->mDMMappedSeparation != G->dm_actual_separation) {
					NvAPIOverride();
					NvAPI_Stereo_SetSeparation(mHackerDeviceDM->mStereoHandle, G->dm_actual_separation);
				}
				if (mHackerDeviceDM->mDMMappedConvergence != G->dm_actual_convergence) {
					NvAPIOverride();
					NvAPI_Stereo_SetConvergence(mHackerDeviceDM->mStereoHandle, G->dm_actual_convergence);
				}
			}

			mHackerDeviceDM->mDMMappedStereoEnabled = G->dm_stereo_enabled;
			mHackerDeviceDM->mDMMappedConvergence = G->dm_actual_convergence;
			mHackerDeviceDM->mDMMappedNearestW = mHackerDeviceDM->nearest_w;
			mHackerDeviceDM->mDMMappedSeparation = G->dm_actual_separation;
			mHackerDeviceDM->mDMMappedPrevSeparation = G->dm_prev_final_separation;
			mHackerDeviceDM->mDMMappedPrevConvergence = G->dm_prev_convergence;
			mHackerDeviceDM->mDMMappedHudOffset = mHackerDeviceDM->hud_offset;

			//float hud_offset = max(min((G->dm_final_separation * (mHackerDeviceDM->nearest_w - (G->dm_auto_convergence > 0 ? mHackerDeviceDM->new_convergence : G->dm_convergence)) / mHackerDeviceDM->nearest_w), G->dm_auto_hud_offset_max), G->dm_auto_hud_offset_min);

			mHackerDeviceDM->leftData.separation = G->dm_stereo_enabled ? -G->dm_final_separation : 0.0f;
			mHackerDeviceDM->leftData.convergence = G->dm_actual_convergence;
			//mHackerDeviceDM->leftData.eye = 0;
			//mHackerDeviceDM->leftData.transform = 1.0f;
			mHackerDeviceDM->leftData.hud_offset = -mHackerDeviceDM->hud_offset;
			mHackerDeviceDM->leftData.nearest_w = mHackerDeviceDM->nearest_w;
			mHackerDeviceDM->leftData.rawSeparation = G->dm_stereo_enabled ? -G->dm_actual_separation * 0.01f : 0.0f;
			mHackerDeviceDM->leftData.prev_final_separation = G->dm_stereo_enabled ? -G->dm_prev_final_separation : 0.0f;
			mHackerDeviceDM->leftData.prev_convergence = G->dm_prev_convergence;
			/*left._separation = G->dm_final_separation;
			left._convergence = G->dm_convergence;
			left._eye = 1;
			left._transform = 1.0f;
			left._nearest = nearest;
			left._rawSeparation = G->dm_separation * 0.01f;*/

			mHackerDeviceDM->rightData.separation = G->dm_stereo_enabled ? G->dm_final_separation : 0.0f;
			mHackerDeviceDM->rightData.convergence = G->dm_actual_convergence;
			//mHackerDeviceDM->rightData.eye = 1;
			//mHackerDeviceDM->rightData.transform = 1.0f;
			mHackerDeviceDM->rightData.hud_offset = mHackerDeviceDM->hud_offset;
			mHackerDeviceDM->rightData.nearest_w = mHackerDeviceDM->nearest_w;
			mHackerDeviceDM->rightData.rawSeparation = G->dm_stereo_enabled ? G->dm_actual_separation * 0.01f : 0.0f;
			mHackerDeviceDM->rightData.prev_final_separation = G->dm_stereo_enabled ? G->dm_prev_final_separation : 0.0f;
			mHackerDeviceDM->rightData.prev_convergence = G->dm_prev_convergence;
			/*right._separation = -G->dm_final_separation;
			right._convergence = G->dm_convergence;
			right._eye = 0;
			right._transform = 1.0f;
			right._nearest = -nearest;
			right._rawSeparation = -G->dm_separation * 0.01f;*/

			mHackerDeviceDM->leftMonoData.separation = G->dm_stereo_enabled ? -G->dm_final_separation : 0.0f;
			mHackerDeviceDM->leftMonoData.convergence = G->dm_actual_convergence;
			//mHackerDeviceDM->leftMonoData.eye = 0;
			//mHackerDeviceDM->leftMonoData.transform = 0.0f;
			mHackerDeviceDM->leftMonoData.hud_offset = -mHackerDeviceDM->hud_offset;
			mHackerDeviceDM->leftMonoData.nearest_w = mHackerDeviceDM->nearest_w;
			mHackerDeviceDM->leftMonoData.rawSeparation = G->dm_stereo_enabled ? -G->dm_actual_separation * 0.01f : 0.0f;
			mHackerDeviceDM->leftMonoData.prev_final_separation = G->dm_stereo_enabled ? -G->dm_prev_final_separation : 0.0f;
			mHackerDeviceDM->leftMonoData.prev_convergence = G->dm_prev_convergence;
			/*left_mono._separation = G->dm_final_separation;
			left_mono._convergence = G->dm_convergence;
			left_mono._eye = 1;
			left_mono._transform = 0.0f;
			left_mono._nearest = nearest;
			left_mono._rawSeparation = G->dm_separation * 0.01f;*/

			mHackerDeviceDM->rightMonoData.separation = G->dm_stereo_enabled ? G->dm_final_separation : 0.0f;
			mHackerDeviceDM->rightMonoData.convergence = G->dm_actual_convergence;
			//mHackerDeviceDM->rightMonoData.eye = 1;
			//mHackerDeviceDM->rightMonoData.transform = 0.0f;
			mHackerDeviceDM->rightMonoData.hud_offset = mHackerDeviceDM->hud_offset;
			mHackerDeviceDM->rightMonoData.nearest_w = mHackerDeviceDM->nearest_w;
			mHackerDeviceDM->rightMonoData.rawSeparation = G->dm_stereo_enabled ? G->dm_actual_separation * 0.01f : 0.0f;
			mHackerDeviceDM->rightMonoData.prev_final_separation = G->dm_stereo_enabled ? G->dm_prev_final_separation : 0.0f;
			mHackerDeviceDM->rightMonoData.prev_convergence = G->dm_prev_convergence;
			/*right_mono._separation = -G->dm_final_separation;
			right_mono._convergence = G->dm_convergence;
			right_mono._eye = 0;
			right_mono._transform = 0.0f;
			right_mono._nearest = -nearest;
			right_mono._rawSeparation = -G->dm_separation * 0.01f;*/
			//per_frame_params per_frame;
			//per_frame.convergence = G->dm_convergence;
			//mHackerDeviceDM->mDMMappedNearestObjectOffset = min((G->dm_final_separation * (mHackerDeviceDM->nearest_w - G->dm_convergence) / mHackerDeviceDM->nearest_w), G->dm_hud_depth_max_offset_in);
			//per_frame.nearest_object_offset = min((G->dm_final_separation * (mHackerDeviceDM->nearest_w - G->dm_convergence) / mHackerDeviceDM->nearest_w), G->dm_hud_depth_max_offset_in);
			//stereo.vp_width = mHackerDeviceDM->mMappedViewportWidth;
			stereoParams stagingData[4] = { mHackerDeviceDM->leftData, mHackerDeviceDM->rightData, mHackerDeviceDM->leftMonoData, mHackerDeviceDM->rightMonoData};
			mHackerDeviceDM->GetPassThroughOrigContext1()->Map(mHackerDeviceDM->buffers_staging, 0, D3D11_MAP_WRITE, 0, &mapping);
			memcpy(mapping.pData, &stagingData, (sizeof(stereoParams) * 4));
			mHackerDeviceDM->GetPassThroughOrigContext1()->Unmap(mHackerDeviceDM->buffers_staging, 0);
			D3D11_BOX src;
			src.left = 0;
			src.right = sizeof(stereoParams);
			src.top = 0;
			src.bottom = 1;
			src.front = 0;
			src.back = 1;
			mHackerDeviceDM->GetPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->left, 0, 0, 0, 0, mHackerDeviceDM->buffers_staging, 0, &src);
			src.left = src.right;
			src.right = sizeof(stereoParams) * 2;
			mHackerDeviceDM->GetPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->right, 0, 0, 0, 0, mHackerDeviceDM->buffers_staging, 0, &src);
			src.left = src.right;
			src.right = sizeof(stereoParams) * 3;
			mHackerDeviceDM->GetPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->mono_left, 0, 0, 0, 0, mHackerDeviceDM->buffers_staging, 0, &src);
			src.left = src.right;
			src.right = sizeof(stereoParams) * 4;
			mHackerDeviceDM->GetPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->mono_right, 0, 0, 0, 0, mHackerDeviceDM->buffers_staging, 0, &src);

			/*mHackerDeviceDM->GetPassThroughOrigContext1()->CopyResource(mHackerDeviceDM->left, mHackerDeviceDM->left_staging);

			mHackerDeviceDM->GetPassThroughOrigContext1()->Map(mHackerDeviceDM->mono_left_staging, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapping);
			memcpy(mapping.pData, &left_mono, sizeof(stereoParams));
			mHackerDeviceDM->GetPassThroughOrigContext1()->Unmap(mHackerDeviceDM->mono_left_staging, 0);
			mHackerDeviceDM->GetPassThroughOrigContext1()->CopyResource(mHackerDeviceDM->mono_left, mHackerDeviceDM->mono_left_staging);

			mHackerDeviceDM->GetPassThroughOrigContext1()->Map(mHackerDeviceDM->right_staging, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapping);
			memcpy(mapping.pData, &right, sizeof(stereoParams));
			mHackerDeviceDM->GetPassThroughOrigContext1()->Unmap(mHackerDeviceDM->right_staging, 0);
			mHackerDeviceDM->GetPassThroughOrigContext1()->CopyResource(mHackerDeviceDM->right, mHackerDeviceDM->right_staging);

			mHackerDeviceDM->GetPassThroughOrigContext1()->Map(mHackerDeviceDM->mono_right_staging, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapping);
			memcpy(mapping.pData, &right_mono, sizeof(stereoParams));
			mHackerDeviceDM->GetPassThroughOrigContext1()->Unmap(mHackerDeviceDM->mono_right_staging, 0);
			mHackerDeviceDM->GetPassThroughOrigContext1()->CopyResource(mHackerDeviceDM->mono_right, mHackerDeviceDM->mono_right_staging);*/
		}

}
void HackerSwapChain::UpdateStereoParams()
{
		if (G->ENABLE_TUNE)
		{
			//device->mParamTextureManager.mSeparationModifier = gTuneValue;
			mHackerDevice->mParamTextureManager.mTuneVariable1 = G->gTuneValue[0];
			mHackerDevice->mParamTextureManager.mTuneVariable2 = G->gTuneValue[1];
			mHackerDevice->mParamTextureManager.mTuneVariable3 = G->gTuneValue[2];
			mHackerDevice->mParamTextureManager.mTuneVariable4 = G->gTuneValue[3];
			int counter = 0;
			if (counter-- < 0)
			{
				counter = 30;
				mHackerDevice->mParamTextureManager.mForceUpdate = true;
			}
		}

		// Update stereo parameter texture. It's possible to arrive here with no texture available though,
		// so we need to check first.
		if (mHackerDevice->mStereoTexture)
		{
			LogDebug("  updating stereo parameter texture.\n");
			mHackerDevice->mParamTextureManager.UpdateStereoTexture(mHackerDevice, mHackerContext, mHackerDevice->mStereoTexture, false);
		}
		else
		{
			LogDebug("  stereo parameter texture missing.\n");
		}
}
template<class HackerDevice, class HackerContext, class SwapChain>
void HackerSwapChain::RunFrameActions(bool draw_overlay)
{
	LogDebug("Running frame actions.  Device: %p\n", mHackerDevice);

	// Regardless of log settings, since this runs every frame, let's flush the log
	// so that the most lost will be one frame worth.  Tradeoff of performance to accuracy
	if (LogFile) fflush(LogFile);

	// Run the command list here, before drawing the overlay so that a
	// custom shader on the present call won't remove the overlay. Also,
	// run this before most frame actions so that this can be considered as
	// a pre-present command list. We have a separate post-present command
	// list after the present call in case we need to restore state or
	// affect something at the start of the frame.
	get_tls()->upscaling_hooks_armed = true;
	RunCommandList(reinterpret_cast<HackerDevice*>(mHackerDevice), reinterpret_cast<HackerContext*>(mHackerContext), &G->present_command_list, NULL, false);
	get_tls()->upscaling_hooks_armed = false;

	if (G->analyse_frame) {
		// We don't allow hold to be changed mid-frame due to potential
		// for filename conflicts, so use def_analyse_options:
		if (G->def_analyse_options & FrameAnalysisOptions::HOLD) {
			// If using analyse_options=hold we don't stop the
			// analysis at the frame boundary (it will be stopped
			// at the key up event instead), but we do increment
			// the frame count and reset the draw count:
			G->analyse_frame_no++;
		} else {
			G->analyse_frame = false;
			if (G->DumpUsage)
				DumpUsage(G->ANALYSIS_PATH);
			LogOverlay(LOG_INFO, "Frame analysis saved to %S\n", G->ANALYSIS_PATH);
		}
	}

	// NOTE: Now that key overrides can check an ini param, the ordering of
	// this and the present_command_list is significant. We might set an
	// ini param during a frame for scene detection, which is checked on
	// override activation, then cleared from the command list run on
	// present. If we ever needed to run the command list before this
	// point, we should consider making an explicit "pre" command list for
	// that purpose rather than breaking the existing behaviour.
	bool newEvent = DispatchInputEvents(reinterpret_cast<HackerDevice*>(mHackerDevice));

	CurrentTransition.UpdatePresets(reinterpret_cast<HackerDevice*>(mHackerDevice));
	CurrentTransition.UpdateTransitions(reinterpret_cast<HackerDevice*>(mHackerDevice));

	// The config file is not safe to reload from within the input handler
	// since it needs to change the key bindings, so it sets this flag
	// instead and we handle it now.
	if (G->gReloadConfigPending)
		ReloadConfig(reinterpret_cast<HackerDevice*>(mHackerDevice));

	// Draw the on-screen overlay text with hunting and informational
	// messages, before final Present. We now do this after the shader and
	// config reloads, so if they have any notices we will see them this
	// frame (just in case we crash next frame or something).
	if (draw_overlay)
	{
		if (mOverlay && !G->suppress_overlay)
			mOverlay->DrawOverlay();
		G->suppress_overlay = false;
	}

	reinterpret_cast<SwapChain*>(this)->FrameActions();

	//if (G->gForceStereo == 2)
		//mHackerContextDM->GetActualPassThroughOrigContext1()->GSSetShader(pBoundGeometryShader, nullptr, 0);

	// This must happen on the same side of the config and shader reloads
	// to ensure the config reload can't clear messages from the shader
	// reload. It doesn't really matter which side we do it on at the
	// moment, but let's do it last, because logically it makes sense to be
	// incremented when we call the original present call:
	G->frame_no++;

	if (!get_save_config_pool())
		create_save_config_pool();

	// When not hunting most keybindings won't have been registered, but
	// still skip the below logic that only applies while hunting.
	if (G->hunting != HUNTING_MODE_ENABLED)
		return;

	// Update the huntTime whenever we get fresh user input.
	if (newEvent)
		G->huntTime = time(NULL);

	// Clear buffers after some user idle time.  This allows the buffers to be
	// stable during a hunt, and cleared after one minute of idle time.  The idea
	// is to make the arrays of shaders stable so that hunting up and down the arrays
	// is consistent, while the user is engaged.  After 1 minute, they are likely onto
	// some other spot, and we should start with a fresh set, to keep the arrays and
	// active shader list small for easier hunting.  Until the first keypress, the arrays
	// are cleared at each thread wake, just like before. 
	// The arrays will be continually filled by the SetShader sections, but should 
	// rapidly converge upon all active shaders.

	if (difftime(time(NULL), G->huntTime) > 60) {
		EnterCriticalSectionPretty(&G->mCriticalSection);
		TimeoutHuntingBuffers();
		LeaveCriticalSection(&G->mCriticalSection);
	}
}

void HackerSwapChainDirectMode::NearestW()
{
	ID3D11ShaderResourceView *save_tex = nullptr;
	ID3D11Buffer* savedBuffers[3];

	mHackerContextDM->GetActualPassThroughOrigContext1()->PSGetConstantBuffers(11, 3, savedBuffers);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSGetShaderResources(110, 1, &save_tex);
	
	depth_info_params params;
	mHackerDeviceDM->_depthFunc = mHackerDeviceDM->depth_buffer->depth_func();
	params.depth_buffer_func = mHackerDeviceDM->_depthFunc;

	D3D11_MAPPED_SUBRESOURCE mapping;
	mHackerContextDM->GetActualPassThroughOrigContext1()->Map(mHackerDeviceDM->depth_info_params_buf, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapping);
	memcpy(mapping.pData, &params, sizeof(depth_info_params));
	mHackerContextDM->GetActualPassThroughOrigContext1()->Unmap(mHackerDeviceDM->depth_info_params_buf, 0);

	mHackerContextDM->GetActualPassThroughOrigContext1()->VSSetShader(mHackerDeviceDM->mFullscreenQuadVS, nullptr, 0);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShader(mHackerDeviceDM->mAutoConvergenceDownscale, nullptr, 0);

	ID3D11ShaderResourceView *depth_buffer_srv = nullptr;
	mHackerDeviceDM->depth_buffer->GetDepthBufferSRV(&depth_buffer_srv, &HackerContextDirectMode::ResolveTex2DIgnoreState);

	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &depth_buffer_srv);
	mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->auto_convergence_downscale128_rtv, nullptr);
	D3D11_VIEWPORT vp;
	vp.Height = 128;
	vp.Width = 256;
	vp.TopLeftX = 0;
	vp.TopLeftY = 0;
	vp.MaxDepth = 1.0;
	vp.MinDepth = 0.0;
	mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
	mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

	ID3D11Buffer* cbs[1] = { mHackerDeviceDM->depth_info_params_buf };
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetConstantBuffers(13, 1, cbs);

	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShader(mHackerDeviceDM->mAutoConvergenceDownscaleHalfMax, nullptr, 0);
	mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->auto_convergence_downscale64_rtv, nullptr);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale128_srv);
	vp.Height = 64;
	vp.Width = 128;
	mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
	mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

	mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->auto_convergence_downscale32_rtv, nullptr);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale64_srv);
	vp.Height = 32;
	vp.Width = 64;
	mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
	mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

	mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->auto_convergence_downscale16_rtv, nullptr);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale32_srv);
	vp.Height = 16;
	vp.Width = 32;
	mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
	mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

	mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->auto_convergence_downscale8_rtv, nullptr);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale16_srv);
	vp.Height = 8;
	vp.Width = 16;
	mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
	mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

	mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->auto_convergence_downscale4_rtv, nullptr);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale8_srv);
	vp.Height = 4;
	vp.Width = 8;
	mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
	mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

	mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->auto_convergence_downscale2_rtv, nullptr);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale4_srv);
	vp.Height = 2;
	vp.Width = 4;
	mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
	mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

	mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->auto_convergence_downscale1_rtv, nullptr);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale2_srv);
	vp.Height = 1;
	vp.Width = 2;
	mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
	mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

	vp.Height = 1;
	vp.Width = 1;
	mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
	ID3D11RenderTargetView* rtvs[1] = { mHackerDeviceDM->auto_convergence_rtv };
	ID3D11UnorderedAccessView* uavs[1] = { mHackerDeviceDM->auto_convergence_uav_gpu_uav };
	mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargetsAndUnorderedAccessViews(1, rtvs, nullptr, 2, 1, uavs, nullptr);
	//if (G->dm_auto_hud_depth) {
	//	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShader(mHackerDeviceDM->mNearestWAutoHudPS, nullptr, 0);
	//}
	//else {
		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShader(mHackerDeviceDM->mNearestWPS, nullptr, 0);
		//mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargetsAndUnorderedAccessViews(1, rtvs, nullptr, 1, 1, &mHackerDeviceDM->auto_convergence_uav_result, nullptr);
	//}

	//mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, rtvs, nullptr);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale1_srv);

	ID3D11Buffer* matrix_copied_buffers[2] = { mHackerDeviceDM->matrix_copied_buffer_info, mHackerDeviceDM->matrix_copied_buffer };
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetConstantBuffers(11, 2, matrix_copied_buffers);

	//ID3D11Buffer* matrix_copied_buffer_info[1] = { mHackerDeviceDM->matrix_copied_buffer_info };
	//mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetConstantBuffers(11, 1, matrix_copied_buffer_info);

	//ID3D11BlendState *pSavedBS;
	//float savedBlendFactor[4];
	//UINT savedSampleMask;
	//mHackerContextDM->GetActualPassThroughOrigContext1()->OMGetBlendState(&pSavedBS, savedBlendFactor, &savedSampleMask);
	//mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetBlendState(nullptr, nullptr, 0xffffffff);

	mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

	/*if (mHackerDeviceDM->copied_matrix_result_vs)
	{
		auto_conv_result result;
		D3D11_MAPPED_SUBRESOURCE mapped;
		HRESULT hr = mHackerContextDM->GetActualPassThroughOrigContext1()->Map(mHackerDeviceDM->auto_convergence_uav_result_staging_buf, 0, D3D11_MAP::D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &mapped);
		if (!FAILED(hr))
		{
			memcpy(&result, mapped.pData, sizeof(auto_conv_result));
			mHackerContextDM->GetActualPassThroughOrigContext1()->Unmap(mHackerDeviceDM->auto_convergence_uav_result_staging_buf, 0);
			if (result.matrix_fail)
				mHackerDeviceDM->copied_matrix_result_vs->mCopyMatrixPermitted = false;
			mHackerContextDM->GetActualPassThroughOrigContext1()->CopyResource(mHackerDeviceDM->auto_convergence_uav_result_staging_buf, mHackerDeviceDM->auto_convergence_uav_result_buf);
			mHackerDeviceDM->copied_matrix_result_vs = mHackerDeviceDM->copied_matrix_vs;
		}
	}
	else if (mHackerDeviceDM->copied_matrix_vs)
	{
		mHackerContextDM->GetActualPassThroughOrigContext1()->CopyResource(mHackerDeviceDM->auto_convergence_uav_result_staging_buf, mHackerDeviceDM->auto_convergence_uav_result_buf);
		mHackerDeviceDM->copied_matrix_result_vs = mHackerDeviceDM->copied_matrix_vs;
	}*/

	mHackerContextDM->GetActualPassThroughOrigContext1()->CopyResource(mHackerDeviceDM->auto_convergence_staging_buf, mHackerDeviceDM->auto_convergence_buf);

	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &save_tex);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetConstantBuffers(11, 3, savedBuffers);

	if (savedBuffers[0])
		savedBuffers[0]->Release();

	if (savedBuffers[1])
		savedBuffers[1]->Release();

	if (savedBuffers[2])
		savedBuffers[2]->Release();
	if (save_tex)
		save_tex->Release();
}

void HackerSwapChainDirectMode::Autoconvergence()
{
	if ((G->dm_auto_convergence > 0 || G->dm_nearest_w) && mHackerDeviceDM->afrSpecific)
	{
		if (G->dm_auto_convergence_uav_buffer_updates)
		{
			mUAVUpdateThisFrame = false;
			if (G->dm_auto_convergence > 0)
			{
				mPrevConvDirty = false;
				D3D11_MAPPED_SUBRESOURCE mapping;
				LogDebug("  Auto Convergence ...\n");
				HRESULT hr = mHackerContextDM->GetActualPassThroughOrigContext1()->Map(mHackerDeviceDM->auto_convergence_uav_staging_buf, 0, D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &mapping);
				if (FAILED(hr)) {
					if (hr == DXGI_ERROR_WAS_STILL_DRAWING) {
						LogDebug("  Auto Convergence Transfer in progress...\n");
						mUAVWasStillDrawingCount++;
						if (mUAVWasStillDrawingCount == 1 && G->dm_prev_convergence != G->dm_actual_convergence)
							mPrevConvDirty = true;
					}
					else
						LogDebug("  Auto Convergence Mapping Unknown error : 0x%x\n", hr);
					if (mHackerDeviceDM->depth_buffer != nullptr && mHackerDeviceDM->matrix_copied_buffer != nullptr && (!mHackerDeviceDM->preserve_depth_buffers || mHackerDeviceDM->depth_buffer->depth_buffer_preserved_this_frame || mHackerDeviceDM->clear_index == 0))
						AutoconvergenceUAV();
				}
				else
				{
					stereoParams params = ((stereoParams*)mapping.pData)[0];
					G->dm_actual_convergence = params.convergence;
					mHackerDeviceDM->nearest_w = params.nearest_w;
					mHackerDeviceDM->hud_offset = params.hud_offset;
					mHackerContextDM->GetActualPassThroughOrigContext1()->Unmap(mHackerDeviceDM->auto_convergence_uav_staging_buf, 0);
					if (mHackerDeviceDM->depth_buffer != nullptr && mHackerDeviceDM->matrix_copied_buffer != nullptr && (!mHackerDeviceDM->preserve_depth_buffers || mHackerDeviceDM->depth_buffer->depth_buffer_preserved_this_frame || mHackerDeviceDM->clear_index == 0))
					{
						AutoconvergenceUAV();
						D3D11_BOX src;
						src.left = (sizeof(stereoParams) * 3);
						src.right = (sizeof(stereoParams) * 4);
						src.top = 0;
						src.bottom = 1;
						src.front = 0;
						src.back = 1;
						mHackerContextDM->GetActualPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->auto_convergence_uav_staging_buf, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);
					}
				}
			}
			else {
				D3D11_MAPPED_SUBRESOURCE mapping;
				LogDebug("  Nearest W ...\n");
				HRESULT hr = mHackerContextDM->GetActualPassThroughOrigContext1()->Map(mHackerDeviceDM->auto_convergence_uav_staging_buf, 0, D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &mapping);
				if (FAILED(hr)) {
					if (hr == DXGI_ERROR_WAS_STILL_DRAWING)
						LogDebug("  Nearest W Transfer in progress...\n");
					else
						LogDebug("  Nearest W Mapping Unknown error : 0x%x\n", hr);
					if (mHackerDeviceDM->depth_buffer != nullptr && mHackerDeviceDM->matrix_copied_buffer != nullptr && (!mHackerDeviceDM->preserve_depth_buffers || mHackerDeviceDM->depth_buffer->depth_buffer_preserved_this_frame || mHackerDeviceDM->clear_index == 0))
						NearestWUAV();
				}
				else
				{
					stereoParams params = ((stereoParams*)mapping.pData)[0];
					mHackerDeviceDM->nearest_w = params.nearest_w;
					mHackerDeviceDM->hud_offset = params.hud_offset;
					mHackerContextDM->GetActualPassThroughOrigContext1()->Unmap(mHackerDeviceDM->auto_convergence_uav_staging_buf, 0);
					if (mHackerDeviceDM->depth_buffer != nullptr && mHackerDeviceDM->matrix_copied_buffer != nullptr && (!mHackerDeviceDM->preserve_depth_buffers || mHackerDeviceDM->depth_buffer->depth_buffer_preserved_this_frame || mHackerDeviceDM->clear_index == 0))
					{
						NearestWUAV();
						D3D11_BOX src;
						src.left = (sizeof(stereoParams) * 3);
						src.right = (sizeof(stereoParams) * 4);
						src.top = 0;
						src.bottom = 1;
						src.front = 0;
						src.back = 1;
						mHackerContextDM->GetActualPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->auto_convergence_uav_staging_buf, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);
					}
				}
			}
		}
		else {
			D3D11_MAPPED_SUBRESOURCE mapping;
			LogDebug("  Nearest W ...\n");
			if (mHackerDeviceDM->depth_buffer != nullptr && mHackerDeviceDM->matrix_copied_buffer != nullptr && (!mHackerDeviceDM->preserve_depth_buffers || mHackerDeviceDM->depth_buffer->depth_buffer_preserved_this_frame || mHackerDeviceDM->clear_index == 0))
			{
				if (mHackerDeviceDM->staging)
				{
					HRESULT hr = mHackerContextDM->GetActualPassThroughOrigContext1()->Map(mHackerDeviceDM->auto_convergence_staging_buf, 0, D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &mapping);
					if (FAILED(hr)) {
						if (hr == DXGI_ERROR_WAS_STILL_DRAWING)
							LogDebug("  Nearest W Transfer in progress...\n");
						else
							LogDebug("  Nearest W Mapping Unknown error : 0x%x\n", hr);

						float time = ((float)(GetTickCount() - G->ticks_at_launch) / 1000.0f);
						if (G->dm_auto_convergence)
							G->dm_actual_convergence = auto_convergence(mHackerDeviceDM, mHackerDeviceDM->new_convergence, mHackerDeviceDM->new_convergence - G->dm_actual_convergence, mHackerDeviceDM->scale, time);
						if (G->dm_hud_detection)
							mHackerDeviceDM->hud_offset = auto_hud_depth(mHackerDeviceDM, time);
						mHackerDeviceDM->prev_time = time;
						//mHackerDeviceDM->skip_next_copied_matrix_vs_hash = 0;
					}
					else
					{
						float nearest_w = ((float*)mapping.pData)[0];
						float matrix_fail = ((float*)mapping.pData)[1];
						float z = ((float*)mapping.pData)[2];
						float near_dist = ((float*)mapping.pData)[3];
						mHackerContextDM->GetActualPassThroughOrigContext1()->Unmap(mHackerDeviceDM->auto_convergence_staging_buf, 0);
						if (!matrix_fail && !isnan(near_dist))
							mHackerDeviceDM->scale = nearest_w_scale(mHackerDeviceDM, nearest_w, z, near_dist);
						float time = ((float)(GetTickCount() - G->ticks_at_launch) / 1000.0f);
						if (G->dm_auto_convergence)
						{
							G->dm_actual_convergence = auto_convergence(mHackerDeviceDM, nearest_w, mHackerDeviceDM->scale, time);
							LogDebug("  Autoconvergence, nearest_w - %f, scale - %f, conv - %f, judder - %i \n", nearest_w, mHackerDeviceDM->scale, G->dm_actual_convergence, mHackerDeviceDM->judder);
						}
						else
							mHackerDeviceDM->nearest_w = nearest_w;
						if (G->dm_hud_detection)
							mHackerDeviceDM->hud_offset = auto_hud_depth(mHackerDeviceDM, time);

						if (mHackerDeviceDM->copied_matrix_result_vs_hash > 0) {
							if (matrix_fail) {
								LogInfo("mCopyMatrixPermitted = false, hash =  %016I64x\n", mHackerDeviceDM->copied_matrix_result_vs_hash);
								//mHackerDeviceDM->copied_matrix_result_vs->mCopyMatrixPermitted = false;
								mHackerDeviceDM->skip_next_copied_matrix_vs_hashes.emplace(mHackerDeviceDM->copied_matrix_result_vs_hash);
								//mHackerContextDM->GetActualPassThroughOrigContext1()->CopyResource(mHackerDeviceDM->matrix_copied_buffer, mHackerDeviceDM->last_working_matrix_copied_buffer);
							}
							else {
								//mHackerContextDM->GetActualPassThroughOrigContext1()->CopyResource(mHackerDeviceDM->last_working_matrix_copied_buffer, mHackerDeviceDM->matrix_copied_buffer);
								//mHackerDeviceDM->skip_next_copied_matrix_vs_hash = 0;
								mHackerDeviceDM->skip_next_copied_matrix_vs_hashes.clear();
							}
						}//else
							//mHackerDeviceDM->skip_next_copied_matrix_vs_hash = 0;
						mHackerDeviceDM->prev_time = time;

						NearestW();
						if (mHackerDeviceDM->copied_matrix_vs_hash)
							mHackerDeviceDM->copied_matrix_result_vs_hash = mHackerDeviceDM->copied_matrix_vs_hash;
					}
				}
				else
				{
					mHackerDeviceDM->staging = true;
					NearestW();
					/*if (mHackerDeviceDM->copied_matrix_vs)
						mHackerDeviceDM->copied_matrix_result_vs = mHackerDeviceDM->copied_matrix_vs;*/
					if (mHackerDeviceDM->copied_matrix_vs_hash)
						mHackerDeviceDM->copied_matrix_result_vs_hash = mHackerDeviceDM->copied_matrix_vs_hash;
					//mHackerDeviceDM->skip_next_copied_matrix_vs_hash = 0;
				}
			}
			else if (mHackerDeviceDM->staging)
			{

				float time = ((float)(GetTickCount() - G->ticks_at_launch) / 1000.0f);
				if (G->dm_auto_convergence)
					G->dm_actual_convergence = auto_convergence(mHackerDeviceDM, mHackerDeviceDM->new_convergence, mHackerDeviceDM->new_convergence - G->dm_actual_convergence, mHackerDeviceDM->scale, time);
				if (G->dm_hud_detection)
					mHackerDeviceDM->hud_offset = auto_hud_depth(mHackerDeviceDM, time);
				mHackerDeviceDM->prev_time = time;
				//mHackerDeviceDM->skip_next_copied_matrix_vs_hash = 0;
			}
		}
	}
}

void HackerSwapChainDirectMode::UpdateStereoParamsShader()
{
	if (mUAVUpdateThisFrame)
		return;
	if (G->dm_auto_convergence > 0)
	{
		if (((mHackerDeviceDM->mDMMappedSeparation != G->dm_actual_separation) && G->dm_stereo_enabled) || (G->dm_stereo_enabled != mHackerDeviceDM->mDMMappedStereoEnabled) || (mHackerDeviceDM->mDMMappedPrevSeparation != G->dm_prev_final_separation) || mPrevConvDirty)
		{
			if (mHackerDeviceDM->lastUpdatedBuf == mHackerDeviceDM->buffers_staging)
				mHackerDeviceDM->GetPassThroughOrigContext1()->CopyResource(mHackerDeviceDM->auto_convergence_uav_buf, mHackerDeviceDM->buffers_staging);
			update_stereo_data stereo_data = {};
			stereo_data.final_separation = G->dm_stereo_enabled ? G->dm_eye_separation * G->dm_actual_separation * 0.01f : 0.0f;;
			stereo_data.raw_separation = G->dm_stereo_enabled ? G->dm_actual_separation * 0.01f : 0.0f;
			//stereo_data.auto_hud_offset_min = G->dm_auto_hud_offset_min;
			//stereo_data.auto_hud_offset_max = G->dm_auto_hud_offset_max;
			stereo_data.prev_final_separation = G->dm_stereo_enabled ? start_of_frame_final_sep : 0.0f;

			D3D11_MAPPED_SUBRESOURCE mapping;
			mHackerDeviceDM->GetPassThroughOrigContext1()->Map(mHackerDeviceDM->update_stereoparams_buf, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapping);
			memcpy(mapping.pData, &stereo_data, sizeof(update_stereo_data));
			mHackerDeviceDM->GetPassThroughOrigContext1()->Unmap(mHackerDeviceDM->update_stereoparams_buf, 0);

			ID3D11Buffer* pSavedCB = nullptr;
			ID3D11UnorderedAccessView* savedUAVs[2];
			ID3D11UnorderedAccessView* UAVs[2] = { mHackerDeviceDM->auto_convergence_uav_gpu_uav, mHackerDeviceDM->auto_convergence_uav };

			mHackerDeviceDM->GetPassThroughOrigContext1()->CSGetConstantBuffers(13, 1, &pSavedCB);
			mHackerDeviceDM->GetPassThroughOrigContext1()->CSGetUnorderedAccessViews(6, 2, savedUAVs);

			mHackerDeviceDM->GetPassThroughOrigContext1()->CSSetShader(mHackerDeviceDM->mUpdateStereoParams, nullptr, 0);
			mHackerDeviceDM->GetPassThroughOrigContext1()->CSSetConstantBuffers(13, 1, &mHackerDeviceDM->update_stereoparams_buf);
			mHackerDeviceDM->GetPassThroughOrigContext1()->CSSetUnorderedAccessViews(6, 2, UAVs, nullptr);
			mHackerDeviceDM->GetPassThroughOrigContext1()->Dispatch(1, 1, 1);

			mHackerDeviceDM->GetPassThroughOrigContext1()->CSSetConstantBuffers(13, 1, &pSavedCB);
			mHackerDeviceDM->GetPassThroughOrigContext1()->CSSetUnorderedAccessViews(6, 2, savedUAVs, (UINT*)mHackerContextDM->uav_initial_counts.data());

			if (pSavedCB)
				pSavedCB->Release();
			if (savedUAVs[0])
				savedUAVs[0]->Release();
			if (savedUAVs[1])
				savedUAVs[1]->Release();
			D3D11_BOX src;
			src.left = 0;
			src.right = sizeof(stereoParams);
			src.top = 0;
			src.bottom = 1;
			src.front = 0;
			src.back = 1;
			mHackerDeviceDM->GetPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->left, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);
			src.left = src.right;
			src.right = sizeof(stereoParams) * 2;
			mHackerDeviceDM->GetPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->right, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);
			src.left = src.right;
			src.right = sizeof(stereoParams) * 3;
			mHackerDeviceDM->GetPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->mono_left, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);
			src.left = src.right;
			src.right = sizeof(stereoParams) * 4;
			mHackerDeviceDM->GetPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->mono_right, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);
			mHackerDeviceDM->lastUpdatedBuf = mHackerDeviceDM->auto_convergence_uav_buf;
		}
	}
	else if (G->dm_nearest_w)
	{
		if (((mHackerDeviceDM->mDMMappedSeparation != G->dm_actual_separation) && G->dm_stereo_enabled) || (G->dm_stereo_enabled != mHackerDeviceDM->mDMMappedStereoEnabled) || (mHackerDeviceDM->mDMMappedPrevSeparation != G->dm_prev_final_separation) || (mHackerDeviceDM->mDMMappedConvergence != G->dm_actual_convergence) || (mHackerDeviceDM->mDMMappedPrevConvergence != G->dm_prev_convergence))
		{
			if (mHackerDeviceDM->lastUpdatedBuf == mHackerDeviceDM->buffers_staging)
				mHackerDeviceDM->GetPassThroughOrigContext1()->CopyResource(mHackerDeviceDM->auto_convergence_uav_buf, mHackerDeviceDM->buffers_staging);
			update_stereo_data_nearestw stereo_data = {};
			stereo_data.final_separation = G->dm_stereo_enabled ? G->dm_eye_separation * G->dm_actual_separation * 0.01f : 0.0f;;
			stereo_data.raw_separation = G->dm_stereo_enabled ? G->dm_actual_separation * 0.01f : 0.0f;
			//stereo_data.auto_hud_offset_min = G->dm_auto_hud_offset_min;
			//stereo_data.auto_hud_offset_max = G->dm_auto_hud_offset_max;
			stereo_data.prev_final_separation = G->dm_stereo_enabled ? start_of_frame_final_sep : 0.0f;
			stereo_data.convergence = G->dm_actual_convergence;
			stereo_data.prev_convergence = G->dm_prev_convergence;

			D3D11_MAPPED_SUBRESOURCE mapping;
			mHackerDeviceDM->GetPassThroughOrigContext1()->Map(mHackerDeviceDM->update_stereoparams_nearestw_buf, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapping);
			memcpy(mapping.pData, &stereo_data, sizeof(update_stereo_data_nearestw));
			mHackerDeviceDM->GetPassThroughOrigContext1()->Unmap(mHackerDeviceDM->update_stereoparams_nearestw_buf, 0);

			ID3D11Buffer* pSavedCB = nullptr;
			ID3D11UnorderedAccessView* savedUAVs[2];
			ID3D11UnorderedAccessView* UAVs[2] = { mHackerDeviceDM->auto_convergence_uav_gpu_uav, mHackerDeviceDM->auto_convergence_uav };

			mHackerDeviceDM->GetPassThroughOrigContext1()->CSGetConstantBuffers(13, 1, &pSavedCB);
			mHackerDeviceDM->GetPassThroughOrigContext1()->CSGetUnorderedAccessViews(6, 2, savedUAVs);

			mHackerDeviceDM->GetPassThroughOrigContext1()->CSSetShader(mHackerDeviceDM->mUpdateStereoParamsNearestW, nullptr, 0);
			mHackerDeviceDM->GetPassThroughOrigContext1()->CSSetConstantBuffers(13, 1, &mHackerDeviceDM->update_stereoparams_nearestw_buf);
			mHackerDeviceDM->GetPassThroughOrigContext1()->CSSetUnorderedAccessViews(6, 2, UAVs, nullptr);
			mHackerDeviceDM->GetPassThroughOrigContext1()->Dispatch(1, 1, 1);

			mHackerDeviceDM->GetPassThroughOrigContext1()->CSSetConstantBuffers(13, 1, &pSavedCB);
			mHackerDeviceDM->GetPassThroughOrigContext1()->CSSetUnorderedAccessViews(6, 2, savedUAVs, (UINT*)mHackerContextDM->uav_initial_counts.data());

			if (pSavedCB)
				pSavedCB->Release();
			if (savedUAVs[0])
				savedUAVs[0]->Release();
			if (savedUAVs[1])
				savedUAVs[1]->Release();
			D3D11_BOX src;
			src.left = 0;
			src.right = sizeof(stereoParams);
			src.top = 0;
			src.bottom = 1;
			src.front = 0;
			src.back = 1;
			mHackerDeviceDM->GetPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->left, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);
			src.left = src.right;
			src.right = sizeof(stereoParams) * 2;
			mHackerDeviceDM->GetPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->right, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);
			src.left = src.right;
			src.right = sizeof(stereoParams) * 3;
			mHackerDeviceDM->GetPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->mono_left, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);
			src.left = src.right;
			src.right = sizeof(stereoParams) * 4;
			mHackerDeviceDM->GetPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->mono_right, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);
			mHackerDeviceDM->lastUpdatedBuf = mHackerDeviceDM->auto_convergence_uav_buf;
		}
	}
}

void HackerSwapChainDirectMode::ProcessResolution(UINT Width, UINT Height)
{
	if (G->mResolutionInfo.from == GetResolutionFrom::SWAP_CHAIN)
	{
		G->mResolutionInfo.width = Width;
		G->mResolutionInfo.height = Height;
		LogInfo("  Got resolution from swap chain: %ix%i\n",
			G->mResolutionInfo.width, G->mResolutionInfo.height);
		mHackerDeviceDM->ProcessResources();
	}
	else if (G->mResolutionInfo.from == GetResolutionFrom::DEPTH_BUFFER_DETECTION)
	{
		G->mResolutionInfo.lastSeenSwapChainWidth = Width;
		G->mResolutionInfo.lastSeenSwapChainHeight = Height;
		EnterCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
		LogDebug("!G->mResolutionInfo.depthStencilSizes.empty() - %i \n", !G->mResolutionInfo.depthStencilSizes.empty());
		if (!mHackerDevice->depth_buffer && !G->mResolutionInfo.depthStencilSizes.empty())
		{
			bool found = false;
			//EnterCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
			for (auto iter = G->mResolutionInfo.depthStencilSizes.rbegin(); iter != G->mResolutionInfo.depthStencilSizes.rend(); ++iter) {
				if (iter->first.y / iter->first.x == (float)G->mResolutionInfo.lastSeenSwapChainWidth / (float)G->mResolutionInfo.lastSeenSwapChainHeight)
				{
					if (iter->first.x != G->mResolutionInfo.height || iter->first.y != G->mResolutionInfo.width)
					{
						G->mResolutionInfo.width = iter->first.y;
						G->mResolutionInfo.height = iter->first.x;
						LogInfo("  Got resolution from large 2d depth/stencil buffer: %ix%i\n",
							G->mResolutionInfo.width, G->mResolutionInfo.height);
						mHackerDeviceDM->ProcessResources();
					}

					found = true;
					break;
				}
				if (!found)
				{
					if (Height != G->mResolutionInfo.height || Width != G->mResolutionInfo.width)
					{
						G->mResolutionInfo.width = Width;
						G->mResolutionInfo.height = Height;
						LogInfo("  Got resolution from swap chain: %ix%i\n",
							G->mResolutionInfo.width, G->mResolutionInfo.height);
						mHackerDeviceDM->ProcessResources();
					}
				}
			}
			LeaveCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
		}
		else
			LeaveCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
	}
	else if (G->mResolutionInfo.from == GetResolutionFrom::LARGE_2D_DEPTH_STENCIL_IF_SWAP_CHAIN_NATIVE)// && (Width != G->SCREEN_WIDTH || Height != G->SCREEN_HEIGHT))
	{
		G->mResolutionInfo.lastSeenSwapChainWidth = Width;
		G->mResolutionInfo.lastSeenSwapChainHeight = Height;
		EnterCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
		LogDebug("!G->mResolutionInfo.depthStencilSizes.empty() - %i \n", !G->mResolutionInfo.depthStencilSizes.empty());
		if (G->SCREEN_WIDTH != Width || G->SCREEN_HEIGHT != Height)
		{
			if (!G->mResolutionInfo.depthStencilSizes.empty())// != -1)
			{
				LeaveCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
				if (G->mResolutionInfo.height != Height || G->mResolutionInfo.width != Width)
				{
					G->mResolutionInfo.width = Width;
					G->mResolutionInfo.height = Height;
					LogInfo("  Got resolution from swap chain: %ix%i\n",
						G->mResolutionInfo.width, G->mResolutionInfo.height);
					mHackerDeviceDM->ProcessResources();
				}
			}
			else
				LeaveCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
		}
		else if (!G->mResolutionInfo.depthStencilSizes.empty())
		{
			bool found = false;
			//EnterCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
			for (auto iter = G->mResolutionInfo.depthStencilSizes.rbegin(); iter != G->mResolutionInfo.depthStencilSizes.rend(); ++iter) {
				if (iter->first.x <= G->mResolutionInfo.lastSeenSwapChainHeight && iter->first.y <= G->mResolutionInfo.lastSeenSwapChainWidth)
				{
					if (iter->first.x != G->mResolutionInfo.height || iter->first.y != G->mResolutionInfo.width)
					{
						G->mResolutionInfo.width = iter->first.y;
						G->mResolutionInfo.height = iter->first.x;
						LogInfo("  Got resolution from large 2d depth/stencil buffer: %ix%i\n",
							G->mResolutionInfo.width, G->mResolutionInfo.height);
						mHackerDeviceDM->ProcessResources();
					}

					found = true;
					break;
				}
				if (!found)
				{
					if (Height != G->mResolutionInfo.height || Width != G->mResolutionInfo.width)
					{
						G->mResolutionInfo.width = Width;
						G->mResolutionInfo.height = Height;
						LogInfo("  Got resolution from swap chain: %ix%i\n",
							G->mResolutionInfo.width, G->mResolutionInfo.height);
						mHackerDeviceDM->ProcessResources();
					}
				}
			}
			LeaveCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
		}
		else
			LeaveCriticalSection(&G->mResolutionInfo.depthStencilSizesCS);
	}
}

void HackerSwapChainDirectMode::Delete()
{
	HackerUpscalingSwapChain::Delete();

	ReleaseFakeBackBufferResources();
	ReleaseRealBackBufferResources();
	if (mFakeSwapChain1) {
		mFakeSwapChain1->Release();
		mHackerDeviceDM->migotoResourceCount--;
	}
}

void HackerSwapChainDirectMode::HudDetectionTex()
{
	if (G->dm_hud_detection_stencil_tex)
	{
		if (mHackerDeviceDM->mCreateHudTex)
		{
			if (mHackerDeviceDM->mHudTex)
				mHackerDeviceDM->mHudTex->Release();
			if (mHackerDeviceDM->mHudSRV)
				mHackerDeviceDM->mHudSRV->Release();
			if (mHackerDeviceDM->mHudRTV)
				mHackerDeviceDM->mHudRTV->Release();
			D3D11_TEXTURE2D_DESC desc2D;
			desc2D.MipLevels = 1;
			desc2D.ArraySize = 2;
			desc2D.Format = mHackerDeviceDM->mHudMostUsedHudRTVDesc.format;
			desc2D.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
			desc2D.CPUAccessFlags = 0;
			desc2D.Usage = D3D11_USAGE_DEFAULT;
			desc2D.Height = mHackerDeviceDM->mHudMostUsedHudRTVDesc.height;
			desc2D.Width = mHackerDeviceDM->mHudMostUsedHudRTVDesc.width;
			desc2D.MiscFlags = 0;
			desc2D.SampleDesc.Count = 1;
			desc2D.SampleDesc.Quality = 0;

			/*D3D11_SUBRESOURCE_DATA data[2];
			data[0].SysMemPitch = 4 * render_targets[0]->mHackerResource->wrappedTex2D->width;
			data[0].pSysMem = new unsigned char[data[0].SysMemPitch * render_targets[0]->mHackerResource->wrappedTex2D->height];
			char* charPtr = (char*)data[0].pSysMem;
			for (int i = 0; i < data[0].SysMemPitch * render_targets[0]->mHackerResource->wrappedTex2D->height; i++)
				charPtr[i] = 0;
			data[1] = data[0];*/
			HRESULT hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateTexture2D(&desc2D, nullptr, &mHackerDeviceDM->mHudTex);
			if (FAILED(hr))
				LogDebug("failed to create mHudStencilTex - %i", hr);
			else
			{
				mHackerDeviceDM->migotoResourceCount++;
				D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
				srvDesc.Format = EnsureNotTypeless(mHackerDeviceDM->mHudMostUsedHudRTVDesc.format);
				srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
				srvDesc.Texture2DArray.ArraySize = 2;
				srvDesc.Texture2DArray.FirstArraySlice = 0;
				srvDesc.Texture2DArray.MipLevels = 1;
				srvDesc.Texture2DArray.MostDetailedMip = 0;
				mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateShaderResourceView(mHackerDeviceDM->mHudTex, &srvDesc, &mHackerDeviceDM->mHudSRV);
				if (FAILED(hr))
					LogDebug("failed to create depthTex->srv - %i", hr);
				else
				{
					mHackerDeviceDM->migotoResourceCount++;
					D3D11_RENDER_TARGET_VIEW_DESC rtvDesc;
					rtvDesc.Format = EnsureNotTypeless(mHackerDeviceDM->mHudMostUsedHudRTVDesc.format);
					rtvDesc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2DARRAY;
					rtvDesc.Texture2DArray.ArraySize = 2;
					rtvDesc.Texture2DArray.FirstArraySlice = 0;
					rtvDesc.Texture2DArray.MipSlice = 0;
					mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateRenderTargetView(mHackerDeviceDM->mHudTex, &rtvDesc, &mHackerDeviceDM->mHudRTV);
					if (FAILED(hr))
						LogDebug("failed to create mHudStencilRTV - %i", hr);
					else
						mHackerDeviceDM->migotoResourceCount++;
				}
			}
			mHackerDeviceDM->mCreateHudTex = false;
		}
		if (mHackerDeviceDM->mHudRTV) {
			FLOAT rgba[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			mHackerDeviceDM->GetPassThroughOrigContext1()->ClearRenderTargetView(mHackerDeviceDM->mHudRTV, rgba);
		}
	}
}

HRESULT HackerSwapChainDirectMode::ResizeFakeSwapChain(UINT BufferCount, UINT Width, UINT Height, DXGI_FORMAT NewFormat, UINT SwapChainFlags)
{
	//work around for Dark Souls Remastered, crashes on launch as an back buffer RTV is still bound at the first ResizeBuffers.
	//needs further investigation, but I don't see any attempt made by the game to unbind the RTV in the log.			
	//resizes fine if force_stereo == 0, but fails to resize the fake back buffer. I am wondering if its possibly something to do with the type of swapchain?
	//perhaps it errors for our fake swapchain but throws a warning and auto-unbinds in the games usual swapchain?
	//can of course set create_fake_swap_chain_if_possible to zero to avoid this entirely, as a fake swap chain isn't neccessary for this game
	UINT i;
	HackerDepthStencilView* dsv = nullptr;
	HackerRenderTargetView* rtvs[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT];
	mHackerContextDM->OMGetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, (ID3D11RenderTargetView**)rtvs, (ID3D11DepthStencilView**)&dsv);
	UINT NumRTVs = 0;
	for (i = 0; i < D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT; i++) {
		if (rtvs[i]) {
			if (rtvs[i]->mHackerResource == mHackerBackBuffers[0]) {
				rtvs[i]->Release();
				rtvs[i] = nullptr;
			}
			else
				NumRTVs = i + 1;
		}
	}
	UINT UAVStartSlot = NumRTVs;
	UINT NumUAVs = mHackerDeviceDM->UAVSlotCount - UAVStartSlot;
	std::vector<HackerUnorderedAccessView*> uavs = std::vector<HackerUnorderedAccessView*>(mHackerDevice->UAVSlotCount, nullptr);
	mHackerContextDM->OMGetRenderTargetsAndUnorderedAccessViews(0, NULL, NULL, UAVStartSlot, NumUAVs, (ID3D11UnorderedAccessView**)uavs.data());
	for (i = 0; i < NumUAVs; i++) {
		if (uavs[i]) {
			if (uavs[i]->mHackerResource == mHackerBackBuffers[0]) {
				uavs[i]->Release();
				uavs[i] = nullptr;
			}
		}
	}
	mHackerContextDM->OMSetRenderTargetsAndUnorderedAccessViews(NumRTVs, (ID3D11RenderTargetView**)rtvs, dsv,
		UAVStartSlot, NumUAVs, (ID3D11UnorderedAccessView**)uavs.data(), (UINT*)mHackerContextDM->uav_initial_counts.data());

	for (i = 0; i < NumRTVs; i++) {
		if (rtvs[i])
			rtvs[i]->Release();
	}

	if (dsv)
		dsv->Release();

	for (i = 0; i < NumUAVs; i++) {
		if (uavs[i])
			uavs[i]->Release();
	}

	ReleaseFakeBackBufferResources();

	UINT Flags = SwapChainFlags;
	Flags &= ~(DXGI_SWAP_CHAIN_FLAG_NONPREROTATED | DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH | DXGI_SWAP_CHAIN_FLAG_RESTRICTED_CONTENT | DXGI_SWAP_CHAIN_FLAG_RESTRICT_SHARED_RESOURCE_DRIVER | DXGI_SWAP_CHAIN_FLAG_DISPLAY_ONLY | DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT | DXGI_SWAP_CHAIN_FLAG_FOREGROUND_LAYER | DXGI_SWAP_CHAIN_FLAG_HW_PROTECTED | DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING | DXGI_SWAP_CHAIN_FLAG_RESTRICTED_TO_ALL_HOLOGRAPHIC_DISPLAYS);
	HRESULT hr = mFakeSwapChain1->ResizeBuffers(BufferCount == 1 ? 2 : BufferCount, Width, Height, NewFormat, Flags);
	if (FAILED(hr))
		LogDebug("Failed to resize fake swap chain - %i \n", hr);
	return hr;
}

void HackerSwapChainDirectMode::AutoconvergenceUAV()
{
	mUAVWasStillDrawingCount = 0;
	mUAVUpdateThisFrame = true;
	ID3D11ShaderResourceView* save_tex = nullptr;
	ID3D11Buffer* savedBuffers[3];
	if (G->dm_auto_conv_state_dirty)
		mHackerDeviceDM->UpdateAutoConvParams();


	mHackerContextDM->GetActualPassThroughOrigContext1()->PSGetConstantBuffers(10, 3, savedBuffers);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSGetShaderResources(110, 1, &save_tex);
	
	auto_convergence_uav_cpu params;
	mHackerDeviceDM->_depthFunc = mHackerDeviceDM->depth_buffer->depth_func();
	params.depth_buffer_func = mHackerDeviceDM->_depthFunc;
	params.raw_separation = G->dm_stereo_enabled ? G->dm_actual_separation * 0.01f : 0.0f;
	params.final_separation = G->dm_stereo_enabled ? params.raw_separation * G->dm_eye_separation : 0.0f;
	params.prev_final_separation = G->dm_stereo_enabled ? start_of_frame_final_sep : 0.0f;
	params.time = ((float)(GetTickCount() - G->ticks_at_launch) / 1000.0f);

	D3D11_MAPPED_SUBRESOURCE mapping;
	mHackerContextDM->GetActualPassThroughOrigContext1()->Map(mHackerDeviceDM->auto_convergence_uav_cpu_buf, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapping);
	memcpy(mapping.pData, &params, sizeof(auto_convergence_uav_cpu));
	mHackerContextDM->GetActualPassThroughOrigContext1()->Unmap(mHackerDeviceDM->auto_convergence_uav_cpu_buf, 0);

	mHackerContextDM->GetActualPassThroughOrigContext1()->VSSetShader(mHackerDeviceDM->mFullscreenQuadVS, nullptr, 0);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShader(mHackerDeviceDM->mAutoConvergenceDownscale, nullptr, 0);

	ID3D11ShaderResourceView* depth_buffer_srv = nullptr;
	mHackerDeviceDM->depth_buffer->GetDepthBufferSRV(&depth_buffer_srv, &HackerContextDirectMode::ResolveTex2DIgnoreState);

	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &depth_buffer_srv);
	if (G->dm_auto_convergence_compute)
		mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->auto_convergence_cs_rtv, nullptr);
	else
		mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->auto_convergence_downscale128_rtv, nullptr);
	D3D11_VIEWPORT vp;
	vp.Height = 128;
	vp.Width = 256;
	vp.TopLeftX = 0;
	vp.TopLeftY = 0;
	vp.MaxDepth = 1.0;
	vp.MinDepth = 0.0;
	mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
	mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

	ID3D11Buffer* cbs[3] = { mHackerDeviceDM->auto_convergence_uav_cpu_buf,  mHackerDeviceDM->matrix_copied_buffer_info, mHackerDeviceDM->matrix_copied_buffer };
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetConstantBuffers(10, 3, cbs);
	
	if (G->dm_auto_convergence_compute)
	{
		ID3D11UnorderedAccessView* uavs[3] = { mHackerDeviceDM->auto_convergence_uav_result, mHackerDeviceDM->auto_convergence_uav_gpu_uav, mHackerDeviceDM->auto_convergence_uav };
		mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargetsAndUnorderedAccessViews(0, nullptr, nullptr, 1, 3, uavs, nullptr);
		//mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale128_srv);
		mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetUnorderedAccessViews(7, 1, &mHackerDeviceDM->auto_convergence_cs_uav, nullptr);
		D3D11_BOX src;
		src.left = 0;
		src.right = 8;
		src.top = 0;
		src.bottom = 4;
		src.front = 0;
		src.back = 1;
		if (mHackerDeviceDM->_depthFunc == D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER || mHackerDeviceDM->_depthFunc == D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER_EQUAL) {

			mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetShader(mHackerDeviceDM->mAutoConvergenceUAVMaxCS_32_16, nullptr, 0);
			mHackerContextDM->GetActualPassThroughOrigContext1()->Dispatch(4, 4, 1);
			mHackerContextDM->GetActualPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->auto_convergence_cs_4_2, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_downscale128_cs, 0, &src);
			mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetUnorderedAccessViews(7, 1, &mHackerDeviceDM->auto_convergence_cs_4_2_uav, nullptr);
			mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetShader(mHackerDeviceDM->mAutoConvergenceUAVMaxCS_4_2, nullptr, 0);
			mHackerContextDM->GetActualPassThroughOrigContext1()->Dispatch(1, 1, 1);
		}
		else {
			mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetShader(mHackerDeviceDM->mAutoConvergenceUAVMinCS_32_16, nullptr, 0);
			mHackerContextDM->GetActualPassThroughOrigContext1()->Dispatch(4, 4, 1);
			mHackerContextDM->GetActualPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->auto_convergence_cs_4_2, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_downscale128_cs, 0, &src);
			mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetUnorderedAccessViews(7, 1, &mHackerDeviceDM->auto_convergence_cs_4_2_uav, nullptr);
			mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetShader(mHackerDeviceDM->mAutoConvergenceUAVMinCS_4_2, nullptr, 0);
			mHackerContextDM->GetActualPassThroughOrigContext1()->Dispatch(1, 1, 1);
		}
	//	else
		//	mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetShader(mHackerDeviceDM->mAutoConvergenceUAVMinCS, nullptr, 0);
		

	ID3D11UnorderedAccessView* pUAV = nullptr;
	mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetUnorderedAccessViews(7, 1, &pUAV, nullptr);

		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_cs_srv);
	}	
	else {
		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShader(mHackerDeviceDM->mAutoConvergenceDownscaleHalfMaxUAV, nullptr, 0);
		mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->auto_convergence_downscale64_rtv, nullptr);
		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale128_srv);
		vp.Height = 64;
		vp.Width = 128;
		mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
		mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

		mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->auto_convergence_downscale32_rtv, nullptr);
		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale64_srv);
		vp.Height = 32;
		vp.Width = 64;
		mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
		mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

		mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->auto_convergence_downscale16_rtv, nullptr);
		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale32_srv);
		vp.Height = 16;
		vp.Width = 32;
		mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
		mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

		mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->auto_convergence_downscale8_rtv, nullptr);
		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale16_srv);
		vp.Height = 8;
		vp.Width = 16;
		mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
		mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

		mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->auto_convergence_downscale4_rtv, nullptr);
		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale8_srv);
		vp.Height = 4;
		vp.Width = 8;
		mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
		mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

		mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->auto_convergence_downscale2_rtv, nullptr);
		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale4_srv);
		vp.Height = 2;
		vp.Width = 4;
		mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
		mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

		mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->auto_convergence_downscale1_rtv, nullptr);
		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale2_srv);
		vp.Height = 1;
		vp.Width = 2;
		mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
		mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

		ID3D11UnorderedAccessView* uavs[3] = { mHackerDeviceDM->auto_convergence_uav_result, mHackerDeviceDM->auto_convergence_uav_gpu_uav, mHackerDeviceDM->auto_convergence_uav };
		mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargetsAndUnorderedAccessViews(0, nullptr, nullptr, 1, 3, uavs, nullptr);
		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale1_srv);
		
	}

	vp.Height = 1;
	vp.Width = 1;
	mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
	if (G->dm_auto_hud_depth)
		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShader(mHackerDeviceDM->mAutoConvergenceAutoHudUAV, nullptr, 0);
	else
		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShader(mHackerDeviceDM->mAutoConvergenceUAV, nullptr, 0);

	mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

	/*if (mHackerDeviceDM->copied_matrix_result_vs)
	{
		auto_conv_result result;
		D3D11_MAPPED_SUBRESOURCE mapped;
		HRESULT hr = mHackerContextDM->GetActualPassThroughOrigContext1()->Map(mHackerDeviceDM->auto_convergence_uav_result_staging_buf, 0, D3D11_MAP::D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &mapped);
		if (!FAILED(hr))
		{
			memcpy(&result, mapped.pData, sizeof(auto_conv_result));
			mHackerContextDM->GetActualPassThroughOrigContext1()->Unmap(mHackerDeviceDM->auto_convergence_uav_result_staging_buf, 0);
			if (result.matrix_fail) {
				LogInfo("mCopyMatrixPermitted = false, hash =  %016I64x\n", mHackerDeviceDM->copied_matrix_result_vs->mHash);
				mHackerDeviceDM->copied_matrix_result_vs->mCopyMatrixPermitted = false;
				mHackerContextDM->GetActualPassThroughOrigContext1()->CopyResource(mHackerDeviceDM->matrix_copied_buffer, mHackerDeviceDM->last_working_matrix_copied_buffer);
			}
			else
				mHackerContextDM->GetActualPassThroughOrigContext1()->CopyResource(mHackerDeviceDM->last_working_matrix_copied_buffer, mHackerDeviceDM->matrix_copied_buffer);
			mHackerContextDM->GetActualPassThroughOrigContext1()->CopyResource(mHackerDeviceDM->auto_convergence_uav_result_staging_buf, mHackerDeviceDM->auto_convergence_uav_result_buf);
			mHackerDeviceDM->copied_matrix_result_vs = mHackerDeviceDM->copied_matrix_vs;
		}
	}
	else if (mHackerDeviceDM->copied_matrix_vs)
	{
		mHackerContextDM->GetActualPassThroughOrigContext1()->CopyResource(mHackerDeviceDM->auto_convergence_uav_result_staging_buf, mHackerDeviceDM->auto_convergence_uav_result_buf);
		mHackerDeviceDM->copied_matrix_result_vs = mHackerDeviceDM->copied_matrix_vs;
	}*/
	if (mHackerDeviceDM->copied_matrix_result_vs_hash > 0)
	{
		auto_conv_result result;
		D3D11_MAPPED_SUBRESOURCE mapped;
		HRESULT hr = mHackerContextDM->GetActualPassThroughOrigContext1()->Map(mHackerDeviceDM->auto_convergence_uav_result_staging_buf, 0, D3D11_MAP::D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &mapped);
		if (!FAILED(hr))
		{
			memcpy(&result, mapped.pData, sizeof(auto_conv_result));
			mHackerContextDM->GetActualPassThroughOrigContext1()->Unmap(mHackerDeviceDM->auto_convergence_uav_result_staging_buf, 0);
			if (result.matrix_fail) {
				LogInfo("mCopyMatrixPermitted = false, hash =  %016I64x\n", mHackerDeviceDM->copied_matrix_result_vs_hash);
				//mHackerDeviceDM->copied_matrix_result_vs->mCopyMatrixPermitted = false;
				mHackerDeviceDM->skip_next_copied_matrix_vs_hashes.emplace(mHackerDeviceDM->copied_matrix_result_vs_hash);
				//mHackerContextDM->GetActualPassThroughOrigContext1()->CopyResource(mHackerDeviceDM->matrix_copied_buffer, mHackerDeviceDM->last_working_matrix_copied_buffer);
			}
			else {
				//mHackerContextDM->GetActualPassThroughOrigContext1()->CopyResource(mHackerDeviceDM->last_working_matrix_copied_buffer, mHackerDeviceDM->matrix_copied_buffer);
				//mHackerDeviceDM->skip_next_copied_matrix_vs_hash = 0;
				mHackerDeviceDM->skip_next_copied_matrix_vs_hashes.clear();
			}
			mHackerContextDM->GetActualPassThroughOrigContext1()->CopyResource(mHackerDeviceDM->auto_convergence_uav_result_staging_buf, mHackerDeviceDM->auto_convergence_uav_result_buf);
			mHackerDeviceDM->copied_matrix_result_vs_hash = mHackerDeviceDM->copied_matrix_vs_hash;
		}//else
			//mHackerDeviceDM->skip_next_copied_matrix_vs_hash = 0;
	}
	else if (mHackerDeviceDM->copied_matrix_vs_hash > 0)
	{
		mHackerContextDM->GetActualPassThroughOrigContext1()->CopyResource(mHackerDeviceDM->auto_convergence_uav_result_staging_buf, mHackerDeviceDM->auto_convergence_uav_result_buf);
		mHackerDeviceDM->copied_matrix_result_vs_hash = mHackerDeviceDM->copied_matrix_vs_hash;
		//mHackerDeviceDM->skip_next_copied_matrix_vs_hash = 0;
	}
	D3D11_BOX src;
	src.left = 0;
	src.right = sizeof(stereoParams);
	src.top = 0;
	src.bottom = 1;
	src.front = 0;
	src.back = 1;
	mHackerContextDM->GetActualPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->left, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);
	src.left = src.right;
	src.right = sizeof(stereoParams) * 2;
	mHackerContextDM->GetActualPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->right, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);
	src.left = src.right;
	src.right = sizeof(stereoParams) * 3;
	mHackerContextDM->GetActualPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->mono_left, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);
	src.left = src.right;
	src.right = sizeof(stereoParams) * 4;
	mHackerContextDM->GetActualPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->mono_right, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);
	//mHackerContextDM->GetActualPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->auto_convergence_uav_staging_buf, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);

	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &save_tex);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetConstantBuffers(10, 3, savedBuffers);
	if (savedBuffers[0])
		savedBuffers[0]->Release();

	if (savedBuffers[1])
		savedBuffers[1]->Release();

	if (savedBuffers[2])
		savedBuffers[2]->Release();

	if (save_tex)
		save_tex->Release();
}

void HackerSwapChainDirectMode::NearestWUAV()
{
	mUAVUpdateThisFrame = true;
	ID3D11ShaderResourceView* save_tex = nullptr;
	ID3D11ShaderResourceView* save_tex125 = nullptr;
	ID3D11Buffer* savedBuffers[3];
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSGetConstantBuffers(10, 3, savedBuffers);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSGetShaderResources(110, 1, &save_tex);
	if (G->StereoParamsReg != 125)
	{
		mHackerContextDM->GetActualPassThroughOrigContext1()->PSGetShaderResources(125, 1, &save_tex125);
		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(125, 1, &mHackerDeviceDM->leftSRV);
	}

	nearest_w_uav_cpu params;
	mHackerDeviceDM->_depthFunc = mHackerDeviceDM->depth_buffer->depth_func();
	params.depth_buffer_func = mHackerDeviceDM->_depthFunc;
	params.raw_separation = G->dm_stereo_enabled ? G->dm_actual_separation * 0.01f : 0.0f;
	params.final_separation = G->dm_stereo_enabled ? params.raw_separation * G->dm_eye_separation : 0.0f;
	params.prev_final_separation = G->dm_stereo_enabled ? start_of_frame_final_sep : 0.0f;
	params.prev_convergence = start_of_frame_conv;
	params.convergence = G->dm_actual_convergence;
	params.time = ((float)(GetTickCount() - G->ticks_at_launch) / 1000.0f);
	D3D11_MAPPED_SUBRESOURCE mapping;
	mHackerContextDM->GetActualPassThroughOrigContext1()->Map(mHackerDeviceDM->nearest_w_uav_buf, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapping);
	memcpy(mapping.pData, &params, sizeof(nearest_w_uav_cpu));
	mHackerContextDM->GetActualPassThroughOrigContext1()->Unmap(mHackerDeviceDM->nearest_w_uav_buf, 0);

	mHackerContextDM->GetActualPassThroughOrigContext1()->VSSetShader(mHackerDeviceDM->mFullscreenQuadVS, nullptr, 0);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShader(mHackerDeviceDM->mAutoConvergenceDownscale, nullptr, 0);

	ID3D11ShaderResourceView* depth_buffer_srv = nullptr;
	mHackerDeviceDM->depth_buffer->GetDepthBufferSRV(&depth_buffer_srv, &HackerContextDirectMode::ResolveTex2DIgnoreState);

	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &depth_buffer_srv);
	if (G->dm_auto_convergence_compute)
		mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->auto_convergence_cs_rtv, nullptr);
	else
		mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->auto_convergence_downscale128_rtv, nullptr);
	D3D11_VIEWPORT vp;
	vp.Height = 128;
	vp.Width = 256;
	vp.TopLeftX = 0;
	vp.TopLeftY = 0;
	vp.MaxDepth = 1.0;
	vp.MinDepth = 0.0;
	mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
	mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

	ID3D11Buffer* cbs[3] = { mHackerDeviceDM->nearest_w_uav_buf,  mHackerDeviceDM->matrix_copied_buffer_info, mHackerDeviceDM->matrix_copied_buffer };
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetConstantBuffers(10, 3, cbs);

	if (G->dm_auto_convergence_compute)
	{
		ID3D11UnorderedAccessView* uavs[3] = { mHackerDeviceDM->auto_convergence_uav_result, mHackerDeviceDM->auto_convergence_uav_gpu_uav, mHackerDeviceDM->auto_convergence_uav};
		mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargetsAndUnorderedAccessViews(0, nullptr, nullptr, 1, 3, uavs, nullptr);
		//mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale128_srv);
		mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetUnorderedAccessViews(7, 1, &mHackerDeviceDM->auto_convergence_cs_uav, nullptr);
		D3D11_BOX src;
		src.left = 0;
		src.right = 8;
		src.top = 0;
		src.bottom = 4;
		src.front = 0;
		src.back = 1;
		if (mHackerDeviceDM->_depthFunc == D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER || mHackerDeviceDM->_depthFunc == D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER_EQUAL) {

			mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetShader(mHackerDeviceDM->mAutoConvergenceUAVMaxCS_32_16, nullptr, 0);
			mHackerContextDM->GetActualPassThroughOrigContext1()->Dispatch(4, 4, 1);
			mHackerContextDM->GetActualPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->auto_convergence_cs_4_2, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_downscale128_cs, 0, &src);
			mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetUnorderedAccessViews(7, 1, &mHackerDeviceDM->auto_convergence_cs_4_2_uav, nullptr);
			mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetShader(mHackerDeviceDM->mAutoConvergenceUAVMaxCS_4_2, nullptr, 0);
			mHackerContextDM->GetActualPassThroughOrigContext1()->Dispatch(1, 1, 1);
		}
		else {
			mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetShader(mHackerDeviceDM->mAutoConvergenceUAVMinCS_32_16, nullptr, 0);
			mHackerContextDM->GetActualPassThroughOrigContext1()->Dispatch(4, 4, 1);
			mHackerContextDM->GetActualPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->auto_convergence_cs_4_2, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_downscale128_cs, 0, &src);
			mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetUnorderedAccessViews(7, 1, &mHackerDeviceDM->auto_convergence_cs_4_2_uav, nullptr);
			mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetShader(mHackerDeviceDM->mAutoConvergenceUAVMinCS_4_2, nullptr, 0);
			mHackerContextDM->GetActualPassThroughOrigContext1()->Dispatch(1, 1, 1);
		}
		//	else
			//	mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetShader(mHackerDeviceDM->mAutoConvergenceUAVMinCS, nullptr, 0);
		ID3D11UnorderedAccessView* pUAV = nullptr;
		mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetUnorderedAccessViews(7, 1, &pUAV, nullptr);
		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_cs_srv);
	}
	else {
		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShader(mHackerDeviceDM->mAutoConvergenceDownscaleHalfMaxUAV, nullptr, 0);
		mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->auto_convergence_downscale64_rtv, nullptr);
		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale128_srv);
		vp.Height = 64;
		vp.Width = 128;
		mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
		mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

		mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->auto_convergence_downscale32_rtv, nullptr);
		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale64_srv);
		vp.Height = 32;
		vp.Width = 64;
		mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
		mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

		mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->auto_convergence_downscale16_rtv, nullptr);
		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale32_srv);
		vp.Height = 16;
		vp.Width = 32;
		mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
		mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

		mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->auto_convergence_downscale8_rtv, nullptr);
		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale16_srv);
		vp.Height = 8;
		vp.Width = 16;
		mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
		mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

		mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->auto_convergence_downscale4_rtv, nullptr);
		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale8_srv);
		vp.Height = 4;
		vp.Width = 8;
		mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
		mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

		mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->auto_convergence_downscale2_rtv, nullptr);
		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale4_srv);
		vp.Height = 2;
		vp.Width = 4;
		mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
		mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

		mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->auto_convergence_downscale1_rtv, nullptr);
		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale2_srv);
		vp.Height = 1;
		vp.Width = 2;
		mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
		mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale1_srv);
		ID3D11UnorderedAccessView* uavs[3] = { mHackerDeviceDM->auto_convergence_uav_result, mHackerDeviceDM->auto_convergence_uav_gpu_uav, mHackerDeviceDM->auto_convergence_uav };
		mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargetsAndUnorderedAccessViews(0, nullptr, nullptr, 1, 3, uavs, nullptr);
	}

	vp.Height = 1;
	vp.Width = 1;
	mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
	if (G->dm_auto_hud_depth) {
		if (G->dm_auto_conv_state_dirty)
			mHackerDeviceDM->UpdateAutoConvParams();
		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShader(mHackerDeviceDM->mNearestWAutoHudUAVPS, nullptr, 0);
	}
	else
		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShader(mHackerDeviceDM->mNearestWUAVPS, nullptr, 0);

	mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

	if (mHackerDeviceDM->copied_matrix_result_vs_hash > 0)
	{
		auto_conv_result result;
		D3D11_MAPPED_SUBRESOURCE mapped;
		HRESULT hr = mHackerContextDM->GetActualPassThroughOrigContext1()->Map(mHackerDeviceDM->auto_convergence_uav_result_staging_buf, 0, D3D11_MAP::D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &mapped);
		if (!FAILED(hr))
		{
			memcpy(&result, mapped.pData, sizeof(auto_conv_result));
			mHackerContextDM->GetActualPassThroughOrigContext1()->Unmap(mHackerDeviceDM->auto_convergence_uav_result_staging_buf, 0);
			if (result.matrix_fail) {
				LogInfo("mCopyMatrixPermitted = false, hash =  %016I64x\n", mHackerDeviceDM->copied_matrix_result_vs_hash);
				//mHackerDeviceDM->copied_matrix_result_vs->mCopyMatrixPermitted = false;
				mHackerDeviceDM->skip_next_copied_matrix_vs_hashes.emplace(mHackerDeviceDM->copied_matrix_result_vs_hash);
				//mHackerContextDM->GetActualPassThroughOrigContext1()->CopyResource(mHackerDeviceDM->matrix_copied_buffer, mHackerDeviceDM->last_working_matrix_copied_buffer);
			}
			else {
				//mHackerContextDM->GetActualPassThroughOrigContext1()->CopyResource(mHackerDeviceDM->last_working_matrix_copied_buffer, mHackerDeviceDM->matrix_copied_buffer);
				//mHackerDeviceDM->skip_next_copied_matrix_vs_hash = 0;
				mHackerDeviceDM->skip_next_copied_matrix_vs_hashes.clear();
			}
			mHackerContextDM->GetActualPassThroughOrigContext1()->CopyResource(mHackerDeviceDM->auto_convergence_uav_result_staging_buf, mHackerDeviceDM->auto_convergence_uav_result_buf);
			mHackerDeviceDM->copied_matrix_result_vs_hash = mHackerDeviceDM->copied_matrix_vs_hash;
		}//else
			//mHackerDeviceDM->skip_next_copied_matrix_vs_hash = 0;
	}
	else if (mHackerDeviceDM->copied_matrix_vs_hash > 0)
	{
		mHackerContextDM->GetActualPassThroughOrigContext1()->CopyResource(mHackerDeviceDM->auto_convergence_uav_result_staging_buf, mHackerDeviceDM->auto_convergence_uav_result_buf);
		mHackerDeviceDM->copied_matrix_result_vs_hash = mHackerDeviceDM->copied_matrix_vs_hash;
		//mHackerDeviceDM->skip_next_copied_matrix_vs_hash = 0;
	}

	D3D11_BOX src;
	src.left = 0;
	src.right = sizeof(stereoParams);
	src.top = 0;
	src.bottom = 1;
	src.front = 0;
	src.back = 1;
	mHackerContextDM->GetActualPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->left, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);
	src.left = src.right;
	src.right = sizeof(stereoParams) * 2;
	mHackerContextDM->GetActualPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->right, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);
	src.left = src.right;
	src.right = sizeof(stereoParams) * 3;
	mHackerContextDM->GetActualPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->mono_left, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);
	src.left = src.right;
	src.right = sizeof(stereoParams) * 4;
	mHackerContextDM->GetActualPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->mono_right, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);
	//mHackerContextDM->GetActualPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->auto_convergence_uav_staging_buf, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &src);

	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &save_tex);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetConstantBuffers(10, 3, savedBuffers);

	if (savedBuffers[0])
		savedBuffers[0]->Release();

	if (savedBuffers[1])
		savedBuffers[1]->Release();

	if (savedBuffers[2])
		savedBuffers[2]->Release();

	
	if (save_tex)
		save_tex->Release();

	if (G->StereoParamsReg != 125)
	{
		mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(125, 1, &save_tex125);
		if (save_tex125)
			save_tex125->Release();
	}
}

//void HackerSwapChain::AutoconvergenceUAVStaging()
//{
//	D3D11_MAPPED_SUBRESOURCE mapping;
//	if (!mHackerDeviceDM->staging)
//	{
//		D3D11_BOX srcBox;
//		srcBox.left = sizeof(stereoParams) * 3;
//		srcBox.right = sizeof(stereoParams) * 4;
//		srcBox.front = 0;
//		srcBox.back = 1;
//		srcBox.top = 0;
//		srcBox.bottom = 1;
//		mHackerContextDM->GetActualPassThroughOrigContext1()->CopySubresourceRegion(mHackerDeviceDM->auto_convergence_uav_staging_buf, 0, 0, 0, 0, mHackerDeviceDM->auto_convergence_uav_buf, 0, &srcBox);
//	}
//	HRESULT hr = mHackerContextDM->GetActualPassThroughOrigContext1()->Map(mHackerDeviceDM->auto_convergence_uav_staging_buf, 0, D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &mapping);
//	if (FAILED(hr)) {
//		mHackerDeviceDM->staging = true;
//		if (hr == DXGI_ERROR_WAS_STILL_DRAWING)
//			LogDebug("  Auto Convergence Transfer in progress...\n");
//		else
//			LogDebug("  Auto Convergence Mapping Unknown error : 0x%x\n", hr);
//	}
//	else
//	{
//		mHackerDeviceDM->staging = false;
//		stereoParams params = ((stereoParams*)mapping.pData)[0];
//		G->dm_convergence = params.convergence;
//		mHackerDeviceDM->nearest_w = params.nearest_w;
//		mHackerContextDM->GetActualPassThroughOrigContext1()->Unmap(mHackerDeviceDM->auto_convergence_uav_staging_buf, 0);
//	}
//}

void HackerSwapChainDirectMode::CreateRealBackBufferResources()
{
	LogDebug("CreateRealBackBufferResources \n");
	HRESULT hr;
	if (G->gDirectMode != Nvidia_DX11 && mUAV)
	{
		hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateUnorderedAccessView(mRealBackBuffer, nullptr, &mRealBackBufferUnorderedAccessView);
		if (FAILED(hr)) {
			mUAV = false;
			LogDebug(" failed to create mBackBufferUnorderedAccessView : %i, mUAV : %i \n", hr, mUAV);
		}
		else {
			mHackerDeviceDM->migotoResourceCount++;
			return;
		}
	}
	D3D11_TEXTURE2D_DESC bbDesc;
	mRealBackBuffer->GetDesc(&bbDesc);
	D3D11_RENDER_TARGET_VIEW_DESC rtvDesc;
	rtvDesc.Format = MakeNonSRGB(bbDesc.Format);
	if (bbDesc.SampleDesc.Count > 1)
	{
		rtvDesc.ViewDimension = D3D11_RTV_DIMENSION::D3D11_RTV_DIMENSION_TEXTURE2DMS;
	}
	else {
		rtvDesc.ViewDimension = D3D11_RTV_DIMENSION::D3D11_RTV_DIMENSION_TEXTURE2D;
		rtvDesc.Texture2D.MipSlice = 0;
	}
	hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateRenderTargetView(mRealBackBuffer, &rtvDesc, &mRealBackBufferRenderTargetView);
	if (FAILED(hr))
		LogDebug(" failed to create mRealBackBufferRenderTargetView : %i \n", hr);
	else
		mHackerDeviceDM->migotoResourceCount++;
}

void HackerSwapChainDirectMode::CreateFakeBackBufferResources(UINT BufferCount, UINT Width, UINT Height)
{
	LogDebug("CreateFakeBackBufferResources \n");
	UINT _buffer_count = BufferCount;
	if (_buffer_count == 0)
		_buffer_count = (UINT)mHackerBackBuffers.size();
	mHackerBackBuffers.clear();
	for (UINT i = 0; i < _buffer_count; i++)
		dm_wrap_back_buffer(i, Width, Height);
}

//HRESULT HackerSwapChainDirectMode::CreateScaledResources(D3D11_TEXTURE2D_DESC *pDesc)
//{
//	/*if (mHackerDeviceDM->mScaledBB) {
//		mHackerDeviceDM->mScaledBB->Release();
//		mHackerDeviceDM->migotoResourceCount--;
//	}
//	if (mHackerDeviceDM->mScaledBBSRV) {
//		mHackerDeviceDM->mScaledBBSRV->Release();
//		mHackerDeviceDM->migotoResourceCount--;
//	}
//	if (mHackerDeviceDM->mScaledBBUAV) {
//		mHackerDeviceDM->mScaledBBUAV->Release();
//		mHackerDeviceDM->migotoResourceCount--;
//	}*/
//	HRESULT hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateTexture2D(pDesc, nullptr, &mHackerDeviceDM->mScaledBB);
//	if (FAILED(hr))
//		LogDebug(" failed to create mScaledBB : %i \n", hr);
//	else
//	{
//		mHackerDeviceDM->migotoResourceCount++;
//		hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateUnorderedAccessView(mHackerDeviceDM->mScaledBB, nullptr, &mHackerDeviceDM->mScaledBBUAV);
//		if (FAILED(hr))
//			LogDebug(" failed to create mScaledBBUAV : %i \n", hr);
//		else
//		{
//			mHackerDeviceDM->migotoResourceCount++;
//			hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateShaderResourceView(mHackerDeviceDM->mScaledBB, nullptr, &mHackerDeviceDM->mScaledBBSRV);
//			if (FAILED(hr))
//				LogDebug(" failed to create mScaledBBSRV : %i \n", hr);
//			else
//				mHackerDeviceDM->migotoResourceCount++;
//		}
//	}
//	return hr;
//}

void HackerSwapChainDirectMode::ReleaseRealBackBufferResources()
{
	if (mRealBackBufferRenderTargetView)
	{
		mRealBackBufferRenderTargetView->Release();
		mRealBackBufferRenderTargetView = nullptr;
		mHackerDeviceDM->migotoResourceCount--;
	}
	if (mRealBackBufferUnorderedAccessView) {
		mRealBackBufferUnorderedAccessView->Release();
		mRealBackBufferUnorderedAccessView = nullptr;
		mHackerDeviceDM->migotoResourceCount--;
	}
}

void HackerSwapChainDirectMode::ReleaseFakeBackBufferResources()
{
	if (mFakeBackBufferShaderResourceViewLeft)
	{
		mFakeBackBufferShaderResourceViewLeft->Release();
		mFakeBackBufferShaderResourceViewLeft = nullptr;
		mHackerDeviceDM->migotoResourceCount--;
	}
	if (mFakeBackBufferShaderResourceViewRight) {
		mFakeBackBufferShaderResourceViewRight->Release();
		mFakeBackBufferShaderResourceViewRight = nullptr;
		mHackerDeviceDM->migotoResourceCount--;
	}
	if (mFakeBackBufferShaderResourceView) {
		mFakeBackBufferShaderResourceView->Release();
		mFakeBackBufferShaderResourceView = nullptr;
		mHackerDeviceDM->migotoResourceCount--;
	}
	if (mOverlayRTVLeft)
	{
		mOverlayRTVLeft->Release();
		mOverlayRTVLeft = nullptr;
		mHackerDeviceDM->migotoResourceCount--;
	}
	if (mOverlayRTVRight) {
		mOverlayRTVRight->Release();
		mOverlayRTVRight = nullptr;
		mHackerDeviceDM->migotoResourceCount--;
	}
	for (UINT i = 0; i < mHackerBackBuffers.size(); i++)
		mHackerBackBuffers[i]->ReleaseBackBuffer();

	if (G->dm_hud_detection_stencil_tex)
	{
		EnterCriticalSectionPretty(&mHackerDeviceDM->mHudRTVDescsCS);
		mHackerDeviceDM->mHudRTVDescs.clear();
		mHackerDeviceDM->mHudMostUsedHudRTVDescCount = nullptr;
		LeaveCriticalSection(&mHackerDeviceDM->mHudRTVDescsCS);
	}
	//{
	//	if (mHackerDeviceDM->mHudDepthStencilBackBuffer.rtv)
	//	{
	//		mHackerDeviceDM->mHudDepthStencilBackBuffer.rtv->Release();
	//		mHackerDeviceDM->mHudDepthStencilBackBuffer.rtv = nullptr;
	//		mHackerDeviceDM->migotoResourceCount--;
	//	}
	//	if (mHackerDeviceDM->mHudDepthStencilBackBuffer.srv)
	//	{
	//		mHackerDeviceDM->mHudDepthStencilBackBuffer.srv->Release();
	//		mHackerDeviceDM->mHudDepthStencilBackBuffer.srv = nullptr;
	//		mHackerDeviceDM->migotoResourceCount--;
	//	}
	//	if (mHackerDeviceDM->mHudDepthStencilBackBuffer.tex)
	//	{
	//		mHackerDeviceDM->mHudDepthStencilBackBuffer.tex->Release();
	//		mHackerDeviceDM->mHudDepthStencilBackBuffer.tex = nullptr;
	//		mHackerDeviceDM->migotoResourceCount--;
	//	}
	//	for (auto it : mHackerDeviceDM->mHudDepthStencilMSBackBuffer)
	//	{
	//		if (it.second.rtv)
	//		{
	//			it.second.rtv->Release();
	//			mHackerDeviceDM->migotoResourceCount--;
	//		}
	//		if (it.second.srv)
	//		{
	//			it.second.srv->Release();
	//			mHackerDeviceDM->migotoResourceCount--;
	//		}
	//		if (it.second.tex)
	//		{
	//			it.second.tex->Release();
	//			mHackerDeviceDM->migotoResourceCount--;
	//		}
	//	}
	//	mHackerDeviceDM->mHudDepthStencilMSBackBuffer.clear();
	//}
}
// -----------------------------------------------------------------------------
/** IUnknown **/

// In the game Elex, we see them call do the unusual SwapChain->QueryInterface(SwapChain).  
// We need to return This when that happens, because otherwise they disconnect us and
// we never get calls to Present.  Rather than do just this one-off, let's always 
// return This for any time this might happen, as we've seen it happen in HackerContext
// too, for Mafia 3.  So any future instances cannot leak.
//
// From: https://msdn.microsoft.com/en-us/library/windows/desktop/ms682521(v=vs.85).aspx
// And: https://blogs.msdn.microsoft.com/oldnewthing/20040326-00/?p=40033
//
//  For any one object, a specific query for the IUnknown interface on any of the object's 
//	interfaces must always return the same pointer value. This enables a client to determine 
//	whether two pointers point to the same component by calling QueryInterface with 
//	IID_IUnknown and comparing the results. 
//	It is specifically not the case that queries for interfaces other than IUnknown (even 
//	the same interface through the same pointer) must return the same pointer value.
//
STDMETHODIMP HackerSwapChain::QueryInterface(THIS_
	/* [in] */ REFIID riid,
	/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject)
{
	LogInfo("HackerSwapChain::QueryInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(riid).c_str());

	HRESULT hr = mOrigSwapChain->QueryInterface(riid, ppvObject);
	if (FAILED(hr) || !*ppvObject)
	{
		LogInfo("  failed result = %x for %p\n", hr, ppvObject);
		return hr;
	}

	// For TheDivision, only upon Win10, it will request these.  Even though the object
	// we would return is the exact same pointer in memory, it still calls into the object
	// with a vtable entry that does not match what they expected. Somehow they decide
	// they are on Win10, and know these APIs ought to exist.  Does not crash on Win7.
	//
	// Returning an E_NOINTERFACE here seems to work, but this does call into question our 
	// entire wrapping strategy.  If the object we've wrapped is a superclass of the
	// object they desire, the vtable is not going to match.
	//
	// 7-18-22: Trying a new approach here where we can set allow_platform_update=2, and
	// if that is set, we'll allow everything through here without returning errors.
	// This is probably a more viable long term strategy, to flip the logic and allow
	// everything through, except for the unusual case of Win7, Win8 which will get
	// downlevel objects.  So we aren't going to try to push games back to a more
	// compatible/older set of APIs unless we are using allow_platform_update=0 or 1

    if (G->enable_platform_update != 2)
    {
        if (riid == __uuidof(IDXGISwapChain2))
        {
            LogInfo("***  returns E_NOINTERFACE as error for IDXGISwapChain2.\n");
            *ppvObject = NULL;
            return E_NOINTERFACE;
        }
        if (riid == __uuidof(IDXGISwapChain3))
        {
            LogInfo("***  returns E_NOINTERFACE as error for IDXGISwapChain3.\n");
            *ppvObject = NULL;
            return E_NOINTERFACE;
        }
        if (riid == __uuidof(IDXGISwapChain4))
        {
            LogInfo("***  returns E_NOINTERFACE as error for IDXGISwapChain4.\n");
            *ppvObject = NULL;
            return E_NOINTERFACE;
        }
    }

	// When we get a Query here, we need to see if they are asking about the SwapChain
	// and if so, be sure to return our wrapped version.

	IUnknown* unk_this;
	HRESULT hr_this = mOrigSwapChain->QueryInterface(__uuidof(IUnknown), (void**)&unk_this);

	IUnknown* unk_ppvObject;
	HRESULT hr_ppvObject = reinterpret_cast<IUnknown*>(*ppvObject)->QueryInterface(__uuidof(IUnknown), (void**)&unk_ppvObject);

	if (SUCCEEDED(hr_this) && SUCCEEDED(hr_ppvObject))
	{
		// For an actual case of this->QueryInterface(this), just return our HackerSwapChain object.
		if (unk_this == unk_ppvObject)
			*ppvObject = this;

		unk_this->Release();
		unk_ppvObject->Release();

		LogInfo("  return HackerSwapChain(%s@%p) wrapper of %p\n", type_name(this), this, mOrigSwapChain);
		return hr;
	}

	if ((SUCCEEDED(hr_this)))
        unk_this->Release();
    if ((SUCCEEDED(hr_ppvObject)))
        unk_ppvObject->Release();

	LogInfo("  returns result = %x for %p\n", hr, ppvObject);
	return hr;
}

STDMETHODIMP_(ULONG) HackerSwapChain::AddRef(THIS)
{
	ULONG ulRef = mOrigSwapChain->AddRef();
	LogInfo("HackerSwapChain::AddRef(%s@%p), counter=%d, this=%p\n", type_name(this), this, ulRef, this);
	return ulRef;
}

STDMETHODIMP_(ULONG) HackerSwapChain::Release(THIS)
{
	ULONG ulRef = mOrigSwapChain->Release();
	LogInfo("HackerSwapChain::Release(%s@%p), counter=%d, this=%p\n", type_name(this), this, ulRef, this);

	if (ulRef <= 0)
	{
		Delete();

		LogInfo("  counter=%d, this=%p, deleting self.\n", ulRef, this);

		delete this;
		return 0L;
	}
	return ulRef;
}

//HackerSwapChainDirectMode::~HackerSwapChainDirectMode()
//{
//	for (UINT i = 0; i < mHackerBackBuffers.size(); i++) {
//		mHackerBackBuffers[i]->Release();
//		mHackerDeviceDM->migotoResourceCount--;
//	}
//}

// -----------------------------------------------------------------------------
/** IDXGIObject **/

STDMETHODIMP HackerSwapChain::SetPrivateData(THIS_
	/* [annotation][in] */
	__in  REFGUID Name,
	/* [in] */ UINT DataSize,
	/* [annotation][in] */
	__in_bcount(DataSize)  const void *pData)
{
	LogInfo("HackerSwapChain::SetPrivateData(%s@%p) called with GUID: %s\n", type_name(this), this, NameFromIID(Name).c_str());
	LogInfo("  DataSize = %d\n", DataSize);

	HRESULT hr = mOrigSwapChain->SetPrivateData(Name, DataSize, pData);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::SetPrivateDataInterface(THIS_
	/* [annotation][in] */
	__in  REFGUID Name,
	/* [annotation][in] */
	__in  const IUnknown *pUnknown)
{
	LogInfo("HackerSwapChain::SetPrivateDataInterface(%s@%p) called with GUID: %s\n", type_name(this), this, NameFromIID(Name).c_str());

	HRESULT hr = mOrigSwapChain->SetPrivateDataInterface(Name, pUnknown);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::GetPrivateData(THIS_
	/* [annotation][in] */
	__in  REFGUID Name,
	/* [annotation][out][in] */
	__inout  UINT *pDataSize,
	/* [annotation][out] */
	__out_bcount(*pDataSize)  void *pData)
{
	LogInfo("HackerSwapChain::GetPrivateData(%s@%p) called with GUID: %s\n", type_name(this), this, NameFromIID(Name).c_str());

	HRESULT hr = mOrigSwapChain->GetPrivateData(Name, pDataSize, pData);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}


// More details: https://msdn.microsoft.com/en-us/library/windows/apps/hh465096.aspx
//
// This is the root class object, expected to be used for HackerDXGIAdapter, and
// HackerDXGIDevice GetParent() calls.  It would be legitimate for a caller to
// QueryInterface their objects to get the DXGIObject, and call GetParent, so
// this should be more robust.
//
// If the parent request is for the IDXGIAdapter or IDXGIFactory, that must mean 
// we are taking the secret path for getting the swap chain. 
//
// We no longer return wrapped objects here, because our CreateSwapChain hooks 
// will correctly catch creation.

STDMETHODIMP HackerSwapChain::GetParent(THIS_
	/* [annotation][in] */
	__in  REFIID riid,
	/* [annotation][retval][out] */
	__out  void **ppParent)
{
	LogInfo("HackerSwapChain::GetParent(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(riid).c_str());

	HRESULT hr = mOrigSwapChain->GetParent(riid, ppParent);
	if (FAILED(hr))
	{
		LogInfo("  failed result = %x for %p\n", hr, ppParent);
		return hr;
	}

	LogInfo("  returns result = %#x\n", hr);
	return hr;
}

// -----------------------------------------------------------------------------
/** IDXGIDeviceSubObject **/

STDMETHODIMP HackerSwapChain::GetDevice(
	/* [annotation][in] */
	_In_  REFIID riid,
	/* [annotation][retval][out] */
	_Out_  void **ppDevice)
{
	LogDebug("HackerSwapChain::GetDevice(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(riid).c_str());

	HRESULT hr = mOrigSwapChain->GetDevice(riid, ppDevice);
	LogDebug("  returns result = %x, handle = %p\n", hr, *ppDevice);
	return hr;
}


// -----------------------------------------------------------------------------
/** IDXGISwapChain **/
STDMETHODIMP HackerSwapChain::Present(THIS_
	/* [in] */ UINT SyncInterval,
	/* [in] */ UINT Flags)
{
	LogDebug("HackerSwapChain::Present(%s@%p) called with\n", type_name(this), this);
	LogDebug("  SyncInterval = %d\n", SyncInterval);
	LogDebug("  Flags = %d\n", Flags);
	Profiling::State profiling_state = { 0 };
	bool profiling = false;
	get_tls()->upscaling_hooks_armed = false;
	if (!(Flags & DXGI_PRESENT_TEST)) {
		// Profiling::mode may change below, so make a copy
		profiling = Profiling::mode == Profiling::Mode::SUMMARY;
		if (profiling)
			Profiling::start(&profiling_state);
		// Every presented frame, we want to take some CPU time to run our actions,
		// which enables hunting, and snapshots, and aiming overrides and other inputs
		RunFrameActions<HackerDevice, HackerContext, HackerSwapChain>(true);
		if (profiling)
			Profiling::end(&profiling_state, &Profiling::present_overhead);
	}

    if (G->SYNC_INTERVAL != -1)
        SyncInterval = G->SYNC_INTERVAL;
    if (G->PRESENT_FLAGS != -1)
        Flags = G->PRESENT_FLAGS;

	get_tls()->hooking_quirk_protection = true; // Present may call D3D11CreateDevice, which we may have hooked
	HRESULT hr = mOrigSwapChain->Present(SyncInterval, Flags);
	get_tls()->hooking_quirk_protection = false;

	if (!(Flags & DXGI_PRESENT_TEST)) {
		if (profiling)
			Profiling::start(&profiling_state);

		// Update the stereo params texture just after the present so that 
		// shaders get the new values for the current frame:
		UpdateStereoParams();

		G->bb_is_upscaling_bb = !!G->SCREEN_UPSCALING && G->upscaling_command_list_using_explicit_bb_flip;

		// Run the post present command list now, which can be used to restore
		// state changed in the pre-present command list, or to perform some
		// action at the start of a frame:
		get_tls()->upscaling_hooks_armed = true;
		RunCommandList(mHackerDevice, mHackerContext, &G->post_present_command_list, NULL, true);
		get_tls()->upscaling_hooks_armed = false;
		if (profiling)
			Profiling::end(&profiling_state, &Profiling::present_overhead);
	}

	LogDebug("  returns %x\n", hr);
	get_tls()->upscaling_hooks_armed = true;
	return hr;
}

STDMETHODIMP HackerSwapChain::GetBuffer(THIS_
	/* [in] */ UINT Buffer,
	/* [annotation][in] */
	_In_  REFIID riid,
	/* [annotation][out][in] */
	_Out_  void **ppSurface)
{
	LogDebug("HackerSwapChain::GetBuffer(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(riid).c_str());

	HRESULT hr = mOrigSwapChain->GetBuffer(Buffer, riid, ppSurface);
	LogDebug("  returns %x\n", hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::SetFullscreenState(THIS_
	/* [in] */ BOOL Fullscreen,
	/* [annotation][in] */
	_In_opt_  IDXGIOutput *pTarget)
{
	LogInfo("HackerSwapChain::SetFullscreenState(%s@%p) called with\n", type_name(this), this);
	LogInfo("  Fullscreen = %d\n", Fullscreen);
	LogInfo("  Target = %p\n", pTarget);

	if (G->SCREEN_FULLSCREEN > 0)
	{
		//if (G->SCREEN_FULLSCREEN == 2) {
		//	// We install this hook on demand to avoid any possible
		//	// issues with hooking the call when we don't need it.
		//	// Unconfirmed, but possibly related to:
		//	// https://forums.geforce.com/default/topic/685657/3d-vision/3dmigoto-now-open-source-/post/4801159/#4801159
		//	InstallWindowPosHooks();
		//}

		Fullscreen = true;
		LogInfo("->Fullscreen forced = %d\n", Fullscreen);
	}

	//if (pTarget)	
	//	hr = mOrigSwapChain->SetFullscreenState(Fullscreen, pTarget->m_pOutput);
	//else
	//	hr = mOrigSwapChain->SetFullscreenState(Fullscreen, 0);

	if (Fullscreen)
		last_fullscreen_swap_chain = mOrigSwapChain;
	//WINDOWINFO info;
	//real_GetWindowInfo(G->hWnd, &info);
	//LogInfo("before style - %i, styleex - %i , x - %i, y - %i\n", info.dwStyle, info.dwExStyle, info.rcWindow.left, info.rcWindow.top);
	IDXGIOutput* target = pTarget;
	IDXGIOutput* prevTarget = outputGame;
	if (outputOverride && Fullscreen) {
		target = outputOverride;
		if (pTarget) {
			if (outputGame)
				outputGame->Release();
			outputGame = pTarget;
			outputGame->AddRef();
			DXGI_OUTPUT_DESC desc;
			outputGame->GetDesc(&desc);
			G->game_desktop = desc.DesktopCoordinates;
		}
	}

	HRESULT hr = mOrigSwapChain->SetFullscreenState(Fullscreen, target);
	if (FAILED(hr))
	{
		if (outputGame)
			outputGame->Release();
		outputGame = prevTarget;
		if (outputGame)
		{
			outputGame->AddRef();
			DXGI_OUTPUT_DESC desc;
			outputGame->GetDesc(&desc);
			G->game_desktop = desc.DesktopCoordinates;
		}
		else
			G->game_desktop = RECT{ 0, 0, 0, 0 };
	}
	//real_GetWindowInfo(G->hWnd, &info);
	//LogInfo("after style - %i, styleex - %i , x - %i, y - %i\n", info.dwStyle, info.dwExStyle, info.rcWindow.left, info.rcWindow.top);
	LogInfo("  returns %x\n", hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::GetFullscreenState(THIS_
	/* [annotation][out] */
	_Out_opt_  BOOL *pFullscreen,
	/* [annotation][out] */
	_Out_opt_  IDXGIOutput **ppTarget)
{
	LogDebug("HackerSwapChain::GetFullscreenState(%s@%p) called\n", type_name(this), this);

	//IDXGIOutput *origOutput;
	//HRESULT hr = mOrigSwapChain->GetFullscreenState(pFullscreen, &origOutput);
	//if (hr == S_OK)
	//{
	//	*ppTarget = IDXGIOutput::GetDirectOutput(origOutput);
	//	if (pFullscreen) LogInfo("  returns Fullscreen = %d\n", *pFullscreen);
	//	if (ppTarget) LogInfo("  returns target IDXGIOutput = %x, wrapper = %x\n", origOutput, *ppTarget);

	HRESULT hr = mOrigSwapChain->GetFullscreenState(pFullscreen, ppTarget);
	if (get_tls()->upscaling_hooks_armed && ppTarget && (outputOverride && outputGame && outputOverride != outputGame))
	{
		if (*ppTarget)
			(*ppTarget)->Release();
		outputGame->AddRef();
		*ppTarget = outputGame;
	}
	LogDebug("  returns fullscreen - %i, target = %p, result = %x\n", pFullscreen ? *pFullscreen : 0, ppTarget ? *ppTarget : 0 , hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::GetDesc(THIS_
	/* [annotation][out] */
	_Out_  DXGI_SWAP_CHAIN_DESC *pDesc)
{
	LogDebug("HackerSwapChain::GetDesc(%s@%p) called\n", type_name(this), this);

	HRESULT hr = mOrigSwapChain->GetDesc(pDesc);

	if (hr == S_OK)
	{
		if (pDesc) LogDebug("  returns Windowed = %d\n", pDesc->Windowed);
		if (pDesc) LogDebug("  returns Width = %d\n", pDesc->BufferDesc.Width);
		if (pDesc) LogDebug("  returns Height = %d\n", pDesc->BufferDesc.Height);
		if (pDesc) LogDebug("  returns Refresh rate = %f\n",
			(float)pDesc->BufferDesc.RefreshRate.Numerator / (float)pDesc->BufferDesc.RefreshRate.Denominator);
	}

	LogDebug("  returns result = %x\n", hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::ResizeBuffers(THIS_
	/* [in] */ UINT BufferCount,
	/* [in] */ UINT Width,
	/* [in] */ UINT Height,
	/* [in] */ DXGI_FORMAT NewFormat,
	/* [in] */ UINT SwapChainFlags)
{
	LogInfo("HackerSwapChain::ResizeBuffers(%s@%p) called\n", type_name(this), this);

	ProcessResolution(Width, Height);
	HRESULT hr = mOrigSwapChain->ResizeBuffers(BufferCount, Width, Height, NewFormat, SwapChainFlags); 
	LogInfo("  returns result = %x\n", hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::ResizeTarget(THIS_
	/* [annotation][in] */
	_In_  const DXGI_MODE_DESC *pNewTargetParameters)
{
	DXGI_MODE_DESC new_desc;

	LogInfo("HackerSwapChain::ResizeTarget(%s@%p) called\n", type_name(this), this);
	LogInfo("  Width: %d, Height: %d\n", pNewTargetParameters->Width, pNewTargetParameters->Height);
	LogInfo("  Format: %s, Scaling: %i, ScanlineOrdering: %i\n", TexFormatStr(pNewTargetParameters->Format), pNewTargetParameters->Scaling, pNewTargetParameters->ScanlineOrdering);
	LogInfo("  RefreshRate.N/D: %d/%d\n", pNewTargetParameters->RefreshRate.Numerator, pNewTargetParameters->RefreshRate.Denominator);

	// Historically we have only forced the refresh rate when full-screen.
	// I don't know if we ever had a good reason for that, but it
	// complicates forcing the refresh rate in games that start windowed
	// and later switch to full screen, depending on the order in which
	// the game calls ResizeTarget and SetFullscreenState so now forcing it
	// unconditionally to see how that goes. Helps Unity games work with 3D
	// TV play. If we need to restore the old behaviour for some reason,
	// check the git history, but we will need further heroics.
	//
	// UE4 does SetFullscreenState -> ResizeBuffers -> ResizeTarget
	// Unity does ResizeTarget -> SetFullscreenState -> ResizeBuffers
	/*if (pNewTargetParameters)
	{
		if (pNewTargetParameters->Width)
			G->WINDOW_WIDTH = pNewTargetParameters->Width;
		if (pNewTargetParameters->Height)
			G->WINDOW_HEIGHT = pNewTargetParameters->Height;
	}*/
	
	memcpy(&new_desc, pNewTargetParameters, sizeof(DXGI_MODE_DESC));
	ForceDisplayMode(&new_desc, false);

	HRESULT hr = mOrigSwapChain->ResizeTarget(&new_desc);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::GetContainingOutput(THIS_
	/* [annotation][out] */
	_Out_  IDXGIOutput **ppOutput)
{
	LogInfo("HackerSwapChain::GetContainingOutput(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain->GetContainingOutput(ppOutput);
	if (get_tls()->upscaling_hooks_armed && ppOutput && (outputOverride && outputGame && outputOverride != outputGame))
	{
		if (*ppOutput)
			(*ppOutput)->Release();
		outputGame->AddRef();
		*ppOutput = outputGame;
	}
	LogInfo("  returns result = %#x\n", hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::GetFrameStatistics(THIS_
	/* [annotation][out] */
	_Out_  DXGI_FRAME_STATISTICS *pStats)
{
	LogInfo("HackerSwapChain::GetFrameStatistics(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain->GetFrameStatistics(pStats);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::GetLastPresentCount(THIS_
	/* [annotation][out] */
	_Out_  UINT *pLastPresentCount)
{
	LogInfo("HackerSwapChain::GetLastPresentCount(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain->GetLastPresentCount(pLastPresentCount);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}


// -----------------------------------------------------------------------------
/** IDXGISwapChain1 **/

// IDXGISwapChain1 requires platform update
// IDXGISwapChain2 requires Win8.1
// IDXGISwapChain3 requires Win10

STDMETHODIMP HackerSwapChain::GetDesc1(THIS_
	/* [annotation][out] */
	_Out_  DXGI_SWAP_CHAIN_DESC1 *pDesc)
{
	LogInfo("HackerSwapChain::GetDesc1(%s@%p) called\n", type_name(this), this);

	HRESULT hr = mOrigSwapChain->GetDesc1(pDesc);
	if (hr == S_OK)
	{
		if (pDesc) LogInfo("  returns Stereo = %d\n", pDesc->Stereo);
		if (pDesc) LogInfo("  returns Width = %d\n", pDesc->Width);
		if (pDesc) LogInfo("  returns Height = %d\n", pDesc->Height);
	}
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

STDMETHODIMP HackerSwapChain::GetFullscreenDesc(THIS_
	/* [annotation][out] */
	_Out_  DXGI_SWAP_CHAIN_FULLSCREEN_DESC *pDesc)
{
	LogInfo("HackerSwapChain::GetFullscreenDesc(%s@%p) called\n", type_name(this), this);

	HRESULT hr = mOrigSwapChain->GetFullscreenDesc(pDesc);
	if (hr == S_OK)
	{
		if (pDesc) LogInfo("  returns Windowed = %d\n", pDesc->Windowed);
		if (pDesc) LogInfo("  returns Refresh rate = %f\n",
			(float)pDesc->RefreshRate.Numerator / (float)pDesc->RefreshRate.Denominator);
	}
	LogInfo("  returns result = %x\n", hr);

	return hr;
}

STDMETHODIMP HackerSwapChain::GetHwnd(THIS_
	/* [annotation][out] */
	_Out_  HWND *pHwnd)
{
	LogInfo("HackerSwapChain::GetHwnd(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain->GetHwnd(pHwnd);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::GetCoreWindow(THIS_
	/* [annotation][in] */
	_In_  REFIID refiid,
	/* [annotation][out] */
	_Out_  void **ppUnk)
{
	LogInfo("HackerSwapChain::GetCoreWindow(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(refiid).c_str());

	HRESULT hr = mOrigSwapChain->GetCoreWindow(refiid, ppUnk);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}


// IDXGISwapChain1::Present1 requires the platform update.
// But even though we are storing a IDXGISwapChain4, this will of
// course still work when called.

STDMETHODIMP HackerSwapChain::Present1(THIS_
	/* [in] */ UINT SyncInterval,
	/* [in] */ UINT PresentFlags,
	/* [annotation][in] */
	_In_  const DXGI_PRESENT_PARAMETERS *pPresentParameters)
{
	LogDebug("HackerSwapChain::Present1(%s@%p) called\n", type_name(this), this);
	LogDebug("  SyncInterval = %d\n", SyncInterval);
	LogDebug("  Flags = %d\n", PresentFlags);
	Profiling::State profiling_state = { 0 };
	bool profiling = false;
	get_tls()->upscaling_hooks_armed = false;
	if (!(PresentFlags & DXGI_PRESENT_TEST)) {
		// Profiling::mode may change below, so make a copy
		profiling = Profiling::mode == Profiling::Mode::SUMMARY;
		if (profiling)
			Profiling::start(&profiling_state);
		// Every presented frame, we want to take some CPU time to run our actions,
		// which enables hunting, and snapshots, and aiming overrides and other inputs
		RunFrameActions<HackerDevice, HackerContext, HackerSwapChain>(true);
		if (profiling)
			Profiling::end(&profiling_state, &Profiling::present_overhead);
	}

	HRESULT hr;
    //G->upscaling_hooks_enabled = false;
    {
        if (G->SYNC_INTERVAL != -1)
            SyncInterval = G->SYNC_INTERVAL;
        if (G->PRESENT_FLAGS != -1)
            PresentFlags = G->PRESENT_FLAGS;

        get_tls()->hooking_quirk_protection = true; // Present may call D3D11CreateDevice, which we may have hooked
        hr = mOrigSwapChain->Present1(SyncInterval, PresentFlags, pPresentParameters);
        get_tls()->hooking_quirk_protection = false;
    }
    //G->upscaling_hooks_enabled = true;
	if (!(PresentFlags & DXGI_PRESENT_TEST)) {
		if (profiling)
			Profiling::start(&profiling_state);

		// Update the stereo params texture just after the present so that 
		// shaders get the new values for the current frame:
		UpdateStereoParams();

		G->bb_is_upscaling_bb = !!G->SCREEN_UPSCALING && G->upscaling_command_list_using_explicit_bb_flip;

		// Run the post present command list now, which can be used to restore
		// state changed in the pre-present command list, or to perform some
		// action at the start of a frame:
		get_tls()->upscaling_hooks_armed = true;
		RunCommandList(mHackerDevice, mHackerContext, &G->post_present_command_list, NULL, true);
		get_tls()->upscaling_hooks_armed = false;
		if (profiling)
			Profiling::end(&profiling_state, &Profiling::present_overhead);
	}
	get_tls()->upscaling_hooks_armed = true;
	LogDebug("  returns %x\n", hr);
	return hr;
}

STDMETHODIMP_(BOOL) HackerSwapChain::IsTemporaryMonoSupported(THIS)
{
	LogInfo("HackerSwapChain::IsTemporaryMonoSupported(%s@%p) called\n", type_name(this), this);
	BOOL ret = mOrigSwapChain->IsTemporaryMonoSupported();
	LogInfo("  returns %d\n", ret);
	return ret;
}

STDMETHODIMP HackerSwapChain::GetRestrictToOutput(THIS_
	/* [annotation][out] */
	_Out_  IDXGIOutput **ppRestrictToOutput)
{
	LogInfo("HackerSwapChain::GetRestrictToOutput(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain->GetRestrictToOutput(ppRestrictToOutput);
	if (get_tls()->upscaling_hooks_armed && ppRestrictToOutput && (*ppRestrictToOutput) && (outputOverride && outputGame && outputOverride != outputGame) && !outputsAreEqual((*ppRestrictToOutput), outputGame))
	{
		if (*ppRestrictToOutput)
			(*ppRestrictToOutput)->Release();
		outputGame->AddRef();
		*ppRestrictToOutput = outputGame;
	}
	LogInfo("  returns result = %x, handle = %p\n", hr, *ppRestrictToOutput);
	return hr;
}

STDMETHODIMP HackerSwapChain::SetBackgroundColor(THIS_
	/* [annotation][in] */
	_In_  const DXGI_RGBA *pColor)
{
	LogInfo("HackerSwapChain::SetBackgroundColor(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain->SetBackgroundColor(pColor);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::GetBackgroundColor(THIS_
	/* [annotation][out] */
	_Out_  DXGI_RGBA *pColor)
{
	LogInfo("HackerSwapChain::GetBackgroundColor(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain->GetBackgroundColor(pColor);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::SetRotation(THIS_
	/* [annotation][in] */
	_In_  DXGI_MODE_ROTATION Rotation)
{
	LogInfo("HackerSwapChain::SetRotation(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain->SetRotation(Rotation);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::GetRotation(THIS_
	/* [annotation][out] */
	_Out_  DXGI_MODE_ROTATION *pRotation)
{
	LogInfo("HackerSwapChain::GetRotation(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain->GetRotation(pRotation);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}


// -----------------------------------------------------------------------------
/** IDXGISwapChain2 **/

// IDXGISwapChain1 requires platform update
// IDXGISwapChain2 requires Win8.1

// Now adding in the routines to wrap the IDXGISwapChain2 because we have a Unity
// game that will crash without it.  The original object will be stored as
// as uplevel IDXGISwapChain4, which supports these calls.

STDMETHODIMP HackerSwapChain::SetSourceSize(THIS_
    UINT Width,
    UINT Height)
{
	LogInfo("HackerSwapChain::SetSourceSize(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain->SetSourceSize(Width, Height);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::GetSourceSize(THIS_
    /* [annotation][out] */ 
    _Out_  UINT *pWidth,
    /* [annotation][out] */ 
    _Out_  UINT *pHeight)
{
	LogInfo("HackerSwapChain::GetSourceSize(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain->GetSourceSize(pWidth, pHeight);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::SetMaximumFrameLatency(THIS_
    UINT MaxLatency)
{
	LogInfo("HackerSwapChain::SetMaximumFrameLatency(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain->SetMaximumFrameLatency(MaxLatency);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::GetMaximumFrameLatency(THIS_
    /* [annotation][out] */ 
    _Out_  UINT *pMaxLatency)
{
	LogInfo("HackerSwapChain::GetMaximumFrameLatency(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain->GetMaximumFrameLatency(pMaxLatency);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}

HANDLE STDMETHODCALLTYPE HackerSwapChain::GetFrameLatencyWaitableObject(THIS)
{
	LogInfo("HackerSwapChain::GetFrameLatencyWaitableObject(%s@%p) called\n", type_name(this), this);
	HANDLE handle = mOrigSwapChain->GetFrameLatencyWaitableObject();
	LogInfo("  returns result = %p\n", handle);
	return handle;
}

STDMETHODIMP HackerSwapChain::SetMatrixTransform(THIS_
    const DXGI_MATRIX_3X2_F *pMatrix)
{
	LogInfo("HackerSwapChain::SetMatrixTransform(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain->SetMatrixTransform(pMatrix);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::GetMatrixTransform(THIS_
    /* [annotation][out] */ 
    _Out_  DXGI_MATRIX_3X2_F *pMatrix)
{
	LogInfo("HackerSwapChain::GetMatrixTransform(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain->GetMatrixTransform(pMatrix);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}


// -----------------------------------------------------------------------------
/** IDXGISwapChain3 **/

// IDXGISwapChain1 requires platform update
// IDXGISwapChain2 requires Win8.1
// IDXGISwapChain3 requires Win10

UINT STDMETHODCALLTYPE HackerSwapChain::GetCurrentBackBufferIndex(THIS)
{
	LogInfo("HackerSwapChain::GetCurrentBackBufferIndex(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain->GetCurrentBackBufferIndex();
	LogInfo("  returns result = %x\n", hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::HackerSwapChain::CheckColorSpaceSupport(
    DXGI_COLOR_SPACE_TYPE ColorSpace,
    UINT* pColorSpaceSupport)
{	LogInfo("HackerSwapChain::CheckColorSpaceSupport(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain->CheckColorSpaceSupport(ColorSpace, pColorSpaceSupport);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::HackerSwapChain::SetColorSpace1(
    DXGI_COLOR_SPACE_TYPE ColorSpace)
{
	LogInfo("HackerSwapChain::SetColorSpace1(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain->SetColorSpace1(ColorSpace);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}

// Only used with D3D12 command queue, so we aren't going to see this or need to
// fix it.
STDMETHODIMP HackerSwapChain::ResizeBuffers1(UINT BufferCount, UINT Width, UINT Height, DXGI_FORMAT Format, UINT SwapChainFlags, const UINT* pCreationNodeMask, IUnknown* const* ppPresentQueue)
{
	LogInfo("HackerSwapChain::ResizeBuffers1(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain->ResizeBuffers1(BufferCount, Width, Height, Format, SwapChainFlags, pCreationNodeMask, ppPresentQueue);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}


// -----------------------------------------------------------------------------
/** IDXGISwapChain4 **/

// IDXGISwapChain1 requires platform update
// IDXGISwapChain2 requires Win8.1
// IDXGISwapChain3 requires Win10
// IDXGISwapChain4 requires Win10

STDMETHODIMP HackerSwapChain::SetHDRMetaData(DXGI_HDR_METADATA_TYPE Type, UINT Size, void* pMetaData)
{
	LogInfo("HackerSwapChain::SetHDRMetaData(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain->SetHDRMetaData(Type, Size, pMetaData);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}

void HackerSwapChain::wndProcInitSwapChain()
{
	if (wndProcInit)
		return;
	wndProcInit = true;
	LogDebug("SwapChain wndProcInit \n");

	adjustSwapChainWindow();

	Release();
}

void HackerSwapChain::adjustSwapChainWindow()
{
	bool upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
	get_tls()->upscaling_hooks_armed = false;
	WINDOWINFO pmi;
	real_GetWindowInfo(G->hWnd, &pmi);
	bool adjustment = false;
	if (outputOverride && outputGame && outputGame != outputOverride)
	{
		if (NearestOutputFromRect(pmi.rcWindow) != outputOverride)
			adjustment = true;
		if (!adjustment)
		{
			BOOL curFullscreen = false;
			IDXGIOutput* pTarget = nullptr;
			mOrigSwapChain->GetFullscreenState(&curFullscreen, &pTarget);
			if (curFullscreen && pTarget)
			{
				if (!outputsAreEqual(pTarget, outputOverride))
					adjustment = true;
			}
			if (pTarget)
				pTarget->Release();
		}
	}
	if (!adjustment) {
		SetForegroundWindow(G->hWnd);
		get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
		return;
	}

	SetWndProc(DefWindowProc);

	BOOL curFullscreen = false;
	mOrigSwapChain->GetFullscreenState(&curFullscreen, NULL);
	if (curFullscreen && G->gDirectMode > 1)
	{
		mOrigSwapChain->SetFullscreenState(FALSE, NULL);
	}

	if (outputOverride && !G->target_display_mode) {
		SetWndProc(fProxyWndProc);
		G->GAME_WINDOW_LEFT = G->override_desktop.left;
		G->GAME_WINDOW_TOP = G->override_desktop.top;
		G->GAME_WINDOW_LEFT_PREV = G->override_desktop.left;
		G->GAME_WINDOW_TOP_PREV = G->override_desktop.top;
		MoveWindow(G->hWnd, G->override_desktop.left, G->override_desktop.top, pmi.rcWindow.right - pmi.rcWindow.left, pmi.rcWindow.bottom - pmi.rcWindow.top, true);
		SetWndProc(DefWindowProc);
	}

	int X = pmi.rcWindow.left;
	int Y = pmi.rcWindow.top;
	int width = pmi.rcWindow.right - pmi.rcWindow.left;
	int height = pmi.rcWindow.bottom - pmi.rcWindow.top;
	if (outputOverride && outputGame && outputOverride != outputGame)
	{
		X = G->override_desktop.left + (pmi.rcWindow.left - G->game_desktop.left);
		Y = G->override_desktop.top + (pmi.rcWindow.top - G->game_desktop.top);
	}
	MoveWindow(G->hWnd, X, Y, width, height, true);

	WINDOWPLACEMENT placement;
	placement.length = sizeof(WINDOWPLACEMENT);
	GetWindowPlacement(G->hWnd, &placement);
	placement.ptMaxPosition = POINT{ X, Y };
	//placement.ptMinPosition = POINT{ X, Y };
	placement.rcNormalPosition = RECT{ X, Y, X + width, Y + height };
	SetWindowPlacement(G->hWnd, &placement);

	if (curFullscreen)
	{
		mOrigSwapChain->SetFullscreenState(TRUE, outputOverride);
	}

	SetWndProc(fProxyWndProc);
	SetForegroundWindow(G->hWnd);

	get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
}

// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------

// HackerUpscalingSwapChain, to provide post-process upscaling to arbitrary
// resolutions.  Particularly good for 4K passive 3D.

void HackerUpscalingSwapChain::Delete()
{
	HackerSwapChain::Delete();

	if (mFakeSwapChain1)
		mFakeSwapChain1->Release();
	if (mFakeBackBuffer)
		mFakeBackBuffer->Release();
}

HackerUpscalingSwapChain::HackerUpscalingSwapChain(IDXGISwapChain *pSwapChain, HackerDevice *pHackerDevice, HackerContext *pHackerContext,
	DXGI_SWAP_CHAIN_DESC* pFakeSwapChainDesc, UINT newWidth, UINT newHeight)
	: HackerSwapChain(pSwapChain, pHackerDevice, pHackerContext),
	mFakeBackBuffer(nullptr), mFakeSwapChain1(nullptr), mActualBBWidth(0), mActualBBHeight(0)
	//, GAME_WINDOW_STYLE(0)
	//, GAME_WINDOW_STYLEEX(0)
{
	CreateRenderTarget(pFakeSwapChainDesc);

	mActualBBWidth = newWidth;
	mActualBBHeight = newHeight;
    mActualBBFormat = pFakeSwapChainDesc->BufferDesc.Format;

	LogDebug("mActualBBWidth - %i, mActualBBHeight - %i \n", mActualBBWidth, mActualBBHeight);
}
HackerUpscalingSwapChain::HackerUpscalingSwapChain(IDXGISwapChain * pSwapChain, HackerDevice * pHackerDevice, HackerContext * pHackerContext, DXGI_SWAP_CHAIN_DESC1 * pFakeSwapChainDesc, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC *pFakeFullscreenDesc, UINT newWidth, UINT newHeight)
	: HackerSwapChain(pSwapChain, pHackerDevice, pHackerContext),
	mFakeBackBuffer(nullptr), mFakeSwapChain1(nullptr), mActualBBWidth(0), mActualBBHeight(0)
{
	CreateRenderTarget(pFakeSwapChainDesc, pFakeFullscreenDesc);

	mActualBBWidth = newWidth;
	mActualBBHeight = newHeight;
    mActualBBFormat = pFakeSwapChainDesc->Format;

	LogDebug("mActualBBWidth - %i, mActualBBHeight - %i \n", mActualBBWidth, mActualBBHeight);
}

HackerUpscalingSwapChain::HackerUpscalingSwapChain(IDXGISwapChain* pSwapChain, HackerDeviceDirectMode* pHackerDevice, HackerContextDirectMode* pHackerContext, DXGI_SWAP_CHAIN_DESC* pFakeSwapChainDesc, UINT newWidth, UINT newHeight)
	: HackerSwapChain(pSwapChain, pHackerDevice, pHackerContext)
	, mFakeBackBuffer(nullptr), mFakeSwapChain1(nullptr)
{
	mActualBBWidth = newWidth;
	mActualBBHeight = newHeight;
    mActualBBFormat = pFakeSwapChainDesc->BufferDesc.Format;

	LogDebug("mActualBBWidth - %i, mActualBBHeight - %i \n", mActualBBWidth, mActualBBHeight);
}

HackerUpscalingSwapChain::HackerUpscalingSwapChain(IDXGISwapChain* pSwapChain, HackerDeviceDirectMode* pHackerDevice, HackerContextDirectMode* pHackerContext, DXGI_SWAP_CHAIN_DESC1* pFakeSwapChainDesc, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC* pFakeFullscreenDesc, UINT newWidth, UINT newHeight)
	: HackerSwapChain(pSwapChain, pHackerDevice, pHackerContext)
	, mFakeBackBuffer(nullptr), mFakeSwapChain1(nullptr)
{
	mActualBBWidth = newWidth;
	mActualBBHeight = newHeight;
    mActualBBFormat = pFakeSwapChainDesc->Format;

	LogDebug("mActualBBWidth - %i, mActualBBHeight - %i \n", mActualBBWidth, mActualBBHeight);
}


//HackerUpscalingSwapChain::~HackerUpscalingSwapChain()
//{
//	if (mFakeSwapChain1)
//		mFakeSwapChain1->Release();
//	if (mFakeBackBuffer)
//		mFakeBackBuffer->Release();
//}

void HackerUpscalingSwapChain::CreateRenderTarget(DXGI_SWAP_CHAIN_DESC* pFakeSwapChainDesc)
{
	HRESULT hr;
	if (G->gForceStereo == 2)
		return;
	switch (G->UPSCALE_MODE)
	{
	case 0:
	{
		// TODO: multisampled swap chain
		// TODO: multiple buffers within one spaw chain
		// ==> in this case upscale_mode = 1 should be used at the moment
		D3D11_TEXTURE2D_DESC fake_buffer_desc;
		HRESULT hr = E_FAIL;
		ID3D11Texture2D *back_buffer = nullptr;
		hr = mOrigSwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&back_buffer);
		if (FAILED(hr))
			LogDebug(" failed to get back buffer \n");
		else {
			back_buffer->Release();
			std::memset(&fake_buffer_desc, 0, sizeof(D3D11_TEXTURE2D_DESC));
			back_buffer->GetDesc(&fake_buffer_desc);
			//fake_buffer_desc.ArraySize = 1;
			//fake_buffer_desc.MipLevels = 1;
			fake_buffer_desc.BindFlags |= (D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE);
			//fake_buffer_desc.Usage = D3D11_USAGE_DEFAULT;
			//fake_buffer_desc.SampleDesc.Count = 1;
			//fake_buffer_desc.Format = pFakeSwapChainDesc->BufferDesc.Format;
			//fake_buffer_desc.MiscFlags = 0;
			fake_buffer_desc.Width = pFakeSwapChainDesc->BufferDesc.Width;
			fake_buffer_desc.Height = pFakeSwapChainDesc->BufferDesc.Height;
			//fake_buffer_desc.CPUAccessFlags = 0;

			LockResourceCreationMode();
			hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateTexture2D(&fake_buffer_desc, nullptr, &mFakeBackBuffer);
			UnlockResourceCreationMode();
			if (SUCCEEDED(hr))
				mHackerDevice->migotoResourceCount++;
		}
	}
	break;
	case 1:
	{
		IDXGIFactory *pFactory = nullptr;

		hr = mOrigSwapChain->GetParent(IID_PPV_ARGS(&pFactory));
		if (FAILED(hr))
		{
			LogOverlay(LOG_DIRE, "HackerUpscalingSwapChain::createRenderTarget failed to get DXGIFactory\n");
			// Not positive if we will be able to get an overlay to
			// display the error, so also issue an audible warning:
			BeepFailure2();
			return;
		}
		const UINT flagBackup = pFakeSwapChainDesc->Flags;

		// fake swap chain should have no influence on window
		pFakeSwapChainDesc->Flags &= ~DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
		IDXGISwapChain* swapChain;
		get_tls()->hooking_quirk_protection = true;
		hr = pFactory->CreateSwapChain(mHackerDevice->GetPossiblyHookedOrigDevice1(), pFakeSwapChainDesc, &swapChain);
		get_tls()->hooking_quirk_protection = false;
		if (SUCCEEDED(hr))
			mHackerDevice->migotoResourceCount++;
		pFactory->Release();

		HRESULT res = swapChain->QueryInterface(IID_PPV_ARGS(&mFakeSwapChain1));
		if (SUCCEEDED(res))
			swapChain->Release();
		else
			mFakeSwapChain1 = reinterpret_cast<IDXGISwapChain1*>(swapChain);

		// restore old state in case fall back is required ToDo: Unlikely needed now.
		pFakeSwapChainDesc->Flags = flagBackup;
	}
	break;
	default:
		LogOverlay(LOG_DIRE, "*** HackerUpscalingSwapChain::HackerUpscalingSwapChain() failed ==> provided upscaling mode is not valid.\n");
		// Not positive if we will be able to get an overlay to
		// display the error, so also issue an audible warning:
		BeepFailure2();
		return;
	}

	LogInfo("HackerUpscalingSwapChain::HackerUpscalingSwapChain(): result %d\n", hr);

	if (FAILED(hr))
	{
		LogOverlay(LOG_DIRE, "*** HackerUpscalingSwapChain::HackerUpscalingSwapChain() failed\n");
		// Not positive if we will be able to get an overlay to
		// display the error, so also issue an audible warning:
		BeepFailure2();
	}
}
void HackerUpscalingSwapChain::CreateRenderTarget(DXGI_SWAP_CHAIN_DESC1* pFakeSwapChainDesc, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC *pFakeFullscreenDesc)
{
	HRESULT hr;
	if (G->gForceStereo == 2)
		return;
	switch (G->UPSCALE_MODE)
	{
	case 0:
	{
		hr = CreateRenderTargetTexture(pFakeSwapChainDesc);
	}
	break;
	case 1:
	{
		IDXGIFactory2 *pFactory = nullptr;

		hr = mOrigSwapChain->GetParent(IID_PPV_ARGS(&pFactory));
		if (FAILED(hr))
		{
			LogOverlay(LOG_DIRE, "HackerUpscalingSwapChain::createRenderTarget failed to get DXGIFactory2\n");
			// Not positive if we will be able to get an overlay to
			// display the error, so also issue an audible warning:
			BeepFailure2();
			return;
		}
		//const UINT flagBackup = pFakeSwapChainDesc->Flags;

		// fake swap chain should have no influence on window
		pFakeSwapChainDesc->Flags &= ~DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
		//if (pFakeSwapChainDesc->SwapEffect == DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL)
			//pFakeSwapChainDesc->SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
		//IDXGISwapChain1* swapChain;
		get_tls()->hooking_quirk_protection = true;
		hr = pFactory->CreateSwapChainForHwnd(mHackerDevice->GetPossiblyHookedOrigDevice1(), G->hWnd, pFakeSwapChainDesc, pFakeFullscreenDesc, NULL, &mFakeSwapChain1);
		get_tls()->hooking_quirk_protection = false;
		if (SUCCEEDED(hr))
			mHackerDevice->migotoResourceCount++;
		LogInfo("HackerUpscalingSwapChain::HackerUpscalingSwapChain(): result %d\n", hr);
		pFactory->Release();

		//HRESULT res = swapChain->QueryInterface(IID_PPV_ARGS(&mFakeSwapChain1));
		//if (SUCCEEDED(res))
			//swapChain->Release();
		//else
			//mFakeSwapChain1 = reinterpret_cast<IDXGISwapChain1*>(swapChain);

		// restore old state in case fall back is required ToDo: Unlikely needed now.
		//pFakeSwapChainDesc->Flags = flagBackup;
	}
	break;
	default:
		LogOverlay(LOG_DIRE, "*** HackerUpscalingSwapChain::HackerUpscalingSwapChain() failed ==> provided upscaling mode is not valid.\n");
		// Not positive if we will be able to get an overlay to
		// display the error, so also issue an audible warning:
		BeepFailure2();
		return;
	}

	if (FAILED(hr))
	{
		LogOverlay(LOG_DIRE, "*** HackerUpscalingSwapChain::HackerUpscalingSwapChain() failed\n");
		// Not positive if we will be able to get an overlay to
		// display the error, so also issue an audible warning:
		BeepFailure2();
	}
}
HRESULT HackerUpscalingSwapChain::CreateRenderTargetTexture(DXGI_SWAP_CHAIN_DESC1 * pFakeSwapChainDesc)
{
	HRESULT hr;
	// TODO: multisampled swap chain
	// TODO: multiple buffers within one spaw chain
	// ==> in this case upscale_mode = 1 should be used at the moment
	//D3D11_TEXTURE2D_DESC fake_buffer_desc;
	//std::memset(&fake_buffer_desc, 0, sizeof(D3D11_TEXTURE2D_DESC));
	//fake_buffer_desc.ArraySize = 1;
	//fake_buffer_desc.MipLevels = 1;
	//fake_buffer_desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
	//fake_buffer_desc.Usage = D3D11_USAGE_DEFAULT;
	//fake_buffer_desc.SampleDesc.Count = 1;
	//fake_buffer_desc.Format = pFakeSwapChainDesc->Format;
	//fake_buffer_desc.MiscFlags = 0;
	//fake_buffer_desc.Width = pFakeSwapChainDesc->Width;
	//fake_buffer_desc.Height = pFakeSwapChainDesc->Height;
	//fake_buffer_desc.CPUAccessFlags = 0;

	D3D11_TEXTURE2D_DESC fake_buffer_desc;
	ID3D11Texture2D* back_buffer = nullptr;
	hr = mOrigSwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&back_buffer);
	if (FAILED(hr))
		LogDebug(" failed to get back buffer \n");
	else {
		back_buffer->Release();
		std::memset(&fake_buffer_desc, 0, sizeof(D3D11_TEXTURE2D_DESC));
		back_buffer->GetDesc(&fake_buffer_desc);
		//fake_buffer_desc.ArraySize = 1;
		//fake_buffer_desc.MipLevels = 1;
		fake_buffer_desc.BindFlags |= (D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE);
		//fake_buffer_desc.Usage = D3D11_USAGE_DEFAULT;
		//fake_buffer_desc.SampleDesc.Count = 1;
		//fake_buffer_desc.Format = pFakeSwapChainDesc->BufferDesc.Format;
		//fake_buffer_desc.MiscFlags = 0;
		fake_buffer_desc.Width = pFakeSwapChainDesc->Width;
		fake_buffer_desc.Height = pFakeSwapChainDesc->Height;
		//fake_buffer_desc.CPUAccessFlags = 0;

		LockResourceCreationMode();
		hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateTexture2D(&fake_buffer_desc, nullptr, &mFakeBackBuffer);
		UnlockResourceCreationMode();
		if (SUCCEEDED(hr))
			mHackerDevice->migotoResourceCount++;
	}
	return hr;
}

ULONG __stdcall HackerUpscalingSwapChain::Release(void)
{
	ULONG ulRef = mOrigSwapChain->Release();
	LogInfo("HackerSwapChain::Release(%s@%p), counter=%d, this=%p\n", type_name(this), this, ulRef, this);

	if (ulRef <= 0)
	{
		Delete();
		if (mOverlay)
			delete mOverlay;
		LogInfo("  counter=%d, this=%p, deleting self.\n", ulRef, this);

		delete this;
		return 0L;
	}
	return ulRef;
}

STDMETHODIMP HackerUpscalingSwapChain::GetBuffer(THIS_
	/* [in] */ UINT Buffer,
	/* [annotation][in] */
	_In_  REFIID riid,
	/* [annotation][out][in] */
	_Out_  void **ppSurface)
{
	LogDebug("HackerUpscalingSwapChain::GetBuffer(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(riid).c_str());

	HRESULT hr = S_OK;

	// if upscaling is on give the game fake back buffer
	if (mFakeBackBuffer)
	{
		// Use QueryInterface on mFakeBackBuffer, which validates that
		// the requested interface is supported, that ppSurface is not
		// NULL, and bumps the refcount if successful:
		hr = mFakeBackBuffer->QueryInterface(riid, ppSurface);
	}
	else if (mFakeSwapChain1)
	{
		hr = mFakeSwapChain1->GetBuffer(Buffer, riid, ppSurface);
	}
	else
	{
		LogInfo("BUG: HackerUpscalingDXGISwapChain::GetBuffer(): Missing upscaling object\n");
		DoubleBeepExit();
	}

	LogDebug("  returns %x\n", hr);
	return hr;
}

STDMETHODIMP HackerUpscalingSwapChain::SetFullscreenState(THIS_
	/* [in] */ BOOL Fullscreen,
	/* [annotation][in] */
	_In_opt_  IDXGIOutput *pTarget)
{
	LogInfo("HackerUpscalingSwapChain::SetFullscreenState(%s@%p) called with\n", type_name(this), this);
	LogInfo("  Fullscreen = %d\n", Fullscreen);
	LogInfo("  Target = %p\n", pTarget);

	HRESULT hr = S_OK;
	get_tls()->upscaling_hooks_armed = false;
	bool fullscreen = Fullscreen;
	BOOL previous_state = FALSE;
	IDXGIOutput* target = nullptr;
	mOrigSwapChain->GetFullscreenState(&previous_state, &target);

	if (target)
		target->Release();
	G->GAME_WINDOW_LEFT_PREV = G->GAME_WINDOW_LEFT;
	G->GAME_WINDOW_TOP_PREV = G->GAME_WINDOW_TOP;
	G->GAME_WINDOW_WIDTH_PREV = G->GAME_WINDOW_WIDTH;
	G->GAME_WINDOW_HEIGHT_PREV = G->GAME_WINDOW_HEIGHT;
	int GAME_CLIENTRECT_LEFT = G->GAME_CLIENTRECT_LEFT;
	int GAME_CLIENTRECT_TOP = G->GAME_CLIENTRECT_TOP;
	int GAME_CLIENTRECT_RIGHT = G->GAME_CLIENTRECT_RIGHT;
	int GAME_CLIENTRECT_BOTTOM = G->GAME_CLIENTRECT_BOTTOM;
	if (fullscreen != previous_state)
	{
		LogDebug("GAME_WINDOW_LEFT - %i, GAME_WINDOW_TOP - %i, GAME_WINDOW_WIDTH - %i, GAME_WINDOW_HEIGHT - %i \n", G->GAME_WINDOW_LEFT_PREV, G->GAME_WINDOW_TOP_PREV, G->GAME_WINDOW_WIDTH_PREV, G->GAME_WINDOW_HEIGHT_PREV);
		if (fullscreen)
		{
			G->GAME_WINDOW_LEFT = 0;
			G->GAME_WINDOW_TOP = 0;
			G->GAME_WINDOW_WIDTH = G->GAME_CLIENTRECT_WIDTH;
			G->GAME_WINDOW_HEIGHT = G->GAME_CLIENTRECT_HEIGHT;
			G->GAME_CLIENTRECT_LEFT = 0;
			G->GAME_CLIENTRECT_TOP = 0;
			G->GAME_CLIENTRECT_RIGHT = 0;
			G->GAME_CLIENTRECT_BOTTOM = 0;
		}
		else {
			if (G->SCREEN_UPSCALING > 0)
			{
				WINDOWINFO wi;
				real_GetWindowInfo(G->hWnd, &wi);
				if (G->GAME_WINDOW_STYLE_MASK == 0 || G->GAME_WINDOW_STYLEEX_MASK == 0)
				{
					if (G->GAME_WINDOW_STYLE_MASK == 0)
					{
						G->GAME_WINDOW_STYLE_MASK = (wi.dwStyle & (WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU));
						if ((wi.dwStyle & (WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU)))
						{
							SetWndProc(DefWindowProc);
							LONG_PTR lStyle = wi.dwStyle;
							lStyle &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU);
							SetStyle(lStyle);
							SetWndProc(fProxyUpscalingWndProc);
						}
					}
					if (G->GAME_WINDOW_STYLEEX_MASK == 0)
					{
						G->GAME_WINDOW_STYLEEX_MASK = (wi.dwExStyle & (WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE));
						if (wi.dwExStyle & (WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE))
						{
							SetWndProc(DefWindowProc);
							LONG_PTR lExStyle = wi.dwExStyle;
							lExStyle &= ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE);
							SetExStyle(lExStyle);
							SetWndProc(fProxyUpscalingWndProc);
						}
					}
				}
				RECT rc;
				SetRectEmpty(&rc);
				BOOL fRc = false;
				fRc = AdjustWindowRectEx(&rc, (wi.dwStyle |= G->GAME_WINDOW_STYLE_MASK), !!GetMenu(G->hWnd), (wi.dwExStyle |= G->GAME_WINDOW_STYLEEX_MASK));
				if (fRc) {
					G->GAME_CLIENTRECT_LEFT = -rc.left;
					G->GAME_CLIENTRECT_TOP = -rc.top;
					G->GAME_CLIENTRECT_RIGHT = rc.right;
					G->GAME_CLIENTRECT_BOTTOM = rc.bottom;
				}
			}
			G->GAME_WINDOW_WIDTH = G->GAME_CLIENTRECT_WIDTH + G->GAME_CLIENTRECT_LEFT + G->GAME_CLIENTRECT_RIGHT;
			G->GAME_WINDOW_HEIGHT = G->GAME_CLIENTRECT_HEIGHT + G->GAME_CLIENTRECT_TOP + G->GAME_CLIENTRECT_BOTTOM;
		}
	}
	IDXGIOutput* overrideTarget = pTarget;
	IDXGIOutput* prevTarget = outputGame;
	if (outputOverride && (Fullscreen || G->SCREEN_UPSCALING == 2)) {
		overrideTarget = outputOverride;
		if (pTarget) {
			if (outputGame)
				outputGame->Release();
			outputGame = pTarget;
			outputGame->AddRef();
			DXGI_OUTPUT_DESC desc;
			outputGame->GetDesc(&desc);
			G->game_desktop = desc.DesktopCoordinates;
		}
	}
	if (G->SCREEN_UPSCALING == 2)
	{
		hr = mOrigSwapChain->SetFullscreenState(TRUE, overrideTarget); // Witcher seems to require forcing the fullscreen
		fullscreen = true;
	}
	else
		hr = mOrigSwapChain->SetFullscreenState(Fullscreen, overrideTarget);
	if (SUCCEEDED(hr))
	{
		if (fullscreen != previous_state)
		{
			G->GAME_WINDOW_WIDTH = G->GAME_CLIENTRECT_LEFT + G->GAME_CLIENTRECT_WIDTH + G->GAME_CLIENTRECT_RIGHT;
			G->GAME_WINDOW_HEIGHT = G->GAME_CLIENTRECT_TOP + G->GAME_CLIENTRECT_HEIGHT + G->GAME_CLIENTRECT_BOTTOM;

			InternalDimensionsSet();

			if (G->SCREEN_UPSCALING > 0 && (G->GAME_WINDOW_LEFT_PREV != G->GAME_WINDOW_LEFT || G->GAME_WINDOW_TOP_PREV != G->GAME_WINDOW_TOP || G->GAME_WINDOW_WIDTH_PREV != G->GAME_WINDOW_WIDTH || G->GAME_WINDOW_HEIGHT_PREV != G->GAME_WINDOW_HEIGHT))
			{
				WINDOWPOS pos;
				pos.hwnd = G->hWnd;
				pos.hwndInsertAfter = NULL;
				pos.flags = 0;
				pos.x = G->GAME_WINDOW_LEFT;
				pos.y = G->GAME_WINDOW_TOP;
				pos.cx = G->GAME_WINDOW_WIDTH;
				pos.cy = G->GAME_WINDOW_HEIGHT;

				NCCALCSIZE_PARAMS params;
				params.rgrc[0].left = G->GAME_WINDOW_LEFT;
				params.rgrc[0].top = G->GAME_WINDOW_TOP;
				params.rgrc[0].right = params.rgrc[0].left + G->GAME_WINDOW_WIDTH;
				params.rgrc[0].bottom = params.rgrc[0].top + G->GAME_WINDOW_HEIGHT;
				params.rgrc[1].left = G->GAME_WINDOW_LEFT;
				params.rgrc[1].top = G->GAME_WINDOW_TOP;
				params.rgrc[1].right = params.rgrc[0].left + G->GAME_WINDOW_WIDTH_PREV;
				params.rgrc[1].bottom = params.rgrc[0].top + G->GAME_WINDOW_HEIGHT_PREV;
				params.rgrc[2].left = G->GAME_WINDOW_LEFT + G->GAME_CLIENTRECT_LEFT;
				params.rgrc[2].top = G->GAME_WINDOW_TOP + G->GAME_CLIENTRECT_TOP;
				params.rgrc[2].right = params.rgrc[0].left + G->GAME_CLIENTRECT_WIDTH;
				params.rgrc[2].bottom = params.rgrc[0].top + G->GAME_CLIENTRECT_HEIGHT;
				params.lppos = &pos;
				SendMessage(G->hWnd, WM_NCCALCSIZE, 1, (LPARAM)&params);
				SendMessage(G->hWnd, WM_WINDOWPOSCHANGED, 0, (LPARAM)&pos);
			}
		}
		Clip(fullscreen);

		G->GAME_WINDOW_LEFT_PREV = G->GAME_WINDOW_LEFT;
		G->GAME_WINDOW_TOP_PREV = G->GAME_WINDOW_TOP;
		G->GAME_WINDOW_WIDTH_PREV = G->GAME_WINDOW_WIDTH;
		G->GAME_WINDOW_HEIGHT_PREV = G->GAME_WINDOW_HEIGHT;
	}
	else {
		G->GAME_WINDOW_LEFT = G->GAME_WINDOW_LEFT_PREV;
		G->GAME_WINDOW_TOP = G->GAME_WINDOW_TOP_PREV;
		G->GAME_WINDOW_WIDTH = G->GAME_WINDOW_WIDTH_PREV;
		G->GAME_WINDOW_HEIGHT = G->GAME_WINDOW_HEIGHT_PREV;
		G->GAME_CLIENTRECT_LEFT = GAME_CLIENTRECT_LEFT;
		G->GAME_CLIENTRECT_TOP = GAME_CLIENTRECT_TOP;
		G->GAME_CLIENTRECT_RIGHT = GAME_CLIENTRECT_RIGHT;
		G->GAME_CLIENTRECT_BOTTOM = GAME_CLIENTRECT_BOTTOM;
		if (outputGame)
			outputGame->Release();
		outputGame = prevTarget;
		if (outputGame)
		{
			outputGame->AddRef();
			DXGI_OUTPUT_DESC desc;
			outputGame->GetDesc(&desc);
			G->game_desktop = desc.DesktopCoordinates;
		}
		else
			G->game_desktop = RECT{ 0, 0, 0, 0 };
	}
	get_tls()->upscaling_hooks_armed = true;
	LogInfo("  returns %x\n", hr);
	return hr;
}

STDMETHODIMP_(HRESULT __stdcall) HackerUpscalingSwapChain::GetFullscreenState(BOOL* pFullscreen, IDXGIOutput** ppTarget)
{
	//get_tls()->upscaling_hooks_armed = false;
	HRESULT hr = HackerSwapChain::GetFullscreenState(pFullscreen, ppTarget);
	if (get_tls()->upscaling_hooks_armed && ppTarget && outputOverride && outputGame && outputOverride != outputGame)
	{
		if (*ppTarget)
			(*ppTarget)->Release();
		outputGame->AddRef();
		*ppTarget = outputGame;
	}
	//get_tls()->upscaling_hooks_armed = true;
	return hr;
}

STDMETHODIMP HackerUpscalingSwapChain::GetDesc(THIS_
	/* [annotation][out] */
	_Out_  DXGI_SWAP_CHAIN_DESC *pDesc)
{
	LogDebug("HackerUpscalingSwapChain::GetDesc(%s@%p) called\n", type_name(this), this);

	HRESULT hr = mOrigSwapChain->GetDesc(pDesc);

	if (hr == S_OK)
	{
		if (pDesc)
		{
			//TODO: not sure whether the upscaled resolution or game resolution should be returned
			// all tested games did not use this function only migoto does
			// I let them be the game resolution at the moment
			if (mFakeBackBuffer)
			{
				D3D11_TEXTURE2D_DESC fd;
				mFakeBackBuffer->GetDesc(&fd);
				pDesc->BufferDesc.Width = fd.Width;
				pDesc->BufferDesc.Height = fd.Height;
				LogDebug("->Using fake SwapChain Sizes.\n");
			}

			if (mFakeSwapChain1)
			{
				hr = mFakeSwapChain1->GetDesc(pDesc);
			}
		}

		if (pDesc) LogDebug("  returns Windowed = %d\n", pDesc->Windowed);
		if (pDesc) LogDebug("  returns Width = %d\n", pDesc->BufferDesc.Width);
		if (pDesc) LogDebug("  returns Height = %d\n", pDesc->BufferDesc.Height);
		if (pDesc) LogDebug("  returns Refresh rate = %f\n",
			(float)pDesc->BufferDesc.RefreshRate.Numerator / (float)pDesc->BufferDesc.RefreshRate.Denominator);
	}
	LogDebug("  returns result = %x\n", hr);
	return hr;
}

STDMETHODIMP HackerUpscalingSwapChain::ResizeBuffers(THIS_
	/* [in] */ UINT BufferCount,
	/* [in] */ UINT Width,
	/* [in] */ UINT Height,
	/* [in] */ DXGI_FORMAT NewFormat,
	/* [in] */ UINT SwapChainFlags)
{
	LogInfo("HackerUpscalingSwapChain::ResizeBuffers(%s@%p) called\n", type_name(this), this);
	get_tls()->upscaling_hooks_armed = false;
	// TODO: not sure if it belongs here, in the resize target function or in both
	// or maybe it is better to put it in the getviewport function?
	// Require in case the software mouse and upscaling are on at the same time
	UINT actualWidth = Width > 0 ? Width : G->GAME_CLIENTRECT_WIDTH;
	UINT actualHeight = Height > 0 ? Height : G->GAME_CLIENTRECT_HEIGHT;

	G->GAME_WINDOW_WIDTH_PREV = G->GAME_WINDOW_WIDTH;
	G->GAME_WINDOW_HEIGHT_PREV = G->GAME_WINDOW_HEIGHT;
	int GAME_CLIENTRECT_WIDTH = G->GAME_CLIENTRECT_WIDTH;
	int GAME_CLIENTRECT_HEIGHT = G->GAME_CLIENTRECT_HEIGHT;
	if (SwapChainFlags & DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH)
	{
		G->GAME_CLIENTRECT_WIDTH = actualWidth;
		G->GAME_CLIENTRECT_HEIGHT = actualHeight;

		G->GAME_WINDOW_WIDTH += (G->GAME_CLIENTRECT_WIDTH - GAME_CLIENTRECT_WIDTH);
		G->GAME_WINDOW_HEIGHT += (G->GAME_CLIENTRECT_HEIGHT - GAME_CLIENTRECT_HEIGHT);

	}

	HRESULT hr = mOrigSwapChain->ResizeBuffers(BufferCount, G->SCREEN_WIDTH, G->SCREEN_HEIGHT, NewFormat, SwapChainFlags);

	if (mFakeBackBuffer) // UPSCALE_MODE 0
	{
		// TODO: need to consider the new code (G->gForceStereo == 2)
		// would my stuff work this way? i guess yes. What is with the games that are not calling resize buffer
		// just try to recreate texture with new game resolution
		// should be possible without any issues (texture just like the swap chain should not be used at this time point)

		D3D11_TEXTURE2D_DESC fd;
		//mFakeBackBuffer->GetDesc(&fd);
		ID3D11Texture2D* back_buffer = nullptr;
		hr = mOrigSwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&back_buffer);
		if (FAILED(hr))
			LogDebug(" failed to get back buffer \n");
		else {
			back_buffer->Release();
			back_buffer->GetDesc(&fd);
			fd.Width = Width;
			fd.Height = Height;
			mFakeBackBuffer->Release();
			LockResourceCreationMode();
			hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateTexture2D(&fd, nullptr, &mFakeBackBuffer);
			UnlockResourceCreationMode();
		}

		//if (!(fd.Width == Width && fd.Height == Height))
		//{
		//	mFakeBackBuffer->Release();

		//	fd.Width = Width;
		//	fd.Height = Height;
		//	fd.Format = NewFormat;
		//	// just recreate texture with new width and height
		//	LockResourceCreationMode();
		//	hr = mHackerDevice->GetPassThroughOrigDevice1()->CreateTexture2D(&fd, nullptr, &mFakeBackBuffer);
		//	UnlockResourceCreationMode();
		//}
		//else  // nothing to resize
			//hr = S_OK;
	}
	else if (mFakeSwapChain1) // UPSCALE_MODE 1
	{
		// the last parameter have to be zero to avoid the influence of the faked swap chain on the resize target function 
		hr = mFakeSwapChain1->ResizeBuffers(BufferCount, Width, Height, NewFormat, 0);
	}
	else
	{
		LogInfo("BUG: HackerUpscalingSwapChain::ResizeBuffers(): Missing upscaling object\n");
		DoubleBeepExit();
	}
	if (SUCCEEDED(hr))
	{
		if (SwapChainFlags & DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH)
		{
			InternalDimensionsSet();
			if (G->GAME_CLIENTRECT_HEIGHT != GAME_CLIENTRECT_HEIGHT || G->GAME_CLIENTRECT_WIDTH != GAME_CLIENTRECT_WIDTH)
				UpdateClip();
			if (G->GAME_WINDOW_WIDTH_PREV != G->GAME_WINDOW_WIDTH || G->GAME_WINDOW_HEIGHT_PREV != G->GAME_WINDOW_HEIGHT)
			{
				WINDOWPOS pos;
				pos.hwnd = G->hWnd;
				pos.hwndInsertAfter = NULL;
				pos.flags = 0;
				pos.x = G->GAME_WINDOW_LEFT;
				pos.y = G->GAME_WINDOW_TOP;
				pos.cx = G->GAME_WINDOW_WIDTH;
				pos.cy = G->GAME_WINDOW_HEIGHT;

				NCCALCSIZE_PARAMS params;
				params.rgrc[0].left = G->GAME_WINDOW_LEFT;
				params.rgrc[0].top = G->GAME_WINDOW_TOP;
				params.rgrc[0].right = params.rgrc[0].left + G->GAME_WINDOW_WIDTH;
				params.rgrc[0].bottom = params.rgrc[0].top + G->GAME_WINDOW_HEIGHT;
				params.rgrc[1].left = G->GAME_WINDOW_LEFT;
				params.rgrc[1].top = G->GAME_WINDOW_TOP;
				params.rgrc[1].right = params.rgrc[0].left + G->GAME_WINDOW_WIDTH_PREV;
				params.rgrc[1].bottom = params.rgrc[0].top + G->GAME_WINDOW_HEIGHT_PREV;
				params.rgrc[2].left = G->GAME_WINDOW_LEFT + G->GAME_CLIENTRECT_LEFT;
				params.rgrc[2].top = G->GAME_WINDOW_TOP + G->GAME_CLIENTRECT_TOP;
				params.rgrc[2].right = params.rgrc[0].left + G->GAME_CLIENTRECT_WIDTH;
				params.rgrc[2].bottom = params.rgrc[0].top + G->GAME_CLIENTRECT_HEIGHT;
				params.lppos = &pos;
				SendMessage(G->hWnd, WM_NCCALCSIZE, 1, (LPARAM)&params);
				SendMessage(G->hWnd, WM_WINDOWPOSCHANGED, 0, (LPARAM)&pos);
				//SendMessage(G->hWnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM(G->GAME_WINDOW_WIDTH, G->GAME_WINDOW_HEIGHT));
			}
		}
		ActualOrigSwapChainWidthHeight(&actualWidth, &actualHeight, mOrigSwapChain);
		if (heuristic_could_be_possible_resolution(actualWidth, actualHeight))
			ProcessResolution(actualWidth, actualHeight);

		G->GAME_WINDOW_LEFT_PREV = G->GAME_WINDOW_LEFT;
		G->GAME_WINDOW_TOP_PREV = G->GAME_WINDOW_TOP;
		G->GAME_WINDOW_WIDTH_PREV = G->GAME_WINDOW_WIDTH;
		G->GAME_WINDOW_HEIGHT_PREV = G->GAME_WINDOW_HEIGHT;
	}
	else {
		G->GAME_WINDOW_WIDTH = G->GAME_WINDOW_WIDTH_PREV;
		G->GAME_WINDOW_HEIGHT = G->GAME_WINDOW_HEIGHT_PREV;
		G->GAME_CLIENTRECT_WIDTH = GAME_CLIENTRECT_WIDTH;
		G->GAME_CLIENTRECT_HEIGHT = GAME_CLIENTRECT_HEIGHT;
	}
	LogInfo("  returns result = %x\n", hr);
	get_tls()->upscaling_hooks_armed = true;
	return hr;
}

STDMETHODIMP HackerUpscalingSwapChain::ResizeTarget(THIS_
	/* [annotation][in] */
	_In_  const DXGI_MODE_DESC *pNewTargetParameters)
{
	LogInfo("HackerUpscalingSwapChain::ResizeTarget(%s@%p) called\n", type_name(this), this);
	G->GAME_WINDOW_WIDTH_PREV = G->GAME_WINDOW_WIDTH;
	G->GAME_WINDOW_HEIGHT_PREV = G->GAME_WINDOW_HEIGHT;
	int GAME_CLIENTRECT_WIDTH = G->GAME_CLIENTRECT_WIDTH;
	int GAME_CLIENTRECT_HEIGHT = G->GAME_CLIENTRECT_HEIGHT;

	if (pNewTargetParameters != nullptr)
	{
		LogInfo("	width - %i, height - %i \n", pNewTargetParameters->Width, pNewTargetParameters->Height);
		// TODO: not sure if it belongs here, in the resize buffers function or in both
		// or maybe it is better to put it in the getviewport function?
		// Require in case the software mouse and upscaling are on at the same time

		G->GAME_CLIENTRECT_WIDTH = pNewTargetParameters->Width;
		G->GAME_CLIENTRECT_HEIGHT = pNewTargetParameters->Height;
		
		G->GAME_WINDOW_WIDTH += (G->GAME_CLIENTRECT_WIDTH - GAME_CLIENTRECT_WIDTH);
		G->GAME_WINDOW_HEIGHT += (G->GAME_CLIENTRECT_HEIGHT - GAME_CLIENTRECT_HEIGHT);

	}

	// Some games like Witcher seems to drop fullscreen everytime the resizetarget is called (original one)
	// Some other games seems to require the function 
	// I did it the way the faked texture mode (upscale_mode == 1) dont call resize target
	// the other mode does

	HRESULT hr;

	if (G->SCREEN_UPSCALING == 2)
	{
		DEVMODE dmScreenSettings;
		memset(&dmScreenSettings, 0, sizeof(dmScreenSettings));
		dmScreenSettings.dmSize = sizeof(dmScreenSettings);
		dmScreenSettings.dmPelsWidth = (unsigned long)mActualBBWidth;
		dmScreenSettings.dmPelsHeight = (unsigned long)mActualBBHeight;
		dmScreenSettings.dmBitsPerPel = 32;
		dmScreenSettings.dmFields = DM_BITSPERPEL | DM_PELSWIDTH | DM_PELSHEIGHT;

		// Change the display settings to full screen.
		LONG displ_chainge_res = ChangeDisplaySettingsEx(NULL, &dmScreenSettings, nullptr, CDS_FULLSCREEN, 0);
		hr = displ_chainge_res == 0 ? S_OK : DXGI_ERROR_INVALID_CALL;
	}
	else if (G->SCREEN_UPSCALING > 0)
	{
		DXGI_MODE_DESC md = *pNewTargetParameters;

		// force upscaled resolution
		md.Width = mActualBBWidth;
		md.Height = mActualBBHeight;
		//this is neccessary for the cursor and sr rendering to work properly when upscaling. The client rect can be set to weird values otherwise.
		md.Scaling = DXGI_MODE_SCALING::DXGI_MODE_SCALING_UNSPECIFIED;


		// Temporarily disable the GetClientRect() hook since DirectX
		// itself will call that and we want it to get the real
		// resolution. Fixes upscaling in ARK: Survival Evolved
		get_tls()->upscaling_hooks_armed = false;
		hr = mOrigSwapChain->ResizeTarget(&md);
		get_tls()->upscaling_hooks_armed = true;
	}
	if (SUCCEEDED(hr))
	{
		InternalDimensionsSet();
		if (G->GAME_CLIENTRECT_HEIGHT != GAME_CLIENTRECT_HEIGHT || G->GAME_CLIENTRECT_WIDTH != GAME_CLIENTRECT_WIDTH)
			UpdateClip();
		if (G->GAME_WINDOW_WIDTH_PREV != G->GAME_WINDOW_WIDTH || G->GAME_WINDOW_HEIGHT_PREV != G->GAME_WINDOW_HEIGHT)
		{
			WINDOWPOS pos;
			pos.hwnd = G->hWnd;
			pos.hwndInsertAfter = NULL;
			pos.flags = 0;
			pos.x = G->GAME_WINDOW_LEFT;
			pos.y = G->GAME_WINDOW_TOP;
			pos.cx = G->GAME_WINDOW_WIDTH;
			pos.cy = G->GAME_WINDOW_HEIGHT;

			NCCALCSIZE_PARAMS params;
			params.rgrc[0].left = G->GAME_WINDOW_LEFT;
			params.rgrc[0].top = G->GAME_WINDOW_TOP;
			params.rgrc[0].right = params.rgrc[0].left + G->GAME_WINDOW_WIDTH;
			params.rgrc[0].bottom = params.rgrc[0].top + G->GAME_WINDOW_HEIGHT;
			params.rgrc[1].left = G->GAME_WINDOW_LEFT;
			params.rgrc[1].top = G->GAME_WINDOW_TOP;
			params.rgrc[1].right = params.rgrc[0].left + G->GAME_WINDOW_WIDTH_PREV;
			params.rgrc[1].bottom = params.rgrc[0].top + G->GAME_WINDOW_HEIGHT_PREV;
			params.rgrc[2].left = G->GAME_WINDOW_LEFT + G->GAME_CLIENTRECT_LEFT;
			params.rgrc[2].top = G->GAME_WINDOW_TOP + G->GAME_CLIENTRECT_TOP;
			params.rgrc[2].right = params.rgrc[0].left + G->GAME_CLIENTRECT_WIDTH;
			params.rgrc[2].bottom = params.rgrc[0].top + G->GAME_CLIENTRECT_HEIGHT;
			params.lppos = &pos;
			SendMessage(G->hWnd, WM_NCCALCSIZE, 1, (LPARAM)&params);
			SendMessage(G->hWnd, WM_WINDOWPOSCHANGED, 0, (LPARAM)&pos);
			//SendMessage(G->hWnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM(G->GAME_WINDOW_WIDTH, G->GAME_WINDOW_HEIGHT));
		}

		G->GAME_WINDOW_LEFT_PREV = G->GAME_WINDOW_LEFT;
		G->GAME_WINDOW_TOP_PREV = G->GAME_WINDOW_TOP;
		G->GAME_WINDOW_WIDTH_PREV = G->GAME_WINDOW_WIDTH;
		G->GAME_WINDOW_HEIGHT_PREV = G->GAME_WINDOW_HEIGHT;
	}
	else {
		G->GAME_WINDOW_WIDTH = G->GAME_WINDOW_WIDTH_PREV;
		G->GAME_WINDOW_HEIGHT = G->GAME_WINDOW_HEIGHT_PREV;
		G->GAME_CLIENTRECT_WIDTH = GAME_CLIENTRECT_WIDTH;
		G->GAME_CLIENTRECT_HEIGHT = GAME_CLIENTRECT_HEIGHT;
	}
	LogInfo("  returns result = %x\n", hr);
	return hr;
}

void HackerUpscalingSwapChain::adjustSwapChainWindow()
{
	bool upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
	get_tls()->upscaling_hooks_armed = false;
	WINDOWINFO pmi;
	real_GetWindowInfo(G->hWnd, &pmi);
	bool adjustment = false;
	if ((pmi.rcWindow.right - pmi.rcWindow.left) != G->SCREEN_WIDTH && (pmi.rcWindow.bottom - pmi.rcWindow.top) != G->SCREEN_HEIGHT)
		adjustment = true;

	if (!adjustment && outputOverride && outputGame && outputGame != outputOverride)
	{
		if (NearestOutputFromRect(pmi.rcWindow) != outputOverride)
			adjustment = true;
		if (!adjustment)
		{
			BOOL curFullscreen = false;
			IDXGIOutput* pTarget = nullptr;
			mOrigSwapChain->GetFullscreenState(&curFullscreen, &pTarget);
			if (curFullscreen && pTarget)
			{
				if (!outputsAreEqual(pTarget, outputOverride))
					adjustment = true;
			}
			if (pTarget)
				pTarget->Release();
		}
	}
	if (!adjustment) {
		SetForegroundWindow(G->hWnd);
		get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
		return;
	}

	SetWndProc(DefWindowProc);

	BOOL curFullscreen = false;
	mOrigSwapChain->GetFullscreenState(&curFullscreen, NULL);
	if (curFullscreen && G->gDirectMode > 1)
	{
		mOrigSwapChain->SetFullscreenState(FALSE, NULL);
	}

	if (outputOverride && !G->target_display_mode) {
		SetWndProc(fProxyUpscalingWndProc);
		G->GAME_WINDOW_LEFT = G->override_desktop.left;
		G->GAME_WINDOW_TOP = G->override_desktop.top;
		G->GAME_WINDOW_LEFT_PREV = G->override_desktop.left;
		G->GAME_WINDOW_TOP_PREV = G->override_desktop.top;
		MoveWindow(G->hWnd, G->override_desktop.left, G->override_desktop.top, pmi.rcWindow.right - pmi.rcWindow.left, pmi.rcWindow.bottom - pmi.rcWindow.top, true);
		SetWndProc(DefWindowProc);
	}

	int X = pmi.rcWindow.left;
	int Y = pmi.rcWindow.top;
	int width = pmi.rcWindow.right - pmi.rcWindow.left;
	int height = pmi.rcWindow.bottom - pmi.rcWindow.top;

	width = G->SCREEN_WIDTH;
	height = G->SCREEN_HEIGHT;
	if (outputOverride)
	{
		X = G->override_desktop.left;
		Y = G->override_desktop.top;
	}

	MoveWindow(G->hWnd, X, Y, width, height, true);

	SetWindowRgn(G->hWnd, NULL, TRUE);

	WINDOWPLACEMENT placement;
	placement.length = sizeof(WINDOWPLACEMENT);
	GetWindowPlacement(G->hWnd, &placement);
	placement.ptMaxPosition = POINT{ X, Y };
	//placement.ptMinPosition = POINT{ X, Y };
	placement.rcNormalPosition = RECT{ X, Y, X + width, Y + height };
	SetWindowPlacement(G->hWnd, &placement);

	if (curFullscreen)
	{
		mOrigSwapChain->SetFullscreenState(TRUE, outputOverride);
	}

	DXGI_SWAP_CHAIN_DESC desc;
	mOrigSwapChain->GetDesc(&desc);

	DXGI_MODE_DESC tDesc;
	tDesc.Width = width;
	tDesc.Height = height;
	tDesc.Format = desc.BufferDesc.Format;
	tDesc.RefreshRate = desc.BufferDesc.RefreshRate;
	tDesc.Scaling = DXGI_MODE_SCALING::DXGI_MODE_SCALING_UNSPECIFIED;
	tDesc.ScanlineOrdering = desc.BufferDesc.ScanlineOrdering;

	mOrigSwapChain->ResizeTarget(&tDesc);

	SetWndProc(fProxyUpscalingWndProc);
	SetForegroundWindow(G->hWnd);

	get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
}
