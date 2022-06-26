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
// IDXGISwapChain4					1.5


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

// The SR SDK is x64 only, but in that case the SpatialLabs3D.dll
// will be missing, so it's OK to make these common for all builds.
#include "SpatialLabs3D/DataTypes.h"

//#pragma optimize("", off)
//#pragma comment(lib, "Mfplat.lib")
#pragma comment(lib, "d3d9.lib")

// -----------------------------------------------------------------------------
// SetWindowPos hook, activated by full_screen=2 in d3dx.ini

static BOOL(WINAPI *fnOrigSetWindowPos)(_In_ HWND hWnd, _In_opt_ HWND hWndInsertAfter,
	_In_ int X, _In_ int Y, _In_ int cx, _In_ int cy, _In_ UINT uFlags) = nullptr;

static BOOL(WINAPI* fnOrigMoveWindow)(_In_ HWND hWnd, _In_ int X, _In_ int Y, _In_ int nWidth, _In_ int nHeight, _In_ BOOL bRepaint) = nullptr;

static int(WINAPI* fnOrigSetWindowRgn)(_In_ HWND hWnd, _In_ HRGN hRgn, _In_ BOOL bRedraw) = nullptr;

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
		if (G->SCREEN_UPSCALING != 0) {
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
			}
			// Force desired upscaled resolution (only when desired resolution is provided!)
			if (G->SCREEN_WIDTH > 0) {
				cx = G->SCREEN_WIDTH;
				cy = G->SCREEN_HEIGHT;
			}
			X = 0;
			Y = 0;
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
	if ((moved && (G->GAME_WINDOW_LEFT_PREV != G->GAME_WINDOW_LEFT || G->GAME_WINDOW_TOP_PREV != G->GAME_WINDOW_TOP)) || (sized && (G->GAME_WINDOW_WIDTH_PREV != G->GAME_WINDOW_WIDTH || G->GAME_WINDOW_HEIGHT_PREV != G->GAME_WINDOW_HEIGHT)))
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
		if (G->SCREEN_UPSCALING != 0) {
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
			}
			// Force desired upscaled resolution (only when desired resolution is provided!)
			if (G->SCREEN_WIDTH > 0) {
				nWidth = G->SCREEN_WIDTH;
				nHeight = G->SCREEN_HEIGHT;
			}
			X = 0;
			Y = 0;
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
	if (moved || (sized && (G->GAME_WINDOW_WIDTH_PREV != G->GAME_WINDOW_WIDTH || G->GAME_WINDOW_HEIGHT_PREV != G->GAME_WINDOW_HEIGHT)))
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
void InstallWindowPosHooks()
{
	HINSTANCE hUser32;
	int fail = 0;

	// Only attempt to hook it once:
	if (fnOrigSetWindowPos != nullptr)
		return;

	hUser32 = NktHookLibHelpers::GetModuleBaseAddress(L"User32.dll");
	fail |= InstallHookLate(hUser32, "SetWindowPos", (void**)&fnOrigSetWindowPos, Hooked_SetWindowPos);
	fail |= InstallHookLate(hUser32, "MoveWindow", (void**)&fnOrigMoveWindow, Hooked_MoveWindow);
	fail |= InstallHookLate(hUser32, "SetWindowRgn", (void**)&fnOrigSetWindowRgn, Hooked_SetWindowRgn);

	if (fail) {
		LogOverlay(LOG_DIRE, "Failed to install window pos hooks\n");
		return;
	}

	LogInfo("Successfully installed window pos hooks\n");
	return;
}

void ActualOrigSwapChainWidthHeight(UINT* pWidth, UINT* pHeight, IDXGISwapChain1* pSwapchain)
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
	DXGI_SWAP_CHAIN_DESC mOrigDesc;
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

    LogInfo("dm_wrap_back_buffer \n");
	ID3D11Texture2D *back_buffer = nullptr;
	//ID3D11Texture2D *back_buffer_right = nullptr;
	HRESULT hr = E_FAIL;
	hr = mOrigSwapChain1->GetBuffer(i, __uuidof(ID3D11Texture2D), (void**)&back_buffer);
	if (FAILED(hr)) {
		LogInfo(" failed to get back buffer \n");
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

	LogInfo("  back_buffer orig handle = %p, array size = %i,  BindFlags = %i, CPUAccessFlags = %i, Format = %i, Width = %i, Height = %i, MipLevels = %i, SampleDesc.Count = %i, SampleDesc.Quality = %i, Usage = %i\n", back_buffer, bb_desc.ArraySize, bb_desc.BindFlags, bb_desc.CPUAccessFlags, bb_desc.Format, Width, Height, bb_desc.MipLevels, bb_desc.SampleDesc.Count, bb_desc.SampleDesc.Quality, bb_desc.Usage);

	D3D11_TEXTURE2D_DESC new_desc = bb_desc;
	ID3D11Texture2D *fake_back_buffer = nullptr;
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
	mHackerDeviceDM->migotoResourceCount++;
	if (i == 0)
	{
		mHackerDeviceDM->mRealBackBuffer = back_buffer;
		if (G->gDirectMode == Nvidia_DX11)
		{
			D3D11_SHADER_RESOURCE_VIEW_DESC srv_desc_left;
			D3D11_SHADER_RESOURCE_VIEW_DESC srv_desc_right;
			srv_desc_left.Format = bb_desc.Format;
			if (bb_desc.SampleDesc.Count == 1)
			{
				srv_desc_left.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
				srv_desc_left.Texture2DArray.ArraySize = 1;
				srv_desc_left.Texture2DArray.FirstArraySlice = 0;
				srv_desc_left.Texture2DArray.MipLevels = 1;
				srv_desc_left.Texture2DArray.MostDetailedMip = 0;
				srv_desc_right = srv_desc_left;
				srv_desc_right.Texture2DArray.FirstArraySlice = 1;
			}
			else {
				srv_desc_left.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DMSARRAY;
				srv_desc_left.Texture2DMSArray.ArraySize = 1;
				srv_desc_left.Texture2DMSArray.FirstArraySlice = 0;
				srv_desc_right = srv_desc_left;
				srv_desc_right.Texture2DMSArray.FirstArraySlice = 1;
			}
			hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateShaderResourceView(fake_back_buffer, &srv_desc_left, &mHackerDeviceDM->mFakeBackBufferShaderResourceViewLeft);
			if (FAILED(hr))
				LogInfo(" error creating back buffer shader resource view left: %i \n", hr);
			else
				mHackerDeviceDM->migotoResourceCount++;

			hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateShaderResourceView(fake_back_buffer, &srv_desc_right, &mHackerDeviceDM->mFakeBackBufferShaderResourceViewRight);
			if (FAILED(hr))
				LogInfo(" error creating back buffer shader resource view right: %i \n", hr);
			else
				mHackerDeviceDM->migotoResourceCount++;
		}
		else // other modes need double width ShaderResourceView including nvidia_dx9
		{
			D3D11_SHADER_RESOURCE_VIEW_DESC srv_desc;
			srv_desc.Format = bb_desc.Format;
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
			hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateShaderResourceView(fake_back_buffer, &srv_desc, &mHackerDeviceDM->mFakeBackBufferShaderResourceView);
			if (FAILED(hr))
				LogInfo(" error creating back buffer shader resource view : %i \n", hr);
			else
				mHackerDeviceDM->migotoResourceCount++;
		}

		//if (G->gDirectMode != Nvidia_DX9)
		{
			D3D11_RENDER_TARGET_VIEW_DESC left_desc;
			D3D11_RENDER_TARGET_VIEW_DESC right_desc;

			left_desc.Format = bb_desc.Format;
			if (bb_desc.SampleDesc.Count > 1) {
				left_desc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2DMSARRAY;
				left_desc.Texture2DMSArray.ArraySize = 1;
				left_desc.Texture2DMSArray.FirstArraySlice = 0;

				right_desc = left_desc;
				right_desc.Texture2DMSArray.FirstArraySlice = 1;
			}
			else {
				left_desc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2DARRAY;
				left_desc.Texture2DArray.ArraySize = 1;
				left_desc.Texture2DArray.FirstArraySlice = 0;
				left_desc.Texture2DArray.MipSlice = 0;

				right_desc = left_desc;
				right_desc.Texture2DArray.FirstArraySlice = 1;
			}

			hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateRenderTargetView(fake_back_buffer, &left_desc, &mHackerDeviceDM->mFakeBackBufferRTVLeft);
			if (FAILED(hr))
				LogInfo(" error creating fake back buffer left rtv : %i \n", hr);
			else
				mHackerDeviceDM->migotoResourceCount++;

			hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateRenderTargetView(fake_back_buffer, &right_desc, &mHackerDeviceDM->mFakeBackBufferRTVRight);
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

	if (last_fullscreen_swap_chain == mOrigSwapChain1)
		last_fullscreen_swap_chain = NULL;
}
HackerSwapChain::HackerSwapChain(IDXGISwapChain1 *pSwapChain, HackerDevice *pDevice, HackerContext *pContext)//, UINT OrigBufferCount)
	//: mOrigBufferCount(OrigBufferCount)//, mOrigSwapEffect(OrigSwapEffect)
{
	mOrigSwapChain1 = pSwapChain;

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
		mOverlay = new Overlay(mHackerDevice, mHackerContext, mOrigSwapChain1);
		//mHackerDeviceDM->migotoResourceCount += 16;
	}
	catch (...) {
		LogInfo("  *** Failed to create Overlay. Exception caught.\n");
		mOverlay = NULL;
	}

	//mHackerDeviceDM->AddRef();
	//ULONG test = mHackerDeviceDM->Release();
}
HackerSwapChain::HackerSwapChain(IDXGISwapChain1* pSwapChain, HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext)
{
	mHackerDevice = pDevice;
	mHackerContext = pContext;
	mOrigSwapChain1 = pSwapChain;
}
void HackerSwapChain::DrawOverlay()
{
	reinterpret_cast<Overlay*>(mOverlay)->DrawOverlay();
}
static float auto_convergence(HackerDeviceDirectMode *pDevice, float new_convergence, float convergence_difference, float scale, float time)
{
	if (new_convergence < 0.0f || pDevice->judder)
		return G->dm_convergence;

	float _slow_convergence_threshold_near = scale * G->dm_slow_convergence_threshold_near;
	float _slow_convergence_threshold_far = scale * G->dm_slow_convergence_threshold_far;
	float _slow_convergence_rate = scale * G->dm_slow_convergence_rate;

	float adjusted_convergence;
	float diff = _slow_convergence_rate * (time - pDevice->prev_time);
	
	if (-convergence_difference > _slow_convergence_threshold_near) {
		adjusted_convergence = std::max(new_convergence, G->dm_convergence - diff);
	}
	else if (convergence_difference > _slow_convergence_threshold_far) {
		adjusted_convergence = std::min(new_convergence, G->dm_convergence + diff);
	}
	else {
		adjusted_convergence = new_convergence;
	}
	//pDevice->judder = false;
	return adjusted_convergence;

}
static bool any(HackerDeviceDirectMode *pDevice, float new_convergence, float _anti_judder_threshold)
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
		return auto_convergence(pDevice, pDevice->new_convergence, pDevice->new_convergence - G->dm_convergence, pDevice->scale, time);
	else
	{
		pDevice->nearest_w = w;
		pDevice->scale = scale / 0.115;

		float _max_convergence_soft = pDevice->scale * G->dm_max_convergence_soft;
		float _max_convergence_hard = pDevice->scale * G->dm_max_convergence_hard;
		float _min_convergence = pDevice->scale * G->dm_min_convergence;
		float _pop_bias = G->dm_popout_bias;// pDevice->scale * G->dm_popout_bias;

		float target_convergence, convergence_difference, target_popout_bias, raw_separation;

		raw_separation = G->dm_separation * 0.01f;
		target_convergence = std::min(w, _max_convergence_soft);

		if (pDevice->user_convergence_delta) {
			target_popout_bias = (G->dm_final_separation*(G->dm_convergence - target_convergence) / (raw_separation * w));
			target_popout_bias = std::min(std::max(target_popout_bias, -1.0f), 1.0f) - _pop_bias;
			pDevice->user_popout_bias = target_popout_bias;
		}

		float new_convergence = w * (_pop_bias + pDevice->user_popout_bias) * raw_separation / G->dm_final_separation + target_convergence;

		new_convergence = min(max(new_convergence, _min_convergence), _max_convergence_hard);

		pDevice->new_convergence = new_convergence;

		convergence_difference = new_convergence - G->dm_convergence;

		// The anti-judder countermeasure aims to detect situations
		// where the auto-convergence makes an adjustment that moves
		// something on or off screen, that in turn triggers another
		// auto-convergence correction causing an oscillation between
		// two or more convergence values. In this situation we want to
		// stop trying to set the convergence back to a value it
		// recently was, but we also have to choose which state we stop
		// in. To try to avoid the camera being obscured, we try to
		// stop in the lower convergence state
		float _instant_convergence_threshold = pDevice->scale * G->dm_instant_convergence_threshold;
		if (abs(convergence_difference) >= _instant_convergence_threshold) {

			float _anti_judder_threshold = pDevice->scale * G->dm_anti_judder_threshold;

			if (any(pDevice, new_convergence, _anti_judder_threshold)) {
				pDevice->judder = true;
				pDevice->judder_time = time;
				pDevice->last_calculated_convergence = DirectX::XMFLOAT4(new_convergence, pDevice->last_calculated_convergence.x, pDevice->last_calculated_convergence.y, pDevice->last_calculated_convergence.z);
				if (new_convergence < G->dm_convergence) //{
					return new_convergence;
				//}
				else// {
					return G->dm_convergence;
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

// These functions are only used for the SR integration, and will do the
// LoadLibrary/GetProcAddress for the functions in the SpatialLabs3D.dll.
// We do it this way so that the presence of the dll allows us to use the
// direct_mode=spatial_labs type, but without requiring any dlls to be
// loaded when the game is launched.
//
// These become the function pointers to those routines that are typedef
// in DataTypes.h. Initialized once at Init().  If the library is not
// available for non-SL hardware or x32, the functions are skipped.

static fnStartSRWeaver StartSRWeaver = nullptr;
static fnGetRTV        GetRTV        = nullptr;
static fnRender        Render        = nullptr;

#ifdef SPATIAL_LABS
void SetupSL3DFunctions()
{
    HMODULE sl3D_dll = LoadLibrary(L"SpatialLabs3D.dll");
    if (sl3D_dll == NULL)
    {
        LogInfo("SpatialLabs3D.dll failed LoadLibrary.\n");
        return;
    }
    StartSRWeaver = (fnStartSRWeaver)(GetProcAddress(sl3D_dll, "StartSRWeaver"));
    GetRTV = (fnGetRTV)(GetProcAddress(sl3D_dll, "GetRTV"));
    Render = (fnRender)(GetProcAddress(sl3D_dll, "Render"));

    LogInfo("SpatialLabs3D.dll is successfully loaded. StartSRWeaver: %p  GetRTV: %p  Render: %p\n", StartSRWeaver, GetRTV, Render);
}
#endif

//int test = 0;
void HackerSwapChainDirectMode::FrameActions()
{
    HRESULT hr;

	//get_tls()->upscaling_hooks_armed = false;
	LogDebug("FrameActions \n");
	OMState state = OMState(mHackerContextDM->UAVSlotCount);
		save_om_state(mHackerContextDM->GetActualPassThroughOrigContext1(), &state);

        if (G->gDirectMode == DirectMode::Nvidia_DX9)
        {
            // Now done as part of HackerSwapChainDirectModeD3D9::Present
        }
		else if (G->gDirectMode == DirectMode::Nvidia_DX11)
		{
			ID3D11ShaderResourceView *saved_tex = nullptr;
			ID3D11VertexShader *saved_vertex = nullptr;
			ID3D11PixelShader *saved_pixel = nullptr;
			UINT num_saved_viewports = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
			D3D11_VIEWPORT saved_viewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
			D3D11_PRIMITIVE_TOPOLOGY saved_topology;

			ID3D11RasterizerState* saved_rs_state = nullptr;
			ID3D11BlendState* pSavedBS;
			float savedBlendFactor[4];
			UINT savedSampleMask;

			LogDebug("gDirectMode nvidia_dx11\n");

			mHackerContextDM->GetActualPassThroughOrigContext1()->RSGetViewports(&num_saved_viewports, saved_viewports);
			mHackerContextDM->GetActualPassThroughOrigContext1()->PSGetShaderResources(100, 1, &saved_tex);
			mHackerContextDM->GetActualPassThroughOrigContext1()->VSGetShader(&saved_vertex, nullptr, nullptr);
			mHackerContextDM->GetActualPassThroughOrigContext1()->PSGetShader(&saved_pixel, nullptr, nullptr);
			mHackerContextDM->GetActualPassThroughOrigContext1()->IAGetPrimitiveTopology(&saved_topology);

			mHackerContextDM->GetActualPassThroughOrigContext1()->OMGetBlendState(&pSavedBS, savedBlendFactor, &savedSampleMask);
			mHackerContextDM->GetActualPassThroughOrigContext1()->RSGetState(&saved_rs_state);

			mHackerContextDM->GetActualPassThroughOrigContext1()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
			mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetState(nullptr);
			mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetBlendState(nullptr, nullptr, 0xffffffff);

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
			mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->mRealBackBufferRenderTargetView, nullptr);

			NvAPIOverride();
			NvAPI_Status nvret = NvAPI_Stereo_SetActiveEye(mHackerDeviceDM->mStereoHandle, NV_STEREO_ACTIVE_EYE::NVAPI_STEREO_EYE_LEFT);
			if (nvret != NVAPI_OK)
				LogInfo("NvAPI_Stereo_SetActiveEye left failed: %d\n", nvret);
			mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(100, 1, &mHackerDeviceDM->mFakeBackBufferShaderResourceViewLeft);
			mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

			NvAPIOverride();
			nvret = NvAPI_Stereo_SetActiveEye(mHackerDeviceDM->mStereoHandle, NV_STEREO_ACTIVE_EYE::NVAPI_STEREO_EYE_RIGHT);
			if (nvret != NVAPI_OK)
				LogInfo("NvAPI_Stereo_SetActiveEye right failed: %d\n", nvret);
			mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(100, 1, &mHackerDeviceDM->mFakeBackBufferShaderResourceViewRight);
			mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

			mHackerContextDM->GetActualPassThroughOrigContext1()->IASetPrimitiveTopology(saved_topology);

			mHackerContextDM->GetActualPassThroughOrigContext1()->VSSetShader(saved_vertex, nullptr, 0);
			mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShader(saved_pixel, nullptr, 0);
			mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(100, 1, &saved_tex);
			mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(num_saved_viewports, saved_viewports);
			mHackerContextDM->GetActualPassThroughOrigContext1()->IASetPrimitiveTopology(saved_topology);

			if (saved_vertex)
				saved_vertex->Release();
			if (saved_pixel)
				saved_pixel->Release();
			if (saved_tex)
				saved_tex->Release();

			mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetState(saved_rs_state);
			mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetBlendState(pSavedBS, savedBlendFactor, savedSampleMask);

			if (pSavedBS)
				pSavedBS->Release();
			if (saved_rs_state)
				saved_rs_state->Release();
		}
		else // Not nvidia DM output
        {
			if (mUAV)
			{
				ID3D11ComputeShader* pCSShader = nullptr;
				switch (G->gDirectMode)
				{
				case SBS:
					pCSShader = mHackerDeviceDM->msbsscaledCS;
					break;
				default:
					pCSShader = mHackerDeviceDM->mtnbscaledCS;
				}
				LogDebug("mUAV - 1, mActualBBWidth - %i, mActualBBHeight - %i \n", mActualBBWidth, mActualBBHeight);
				ID3D11RenderTargetView* rtvs[1] = { nullptr };
				ID3D11SamplerState* savedSampler = nullptr;
				ID3D11ComputeShader* savedShaderCS = nullptr;
				UINT savedNumClassInstancesCS = 0;
				ID3D11ClassInstance* savedClassInstancesCS[256];
				ID3D11ShaderResourceView* savedSRV = nullptr;
				ID3D11UnorderedAccessView* savedUAV = nullptr;
				mHackerContextDM->GetActualPassThroughOrigContext1()->CSGetSamplers(15, 1, &savedSampler);
				mHackerContextDM->GetActualPassThroughOrigContext1()->CSGetShader(&savedShaderCS, savedClassInstancesCS, &savedNumClassInstancesCS);
				mHackerContextDM->GetActualPassThroughOrigContext1()->CSGetShaderResources(127, 1, &savedSRV);
				mHackerContextDM->GetActualPassThroughOrigContext1()->CSGetUnorderedAccessViews(7, 1, &savedUAV);

				mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, rtvs, nullptr);
				//mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(0, nullptr);

				mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetSamplers(15, 1, &mHackerDeviceDM->mComputeShaderSampler);
				
				mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetShaderResources(127, 1, &mHackerDeviceDM->mFakeBackBufferShaderResourceView);
				mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetUnorderedAccessViews(7, 1, &mHackerDeviceDM->mRealBackBufferUnorderedAccessView, nullptr);
				mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetShader(pCSShader, nullptr, 0);
				mHackerContextDM->GetActualPassThroughOrigContext1()->Dispatch((UINT)ceil((float)mActualBBWidth / 16.0f), (UINT)ceil((float)mActualBBHeight / 16.0f), 1);

				//ID3D11ShaderResourceView* srvs[1] = { nullptr };
				mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetShaderResources(127, 1, &savedSRV);
				//ID3D11UnorderedAccessView* uavs[1] = { nullptr };
				mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetUnorderedAccessViews(7, 1, &savedUAV, (UINT*)mHackerDeviceDM->GetHackerContext()->uav_initial_counts.data());
				mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetShader(savedShaderCS, savedClassInstancesCS, savedNumClassInstancesCS);
				mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetSamplers(15, 1, &savedSampler);

				if (savedShaderCS)
					savedShaderCS->Release();
				if (savedSRV)
					savedSRV->Release();
				if (savedUAV)
					savedUAV->Release();
				if (savedSampler)
					savedSampler->Release();

				for (UINT i = 0; i < savedNumClassInstancesCS; i++) {
					if (savedClassInstancesCS[i])
						savedClassInstancesCS[i]->Release();
				}
			}
			else
			{
				LogDebug("mUAV - 0, mActualBBWidth - %i, mActualBBHeight - %i \n", mActualBBWidth, mActualBBHeight);

				ID3D11PixelShader* pPSShader = nullptr;
				switch (G->gDirectMode)
				{
				case SBS:
				case Spatial_Labs:
					pPSShader = mHackerDeviceDM->mScaleFromArraySBSPS;
					break;
				default:
					pPSShader = mHackerDeviceDM->mScaleFromArrayTNBPS;
				}

				ID3D11ShaderResourceView* saved_tex = nullptr;
				ID3D11VertexShader* saved_vertex = nullptr;
				ID3D11PixelShader* saved_pixel = nullptr;
				ID3D11RasterizerState* saved_rs_state = nullptr;
				UINT num_saved_viewports = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
				D3D11_VIEWPORT saved_viewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
				D3D11_PRIMITIVE_TOPOLOGY saved_topology;
				ID3D11BlendState* pSavedBS;
				float savedBlendFactor[4];
				UINT savedSampleMask;
				mHackerContextDM->GetActualPassThroughOrigContext1()->OMGetBlendState(&pSavedBS, savedBlendFactor, &savedSampleMask);
				mHackerContextDM->GetActualPassThroughOrigContext1()->RSGetViewports(&num_saved_viewports, saved_viewports);
				mHackerContextDM->GetActualPassThroughOrigContext1()->PSGetShaderResources(100, 1, &saved_tex);
				mHackerContextDM->GetActualPassThroughOrigContext1()->VSGetShader(&saved_vertex, nullptr, nullptr);
				mHackerContextDM->GetActualPassThroughOrigContext1()->PSGetShader(&saved_pixel, nullptr, nullptr);
				mHackerContextDM->GetActualPassThroughOrigContext1()->IAGetPrimitiveTopology(&saved_topology);
				mHackerContextDM->GetActualPassThroughOrigContext1()->RSGetState(&saved_rs_state);

				mHackerContextDM->GetActualPassThroughOrigContext1()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
				mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetState(nullptr);
				mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetBlendState(nullptr, nullptr, 0xffffffff);
				D3D11_VIEWPORT viewport;
				viewport.Height = mActualBBHeight;
				viewport.TopLeftX = 0;
				viewport.TopLeftY = 0;
				viewport.MinDepth = 0;
				viewport.MaxDepth = 1;

				if (G->gDirectMode == Spatial_Labs && GetRTV != nullptr)
				{
					ID3D11RenderTargetView* pSpatialLabsRTV = nullptr;
					viewport.Width = mActualBBWidth * 2;
					mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &viewport);
					
					GetRTV(&pSpatialLabsRTV);
					mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &pSpatialLabsRTV, nullptr);
					//pSpatialLabsRTV->Release();
				}
				else // x32 or missing SpatialLabs3D.dll
				{
					viewport.Width = mActualBBWidth;
					mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &viewport);
					mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->mRealBackBufferRenderTargetView, nullptr);
				}

				mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(100, 1, &mHackerDeviceDM->mFakeBackBufferShaderResourceView);
				mHackerContextDM->GetActualPassThroughOrigContext1()->VSSetShader(mHackerDeviceDM->mFullscreenQuadVS, nullptr, 0);
				mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShader(pPSShader, nullptr, 0);
				mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

				if (G->gDirectMode == Spatial_Labs && Render != nullptr)
				{
					viewport.Width = mActualBBWidth;
					mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &viewport);
					mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->mRealBackBufferRenderTargetView, nullptr);
					Render();
					//float clear[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
					//mHackerContextDM->GetActualPassThroughOrigContext1()->ClearRenderTargetView(pSpatialLabsRTV, clear);
					//pSpatialLabsRTV->Release();
				}

				mHackerContextDM->GetActualPassThroughOrigContext1()->IASetPrimitiveTopology(saved_topology);

				mHackerContextDM->GetActualPassThroughOrigContext1()->VSSetShader(saved_vertex, nullptr, 0);
				mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShader(saved_pixel, nullptr, 0);
				mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(100, 1, &saved_tex);
				mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(num_saved_viewports, saved_viewports);
				mHackerContextDM->GetActualPassThroughOrigContext1()->IASetPrimitiveTopology(saved_topology);

				mHackerContextDM->GetActualPassThroughOrigContext1()->VSSetShader(saved_vertex, nullptr, 0);
				mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShader(saved_pixel, nullptr, 0);
				mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(100, 1, &saved_tex);
				mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(num_saved_viewports, saved_viewports);
				mHackerContextDM->GetActualPassThroughOrigContext1()->IASetPrimitiveTopology(saved_topology);
				mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetState(saved_rs_state);
				mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetBlendState(pSavedBS, savedBlendFactor, savedSampleMask);

				if (pSavedBS)
					pSavedBS->Release();
				if (saved_vertex)
					saved_vertex->Release();
				if (saved_pixel)
					saved_pixel->Release();
				if (saved_tex)
					saved_tex->Release();
				if (saved_rs_state)
					saved_rs_state->Release();
			}
		}

		if (!G->dm_auto_convergence_post_present)
			Autoconvergence();
		restore_om_state(mHackerContextDM->GetActualPassThroughOrigContext1(), &state);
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
void HackerSwapChainDirectMode::Init(IDXGISwapChain1* pSwapChain, HackerDeviceDirectMode* pHackerDevice, HackerContextDirectMode* pHackerContext)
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
		mOverlay = new OverlayDM(mHackerDeviceDM, mHackerContextDM, mOrigSwapChain1);
	}
	catch (...) {
		LogInfo("  *** Failed to create Overlay. Exception caught.\n");
		mOverlay = NULL;
	}

#ifdef SPATIAL_LABS
	if (G->gDirectMode == Spatial_Labs)
	{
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
	    StartSRWeaver(info);

	    LogInfo("SpatialLabs Weaver started successfully.\n");
        LogInfo("mActualBBWidth - %i, mActualBBHeight - %i, desktopWidth - %i, desktopHeight - %i \n", mActualBBWidth, mActualBBHeight, G->SCREEN_WIDTH, G->SCREEN_HEIGHT);
	}
#endif
}

HackerSwapChainDirectMode::HackerSwapChainDirectMode(IDXGISwapChain1 *pSwapChain, HackerDeviceDirectMode *pHackerDevice, HackerContextDirectMode *pHackerContext,
	DXGI_SWAP_CHAIN_DESC* pFakeSwapChainDesc, UINT OrigBufferCount, UINT newWidth, UINT newHeight, DXGI_SWAP_CHAIN_DESC* overrideSwapChainDesc)
	: HackerUpscalingSwapChain(pSwapChain, pHackerDevice, pHackerContext, pFakeSwapChainDesc, newWidth, newHeight)
	, mUAV(G->gDirectMode != Spatial_Labs && (overrideSwapChainDesc->BufferUsage & DXGI_USAGE_UNORDERED_ACCESS))
	, mOrigUAV(pFakeSwapChainDesc->BufferUsage & DXGI_USAGE_UNORDERED_ACCESS)
	, mOrigSRV(pFakeSwapChainDesc->BufferUsage & DXGI_USAGE_SHADER_INPUT)//, mOrigBufferCount(OrigBufferCount)
{
	Init(pSwapChain, pHackerDevice, pHackerContext);
	LogDebug(" mUAV - %i \n", mUAV);
	if (G->fake_back_buffer_mode == 2 && G->gDirectMode > 1)
	{
		IDXGIFactory2* pFactory = nullptr;
		HRESULT hr = mOrigSwapChain1->GetParent(IID_PPV_ARGS(&pFactory));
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
			ActualOrigSwapChainWidthHeight(&actualWidth, &actualHeight, mOrigSwapChain1);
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
HackerSwapChainDirectMode::HackerSwapChainDirectMode(IDXGISwapChain1 *pSwapChain, HackerDeviceDirectMode *pHackerDevice, HackerContextDirectMode *pHackerContext,
	DXGI_SWAP_CHAIN_DESC1* pFakeSwapChainDesc, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC *pFakeFullscreenDesc,
	UINT OrigBufferCount, UINT newWidth, UINT newHeight, DXGI_SWAP_CHAIN_DESC1* overrideSwapChainDesc)
	: HackerUpscalingSwapChain(pSwapChain, pHackerDevice, pHackerContext, pFakeSwapChainDesc, pFakeFullscreenDesc, newWidth, newHeight)
	, mUAV(G->gDirectMode != Spatial_Labs && (overrideSwapChainDesc->BufferUsage & DXGI_USAGE_UNORDERED_ACCESS))
	, mOrigUAV(pFakeSwapChainDesc->BufferUsage & DXGI_USAGE_UNORDERED_ACCESS)
	, mOrigSRV(pFakeSwapChainDesc->BufferUsage & DXGI_USAGE_SHADER_INPUT)
{
	Init(pSwapChain, pHackerDevice, pHackerContext);
	LogDebug(" mUAV - %i \n", mUAV);
	if (G->fake_back_buffer_mode == 2 && G->gDirectMode > 1)
	{
		IDXGIFactory2* pFactory = nullptr;
		HRESULT hr = mOrigSwapChain1->GetParent(IID_PPV_ARGS(&pFactory));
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
			ActualOrigSwapChainWidthHeight(&actualWidth, &actualHeight, mOrigSwapChain1);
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
    IDXGISwapChain1*         pSwapChain,
    HackerDeviceDirectMode*  pDevice,
    HackerContextDirectMode* pContext,
    DXGI_SWAP_CHAIN_DESC*    pDesc,
    UINT                     width,
    UINT                     height)
    : HackerUpscalingSwapChain(pSwapChain, pDevice, pContext, pDesc, width, height)
{
	Init(pSwapChain, pDevice, pContext);

	CreateFakeBackBufferResources(pDesc->BufferCount, pDesc->BufferDesc.Width, pDesc->BufferDesc.Height);
	CreateRealBackBufferResources();
}

void HackerSwapChainDirectMode::DrawOverlay()
{
	reinterpret_cast<OverlayDM*>(mOverlay)->DrawOverlay();
}

HRESULT __stdcall HackerSwapChainDirectMode::QueryInterface(REFIID riid, void** ppvObject)
{
	LogInfo("HackerSwapChainDirectMode::QueryInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(riid).c_str());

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


	HRESULT hr = mOrigSwapChain1->QueryInterface(riid, ppvObject);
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

	IUnknown* unk_this;
	HRESULT hr_this = mOrigSwapChain1->QueryInterface(__uuidof(IUnknown), (void**)&unk_this);

	IUnknown* unk_ppvObject;
	HRESULT hr_ppvObject = reinterpret_cast<IUnknown*>(*ppvObject)->QueryInterface(__uuidof(IUnknown), (void**)&unk_ppvObject);

	if (SUCCEEDED(hr_this) && SUCCEEDED(hr_ppvObject))
	{
		// For an actual case of this->QueryInterface(this), just return our HackerSwapChain object.
		if (unk_this == unk_ppvObject)
			*ppvObject = this;

		unk_this->Release();
		unk_ppvObject->Release();

		LogInfo("  return HackerSwapChain(%s@%p) wrapper of %p\n", type_name(this), this, mOrigSwapChain1);
		return hr;
	}

	LogInfo("  returns result = %x for %p\n", hr, ppvObject);
	return hr;
}

ULONG __stdcall HackerSwapChainDirectMode::Release(void)
{
	ULONG ulRef = mOrigSwapChain1->Release();
	LogInfo("HackerSwapChainDirectMode::Release(%s@%p), counter=%d, this=%p\n", type_name(this), this, ulRef, this);

	if (ulRef <= 0)
	{
		Delete();
		if (mOverlay)
			delete reinterpret_cast<OverlayDM*>(mOverlay);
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
	else if (riid == __uuidof(ID3D11Device1) || riid == __uuidof(ID3D11Device2) || riid == __uuidof(ID3D11Device3) || riid == __uuidof(ID3D11Device4) || riid == __uuidof(ID3D11Device5))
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
	HRESULT hr = mOrigSwapChain1->GetDevice(riid, ppDevice);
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
	Profiling::State profiling_state = { 0 };
	get_tls()->upscaling_hooks_armed = false;
	bool profiling = false;
	bool depth_buffer_detect_run;
	bool depth_buffer_changed;
	if (!(Flags & DXGI_PRESENT_TEST)) {
		// Profiling::mode may change below, so make a copy
		profiling = Profiling::mode == Profiling::Mode::SUMMARY;
		if (profiling)
			Profiling::start(&profiling_state);

		if (G->auto_detect_depth_buffer)
			mHackerDeviceDM->DetectDepthBuffer(&depth_buffer_detect_run, &depth_buffer_changed);
		// Every presented frame, we want to take some CPU time to run our actions,
		// which enables hunting, and snapshots, and aiming overrides and other inputs

		RunFrameActions<HackerDeviceDirectMode, HackerContextDirectMode, HackerSwapChainDirectMode, OverlayDM>();
		if (profiling)
			Profiling::end(&profiling_state, &Profiling::present_overhead);
	}
	//get_tls()->upscaling_hooks_armed = false;
	HRESULT hr = mOrigSwapChain1->Present(SyncInterval, Flags);
	//get_tls()->upscaling_hooks_armed = true;
	if (!(Flags & DXGI_PRESENT_TEST)) {
		if (profiling)
			Profiling::start(&profiling_state);

		// Update the stereo params texture just after the present so that 
		// shaders get the new values for the current frame:
		if (G->dm_auto_convergence_post_present)
		{
			OMState state = OMState(mHackerContextDM->UAVSlotCount);
			save_om_state(mHackerDeviceDM->GetPassThroughOrigContext1(), &state);
			Autoconvergence();
			restore_om_state(mHackerDeviceDM->GetPassThroughOrigContext1(), &state);
		}
		UpdateStereoParams();

		G->bb_is_upscaling_bb = !!G->SCREEN_UPSCALING && G->upscaling_command_list_using_explicit_bb_flip;

		// Run the post present command list now, which can be used to restore
		// state changed in the pre-present command list, or to perform some
		// action at the start of a frame:
		get_tls()->upscaling_hooks_armed = true;
		RunCommandList(mHackerDeviceDM, mHackerContextDM, &G->post_present_command_list, NULL, true);
		get_tls()->upscaling_hooks_armed = false;
		if (G->auto_detect_depth_buffer)
			mHackerDeviceDM->DepthBufferPostCommandList(depth_buffer_detect_run, depth_buffer_changed);
		if (G->matrix_analyzer)
			mHackerDeviceDM->matrix_buffer_copied_this_frame = false;
		//if (G->gForceStereo == 2 && !mHackerDeviceDM->VPAndRTArrayIndexFromAnyShaderFeedingRasterizer) {
		//	mHackerContextDM->GetActualPassThroughOrigContext1()->GSSetShader(pBoundGeometryShader, nullptr, 0);
		//	pBoundGeometryShader->Release();
		//	//float rgba[4] = { 0, 0, 0, 0 };
		//	//mHackerContextDM->GetActualPassThroughOrigContext1()->ClearRenderTargetView(mHackerDeviceDM->mBackBufferRenderTargetView, rgba);
		//}
		if (profiling)
			Profiling::end(&profiling_state, &Profiling::present_overhead);
	}
	LogDebug("  returns %x\n", hr);
	get_tls()->upscaling_hooks_armed = true;
	return hr;
	//return Present(Flags, [this, SyncInterval, Flags]()->HRESULT {
	//	return mOrigSwapChain1->Present(SyncInterval, Flags);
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
				hr = mOrigSwapChain1->GetBuffer(Buffer, riid, ppSurface);
		}
	}
	else
		hr = mOrigSwapChain1->GetBuffer(Buffer, riid, ppSurface);
	LogDebug("  returns %x\n", hr);
	return hr;
}
STDMETHODIMP_(HRESULT __stdcall) HackerSwapChainDirectMode::SetFullscreenState(BOOL Fullscreen, IDXGIOutput * pTarget)
{

	LogInfo("HackerSwapChainDirectMode::SetFullscreenState(%s@%p) called with\n", type_name(this), this);
	LogInfo("  Fullscreen = %d\n", Fullscreen);
	LogInfo("  Target = %p\n", pTarget);
	HRESULT hr = S_OK;
	if (G->SCREEN_UPSCALING)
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
	if (G->SCREEN_UPSCALING > 0 && G->SCREEN_WIDTH > 0 && G->SCREEN_HEIGHT > 0)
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
		if (G->gDirectMode == DirectMode::Nvidia_DX11) {
			NvAPIOverride();
			if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(mHackerDeviceDM->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO))
				LogInfo("    failed to force stereo creation mode for direct mode.\n");
		}
		get_tls()->upscaling_hooks_armed = false;
		HRESULT hr = mOrigSwapChain1->ResizeBuffers(BufferCount, G->SCREEN_WIDTH, G->SCREEN_HEIGHT, NewFormat, SwapChainFlags);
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
		}
		else {
			G->GAME_WINDOW_WIDTH = G->GAME_WINDOW_WIDTH_PREV;
			G->GAME_WINDOW_HEIGHT = G->GAME_WINDOW_HEIGHT_PREV;
			G->GAME_CLIENTRECT_WIDTH = GAME_CLIENTRECT_WIDTH;
			G->GAME_CLIENTRECT_HEIGHT = GAME_CLIENTRECT_HEIGHT;
		}
		get_tls()->upscaling_hooks_armed = true;
		if (G->gDirectMode == DirectMode::Nvidia_DX11) {
			NvAPIOverride();
			if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(mHackerDeviceDM->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO))
				LogInfo("    failed to force mono creation mode for direct mode.\n");
		}
		if (SUCCEEDED(hr))
		{
			//UINT actualWidth = Width;
			//UINT actualHeight = Height;
			ActualOrigSwapChainWidthHeight(&actualWidth, &actualHeight, mOrigSwapChain1);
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
		if (G->gDirectMode == DirectMode::Nvidia_DX11) {
			NvAPIOverride();
			if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(mHackerDeviceDM->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO))
				LogInfo("    failed to force stereo creation mode for direct mode.\n");
		}
		HRESULT hr = mOrigSwapChain1->ResizeBuffers(BufferCount, Width, Height, NewFormat, SwapChainFlags);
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
		if (G->gDirectMode == DirectMode::Nvidia_DX11) {
			NvAPIOverride();
			if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(mHackerDeviceDM->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO))
				LogInfo("    failed to force mono creation mode for direct mode.\n");
		}
		if (SUCCEEDED(hr)) {
			//UINT actualWidth = Width;
			//UINT actualHeight = Height;
			ActualOrigSwapChainWidthHeight(&actualWidth, &actualHeight, mOrigSwapChain1);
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
	if (G->gDirectMode == DirectMode::Nvidia_DX11) {
		NvAPIOverride();
		if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(mHackerDeviceDM->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCESTEREO))
			LogInfo("    failed to force stereo creation mode for direct mode.\n");
	}
	HRESULT hr;
	if (G->SCREEN_UPSCALING > 0)
		hr = HackerUpscalingSwapChain::ResizeTarget(pNewTargetParameters);
	else 
		hr =  HackerSwapChain::ResizeTarget(pNewTargetParameters);
	if (G->gDirectMode == DirectMode::Nvidia_DX11) {
		NvAPIOverride();
		if (NVAPI_OK != Profiling::NvAPI_Stereo_SetSurfaceCreationMode(mHackerDeviceDM->mStereoHandle, NVAPI_STEREO_SURFACECREATEMODE::NVAPI_STEREO_SURFACECREATEMODE_FORCEMONO))
			LogInfo("    failed to force mono creation mode for direct mode.\n");
	}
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

		RunFrameActions<HackerDeviceDirectMode, HackerContextDirectMode, HackerSwapChainDirectMode, OverlayDM>();
		if (profiling)
			Profiling::end(&profiling_state, &Profiling::present_overhead);
	}
	//get_tls()->upscaling_hooks_armed = false;
	HRESULT hr = mOrigSwapChain1->Present1(SyncInterval, PresentFlags, pPresentParameters);
	//get_tls()->upscaling_hooks_armed = true;
	if (!(PresentFlags & DXGI_PRESENT_TEST)) {
		if (profiling)
			Profiling::start(&profiling_state);

		// Update the stereo params texture just after the present so that 
		// shaders get the new values for the current frame:
		if (G->dm_auto_convergence_post_present)
		{
			OMState state = OMState(mHackerContextDM->UAVSlotCount);
			save_om_state(mHackerDeviceDM->GetPassThroughOrigContext1(), &state);
			Autoconvergence();
			restore_om_state(mHackerDeviceDM->GetPassThroughOrigContext1(), &state);
		}
		UpdateStereoParams();

		G->bb_is_upscaling_bb = !!G->SCREEN_UPSCALING && G->upscaling_command_list_using_explicit_bb_flip;

		// Run the post present command list now, which can be used to restore
		// state changed in the pre-present command list, or to perform some
		// action at the start of a frame:
		get_tls()->upscaling_hooks_armed = true;
		RunCommandList(mHackerDeviceDM, mHackerContextDM, &G->post_present_command_list, NULL, true);
		get_tls()->upscaling_hooks_armed = false;
		if (G->auto_detect_depth_buffer)
			mHackerDeviceDM->DepthBufferPostCommandList(depth_buffer_detect_run, depth_buffer_changed);
		if (G->matrix_analyzer)
			mHackerDeviceDM->matrix_buffer_copied_this_frame = false;

		if (profiling)
			Profiling::end(&profiling_state, &Profiling::present_overhead);
	}
	LogDebug("  returns %x\n", hr);
	get_tls()->upscaling_hooks_armed = true;
	return hr;
}
IDXGISwapChain1* HackerSwapChain::GetOrigSwapChain1()
{
	LogDebug("HackerSwapChain::GetOrigSwapChain returns %p\n", mOrigSwapChain1);
	return mOrigSwapChain1;
}

// -----------------------------------------------------------------------------

void HackerSwapChainDirectMode::UpdateStereoParams()
{
		LogDebug("dm_convergence - %f \n", G->dm_convergence);
		LogDebug("dm_eye_separation - %f \n", G->dm_eye_separation);
		LogDebug("dm_final_separation - %f \n", G->dm_final_separation);
		LogDebug("nearest_w - %f \n", mHackerDeviceDM->nearest_w);
		LogDebug("scale - %f \n", mHackerDeviceDM->scale);

		if (G->dm_auto_convergence_uav_buffer_updates && (G->dm_auto_convergence > 0 || G->dm_nearest_w))
		{
			mHackerDeviceDM->mono_cb_dirty = true;
			mHackerDeviceDM->lastUpdatedBuf = mHackerDeviceDM->auto_convergence_uav_buf;
			if (G->dm_game_3dvision_fix)
			{
				if (mHackerDeviceDM->mDMMappedSeparation != G->dm_separation) {
					LogDebug("Setting nvapi separation - %f \n", G->dm_separation);
					NvAPIOverride();
					NvAPI_Stereo_SetSeparation(mHackerDeviceDM->mStereoHandle, G->dm_separation);
				}
				if (mHackerDeviceDM->mDMMappedConvergence != G->dm_convergence) {
					LogDebug("Setting nvapi convergence - %f \n", G->dm_convergence);
					NvAPIOverride();
					NvAPI_Stereo_SetConvergence(mHackerDeviceDM->mStereoHandle, G->dm_convergence);
				}
			}

			mHackerDeviceDM->mDMMappedConvergence = G->dm_convergence;
			mHackerDeviceDM->mDMMappedNearestW = mHackerDeviceDM->nearest_w;
			mHackerDeviceDM->mDMMappedSeparation = G->dm_separation;
			return;
		}
		
		D3D11_MAPPED_SUBRESOURCE mapping;
		/*if (mHackerDeviceDM->mDMMappedSeparation != G->dm_separation)
		{
			G->dm_final_separation = G->dm_eye_separation * G->dm_separation * 0.01f;
			per_draw_params left;
			left.final_separation = -G->dm_final_separation;
			left.eye = 0;
			left.transform_applied = 1.0f;

			per_draw_params right;
			right.final_separation = G->dm_final_separation;
			right.eye = 1;
			right.transform_applied = 1.0f;

			per_draw_params left_mono;
			left_mono.final_separation = -G->dm_final_separation;
			left_mono.eye = 0;
			left_mono.transform_applied = 0.0f;

			per_draw_params right_mono;
			right_mono.final_separation = G->dm_final_separation;
			right_mono.eye = 1;
			right_mono.transform_applied = 0.0f;

			mHackerDeviceDM->GetPassThroughOrigContext1()->Map(mHackerDeviceDM->left_buf, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapping);
			memcpy(mapping.pData, &left, sizeof(per_draw_params));
			mHackerDeviceDM->GetPassThroughOrigContext1()->Unmap(mHackerDeviceDM->left_buf, 0);

			mHackerDeviceDM->GetPassThroughOrigContext1()->Map(mHackerDeviceDM->right_buf, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapping);
			memcpy(mapping.pData, &right, sizeof(per_draw_params));
			mHackerDeviceDM->GetPassThroughOrigContext1()->Unmap(mHackerDeviceDM->right_buf, 0);

			mHackerDeviceDM->GetPassThroughOrigContext1()->Map(mHackerDeviceDM->mono_left_buf, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapping);
			memcpy(mapping.pData, &left_mono, sizeof(per_draw_params));
			mHackerDeviceDM->GetPassThroughOrigContext1()->Unmap(mHackerDeviceDM->mono_left_buf, 0);

			mHackerDeviceDM->GetPassThroughOrigContext1()->Map(mHackerDeviceDM->mono_right_buf, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapping);
			memcpy(mapping.pData, &right_mono, sizeof(per_draw_params));
			mHackerDeviceDM->GetPassThroughOrigContext1()->Unmap(mHackerDeviceDM->mono_right_buf, 0);

			mHackerDeviceDM->mDMMappedSeparation = G->dm_separation;

		}*/

		if ((mHackerDeviceDM->mDMMappedSeparation != G->dm_separation) || (mHackerDeviceDM->mDMMappedConvergence != G->dm_convergence) || (mHackerDeviceDM->mDMMappedNearestW != mHackerDeviceDM->nearest_w))
		{
			mHackerDeviceDM->mono_cb_dirty = true;
			mHackerDeviceDM->lastUpdatedBuf = mHackerDeviceDM->buffers_staging;
			if (G->dm_game_3dvision_fix)
			{
				if (mHackerDeviceDM->mDMMappedSeparation != G->dm_separation) {
					NvAPIOverride();
					NvAPI_Stereo_SetSeparation(mHackerDeviceDM->mStereoHandle, G->dm_separation);
				}
				if (mHackerDeviceDM->mDMMappedConvergence != G->dm_convergence) {
					NvAPIOverride();
					NvAPI_Stereo_SetConvergence(mHackerDeviceDM->mStereoHandle, G->dm_convergence);
				}
			}

			mHackerDeviceDM->mDMMappedConvergence = G->dm_convergence;
			mHackerDeviceDM->mDMMappedNearestW = mHackerDeviceDM->nearest_w;
			mHackerDeviceDM->mDMMappedSeparation = G->dm_separation;

			float nearest = min((G->dm_final_separation * (mHackerDeviceDM->nearest_w - G->dm_convergence) / mHackerDeviceDM->nearest_w), G->dm_hud_depth_max_offset_in);

			mHackerDeviceDM->leftData.separation = -G->dm_final_separation;
			mHackerDeviceDM->leftData.convergence = G->dm_convergence;
			//mHackerDeviceDM->leftData.eye = 0;
			//mHackerDeviceDM->leftData.transform = 1.0f;
			mHackerDeviceDM->leftData.nearest_offset = -nearest;
			mHackerDeviceDM->leftData.nearest_w = mHackerDeviceDM->nearest_w;
			mHackerDeviceDM->leftData.rawSeparation = -G->dm_separation * 0.01f;
			/*left._separation = G->dm_final_separation;
			left._convergence = G->dm_convergence;
			left._eye = 1;
			left._transform = 1.0f;
			left._nearest = nearest;
			left._rawSeparation = G->dm_separation * 0.01f;*/

			mHackerDeviceDM->rightData.separation = G->dm_final_separation;
			mHackerDeviceDM->rightData.convergence = G->dm_convergence;
			//mHackerDeviceDM->rightData.eye = 1;
			//mHackerDeviceDM->rightData.transform = 1.0f;
			mHackerDeviceDM->rightData.nearest_offset = nearest;
			mHackerDeviceDM->rightData.nearest_w = mHackerDeviceDM->nearest_w;
			mHackerDeviceDM->rightData.rawSeparation = G->dm_separation * 0.01f;
			/*right._separation = -G->dm_final_separation;
			right._convergence = G->dm_convergence;
			right._eye = 0;
			right._transform = 1.0f;
			right._nearest = -nearest;
			right._rawSeparation = -G->dm_separation * 0.01f;*/

			mHackerDeviceDM->leftMonoData.separation = -G->dm_final_separation;
			mHackerDeviceDM->leftMonoData.convergence = G->dm_convergence;
			//mHackerDeviceDM->leftMonoData.eye = 0;
			//mHackerDeviceDM->leftMonoData.transform = 0.0f;
			mHackerDeviceDM->leftMonoData.nearest_offset = -nearest;
			mHackerDeviceDM->leftMonoData.nearest_w = mHackerDeviceDM->nearest_w;
			mHackerDeviceDM->leftMonoData.rawSeparation = -G->dm_separation * 0.01f;
			/*left_mono._separation = G->dm_final_separation;
			left_mono._convergence = G->dm_convergence;
			left_mono._eye = 1;
			left_mono._transform = 0.0f;
			left_mono._nearest = nearest;
			left_mono._rawSeparation = G->dm_separation * 0.01f;*/

			mHackerDeviceDM->rightMonoData.separation = G->dm_final_separation;
			mHackerDeviceDM->rightMonoData.convergence = G->dm_convergence;
			//mHackerDeviceDM->rightMonoData.eye = 1;
			//mHackerDeviceDM->rightMonoData.transform = 0.0f;
			mHackerDeviceDM->rightMonoData.nearest_offset = nearest;
			mHackerDeviceDM->rightMonoData.nearest_w = mHackerDeviceDM->nearest_w;
			mHackerDeviceDM->rightMonoData.rawSeparation = G->dm_separation * 0.01f;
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
template<class HackerDevice, class HackerContext, class SwapChain, class Overlay>
void HackerSwapChain::RunFrameActions()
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
	if (mOverlay && !G->suppress_overlay)
		reinterpret_cast<Overlay*>(mOverlay)->DrawOverlay();
	G->suppress_overlay = false;

	reinterpret_cast<SwapChain*>(this)->FrameActions();

	//if (G->gForceStereo == 2)
		//mHackerContextDM->GetActualPassThroughOrigContext1()->GSSetShader(pBoundGeometryShader, nullptr, 0);

	// This must happen on the same side of the config and shader reloads
	// to ensure the config reload can't clear messages from the shader
	// reload. It doesn't really matter which side we do it on at the
	// moment, but let's do it last, because logically it makes sense to be
	// incremented when we call the original present call:
	G->frame_no++;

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
	ID3D11VertexShader *save_vertex = nullptr;
	ID3D11PixelShader *save_pixel = nullptr;
	UINT num_saved_viewports = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
	D3D11_VIEWPORT saved_viewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
	D3D11_PRIMITIVE_TOPOLOGY save_topology;
	ID3D11BlendState *pSavedBS;
	float savedBlendFactor[4];
	UINT savedSampleMask;
	ID3D11Buffer* savedBuffers[3];

	mHackerContextDM->GetActualPassThroughOrigContext1()->PSGetConstantBuffers(11, 3, savedBuffers);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSGetShaderResources(110, 1, &save_tex);
	mHackerContextDM->GetActualPassThroughOrigContext1()->RSGetViewports(&num_saved_viewports, saved_viewports);
	mHackerContextDM->GetActualPassThroughOrigContext1()->VSGetShader(&save_vertex, nullptr, nullptr);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSGetShader(&save_pixel, nullptr, nullptr);
	mHackerContextDM->GetActualPassThroughOrigContext1()->IAGetPrimitiveTopology(&save_topology);
	mHackerContextDM->GetActualPassThroughOrigContext1()->OMGetBlendState(&pSavedBS, savedBlendFactor, &savedSampleMask);
	
	mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetBlendState(nullptr, nullptr, 0xffffffff);
	mHackerContextDM->GetActualPassThroughOrigContext1()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

	mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetState(nullptr);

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
	mHackerDeviceDM->depth_buffer->GetDepthBufferSRV(&depth_buffer_srv);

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
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShader(mHackerDeviceDM->mNearestWPS, nullptr, 0);
	ID3D11RenderTargetView* rtvs[1] = { mHackerDeviceDM->auto_convergence_rtv };
	ID3D11UnorderedAccessView* uavs[1] = { mHackerDeviceDM->depth_input_uav };
	mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargetsAndUnorderedAccessViews(1, rtvs, nullptr, 1, 1, uavs, nullptr);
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

	mHackerContextDM->GetActualPassThroughOrigContext1()->CopyResource(mHackerDeviceDM->auto_convergence_staging_buf, mHackerDeviceDM->auto_convergence_buf);

	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &save_tex);
	mHackerContextDM->GetActualPassThroughOrigContext1()->VSSetShader(save_vertex, nullptr, 0);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShader(save_pixel, nullptr, 0);
	mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(num_saved_viewports, saved_viewports);
	mHackerContextDM->GetActualPassThroughOrigContext1()->IASetPrimitiveTopology(save_topology);
	mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetBlendState(pSavedBS, savedBlendFactor, savedSampleMask);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetConstantBuffers(11, 3, savedBuffers);

	ID3D11RasterizerState* savedRSState = nullptr;
	if (mHackerContextDM->mHackerRasterizerState)
		savedRSState = mHackerContextDM->mHackerRasterizerState->mOrigRasterizerState;
	mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetState(savedRSState);

	if (savedBuffers[0])
		savedBuffers[0]->Release();

	if (savedBuffers[1])
		savedBuffers[1]->Release();

	if (savedBuffers[2])
		savedBuffers[2]->Release();

	if (save_vertex)
		save_vertex->Release();

	if (save_pixel)
		save_pixel->Release();

	if (pSavedBS)
		pSavedBS->Release();

	if (save_tex)
		save_tex->Release();
}

void HackerSwapChainDirectMode::Autoconvergence()
{
	if ((G->dm_auto_convergence > 0 || G->dm_nearest_w) && mHackerDeviceDM->afrSpecific)
	{
		if (G->dm_auto_convergence_uav_buffer_updates)
		{
			if (G->dm_auto_convergence > 0)
			{
				D3D11_MAPPED_SUBRESOURCE mapping;
				LogDebug("  Auto Convergence ...\n");
				HRESULT hr = mHackerContextDM->GetActualPassThroughOrigContext1()->Map(mHackerDeviceDM->auto_convergence_uav_staging_buf, 0, D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &mapping);
				if (FAILED(hr)) {
					if (hr == DXGI_ERROR_WAS_STILL_DRAWING)
						LogDebug("  Auto Convergence Transfer in progress...\n");
					else
						LogDebug("  Auto Convergence Mapping Unknown error : 0x%x\n", hr);
					if (mHackerDeviceDM->depth_buffer != nullptr && mHackerDeviceDM->matrix_copied_buffer != nullptr)
						AutoconvergenceUAV();
				}
				else
				{
					stereoParams params = ((stereoParams*)mapping.pData)[0];
					G->dm_convergence = params.convergence;
					mHackerDeviceDM->nearest_w = params.nearest_w;
					mHackerContextDM->GetActualPassThroughOrigContext1()->Unmap(mHackerDeviceDM->auto_convergence_uav_staging_buf, 0);
					if (mHackerDeviceDM->depth_buffer != nullptr && mHackerDeviceDM->matrix_copied_buffer != nullptr)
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
				//nearestw
			}
		}
		else {
			D3D11_MAPPED_SUBRESOURCE mapping;
			LogDebug("  Nearest W ...\n");
			if (mHackerDeviceDM->depth_buffer != nullptr && mHackerDeviceDM->matrix_copied_buffer != nullptr)
			{
				if (mHackerDeviceDM->staging)
				{
					HRESULT hr = mHackerContextDM->GetActualPassThroughOrigContext1()->Map(mHackerDeviceDM->auto_convergence_staging_buf, 0, D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &mapping);
					if (FAILED(hr)) {
						if (hr == DXGI_ERROR_WAS_STILL_DRAWING)
							LogDebug("  Nearest W Transfer in progress...\n");
						else
							LogDebug("  Nearest W Mapping Unknown error : 0x%x\n", hr);
						if (G->dm_auto_convergence) {
							float time = ((float)(GetTickCount() - G->ticks_at_launch) / 1000.0f);
							G->dm_convergence = auto_convergence(mHackerDeviceDM, mHackerDeviceDM->new_convergence, mHackerDeviceDM->new_convergence - G->dm_convergence, mHackerDeviceDM->scale, time);
							mHackerDeviceDM->prev_time = time;
						}
					}
					else
					{
						float nearest_w = ((float*)mapping.pData)[0];
						float scale = ((float*)mapping.pData)[1];
						mHackerContextDM->GetActualPassThroughOrigContext1()->Unmap(mHackerDeviceDM->auto_convergence_staging_buf, 0);
						if (G->dm_auto_convergence)
						{
							float time = ((float)(GetTickCount() - G->ticks_at_launch) / 1000.0f);
							G->dm_convergence = auto_convergence(mHackerDeviceDM, nearest_w, scale, time);
							LogDebug("  Autoconvergence, nearest_w - %f, scale - %f, conv - %f, judder - %i \n", nearest_w, scale, G->dm_convergence, mHackerDeviceDM->judder);
							mHackerDeviceDM->prev_time = time;
						}
						else
							mHackerDeviceDM->nearest_w = nearest_w;

						NearestW();
					}
				}
				else
				{
					mHackerDeviceDM->staging = true;
					NearestW();
				}
			}
			else if (mHackerDeviceDM->staging)
			{
				if (G->dm_auto_convergence)
				{
					float time = ((float)(GetTickCount() - G->ticks_at_launch) / 1000.0f);
					G->dm_convergence = auto_convergence(mHackerDeviceDM, mHackerDeviceDM->new_convergence, mHackerDeviceDM->new_convergence - G->dm_convergence, mHackerDeviceDM->scale, time);
					mHackerDeviceDM->prev_time = time;
				}

			}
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
	HackerSwapChain::Delete();
	ReleaseFakeBackBufferResources();
	ReleaseRealBackBufferResources();
	if (mFakeSwapChain1) {
		mFakeSwapChain1->Release();
		mHackerDeviceDM->migotoResourceCount--;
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
	ID3D11ShaderResourceView* save_tex = nullptr;
	ID3D11VertexShader* save_vertex = nullptr;
	ID3D11PixelShader* save_pixel = nullptr;
	UINT num_saved_viewports = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
	D3D11_VIEWPORT saved_viewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
	D3D11_PRIMITIVE_TOPOLOGY save_topology;
	ID3D11BlendState* pSavedBS;
	float savedBlendFactor[4];
	UINT savedSampleMask;
	ID3D11Buffer* savedBuffers[3];

	ID3D11ComputeShader* saved_compute = nullptr;
	ID3D11UnorderedAccessView* saved_uav_cs = nullptr;

	ID3D11ClassInstance* instances[256];
	UINT numInstances = 0;
	if (G->dm_auto_convergence_compute)
	{
		mHackerContextDM->GetActualPassThroughOrigContext1()->CSGetShader(&saved_compute, instances, &numInstances);
		mHackerContextDM->GetActualPassThroughOrigContext1()->CSGetUnorderedAccessViews(7, 1, &saved_uav_cs);
	}

	mHackerContextDM->GetActualPassThroughOrigContext1()->PSGetConstantBuffers(10, 3, savedBuffers);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSGetShaderResources(110, 1, &save_tex);
	mHackerContextDM->GetActualPassThroughOrigContext1()->RSGetViewports(&num_saved_viewports, saved_viewports);
	mHackerContextDM->GetActualPassThroughOrigContext1()->VSGetShader(&save_vertex, nullptr, nullptr);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSGetShader(&save_pixel, nullptr, nullptr);
	mHackerContextDM->GetActualPassThroughOrigContext1()->IAGetPrimitiveTopology(&save_topology);
	mHackerContextDM->GetActualPassThroughOrigContext1()->OMGetBlendState(&pSavedBS, savedBlendFactor, &savedSampleMask);

	mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetBlendState(nullptr, nullptr, 0xffffffff);
	mHackerContextDM->GetActualPassThroughOrigContext1()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
	mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetState(nullptr);

	auto_convergence_uav_cpu params;
	mHackerDeviceDM->_depthFunc = mHackerDeviceDM->depth_buffer->depth_func();
	params.depth_buffer_func = mHackerDeviceDM->_depthFunc;
	params.raw_separation = G->dm_separation * 0.01f;
	params.final_separation = params.raw_separation * G->dm_eye_separation;
	params.time = ((float)(GetTickCount() - G->ticks_at_launch) / 1000.0f);

	D3D11_MAPPED_SUBRESOURCE mapping;
	mHackerContextDM->GetActualPassThroughOrigContext1()->Map(mHackerDeviceDM->auto_convergence_uav_cpu_buf, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapping);
	memcpy(mapping.pData, &params, sizeof(auto_convergence_uav_cpu));
	mHackerContextDM->GetActualPassThroughOrigContext1()->Unmap(mHackerDeviceDM->auto_convergence_uav_cpu_buf, 0);

	mHackerContextDM->GetActualPassThroughOrigContext1()->VSSetShader(mHackerDeviceDM->mFullscreenQuadVS, nullptr, 0);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShader(mHackerDeviceDM->mAutoConvergenceDownscale, nullptr, 0);

	ID3D11ShaderResourceView* depth_buffer_srv = nullptr;
	mHackerDeviceDM->depth_buffer->GetDepthBufferSRV(&depth_buffer_srv);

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
		ID3D11UnorderedAccessView* uavs[2] = { mHackerDeviceDM->auto_convergence_uav, mHackerDeviceDM->auto_convergence_uav_gpu_uav };
		mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargetsAndUnorderedAccessViews(0, nullptr, nullptr, 0, 2, uavs, nullptr);
		//mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale128_srv);
		mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetUnorderedAccessViews(7, 1, &mHackerDeviceDM->auto_convergence_cs_uav, nullptr);
		if (mHackerDeviceDM->_depthFunc == D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER || mHackerDeviceDM->_depthFunc == D3D11_COMPARISON_FUNC::D3D11_COMPARISON_GREATER_EQUAL) {

			mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetShader(mHackerDeviceDM->mAutoConvergenceUAVMaxCS_32_16, nullptr, 0);
			mHackerContextDM->GetActualPassThroughOrigContext1()->Dispatch(4, 4, 1);
			mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetShader(mHackerDeviceDM->mAutoConvergenceUAVMaxCS_4_2, nullptr, 0);
			mHackerContextDM->GetActualPassThroughOrigContext1()->Dispatch(1, 1, 1);
		}
		else {
			mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetShader(mHackerDeviceDM->mAutoConvergenceUAVMinCS_32_16, nullptr, 0);
			mHackerContextDM->GetActualPassThroughOrigContext1()->Dispatch(4, 4, 1);
			mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetShader(mHackerDeviceDM->mAutoConvergenceUAVMinCS_4_2, nullptr, 0);
			mHackerContextDM->GetActualPassThroughOrigContext1()->Dispatch(1, 1, 1);
		}
	//	else
		//	mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetShader(mHackerDeviceDM->mAutoConvergenceUAVMinCS, nullptr, 0);
		

		mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetShader(saved_compute, instances, numInstances);
		mHackerContextDM->GetActualPassThroughOrigContext1()->CSSetUnorderedAccessViews(7, 1, &saved_uav_cs, (UINT*)mHackerContextDM->uav_initial_counts.data());

		//mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(110, 1, &mHackerDeviceDM->auto_convergence_downscale128_srv);

		if (saved_compute)
			saved_compute->Release();
		if (saved_uav_cs)
			saved_uav_cs->Release();
		for (UINT i = 0; i < numInstances; i++) {
			if (instances[i])
				instances[i]->Release();
		}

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
		ID3D11UnorderedAccessView* uavs[2] = { mHackerDeviceDM->auto_convergence_uav, mHackerDeviceDM->auto_convergence_uav_gpu_uav };
		mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetRenderTargetsAndUnorderedAccessViews(0, nullptr, nullptr, 0, 2, uavs, nullptr);
	}

	vp.Height = 1;
	vp.Width = 1;
	mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(1, &vp);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShader(mHackerDeviceDM->mAutoConvergenceUAV, nullptr, 0);	

	mHackerContextDM->GetActualPassThroughOrigContext1()->Draw(4, 0);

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
	mHackerContextDM->GetActualPassThroughOrigContext1()->VSSetShader(save_vertex, nullptr, 0);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShader(save_pixel, nullptr, 0);
	mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(num_saved_viewports, saved_viewports);
	mHackerContextDM->GetActualPassThroughOrigContext1()->IASetPrimitiveTopology(save_topology);
	mHackerContextDM->GetActualPassThroughOrigContext1()->OMSetBlendState(pSavedBS, savedBlendFactor, savedSampleMask);
	mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetConstantBuffers(10, 3, savedBuffers);

	ID3D11RasterizerState* savedRSState = nullptr;
	if (mHackerContextDM->mHackerRasterizerState)
		savedRSState = mHackerContextDM->mHackerRasterizerState->mOrigRasterizerState;
	mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetState(savedRSState);

	if (savedBuffers[0])
		savedBuffers[0]->Release();

	if (savedBuffers[1])
		savedBuffers[1]->Release();

	if (savedBuffers[2])
		savedBuffers[2]->Release();

	if (save_vertex)
		save_vertex->Release();

	if (save_pixel)
		save_pixel->Release();

	if (pSavedBS)
		pSavedBS->Release();

	if (save_tex)
		save_tex->Release();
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
	if (G->gDirectMode >= 2 && mUAV)
	{
		hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateUnorderedAccessView(mHackerDeviceDM->mRealBackBuffer, nullptr, &mHackerDeviceDM->mRealBackBufferUnorderedAccessView);
		if (FAILED(hr)) {
			mUAV = false;
			LogDebug(" failed to create mBackBufferUnorderedAccessView : %i, mUAV : %i \n", hr, mUAV);
		}
		else {
			mHackerDeviceDM->migotoResourceCount++;
			return;
		}
	}
	hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateRenderTargetView(mHackerDeviceDM->mRealBackBuffer, nullptr, &mHackerDeviceDM->mRealBackBufferRenderTargetView);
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
	if (mHackerDeviceDM->mRealBackBufferRenderTargetView)
	{
		mHackerDeviceDM->mRealBackBufferRenderTargetView->Release();
		mHackerDeviceDM->mRealBackBufferRenderTargetView = nullptr;
		mHackerDeviceDM->migotoResourceCount--;
	}
	if (mHackerDeviceDM->mRealBackBufferUnorderedAccessView) {
		mHackerDeviceDM->mRealBackBufferUnorderedAccessView->Release();
		mHackerDeviceDM->mRealBackBufferUnorderedAccessView = nullptr;
		mHackerDeviceDM->migotoResourceCount--;
	}
}

void HackerSwapChainDirectMode::ReleaseFakeBackBufferResources()
{
	if (mHackerDeviceDM->mFakeBackBufferShaderResourceViewLeft)
	{
		mHackerDeviceDM->mFakeBackBufferShaderResourceViewLeft->Release();
		mHackerDeviceDM->mFakeBackBufferShaderResourceViewLeft = nullptr;
		mHackerDeviceDM->migotoResourceCount--;
	}
	if (mHackerDeviceDM->mFakeBackBufferShaderResourceViewRight) {
		mHackerDeviceDM->mFakeBackBufferShaderResourceViewRight->Release();
		mHackerDeviceDM->mFakeBackBufferShaderResourceViewRight = nullptr;
		mHackerDeviceDM->migotoResourceCount--;
	}
	if (mHackerDeviceDM->mFakeBackBufferShaderResourceView) {
		mHackerDeviceDM->mFakeBackBufferShaderResourceView->Release();
		mHackerDeviceDM->mFakeBackBufferShaderResourceView = nullptr;
		mHackerDeviceDM->migotoResourceCount--;
	}
	if (mHackerDeviceDM->mFakeBackBufferRTVLeft)
	{
		mHackerDeviceDM->mFakeBackBufferRTVLeft->Release();
		mHackerDeviceDM->mFakeBackBufferRTVLeft = nullptr;
		mHackerDeviceDM->migotoResourceCount--;
	}
	if (mHackerDeviceDM->mFakeBackBufferRTVRight) {
		mHackerDeviceDM->mFakeBackBufferRTVRight->Release();
		mHackerDeviceDM->mFakeBackBufferRTVRight = nullptr;
		mHackerDeviceDM->migotoResourceCount--;
	}
	for (UINT i = 0; i < mHackerBackBuffers.size(); i++)
		mHackerBackBuffers[i]->ReleaseBackBuffer();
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

	HRESULT hr = mOrigSwapChain1->QueryInterface(riid, ppvObject);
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

	IUnknown* unk_this;
	HRESULT hr_this = mOrigSwapChain1->QueryInterface(__uuidof(IUnknown), (void**)&unk_this);

	IUnknown* unk_ppvObject;
	HRESULT hr_ppvObject = reinterpret_cast<IUnknown*>(*ppvObject)->QueryInterface(__uuidof(IUnknown), (void**)&unk_ppvObject);

	if (SUCCEEDED(hr_this) && SUCCEEDED(hr_ppvObject))
	{
		// For an actual case of this->QueryInterface(this), just return our HackerSwapChain object.
		if (unk_this == unk_ppvObject)
			*ppvObject = this;

		unk_this->Release();
		unk_ppvObject->Release();

		LogInfo("  return HackerSwapChain(%s@%p) wrapper of %p\n", type_name(this), this, mOrigSwapChain1);
		return hr;
	}

	LogInfo("  returns result = %x for %p\n", hr, ppvObject);
	return hr;
}

STDMETHODIMP_(ULONG) HackerSwapChain::AddRef(THIS)
{
	ULONG ulRef = mOrigSwapChain1->AddRef();
	LogInfo("HackerSwapChain::AddRef(%s@%p), counter=%d, this=%p\n", type_name(this), this, ulRef, this);
	return ulRef;
}

STDMETHODIMP_(ULONG) HackerSwapChain::Release(THIS)
{
	ULONG ulRef = mOrigSwapChain1->Release();
	LogInfo("HackerSwapChain::Release(%s@%p), counter=%d, this=%p\n", type_name(this), this, ulRef, this);

	if (ulRef <= 0)
	{
		Delete();

		if (mOverlay)
			delete reinterpret_cast<Overlay*>(mOverlay);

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

	HRESULT hr = mOrigSwapChain1->SetPrivateData(Name, DataSize, pData);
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

	HRESULT hr = mOrigSwapChain1->SetPrivateDataInterface(Name, pUnknown);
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

	HRESULT hr = mOrigSwapChain1->GetPrivateData(Name, pDataSize, pData);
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

	HRESULT hr = mOrigSwapChain1->GetParent(riid, ppParent);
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

	HRESULT hr = mOrigSwapChain1->GetDevice(riid, ppDevice);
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
		RunFrameActions<HackerDevice, HackerContext, HackerSwapChain, Overlay>();
		if (profiling)
			Profiling::end(&profiling_state, &Profiling::present_overhead);
	}

	HRESULT hr = mOrigSwapChain1->Present(SyncInterval, Flags);
	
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

	HRESULT hr = mOrigSwapChain1->GetBuffer(Buffer, riid, ppSurface);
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
		if (G->SCREEN_FULLSCREEN == 2) {
			// We install this hook on demand to avoid any possible
			// issues with hooking the call when we don't need it.
			// Unconfirmed, but possibly related to:
			// https://forums.geforce.com/default/topic/685657/3d-vision/3dmigoto-now-open-source-/post/4801159/#4801159
			InstallWindowPosHooks();
		}

		Fullscreen = true;
		LogInfo("->Fullscreen forced = %d\n", Fullscreen);
	}

	//if (pTarget)	
	//	hr = mOrigSwapChain1->SetFullscreenState(Fullscreen, pTarget->m_pOutput);
	//else
	//	hr = mOrigSwapChain1->SetFullscreenState(Fullscreen, 0);

	if (Fullscreen)
		last_fullscreen_swap_chain = mOrigSwapChain1;
	//WINDOWINFO info;
	//real_GetWindowInfo(G->hWnd, &info);
	//LogInfo("before style - %i, styleex - %i , x - %i, y - %i\n", info.dwStyle, info.dwExStyle, info.rcWindow.left, info.rcWindow.top);
	HRESULT hr = mOrigSwapChain1->SetFullscreenState(Fullscreen, pTarget);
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
	//HRESULT hr = mOrigSwapChain1->GetFullscreenState(pFullscreen, &origOutput);
	//if (hr == S_OK)
	//{
	//	*ppTarget = IDXGIOutput::GetDirectOutput(origOutput);
	//	if (pFullscreen) LogInfo("  returns Fullscreen = %d\n", *pFullscreen);
	//	if (ppTarget) LogInfo("  returns target IDXGIOutput = %x, wrapper = %x\n", origOutput, *ppTarget);
	//}

	HRESULT hr = mOrigSwapChain1->GetFullscreenState(pFullscreen, ppTarget);
	LogDebug("  returns fullscreen - %i, target = %p, result = %x\n", pFullscreen ? *pFullscreen : 0, ppTarget ? *ppTarget : 0 , hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::GetDesc(THIS_
	/* [annotation][out] */
	_Out_  DXGI_SWAP_CHAIN_DESC *pDesc)
{
	LogDebug("HackerSwapChain::GetDesc(%s@%p) called\n", type_name(this), this);

	HRESULT hr = mOrigSwapChain1->GetDesc(pDesc);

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
	HRESULT hr = mOrigSwapChain1->ResizeBuffers(BufferCount, Width, Height, NewFormat, SwapChainFlags); 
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
	ForceDisplayMode(&new_desc);

	HRESULT hr = mOrigSwapChain1->ResizeTarget(&new_desc);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::GetContainingOutput(THIS_
	/* [annotation][out] */
	_Out_  IDXGIOutput **ppOutput)
{
	LogInfo("HackerSwapChain::GetContainingOutput(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain1->GetContainingOutput(ppOutput);
	LogInfo("  returns result = %#x\n", hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::GetFrameStatistics(THIS_
	/* [annotation][out] */
	_Out_  DXGI_FRAME_STATISTICS *pStats)
{
	LogInfo("HackerSwapChain::GetFrameStatistics(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain1->GetFrameStatistics(pStats);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::GetLastPresentCount(THIS_
	/* [annotation][out] */
	_Out_  UINT *pLastPresentCount)
{
	LogInfo("HackerSwapChain::GetLastPresentCount(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain1->GetLastPresentCount(pLastPresentCount);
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

	HRESULT hr = mOrigSwapChain1->GetDesc1(pDesc);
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

	HRESULT hr = mOrigSwapChain1->GetFullscreenDesc(pDesc);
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
	HRESULT hr = mOrigSwapChain1->GetHwnd(pHwnd);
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

	HRESULT hr = mOrigSwapChain1->GetCoreWindow(refiid, ppUnk);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}


// IDXGISwapChain1 requires the platform update, but will be the default
// swap chain we build whenever possible.
//
// ToDo: never seen this in action.  Setting to always log.  Once we see
// it in action and works OK, remove the gLogDebug sets, because debug log
// is too chatty for Present calls.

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
		RunFrameActions<HackerDevice, HackerContext, HackerSwapChain, Overlay>();
		if (profiling)
			Profiling::end(&profiling_state, &Profiling::present_overhead);
	}
	//G->upscaling_hooks_enabled = false;
	HRESULT hr = mOrigSwapChain1->Present1(SyncInterval, PresentFlags, pPresentParameters);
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
	BOOL ret = mOrigSwapChain1->IsTemporaryMonoSupported();
	LogInfo("  returns %d\n", ret);
	return ret;
}

STDMETHODIMP HackerSwapChain::GetRestrictToOutput(THIS_
	/* [annotation][out] */
	_Out_  IDXGIOutput **ppRestrictToOutput)
{
	LogInfo("HackerSwapChain::GetRestrictToOutput(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain1->GetRestrictToOutput(ppRestrictToOutput);
	LogInfo("  returns result = %x, handle = %p\n", hr, *ppRestrictToOutput);
	return hr;
}

STDMETHODIMP HackerSwapChain::SetBackgroundColor(THIS_
	/* [annotation][in] */
	_In_  const DXGI_RGBA *pColor)
{
	LogInfo("HackerSwapChain::SetBackgroundColor(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain1->SetBackgroundColor(pColor);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::GetBackgroundColor(THIS_
	/* [annotation][out] */
	_Out_  DXGI_RGBA *pColor)
{
	LogInfo("HackerSwapChain::GetBackgroundColor(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain1->GetBackgroundColor(pColor);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::SetRotation(THIS_
	/* [annotation][in] */
	_In_  DXGI_MODE_ROTATION Rotation)
{
	LogInfo("HackerSwapChain::SetRotation(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain1->SetRotation(Rotation);
	LogInfo("  returns result = %x\n", hr);
	return hr;
}

STDMETHODIMP HackerSwapChain::GetRotation(THIS_
	/* [annotation][out] */
	_Out_  DXGI_MODE_ROTATION *pRotation)
{
	LogInfo("HackerSwapChain::GetRotation(%s@%p) called\n", type_name(this), this);
	HRESULT hr = mOrigSwapChain1->GetRotation(pRotation);
	LogInfo("  returns result = %x\n", hr);
	return hr;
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

HackerUpscalingSwapChain::HackerUpscalingSwapChain(IDXGISwapChain1 *pSwapChain, HackerDevice *pHackerDevice, HackerContext *pHackerContext,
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
HackerUpscalingSwapChain::HackerUpscalingSwapChain(IDXGISwapChain1 * pSwapChain, HackerDevice * pHackerDevice, HackerContext * pHackerContext, DXGI_SWAP_CHAIN_DESC1 * pFakeSwapChainDesc, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC *pFakeFullscreenDesc, UINT newWidth, UINT newHeight)
	: HackerSwapChain(pSwapChain, pHackerDevice, pHackerContext),
	mFakeBackBuffer(nullptr), mFakeSwapChain1(nullptr), mActualBBWidth(0), mActualBBHeight(0)
{
	CreateRenderTarget(pFakeSwapChainDesc, pFakeFullscreenDesc);

	mActualBBWidth = newWidth;
	mActualBBHeight = newHeight;
    mActualBBFormat = pFakeSwapChainDesc->Format;

	LogDebug("mActualBBWidth - %i, mActualBBHeight - %i \n", mActualBBWidth, mActualBBHeight);
}

HackerUpscalingSwapChain::HackerUpscalingSwapChain(IDXGISwapChain1* pSwapChain, HackerDeviceDirectMode* pHackerDevice, HackerContextDirectMode* pHackerContext, DXGI_SWAP_CHAIN_DESC* pFakeSwapChainDesc, UINT newWidth, UINT newHeight)
	: HackerSwapChain(pSwapChain, pHackerDevice, pHackerContext)
	, mFakeBackBuffer(nullptr), mFakeSwapChain1(nullptr)
{
	mActualBBWidth = newWidth;
	mActualBBHeight = newHeight;
    mActualBBFormat = pFakeSwapChainDesc->BufferDesc.Format;

	LogDebug("mActualBBWidth - %i, mActualBBHeight - %i \n", mActualBBWidth, mActualBBHeight);
}

HackerUpscalingSwapChain::HackerUpscalingSwapChain(IDXGISwapChain1* pSwapChain, HackerDeviceDirectMode* pHackerDevice, HackerContextDirectMode* pHackerContext, DXGI_SWAP_CHAIN_DESC1* pFakeSwapChainDesc, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC* pFakeFullscreenDesc, UINT newWidth, UINT newHeight)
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
		hr = mOrigSwapChain1->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&back_buffer);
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

		hr = mOrigSwapChain1->GetParent(IID_PPV_ARGS(&pFactory));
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

		hr = mOrigSwapChain1->GetParent(IID_PPV_ARGS(&pFactory));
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
	hr = mOrigSwapChain1->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&back_buffer);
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
	ULONG ulRef = mOrigSwapChain1->Release();
	LogInfo("HackerSwapChain::Release(%s@%p), counter=%d, this=%p\n", type_name(this), this, ulRef, this);

	if (ulRef <= 0)
	{
		Delete();
		if (mOverlay)
			delete reinterpret_cast<Overlay*>(mOverlay);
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
	mOrigSwapChain1->GetFullscreenState(&previous_state, &target);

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
						SetWndProc(fProxyWndProc);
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
						SetWndProc(fProxyWndProc);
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

			G->GAME_WINDOW_WIDTH = G->GAME_CLIENTRECT_WIDTH + G->GAME_CLIENTRECT_LEFT + G->GAME_CLIENTRECT_RIGHT;
			G->GAME_WINDOW_HEIGHT = G->GAME_CLIENTRECT_HEIGHT + G->GAME_CLIENTRECT_TOP + G->GAME_CLIENTRECT_BOTTOM;
		}
	}
	if (G->SCREEN_UPSCALING == 2)
	{
		hr = mOrigSwapChain1->SetFullscreenState(TRUE, pTarget); // Witcher seems to require forcing the fullscreen
		fullscreen = true;
	}
	else
		hr = mOrigSwapChain1->SetFullscreenState(Fullscreen, pTarget);
	if (SUCCEEDED(hr))
	{
		if (fullscreen != previous_state)
		{
			G->GAME_WINDOW_WIDTH = G->GAME_CLIENTRECT_LEFT + G->GAME_CLIENTRECT_WIDTH + G->GAME_CLIENTRECT_RIGHT;
			G->GAME_WINDOW_HEIGHT = G->GAME_CLIENTRECT_TOP + G->GAME_CLIENTRECT_HEIGHT + G->GAME_CLIENTRECT_BOTTOM;

			InternalDimensionsSet();

			if (G->GAME_WINDOW_LEFT_PREV != G->GAME_WINDOW_LEFT || G->GAME_WINDOW_TOP_PREV != G->GAME_WINDOW_TOP || G->GAME_WINDOW_WIDTH_PREV != G->GAME_WINDOW_WIDTH || G->GAME_WINDOW_HEIGHT_PREV != G->GAME_WINDOW_HEIGHT)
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
	}
	get_tls()->upscaling_hooks_armed = true;
	LogInfo("  returns %x\n", hr);
	return hr;
}

STDMETHODIMP_(HRESULT __stdcall) HackerUpscalingSwapChain::GetFullscreenState(BOOL* pFullscreen, IDXGIOutput** ppTarget)
{
	get_tls()->upscaling_hooks_armed = false;
	HRESULT hr = HackerSwapChain::GetFullscreenState(pFullscreen, ppTarget);
	get_tls()->upscaling_hooks_armed = true;
	return hr;
}

STDMETHODIMP HackerUpscalingSwapChain::GetDesc(THIS_
	/* [annotation][out] */
	_Out_  DXGI_SWAP_CHAIN_DESC *pDesc)
{
	LogDebug("HackerUpscalingSwapChain::GetDesc(%s@%p) called\n", type_name(this), this);

	HRESULT hr = mOrigSwapChain1->GetDesc(pDesc);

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

	HRESULT hr = mOrigSwapChain1->ResizeBuffers(BufferCount, G->SCREEN_WIDTH, G->SCREEN_HEIGHT, NewFormat, SwapChainFlags);

	if (mFakeBackBuffer) // UPSCALE_MODE 0
	{
		// TODO: need to consider the new code (G->gForceStereo == 2)
		// would my stuff work this way? i guess yes. What is with the games that are not calling resize buffer
		// just try to recreate texture with new game resolution
		// should be possible without any issues (texture just like the swap chain should not be used at this time point)

		D3D11_TEXTURE2D_DESC fd;
		//mFakeBackBuffer->GetDesc(&fd);
		ID3D11Texture2D* back_buffer = nullptr;
		hr = mOrigSwapChain1->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&back_buffer);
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
		ActualOrigSwapChainWidthHeight(&actualWidth, &actualHeight, mOrigSwapChain1);
		if (heuristic_could_be_possible_resolution(actualWidth, actualHeight))
			ProcessResolution(actualWidth, actualHeight);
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
		hr = mOrigSwapChain1->ResizeTarget(&md);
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


// -----------------------------------------------------------------------------

//HackerSwapChainD3D9::HackerSwapChainD3D9(IDXGIFactory *pFactory, IDirect3DSwapChain9Ex * pSwapChain, HackerDevice * pDevice, HackerContext * pContext, UINT bufferCount, UINT width, UINT height, DXGI_FORMAT format)//, bool fullscreen, DXGI_MODE_SCALING scaling, DXGI_MODE_SCANLINE_ORDER scanlineOrdering, DXGI_RATIONAL refreshrate)
//{
//	mOrigSwapChainD3D9Ex = pSwapChain;
//
//	mHackerDeviceDM =pDevice;
//	mHackerContextDM =pContext;
//	mFactory = pFactory;
//	IDXGIAdapter *pAdaptor;
//	mFactory->EnumAdapters(0, &pAdaptor);
//	pAdaptor->EnumOutputs(0, &mOutput);
//	mBackgroundColor = DXGI_RGBA{ 0, 0, 0, 1 };
//
//	/*mDisplayModeDesc.Format = format;
//	mDisplayModeDesc.Scaling = scaling;
//	mDisplayModeDesc.ScanlineOrdering = scanlineOrdering;
//	mDisplayModeDesc.RefreshRate = refreshrate;
//	if (fullscreen)
//	{
//		mDisplayModeDesc.Height = 0;
//		mDisplayModeDesc.Width = 0;
//	}
//	else
//	{
//		mDisplayModeDesc.Height = height;
//		mDisplayModeDesc.Width = width;
//	}*/
//	
//
//	// Bump the refcounts on the device and context to make sure they can't
//	// be released as long as the swap chain is alive and we may be
//	// accessing them. We probably don't actually need to do this for the
//	// device, since the DirectX swap chain should already hold a reference
//	// to the DirectX device, but it shouldn't hurt and makes the code more
//	// semantically correct since we access the device as well. We could
//	// skip both by looking them up on demand, but that would need extra
//	// lookups in fast paths and there's no real need.
//	//
//	// The overlay also bumps these refcounts, which is technically
//	// unecessary given we now do so here, but also shouldn't hurt, and is
//	// safer in case we ever change this again and forget about it.
//
//	mHackerDeviceDM->AddRef();
//	if (mHackerContextDM) {
//		mHackerContextDM->AddRef();
//	}
//	else {
//		ID3D11DeviceContext *tmpContext = NULL;
//		// GetImmediateContext will bump the refcount for us.
//		// In the case of hooking, GetImmediateContext will not return
//		// a HackerContext, so we don't use it's return directly, but
//		// rather just use it to make GetHackerContext valid:
//		mHackerDeviceDM->GetImmediateContext(&tmpContext);
//		mHackerContextDM =mHackerDeviceDM->GetHackerContext();
//	}
//	for (UINT i = 0; i < bufferCount; i++) {
//		dm_wrap_back_buffer(i);
//	}
//
//	mHackerDeviceDM->SetHackerSwapChain(this);
//
//	SURFACE_QUEUE_DESC Desc;
//	Desc.Width = width * 2;
//	Desc.Height = height;
//	Desc.Format = format;
//	Desc.NumSurfaces = 1;
//	Desc.MetaDataSize = sizeof(UINT);
//	Desc.Flags = SURFACE_QUEUE_FLAG_SINGLE_THREADED;
//
//	CreateSurfaceQueue(&Desc, pDevice->mD3D9Device, &pDevice->m11to9Queue);
//
//	SURFACE_QUEUE_CLONE_DESC cDesc;
//	cDesc.MetaDataSize = 0;
//	cDesc.Flags = SURFACE_QUEUE_FLAG_SINGLE_THREADED;
//
//	pDevice->m11to9Queue->Clone(&cDesc, &pDevice->m9to11Queue);
//
//	// Open for m_p9to11Queue.
//	pDevice->m9to11Queue->OpenProducer(pDevice->mD3D9Device, &pDevice->mD3D9Producer);
//	pDevice->m9to11Queue->OpenConsumer(pDevice->GetPassThroughOrigDevice1(), &pDevice->mD3D11Consumer);
//
//	// Open for m_p11to9Queue.
//	pDevice->m11to9Queue->OpenProducer(pDevice->GetPassThroughOrigDevice1(), &pDevice->mD3D11Producer);
//	pDevice->m11to9Queue->OpenConsumer(pDevice->mD3D9Device, &pDevice->mD3D9Consumer);
//
//	try {
//		// Create Overlay class that will be responsible for drawing any text
//		// info over the game. Using the Hacker Device and Context we gave the game.
//		mOverlay = new OverlayD3D9(mHackerDeviceDM, mOrigSwapChainD3D9Ex);
//	}
//	catch (...) {
//		LogInfo("  *** Failed to create Overlay. Exception caught.\n");
//		mOverlay = NULL;
//	}
//
//}

// older variant, probably not needed
    //HackerSwapChainDirectModeD3D9::HackerSwapChainDirectModeD3D9(IDXGIFactory * pFactory, IDirect3DSwapChain9Ex * pSwapChain, HackerDeviceDirectMode * pDevice, HackerContextDirectMode * pContext, DXGI_SWAP_CHAIN_DESC * pDesc, UINT OrigBufferCount, UINT newWidth, UINT newHeight)


    // Create a HackerSwapChain wrap specifically for D3D9 use.
    // As a DXGISwapChain it will call Present and all other calls like a normal
    // DX11 SwapChain, but we'll route them for our use in drawing stereo to the
    // DX9 output.

HackerSwapChainDirectModeD3D9::HackerSwapChainDirectModeD3D9(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDirect3DDevice9Ex* pDevice9Ex, IDXGISwapChain1* pDX11SwapChain1, DXGI_SWAP_CHAIN_DESC* pOverrideSwapChainDesc)
    : HackerSwapChainDirectMode(pDX11SwapChain1, pDevice, pContext, pOverrideSwapChainDesc, pOverrideSwapChainDesc->BufferDesc.Width, pOverrideSwapChainDesc->BufferDesc.Height)
{
    mOrigDesc = *pOverrideSwapChainDesc;

    if (mOrigDesc.BufferDesc.Width == 0 || mOrigDesc.BufferDesc.Height == 0)
    {
        RECT rect;
        GetClientRect(G->hWnd, &rect);
        if (mOrigDesc.BufferDesc.Width == 0)
            mOrigDesc.BufferDesc.Width = rect.right - rect.left;
        if (mOrigDesc.BufferDesc.Height == 0)
            mOrigDesc.BufferDesc.Height = rect.bottom - rect.top;
    }

    HRESULT                hr;
    IDirect3DSwapChain9*   pDX9SwapChain;
    IDirect3DSwapChain9Ex* pDX9SwapChainEx;

    hr = pDevice9Ex->GetSwapChain(0, &pDX9SwapChain);
    if (FAILED(hr))
        LogInfo("  Failed to pDevice9Ex->GetSwapChain: %x\n", hr);
    hr = pDX9SwapChain->QueryInterface(__uuidof(IDirect3DSwapChain9Ex), (void**)&pDX9SwapChainEx);
    if (FAILED(hr))
        LogInfo("  Failed to QueryInterface(IDirect3DSwapChain9Ex): %x\n", hr);

    mOrigSwapChainD3D9Ex = pDX9SwapChainEx;
    mHackerDeviceDM      = pDevice;
    mHackerContextDM     = pContext;

    mBackgroundColor = DXGI_RGBA{0, 0, 0, 1};
    mDisplayMode     = mOrigDesc.BufferDesc;

    /*mDisplayModeDesc.Format = format;
	mDisplayModeDesc.Scaling = scaling;
	mDisplayModeDesc.ScanlineOrdering = scanlineOrdering;
	mDisplayModeDesc.RefreshRate = refreshrate;
	if (fullscreen)
	{
		mDisplayModeDesc.Height = 0;
		mDisplayModeDesc.Width = 0;
	}
	else
	{
		mDisplayModeDesc.Height = height;
		mDisplayModeDesc.Width = width;
	}*/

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
    {
        mHackerContextDM->AddRef();
    }
    else
    {
        ID3D11DeviceContext* tmpContext = NULL;
        // GetImmediateContext will bump the refcount for us.
        // In the case of hooking, GetImmediateContext will not return
        // a HackerContext, so we don't use it's return directly, but
        // rather just use it to make GetHackerContext valid:
        mHackerDeviceDM->GetImmediateContext(&tmpContext);
        mHackerContextDM = mHackerDeviceDM->GetHackerContext();
    }

    mHackerDeviceDM->SetHackerSwapChain(this);

    // Create shared surface queues for transferring DX11->DX9 output.
    CreateSharedResource();

    // TODO: Maybe necessary for shared surface draw? Check FrameActions
    //D3D11_RASTERIZER_DESC rsDesc = {};
    //rsDesc.ScissorEnable = false;
    //mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateRasterizerState(&rsDesc, &mHackerDeviceDM->mD3D11RSState);
    //mHackerDeviceDM->migotoResourceCount++;

    //try
    //{
    //    // Create Overlay class that will be responsible for drawing any text
    //    // info over the game. Using the Hacker Device and Context we gave the game.
    //    // TODO: Dualing overlays?  DX11 will have one too?
    //    mOverlay = new OverlayD3D9(mHackerDeviceDM, mHackerContextDM, mOrigSwapChainD3D9Ex);
    //}
    //catch (...)
    //{
    //    LogInfo("  *** Failed to create Overlay. Exception caught.\n");
    //    mOverlay = NULL;
    //}
    mOverlay = nullptr;
}

void HackerSwapChainDirectModeD3D9::DrawOverlay()
{
	reinterpret_cast<OverlayD3D9*>(mOverlay)->DrawOverlay();
}
IDirect3DSwapChain9 * HackerSwapChainDirectModeD3D9::GetOrigSwapChainD3D9()
{
	return mOrigSwapChainD3D9Ex;
}
//HRESULT HackerSwapChainDirectModeD3D9::_ResizeBuffers(UINT BufferCount, UINT Width, UINT Height, DXGI_FORMAT NewFormat, UINT SwapChainFlags)
//{
//	//return HackerSwapChain::ResizeBuffers(BufferCount, Width, Height, NewFormat, SwapChainFlags);
//	D3DPRESENT_PARAMETERS params;
//	mOrigSwapChainD3D9Ex->GetPresentParameters(&params);
//	//UINT _BufferCount = BufferCount;
//	//if (_BufferCount == 0)
//		//_BufferCount = params;// (UINT)mHackerBackBuffers.size();
//	if (BufferCount)
//		params.BackBufferCount = BufferCount;
//	params.BackBufferWidth = Width;
//	params.BackBufferHeight = Height;
//	params.BackBufferFormat = D3D9BackBufferFormat(NewFormat);// (D3DFORMAT)MFMapDXGIFormatToDX9Format(NewFormat);
//	params.Flags = D3D9PresentFlags(SwapChainFlags);
//	D3DDISPLAYMODEEX displaymode;
//	D3DDISPLAYMODEEX *pdisplaymode = nullptr;
//
//	LogInfo("  new params, Windowed=%i, BackBufferCount=%d, BackBufferWidth=%d, BackBufferHeight=%d, BackBufferFormat=%d, FullScreen_RefreshRateInHz=%d, SwapChainFlags=%d\n",
//		params.Windowed, params.BackBufferCount, params.BackBufferWidth, params.BackBufferHeight, params.BackBufferFormat, params.FullScreen_RefreshRateInHz, params.Flags);
//
//	if (!params.Windowed)
//	{
//		LogInfo("  _ResizeBuffers fullscreen \n");
//		/*mOrigSwapChainD3D9Ex->GetDisplayModeEx(&displaymode, nullptr);
//		pdisplaymode = &displaymode;
//
//		LogInfo("  current displaymode, Width=%d, Height=%d, Format=%d, RefreshRate=%d\n",
//			displaymode.Width, displaymode.Height, displaymode.Format, displaymode.RefreshRate);*/
//		pdisplaymode = &displaymode;
//
//		displaymode.Size = sizeof(D3DDISPLAYMODEEX);
//		displaymode.RefreshRate = 120;// params.FullScreen_RefreshRateInHz;
//		displaymode.ScanLineOrdering = D3DSCANLINEORDERING_PROGRESSIVE;
//		displaymode.Format = params.BackBufferFormat;
//		displaymode.Height = Height;
//		displaymode.Width = Width;
//
//		LogInfo("  new displaymode, Width=%d, Height=%d, Format=%d, RefreshRate=%d\n",
//			displaymode.Width, displaymode.Height, displaymode.Format, displaymode.RefreshRate);
//	}
//	//mHackerDeviceDM->mD3D9Device->SetRenderTarget(0, nullptr);
//	HRESULT hr = mHackerDeviceDM->mD3D9Device->ResetEx(&params, pdisplaymode);
//	if (SUCCEEDED(hr)) {
//
//		if (BufferCount)
//			mOrigDesc.BufferCount = BufferCount;
//		UINT _Width = Width;
//		UINT _Height = Height;
//		if (Width == 0 || Height == 0)
//		{
//			RECT rect;
//			GetClientRect(G->hWnd, &rect);
//			if (Width == 0)
//				_Width = rect.right - rect.left;
//			if (Height == 0)
//				_Height = rect.bottom - rect.top;
//		}
//		mOrigDesc.BufferDesc.Width = _Width;
//		mOrigDesc.BufferDesc.Height = _Height;
//		mOrigDesc.BufferDesc.Format = NewFormat;
//		mOrigDesc.Flags = SwapChainFlags;
//
//		if (BufferCount)
//			mOrigDesc1.BufferCount = BufferCount;
//		mOrigDesc1.Width = _Width;
//		mOrigDesc1.Height = _Height;
//		mOrigDesc1.Format = NewFormat;
//		mOrigDesc1.Flags = SwapChainFlags;
//
//		ReCreateSharedResource();
//
//		mHackerDeviceDM->BindD3D9();
//	}
//
//	return hr;
//}
HRESULT HackerSwapChainDirectMode::ReCreateSharedResource()
{
	//if (newWidth == mOrigDesc.BufferDesc.Width && newHeight == mOrigDesc.BufferDesc.Height && newFormat == mOrigDesc.BufferDesc.Format)
		//return D3D_OK;
	if (mHackerDeviceDM->mD3D11RTV) {
		mHackerDeviceDM->mD3D11RTV->Release();
		mHackerDeviceDM->mD3D11RTV = nullptr;
	}
	mHackerDeviceDM->mD3D9Producer->Release();
	mHackerDeviceDM->mD3D9Consumer->Release();
	mHackerDeviceDM->mD3D11Producer->Release();
	mHackerDeviceDM->mD3D11Consumer->Release();
	mHackerDeviceDM->m11to9Queue->Release();
	mHackerDeviceDM->m9to11Queue->Release();

	mHackerDeviceDM->mD3D9Producer = nullptr;
	mHackerDeviceDM->mD3D9Consumer = nullptr;
	mHackerDeviceDM->mD3D11Producer = nullptr;
	mHackerDeviceDM->mD3D11Consumer = nullptr;
	mHackerDeviceDM->m11to9Queue = nullptr;
	mHackerDeviceDM->m9to11Queue = nullptr;

	return CreateSharedResource();
}

HRESULT HackerSwapChainDirectMode::CreateSharedResource()
{
	// This shared surface description needs to be the output size and format.
	// This will be for the DX11 side, but already converted in size and format.
	// It is transferred as a single double-width surface to DX9 side.
    SURFACE_QUEUE_DESC Desc;
    Desc.Width            = mActualBBWidth * 2;
    Desc.Height           = mActualBBHeight;
    Desc.Format           =  D3D11_D3D9_BackBufferSharedSurfaceFormat(mActualBBFormat);
	Desc.NumSurfaces = 1;
	Desc.MetaDataSize = 0;// sizeof(UINT);
	Desc.Flags = SURFACE_QUEUE_FLAG_SINGLE_THREADED;
	float viewportsize[4] = { mActualBBWidth , mActualBBHeight, 0, 0 };
	mHackerDeviceDM->mD3D9Device->SetVertexShaderConstantF(0, viewportsize, 1);

	HRESULT hr = CreateSurfaceQueue(&Desc, mHackerDeviceDM->mD3D9Device, &mHackerDeviceDM->m11to9Queue);
	if (FAILED(hr))
		LogInfo("  *** Failed to CreateSurfaceQueue - %i.\n", hr);
	else
	{
		LogInfo("  *** CreateSurfaceQueue, width - %i.\n", Desc.Width);
		SURFACE_QUEUE_CLONE_DESC cDesc;
		cDesc.MetaDataSize = 0;
		cDesc.Flags = SURFACE_QUEUE_FLAG_SINGLE_THREADED;

		hr = mHackerDeviceDM->m11to9Queue->Clone(&cDesc, &mHackerDeviceDM->m9to11Queue);
		if (FAILED(hr))
			LogInfo("  *** Failed to Clone SurfaceQueue - %i.\n", hr);
		else
		{
			// Open for m_p9to11Queue.
			hr = mHackerDeviceDM->m9to11Queue->OpenProducer(mHackerDeviceDM->mD3D9Device, &mHackerDeviceDM->mD3D9Producer);
			if (FAILED(hr))
				LogInfo("  *** Failed to D3D9 OpenProducer  - %i.\n", hr);
			hr = mHackerDeviceDM->m9to11Queue->OpenConsumer(mHackerDeviceDM->GetPassThroughOrigDevice1(), &mHackerDeviceDM->mD3D11Consumer);
			if (FAILED(hr))
				LogInfo("  *** Failed to D3D11 OpenConsumer  - %i.\n", hr);

			// Open for m_p11to9Queue.
			hr = mHackerDeviceDM->m11to9Queue->OpenProducer(mHackerDeviceDM->GetPassThroughOrigDevice1(), &mHackerDeviceDM->mD3D11Producer);
			if (FAILED(hr))
				LogInfo("  *** Failed to D3D11 OpenProducer  - %i.\n", hr);
			hr = mHackerDeviceDM->m11to9Queue->OpenConsumer(mHackerDeviceDM->mD3D9Device, &mHackerDeviceDM->mD3D9Consumer);
			if (FAILED(hr))
				LogInfo("  *** Failed to D3D9 OpenConsumer  - %i.\n", hr);

			IDirect3DTexture9* pTexture9  = nullptr;
            REFIID             textureID9 = __uuidof(IDirect3DTexture9);
			hr = mHackerDeviceDM->mD3D9Consumer->Dequeue(textureID9,
				(IUnknown**)&pTexture9,
				NULL, 0, INFINITE);
			if (FAILED(hr))
				LogInfo("  *** Failed to Dequeue D3D9  - %i.\n", hr);
			hr = mHackerDeviceDM->mD3D9Producer->Enqueue(pTexture9, nullptr,
				0,
				0);
			if (FAILED(hr))
				LogInfo("  *** Failed to Enqueue D3D9  - %i.\n", hr);
		}
	}
	return hr;
}

//void HackerSwapChainDirectModeD3D9::dm_wrap_back_buffer(UINT i, UINT Width, UINT Height)
//{
//	LogDebug("HackerSwapChain::WrapBackBuffers(%s@%p) \n", type_name(this), this);
//
//	//RECT rect;
//	//GetClientRect(G->hWnd, &rect);
//	//G->WINDOW_WIDTH = rect.right - rect.left;
//	//G->WINDOW_HEIGHT = rect.bottom - rect.top;
//	
//	HackerBackBuffer* pHackerBackBuffer = nullptr;
//	D3D11_TEXTURE2D_DESC orig_desc;
//	D3D11_TEXTURE2D_DESC new_desc;
//	orig_desc.CPUAccessFlags = 0;
//	orig_desc.Format = mOrigDesc.BufferDesc.Format;
//	/*if (mOrigDesc.BufferDesc.Height == 0)
//		new_desc.Height = G->WINDOW_HEIGHT;
//	else*/
//	orig_desc.Height = mOrigDesc.BufferDesc.Height;
//	/*if (mOrigDesc.BufferDesc.Width == 0)
//		new_desc.Width = G->WINDOW_WIDTH;
//	else*/
//	orig_desc.Width = mOrigDesc.BufferDesc.Width;
//	orig_desc.MipLevels = 1;
//	orig_desc.SampleDesc = mOrigDesc.SampleDesc;
//	orig_desc.Usage = D3D11_USAGE_DEFAULT;
//	orig_desc.ArraySize = 1;
//	orig_desc.BindFlags = D3D11_BIND_RENDER_TARGET;
//	if (mOrigDesc.Flags & DXGI_USAGE_SHADER_INPUT)
//		orig_desc.BindFlags |= D3D11_BIND_SHADER_RESOURCE;
//	orig_desc.MiscFlags = 0;
//	new_desc = orig_desc;
//
//	LogDebug(" orig_desc, width - %i, height - %i, format - %i \n", orig_desc.Width, orig_desc.Height, orig_desc.Format);
//	new_desc.Width = Width;
//	new_desc.Height = Height;
//	new_desc.ArraySize = 2;
//	new_desc.BindFlags |= D3D11_BIND_SHADER_RESOURCE;
//
//	HRESULT hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateTexture2D(&new_desc, nullptr, &mFakeBackBuffer);
//	if (FAILED(hr))
//		LogDebug(" failed to create fake back buffer \n");
//	else
//		mHackerDeviceDM->migotoResourceCount++;
//
//	pHackerBackBuffer = new HackerBackBuffer(mFakeBackBuffer, mHackerDeviceDM, &orig_desc, &new_desc);
//	if (i == 0)
//	{
//		//IDirect3DSurface9 *back_buffer = nullptr;
//		//mOrigSwapChainD3D9Ex->GetBackBuffer(i, D3DBACKBUFFER_TYPE_MONO, &back_buffer);
//		//mHackerDeviceDM->mD3D9BackBuffer = back_buffer;	
//		hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateShaderResourceView(mFakeBackBuffer, nullptr, &mHackerDeviceDM->mFakeBackBufferShaderResourceView);
//		if (FAILED(hr))
//			LogDebug(" error creating back buffer shader resource view : %i \n", hr);
//		else
//			mHackerDeviceDM->migotoResourceCount++;
//		//back_buffer->Release();
//	}
//	mHackerBackBuffers.push_back(pHackerBackBuffer);
//}


//HackerSwapChainDirectModeD3D9::HackerSwapChainDirectModeD3D9(IDXGIFactory *pFactory, IDirect3DSwapChain9Ex *pSwapChain, HackerDeviceDirectMode *pDevice, HackerContextDirectMode *pContext, DXGI_SWAP_CHAIN_DESC1 *pDesc, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC *pFullscreenDesc, IDXGIOutput *pRestrictToOutput, IUnknown *pWindow, UINT OrigBufferCount, UINT newWidth, UINT newHeight)
//	: HackerSwapChainDirectModeD3D9(pFactory, pSwapChain, pDevice, pContext, &desc1ToDesc(pDesc, pFullscreenDesc), OrigBufferCount, newWidth, newHeight)//pDesc->BufferCount, pDesc->Width, pDesc->Height, pDesc->Format)//, pFullscreenDesc, pFullscreenDesc ? pFullscreenDesc->Scaling : DXGI_MODE_SCALING_UNSPECIFIED, pFullscreenDesc ? pFullscreenDesc->ScanlineOrdering : DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED, pFullscreenDesc ? pFullscreenDesc->RefreshRate : DXGI_RATIONAL{ 0, 0 })
//{
//	mOrigDesc1 = *pDesc;
//	if (mOrigDesc1.Width == 0 || mOrigDesc1.Height == 0)
//	{
//		RECT rect;
//		GetClientRect(G->hWnd, &rect);
//		if (mOrigDesc1.Width == 0)
//			mOrigDesc1.Width = rect.right - rect.left;
//		if (mOrigDesc1.Height == 0)
//			mOrigDesc1.Height = rect.bottom - rect.top;
//	}
//	if (pFullscreenDesc)
//		mOrigFullScreenDesc = *pFullscreenDesc;
//	/*mOrigDesc.BufferCount = pDesc->BufferCount;
//	mOrigDesc.BufferDesc.Format = pDesc->Format;
//	mOrigDesc.BufferDesc.Height = pDesc->Height;
//	mOrigDesc.BufferDesc.Width = pDesc->Width;
//	mOrigDesc.BufferUsage = pDesc->BufferUsage;
//	mOrigDesc.Flags = pDesc->Flags;
//	mOrigDesc.OutputWindow = G->hWnd;
//	mOrigDesc.SampleDesc = pDesc->SampleDesc;
//	mOrigDesc.SwapEffect = pDesc->SwapEffect;
//	if (pFullscreenDesc)
//	{
//		mOrigFullScreenDesc = *pFullscreenDesc;
//		mOrigDesc.BufferDesc.RefreshRate = pFullscreenDesc->RefreshRate;
//		mOrigDesc.BufferDesc.ScanlineOrdering = pFullscreenDesc->ScanlineOrdering;
//		mOrigDesc.BufferDesc.Scaling = pFullscreenDesc->Scaling;
//		mOrigDesc.Windowed = pFullscreenDesc->Windowed;
//	}
//	else
//		mOrigDesc.Windowed = true;*/
//
//	mRestrictToOutput = pRestrictToOutput;
//	mCoreWindow = pWindow;
//}

//HRESULT __stdcall HackerSwapChainDirectModeD3D9::QueryInterface(REFIID riid, void ** ppvObject)
//{
//	LogInfo("HackerSwapChain::QueryInterface(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(riid).c_str());
//
//	HRESULT hr = E_NOINTERFACE;
//	if (riid == __uuidof(IDXGISwapChain) || riid == __uuidof(IDXGISwapChain1))
//	{
//		hr = D3D_OK;
//		mOrigSwapChainD3D9Ex->AddRef();
//		*ppvObject = this;
//		LogInfo("  return HackerSwapChain(%s@%p) wrapper of %p\n", type_name(this), this, mOrigSwapChainD3D9Ex);
//		return hr;
//	}
//	// For TheDivision, only upon Win10, it will request these.  Even though the object
//	// we would return is the exact same pointer in memory, it still calls into the object
//	// with a vtable entry that does not match what they expected. Somehow they decide
//	// they are on Win10, and know these APIs ought to exist.  Does not crash on Win7.
//	//
//	// Returning an E_NOINTERFACE here seems to work, but this does call into question our 
//	// entire wrapping strategy.  If the object we've wrapped is a superclass of the
//	// object they desire, the vtable is not going to match.
//	
//	if (riid == __uuidof(IDXGISwapChain2))
//	{
//		LogInfo("***  returns E_NOINTERFACE as error for IDXGISwapChain2.\n");
//		*ppvObject = NULL;
//		return hr;
//	}
//	if (riid == __uuidof(IDXGISwapChain3))
//	{
//		LogInfo("***  returns E_NOINTERFACE as error for IDXGISwapChain3.\n");
//		*ppvObject = NULL;
//		return hr;
//	}
//	if (riid == __uuidof(IDXGISwapChain4))
//	{
//		LogInfo("***  returns E_NOINTERFACE as error for IDXGISwapChain4.\n");
//		*ppvObject = NULL;
//		return hr;
//	}
//	return hr;
//}

//ULONG __stdcall HackerSwapChainDirectModeD3D9::AddRef(void)
//{
//	LogInfo("HackerSwapChainD3D9::AddRef(%s@%p) called\n", type_name(this), this);
//	return mOrigSwapChainD3D9Ex->AddRef();
//}

// TODO: Release shared surfaces, dx9 device, or destructor?
ULONG __stdcall HackerSwapChainDirectModeD3D9::Release(void)
{
	ULONG ulRef = mOrigSwapChainD3D9Ex->Release();
	LogInfo("HackerSwapChainDirectModeD3D9::Release(%s@%p), counter=%d, this=%p\n", type_name(this), this, ulRef, this);

	if (ulRef <= 0)
	{
		Delete();
		if (mOverlay)
			delete reinterpret_cast<OverlayD3D9*>(mOverlay);
		LogInfo("  counter=%d, this=%p, deleting self.\n", ulRef, this);

		delete this;
		return 0L;
	}
	return ulRef;
}

//HRESULT __stdcall HackerSwapChainDirectModeD3D9::SetPrivateData(REFGUID Name, UINT DataSize, const void * pData)
//{
//	LogInfo("HackerSwapChainD3D9::SetPrivateData(%s@%p) called\n", type_name(this), this);
//	HRESULT hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->SetPrivateData(Name, DataSize, pData);
//	LogInfo("  returns result = %x\n", hr);
//	return hr;
//}

//HRESULT __stdcall HackerSwapChainDirectModeD3D9::SetPrivateDataInterface(REFGUID Name, const IUnknown * pUnknown)
//{
//	LogInfo("HackerSwapChainD3D9::SetPrivateDataInterface(%s@%p) called\n", type_name(this), this);
//	HRESULT hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->SetPrivateDataInterface(Name, pUnknown);
//	LogInfo("  returns result = %x\n", hr);
//	return hr;
//}
//
//HRESULT __stdcall HackerSwapChainDirectModeD3D9::GetPrivateData(REFGUID Name, UINT * pDataSize, void * pData)
//{
//	LogInfo("HackerSwapChainD3D9::GetPrivateData(%s@%p) called\n", type_name(this), this);
//	HRESULT hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->GetPrivateData(Name, pDataSize, pData);
//	LogInfo("  returns result = %x\n", hr);
//	return hr;
//}

//HRESULT __stdcall HackerSwapChainDirectModeD3D9::GetParent(REFIID riid, void ** ppParent)
//{
//	LogInfo("HackerSwapChainD3D9::GetParent(%s@%p) called\n", type_name(this), this);
//	HRESULT hr = mFactory->QueryInterface(riid, ppParent);
//	LogInfo("  returns result = %x\n", hr);
//	return hr;
//}

//HRESULT __stdcall HackerSwapChainDirectModeD3D9::GetDevice(REFIID riid, void ** ppDevice)
//{
//	HRESULT hr = D3DERR_INVALIDCALL;
//	LogDebug("HackerSwapChain::GetDevice(%s@%p) called with IID: %s\n", type_name(this), this, NameFromIID(riid).c_str());
//	if (ppDevice)
//	{
//		if (riid == __uuidof(ID3D11Device) || riid == __uuidof(ID3D11Device1))
//		{
//			hr = D3D_OK;
//			mHackerDeviceDM->GetPassThroughOrigDevice1()->AddRef();
//			*ppDevice = mHackerDevice;
//		}
//		else
//			hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->QueryInterface(riid, ppDevice);
//	} 
//	LogDebug("  returns result = %x, handle = %p\n", hr, *ppDevice);
//	return hr;
//}

    // Copy the frame data from the DX11 side into the DX9 side.
    // Saves and restores GPU state to avoid breaking the game pipeline.
    // For the DX9 output, we need a double width buffer so that
    // the Left/Right shaders can output the frame.
    // TODO: Is it better to use this shader copy approach for blit from
    // DX11 shared surface to DX9 output surface, or is StretchRect better?
    // Leaving as Draw commands for now, because it might be helpful for
    // format conversions.

void HackerSwapChainDirectModeD3D9::CopyToOutput()
{
    HRESULT                   hr;
    ID3D11ShaderResourceView* saved_tex           = nullptr;
    ID3D11VertexShader*       saved_vertex        = nullptr;
    ID3D11PixelShader*        saved_pixel         = nullptr;
    ID3D11RasterizerState*    saved_rs_state      = nullptr;
    UINT                      num_saved_viewports = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    D3D11_VIEWPORT            saved_viewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
    D3D11_PRIMITIVE_TOPOLOGY  saved_topology;

    LogDebug(" gDirectMode=nvidia_dx9\n");

    OMState state = OMState(mHackerContextDM->UAVSlotCount);
    save_om_state(mHackerContextDM->GetActualPassThroughOrigContext1(), &state);
    {
        // Save current GPU state that we will break.
        // Could maybe use Overlay::Save/RestoreState
        mHackerContextDM->GetActualPassThroughOrigContext1()->RSGetViewports(&num_saved_viewports, saved_viewports);
        mHackerContextDM->GetActualPassThroughOrigContext1()->PSGetShaderResources(100, 1, &saved_tex);
        mHackerContextDM->GetActualPassThroughOrigContext1()->VSGetShader(&saved_vertex, nullptr, nullptr);
        mHackerContextDM->GetActualPassThroughOrigContext1()->PSGetShader(&saved_pixel, nullptr, nullptr);
        mHackerContextDM->GetActualPassThroughOrigContext1()->IAGetPrimitiveTopology(&saved_topology);
        mHackerContextDM->GetActualPassThroughOrigContext1()->RSGetState(&saved_rs_state);
        {
            mHackerContextDM->GetActualPassThroughOrigContext1()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

            D3D11_VIEWPORT viewport;
            viewport.Width    = mActualBBWidth * 2;
            viewport.Height   = mActualBBHeight;
            viewport.TopLeftX = 0;
            viewport.TopLeftY = 0;
            viewport.MinDepth = 0;
            viewport.MaxDepth = 1;
            mHackerDeviceDM->GetPassThroughOrigContext1()->RSSetViewports(1, &viewport);
            LogDebug("viewport.Width - %f\n", viewport.Width);
            //mHackerDeviceDM->GetPassThroughOrigContext1()->RSSetState(mHackerDeviceDM->mD3D11RSState);
            mHackerDeviceDM->GetPassThroughOrigContext1()->VSSetShader(mHackerDeviceDM->mFullscreenQuadVS, nullptr, 0);
            if (mHackerBackBuffers[0]->orig_desc.SampleDesc.Count > 1)
            {
                mHackerDeviceDM->GetPassThroughOrigContext1()->PSSetShader(mHackerDeviceDM->mArrayToDoubleWidthMSPS, nullptr, 0);
                LogDebug("mArrayToDoubleWidthMSPS\n");
            }
            else
            {
                mHackerDeviceDM->GetPassThroughOrigContext1()->PSSetShader(mHackerDeviceDM->mArrayToDoubleWidthPS, nullptr, 0);
            }

            ID3D11Texture2D*   pTexture11  = nullptr;
            REFIID             textureID11 = __uuidof(ID3D11Texture2D);

            IDirect3DTexture9* pTexture9   = nullptr;
            REFIID             textureID9  = __uuidof(IDirect3DTexture9);

            hr                             = mHackerDeviceDM->mD3D11Consumer->Dequeue(textureID11, (IUnknown**)&pTexture11, NULL, 0, INFINITE);
            if (FAILED(hr))
                LogInfo("mD3D11Consumer->Dequeue failed: %d\n", hr);

            if (!mHackerDeviceDM->mD3D11RTV)
            {
                hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateRenderTargetView(pTexture11, nullptr, &mHackerDeviceDM->mD3D11RTV);
                if (FAILED(hr))
                    LogInfo("FrameActions()->CreateRenderTargetView failed: %d\n", hr);
                mHackerDeviceDM->migotoResourceCount++;
            }

            // Draw the current stereo results into the shared pTexture11, so dx9 side will see it.
            mHackerDeviceDM->GetPassThroughOrigContext1()->OMSetRenderTargets(1, &mHackerDeviceDM->mD3D11RTV, nullptr);
            mHackerDeviceDM->GetPassThroughOrigContext1()->PSSetShaderResources(100, 1, &mHackerDeviceDM->mFakeBackBufferShaderResourceView);
            mHackerDeviceDM->GetPassThroughOrigContext1()->Draw(4, 0);

            hr = mHackerDeviceDM->mD3D11Producer->Enqueue(pTexture11, nullptr, 0, 0);
            if (FAILED(hr))
                LogInfo("mD3D11Producer->Enqueue failed: %d\n", hr);
            pTexture11->Release();

            // Get the shared surface texture from the surface queue.  It is double width and was just
            // filled by the dx11 side.
            hr = mHackerDeviceDM->mD3D9Consumer->Dequeue(textureID9, (IUnknown**)&pTexture9, NULL, 0, INFINITE);
            if (FAILED(hr))
                LogInfo("mD3D9Consumer->Dequeue failed: %d\n", hr);
            hr = mHackerDeviceDM->mD3D9Device->SetTexture(0, pTexture9);
            if (FAILED(hr))
                LogInfo("mD3D9Device->SetTexture failed: %d\n", hr);

            // Draw Left and Right eyes from that pTexture9 shared surface into 3D Vision output.
            hr = mHackerDeviceDM->mD3D9Device->BeginScene();
            if (FAILED(hr))
                LogInfo("mD3D9Device->BeginScene failed: %d\n", hr);
            {
                NvAPI_Status nvret = NvAPI_Stereo_SetActiveEye(mHackerDeviceDM->mStereoHandle, NV_STEREO_ACTIVE_EYE::NVAPI_STEREO_EYE_LEFT);
                if (nvret != NVAPI_OK)
                    LogInfo("NvAPI_Stereo_SetActiveEye left failed: %d\n", nvret);
                hr = mHackerDeviceDM->mD3D9Device->SetPixelShader(mHackerDeviceDM->mSampleLeftPS);
                if (FAILED(hr))
                    LogInfo("mD3D9Device->SetPixelShader failed: %d\n", hr);
                hr = mHackerDeviceDM->mD3D9Device->DrawPrimitive(D3DPRIMITIVETYPE::D3DPT_TRIANGLESTRIP, 0, 2);
                if (FAILED(hr))
                    LogInfo("mD3D9Device->DrawPrimitive failed: %d\n", hr);

                nvret = NvAPI_Stereo_SetActiveEye(mHackerDeviceDM->mStereoHandle, NV_STEREO_ACTIVE_EYE::NVAPI_STEREO_EYE_RIGHT);
                if (nvret != NVAPI_OK)
                    LogInfo("NvAPI_Stereo_SetActiveEye right failed: %d\n", nvret);
                hr = mHackerDeviceDM->mD3D9Device->SetPixelShader(mHackerDeviceDM->mSampleRightPS);
                if (FAILED(hr))
                    LogInfo("mD3D9Device->SetPixelShader failed: %d\n", hr);
                hr = mHackerDeviceDM->mD3D9Device->DrawPrimitive(D3DPRIMITIVETYPE::D3DPT_TRIANGLESTRIP, 0, 2);
                if (FAILED(hr))
                    LogInfo("mD3D9Device->DrawPrimitive failed: %d\n", hr);
            }
            hr = mHackerDeviceDM->mD3D9Device->EndScene();
            if (FAILED(hr))
                LogInfo("mD3D9Device->EndScene failed: %d\n", hr);


#if _DEBUG_LAYER
            // StretchRect the stereo snapshot back onto the backbuffer so we can see what we got.
            // Keep aspect ratio intact, because we want to see if it's a stretched image.
            IDirect3DSurface9* backBuffer;
            HRESULT            hr;
            hr = (mHackerDeviceDM->mD3D9Device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &backBuffer));
            {
                D3DSURFACE_DESC bufferDesc;
                hr                                 = backBuffer->GetDesc(&bufferDesc);
                RECT               stereoImageRect = {0, 0, bufferDesc.Width * 2, bufferDesc.Height};

                int                insetW          = 300;
                int                insetH          = 300.0 * stereoImageRect.bottom / stereoImageRect.right;
                RECT               topScreen       = {5, 5, insetW, insetH};
                IDirect3DSurface9* surface;
                hr = pTexture9->GetSurfaceLevel(0, &surface);
                hr = (mHackerDeviceDM->mD3D9Device->StretchRect(surface, &stereoImageRect, backBuffer, &topScreen, D3DTEXF_NONE));
            }
            backBuffer->Release();
#endif

            // Release the shared surface back to the queue to dx11 can fill it anew.
            hr = mHackerDeviceDM->mD3D9Producer->Enqueue(pTexture9, nullptr, 0, 0);
            if (FAILED(hr))
                LogInfo("mD3D9Producer->Enqueue failed: %d\n", hr);
            pTexture9->Release();
        }
        // Restore game's GPU state
        mHackerContextDM->GetActualPassThroughOrigContext1()->VSSetShader(saved_vertex, nullptr, 0);
        mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShader(saved_pixel, nullptr, 0);
        mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(100, 1, &saved_tex);
        mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(num_saved_viewports, saved_viewports);
        mHackerContextDM->GetActualPassThroughOrigContext1()->IASetPrimitiveTopology(saved_topology);
        mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetState(saved_rs_state);

        if (saved_vertex)
            saved_vertex->Release();
        if (saved_pixel)
            saved_pixel->Release();
        if (saved_tex)
            saved_tex->Release();
        if (saved_rs_state)
            saved_rs_state->Release();
    }
    restore_om_state(mHackerContextDM->GetActualPassThroughOrigContext1(), &state);
}

    // Once we get here, this will will call the DX11 Present so that
    // the frame can be finalized, and any hooked code can run, including
    // overlays like Steam/Epic/Afterburner. Then copy the stereo buffers
    // for the frame to the DX9 SwapChain and draw using SetActiveEye.
    // Lastly, we'll Present via our DX9 SwapChain.

HRESULT __stdcall HackerSwapChainDirectModeD3D9::Present(UINT SyncInterval, UINT Flags)
{
	HRESULT hr = S_OK;

    LogDebug("HackerSwapChainD3D9::Present(%s@%p) called with\n", type_name(this), this);
	LogDebug("  SyncInterval = %d\n", SyncInterval);
	LogDebug("  Flags = %d\n", Flags);

	Profiling::State profiling_state = {};
	bool profiling = false;
	bool depth_buffer_detect_run;
	bool depth_buffer_changed;
	if (!(Flags & DXGI_PRESENT_TEST)) 
	{
		// Profiling::mode may change below, so make a copy
		profiling = Profiling::mode == Profiling::Mode::SUMMARY;
		if (profiling)
			Profiling::start(&profiling_state);

		if (G->auto_detect_depth_buffer)
			mHackerDeviceDM->DetectDepthBuffer(&depth_buffer_detect_run, &depth_buffer_changed);

		// Every presented frame, we want to take some CPU time to run our actions,
		// which enables hunting, and snapshots, and aiming overrides and other inputs
		RunFrameActions<HackerDeviceDirectMode, HackerContextDirectMode, HackerSwapChainDirectModeD3D9, OverlayD3D9>();
		if (profiling)
			Profiling::end(&profiling_state, &Profiling::present_overhead);
	}

	//get_tls()->upscaling_hooks_armed = false;

    // The normal Present from the DX11 swapchain will also run after this, but
    // since it's targeting an invisible child window it won't do anything visible.
	// Getting status Occluded is expected.
    SyncInterval = std::min(SyncInterval, static_cast<UINT>(1));
	hr = mOrigSwapChain1->Present(SyncInterval, Flags);
    if (hr == DXGI_STATUS_OCCLUDED)
        hr = S_OK;

	// DX11 is finalized, copy frame across to DX9 swapchain.
	CopyToOutput();

    // Now that the bits are copied to the DX9 output backbuffer, we can Present.
    // This is the one the user will see, and it will use 3D Vision to swap eyes
    // for monitor+glasses users.
	DWORD d3d9Flags = 0;
	if (Flags & DXGI_PRESENT_DO_NOT_WAIT)
		d3d9Flags |= D3DPRESENT_DONOTWAIT;

    hr = mHackerDeviceDM->mD3D9Device->PresentEx(nullptr, nullptr, nullptr, nullptr, d3d9Flags);
    if (FAILED(hr))
        LogInfo("mHackerDeviceDM->mD3D9Device->PresentEx failed: %d\n", hr);

    //get_tls()->upscaling_hooks_armed = true;
	if (!(Flags & DXGI_PRESENT_TEST)) {
		if (profiling)
			Profiling::start(&profiling_state);

		// Update the stereo params texture just after the present so that 
		// shaders get the new values for the current frame:
		if (G->dm_auto_convergence_post_present)
		{
			OMState state = OMState(mHackerContextDM->UAVSlotCount);
			save_om_state(mHackerDeviceDM->GetPassThroughOrigContext1(), &state);
			Autoconvergence();
			restore_om_state(mHackerDeviceDM->GetPassThroughOrigContext1(), &state);
		}
		UpdateStereoParams();

		G->bb_is_upscaling_bb = !!G->SCREEN_UPSCALING && G->upscaling_command_list_using_explicit_bb_flip;

		// Run the post present command list now, which can be used to restore
		// state changed in the pre-present command list, or to perform some
		// action at the start of a frame:
		RunCommandList(mHackerDeviceDM, mHackerContextDM, &G->post_present_command_list, NULL, true);
		if (G->auto_detect_depth_buffer)
			mHackerDeviceDM->DepthBufferPostCommandList(depth_buffer_detect_run, depth_buffer_changed);
		if (G->matrix_analyzer)
			mHackerDeviceDM->matrix_buffer_copied_this_frame = false;
		if (profiling)
			Profiling::end(&profiling_state, &Profiling::present_overhead);
	}
	LogDebug("  returns %x\n", hr);
	return hr;
	//return HackerSwapChain::Present(Flags, [this, SyncInterval, Flags]()->HRESULT {
	//	DWORD d3d9Flags = 0;
	//	if (Flags & DXGI_PRESENT_DO_NOT_WAIT)
	//		d3d9Flags |= D3DPRESENT_DONOTWAIT;
	//	HRESULT hr = GetOrigSwapChainD3D9()->Present(nullptr, nullptr, nullptr, nullptr, d3d9Flags);
	//	LogInfo("  returns result = %x\n", hr);
	//	/*D3DDISPLAYMODEEX displaymode;
	//	mOrigSwapChainD3D9Ex->GetDisplayModeEx(&displaymode, nullptr);*/
	//	return hr;
	//});
}

//HRESULT __stdcall HackerSwapChainDirectModeD3D9::GetBuffer(UINT Buffer, REFIID riid, void ** ppSurface)
//{
//	return HackerSwapChainDirectMode::GetBuffer(Buffer, riid, ppSurface);
//}

    // Utility routine to setup the D3DPRESENT state in a consistent
    // way.  This routine is a bit tricky, any misplaced settings
    // causes it to fail with Invalid_Parameters.
    // Also worth noting that GetDisplayModeEx fails in unclear
    // circumstances, so it cannot be used to setup D3DDISPLAYMODEEX.
    // After some fairly painstaking debugging with sample app, this
    // is the most correct parameter setup.

void SetupResetState(
    BOOL                   windowed,
    D3DPRESENT_PARAMETERS& wind,
    D3DDISPLAYMODEEX&      full)
{
    wind.Windowed = windowed;

    if (windowed)
    {
        wind.FullScreen_RefreshRateInHz = 0;
        wind.BackBufferFormat           = D3DFMT_UNKNOWN;
    }
    else
    {
        wind.FullScreen_RefreshRateInHz = 120;
    }

    full = {};
    full.Size             = sizeof(D3DDISPLAYMODEEX);
    full.Width            = wind.BackBufferWidth;
    full.Height           = wind.BackBufferHeight;
    full.RefreshRate      = wind.FullScreen_RefreshRateInHz;
    full.Format           = wind.BackBufferFormat;
    full.ScanLineOrdering = D3DSCANLINEORDERING_UNKNOWN;
}

    // When called by game to fullscreen, we want to ignore that for dx11,
    // but set the dx9 to fullscreen.
    //
    // This crashes at exit in Flame In the Flood, and I think the reason is because we are
    // called here from a different thread than where the mD3D9Device is created. The
    // documentation says the call will fail in that case, and I get an Invalid_Params
    // result for identical code that works in the test sample.

HRESULT __stdcall HackerSwapChainDirectModeD3D9::SetFullscreenState(
    BOOL         Fullscreen,
    IDXGIOutput* pTarget)
{
    LogInfo("HackerSwapChainD3D9::SetFullscreenState(%s@%p) called\n", type_name(this), this);
    LogInfo("  Fullscreen: %d, pTarget: %p\n", Fullscreen, pTarget);

    HRESULT               hr = D3D_OK;
    D3DPRESENT_PARAMETERS wind = {};
    D3DDISPLAYMODEEX      full = {};

    hr   = mOrigSwapChainD3D9Ex->GetPresentParameters(&wind);
    if (FAILED(hr))
        LogInfo("  failed GetPresentParameters, hr: %x\n", hr);

    if (Fullscreen == wind.Windowed)  // If mode is changing
    {
        LogInfo("  changing fullscreen state = %i\n", Fullscreen);
        LogInfo("  current params BackBufferWidth=%d, BackBufferHeight=%d, BackBufferFormat=%d, BackBufferCount=%d, SwapEffect=%d, FullScreen_RefreshRateInHz=%d\n",
                wind.BackBufferWidth, wind.BackBufferHeight, wind.BackBufferFormat, wind.BackBufferCount, wind.SwapEffect, wind.FullScreen_RefreshRateInHz);

        SetupResetState(!wind.Windowed, wind, full);

        hr = mHackerDeviceDM->mD3D9Device->ResetEx(&wind, Fullscreen ? &full : nullptr);
        if (SUCCEEDED(hr))
        {
            mOrigDesc.Windowed           = !Fullscreen;
            mOrigFullScreenDesc.Windowed = !Fullscreen;
            mHackerDeviceDM->BindD3D9();
        }
    }

    LogInfo("  returns result = %x\n", hr);
    return hr;
}

HRESULT __stdcall HackerSwapChainDirectModeD3D9::GetFullscreenState(BOOL* pFullscreen, IDXGIOutput** ppTarget)
{
    LogInfo("HackerSwapChainD3D9::GetFullscreenState(%s@%p) called\n", type_name(this), this);
    LogInfo("  pFullscreen: %p, ppTarget: %p\n", pFullscreen, ppTarget);

    HRESULT hr;
	hr = mOrigSwapChain1->GetFullscreenState(pFullscreen, ppTarget);

    D3DPRESENT_PARAMETERS params;
    mOrigSwapChainD3D9Ex->GetPresentParameters(&params);

    if (pFullscreen)
    {
        if (params.Windowed)
            *pFullscreen = false;
        else
            *pFullscreen = true;
    }

    LogInfo("  returns FullScreen: %d, pFullScreen: %p, *ppTarget = %p\n", !params.Windowed, pFullscreen ? pFullscreen : nullptr, ppTarget ? *ppTarget : nullptr);

    return hr;
}

//HRESULT __stdcall HackerSwapChainDirectModeD3D9::GetDesc(DXGI_SWAP_CHAIN_DESC * pDesc)
//{
//	LogInfo("HackerSwapChainD3D9::GetDesc(%s@%p) called\n", type_name(this), this);
//	if (pDesc)
//		*pDesc = mOrigDesc;
//	return D3D_OK;
//}

	// When game calls ResizeBuffers for DX11, we want to allow that to go through to 
	// the dx11 swapchain like usual, so that it can change internal resolutions.
	// We also want to pass this along to the dx9 output swap chain and resize to fit.

HRESULT __stdcall HackerSwapChainDirectModeD3D9::ResizeBuffers(UINT BufferCount, UINT Width, UINT Height, DXGI_FORMAT NewFormat, UINT SwapChainFlags)
{
    HRESULT hr = S_OK;

	LogInfo("HackerSwapChainD3D9::ResizeBuffers(%s@%p) called on thread: %d\n", type_name(this), this, GetThreadId(GetCurrentThread()));
    LogInfo("  BufferCount: %d, Width: %d, Height: %d, NewFormat: %s, SwapChainFlags: %x\n", BufferCount, Width, Height,TexFormatStr(NewFormat), SwapChainFlags);

    if (heuristic_could_be_possible_resolution(Width, Height))
	{
		//G->GAME_CLIENTRECT_WIDTH = Width;
		//G->GAME_CLIENTRECT_HEIGHT = Height;
		ProcessResolution(Width, Height);
		//InternalDimensionsSet();
	}
	
	if (G->SCREEN_UPSCALING > 0 && G->SCREEN_WIDTH > 0 && G->SCREEN_HEIGHT > 0)
	{
		ReleaseFakeBackBufferResources();
		CreateFakeBackBufferResources(BufferCount, Width, Height);
	}
	else 
	{
		ReleaseFakeBackBufferResources();
		ReleaseRealBackBufferResources();


        D3DPRESENT_PARAMETERS wind = {};
        D3DDISPLAYMODEEX      full = {};

        hr   = mOrigSwapChainD3D9Ex->GetPresentParameters(&wind);
        if (FAILED(hr))
            LogInfo("  failed GetPresentParameters, hr: %x\n", hr);

		// TODO: Not sure this is right to have DX9 side match the DX11
		// side in BufferCount.  But there is a chance this helps
		// performance so we'll leave this for now.
		if (BufferCount)
    		wind.BackBufferCount = BufferCount;
		wind.BackBufferWidth = Width;
		wind.BackBufferHeight = Height;
		wind.BackBufferFormat = D3D9BackBufferFormat(NewFormat);
		wind.Flags = D3D9PresentFlags(SwapChainFlags);

		SetupResetState(wind.Windowed, wind, full);


		//if (!wind.Windowed)
		//{
		//	LogInfo("  _ResizeBuffers fullscreen \n");

		//	displaymode.Size = sizeof(D3DDISPLAYMODEEX);
		//	displaymode.RefreshRate = 120;
		//	displaymode.ScanLineOrdering = D3DSCANLINEORDERING_PROGRESSIVE;
		//	displaymode.Format = wind.BackBufferFormat;
		//	displaymode.Height = Height;
		//	displaymode.Width = Width;

		//	LogInfo("  new displaymode, Width=%d, Height=%d, Format=%d, RefreshRate=%d\n",
		//		displaymode.Width, displaymode.Height, displaymode.Format, displaymode.RefreshRate);
		//}

	    LogInfo("  new params, Windowed=%i, BackBufferCount=%d, BackBufferWidth=%d, BackBufferHeight=%d, BackBufferFormat=%d, FullScreen_RefreshRateInHz=%d, SwapChainFlags=%d\n",
			wind.Windowed, wind.BackBufferCount, wind.BackBufferWidth, wind.BackBufferHeight, wind.BackBufferFormat, wind.FullScreen_RefreshRateInHz, wind.Flags);

		hr = mHackerDeviceDM->mD3D9Device->ResetEx(&wind, wind.Windowed ? nullptr : &full);
        if (FAILED(hr))	
			LogInfo("  mD3D9Device->ResetEx failed = %x\n", hr);

	    if (BufferCount)
			mOrigDesc.BufferCount = BufferCount;
		UINT _Width = Width;
		UINT _Height = Height;
		if (Width == 0 || Height == 0)
		{
			RECT rect;
			GetClientRect(G->hWnd, &rect);
			if (Width == 0)
				_Width = rect.right - rect.left;
			if (Height == 0)
				_Height = rect.bottom - rect.top;
		}
		mOrigDesc.BufferDesc.Width = _Width;
		mOrigDesc.BufferDesc.Height = _Height;
		mOrigDesc.BufferDesc.Format = NewFormat;
		mOrigDesc.Flags = SwapChainFlags;

		if (BufferCount)
			mOrigDesc1.BufferCount = BufferCount;
		mOrigDesc1.Width = _Width;
		mOrigDesc1.Height = _Height;
		mOrigDesc1.Format = NewFormat;
		mOrigDesc1.Flags = SwapChainFlags;

		mHackerDeviceDM->BindD3D9();
	}

#if _DEBUG_LAYER
    // Report on any leftovers as ResizeBuffers fails if anything is still bound.
    ID3D11Debug* d3dDebug = nullptr;
    hr                    = mHackerDevice->QueryInterface(__uuidof(ID3D11Debug), (void**)&d3dDebug);
//    hr                    = d3dDebug->ReportLiveDeviceObjects(D3D11_RLDO_SUMMARY | D3D11_RLDO_DETAIL);
    d3dDebug->Release();
#endif
	
	hr = mOrigSwapChain1->ResizeBuffers(BufferCount, Width, Height, NewFormat, SwapChainFlags);
    if (FAILED(hr))
        LogInfo("  ResizeBuffers failed = %x\n", hr);

    mActualBBWidth  = Width;
    mActualBBHeight = Height;
    LogDebug("  mActualBBWidth - %i, mActualBBHeight - %i \n", mActualBBWidth, mActualBBHeight);

	ReCreateSharedResource();

    CreateFakeBackBufferResources(BufferCount, Width, Height);
    CreateRealBackBufferResources();

	LogInfo("  returns result = %x\n", hr);
	return hr;
}

    // For ResizeTarget, we also want to pass this through to the dX11 swap chain,
    // because it can make a more accurate match of window size to what the game
    // wants.  We'll also resize the actual output of dx9 swap chain.

HRESULT __stdcall HackerSwapChainDirectModeD3D9::ResizeTarget(const DXGI_MODE_DESC* pNewTargetParameters)
{
    LogInfo("HackerSwapChainD3D9::ResizeTarget(%s@%p) called\n", type_name(this), this);
    LogInfo("  Width: %d, Height: %d, RefreshRate: %d/%d, ScanLineOrdering: %d, Scaling: %d\n",
            pNewTargetParameters->Width, pNewTargetParameters->Height,
            pNewTargetParameters->RefreshRate.Numerator, pNewTargetParameters->RefreshRate.Denominator,
            pNewTargetParameters->ScanlineOrdering, pNewTargetParameters->Scaling);

    HRESULT               hr;
    D3DPRESENT_PARAMETERS wind = {};
    D3DDISPLAYMODEEX      full = {};

    hr                         = mOrigSwapChainD3D9Ex->GetPresentParameters(&wind);
    if (FAILED(hr))
        LogInfo("  failed GetPresentParameters, hr: %x\n", hr);
    LogInfo("  current Windowed = %d\n", wind.Windowed);
    LogInfo("  current Width = %d\n", wind.BackBufferWidth);
    LogInfo("  current Height = %d\n", wind.BackBufferHeight);
    LogInfo("  current Refresh rate = %f\n", (float)wind.FullScreen_RefreshRateInHz);

    wind.BackBufferWidth            = pNewTargetParameters->Width;
    wind.BackBufferHeight           = pNewTargetParameters->Height;
    wind.FullScreen_RefreshRateInHz = pNewTargetParameters->RefreshRate.Denominator ? (pNewTargetParameters->RefreshRate.Numerator / pNewTargetParameters->RefreshRate.Denominator) : 0;
    wind.BackBufferFormat           = D3D9BackBufferFormat(pNewTargetParameters->Format);

    SetupResetState(wind.Windowed, wind, full);

    /*else {
		if (pNewTargetParameters)
		{
			if (pNewTargetParameters->Width)
				G->WINDOW_WIDTH = pNewTargetParameters->Width;
			if (pNewTargetParameters->Height)
				G->WINDOW_HEIGHT = pNewTargetParameters->Height;
		}
	}*/

    //if (params.Windowed)
    //	displaymode.Format = D3DFMT_UNKNOWN;
    //else
    //	displaymode.Format = D3D9DisplayModeFormat(pNewTargetParameters->Format);
    //displaymode.Width = pNewTargetParameters->Width;
    //displaymode.Height = pNewTargetParameters->Height;
    //displaymode.RefreshRate = 120;// pNewTargetParameters->RefreshRate.Numerator / pNewTargetParameters->RefreshRate.Denominator;

    //mHackerDeviceDM->mD3D9Device->SetRenderTarget(0, nullptr);
    //mHackerDeviceDM->mD3D9Device->SetVertexShader(nullptr);
    //mHackerDeviceDM->mD3D9Device->SetVertexDeclaration(nullptr);
    //mHackerDeviceDM->mD3D9Device->SetStreamSource(0, nullptr, 0, 0);

    hr = mHackerDeviceDM->mD3D9Device->ResetEx(&wind, wind.Windowed ? nullptr : &full);
    if (SUCCEEDED(hr))
    {
        //mDisplayModeDesc = *pNewTargetParameters;
        mDisplayMode                 = *pNewTargetParameters;
        mOrigDesc.BufferDesc.Scaling = pNewTargetParameters->Scaling;
        mOrigFullScreenDesc.Scaling  = pNewTargetParameters->Scaling;
        if (!mOrigDesc.Windowed)
        {
            mOrigDesc.BufferDesc.RefreshRate      = pNewTargetParameters->RefreshRate;
            mOrigDesc.BufferDesc.ScanlineOrdering = pNewTargetParameters->ScanlineOrdering;
            mOrigFullScreenDesc.RefreshRate       = pNewTargetParameters->RefreshRate;
            mOrigFullScreenDesc.ScanlineOrdering  = pNewTargetParameters->ScanlineOrdering;
        }
        mHackerDeviceDM->BindD3D9();
    }

    hr = mOrigSwapChain1->ResizeTarget(pNewTargetParameters);

    LogInfo("  returns result = %x\n", hr);
    return hr;

    //HRESULT hr = D3D_OK;
    //D3DPRESENT_PARAMETERS params;
    //mOrigSwapChainD3D9Ex->GetPresentParameters(&params);
    ////if (params.Windowed)
    ////{
    //	/*RECT rect;
    //	GetWindowRect(G->hWnd, &rect);
    //	if (((rect.right - rect.left) != pNewTargetParameters->Width) || ((rect.bottom - rect.top) != pNewTargetParameters->Height))
    //		SetWindowPos(G->hWnd, 0, 0, 0, pNewTargetParameters->Width, pNewTargetParameters->Height, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);*/
    //	//if (mDisplayModeDesc.Format != pNewTargetParameters->Format || mDisplayModeDesc.Width != pNewTargetParameters->Width != mDisplayModeDesc.Height != pNewTargetParameters->Height)
    //	//{

    //		/*mDisplayModeDesc.Format = pNewTargetParameters->Format;
    //		mDisplayModeDesc.Width = pNewTargetParameters->Width;
    //		mDisplayModeDesc.Height = pNewTargetParameters->Height;
    //		mDisplayModeDesc.RefreshRate = pNewTargetParameters->RefreshRate*/
    //		D3DDISPLAYMODEEX displaymode;
    //		mOrigSwapChainD3D9Ex->GetDisplayModeEx(&displaymode, nullptr);
    //		displaymode.Format = D3D9DisplayModeFormat(pNewTargetParameters->Format);
    //		displaymode.Width = pNewTargetParameters->Width;
    //		displaymode.Height = pNewTargetParameters->Height;
    //		//if (newFormat != displaymode.Format || displaymode.Width)
    //		//{
    //			hr = mHackerDeviceDM->mD3D9Device->ResetEx(&params, &displaymode);
    //			if (SUCCEEDED(hr))
    //				mHackerDeviceDM->BindD3D9();
    //		//}
    //	//}
    ////}else if (mDisplayModeDesc.RefreshRate.Numerator != pNewTargetParameters->RefreshRate.Numerator || mDisplayModeDesc.RefreshRate.Denominator != pNewTargetParameters->RefreshRate.Denominator || mDisplayModeDesc.Format != pNewTargetParameters->Format)
    ////{
    ////	mDisplayModeDesc.Format = pNewTargetParameters->Format;
    ////	mDisplayModeDesc.RefreshRate.Numerator = pNewTargetParameters->RefreshRate.Numerator;
    ////	mDisplayModeDesc.RefreshRate.Denominator = pNewTargetParameters->RefreshRate.Denominator;

    ////	D3DDISPLAYMODEEX displaymode;
    ////	mOrigSwapChainD3D9Ex->GetDisplayModeEx(&displaymode, nullptr);
    ////	D3DFORMAT newFormat = D3D9DisplayModeFormat(pNewTargetParameters->Format);
    ////	if (displaymode.Format != newFormat || displaymode.RefreshRate != (pNewTargetParameters->RefreshRate.Numerator / pNewTargetParameters->RefreshRate.Denominator))
    ////	{
    ////		hr = mHackerDeviceDM->mD3D9Device->ResetEx(&params, &displaymode);
    ////		if (SUCCEEDED(hr))
    ////			mHackerDeviceDM->BindD3D9();
    ////	}
    ////	//displaymode.RefreshRate = pNewTargetParameters->RefreshRate.Numerator / pNewTargetParameters->RefreshRate.Denominator;
    ////	//hr = mHackerDeviceDM->mD3D9Device->ResetEx(&params, &displaymode);
    ////	//if (SUCCEEDED(hr))
    ////	//{
    ////	//	mOrigDesc.BufferDesc.Format = pNewTargetParameters->Format;
    ////	//	mOrigDesc.BufferDesc.RefreshRate.Numerator = pNewTargetParameters->RefreshRate.Numerator;
    ////	//	mOrigDesc.BufferDesc.RefreshRate.Denominator = pNewTargetParameters->RefreshRate.Denominator;

    ////	//	mOrigDesc1.Format = pNewTargetParameters->Format;

    ////	//	mOrigFullScreenDesc.RefreshRate = pNewTargetParameters->RefreshRate;

    ////	//	mHackerDeviceDM->BindD3D9();
    ////	//}
    ////}
    //return hr;
}

//HRESULT __stdcall HackerSwapChainDirectModeD3D9::GetContainingOutput(IDXGIOutput ** ppOutput)
//{
//	LogInfo("HackerSwapChainD3D9::GetContainingOutput(%s@%p) called\n", type_name(this), this);
//	if (ppOutput)
//		*ppOutput = mOutput;
//	return D3D_OK;
//}
//
//HRESULT __stdcall HackerSwapChainDirectModeD3D9::GetFrameStatistics(DXGI_FRAME_STATISTICS * pStats)
//{
//	LogInfo("HackerSwapChainD3D9::GetFrameStatistics(%s@%p) called\n", type_name(this), this);
//	HRESULT hr = mOrigSwapChainD3D9Ex->GetPresentStats((D3DPRESENTSTATS*)pStats);
//	LogInfo("  returns result = %x\n", hr);
//	return hr;
//}
//
//HRESULT __stdcall HackerSwapChainDirectModeD3D9::GetLastPresentCount(UINT * pLastPresentCount)
//{
//	LogInfo("HackerSwapChainD3D9::GetLastPresentCount(%s@%p) called\n", type_name(this), this);
//	HRESULT hr = mOrigSwapChainD3D9Ex->GetLastPresentCount(pLastPresentCount);
//	LogInfo("  returns result = %x\n", hr);
//	return hr;
//}
//
//HRESULT __stdcall HackerSwapChainDirectModeD3D9::GetDesc1(DXGI_SWAP_CHAIN_DESC1 * pDesc)
//{
//	LogInfo("HackerSwapChainD3D9::GetDesc1(%s@%p) called\n", type_name(this), this);
//	if (pDesc)
//		*pDesc = mOrigDesc1;
//	return D3D_OK;
//}
//
//HRESULT __stdcall HackerSwapChainDirectModeD3D9::GetFullscreenDesc(DXGI_SWAP_CHAIN_FULLSCREEN_DESC * pDesc)
//{
//	LogInfo("HackerSwapChainD3D9::GetFullscreenDesc(%s@%p) called\n", type_name(this), this);
//	if (pDesc)
//		*pDesc = mOrigFullScreenDesc;
//	return D3D_OK;
//}
//
//HRESULT __stdcall HackerSwapChainDirectModeD3D9::GetHwnd(HWND * pHwnd)
//{
//	LogInfo("HackerSwapChainD3D9::GetHwnd(%s@%p) called\n", type_name(this), this);
//	if (pHwnd)
//		*pHwnd = G->hWnd;
//	return D3D_OK;
//}
//
//HRESULT __stdcall HackerSwapChainDirectModeD3D9::GetCoreWindow(REFIID refiid, void ** ppUnk)
//{
//	LogInfo("HackerSwapChainD3D9::GetCoreWindow(%s@%p) called\n", type_name(this), this);
//	if (mCoreWindow)
//		return mCoreWindow->QueryInterface(refiid, ppUnk);
//	return E_NOINTERFACE;
//}

HRESULT __stdcall HackerSwapChainDirectModeD3D9::Present1(UINT SyncInterval, UINT PresentFlags, const DXGI_PRESENT_PARAMETERS * pPresentParameters)
{
	LogDebug("HackerSwapChainD3D9::Present1(%s@%p) called with\n", type_name(this), this);
	LogDebug("  SyncInterval = %d\n", SyncInterval);
	LogDebug("  Flags = %d\n", PresentFlags);
	Profiling::State profiling_state = { 0 };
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

		RunFrameActions<HackerDeviceDirectMode, HackerContextDirectMode, HackerSwapChainDirectModeD3D9, OverlayD3D9>();
		if (profiling)
			Profiling::end(&profiling_state, &Profiling::present_overhead);
	}
	DWORD d3d9Flags = 0;
	if (PresentFlags & DXGI_PRESENT_DO_NOT_WAIT)
		d3d9Flags |= D3DPRESENT_DONOTWAIT;
	//get_tls()->upscaling_hooks_armed = false;
	HRESULT hr = GetOrigSwapChainD3D9()->Present(nullptr, nullptr, nullptr, nullptr, d3d9Flags);
	//get_tls()->upscaling_hooks_armed = true;
	if (!(PresentFlags & DXGI_PRESENT_TEST)) {
		if (profiling)
			Profiling::start(&profiling_state);

		// Update the stereo params texture just after the present so that 
		// shaders get the new values for the current frame:
		if (G->dm_auto_convergence_post_present)
		{
			OMState state = OMState(mHackerContextDM->UAVSlotCount);
			save_om_state(mHackerDeviceDM->GetPassThroughOrigContext1(), &state);
			Autoconvergence();
			restore_om_state(mHackerDeviceDM->GetPassThroughOrigContext1(), &state);
		}
		UpdateStereoParams();

		G->bb_is_upscaling_bb = !!G->SCREEN_UPSCALING && G->upscaling_command_list_using_explicit_bb_flip;

		// Run the post present command list now, which can be used to restore
		// state changed in the pre-present command list, or to perform some
		// action at the start of a frame:
		RunCommandList(mHackerDeviceDM, mHackerContextDM, &G->post_present_command_list, NULL, true);
		if (G->auto_detect_depth_buffer)
			mHackerDeviceDM->DepthBufferPostCommandList(depth_buffer_detect_run, depth_buffer_changed);
		if (G->matrix_analyzer)
			mHackerDeviceDM->matrix_buffer_copied_this_frame = false;

		if (profiling)
			Profiling::end(&profiling_state, &Profiling::present_overhead);
	}
	LogDebug("  returns %x\n", hr);
	return hr;
	//return HackerSwapChain::Present(PresentFlags, [this, SyncInterval, PresentFlags]()->HRESULT {
	//	DWORD d3d9Flags = 0;
	//	if (PresentFlags & DXGI_PRESENT_DO_NOT_WAIT)
	//		d3d9Flags |= D3DPRESENT_DONOTWAIT;
	//	HRESULT hr = GetOrigSwapChainD3D9()->Present(nullptr, nullptr, nullptr, nullptr, d3d9Flags);
	//	LogInfo("  returns result = %x\n", hr);

	//	//D3DDISPLAYMODEEX displaymode;
	//	//mOrigSwapChainD3D9Ex->GetDisplayModeEx(&displaymode, nullptr);
	//	return hr;
	//});
}

//BOOL __stdcall HackerSwapChainDirectModeD3D9::IsTemporaryMonoSupported(void)
//{
//	LogInfo("HackerSwapChainD3D9::IsTemporaryMonoSupported(%s@%p) called\n", type_name(this), this);
//	return false;
//}
//
//HRESULT __stdcall HackerSwapChainDirectModeD3D9::GetRestrictToOutput(IDXGIOutput ** ppRestrictToOutput)
//{
//	LogInfo("HackerSwapChainD3D9::GetRestrictToOutput(%s@%p) called\n", type_name(this), this);
//	if (ppRestrictToOutput)
//		*ppRestrictToOutput = mRestrictToOutput;
//	return D3D_OK;
//}
//
//HRESULT __stdcall HackerSwapChainDirectModeD3D9::SetBackgroundColor(const DXGI_RGBA * pColor)
//{
//	LogInfo("HackerSwapChainD3D9::SetBackgroundColor(%s@%p) called\n", type_name(this), this);
//	if (pColor)
//		mBackgroundColor = *pColor;
//	return D3D_OK;
//}
//
//HRESULT __stdcall HackerSwapChainDirectModeD3D9::GetBackgroundColor(DXGI_RGBA * pColor)
//{
//	LogInfo("HackerSwapChainD3D9::GetBackgroundColor(%s@%p) called\n", type_name(this), this);
//	if (pColor)
//		*pColor = mBackgroundColor;
//	return D3D_OK;
//}
//
//HRESULT __stdcall HackerSwapChainDirectModeD3D9::SetRotation(DXGI_MODE_ROTATION Rotation)
//{
//	LogInfo("HackerSwapChainD3D9::SetRotation(%s@%p) called\n", type_name(this), this);
//	return E_NOTIMPL;
//}
//
//HRESULT __stdcall HackerSwapChainDirectModeD3D9::GetRotation(DXGI_MODE_ROTATION * pRotation)
//{
//	LogInfo("HackerSwapChainD3D9::GetRotation(%s@%p) called\n", type_name(this), this);
//	HRESULT hr = E_INVALIDARG;
//	if (pRotation)
//	{
//		D3DDISPLAYMODEEX displaymode;
//		D3DDISPLAYROTATION rotation;
//		hr = mOrigSwapChainD3D9Ex->GetDisplayModeEx(&displaymode, &rotation);
//		*pRotation = (DXGI_MODE_ROTATION)rotation;
//	}
//	LogInfo("  returns result = %x\n", hr);
//	return hr;
//}
