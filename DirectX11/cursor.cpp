#include "cursor.h"

#include "globals.h"
#include "Overlay.h"
#include "IniHandler.h"
#include "ThreadPool.h"
#include "HackerDXGI.h"
#include "imgui.h"
//////////////////////////// HARDWARE MOUSE CURSOR SUPPRESSION //////////////////////////
// To suppress the hardware mouse cursor you would think we just have to call
// ShowCursor(FALSE) somewhere to decrement the count by one, but doing so from
// DLL initialization permanently disables the cursor (in Dreamfall Chapters at
// least), and calling it from RunFrameActions or elsewhere has no effect
// (though the call does not indicate an error and does seem to affect a
// counter).
//
// My first attempt to solve this was to hook ShowCursor and keep a separate
// counter for the software curser visibility, but it turns out the Steam
// Overlay also hooks this function, but has a bug where it calls the original
// vs hooked versions inconsistently when showing vs hiding the overlay,
// leading to it reading the visibility count of the *hardware* cursor when the
// overlay is shown, then setting the visibility count of the *software* cursor
// to match when the overlay is hidden, leading to the cursor disappearing.
//
// This is a second attempt to suppress the hardware cursor - this time we
// leave the visibility count alone and instead replace the cursor icon with a
// completely invisible one. Since the hardware cursor technically is
// displayed, the visibility counts for software and hardware cursors match, so
// we no longer need to manage them separately. We hook into SetCursor,
// GetCursor and GetCursorInfo to keep a handle of the cursor the game set and
// return it whenever something (including our own software mouse
// implementation) asks for it.

HCURSOR current_cursor = NULL;

typedef LRESULT(WINAPI *lpfnDefWindowProc)(_In_ HWND hWnd,
	_In_ UINT Msg, _In_ WPARAM wParam, _In_ LPARAM lParam);

static lpfnDefWindowProc trampoline_DefWindowProcA = DefWindowProcA;
static lpfnDefWindowProc trampoline_DefWindowProcW = DefWindowProcW;

static SHORT(WINAPI* trampoline_GetAsyncKeyState)(int vKey)						   = GetAsyncKeyState;
static SHORT(WINAPI* trampoline_GetKeyState)(int vKey)							   = GetKeyState;
static BOOL(WINAPI* trampoline_ClipCursor)(const RECT* lpRect)                     = ClipCursor;
static BOOL(WINAPI* trampoline_GetClipCursor)(_Out_ RECT* lpRect)				   = GetClipCursor;
static int(WINAPI* trampoline_ShowCursor)(_In_ BOOL bShow)                         = ShowCursor;
static HCURSOR(WINAPI* trampoline_SetCursor)(_In_opt_ HCURSOR hCursor)             = SetCursor;
static HCURSOR(WINAPI* trampoline_GetCursor)(void)                                 = GetCursor;
static BOOL(WINAPI* trampoline_GetCursorInfo)(_Inout_ PCURSORINFO pci)             = GetCursorInfo;
static BOOL(WINAPI* trampoline_SetCursorPos)(_In_ int X, _In_ int Y)               = SetCursorPos;
static BOOL(WINAPI* trampoline_GetCursorPos)(_Out_ LPPOINT lpPoint)                = GetCursorPos;

static BOOL(WINAPI* trampoline_ScreenToClient)(_In_ HWND hWnd, LPPOINT lpPoint)    = ScreenToClient;
static BOOL(WINAPI* trampoline_ClientToScreen)(_In_ HWND hWnd, LPPOINT lpPoint)	   = ClientToScreen;	

static BOOL(WINAPI* trampoline_GetClientRect)(_In_ HWND hWnd, _Out_ LPRECT lpRect) = GetClientRect;
static BOOL(WINAPI* trampoline_GetWindowRect)(_In_ HWND hWnd, _Out_ LPRECT lpRect) = GetWindowRect;
static BOOL(WINAPI* trampoline_GetWindowInfo)(_In_ HWND hWnd, _Inout_ PWINDOWINFO pwi) = GetWindowInfo;
static int(WINAPI* trampoline_GetWindowRgn)(_In_ HWND hWnd, _In_ HRGN hRgn) = GetWindowRgn;

static LONG_PTR(WINAPI* trampoline_SetWindowLongPtrA)(_In_ HWND hWnd, int nIndex, LONG_PTR dwNewLong) = SetWindowLongPtrA;
static LONG_PTR(WINAPI* trampoline_SetWindowLongPtrW)(_In_ HWND hWnd, int nIndex, LONG_PTR dwNewLong) = SetWindowLongPtrW;

static LONG(WINAPI* trampoline_SetWindowLongA)(_In_ HWND hWnd, int nIndex, LONG dwNewLong) = SetWindowLongA;
static LONG(WINAPI* trampoline_SetWindowLongW)(_In_ HWND hWnd, int nIndex, LONG dwNewLong) = SetWindowLongW;

static LONG_PTR(WINAPI* trampoline_GetWindowLongPtrA)(_In_ HWND hWnd, int nIndex) = GetWindowLongPtrA;
static LONG_PTR(WINAPI* trampoline_GetWindowLongPtrW)(_In_ HWND hWnd, int nIndex) = GetWindowLongPtrW;

static LONG(WINAPI* trampoline_GetWindowLongA)(_In_ HWND hWnd, int nIndex) = GetWindowLongA;
static LONG(WINAPI* trampoline_GetWindowLongW)(_In_ HWND hWnd, int nIndex) = GetWindowLongW;

static LONG(WINAPI* trampoline_ChangeDisplaySettingsA)(_In_ DEVMODEA* lpDevMode,
	_In_ DWORD    dwFlags) = ChangeDisplaySettingsA;
static LONG(WINAPI* trampoline_ChangeDisplaySettingsW)(_In_ DEVMODEW* lpDevMode,
	_In_ DWORD    dwFlags) = ChangeDisplaySettingsW;
static LONG(WINAPI* trampoline_ChangeDisplaySettingsExA)(_In_ LPCSTR   lpszDeviceName,
	_In_ DEVMODEA* lpDevMode,
	HWND     hwnd,
	_In_ DWORD    dwflags,
	_In_ LPVOID   lParam) = ChangeDisplaySettingsExA;
static LONG(WINAPI* trampoline_ChangeDisplaySettingsExW)(_In_ LPCWSTR lpszDeviceName,
	_In_ DEVMODEW* lpDevMode,
	HWND     hwnd,
	_In_ DWORD    dwflags,
	_In_ LPVOID   lParam) = ChangeDisplaySettingsExW;

static BOOL(WINAPI* trampoline_EnumDisplaySettingsA)(_In_  LPCSTR  lpszDeviceName,
	_In_  DWORD    iModeNum,
	_Out_ DEVMODEA* lpDevMode) = EnumDisplaySettingsA;
static BOOL(WINAPI* trampoline_EnumDisplaySettingsW)(_In_  LPCWSTR  lpszDeviceName,
	_In_  DWORD    iModeNum,
	_Out_ DEVMODEW* lpDevMode) = EnumDisplaySettingsW;
static BOOL(WINAPI* trampoline_EnumDisplaySettingsExA)(_In_  LPCSTR   lpszDeviceName,
	_In_  DWORD    iModeNum,
	_Out_ DEVMODEA* lpDevMode,
	_In_  DWORD    dwFlags) = EnumDisplaySettingsExA;
static BOOL(WINAPI* trampoline_EnumDisplaySettingsExW)(_In_  LPCWSTR   lpszDeviceName,
	_In_  DWORD    iModeNum,
	_Out_ DEVMODEW* lpDevMode,
	_In_  DWORD    dwFlags) = EnumDisplaySettingsExW;

static BOOL(WINAPI* trampoline_GetMonitorInfoA)(_In_  HMONITOR      hMonitor,
	_Out_ LPMONITORINFO lpmi) = GetMonitorInfoA;
static BOOL(WINAPI* trampoline_GetMonitorInfoW)(_In_  HMONITOR      hMonitor,
	_Out_ LPMONITORINFO lpmi) = GetMonitorInfoW;

static BOOL(WINAPI* trampoline_GetMessageA)(_Out_          LPMSG lpMsg,
	_In_ HWND  hWnd,
	_In_          UINT  wMsgFilterMin,
	_In_          UINT  wMsgFilterMax) = GetMessageA;
static BOOL(WINAPI* trampoline_GetMessageW)(_Out_          LPMSG lpMsg,
	_In_ HWND  hWnd,
	_In_          UINT  wMsgFilterMin,
	_In_          UINT  wMsgFilterMax) = GetMessageW;

static DWORD(WINAPI* trampoline_GetMessagePos)() = GetMessagePos;

static BOOL(WINAPI* trampoline_PeekMessageA)(_Out_          LPMSG lpMsg,
	_In_ HWND  hWnd,
	_In_          UINT  wMsgFilterMin,
	_In_          UINT  wMsgFilterMax,
	_In_           UINT  wRemoveMsg) = PeekMessageA;
static BOOL(WINAPI* trampoline_PeekMessageW)(_Out_          LPMSG lpMsg,
	_In_ HWND  hWnd,
	_In_          UINT  wMsgFilterMin,
	_In_          UINT  wMsgFilterMax,
	_In_           UINT  wRemoveMsg) = PeekMessageW;

//static BOOL(WINAPI* trampoline_ShowWindow)(_In_ HWND hWnd, int nCmdShow) = ShowWindow;
// This routine creates an invisible cursor that we can set whenever we are
// hiding the cursor. It is static, so will only be created the first time this
// is called.
static HCURSOR InvisibleCursor()
{
	static HCURSOR cursor = NULL;
	int width, height;
	unsigned pitch, size;
	char *and, *xor;

	if (!cursor) {
		width = GetSystemMetrics(SM_CXCURSOR);
		height = GetSystemMetrics(SM_CYCURSOR);
		pitch = ((width + 31) / 32) * 4;
		size = pitch * height;

		and = new char[size];
		xor = new char[size];

		memset(and, 0xff, size);
		memset(xor, 0x00, size);

		cursor = CreateCursor(GetModuleHandle(NULL), 0, 0, width, height, and, xor);

		delete[] and;
		delete[] xor;
	}

	return cursor;
}
bool Fullscreen = false;
static BOOL DisableCursorPosHooking()
{
	CURSORINFO ci;
	if (G->disable_cursor_pos_hooking_if_hidden_and_fullscreen && Fullscreen && (G->hide_cursor || ((trampoline_GetCursorInfo(&ci) && (ci.hCursor == nullptr || !(ci.flags & CURSOR_SHOWING))))))
		return true;
	return false;
}
void UpdateClip()
{
	if (!G->upscaling_hooks_enabled || !G->disable_cursor_pos_hooking_if_hidden_and_fullscreen)
		return;
	CURSORINFO ci;
	if (Fullscreen && (G->hide_cursor || ((trampoline_GetCursorInfo(&ci) && (ci.hCursor == nullptr || !(ci.flags & CURSOR_SHOWING))))))
	{
		RECT rect;
		rect.top = 0;
		rect.left = 0;
		rect.right = G->GAME_CLIENTRECT_WIDTH;
		rect.bottom = G->GAME_CLIENTRECT_HEIGHT;
		trampoline_ClipCursor(&rect);
	}
}
void Clip(bool fullscreen)
{
	Fullscreen = fullscreen;
	Clip();
}
void Clip()
{
	if (G->SCREEN_UPSCALING < 1)
		return;
	if (!G->upscaling_hooks_enabled) {
		trampoline_ClipCursor(nullptr);
		return;
	}
	if (!G->disable_cursor_pos_hooking_if_hidden_and_fullscreen)
		return;
	CURSORINFO ci;
	if (Fullscreen && (G->hide_cursor || ((trampoline_GetCursorInfo(&ci) && (ci.hCursor == nullptr || !(ci.flags & CURSOR_SHOWING))))))
	{
		RECT rect;
		rect.top = 0;
		rect.left = 0;
		rect.right = G->GAME_CLIENTRECT_WIDTH;
		rect.bottom = G->GAME_CLIENTRECT_HEIGHT;
		trampoline_ClipCursor(&rect);

	}
	else
		trampoline_ClipCursor(nullptr);
}
// We hook the SetCursor call so that we can catch the current cursor that the
// game has set and return it in the GetCursorInfo call whenever the software
// cursor is visible but the hardware cursor is not.
static HCURSOR WINAPI Hooked_SetCursor(
	_In_opt_ HCURSOR hCursor)
{
	if ((current_cursor == nullptr) != (hCursor == nullptr))
		Clip();

	current_cursor = hCursor;

	if (G->osd_override_cursor && wndProcOverlay)
		return trampoline_SetCursor(wndProcOverlay->mOSDCursor);
	else if (G->hide_cursor)
		return trampoline_SetCursor(InvisibleCursor());
	else
		return trampoline_SetCursor(hCursor);
}

static HCURSOR WINAPI Hooked_GetCursor(void)
{
	if (G->hide_cursor || G->osd_override_cursor)
		return current_cursor;
	else
		return trampoline_GetCursor();
}

static BOOL WINAPI HideCursor_GetCursorInfo(
	_Inout_ PCURSORINFO pci)
{
	BOOL rc = trampoline_GetCursorInfo(pci);

	if (rc && (pci->flags & CURSOR_SHOWING))
		pci->hCursor = current_cursor;

	return rc;
}

static BOOL WINAPI Hooked_GetCursorInfo(
	_Inout_ PCURSORINFO pci)
{
	BOOL rc = HideCursor_GetCursorInfo(pci);
	RECT client;

	if (G->upscaling_hooks_enabled && get_tls()->upscaling_hooks_armed && rc && trampoline_GetClientRect(G->hWnd, &client) && client.right && client.bottom && !DisableCursorPosHooking())
	{
		pci->ptScreenPos.x = (pci->ptScreenPos.x * G->GAME_CLIENTRECT_WIDTH / client.right) + G->GAME_CLIENTRECT_LEFT + G->GAME_WINDOW_LEFT;
		pci->ptScreenPos.y = (pci->ptScreenPos.y * G->GAME_CLIENTRECT_HEIGHT / client.bottom) + G->GAME_CLIENTRECT_TOP + G->GAME_WINDOW_TOP;
	}

	return rc;
}

BOOL WINAPI CursorUpscalingBypass_GetCursorInfo(
	_Inout_ PCURSORINFO pci)
{
	if (G->cursor_upscaling_bypass)
	{
		// Still need to process hide_cursor logic:
		return HideCursor_GetCursorInfo(pci);
	}
	return GetCursorInfo(pci);
}
int __stdcall real_ShowCursor(BOOL bShow)
{
	return trampoline_ShowCursor(bShow);
}
BOOL __stdcall real_GetCursorInfo(PCURSORINFO pci)
{
	return trampoline_GetCursorInfo(pci);
}
SHORT __stdcall real_GetAsyncKeyState(int vKey)
{
	return trampoline_GetAsyncKeyState(vKey);
}
static BOOL WINAPI Hooked_ScreenToClient(_In_ HWND hWnd, LPPOINT lpPoint)
{
	BOOL rc;
	RECT client;
	bool translate = G->upscaling_hooks_enabled && get_tls()->upscaling_hooks_armed && lpPoint
		&& trampoline_GetClientRect(G->hWnd, &client)
		&& client.right && client.bottom && !DisableCursorPosHooking() 
		&& G->hWnd && G->hWnd == hWnd;

	if (translate)
	{
		// Scale back to original screen coordinates:
		lpPoint->x = (lpPoint->x - (G->GAME_CLIENTRECT_LEFT + G->GAME_WINDOW_LEFT)) * client.right / G->GAME_CLIENTRECT_WIDTH;
		lpPoint->y = (lpPoint->y - (G->GAME_CLIENTRECT_TOP + G->GAME_WINDOW_TOP)) * client.bottom / G->GAME_CLIENTRECT_HEIGHT;
	}

	rc = trampoline_ScreenToClient(hWnd, lpPoint);

	if (translate)
	{
		// Now scale to fake game coordinates:
		lpPoint->x = lpPoint->x * G->GAME_CLIENTRECT_WIDTH / client.right;
		lpPoint->y = lpPoint->y * G->GAME_CLIENTRECT_HEIGHT / client.bottom;
	}

	return rc;
}
static BOOL WINAPI Hooked_ClientToScreen(_In_ HWND hWnd, LPPOINT lpPoint)
{
	BOOL rc;
	RECT client;
	bool translate = G->upscaling_hooks_enabled && get_tls()->upscaling_hooks_armed && lpPoint
		&& trampoline_GetClientRect(G->hWnd, &client)
		&& client.right && client.bottom && !DisableCursorPosHooking() 
		&& G->hWnd && G->hWnd == hWnd;

	if (translate)
	{
		// Scale back to original screen coordinates:
		lpPoint->x = (lpPoint->x + (G->GAME_CLIENTRECT_LEFT + G->GAME_WINDOW_LEFT));
		lpPoint->y = (lpPoint->y + (G->GAME_CLIENTRECT_TOP + G->GAME_WINDOW_TOP));
		rc = TRUE;
	}
	else
		rc = trampoline_ScreenToClient(hWnd, lpPoint);
	return rc;
}
BOOL WINAPI CursorUpscalingBypass_ScreenToClient(_In_ HWND hWnd, LPPOINT lpPoint)
{
	if (G->cursor_upscaling_bypass)
		return trampoline_ScreenToClient(hWnd, lpPoint);
	return ScreenToClient(hWnd, lpPoint);
}

static BOOL WINAPI Hooked_GetClientRect(_In_ HWND hWnd, _Out_ LPRECT lpRect)
{
	BOOL rc = trampoline_GetClientRect(hWnd, lpRect);

	if (G->upscaling_hooks_enabled && get_tls()->upscaling_hooks_armed && rc && G->hWnd && hWnd == G->hWnd && lpRect != NULL)
	{
		lpRect->right = G->GAME_CLIENTRECT_WIDTH;
		lpRect->bottom = G->GAME_CLIENTRECT_HEIGHT;
	}
	LogDebug("Hooked_GetClientRect, rc - %i, upscaling_hooks_armed - %i, upscaling_hooks_enabled - %i, left - %i, top - %i, right - %i, bottom - %i \n", rc, get_tls()->upscaling_hooks_armed, G->upscaling_hooks_enabled, lpRect ? lpRect->left : -1, lpRect ? lpRect->top : -1, lpRect ? lpRect->right : -1, lpRect ? lpRect->bottom : -1);
	return rc;
}
static BOOL WINAPI Hooked_GetWindowRect(_In_ HWND hWnd, _Out_ LPRECT lpRect)
{
	BOOL rc = trampoline_GetWindowRect(hWnd, lpRect);

	if (G->upscaling_hooks_enabled && get_tls()->upscaling_hooks_armed && rc && G->hWnd && hWnd == G->hWnd && lpRect != NULL) {
		lpRect->left = G->GAME_WINDOW_LEFT;
		lpRect->top = G->GAME_WINDOW_TOP;
		lpRect->right = lpRect->left + G->GAME_WINDOW_WIDTH;
		lpRect->bottom = lpRect->top + G->GAME_WINDOW_HEIGHT;
	}
	LogDebug("Hooked_GetWindowRect, left - %i, top - %i, right - %i, bottom - %i \n", lpRect ? lpRect->left : -1, lpRect ? lpRect->top : -1, lpRect ? lpRect->right : -1, lpRect ? lpRect->bottom : -1);
	return rc;
}
static BOOL WINAPI Hooked_GetWindowInfo(_In_ HWND hWnd, _Inout_ PWINDOWINFO pwi)
{
	LogDebug("Hooked_GetWindowInfo \n");
	BOOL rc = trampoline_GetWindowInfo(hWnd, pwi);

	if (G->upscaling_hooks_enabled && get_tls()->upscaling_hooks_armed && rc && G->hWnd && hWnd == G->hWnd && pwi != NULL) {
		pwi->rcWindow.left = G->GAME_WINDOW_LEFT;
		pwi->rcWindow.top = G->GAME_WINDOW_TOP;
		pwi->rcWindow.right = pwi->rcWindow.left + G->GAME_WINDOW_WIDTH;
		pwi->rcWindow.bottom = pwi->rcWindow.top + G->GAME_WINDOW_HEIGHT;
		pwi->rcClient.left = G->GAME_CLIENTRECT_LEFT + G->GAME_WINDOW_LEFT;
		pwi->rcClient.top = G->GAME_CLIENTRECT_TOP + G->GAME_WINDOW_TOP;
		pwi->rcClient.right = pwi->rcClient.left + G->GAME_CLIENTRECT_WIDTH;
		pwi->rcClient.bottom = pwi->rcClient.top + G->GAME_CLIENTRECT_HEIGHT;
		if (G->GAME_WINDOW_STYLE_MASK != 0)
			pwi->dwStyle |= G->GAME_WINDOW_STYLE_MASK;
		if (G->GAME_WINDOW_STYLEEX_MASK != 0)
			pwi->dwExStyle |= G->GAME_WINDOW_STYLEEX_MASK;
	}
	
	return rc;
}
static int WINAPI Hooked_GetWindowRgn(_In_ HWND hWnd, _In_ HRGN hRgn)
{
	LogDebug("Hooked_GetWindowInfo \n");
	if (G->upscaling_hooks_enabled && get_tls()->upscaling_hooks_armed && G->hWnd && hWnd == G->hWnd)
	{
		hRgn = G->GAME_WINDOW_REGION;
		return SIMPLEREGION;
	}
	else
		trampoline_GetWindowRgn(hWnd, hRgn);
}
WNDPROC fOrigWndProc = NULL;
WNDPROC fPrevOrigWndProc = DefWindowProc;
static LONG_PTR WINAPI Hooked_SetWindowLongPtrAUpscaling(_In_ HWND hWnd, int nIndex, LONG_PTR dwNewLong)
{
	LogDebug("Hooked_SetWindowLongPtrA \n");
	if (G->hWnd == hWnd)
	{
		if (nIndex == GWLP_WNDPROC && fOrigWndProc)
		{
			LogDebug("GWL_WNDPROC \n");
			fPrevOrigWndProc = fOrigWndProc;
			fOrigWndProc = (WNDPROC)dwNewLong;
			return (LONG_PTR)fPrevOrigWndProc;
		}
		else if (nIndex == GWL_STYLE) {
			LogDebug("setting GWL_STYLE \n");
			if (G->GAME_WINDOW_STYLE_MASK != 0) {
				LONG_PTR ret = 0;
				G->GAME_WINDOW_STYLE_PREV_MASK = G->GAME_WINDOW_STYLE_MASK;
				G->GAME_WINDOW_STYLE_MASK = (dwNewLong & (WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU));
				ret = trampoline_SetWindowLongPtrA(hWnd, nIndex, dwNewLong &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU));
				ret |= G->GAME_WINDOW_STYLE_PREV_MASK;
				return ret;
			}
		}
		else if (nIndex == GWL_EXSTYLE) {
			LogDebug("setting GWL_EXSTYLE \n");
			if (G->GAME_WINDOW_STYLEEX_MASK != 0) {
				LONG_PTR ret = 0;
				G->GAME_WINDOW_STYLEEX_PREV_MASK = G->GAME_WINDOW_STYLEEX_MASK;
				G->GAME_WINDOW_STYLEEX_MASK = (dwNewLong & (WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE));
				ret = trampoline_SetWindowLongPtrA(hWnd, nIndex, dwNewLong &= ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE));
				ret |= G->GAME_WINDOW_STYLEEX_PREV_MASK;
				return ret;
			}
		}
	}
	return trampoline_SetWindowLongPtrA(hWnd, nIndex, dwNewLong);
}
static LONG_PTR WINAPI Hooked_SetWindowLongPtrA(_In_ HWND hWnd, int nIndex, LONG_PTR dwNewLong)
{
	LogDebug("Hooked_SetWindowLongPtrA \n");
	if (G->hWnd == hWnd)
	{
		if (nIndex == GWLP_WNDPROC && fOrigWndProc)
		{
			LogDebug("GWL_WNDPROC \n");
			fPrevOrigWndProc = fOrigWndProc;
			fOrigWndProc = (WNDPROC)dwNewLong;
			return (LONG_PTR)fPrevOrigWndProc;
		}
	}
	return trampoline_SetWindowLongPtrA(hWnd, nIndex, dwNewLong);
}
static LONG_PTR WINAPI Hooked_SetWindowLongPtrWUpscaling(_In_ HWND hWnd, int nIndex, LONG_PTR dwNewLong)
{
	LogDebug("Hooked_SetWindowLongPtrW \n");
	if (G->hWnd == hWnd)
	{
		if (nIndex == GWLP_WNDPROC && fOrigWndProc)
		{
			LogDebug("GWL_WNDPROC \n");
			fPrevOrigWndProc = fOrigWndProc;
			fOrigWndProc = (WNDPROC)dwNewLong;
			return (LONG_PTR)fPrevOrigWndProc;
		}else if (nIndex == GWL_STYLE) {
			LogDebug("setting GWL_STYLE \n");
			if (G->GAME_WINDOW_STYLE_MASK != 0) {
				LONG_PTR ret = 0;
				G->GAME_WINDOW_STYLE_PREV_MASK = G->GAME_WINDOW_STYLE_MASK;
				G->GAME_WINDOW_STYLE_MASK = (dwNewLong & (WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU));
				ret = trampoline_SetWindowLongPtrW(hWnd, nIndex, dwNewLong &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU));
				ret |= G->GAME_WINDOW_STYLE_PREV_MASK;
				return ret;
			}
		}
		else if (nIndex == GWL_EXSTYLE) {
			LogDebug("setting GWL_EXSTYLE \n");
			if (G->GAME_WINDOW_STYLEEX_MASK != 0) {
				LONG_PTR ret = 0;
				G->GAME_WINDOW_STYLEEX_PREV_MASK = G->GAME_WINDOW_STYLEEX_MASK;
				G->GAME_WINDOW_STYLEEX_MASK = (dwNewLong & (WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE));
				ret = trampoline_SetWindowLongPtrW(hWnd, nIndex, dwNewLong &= ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE));
				ret |= G->GAME_WINDOW_STYLEEX_PREV_MASK;
				return ret;
			}
		}
	}
	return trampoline_SetWindowLongPtrW(hWnd, nIndex, dwNewLong);
}
static LONG_PTR WINAPI Hooked_SetWindowLongPtrW(_In_ HWND hWnd, int nIndex, LONG_PTR dwNewLong)
{
	LogDebug("Hooked_SetWindowLongPtrW \n");
	if (G->hWnd == hWnd)
	{
		if (nIndex == GWLP_WNDPROC && fOrigWndProc)
		{
			LogDebug("GWL_WNDPROC \n");
			fPrevOrigWndProc = fOrigWndProc;
			fOrigWndProc = (WNDPROC)dwNewLong;
			return (LONG_PTR)fPrevOrigWndProc;
		}
	}
	return trampoline_SetWindowLongPtrW(hWnd, nIndex, dwNewLong);
}
static LONG WINAPI Hooked_SetWindowLongAUpscaling(_In_ HWND hWnd, int nIndex, LONG dwNewLong)
{
	LogDebug("Hooked_SetWindowLongA \n");
	if (G->hWnd == hWnd)
	{
		if (nIndex == -4 && fOrigWndProc)
		{
			LogDebug("GWL_WNDPROC \n");
			fPrevOrigWndProc = fOrigWndProc;
			fOrigWndProc = (WNDPROC)dwNewLong;
			return (LONG)fPrevOrigWndProc;
		}
		else if (nIndex == GWL_STYLE) {
			LogDebug("Setting GWL_STYLE \n");
			if (G->GAME_WINDOW_STYLE_MASK != 0) {
				LONG ret = 0;
				G->GAME_WINDOW_STYLE_PREV_MASK = G->GAME_WINDOW_STYLE_MASK;
				G->GAME_WINDOW_STYLE_MASK = (dwNewLong & (WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU));
				ret = trampoline_SetWindowLongA(hWnd, nIndex, dwNewLong &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU));
				ret |= G->GAME_WINDOW_STYLE_PREV_MASK;
				return ret;
			}
		}
		else if (nIndex == GWL_EXSTYLE) {
			LogDebug("setting GWL_EXSTYLE \n");
			if (G->GAME_WINDOW_STYLEEX_MASK != 0) {
				LONG ret = 0;
				G->GAME_WINDOW_STYLEEX_PREV_MASK = G->GAME_WINDOW_STYLEEX_MASK;
				G->GAME_WINDOW_STYLEEX_MASK = (dwNewLong & (WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE));
				ret = trampoline_SetWindowLongA(hWnd, nIndex, dwNewLong &= ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE));
				ret |= G->GAME_WINDOW_STYLEEX_PREV_MASK;
				return ret;
			}
		}
	}
	return trampoline_SetWindowLongA(hWnd, nIndex, dwNewLong);
}
static LONG WINAPI Hooked_SetWindowLongA(_In_ HWND hWnd, int nIndex, LONG dwNewLong)
{
	LogDebug("Hooked_SetWindowLongA \n");
	if (G->hWnd == hWnd)
	{
		if (nIndex == -4 && fOrigWndProc)
		{
			LogDebug("GWL_WNDPROC \n");
			fPrevOrigWndProc = fOrigWndProc;
			fOrigWndProc = (WNDPROC)dwNewLong;
			return (LONG)fPrevOrigWndProc;
		}
	}
	return trampoline_SetWindowLongA(hWnd, nIndex, dwNewLong);
}
static LONG WINAPI Hooked_SetWindowLongWUpscaling(_In_ HWND hWnd, int nIndex, LONG dwNewLong)
{
	LogDebug("Hooked_SetWindowLongW \n");
	if (G->hWnd == hWnd)
	{
		if (nIndex == -4 && fOrigWndProc)
		{
			LogDebug("GWL_WNDPROC \n");
			fPrevOrigWndProc = fOrigWndProc;
			fOrigWndProc = (WNDPROC)dwNewLong;
			return (LONG)fPrevOrigWndProc;
		}
		else if (nIndex == GWL_STYLE) {
			LogDebug("Setting GWL_STYLE \n");
			if (G->GAME_WINDOW_STYLE_MASK != 0) {
				LONG ret = 0;
				G->GAME_WINDOW_STYLE_PREV_MASK = G->GAME_WINDOW_STYLE_MASK;
				G->GAME_WINDOW_STYLE_MASK = (dwNewLong & (WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU));
				ret = trampoline_SetWindowLongW(hWnd, nIndex, dwNewLong &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU));
				ret |= G->GAME_WINDOW_STYLE_PREV_MASK;
				return ret;
			}
		}
		else if (nIndex == GWL_EXSTYLE) {
			LogDebug("setting GWL_EXSTYLE \n");
			if (G->GAME_WINDOW_STYLEEX_MASK != 0) {
				LONG ret = 0;
				G->GAME_WINDOW_STYLEEX_PREV_MASK = G->GAME_WINDOW_STYLEEX_MASK;
				G->GAME_WINDOW_STYLEEX_MASK = (dwNewLong & (WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE));
				ret = trampoline_SetWindowLongW(hWnd, nIndex, dwNewLong &= ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE));
				ret |= G->GAME_WINDOW_STYLEEX_PREV_MASK;
				return ret;
			}
		}
	}
	return trampoline_SetWindowLongW(hWnd, nIndex, dwNewLong);
}
static LONG WINAPI Hooked_SetWindowLongW(_In_ HWND hWnd, int nIndex, LONG dwNewLong)
{
	LogDebug("Hooked_SetWindowLongW \n");
	if (G->hWnd == hWnd)
	{
		if (nIndex == -4 && fOrigWndProc)
		{
			LogDebug("GWL_WNDPROC \n");
			fPrevOrigWndProc = fOrigWndProc;
			fOrigWndProc = (WNDPROC)dwNewLong;
			return (LONG)fPrevOrigWndProc;
		}
	}
	return trampoline_SetWindowLongW(hWnd, nIndex, dwNewLong);
}
static LONG_PTR WINAPI Hooked_GetWindowLongPtrAUpscaling(_In_ HWND hWnd, int nIndex)
{
	LogDebug("Hooked_GetWindowLongPtrA \n");
	LONG_PTR ret = trampoline_GetWindowLongPtrA(hWnd, nIndex);
	if (G->upscaling_hooks_enabled && get_tls()->upscaling_hooks_armed && G->hWnd == hWnd)
	{
		if (nIndex == GWLP_WNDPROC && fOrigWndProc)
		{
			LogDebug("GWL_WNDPROC \n");
			return (LONG_PTR)fOrigWndProc;
		}else if (G->GAME_WINDOW_STYLE_MASK != 0 && nIndex == GWL_STYLE)
		{
			LogDebug("GWL_STYLE \n");
			ret |= G->GAME_WINDOW_STYLE_MASK;
		}
		else if (G->GAME_WINDOW_STYLEEX_MASK != 0 && nIndex == GWL_EXSTYLE)
		{
			LogDebug("GWL_EXSTYLE \n");
			ret |= G->GAME_WINDOW_STYLEEX_MASK;
		}
	}
	return ret;
}
static LONG_PTR WINAPI Hooked_GetWindowLongPtrA(_In_ HWND hWnd, int nIndex)
{
	LogDebug("Hooked_GetWindowLongPtrA \n");
	LONG_PTR ret = trampoline_GetWindowLongPtrA(hWnd, nIndex);
	if (G->hWnd == hWnd)
	{
		if (nIndex == GWLP_WNDPROC && fOrigWndProc)
		{
			LogDebug("GWL_WNDPROC \n");
			return (LONG_PTR)fOrigWndProc;
		}
	}
	return ret;
}
static LONG_PTR WINAPI Hooked_GetWindowLongPtrWUpscaling(_In_ HWND hWnd, int nIndex)
{
	LogDebug("Hooked_GetWindowLongPtrW \n");
	LONG_PTR ret = trampoline_GetWindowLongPtrW(hWnd, nIndex);
	if (G->upscaling_hooks_enabled && get_tls()->upscaling_hooks_armed && G->hWnd == hWnd)
	{
		if (nIndex == GWLP_WNDPROC && fOrigWndProc)
		{
			LogDebug("GWL_WNDPROC \n");
			return (LONG_PTR)fOrigWndProc;
		}
		else if (G->GAME_WINDOW_STYLE_MASK != 0 && nIndex == GWL_STYLE)
		{
			LogDebug("GWL_STYLE \n");
			ret |= G->GAME_WINDOW_STYLE_MASK;
		}
		else if (G->GAME_WINDOW_STYLEEX_MASK != 0 && nIndex == GWL_EXSTYLE)
		{
			LogDebug("GWL_EXSTYLE \n");
			ret |= G->GAME_WINDOW_STYLEEX_MASK;
		}
	}
	return ret;
}
static LONG_PTR WINAPI Hooked_GetWindowLongPtrW(_In_ HWND hWnd, int nIndex)
{
	LogDebug("Hooked_GetWindowLongPtrW \n");
	LONG_PTR ret = trampoline_GetWindowLongPtrW(hWnd, nIndex);
	if (G->hWnd == hWnd)
	{
		if (nIndex == GWLP_WNDPROC && fOrigWndProc)
		{
			LogDebug("GWL_WNDPROC \n");
			return (LONG_PTR)fOrigWndProc;
		}
	}
	return ret;
}
static LONG WINAPI Hooked_GetWindowLongAUpscaling(_In_ HWND hWnd, int nIndex)
{
	LogDebug("Hooked_GetWindowLongA \n");
	LONG ret = trampoline_GetWindowLongA(hWnd, nIndex);
	if (G->upscaling_hooks_enabled && get_tls()->upscaling_hooks_armed && G->hWnd == hWnd)
	{
		if (nIndex == -4 && fOrigWndProc)
		{
			LogDebug("GWL_WNDPROC \n");
			return (LONG)fOrigWndProc;
		}
		else if (G->GAME_WINDOW_STYLE_MASK != 0 && nIndex == GWL_STYLE)
		{
			LogDebug("GWL_STYLE \n");
			ret |= G->GAME_WINDOW_STYLE_MASK;
		}
		else if (G->GAME_WINDOW_STYLEEX_MASK != 0 && nIndex == GWL_EXSTYLE)
		{
			LogDebug("GWL_EXSTYLE \n");
			ret |= G->GAME_WINDOW_STYLEEX_MASK;
		}
	}
	return ret;
}
static LONG WINAPI Hooked_GetWindowLongA(_In_ HWND hWnd, int nIndex)
{
	LogDebug("Hooked_GetWindowLongA \n");
	LONG ret = trampoline_GetWindowLongA(hWnd, nIndex);
	if (G->hWnd == hWnd)
	{
		if (nIndex == -4 && fOrigWndProc)
		{
			LogDebug("GWL_WNDPROC \n");
			return (LONG)fOrigWndProc;
		}
	}
	return ret;
}
static LONG WINAPI Hooked_GetWindowLongWUpscaling(_In_ HWND hWnd, int nIndex)
{
	LogDebug("Hooked_GetWindowLongW \n");
	LONG ret = trampoline_GetWindowLongW(hWnd, nIndex);
	if (G->upscaling_hooks_enabled && get_tls()->upscaling_hooks_armed && G->hWnd == hWnd)
	{
		if (nIndex == -4 && fOrigWndProc)
		{
			LogDebug("GWL_WNDPROC \n");
			return (LONG)fOrigWndProc;
		}
		else if (G->GAME_WINDOW_STYLE_MASK != 0 && nIndex == GWL_STYLE)
		{
			LogDebug("GWL_STYLE \n");
			ret |= G->GAME_WINDOW_STYLE_MASK;
		}
		else if (G->GAME_WINDOW_STYLEEX_MASK != 0 && nIndex == GWL_EXSTYLE)
		{
			LogDebug("GWL_EXSTYLE \n");
			ret |= G->GAME_WINDOW_STYLEEX_MASK;
		}
	}
	return ret;
}
static LONG WINAPI Hooked_GetWindowLongW(_In_ HWND hWnd, int nIndex)
{
	LogDebug("Hooked_GetWindowLongW \n");
	LONG ret = trampoline_GetWindowLongW(hWnd, nIndex);
	if (G->hWnd == hWnd)
	{
		if (nIndex == -4 && fOrigWndProc)
		{
			LogDebug("GWL_WNDPROC \n");
			return (LONG)fOrigWndProc;
		}
	}
	return ret;
}
BOOL __stdcall real_GetClientRect(HWND hWnd, LPRECT lpRect)
{
	return trampoline_GetClientRect(hWnd, lpRect);
}

BOOL __stdcall real_GetWindowInfo(HWND hWnd, PWINDOWINFO pwi)
{
	return trampoline_GetWindowInfo(hWnd, pwi);
}

BOOL __stdcall real_ClipCursor(const RECT* lpRect)
{
	return trampoline_ClipCursor(lpRect);
}

BOOL __stdcall real_GetCursorPos(LPPOINT lpPoint)
{
	return trampoline_GetCursorPos(lpPoint);
}

HCURSOR __stdcall real_SetCursor(HCURSOR hCursor)
{
	return trampoline_SetCursor(hCursor);
}

HCURSOR __stdcall real_GetCursor(void)
{
	return trampoline_GetCursor();
}

void SetCurrentCursor()
{
	trampoline_SetCursor(current_cursor);
}

//LONG_PTR __stdcall real_GetWindowLongPtrW(HWND hWnd, int nIndex)
//{
//	return trampoline_GetWindowLongPtrW(hWnd, nIndex);
//}
//
//LONG_PTR __stdcall real_SetWindowLongPtrW(HWND hWnd, int nIndex, LONG_PTR dwNewLong)
//{
//	return trampoline_SetWindowLongPtrW(hWnd, nIndex, dwNewLong);
//}

BOOL WINAPI CursorUpscalingBypass_GetClientRect(_In_ HWND hWnd, _Out_ LPRECT lpRect)
{
	if (G->cursor_upscaling_bypass)
		return trampoline_GetClientRect(hWnd, lpRect);
	return GetClientRect(hWnd, lpRect);
}

static BOOL WINAPI Hooked_GetCursorPos(_Out_ LPPOINT lpPoint)
{
	BOOL res = trampoline_GetCursorPos(lpPoint);
	RECT client;
	if (lpPoint && res && G->upscaling_hooks_enabled && get_tls()->upscaling_hooks_armed && trampoline_GetClientRect(G->hWnd, &client) && client.right && client.bottom && !DisableCursorPosHooking())
	{
		// This should work with all games that uses this function to gatter the mouse coords
		// Tested with witcher 3 and dreamfall chapters
		// TODO: Maybe there is a better way than use globals for the original game resolution
		lpPoint->x = (lpPoint->x * G->GAME_CLIENTRECT_WIDTH / client.right) + G->GAME_CLIENTRECT_LEFT + G->GAME_WINDOW_LEFT;
		lpPoint->y = (lpPoint->y * G->GAME_CLIENTRECT_HEIGHT / client.bottom) + G->GAME_CLIENTRECT_TOP + G->GAME_WINDOW_TOP;
	}

	return res;
}

static BOOL WINAPI Hooked_SetCursorPos(_In_ int X, _In_ int Y)
{
	RECT client;
	if (G->upscaling_hooks_enabled && get_tls()->upscaling_hooks_armed && trampoline_GetClientRect(G->hWnd, &client) && !DisableCursorPosHooking())
	{
		// TODO: Maybe there is a better way than use globals for the original game resolution
		const int new_x = ((X - (G->GAME_CLIENTRECT_LEFT + G->GAME_WINDOW_LEFT)) * client.right / G->GAME_CLIENTRECT_WIDTH);
		const int new_y = ((Y - (G->GAME_CLIENTRECT_TOP + G->GAME_WINDOW_TOP)) * client.bottom / G->GAME_CLIENTRECT_HEIGHT);
		return trampoline_SetCursorPos(new_x, new_y);
	}
	else
		return trampoline_SetCursorPos(X, Y);
}

// DefWindowProc can bypass our SetCursor hook, which means that some games
// such would continue showing the hardware cursor, and our knowledge of what
// cursor was supposed to be set may be inaccurate (e.g. Akiba's Trip doesn't
// hide the cursor and sometimes the software cursor uses the busy cursor
// instead of the arrow cursor). We fix this by hooking DefWindowProc and
// processing WM_SETCURSOR message just as the original DefWindowProc would
// have done, but without bypassing our SetCursor hook.
//
// An alternative to hooking DefWindowProc in this manner might be to use
// SetWindowsHookEx since it can also hook window messages.
static LRESULT WINAPI Hooked_DefWindowProc(
	_In_ HWND   hWnd,
	_In_ UINT   Msg,
	_In_ WPARAM wParam,
	_In_ LPARAM lParam,
	lpfnDefWindowProc trampoline_DefWindowProc)
{

	HWND parent = NULL;
	HCURSOR cursor = NULL;
	LPARAM ret = 0;
	bool upscaling_hooks_armed = false;
	if (Msg == WM_SETCURSOR) {
		// XXX: Should we use GetParent or GetAncestor? GetParent can
		// return an "owner" window, while GetAncestor only returns
		// parents... Not sure which the official DefWindowProc uses,
		// but I suspect the answer is GetAncestor, so go with that:
		parent = GetAncestor(hWnd, GA_PARENT);

		if (parent) {
			// Pass the message to the parent window, just like the
			// real DefWindowProc does. This may call back in here
			// if the parent also doesn't handle this message, and
			// we stop processing if the parent handled it.
			ret = SendMessage(parent, Msg, wParam, lParam);
			if (ret) {
				get_tls()->def_wndproc_called = true;
				return ret;
			}
		}

		// If the mouse is in the client area and the window class has
		// a cursor associated with it we set that. This will call into
		// our hooked version of SetCursor (whereas the real
		// DefWindowProc would bypass that) so that we can track the
		// current cursor set by the game and force the hardware cursor
		// to remain hidden.
		if ((lParam & 0xffff) == HTCLIENT) {
			cursor = (HCURSOR)GetClassLongPtr(hWnd, GCLP_HCURSOR);
			if (cursor)
				SetCursor(cursor);
		} else {
			// Not in client area. We could continue emulating
			// DefWindowProc by setting an arrow cursor, bypassing
			// our hook to set the *real* hardware cursor, but
			// since the real DefWindowProc already bypasses our
			// hook let's just call that and allow it to take care
			// of any other edge cases we may not know about (like
			// HTERROR):
			ret = trampoline_DefWindowProc(hWnd, Msg, wParam, lParam);
			get_tls()->def_wndproc_called = true;
			return ret;
		}
		get_tls()->def_wndproc_called = true;
		// Return false to allow children to set their class cursor:
		return FALSE;
	}
	if (G->hWnd && G->hWnd == hWnd && G->SCREEN_UPSCALING > 0)
	{
		MINMAXINFO* minmax = nullptr;
		WINDOWPOS* pPos = nullptr;
		STYLESTRUCT* pStyle = nullptr;
		NCCALCSIZE_PARAMS* pParams = nullptr;
		RECT* pRect = nullptr;
		switch (Msg)
		{
		case WM_GETMINMAXINFO:
			minmax = (MINMAXINFO*)lParam;
			MINMAXINFO prevminmax = *minmax;
			minmax->ptMaxPosition.x = 0;
			minmax->ptMaxPosition.y = 0;
			if (G->SCREEN_WIDTH > 0)
			{
				minmax->ptMaxPosition.x = G->SCREEN_WIDTH;
				minmax->ptMaxPosition.y = G->SCREEN_HEIGHT;
				minmax->ptMaxTrackSize.x = G->SCREEN_WIDTH;
				minmax->ptMaxTrackSize.y = G->SCREEN_HEIGHT;
			}
			upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
			get_tls()->upscaling_hooks_armed = false;
			ret = trampoline_DefWindowProc(hWnd, Msg, wParam, (LPARAM)minmax);
			get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
			if (get_tls()->calling_orig_wndproc) {
				*minmax = prevminmax;
			}
			get_tls()->def_wndproc_called = true;
			return ret;
		case WM_NCCALCSIZE:
			if (wParam == TRUE)
			{
				pParams = (NCCALCSIZE_PARAMS*)lParam;
				NCCALCSIZE_PARAMS prevParams = *pParams;
				if (G->SCREEN_WIDTH > 0)
				{
					pParams->rgrc[0].left = 0;
					pParams->rgrc[0].right = G->SCREEN_WIDTH;
					pParams->rgrc[0].top = 0;
					pParams->rgrc[0].bottom = G->SCREEN_HEIGHT;

					pParams->rgrc[1].left = 0;
					pParams->rgrc[1].right = G->SCREEN_WIDTH;
					pParams->rgrc[1].top = 0;
					pParams->rgrc[1].bottom = G->SCREEN_HEIGHT;

					pParams->rgrc[2].left = 0;
					pParams->rgrc[2].right = G->SCREEN_WIDTH;
					pParams->rgrc[2].top = 0;
					pParams->rgrc[2].bottom = G->SCREEN_HEIGHT;

					pParams->lppos->x = 0;
					pParams->lppos->y = 0;
					pParams->lppos->cx = G->SCREEN_WIDTH;
					pParams->lppos->cy = G->SCREEN_HEIGHT;
				}
				get_tls()->upscaling_hooks_armed = false;
				ret = trampoline_DefWindowProc(hWnd, Msg, wParam, (LPARAM)pParams);
				get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
				if (get_tls()->calling_orig_wndproc)
				{
					*pParams = prevParams;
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
								//real_SetWindowLongPtrW(G->hWnd, GWLP_WNDPROC, (LONG_PTR)DefWindowProc);
								LONG_PTR lStyle = wi.dwStyle;
								lStyle &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU);
								SetStyle(lStyle);
								//real_SetWindowLongPtrW(G->hWnd, GWL_STYLE, lStyle);
								SetWndProc(fProxyUpscalingWndProc);
								//real_SetWindowLongPtrW(G->hWnd, GWLP_WNDPROC, (LONG_PTR)fProxyWndProc);
							}
						}
						if (G->GAME_WINDOW_STYLEEX_MASK == 0)
						{
							G->GAME_WINDOW_STYLEEX_MASK = (wi.dwExStyle & (WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE));
							if (wi.dwExStyle & (WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE))
							{
								SetWndProc(DefWindowProc);
								//real_SetWindowLongPtrW(G->hWnd, GWLP_WNDPROC, (LONG_PTR)DefWindowProc);
								LONG_PTR lExStyle = wi.dwExStyle;
								lExStyle &= ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE);
								SetExStyle(lExStyle);
								//real_SetWindowLongPtrW(G->hWnd, GWL_EXSTYLE, lExStyle);
								SetWndProc(fProxyUpscalingWndProc);
								//real_SetWindowLongPtrW(G->hWnd, GWLP_WNDPROC, (LONG_PTR)fProxyWndProc);
							}
						}
					}
					RECT rc;
					SetRectEmpty(&rc);
					BOOL fRc = false;
					fRc = AdjustWindowRectEx(&rc, (wi.dwStyle |= G->GAME_WINDOW_STYLE_MASK), !!GetMenu(G->hWnd), (wi.dwExStyle |= G->GAME_WINDOW_STYLEEX_MASK));
					if (fRc) {
						pParams->rgrc[0].left = G->GAME_WINDOW_LEFT - rc.left;
						pParams->rgrc[0].top = G->GAME_WINDOW_TOP - rc.top;
						pParams->rgrc[0].right = G->GAME_WINDOW_LEFT + G->GAME_WINDOW_WIDTH - rc.right;
						pParams->rgrc[0].bottom = G->GAME_WINDOW_TOP + G->GAME_WINDOW_HEIGHT - rc.bottom;
					}
				}
				else {
					pParams->rgrc[0].left = 0;
					pParams->rgrc[0].top = 0;
					pParams->rgrc[0].right = G->SCREEN_WIDTH;
					pParams->rgrc[0].bottom = G->SCREEN_HEIGHT;
				}
			}
			else
			{
				pRect = (RECT*)lParam;
				RECT prevRect = *pRect;
				if (G->SCREEN_WIDTH > 0)
				{
					pRect->left = 0;
					pRect->right = G->SCREEN_WIDTH;
					pRect->top = 0;
					pRect->bottom = G->SCREEN_HEIGHT;
				}
				upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
				get_tls()->upscaling_hooks_armed = false;
				ret = trampoline_DefWindowProc(hWnd, Msg, wParam, (LPARAM)pRect);
				get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
				if (get_tls()->calling_orig_wndproc)
					*pRect = prevRect;
			}
			get_tls()->def_wndproc_called = true;
			return ret;
		case WM_STYLECHANGING:
		case WM_STYLECHANGED:
			upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
			get_tls()->upscaling_hooks_armed = false;
			pStyle = (STYLESTRUCT*)lParam;
			STYLESTRUCT prevStyle = *pStyle;
			if (wParam == GWL_STYLE) {
				pStyle->styleOld &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU);
				pStyle->styleNew &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU);
				ret = trampoline_DefWindowProc(hWnd, Msg, wParam, (LPARAM)pStyle);
				if (get_tls()->calling_orig_wndproc)
				{
					pStyle->styleOld = prevStyle.styleOld;
					pStyle->styleNew = prevStyle.styleNew;
				}
			}else if (wParam == GWL_EXSTYLE) {
				pStyle->styleOld &= ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE);
				pStyle->styleNew &= ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE);
				ret = trampoline_DefWindowProc(hWnd, Msg, wParam, (LPARAM)pStyle);
				if (get_tls()->calling_orig_wndproc)
				{
					pStyle->styleOld = prevStyle.styleOld;
					pStyle->styleNew = prevStyle.styleNew;
				}
			}else
				ret = trampoline_DefWindowProc(hWnd, Msg, wParam, (LPARAM)pStyle);
			get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
			get_tls()->def_wndproc_called = true;
			return ret;
		case WM_MOVE:
			upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
			get_tls()->upscaling_hooks_armed = false;
			ret = trampoline_DefWindowProc(hWnd, Msg, wParam, MAKELPARAM(0, 0));
			get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
			get_tls()->def_wndproc_called = true;
			return ret;
		case WM_SIZE:
			if (G->SCREEN_WIDTH > 0) {
				upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
				get_tls()->upscaling_hooks_armed = false;
				ret = trampoline_DefWindowProc(hWnd, Msg, wParam, MAKELPARAM(G->SCREEN_WIDTH, G->SCREEN_HEIGHT));
				get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
				get_tls()->def_wndproc_called = true;
				return ret;
			}
			break;
		case WM_WINDOWPOSCHANGING:
		case WM_WINDOWPOSCHANGED:
			pPos = (WINDOWPOS*)lParam;
			WINDOWPOS prevPos = *pPos;
			pPos->x = 0;
			pPos->y = 0;
			if (G->SCREEN_WIDTH > 0 && pPos->cx != 0 && pPos->cy != 0)
			{
				pPos->cx = G->SCREEN_WIDTH;
				pPos->cy = G->SCREEN_HEIGHT;
			}
			upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
			get_tls()->upscaling_hooks_armed = false;
			ret = trampoline_DefWindowProc(hWnd, Msg, wParam, (LPARAM)pPos);
			get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
			if (get_tls()->calling_orig_wndproc) {
				*pPos = prevPos;
				if (!(pPos->flags & SWP_NOMOVE) && (G->GAME_WINDOW_LEFT_PREV != G->GAME_WINDOW_LEFT || G->GAME_WINDOW_TOP_PREV != G->GAME_WINDOW_TOP))
					SendMessage(G->hWnd, WM_MOVE, 0, MAKELPARAM(G->GAME_WINDOW_LEFT, G->GAME_WINDOW_TOP));

				if (!(pPos->flags & SWP_NOSIZE) && (G->GAME_WINDOW_WIDTH_PREV != G->GAME_WINDOW_WIDTH || G->GAME_WINDOW_HEIGHT_PREV != G->GAME_WINDOW_HEIGHT))
					SendMessage(G->hWnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM(G->GAME_WINDOW_WIDTH, G->GAME_WINDOW_HEIGHT));
			}
			get_tls()->def_wndproc_called = true;
			return ret;
		}
		upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
		get_tls()->upscaling_hooks_armed = false;
		ret = trampoline_DefWindowProc(hWnd, Msg, wParam, lParam);
		get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
		get_tls()->def_wndproc_called = true;
		return ret;
	}
	return trampoline_DefWindowProc(hWnd, Msg, wParam, lParam);
}

static LRESULT WINAPI Hooked_DefWindowProcA(_In_ HWND hWnd, _In_ UINT Msg, _In_ WPARAM wParam, _In_ LPARAM lParam)
{
	return Hooked_DefWindowProc(hWnd, Msg, wParam, lParam, trampoline_DefWindowProcA);
}

static LRESULT WINAPI Hooked_DefWindowProcW(_In_ HWND hWnd, _In_ UINT Msg, _In_ WPARAM wParam, _In_ LPARAM lParam)
{
	return Hooked_DefWindowProc(hWnd, Msg, wParam, lParam, trampoline_DefWindowProcW);
}
bool heuristic_could_be_possible_resolution(unsigned width, unsigned height)
{
	// Exclude very small resolutions:
	if (width < 640 || height < 480)
		return false;

	// Assume square textures are not a resolution, like 3D Vision:
	if (width == height)
		return false;

	//// Special case for WATCH_DOGS2 1.09.154 update, which creates 16384 x 4096
	//// shadow maps on ultra that are mistaken for the resolution. I don't
	//// think that 4 is ever a valid aspect radio, so exclude it:
	//if (width == height * 4)
	//	return false;

	////GTA V seems to do something simlar, but with a height 4x the width
	//if (height == width * 4)
	//	return false;
	for (int x = 0; x < G->excluded_stereo_aspect_ratios.size(); x++)
	{
		if (((float)width / (float)height) == G->excluded_stereo_aspect_ratios[x])
			return false;
	}
	for (int x = 0; x < G->additional_excluded_game_res_aspect_ratios.size(); x++)
	{
		if (((float)width / (float)height) == G->additional_excluded_game_res_aspect_ratios[x])
			return false;
	}
	return true;
}
WNDPROC GetWndProc()
{
#ifdef _WIN64
	return (WNDPROC)trampoline_GetWindowLongPtrW(G->hWnd, GWLP_WNDPROC);
#else
	return (WNDPROC)trampoline_GetWindowLongW(G->hWnd, GWL_WNDPROC);
#endif
	
}
void SetWndProc(WNDPROC wndproc)
{
#ifdef _WIN64
	trampoline_SetWindowLongPtrW(G->hWnd, GWLP_WNDPROC, (LONG_PTR)wndproc);
#else
	trampoline_SetWindowLongW(G->hWnd, GWL_WNDPROC, (LONG)wndproc);
#endif
}
void SetStyle(DWORD style)
{
#ifdef _WIN64
	trampoline_SetWindowLongPtrW(G->hWnd, GWL_STYLE, style);
#else
	trampoline_SetWindowLongW(G->hWnd, GWL_STYLE, style);
#endif
}
void SetExStyle(DWORD exstyle)
{
#ifdef _WIN64
	trampoline_SetWindowLongPtrW(G->hWnd, GWL_EXSTYLE, exstyle);
#else
	trampoline_SetWindowLongW(G->hWnd, GWL_EXSTYLE, exstyle);
#endif
}
//LRESULT CALLBACK fPassthroughWndProc(HWND hwnd, UINT umessage, WPARAM wparam, LPARAM lparam)
//{
//	return trampoline_DefWindowProcW(G->hWnd, umessage, wparam, lparam);
//}
std::unordered_map<int, std::unordered_set<int>> key_bypass;
static std::vector<BYTE> lpb;
static UINT lpbSize = 0;
OverlayDMIMGUITruGame* wndProcOverlay = nullptr;
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK fProxyWndProc(HWND hwnd, UINT umessage, WPARAM wparam, LPARAM lparam)
{
	LogInfo(" fProxyWndProc message - %i \n", umessage);
	if (hwnd == G->hWnd)
	{
		std::unordered_map<int, std::unordered_set<int>>::iterator i;
		LRESULT ret;
		if (umessage == WM_INPUT)
		{
			GetRawInputData((HRAWINPUT)lparam, RID_INPUT, nullptr, &lpbSize, sizeof(RAWINPUTHEADER));
			if (lpb.size() < lpbSize)
				lpb = std::vector<BYTE>(lpbSize, 0);
		}

		boost::asio::thread_pool* pool = get_save_config_pool();
		switch (umessage)
		{

		case WM_DESTROY:
			if (pool)
			{
				boost::asio::post(*pool, []()
					{
						SaveConfig();
					});
			}
			break;
		case WM_INPUT:
			GetRawInputData((HRAWINPUT)lparam, RID_INPUT, lpb.data(), &lpbSize, sizeof(RAWINPUTHEADER));
			if (((RAWINPUT*)lpb.data())->header.dwType == RIM_TYPEKEYBOARD)
			{
				i = key_bypass.find(((RAWINPUT*)lpb.data())->data.keyboard.VKey);
				if (i != key_bypass.end()) {
					for (auto key : i->second) {
						if (trampoline_GetAsyncKeyState(key) & 0x8000)
						{
							return DefWindowProc(hwnd, umessage, wparam, lparam);
						}
					}
				}
			}
			break;
		};
		if (umessage >= WM_KEYFIRST && umessage <= WM_KEYLAST)
		{
			i = key_bypass.find(wparam);
			if (i != key_bypass.end()) {
				for (auto key : i->second) {
					if (trampoline_GetAsyncKeyState(key) & 0x8000)
					{
						return DefWindowProc(hwnd, umessage, wparam, lparam);
					}
				}
			}
		}
		if (G->gDirectMode == DirectMode::Spatial_Labs && umessage >= WM_MOUSEFIRST && umessage <= WM_MOUSELAST)
		{
			if (wndProcOverlay && G->osd_override_cursor) {
				return ImGui_ImplWin32_WndProcHandler(hwnd, umessage, wparam, lparam);
			}
		}
	}
	return CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, lparam);
}
LRESULT CALLBACK fProxyUpscalingWndProc(HWND hwnd, UINT umessage, WPARAM wparam, LPARAM lparam)
{
	if (G->hWnd && hwnd == G->hWnd)
	{
		LRESULT res = 0;
		//if (get_tls()->bypass_orig_wndproc)
			//return trampoline_DefWindowProcW(hwnd, umessage, wparam, lparam);
		bool upscaling_hooks_armed = false;
		bool calling_orig_wndproc = false;
		bool def_wndproc_called = get_tls()->def_wndproc_called;
		WINDOWPOS* pPos = nullptr;
		STYLESTRUCT* pStyle = nullptr;
		STYLESTRUCT prevStyle;
		RECT* pRect = nullptr;
		NCCALCSIZE_PARAMS* pParams = nullptr;
		MINMAXINFO* minmax = nullptr;
		UINT l = 0;
		UINT h = 0;
		std::unordered_map<int, std::unordered_set<int>>::iterator i;
		LRESULT ret;
		if (umessage == WM_INPUT)
		{
			GetRawInputData((HRAWINPUT)lparam, RID_INPUT, nullptr, &lpbSize, sizeof(RAWINPUTHEADER));
			if (lpb.size() < lpbSize)
				lpb = std::vector<BYTE>(lpbSize, 0);
		}
		boost::asio::thread_pool* pool = get_save_config_pool();
		HackerUpscalingSwapChain* pHackerSwapChain = nullptr;
		switch (umessage)
		{
		case WM_Geo11Upscaling:
			pHackerSwapChain = (HackerUpscalingSwapChain*)lparam;
			pHackerSwapChain->InitUpscaling();
			return 0;
		case WM_DESTROY:
			if (pool)
			{
				boost::asio::post(*pool, []()
					{
						SaveConfig();
					});
			}
			break;
		case WM_INPUT:
			GetRawInputData((HRAWINPUT)lparam, RID_INPUT, lpb.data(), &lpbSize, sizeof(RAWINPUTHEADER));
			if (((RAWINPUT*)lpb.data())->header.dwType == RIM_TYPEKEYBOARD)
			{
 				i = key_bypass.find(((RAWINPUT*)lpb.data())->data.keyboard.VKey);
				if (i != key_bypass.end()) {
					for (auto key : i->second) {
						if (trampoline_GetAsyncKeyState(key) & 0x8000)
						{
							return trampoline_DefWindowProcW(hwnd, umessage, wparam, lparam);
						}
					}
				}
			}
			break;
		case WM_NCCALCSIZE:
			if (wparam == TRUE)
			{
				pParams = (NCCALCSIZE_PARAMS*)lparam;
				if (G->GAME_WINDOW_WIDTH > 0)
				{
					pParams->rgrc[0].left = G->GAME_WINDOW_LEFT;
					pParams->rgrc[0].right = G->GAME_WINDOW_LEFT + G->GAME_WINDOW_WIDTH;
					pParams->rgrc[0].top = G->GAME_WINDOW_TOP;
					pParams->rgrc[0].bottom = G->GAME_WINDOW_TOP + G->GAME_WINDOW_HEIGHT;

					if (G->GAME_WINDOW_LEFT_PREV >= 0)
					{
						pParams->rgrc[1].left = G->GAME_WINDOW_LEFT_PREV;
						pParams->rgrc[1].right = G->GAME_WINDOW_LEFT_PREV + G->GAME_WINDOW_WIDTH_PREV;
						pParams->rgrc[1].top = G->GAME_WINDOW_TOP_PREV;
						pParams->rgrc[1].bottom = G->GAME_WINDOW_TOP_PREV + G->GAME_WINDOW_HEIGHT_PREV;
					}

					pParams->rgrc[2].left = G->GAME_CLIENTRECT_LEFT;
					pParams->rgrc[2].right = G->GAME_CLIENTRECT_LEFT + G->GAME_CLIENTRECT_WIDTH;
					pParams->rgrc[2].top = G->GAME_CLIENTRECT_TOP;
					pParams->rgrc[2].bottom = G->GAME_CLIENTRECT_TOP + G->GAME_CLIENTRECT_HEIGHT;

					pParams->lppos->x = G->GAME_WINDOW_LEFT;
					pParams->lppos->y = G->GAME_WINDOW_TOP;
					pParams->lppos->cx = G->GAME_WINDOW_WIDTH;
					pParams->lppos->cy = G->GAME_WINDOW_HEIGHT;
				}
				upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
				calling_orig_wndproc = get_tls()->calling_orig_wndproc;
				get_tls()->upscaling_hooks_armed = true;
				get_tls()->calling_orig_wndproc = true;
				get_tls()->def_wndproc_called = false;
				res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, (LPARAM)pParams);
				get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
				get_tls()->calling_orig_wndproc = calling_orig_wndproc;
				if (!get_tls()->def_wndproc_called)
				{
					if (res == 0)
					{
						G->GAME_CLIENTRECT_LEFT = 0;
						G->GAME_CLIENTRECT_TOP = 0;
						G->GAME_CLIENTRECT_RIGHT = 0;
						G->GAME_CLIENTRECT_BOTTOM = 0;

						G->GAME_CLIENTRECT_WIDTH = G->GAME_WINDOW_WIDTH;
						G->GAME_CLIENTRECT_HEIGHT = G->GAME_WINDOW_HEIGHT;
					}
					else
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
									//real_SetWindowLongPtrW(G->hWnd, GWLP_WNDPROC, (LONG_PTR)DefWindowProc);
									SetWndProc(DefWindowProc);
									LONG_PTR lStyle = wi.dwStyle;
									lStyle &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU);
									//real_SetWindowLongPtrW(G->hWnd, GWL_STYLE, lStyle);
									SetStyle(lStyle);
									//real_SetWindowLongPtrW(G->hWnd, GWLP_WNDPROC, (LONG_PTR)fProxyWndProc);
									SetWndProc(fProxyUpscalingWndProc);
								}
							}
							if (G->GAME_WINDOW_STYLEEX_MASK == 0)
							{
								G->GAME_WINDOW_STYLEEX_MASK = (wi.dwExStyle & (WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE));
								if (wi.dwExStyle & (WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE))
								{
									//real_SetWindowLongPtrW(G->hWnd, GWLP_WNDPROC, (LONG_PTR)DefWindowProc);
									SetWndProc(DefWindowProc);
									LONG_PTR lExStyle = wi.dwExStyle;
									lExStyle &= ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE);
									//real_SetWindowLongPtrW(G->hWnd, GWL_EXSTYLE, lExStyle);
									SetExStyle(lExStyle);
									//real_SetWindowLongPtrW(G->hWnd, GWLP_WNDPROC, (LONG_PTR)fProxyWndProc);
									SetWndProc(fProxyUpscalingWndProc);
								}
							}
						}
						RECT rc;
						SetRectEmpty(&rc);
						BOOL fRc = false;
						fRc = AdjustWindowRectEx(&rc, (wi.dwStyle |= G->GAME_WINDOW_STYLE_MASK), !!GetMenu(G->hWnd), (wi.dwExStyle |= G->GAME_WINDOW_STYLEEX_MASK));
						if (fRc) {
							G->GAME_CLIENTRECT_LEFT = G->GAME_WINDOW_LEFT - rc.left;
							G->GAME_CLIENTRECT_TOP = G->GAME_WINDOW_TOP - rc.top;
							G->GAME_CLIENTRECT_RIGHT = G->GAME_WINDOW_LEFT + G->GAME_WINDOW_WIDTH - rc.right;
							G->GAME_CLIENTRECT_BOTTOM = G->GAME_WINDOW_TOP + G->GAME_WINDOW_HEIGHT - rc.bottom;
						}
						G->GAME_CLIENTRECT_WIDTH = G->GAME_CLIENTRECT_RIGHT - G->GAME_CLIENTRECT_LEFT;
						G->GAME_CLIENTRECT_HEIGHT = G->GAME_CLIENTRECT_BOTTOM - G->GAME_CLIENTRECT_TOP;
					}
				}
				else{
					G->GAME_CLIENTRECT_LEFT = pParams->rgrc[0].left - G->GAME_WINDOW_LEFT;
					G->GAME_CLIENTRECT_TOP = pParams->rgrc[0].top - G->GAME_WINDOW_TOP;
					G->GAME_CLIENTRECT_RIGHT = G->GAME_WINDOW_LEFT + G->GAME_WINDOW_WIDTH - pParams->rgrc[0].right;
					G->GAME_CLIENTRECT_BOTTOM = G->GAME_WINDOW_TOP + G->GAME_WINDOW_HEIGHT - pParams->rgrc[0].bottom;

					G->GAME_CLIENTRECT_WIDTH = pParams->rgrc[0].right - pParams->rgrc[0].left;
					G->GAME_CLIENTRECT_HEIGHT = pParams->rgrc[0].bottom - pParams->rgrc[0].top;
				}
				if (G->SCREEN_WIDTH > 0)
				{
					pParams->rgrc[0].left = 0;
					pParams->rgrc[0].right = G->SCREEN_WIDTH;
					pParams->rgrc[0].top = 0;
					pParams->rgrc[0].bottom = G->SCREEN_HEIGHT;

					pParams->rgrc[1].left = 0;
					pParams->rgrc[1].right = G->SCREEN_WIDTH;
					pParams->rgrc[1].top = 0;
					pParams->rgrc[1].bottom = G->SCREEN_HEIGHT;

					pParams->rgrc[2].left = 0;
					pParams->rgrc[2].right = G->SCREEN_WIDTH;
					pParams->rgrc[2].top = 0;
					pParams->rgrc[2].bottom = G->SCREEN_HEIGHT;

					pParams->lppos->x = 0;
					pParams->lppos->y = 0;
					pParams->lppos->cx = G->SCREEN_WIDTH;
					pParams->lppos->cy = G->SCREEN_HEIGHT;
				}
			}
			else
			{
				pRect = (RECT*)lparam;
				if (G->GAME_CLIENTRECT_WIDTH > 0)
				{
					pRect->left = G->GAME_CLIENTRECT_LEFT + G->GAME_WINDOW_LEFT;
					pRect->top = G->GAME_CLIENTRECT_TOP + G->GAME_WINDOW_TOP;
					pRect->right = pRect->left + G->GAME_CLIENTRECT_WIDTH;
					pRect->bottom = pRect->top + G->GAME_CLIENTRECT_HEIGHT;
				}
				upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
				calling_orig_wndproc = get_tls()->calling_orig_wndproc;
				get_tls()->upscaling_hooks_armed = true;
				get_tls()->calling_orig_wndproc = true;
				get_tls()->def_wndproc_called = false;
				res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, (LPARAM)pRect);
				get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
				get_tls()->calling_orig_wndproc = calling_orig_wndproc;
				//if (get_tls()->upscaling_hooks_armed)
				//{
					G->GAME_CLIENTRECT_LEFT = pRect->left - G->GAME_WINDOW_LEFT;
					G->GAME_CLIENTRECT_TOP = pRect->top - G->GAME_WINDOW_TOP;
					G->GAME_CLIENTRECT_RIGHT = G->GAME_WINDOW_LEFT + G->GAME_WINDOW_WIDTH - pParams->rgrc[0].right;
					G->GAME_CLIENTRECT_BOTTOM = G->GAME_WINDOW_TOP + G->GAME_WINDOW_HEIGHT - pParams->rgrc[0].bottom;

					G->GAME_CLIENTRECT_WIDTH = pRect->right - pRect->left;
					G->GAME_CLIENTRECT_HEIGHT = pRect->bottom - pRect->top;
				//}
				if (G->SCREEN_WIDTH > 0)
				{
					pRect->left = 0;
					pRect->right = G->SCREEN_WIDTH;
					pRect->top = 0;
					pRect->bottom = G->SCREEN_HEIGHT;
				}
			}
			get_tls()->def_wndproc_called = def_wndproc_called;
			return res;
		case WM_STYLECHANGING:
			pStyle = (STYLESTRUCT*)lparam;
			prevStyle = *pStyle;
			if (wparam == GWL_STYLE)
			{
				if (G->GAME_WINDOW_STYLE_MASK != 0)
					pStyle->styleNew |= G->GAME_WINDOW_STYLE_MASK;
				if (G->GAME_WINDOW_STYLE_PREV_MASK != 0)
					pStyle->styleOld |= G->GAME_WINDOW_STYLE_PREV_MASK;
				
				upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
				calling_orig_wndproc = get_tls()->calling_orig_wndproc;
				get_tls()->upscaling_hooks_armed = true;
				get_tls()->calling_orig_wndproc = true;
				get_tls()->def_wndproc_called = false;
				res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, (LPARAM)pStyle);
				get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
				get_tls()->calling_orig_wndproc = calling_orig_wndproc;
				
				G->GAME_WINDOW_STYLE_MASK = (pStyle->styleNew & (WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU));

				pStyle->styleOld = prevStyle.styleOld;
				pStyle->styleNew = prevStyle.styleNew;
			}
			else if (wparam == GWL_EXSTYLE)
			{
				if (G->GAME_WINDOW_STYLEEX_MASK != 0)
					pStyle->styleNew |= G->GAME_WINDOW_STYLEEX_MASK;
				if (G->GAME_WINDOW_STYLEEX_PREV_MASK != 0)
					pStyle->styleOld |= G->GAME_WINDOW_STYLEEX_PREV_MASK;
			
				upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
				calling_orig_wndproc = get_tls()->calling_orig_wndproc;
				get_tls()->upscaling_hooks_armed = true;
				get_tls()->calling_orig_wndproc = true;
				get_tls()->def_wndproc_called = false;
				res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, (LPARAM)pStyle);
				get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
				get_tls()->calling_orig_wndproc = calling_orig_wndproc;

				G->GAME_WINDOW_STYLEEX_MASK = (pStyle->styleNew & (WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE));

				pStyle->styleOld = prevStyle.styleOld;
				pStyle->styleNew = prevStyle.styleNew;
			}
			else {
				upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
				calling_orig_wndproc = get_tls()->calling_orig_wndproc;
				get_tls()->upscaling_hooks_armed = true;
				get_tls()->calling_orig_wndproc = true;
				get_tls()->def_wndproc_called = false;
				res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, (LPARAM)pStyle);
				get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
				get_tls()->calling_orig_wndproc = calling_orig_wndproc;
			}
			get_tls()->def_wndproc_called = def_wndproc_called;
			return res;
		case WM_STYLECHANGED:
			pStyle = (STYLESTRUCT*)lparam;
			prevStyle = *pStyle;
			upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
			calling_orig_wndproc = get_tls()->calling_orig_wndproc;
			get_tls()->upscaling_hooks_armed = true;
			get_tls()->calling_orig_wndproc = true;
			get_tls()->def_wndproc_called = false;
			if (wparam == GWL_STYLE && G->GAME_WINDOW_STYLE_MASK != 0)
			{
				pStyle->styleOld |= G->GAME_WINDOW_STYLE_PREV_MASK;
				pStyle->styleNew |= G->GAME_WINDOW_STYLE_MASK;
				res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, (LPARAM)pStyle);
				pStyle->styleOld = prevStyle.styleOld;
				pStyle->styleNew = prevStyle.styleNew;
			}
			else if (wparam == GWL_EXSTYLE && G->GAME_WINDOW_STYLEEX_MASK != 0)
			{
				pStyle->styleOld |= G->GAME_WINDOW_STYLEEX_PREV_MASK;
				pStyle->styleNew |= G->GAME_WINDOW_STYLEEX_MASK;
				res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, (LPARAM)pStyle);
				pStyle->styleOld = prevStyle.styleOld;
				pStyle->styleNew = prevStyle.styleNew;
			}
			else
				res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, lparam);
			get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
			get_tls()->calling_orig_wndproc = calling_orig_wndproc;
			get_tls()->def_wndproc_called = def_wndproc_called;
			return res;
		case WM_MOVE:
			if (G->GAME_WINDOW_LEFT >= 0)
			{
				upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
				calling_orig_wndproc = get_tls()->calling_orig_wndproc;
				get_tls()->upscaling_hooks_armed = true;
				get_tls()->calling_orig_wndproc = true;
				get_tls()->def_wndproc_called = false;
				l = G->GAME_WINDOW_LEFT + G->GAME_CLIENTRECT_LEFT;
				h = G->GAME_WINDOW_TOP + G->GAME_CLIENTRECT_TOP;
				res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, MAKELPARAM(l, h));
				get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
				get_tls()->calling_orig_wndproc = calling_orig_wndproc;
			}
			else {
				upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
				calling_orig_wndproc = get_tls()->calling_orig_wndproc;
				get_tls()->upscaling_hooks_armed = true;
				get_tls()->calling_orig_wndproc = true;
				get_tls()->def_wndproc_called = false;
				l = 0;
				h = 0;
				res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, MAKELPARAM(l, h));
				get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
				get_tls()->calling_orig_wndproc = calling_orig_wndproc;
			}
			get_tls()->def_wndproc_called = def_wndproc_called;
			return res;
		case WM_SIZE:
			l = LOWORD(lparam);
			h = HIWORD(lparam);
			upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
			calling_orig_wndproc = get_tls()->calling_orig_wndproc;
			get_tls()->upscaling_hooks_armed = true;
			get_tls()->calling_orig_wndproc = true;
			get_tls()->def_wndproc_called = false;
			if (G->GAME_CLIENTRECT_WIDTH > 0 && l != 0 && h != 0)
			{
				l = G->GAME_CLIENTRECT_WIDTH;
				h = G->GAME_CLIENTRECT_HEIGHT;
				res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, MAKELPARAM(l, h));
			}else
				res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, lparam);
			get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
			get_tls()->calling_orig_wndproc = calling_orig_wndproc;
			get_tls()->def_wndproc_called = def_wndproc_called;
			return res;
		case WM_WINDOWPOSCHANGING:
			pPos = (WINDOWPOS*)lparam;
			if (pPos->cx == 0 || pPos->cy == 0)
			{
				pPos->x = G->GAME_WINDOW_LEFT;
				pPos->y = G->GAME_WINDOW_TOP;
				upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
				calling_orig_wndproc = get_tls()->calling_orig_wndproc;
				get_tls()->upscaling_hooks_armed = true;
				get_tls()->calling_orig_wndproc = true;
				get_tls()->def_wndproc_called = false;
				res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, (LPARAM)pPos);
				get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
				get_tls()->calling_orig_wndproc = calling_orig_wndproc;
				//if (get_tls()->upscaling_hooks_armed)
				//{
					G->GAME_WINDOW_LEFT = pPos->x;
					G->GAME_WINDOW_TOP = pPos->y;
				//}
				pPos->x = 0;
				pPos->y = 0;
			}
			else {
				if (G->GAME_WINDOW_WIDTH > 0) {
					pPos->x = G->GAME_WINDOW_LEFT;
					pPos->y = G->GAME_WINDOW_TOP;
					pPos->cx = G->GAME_WINDOW_WIDTH;
					pPos->cy = G->GAME_WINDOW_HEIGHT;
					upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
					calling_orig_wndproc = get_tls()->calling_orig_wndproc;
					get_tls()->upscaling_hooks_armed = true;
					get_tls()->calling_orig_wndproc = true;
					get_tls()->def_wndproc_called = false;
					res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, (LPARAM)pPos);
					get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
					get_tls()->calling_orig_wndproc = calling_orig_wndproc;
					//if (get_tls()->upscaling_hooks_armed)
					//{
						G->GAME_WINDOW_LEFT = pPos->x;
						G->GAME_WINDOW_TOP = pPos->y;
						G->GAME_WINDOW_WIDTH = pPos->cx;
						G->GAME_WINDOW_HEIGHT = pPos->cy;
					//}
					if (G->SCREEN_WIDTH > 0)
					{
						pPos->x = 0;
						pPos->y = 0;
						pPos->cx = G->SCREEN_WIDTH;
						pPos->cy = G->SCREEN_HEIGHT;
					}
				}
				else if (G->SCREEN_WIDTH > 0) {
					pPos->x = 0;
					pPos->y = 0;
					pPos->cx = G->SCREEN_WIDTH;
					pPos->cy = G->SCREEN_HEIGHT;
					upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
					get_tls()->upscaling_hooks_armed = false;
					res = trampoline_DefWindowProcW(hwnd, umessage, wparam, (LPARAM)pPos);
					get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
				}
				else {
					upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
					get_tls()->upscaling_hooks_armed = false;
					res = trampoline_DefWindowProcW(hwnd, umessage, wparam, (LPARAM)pPos);
					get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
				}
			}
			get_tls()->def_wndproc_called = def_wndproc_called;
			return res;
		case WM_WINDOWPOSCHANGED:
			pPos = (WINDOWPOS*)lparam;
			if (pPos->cx == 0 || pPos->cy == 0)
			{
				pPos->x = G->GAME_WINDOW_LEFT;
				pPos->y = G->GAME_WINDOW_TOP;
				upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
				calling_orig_wndproc = get_tls()->calling_orig_wndproc;
				get_tls()->upscaling_hooks_armed = true;
				get_tls()->calling_orig_wndproc = true;
				get_tls()->def_wndproc_called = false;
				res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, (LPARAM)pPos);
				get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
				get_tls()->calling_orig_wndproc = calling_orig_wndproc;
				pPos->x = 0;
				pPos->y = 0;
			}
			else {
				if (G->GAME_WINDOW_WIDTH > 0) {
					pPos->x = G->GAME_WINDOW_LEFT;
					pPos->y = G->GAME_WINDOW_TOP;
					pPos->cx = G->GAME_WINDOW_WIDTH;
					pPos->cy = G->GAME_WINDOW_HEIGHT;
					upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
					calling_orig_wndproc = get_tls()->calling_orig_wndproc;
					get_tls()->upscaling_hooks_armed = true;
					get_tls()->calling_orig_wndproc = true;
					get_tls()->def_wndproc_called = false;
					res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, (LPARAM)pPos);
					get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
					get_tls()->calling_orig_wndproc = calling_orig_wndproc;
					if (G->SCREEN_WIDTH > 0)
					{
						pPos->x = 0;
						pPos->y = 0;
						pPos->cx = G->SCREEN_WIDTH;
						pPos->cy = G->SCREEN_HEIGHT;
					}
				}
				else if (G->SCREEN_WIDTH > 0) {
					pPos->x = 0;
					pPos->y = 0;
					pPos->cx = G->SCREEN_WIDTH;
					pPos->cy = G->SCREEN_HEIGHT;
					upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
					get_tls()->upscaling_hooks_armed = false;
					res = trampoline_DefWindowProcW(hwnd, umessage, wparam, (LPARAM)pPos);
					get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
				}
				else {
					upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
					get_tls()->upscaling_hooks_armed = false;
					res = trampoline_DefWindowProcW(hwnd, umessage, wparam, (LPARAM)pPos);
					get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
				}
			}
			get_tls()->def_wndproc_called = def_wndproc_called;
			return res;
		case WM_GETMINMAXINFO:
			minmax = (MINMAXINFO*)lparam;
			if (G->GAME_WINDOW_WIDTH > 0) {
				minmax->ptMaxSize.x = G->GAME_WINDOW_WIDTH;
				minmax->ptMaxSize.y = G->GAME_WINDOW_HEIGHT;
				minmax->ptMaxTrackSize.x = G->GAME_WINDOW_WIDTH;
				minmax->ptMaxTrackSize.y = G->GAME_WINDOW_HEIGHT;
				minmax->ptMaxPosition.x = 0;
				minmax->ptMaxPosition.y = 0;
				upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
				calling_orig_wndproc = get_tls()->calling_orig_wndproc;
				get_tls()->upscaling_hooks_armed = true;
				get_tls()->calling_orig_wndproc = true;
				get_tls()->def_wndproc_called = false;
				res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, (LPARAM)minmax);
				get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
				get_tls()->calling_orig_wndproc = calling_orig_wndproc;
				if (G->SCREEN_WIDTH > 0)
				{
					minmax->ptMaxSize.x = G->SCREEN_WIDTH;
					minmax->ptMaxSize.y = G->SCREEN_HEIGHT;
					minmax->ptMaxTrackSize.x = G->SCREEN_WIDTH;
					minmax->ptMaxTrackSize.y = G->SCREEN_HEIGHT;
					minmax->ptMaxPosition.x = 0;
					minmax->ptMaxPosition.y = 0;
				}
			}
			else if (G->SCREEN_WIDTH > 0) {
				minmax->ptMaxSize.x = G->SCREEN_WIDTH;
				minmax->ptMaxSize.y = G->SCREEN_HEIGHT;
				minmax->ptMaxTrackSize.x = G->SCREEN_WIDTH;
				minmax->ptMaxTrackSize.y = G->SCREEN_HEIGHT;
				minmax->ptMaxPosition.x = 0;
				minmax->ptMaxPosition.y = 0;
				upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
				get_tls()->upscaling_hooks_armed = false;
				res = trampoline_DefWindowProcW(hwnd, umessage, wparam, (LPARAM)pPos);
				get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
			}
			else {
				upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
				get_tls()->upscaling_hooks_armed = false;
				res = trampoline_DefWindowProcW(hwnd, umessage, wparam, (LPARAM)pPos);
				get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
			}
			get_tls()->def_wndproc_called = def_wndproc_called;
			return res;
		case WM_NCHITTEST:
			if (!DisableCursorPosHooking() && G->SCREEN_WIDTH > 0 && G->GAME_CLIENTRECT_WIDTH > 0)
			{
				POINTS p = MAKEPOINTS(lparam);
				p.x = (p.x * (SHORT)G->GAME_CLIENTRECT_WIDTH / G->SCREEN_WIDTH) + G->GAME_CLIENTRECT_LEFT + G->GAME_WINDOW_LEFT;
				p.y = (p.y * (SHORT)G->GAME_CLIENTRECT_HEIGHT / G->SCREEN_HEIGHT) + G->GAME_CLIENTRECT_TOP + G->GAME_WINDOW_TOP;
				upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
				calling_orig_wndproc = get_tls()->calling_orig_wndproc;
				get_tls()->upscaling_hooks_armed = true;
				get_tls()->calling_orig_wndproc = true;
				get_tls()->def_wndproc_called = false;
				res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, MAKELPARAM(p.x, p.y));
				get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
				get_tls()->calling_orig_wndproc = calling_orig_wndproc;
				get_tls()->def_wndproc_called = def_wndproc_called;
				return res;
			}
			upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
			calling_orig_wndproc = get_tls()->calling_orig_wndproc;
			get_tls()->upscaling_hooks_armed = true;
			get_tls()->calling_orig_wndproc = true;
			get_tls()->def_wndproc_called = false;
			res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, lparam);
			get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
			get_tls()->calling_orig_wndproc = calling_orig_wndproc;
			get_tls()->def_wndproc_called = def_wndproc_called;
			return res;
		}
		if (umessage >= WM_KEYFIRST && umessage <= WM_KEYLAST)
		{
			i = key_bypass.find(wparam);
			if (i != key_bypass.end()) {
				for (auto key : i->second) {
					if (trampoline_GetAsyncKeyState(key) & 0x8000)
					{
						return trampoline_DefWindowProcW(hwnd, umessage, wparam, lparam);
					}
				}
			}
		}
		if (G->gDirectMode == DirectMode::Spatial_Labs && umessage >= WM_MOUSEFIRST && umessage <= WM_MOUSELAST)
		{
			if (wndProcOverlay && G->osd_override_cursor) {
				return ImGui_ImplWin32_WndProcHandler(hwnd, umessage, wparam, lparam);
			}
		}
		if (umessage >= WM_MOUSEFIRST && umessage <= WM_MOUSELAST && !DisableCursorPosHooking() && G->SCREEN_WIDTH > 0 && G->GAME_CLIENTRECT_WIDTH > 0)
		{
			POINTS p = MAKEPOINTS(lparam);
			p.x = (p.x * (SHORT)G->GAME_CLIENTRECT_WIDTH / G->SCREEN_WIDTH);
			p.y = (p.y * (SHORT)G->GAME_CLIENTRECT_HEIGHT / G->SCREEN_HEIGHT);
			upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
			calling_orig_wndproc = get_tls()->calling_orig_wndproc;
			get_tls()->upscaling_hooks_armed = true;
			get_tls()->calling_orig_wndproc = true;
			get_tls()->def_wndproc_called = false;
			res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, MAKELPARAM(p.x, p.y));
			get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
			get_tls()->calling_orig_wndproc = calling_orig_wndproc;
			get_tls()->def_wndproc_called = def_wndproc_called;
			return res;
		}
		upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
		calling_orig_wndproc = get_tls()->calling_orig_wndproc;
		get_tls()->upscaling_hooks_armed = true;
		get_tls()->calling_orig_wndproc = true;
		get_tls()->def_wndproc_called = false;
		res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, lparam);
		get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
		get_tls()->calling_orig_wndproc = calling_orig_wndproc;
		get_tls()->def_wndproc_called = def_wndproc_called;
		return res;
	}
	return CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, lparam);
}
RECT _GAME_CURSOR_CLIP;
static BOOL WINAPI Hooked_GetClipCursor(
	_Out_ RECT* lpRect
) {
	if (G->SCREEN_UPSCALING > 0 && G->upscaling_hooks_enabled && get_tls()->upscaling_hooks_armed)
	{
		lpRect = G->GAME_CURSOR_CLIP;
		return TRUE;
	}
	else
		return trampoline_GetClipCursor(lpRect);
}
static BOOL WINAPI Hooked_ClipCursor(
	const RECT* lpRect
) {

	if (G->SCREEN_UPSCALING > 0) {
		if (G->upscaling_hooks_enabled && get_tls()->upscaling_hooks_armed)
		{
			if (lpRect) {
				_GAME_CURSOR_CLIP = *lpRect;
				G->GAME_CURSOR_CLIP = &_GAME_CURSOR_CLIP;
			}
			else
				G->GAME_CURSOR_CLIP = NULL;
		}
		return TRUE;
	}
	BOOL rc = trampoline_ClipCursor(lpRect);
	LogDebug("Hooked_ClipCursor right - %i, bottom - %i \n", lpRect ? lpRect->right : -1, lpRect ? lpRect->bottom : -1);
	return rc;
}
static int WINAPI Hooked_ShowCursor(
	BOOL bShow
)
{
	int ret = trampoline_ShowCursor(bShow);
	Clip();
	return ret;
}
//static BOOL WINAPI Hooked_ShowWindow(_In_ HWND hWnd, int nCmdShow)
//{
//	LogDebug("Hooked_ShowWindow \n");
//	BOOL ret = trampoline_ShowWindow(hWnd, nCmdShow);
//	if (get_tls()->upscaling_hooks_armed && G->upscaling_hooks_enabled && !G->styles_updated && !Fullscreen && IsWindowVisible(G->hWnd))
//	{
//		WINDOWINFO wi;
//		real_GetWindowInfo(G->hWnd, &wi);
//		G->WINDOWED_GAME_WINDOW_STYLE = wi.dwStyle;
//		G->WINDOWED_GAME_WINDOW_STYLEEX = wi.dwExStyle;
//
//		G->GAME_WINDOW_STYLE = wi.dwStyle;
//		G->GAME_WINDOW_STYLEEX = wi.dwExStyle;
//		G->window_style_known = G->GAME_WINDOW_STYLE != 0;
//		G->window_styleex_known = G->GAME_WINDOW_STYLEEX != 0;
//				
//		G->styles_updated = true;
//		//get_tls()->bypass_orig_wndproc = true;
//		SetWindowLongPtr(G->hWnd, GWLP_WNDPROC, (LONG_PTR)DefWindowProc);
//		LONG_PTR lStyle = wi.dwStyle;
//		lStyle &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU);
//		trampoline_SetWindowLongPtrW(G->hWnd, GWL_STYLE, lStyle);
//		LONG_PTR lExStyle = wi.dwExStyle;
//		lExStyle &= ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE);
//		trampoline_SetWindowLongPtrW(G->hWnd, GWL_EXSTYLE, lExStyle);
//		SetWindowLongPtr(G->hWnd, GWLP_WNDPROC, (LONG_PTR)fProxyWndProc);
//		//get_tls()->bypass_orig_wndproc = false;
//	}
//	return ret;
//}
static LONG WINAPI Hooked_ChangeDisplaySettingsA(_In_ DEVMODEA* lpDevMode,
	_In_ DWORD    dwFlags)
{
	LogDebug("Hooked_ChangeDisplaySettingsA \n");
	if (lpDevMode && G->SCREEN_UPSCALING > 0 && G->SCREEN_WIDTH > 0)
	{
		lpDevMode->dmPelsWidth = G->SCREEN_WIDTH;
		lpDevMode->dmPelsHeight = G->SCREEN_HEIGHT;
	}
	return trampoline_ChangeDisplaySettingsA(lpDevMode, dwFlags);
}

static LONG WINAPI Hooked_ChangeDisplaySettingsW(_In_ DEVMODEW* lpDevMode,
	_In_ DWORD    dwFlags)
{
	LogDebug("Hooked_ChangeDisplaySettingsW \n");
	if (lpDevMode && G->SCREEN_UPSCALING > 0 && G->SCREEN_WIDTH > 0)
	{
		lpDevMode->dmPelsWidth = G->SCREEN_WIDTH;
		lpDevMode->dmPelsHeight = G->SCREEN_HEIGHT;
	}
	return trampoline_ChangeDisplaySettingsW(lpDevMode, dwFlags);
}
static LONG WINAPI Hooked_ChangeDisplaySettingsExA(_In_ LPCSTR   lpszDeviceName,
	_In_ DEVMODEA* lpDevMode,
	HWND     hwnd,
	_In_ DWORD    dwflags,
	_In_ LPVOID   lParam)
{
	LogDebug("Hooked_ChangeDisplaySettingsExA \n");
	if (lpDevMode && G->SCREEN_UPSCALING > 0 && G->SCREEN_WIDTH > 0)
	{
		lpDevMode->dmPelsWidth = G->SCREEN_WIDTH;
		lpDevMode->dmPelsHeight = G->SCREEN_HEIGHT;
	}
	return trampoline_ChangeDisplaySettingsExA(lpszDeviceName, lpDevMode, hwnd, dwflags, lParam);
}
static LONG WINAPI Hooked_ChangeDisplaySettingsExW(_In_ LPCWSTR   lpszDeviceName,
	_In_ DEVMODEW* lpDevMode,
	HWND     hwnd,
	_In_ DWORD    dwflags,
	_In_ LPVOID   lParam)
{
	LogDebug("Hooked_ChangeDisplaySettingsExW \n");
	if (lpDevMode && G->SCREEN_UPSCALING > 0 && G->SCREEN_WIDTH > 0)
	{
		lpDevMode->dmPelsWidth = G->SCREEN_WIDTH;
		lpDevMode->dmPelsHeight = G->SCREEN_HEIGHT;
	}
	return trampoline_ChangeDisplaySettingsExW(lpszDeviceName, lpDevMode, hwnd, dwflags, lParam);
}
static BOOL WINAPI Hooked_EnumDisplaySettingsA(_In_  LPCSTR  lpszDeviceName,
	_In_  DWORD    iModeNum,
	_Out_ DEVMODEA* lpDevMode)
{
	LogDebug("Hooked_EnumDisplaySettingsA upscaling armed - %i upscaling enabled - %i, fullscreen - %i \n", get_tls()->upscaling_hooks_armed, G->upscaling_hooks_enabled, Fullscreen);
	BOOL ret = trampoline_EnumDisplaySettingsA(lpszDeviceName, iModeNum, lpDevMode);
	if (G->upscaling_hooks_enabled && get_tls()->upscaling_hooks_armed && iModeNum == ENUM_CURRENT_SETTINGS && Fullscreen)
	{
		lpDevMode->dmPelsWidth = G->GAME_CLIENTRECT_WIDTH;
		lpDevMode->dmPelsHeight = G->GAME_CLIENTRECT_HEIGHT;
	}
	return ret;
}
static BOOL WINAPI Hooked_EnumDisplaySettingsW(_In_  LPCWSTR  lpszDeviceName,
	_In_  DWORD    iModeNum,
	_Out_ DEVMODEW* lpDevMode)
{
	LogDebug("Hooked_EnumDisplaySettingsW upscaling armed - %i upscaling enabled - %i, fullscreen - %i \n", get_tls()->upscaling_hooks_armed, G->upscaling_hooks_enabled, Fullscreen);
	BOOL ret = trampoline_EnumDisplaySettingsW(lpszDeviceName, iModeNum, lpDevMode);
	if (G->upscaling_hooks_enabled && get_tls()->upscaling_hooks_armed && iModeNum == ENUM_CURRENT_SETTINGS && Fullscreen)
	{
		lpDevMode->dmPelsWidth = G->GAME_CLIENTRECT_WIDTH;
		lpDevMode->dmPelsHeight = G->GAME_CLIENTRECT_HEIGHT;
	}
	return ret;
}
static BOOL WINAPI Hooked_EnumDisplaySettingsExA(_In_  LPCSTR   lpszDeviceName,
	_In_  DWORD    iModeNum,
	_Out_ DEVMODEA* lpDevMode,
	_In_  DWORD    dwFlags)
{
	LogDebug("Hooked_EnumDisplaySettingsExA upscaling armed - %i upscaling enabled - %i, fullscreen - %i \n", get_tls()->upscaling_hooks_armed, G->upscaling_hooks_enabled, Fullscreen);
	BOOL ret = trampoline_EnumDisplaySettingsExA(lpszDeviceName, iModeNum, lpDevMode, dwFlags);
	if (G->upscaling_hooks_enabled && get_tls()->upscaling_hooks_armed && iModeNum == ENUM_CURRENT_SETTINGS && Fullscreen)
	{
		lpDevMode->dmPelsWidth = G->GAME_CLIENTRECT_WIDTH;
		lpDevMode->dmPelsHeight = G->GAME_CLIENTRECT_HEIGHT;
	}
	return ret;
}
static LONG WINAPI Hooked_EnumDisplaySettingsExW(_In_  LPCWSTR   lpszDeviceName,
	_In_  DWORD    iModeNum,
	_Out_ DEVMODEW* lpDevMode,
	_In_  DWORD    dwFlags)
{
	BOOL ret = trampoline_EnumDisplaySettingsExW(lpszDeviceName, iModeNum, lpDevMode, dwFlags);
	LogDebug("Hooked_EnumDisplaySettingsExW upscaling armed - %i upscaling enabled - %i, fullscreen - %i \n", get_tls()->upscaling_hooks_armed, G->upscaling_hooks_enabled, Fullscreen);
	if (G->upscaling_hooks_enabled && get_tls()->upscaling_hooks_armed && iModeNum == ENUM_CURRENT_SETTINGS && Fullscreen)
	{
		lpDevMode->dmPelsWidth = G->GAME_CLIENTRECT_WIDTH;
		lpDevMode->dmPelsHeight = G->GAME_CLIENTRECT_HEIGHT;
	}
	return ret;
}
static BOOL WINAPI Hooked_GetMonitorInfoA(_In_  HMONITOR      hMonitor,
	_Out_ LPMONITORINFO lpmi)
{
	BOOL ret = trampoline_GetMonitorInfoA(hMonitor, lpmi);
	LogDebug("Hooked_GetMonitorInfoA before work left - %i, work right - %i, work top - %i, work bottom - %i, monitor left - %i, monitor right - %i, monitor top - %i, monitor bottom - %i  \n", lpmi->rcWork.left, lpmi->rcWork.right, lpmi->rcWork.top, lpmi->rcWork.bottom, lpmi->rcMonitor.left, lpmi->rcMonitor.right, lpmi->rcMonitor.top, lpmi->rcMonitor.bottom);
	if (G->upscaling_hooks_enabled && get_tls()->upscaling_hooks_armed && Fullscreen)
	{
		if (lpmi->rcWork.right > 0 && lpmi->rcWork.bottom > 0)
		{
			lpmi->rcWork.left = 0;
			lpmi->rcWork.top = 0;
			lpmi->rcWork.right = G->GAME_CLIENTRECT_WIDTH;
			lpmi->rcWork.bottom = G->GAME_CLIENTRECT_HEIGHT;
		}
		if (lpmi->rcMonitor.right > 0 && lpmi->rcMonitor.bottom > 0)
		{
			lpmi->rcMonitor.left = 0;
			lpmi->rcMonitor.top = 0;
			lpmi->rcMonitor.right = G->GAME_CLIENTRECT_WIDTH;
			lpmi->rcMonitor.bottom = G->GAME_CLIENTRECT_HEIGHT;
		}
	}
	return ret;
}
static BOOL WINAPI Hooked_GetMonitorInfoW(_In_  HMONITOR      hMonitor,
	_Out_ LPMONITORINFO lpmi)
{
	BOOL ret = trampoline_GetMonitorInfoW(hMonitor, lpmi);
	LogDebug("Hooked_GetMonitorInfoW before work left - %i, work right - %i, work top - %i, work bottom - %i, monitor left - %i, monitor right - %i, monitor top - %i, monitor bottom - %i  \n", lpmi->rcWork.left, lpmi->rcWork.right, lpmi->rcWork.top, lpmi->rcWork.bottom, lpmi->rcMonitor.left, lpmi->rcMonitor.right, lpmi->rcMonitor.top, lpmi->rcMonitor.bottom);
	if (G->upscaling_hooks_enabled && get_tls()->upscaling_hooks_armed && Fullscreen)
	{
		if (lpmi->rcWork.right > 0 && lpmi->rcWork.bottom > 0)
		{
			lpmi->rcWork.left = 0;
			lpmi->rcWork.top = 0;
			lpmi->rcWork.right = G->GAME_CLIENTRECT_WIDTH;
			lpmi->rcWork.bottom = G->GAME_CLIENTRECT_HEIGHT;
		}
		if (lpmi->rcMonitor.right > 0 && lpmi->rcMonitor.bottom > 0)
		{
			lpmi->rcMonitor.left = 0;
			lpmi->rcMonitor.top = 0;
			lpmi->rcMonitor.right = G->GAME_CLIENTRECT_WIDTH;
			lpmi->rcMonitor.bottom = G->GAME_CLIENTRECT_HEIGHT;
		}
	}
	return ret;
}
static BOOL WINAPI Hooked_GetMessageA(_Out_ LPMSG lpMsg,
	_In_ HWND  hWnd,
	_In_          UINT  wMsgFilterMin,
	_In_          UINT  wMsgFilterMax)
{
	LogDebug("Hooked_GetMessageA \n");
	BOOL ret = trampoline_GetMessageA(lpMsg, hWnd, wMsgFilterMin, wMsgFilterMax);
	if (G->upscaling_hooks_enabled && get_tls()->upscaling_hooks_armed && (!hWnd || G->hWnd == hWnd) && (!lpMsg->hwnd || G->hWnd == lpMsg->hwnd) && !DisableCursorPosHooking() && G->SCREEN_WIDTH > 0 && G->GAME_CLIENTRECT_WIDTH > 0)
	{
		//screen coordinates
		lpMsg->pt.x = (lpMsg->pt.x * (SHORT)G->GAME_CLIENTRECT_WIDTH / G->SCREEN_WIDTH) + G->GAME_CLIENTRECT_LEFT + G->GAME_WINDOW_LEFT;
		lpMsg->pt.y = (lpMsg->pt.y * (SHORT)G->GAME_CLIENTRECT_HEIGHT / G->SCREEN_HEIGHT) + G->GAME_CLIENTRECT_TOP + G->GAME_WINDOW_TOP;
	}
	return ret;
}
static BOOL WINAPI Hooked_GetMessageW(_Out_ LPMSG lpMsg,
	_In_ HWND  hWnd,
	_In_          UINT  wMsgFilterMin,
	_In_          UINT  wMsgFilterMax)
{
	LogDebug("Hooked_GetMessageW \n");
	BOOL ret = trampoline_GetMessageW(lpMsg, hWnd, wMsgFilterMin, wMsgFilterMax);
	if (G->upscaling_hooks_enabled && get_tls()->upscaling_hooks_armed && (!hWnd || G->hWnd == hWnd) && (!lpMsg->hwnd || G->hWnd == lpMsg->hwnd) && !DisableCursorPosHooking() && G->SCREEN_WIDTH > 0 && G->GAME_CLIENTRECT_WIDTH > 0)
	{
		//screen coordinates
		lpMsg->pt.x = (lpMsg->pt.x * (SHORT)G->GAME_CLIENTRECT_WIDTH / G->SCREEN_WIDTH) + G->GAME_CLIENTRECT_LEFT + G->GAME_WINDOW_LEFT;
		lpMsg->pt.y = (lpMsg->pt.y * (SHORT)G->GAME_CLIENTRECT_HEIGHT / G->SCREEN_HEIGHT) + G->GAME_CLIENTRECT_TOP + G->GAME_WINDOW_TOP;
	}
	return ret;
}
static BOOL WINAPI Hooked_PeekMessageA(_Out_ LPMSG lpMsg,
	_In_ HWND  hWnd,
	_In_          UINT  wMsgFilterMin,
	_In_          UINT  wMsgFilterMax,
	_In_		  UINT  wRemoveMsg)
{
	LogDebug("Hooked_PeekMessageA \n");
	std::unordered_map<int, std::unordered_set<int>>::iterator i;
	if (lpMsg->message == WM_INPUT)
	{
		GetRawInputData((HRAWINPUT)lpMsg->lParam, RID_INPUT, nullptr, &lpbSize, sizeof(RAWINPUTHEADER));
		if (lpb.size() < lpbSize)
			lpb = std::vector<BYTE>(lpbSize, 0);
		
		GetRawInputData((HRAWINPUT)lpMsg->lParam, RID_INPUT, lpb.data(), &lpbSize, sizeof(RAWINPUTHEADER));
		if (((RAWINPUT*)lpb.data())->header.dwType == RIM_TYPEKEYBOARD)
		{
			i = key_bypass.find(((RAWINPUT*)lpb.data())->data.keyboard.VKey);
			if (i != key_bypass.end()) {
				for (auto key : i->second) {
					if (trampoline_GetAsyncKeyState(key) & 0x8000)
					{
						return false;
					}
				}
			}
		}
	}
	if (lpMsg->message >= WM_KEYFIRST && lpMsg->message <= WM_KEYLAST)
	{
		i = key_bypass.find(lpMsg->wParam);
		if (i != key_bypass.end()) {
			for (auto key : i->second) {
				if (trampoline_GetAsyncKeyState(key) & 0x8000)
				{
					return false;
				}
			}
		}
	}
	BOOL ret = trampoline_PeekMessageA(lpMsg, hWnd, wMsgFilterMin, wMsgFilterMax, wRemoveMsg);
	if (G->upscaling_hooks_enabled && get_tls()->upscaling_hooks_armed && (!hWnd || G->hWnd == hWnd) && (!lpMsg->hwnd || G->hWnd == lpMsg->hwnd) && !DisableCursorPosHooking() && G->SCREEN_WIDTH > 0 && G->GAME_CLIENTRECT_WIDTH > 0)
	{
		//screen coordinates
		lpMsg->pt.x = (lpMsg->pt.x * (SHORT)G->GAME_CLIENTRECT_WIDTH / G->SCREEN_WIDTH) + G->GAME_CLIENTRECT_LEFT + G->GAME_WINDOW_LEFT;
		lpMsg->pt.y = (lpMsg->pt.y * (SHORT)G->GAME_CLIENTRECT_HEIGHT / G->SCREEN_HEIGHT) + G->GAME_CLIENTRECT_TOP + G->GAME_WINDOW_TOP;
	}
	if (lpMsg->message == WM_INPUT)
	{
		GetRawInputData((HRAWINPUT)lpMsg->lParam, RID_INPUT, nullptr, &lpbSize, sizeof(RAWINPUTHEADER));
		if (lpb.size() < lpbSize)
			lpb = std::vector<BYTE>(lpbSize, 0);

		GetRawInputData((HRAWINPUT)lpMsg->lParam, RID_INPUT, lpb.data(), &lpbSize, sizeof(RAWINPUTHEADER));
		if (((RAWINPUT*)lpb.data())->header.dwType == RIM_TYPEKEYBOARD)
		{
			i = key_bypass.find(((RAWINPUT*)lpb.data())->data.keyboard.VKey);
			if (i != key_bypass.end()) {
				for (auto key : i->second) {
					if (trampoline_GetAsyncKeyState(key) & 0x8000)
					{
						return false;
					}
				}
			}
		}
	}
	return ret;
}
static BOOL WINAPI Hooked_PeekMessageW(_Out_ LPMSG lpMsg,
	_In_ HWND  hWnd,
	_In_          UINT  wMsgFilterMin,
	_In_          UINT  wMsgFilterMax,
	_In_		  UINT  wRemoveMsg)
{
	LogDebug("Hooked_PeekMessageW \n");
	std::unordered_map<int, std::unordered_set<int>>::iterator i;
	if (lpMsg->message == WM_INPUT)
	{
		GetRawInputData((HRAWINPUT)lpMsg->lParam, RID_INPUT, nullptr, &lpbSize, sizeof(RAWINPUTHEADER));
		if (lpb.size() < lpbSize)
			lpb = std::vector<BYTE>(lpbSize, 0);

		GetRawInputData((HRAWINPUT)lpMsg->lParam, RID_INPUT, lpb.data(), &lpbSize, sizeof(RAWINPUTHEADER));
		if (((RAWINPUT*)lpb.data())->header.dwType == RIM_TYPEKEYBOARD)
		{
			i = key_bypass.find(((RAWINPUT*)lpb.data())->data.keyboard.VKey);
			if (i != key_bypass.end()) {
				for (auto key : i->second) {
					if (trampoline_GetAsyncKeyState(key) & 0x8000)
					{
						return false;
					}
				}
			}
		}
	}
	if (lpMsg->message >= WM_KEYFIRST && lpMsg->message <= WM_KEYLAST)
	{
		i = key_bypass.find(lpMsg->wParam);
		if (i != key_bypass.end()) {
			for (auto key : i->second) {
				if (trampoline_GetAsyncKeyState(key) & 0x8000)
				{
					return false;
				}
			}
		}
	}
	BOOL ret = trampoline_PeekMessageW(lpMsg, hWnd, wMsgFilterMin, wMsgFilterMax, wRemoveMsg);
	if (G->upscaling_hooks_enabled && get_tls()->upscaling_hooks_armed && (!hWnd || G->hWnd == hWnd) && (!lpMsg->hwnd || G->hWnd == lpMsg->hwnd) && !DisableCursorPosHooking() && G->SCREEN_WIDTH > 0 && G->GAME_CLIENTRECT_WIDTH > 0)
	{
		//screen coordinates
		lpMsg->pt.x = (lpMsg->pt.x * (SHORT)G->GAME_CLIENTRECT_WIDTH / G->SCREEN_WIDTH) + G->GAME_CLIENTRECT_LEFT + G->GAME_WINDOW_LEFT;
		lpMsg->pt.y = (lpMsg->pt.y * (SHORT)G->GAME_CLIENTRECT_HEIGHT / G->SCREEN_HEIGHT) + G->GAME_CLIENTRECT_TOP + G->GAME_WINDOW_TOP;
	}
	if (lpMsg->message == WM_INPUT)
	{
		GetRawInputData((HRAWINPUT)lpMsg->lParam, RID_INPUT, nullptr, &lpbSize, sizeof(RAWINPUTHEADER));
		if (lpb.size() < lpbSize)
			lpb = std::vector<BYTE>(lpbSize, 0);

		GetRawInputData((HRAWINPUT)lpMsg->lParam, RID_INPUT, lpb.data(), &lpbSize, sizeof(RAWINPUTHEADER));
		if (((RAWINPUT*)lpb.data())->header.dwType == RIM_TYPEKEYBOARD)
		{
			i = key_bypass.find(((RAWINPUT*)lpb.data())->data.keyboard.VKey);
			if (i != key_bypass.end()) {
				for (auto key : i->second) {
					if (trampoline_GetAsyncKeyState(key) & 0x8000)
					{
						return false;
					}
				}
			}
		}
	}
	return ret;
}
static DWORD WINAPI Hooked_GetMessagePos()
{
	DWORD ret = trampoline_GetMessagePos();
	LogDebug("Hooked_GetMessagePos \n");
	if (G->upscaling_hooks_enabled && get_tls()->upscaling_hooks_armed && !DisableCursorPosHooking() && G->SCREEN_WIDTH > 0 && G->GAME_CLIENTRECT_WIDTH > 0)
	{
		//screen coordinates
		UINT l = LOWORD(ret);
		UINT h = HIWORD(ret);
		l = (l * (SHORT)G->GAME_CLIENTRECT_WIDTH / G->SCREEN_WIDTH) + G->GAME_CLIENTRECT_LEFT + G->GAME_WINDOW_LEFT;
		h = (h * (SHORT)G->GAME_CLIENTRECT_HEIGHT / G->SCREEN_HEIGHT) + G->GAME_CLIENTRECT_TOP + G->GAME_WINDOW_TOP;
		return MAKELPARAM(l, h);
	}
	return ret;
}
static SHORT WINAPI Hooked_GetKeyState(int vKey)
{
	SHORT ret = trampoline_GetKeyState(vKey);
	if (ret)
	{
		std::unordered_map<int, std::unordered_set<int>>::iterator i = key_bypass.find(vKey);
		if (i != key_bypass.end()) {
			for (auto key : i->second) {
				if (trampoline_GetAsyncKeyState(key) & 0x8000)
				{
					//ret = 0;
					ret &= ~0x8000;
				}
			}
		}
	}
	return ret;
}
static SHORT WINAPI Hooked_GetAsyncKeyState(int vKey)
{
	SHORT ret = trampoline_GetAsyncKeyState(vKey);
	if (ret)
	{
		std::unordered_map<int, std::unordered_set<int>>::iterator i = key_bypass.find(vKey);
		if (i != key_bypass.end()) {
			for (auto key : i->second) {
				if (trampoline_GetAsyncKeyState(key) & 0x8000)
				{
					ret &= ~0x8000;
				}
			}
		}
	}
	return ret;
}
int InstallHookLate(HINSTANCE module, char *func, void **trampoline, void *hook)
{
	SIZE_T hook_id;
	DWORD dwOsErr;
	void *fnOrig;

	// Early exit with error so the caller doesn't need to explicitly deal
	// with errors getting the module handle:
	if (!module)
		return 1;

	fnOrig = NktHookLibHelpers::GetProcedureAddress(module, func);
	if (fnOrig == NULL) {
		LogInfo("Failed to get address of %s\n", func);
		return 1;
	}

	dwOsErr = cHookMgr.Hook(&hook_id, trampoline, fnOrig, hook);
	if (dwOsErr) {
		LogInfo("Failed to hook %s: 0x%x\n", func, dwOsErr);
		return 1;
	}

	return 0;
}

void InstallMouseHooks(bool hide)
{
	HINSTANCE hUser32;
	static bool hook_installed = false;
	int fail = 0;

	// Only attempt to hook it once:
	if (hook_installed)
		return;
	hook_installed = true;

	// Init our handle to the current cursor now before installing the
	// hooks, and from now on it will be kept up to date from SetCursor:
	current_cursor = GetCursor();
	if (hide)
		SetCursor(InvisibleCursor());

	hUser32 = NktHookLibHelpers::GetModuleBaseAddress(L"User32.dll");
	fail |= InstallHookLate(hUser32, "SetCursor", (void**)&trampoline_SetCursor, Hooked_SetCursor);
	fail |= InstallHookLate(hUser32, "GetCursor", (void**)&trampoline_GetCursor, Hooked_GetCursor);

	fail |= InstallHookLate(hUser32, "DefWindowProcA", (void**)&trampoline_DefWindowProcA, Hooked_DefWindowProcA);
	fail |= InstallHookLate(hUser32, "DefWindowProcW", (void**)&trampoline_DefWindowProcW, Hooked_DefWindowProcW);

	if (G->SCREEN_UPSCALING > 0)
	{
		fail |= InstallHookLate(hUser32, "GetCursorInfo", (void**)&trampoline_GetCursorInfo, Hooked_GetCursorInfo);
		fail |= InstallHookLate(hUser32, "SetCursorPos", (void**)&trampoline_SetCursorPos, Hooked_SetCursorPos);
		fail |= InstallHookLate(hUser32, "GetCursorPos", (void**)&trampoline_GetCursorPos, Hooked_GetCursorPos);

		fail |= InstallHookLate(hUser32, "ScreenToClient", (void**)&trampoline_ScreenToClient, Hooked_ScreenToClient);
		fail |= InstallHookLate(hUser32, "ClientToScreen", (void**)&trampoline_ClientToScreen, Hooked_ClientToScreen);

		fail |= InstallHookLate(hUser32, "ClipCursor", (void**)&trampoline_ClipCursor, Hooked_ClipCursor);
		fail |= InstallHookLate(hUser32, "GetClipCursor", (void**)&trampoline_GetClipCursor, Hooked_GetClipCursor);
		fail |= InstallHookLate(hUser32, "ShowCursor", (void**)&trampoline_ShowCursor, Hooked_ShowCursor);

		fail |= InstallHookLate(hUser32, "GetClientRect", (void**)&trampoline_GetClientRect, Hooked_GetClientRect);
		fail |= InstallHookLate(hUser32, "GetWindowRect", (void**)&trampoline_GetWindowRect, Hooked_GetWindowRect);
		fail |= InstallHookLate(hUser32, "GetWindowInfo", (void**)&trampoline_GetWindowInfo, Hooked_GetWindowInfo);
		fail |= InstallHookLate(hUser32, "GetWindowRgn", (void**)&trampoline_GetWindowRgn, Hooked_GetWindowRgn);

		fail |= InstallHookLate(hUser32, "SetWindowLongA", (void**)&trampoline_SetWindowLongA, Hooked_SetWindowLongAUpscaling);
		fail |= InstallHookLate(hUser32, "SetWindowLongW", (void**)&trampoline_SetWindowLongW, Hooked_SetWindowLongWUpscaling);

		fail |= InstallHookLate(hUser32, "GetWindowLongA", (void**)&trampoline_GetWindowLongA, Hooked_GetWindowLongAUpscaling);
		fail |= InstallHookLate(hUser32, "GetWindowLongW", (void**)&trampoline_GetWindowLongW, Hooked_GetWindowLongWUpscaling);

#ifdef _WIN64
		fail |= InstallHookLate(hUser32, "SetWindowLongPtrA", (void**)&trampoline_SetWindowLongPtrA, Hooked_SetWindowLongPtrAUpscaling);
		fail |= InstallHookLate(hUser32, "SetWindowLongPtrW", (void**)&trampoline_SetWindowLongPtrW, Hooked_SetWindowLongPtrWUpscaling);

		fail |= InstallHookLate(hUser32, "GetWindowLongPtrA", (void**)&trampoline_GetWindowLongPtrA, Hooked_GetWindowLongPtrAUpscaling);
		fail |= InstallHookLate(hUser32, "GetWindowLongPtrW", (void**)&trampoline_GetWindowLongPtrW, Hooked_GetWindowLongPtrWUpscaling);
#endif

		//fail |= InstallHookLate(hUser32, "ShowWindow", (void**)&trampoline_ShowWindow, Hooked_ShowWindow);

		fail |= InstallHookLate(hUser32, "ChangeDisplaySettingsA", (void**)&trampoline_ChangeDisplaySettingsA, Hooked_ChangeDisplaySettingsA);
		fail |= InstallHookLate(hUser32, "ChangeDisplaySettingsW", (void**)&trampoline_ChangeDisplaySettingsW, Hooked_ChangeDisplaySettingsW);
		fail |= InstallHookLate(hUser32, "ChangeDisplaySettingsExA", (void**)&trampoline_ChangeDisplaySettingsExA, Hooked_ChangeDisplaySettingsExA);
		fail |= InstallHookLate(hUser32, "ChangeDisplaySettingsExW", (void**)&trampoline_ChangeDisplaySettingsExW, Hooked_ChangeDisplaySettingsExW);

		fail |= InstallHookLate(hUser32, "EnumDisplaySettingsA", (void**)&trampoline_EnumDisplaySettingsA, Hooked_EnumDisplaySettingsA);
		fail |= InstallHookLate(hUser32, "EnumDisplaySettingsW", (void**)&trampoline_EnumDisplaySettingsW, Hooked_EnumDisplaySettingsW);
		fail |= InstallHookLate(hUser32, "EnumDisplaySettingsExA", (void**)&trampoline_EnumDisplaySettingsExA, Hooked_EnumDisplaySettingsExA);
		fail |= InstallHookLate(hUser32, "EnumDisplaySettingsExW", (void**)&trampoline_EnumDisplaySettingsExW, Hooked_EnumDisplaySettingsExW);

		fail |= InstallHookLate(hUser32, "GetMonitorInfoA", (void**)&trampoline_GetMonitorInfoA, Hooked_GetMonitorInfoA);
		fail |= InstallHookLate(hUser32, "GetMonitorInfow", (void**)&trampoline_GetMonitorInfoW, Hooked_GetMonitorInfoW);

		fail |= InstallHookLate(hUser32, "GetMessageA", (void**)&trampoline_GetMessageA, Hooked_GetMessageA);
		fail |= InstallHookLate(hUser32, "GetMessageW", (void**)&trampoline_GetMessageW, Hooked_GetMessageW);

		fail |= InstallHookLate(hUser32, "GetMessagePos", (void**)&trampoline_GetMessagePos, Hooked_GetMessagePos);
	}
	else {
		fail |= InstallHookLate(hUser32, "SetWindowLongA", (void**)&trampoline_SetWindowLongA, Hooked_SetWindowLongA);
		fail |= InstallHookLate(hUser32, "SetWindowLongW", (void**)&trampoline_SetWindowLongW, Hooked_SetWindowLongW);

		fail |= InstallHookLate(hUser32, "GetWindowLongA", (void**)&trampoline_GetWindowLongA, Hooked_GetWindowLongA);
		fail |= InstallHookLate(hUser32, "GetWindowLongW", (void**)&trampoline_GetWindowLongW, Hooked_GetWindowLongW);

#ifdef _WIN64
		fail |= InstallHookLate(hUser32, "SetWindowLongPtrA", (void**)&trampoline_SetWindowLongPtrA, Hooked_SetWindowLongPtrA);
		fail |= InstallHookLate(hUser32, "SetWindowLongPtrW", (void**)&trampoline_SetWindowLongPtrW, Hooked_SetWindowLongPtrW);

		fail |= InstallHookLate(hUser32, "GetWindowLongPtrA", (void**)&trampoline_GetWindowLongPtrA, Hooked_GetWindowLongPtrA);
		fail |= InstallHookLate(hUser32, "GetWindowLongPtrW", (void**)&trampoline_GetWindowLongPtrW, Hooked_GetWindowLongPtrW);
#endif
	}

	fail |= InstallHookLate(hUser32, "PeekMessageA", (void**)&trampoline_PeekMessageA, Hooked_PeekMessageA);
	fail |= InstallHookLate(hUser32, "PeekMessageW", (void**)&trampoline_PeekMessageW, Hooked_PeekMessageW);

	fail |= InstallHookLate(hUser32, "GetAsyncKeyState", (void**)&trampoline_GetAsyncKeyState, Hooked_GetAsyncKeyState);
	fail |= InstallHookLate(hUser32, "GetKeyState", (void**)&trampoline_GetKeyState, Hooked_GetKeyState);

	if (fail) {
		LogOverlay(LOG_DIRE, "Failed to hook mouse cursor functions - hide_cursor will not work\n");
		return;
	}

	LogInfo("Successfully hooked mouse cursor functions for hide_cursor\n");
}

void InstallGetSetWindowLongHooks()
{
	HINSTANCE hUser32;
	static bool hook_installed = false;
	int fail = 0;

	// Only attempt to hook it once:
	if (hook_installed)
		return;
	hook_installed = true;

	hUser32 = NktHookLibHelpers::GetModuleBaseAddress(L"User32.dll");

	fail |= InstallHookLate(hUser32, "SetWindowLongA", (void**)&trampoline_SetWindowLongA, Hooked_SetWindowLongA);
	fail |= InstallHookLate(hUser32, "SetWindowLongW", (void**)&trampoline_SetWindowLongW, Hooked_SetWindowLongW);

	fail |= InstallHookLate(hUser32, "GetWindowLongA", (void**)&trampoline_GetWindowLongA, Hooked_GetWindowLongA);
	fail |= InstallHookLate(hUser32, "GetWindowLongW", (void**)&trampoline_GetWindowLongW, Hooked_GetWindowLongW);

#ifdef _WIN64
	fail |= InstallHookLate(hUser32, "SetWindowLongPtrA", (void**)&trampoline_SetWindowLongPtrA, Hooked_SetWindowLongPtrA);
	fail |= InstallHookLate(hUser32, "SetWindowLongPtrW", (void**)&trampoline_SetWindowLongPtrW, Hooked_SetWindowLongPtrW);

	fail |= InstallHookLate(hUser32, "GetWindowLongPtrA", (void**)&trampoline_GetWindowLongPtrA, Hooked_GetWindowLongPtrA);
	fail |= InstallHookLate(hUser32, "GetWindowLongPtrW", (void**)&trampoline_GetWindowLongPtrW, Hooked_GetWindowLongPtrW);
#endif

	if (G->gDirectMode == DirectMode::Spatial_Labs)
	{
		fail |= InstallHookLate(hUser32, "SetCursor", (void**)&trampoline_SetCursor, Hooked_SetCursor);
		fail |= InstallHookLate(hUser32, "GetCursor", (void**)&trampoline_GetCursor, Hooked_GetCursor);
	}

	fail |= InstallHookLate(hUser32, "PeekMessageA", (void**)&trampoline_PeekMessageA, Hooked_PeekMessageA);
	fail |= InstallHookLate(hUser32, "PeekMessageW", (void**)&trampoline_PeekMessageW, Hooked_PeekMessageW);

	fail |= InstallHookLate(hUser32, "GetAsyncKeyState", (void**)&trampoline_GetAsyncKeyState, Hooked_GetAsyncKeyState);
	fail |= InstallHookLate(hUser32, "GetKeyState", (void**)&trampoline_GetKeyState, Hooked_GetKeyState);

	if (fail) {
		LogOverlay(LOG_DIRE, "Failed to hook get/set window long functions \n");
		return;
	}

	LogInfo("Successfully hooked get/set window long functions\n");
}

void InternalDimensionsSet()
{
	LogDebug("GAME_CLIENTRECT_WIDTH = %i, GAME_CLIENTRECT_HEIGHT = %i , GAME_WINDOW_WIDTH = %i, GAME_WINDOW_HEIGHT = %i \n", G->GAME_CLIENTRECT_WIDTH, G->GAME_CLIENTRECT_HEIGHT, G->GAME_WINDOW_WIDTH, G->GAME_WINDOW_HEIGHT);
	if (G->SCREEN_UPSCALING > 0 && !G->upscaling_hooks_enabled)
	{
		G->upscaling_hooks_enabled = true;
		CURSORINFO ci;
		trampoline_GetCursorInfo(&ci);
		if (ci.hCursor != nullptr)
		{
			current_cursor = ci.hCursor;
			if (G->hide_cursor)
				trampoline_SetCursor(InvisibleCursor());
		}
	}
}
