#include "cursor.h"

#include "globals.h"
#include "Overlay.h"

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

static BOOL(WINAPI* trampoline_ClipCursor)(const RECT* lpRect)                     = ClipCursor;
static BOOL(WINAPI* trampoline_ShowCursor)(BOOL bShow)                             = ShowCursor;
static HCURSOR(WINAPI* trampoline_SetCursor)(_In_opt_ HCURSOR hCursor)             = SetCursor;
static HCURSOR(WINAPI* trampoline_GetCursor)(void)                                 = GetCursor;
static BOOL(WINAPI* trampoline_GetCursorInfo)(_Inout_ PCURSORINFO pci)             = GetCursorInfo;
static BOOL(WINAPI* trampoline_SetCursorPos)(_In_ int X, _In_ int Y)               = SetCursorPos;
static BOOL(WINAPI* trampoline_GetCursorPos)(_Out_ LPPOINT lpPoint)                = GetCursorPos;

static BOOL(WINAPI* trampoline_ScreenToClient)(_In_ HWND hWnd, LPPOINT lpPoint)    = ScreenToClient;
static BOOL(WINAPI* trampoline_GetClientRect)(_In_ HWND hWnd, _Out_ LPRECT lpRect) = GetClientRect;

static LONG_PTR(WINAPI* trampoline_SetWindowLongPtrA)(_In_ HWND hWnd, int nIndex, LONG_PTR dwNewLong) = SetWindowLongPtrA;
static LONG_PTR(WINAPI* trampoline_SetWindowLongPtrW)(_In_ HWND hWnd, int nIndex, LONG_PTR dwNewLong) = SetWindowLongPtrW;

static LONG(WINAPI* trampoline_SetWindowLongA)(_In_ HWND hWnd, int nIndex, LONG dwNewLong) = SetWindowLongA;
static LONG(WINAPI* trampoline_SetWindowLongW)(_In_ HWND hWnd, int nIndex, LONG dwNewLong) = SetWindowLongW;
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

// We hook the SetCursor call so that we can catch the current cursor that the
// game has set and return it in the GetCursorInfo call whenever the software
// cursor is visible but the hardware cursor is not.
static HCURSOR WINAPI Hooked_SetCursor(
	_In_opt_ HCURSOR hCursor)
{
	if ((current_cursor == nullptr) != (hCursor == nullptr) && G->upscaling_hooks_enabled && !G->disable_cursor_pos_hooking_if_hidden && G->cursor_clip_hooks_armed)
	{
		RECT rect;
		rect.top = 0;
		rect.left = 0;
		if (hCursor != nullptr)
			trampoline_ClipCursor(nullptr);
		else {
			rect.right = G->GAME_INTERNAL_WIDTH;
			rect.bottom = G->GAME_INTERNAL_HEIGHT;
			trampoline_ClipCursor(&rect);
		}
	}

	current_cursor = hCursor;

	if (G->hide_cursor)
		return trampoline_SetCursor(InvisibleCursor());
	else
		return trampoline_SetCursor(hCursor);
}

static HCURSOR WINAPI Hooked_GetCursor(void)
{
	if (G->hide_cursor)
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

	if (rc && G->upscaling_hooks_enabled && G->upscaling_hooks_armed && (pci->flags & CURSOR_SHOWING) && trampoline_GetClientRect(G->hWnd, &client) && client.right && client.bottom && !G->disable_cursor_pos_hooking_if_hidden)
	{
		pci->ptScreenPos.x = pci->ptScreenPos.x * G->GAME_INTERNAL_WIDTH / client.right;
		pci->ptScreenPos.y = pci->ptScreenPos.y * G->GAME_INTERNAL_HEIGHT / client.bottom;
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

static BOOL WINAPI Hooked_ScreenToClient(_In_ HWND hWnd, LPPOINT lpPoint)
{
	BOOL rc;
	RECT client;
	CURSORINFO ci;
	ci.cbSize = sizeof(CURSORINFO);
	trampoline_GetCursorInfo(&ci);
	bool translate = G->upscaling_hooks_enabled && lpPoint && (ci.flags & CURSOR_SHOWING)
		&& trampoline_GetClientRect(G->hWnd, &client)
		&& client.right && client.bottom && !G->disable_cursor_pos_hooking_if_hidden && G->upscaling_hooks_armed;

	if (translate)
	{
		// Scale back to original screen coordinates:
		lpPoint->x = lpPoint->x * client.right / G->GAME_INTERNAL_WIDTH;
		lpPoint->y = lpPoint->y * client.bottom / G->GAME_INTERNAL_HEIGHT;
	}

	rc = trampoline_ScreenToClient(hWnd, lpPoint);

	if (translate)
	{
		// Now scale to fake game coordinates:
		lpPoint->x = lpPoint->x * G->GAME_INTERNAL_WIDTH / client.right;
		lpPoint->y = lpPoint->y * G->GAME_INTERNAL_HEIGHT / client.bottom;
	}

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

	if (G->upscaling_hooks_armed && rc && G->upscaling_hooks_enabled && G->hWnd && hWnd == G->hWnd && lpRect != NULL)
	{
		lpRect->right = lpRect->left + G->GAME_INTERNAL_WIDTH;
		lpRect->bottom = lpRect->top + G->GAME_INTERNAL_HEIGHT;
	}
	LogDebug("Hooked_GetClientRect, width - %i, height - %i \n", lpRect ? lpRect->right : -1, lpRect? lpRect->bottom : -1);
	return rc;
}
static LONG_PTR WINAPI Hooked_SetWindowLongPtrA(_In_ HWND hWnd, int nIndex, LONG_PTR dwNewLong)
{
	LogDebug("Hooked_SetWindowLongPtrA \n");
	if (G->upscaling_hooks_armed)
	{
		if (nIndex == GWL_STYLE) {
			LogDebug("GWL_STYLE \n");
			return trampoline_SetWindowLongPtrA(hWnd, nIndex, dwNewLong &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU));
		}
		else if (nIndex == GWL_EXSTYLE) {
			LogDebug("GWL_EXSTYLE \n");
			return trampoline_SetWindowLongPtrA(hWnd, nIndex, dwNewLong &= ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE));
		}
	}
	return trampoline_SetWindowLongPtrA(hWnd, nIndex, dwNewLong);
}
static LONG_PTR WINAPI Hooked_SetWindowLongPtrW(_In_ HWND hWnd, int nIndex, LONG_PTR dwNewLong)
{
	LogDebug("Hooked_SetWindowLongPtrW \n");
	if (G->upscaling_hooks_armed)
	{
		if (nIndex == GWL_STYLE) {
			LogDebug("GWL_STYLE \n");
			return trampoline_SetWindowLongPtrW(hWnd, nIndex, dwNewLong &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU));
		}
		else if (nIndex == GWL_STYLE) {
			LogDebug("GWL_EXSTYLE \n");
			return trampoline_SetWindowLongPtrW(hWnd, nIndex, dwNewLong &= ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE));
		}
	}
	return trampoline_SetWindowLongPtrW(hWnd, nIndex, dwNewLong);
}
static LONG WINAPI Hooked_SetWindowLongA(_In_ HWND hWnd, int nIndex, LONG dwNewLong)
{
	LogDebug("Hooked_SetWindowLongA \n");
	if (G->upscaling_hooks_armed)
	{
		if (nIndex == GWL_STYLE) {
			LogDebug("GWL_STYLE \n");
			return trampoline_SetWindowLongA(hWnd, nIndex, dwNewLong &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU));
		}
		else if (nIndex == GWL_EXSTYLE) {
			LogDebug("GWL_EXSTYLE \n");
			return trampoline_SetWindowLongA(hWnd, nIndex, dwNewLong &= ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE));
		}
	}
	return trampoline_SetWindowLongA(hWnd, nIndex, dwNewLong);
}
static LONG WINAPI Hooked_SetWindowLongW(_In_ HWND hWnd, int nIndex, LONG dwNewLong)
{
	LogDebug("Hooked_SetWindowLongW \n");
	if (G->upscaling_hooks_armed)
	{
		if (nIndex == GWL_STYLE) {
			LogDebug("GWL_STYLE \n");
			return trampoline_SetWindowLongW(hWnd, nIndex, dwNewLong &= ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU));
		}
		else if (nIndex == GWL_EXSTYLE) {
			LogDebug("GWL_EXSTYLE \n");
			return trampoline_SetWindowLongW(hWnd, nIndex, dwNewLong &= ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE));
		}
	}
	return trampoline_SetWindowLongW(hWnd, nIndex, dwNewLong);
}

LRESULT __stdcall real_DefWindowProcW(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	return trampoline_DefWindowProcW(hWnd, Msg, wParam, lParam);
}

BOOL __stdcall real_GetClientRect(HWND hWnd, LPRECT lpRect)
{
	return trampoline_GetClientRect(hWnd, lpRect);
}

BOOL __stdcall real_ClipCursor(const RECT* lpRect)
{
	return trampoline_ClipCursor(lpRect);
}

BOOL WINAPI CursorUpscalingBypass_GetClientRect(_In_ HWND hWnd, _Out_ LPRECT lpRect)
{
	//as we always give the command lists the fake back buffer when force_stereo == 2, need to always return the game res client rect
	//TODO - Implement REAL_WINDOW_WIDTH/HEIGHT and REAL_BB_DM for new fixes with force_stereo == 2
	if (G->gForceStereo == 2)
	{
		BOOL rc = trampoline_GetClientRect(hWnd, lpRect);
		if (rc && G->upscaling_hooks_enabled && G->hWnd && hWnd == G->hWnd && lpRect != NULL)
		{
			lpRect->right = lpRect->left + G->GAME_INTERNAL_WIDTH;
			lpRect->bottom = lpRect->top + G->GAME_INTERNAL_HEIGHT;
		}
		return rc;
	}
	if (G->cursor_upscaling_bypass)
		return trampoline_GetClientRect(hWnd, lpRect);
	return GetClientRect(hWnd, lpRect);
}

static BOOL WINAPI Hooked_GetCursorPos(_Out_ LPPOINT lpPoint)
{
	BOOL res = trampoline_GetCursorPos(lpPoint);
	RECT client;
	CURSORINFO ci;
	ci.cbSize = sizeof(CURSORINFO);
	trampoline_GetCursorInfo(&ci);
	if (lpPoint && res && G->upscaling_hooks_enabled && (ci.flags & CURSOR_SHOWING) && trampoline_GetClientRect(G->hWnd, &client) && client.right && client.bottom && !G->disable_cursor_pos_hooking_if_hidden)
	{
		// This should work with all games that uses this function to gatter the mouse coords
		// Tested with witcher 3 and dreamfall chapters
		// TODO: Maybe there is a better way than use globals for the original game resolution
		lpPoint->x = lpPoint->x * G->GAME_INTERNAL_WIDTH / client.right;
		lpPoint->y = lpPoint->y * G->GAME_INTERNAL_HEIGHT / client.bottom;
	}

	return res;
}

static BOOL WINAPI Hooked_SetCursorPos(_In_ int X, _In_ int Y)
{
	RECT client;
	CURSORINFO ci;
	ci.cbSize = sizeof(CURSORINFO);
	trampoline_GetCursorInfo(&ci);
	if (G->upscaling_hooks_enabled && (ci.flags & CURSOR_SHOWING) && trampoline_GetClientRect(G->hWnd, &client) && !G->disable_cursor_pos_hooking_if_hidden)
	{
		// TODO: Maybe there is a better way than use globals for the original game resolution
		const int new_x = X * client.right / G->GAME_INTERNAL_WIDTH;
		const int new_y = Y * client.bottom / G->GAME_INTERNAL_HEIGHT;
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
			if (ret)
				return ret;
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
			upscaling_hooks_armed = G->upscaling_hooks_armed;
			G->upscaling_hooks_armed = false;
			ret = trampoline_DefWindowProc(hWnd, Msg, wParam, lParam);
			G->upscaling_hooks_armed = upscaling_hooks_armed;
			return ret;
		}

		// Return false to allow children to set their class cursor:
		return FALSE;
	}
	if (G->hWnd && G->hWnd == hWnd && G->SCREEN_UPSCALING != 0)
	{
		WINDOWPOS* pPos = nullptr;
		switch (Msg)
		{
		case WM_MOVE:
			upscaling_hooks_armed = G->upscaling_hooks_armed;
			G->upscaling_hooks_armed = false;
			ret = trampoline_DefWindowProc(hWnd, Msg, wParam, MAKELPARAM(0, 0));
			G->upscaling_hooks_armed = upscaling_hooks_armed;
			return ret;
		case WM_SIZE:
			if (G->SCREEN_WIDTH > 0) {
				upscaling_hooks_armed = G->upscaling_hooks_armed;
				G->upscaling_hooks_armed = false;
				ret = trampoline_DefWindowProc(hWnd, Msg, wParam, MAKELPARAM(G->SCREEN_WIDTH, G->SCREEN_HEIGHT));
				G->upscaling_hooks_armed = upscaling_hooks_armed;
				return ret;
			}
			break;
		case WM_WINDOWPOSCHANGING:
		case WM_WINDOWPOSCHANGED:
			pPos = (WINDOWPOS*)lParam;
			WINDOWPOS posOverride;
			posOverride.x = 0;
			posOverride.y = 0;
			if (G->SCREEN_WIDTH > 0 && pPos->cx != 0 && pPos->cy != 0)
			{
				posOverride.cx = G->SCREEN_WIDTH;
				posOverride.cy = G->SCREEN_HEIGHT;
				upscaling_hooks_armed = G->upscaling_hooks_armed;
				G->upscaling_hooks_armed = false;
				ret = trampoline_DefWindowProc(hWnd, Msg, wParam, (LPARAM)&posOverride);
				G->upscaling_hooks_armed = upscaling_hooks_armed;
				return ret;
			}
			upscaling_hooks_armed = G->upscaling_hooks_armed;
			G->upscaling_hooks_armed = false;
			ret = trampoline_DefWindowProc(hWnd, Msg, wParam, (LPARAM)pPos);
			G->upscaling_hooks_armed = upscaling_hooks_armed;
			return ret;
		}
	}
	upscaling_hooks_armed = G->upscaling_hooks_armed;
	G->upscaling_hooks_armed = false;
	ret = trampoline_DefWindowProc(hWnd, Msg, wParam, lParam);
	G->upscaling_hooks_armed = upscaling_hooks_armed;
	return ret;
}

static LRESULT WINAPI Hooked_DefWindowProcA(_In_ HWND hWnd, _In_ UINT Msg, _In_ WPARAM wParam, _In_ LPARAM lParam)
{
	return Hooked_DefWindowProc(hWnd, Msg, wParam, lParam, trampoline_DefWindowProcA);
}

static LRESULT WINAPI Hooked_DefWindowProcW(_In_ HWND hWnd, _In_ UINT Msg, _In_ WPARAM wParam, _In_ LPARAM lParam)
{
	return Hooked_DefWindowProc(hWnd, Msg, wParam, lParam, trampoline_DefWindowProcW);
}
WNDPROC fOrigWndProc = NULL;
LRESULT CALLBACK fProxyWndProc(HWND hwnd, UINT umessage, WPARAM wparam, LPARAM lparam)
{
	if (G->hWnd && hwnd == G->hWnd)
	{
		if (G->bypass_orig_wndproc)
			return trampoline_DefWindowProcW(hwnd, umessage, wparam, lparam);
		bool upscaling_hooks_armed = false;
		WINDOWPOS* pPos = nullptr;
		UINT l = 0;
		UINT h = 0;
		LRESULT res = 0;
		switch (umessage)
		{
		case WM_SIZE:
			l = LOWORD(lparam);
			h = HIWORD(lparam);
			upscaling_hooks_armed = G->upscaling_hooks_armed;
			G->upscaling_hooks_armed = true;
			if (G->GAME_INTERNAL_WIDTH > 0 && l != 0 && h != 0)
			{
				l = G->GAME_INTERNAL_WIDTH;
				h = G->GAME_INTERNAL_HEIGHT;
				res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, MAKELPARAM(l, h));
			}else
				res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, lparam);
			G->upscaling_hooks_armed = upscaling_hooks_armed;
			return res;
		case WM_WINDOWPOSCHANGING:
		case WM_WINDOWPOSCHANGED:
			pPos = (WINDOWPOS*)lparam;
			if (pPos->cx == 0 || pPos->cy == 0)
			{
				upscaling_hooks_armed = G->upscaling_hooks_armed;
				G->upscaling_hooks_armed = true;
				res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, lparam);
				G->upscaling_hooks_armed = upscaling_hooks_armed;
			}
			else {
				if (G->GAME_INTERNAL_WIDTH > 0) {
					WINDOWPOS gamePos;
					gamePos.x = pPos->x;
					gamePos.y = pPos->y;
					gamePos.cx = G->GAME_INTERNAL_WIDTH;
					gamePos.cy = G->GAME_INTERNAL_HEIGHT;
					upscaling_hooks_armed = G->upscaling_hooks_armed;
					G->upscaling_hooks_armed = true;
					res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, (LPARAM)&gamePos);
					G->upscaling_hooks_armed = upscaling_hooks_armed;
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
					upscaling_hooks_armed = G->upscaling_hooks_armed;
					G->upscaling_hooks_armed = false;
					res = trampoline_DefWindowProcW(hwnd, umessage, wparam, (LPARAM)pPos);
					G->upscaling_hooks_armed = upscaling_hooks_armed;
				}
				else {
					upscaling_hooks_armed = G->upscaling_hooks_armed;
					G->upscaling_hooks_armed = false;
					res = trampoline_DefWindowProcW(hwnd, umessage, wparam, (LPARAM)pPos);
					G->upscaling_hooks_armed = upscaling_hooks_armed;
				}
			}
			return res;
		}
		if (umessage >= WM_MOUSEFIRST && umessage <= WM_MOUSELAST && !G->disable_cursor_pos_hooking_if_hidden && G->SCREEN_WIDTH > 0 && G->GAME_INTERNAL_WIDTH > 0)
		{
			CURSORINFO ci;
			ci.cbSize = sizeof(CURSORINFO);
			BOOL ret = trampoline_GetCursorInfo(&ci);
			if (ret && ci.hCursor && (ci.flags & CURSOR_SHOWING))
			{
				POINTS p = MAKEPOINTS(lparam);
				p.x = p.x * (SHORT)G->GAME_INTERNAL_WIDTH / G->SCREEN_WIDTH;
				p.y = p.y * (SHORT)G->GAME_INTERNAL_HEIGHT / G->SCREEN_HEIGHT;
				upscaling_hooks_armed = G->upscaling_hooks_armed;
				G->upscaling_hooks_armed = true;
				res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, MAKELPARAM(p.x, p.y));
				G->upscaling_hooks_armed = upscaling_hooks_armed;
				return res;
			}
		}
		upscaling_hooks_armed = G->upscaling_hooks_armed;
		G->upscaling_hooks_armed = true;
		res = CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, lparam);
		G->upscaling_hooks_armed = upscaling_hooks_armed;
		return res;
	}
	return CallWindowProc(fOrigWndProc, hwnd, umessage, wparam, lparam);
}
static BOOL WINAPI Hooked_ClipCursor(
	const RECT* lpRect
) {
	if (G->upscaling_hooks_enabled && G->cursor_clip_hooks_armed)
	{
		if (G->disable_cursor_pos_hooking_if_hidden)
		{
			RECT adjusted;
			adjusted.left = 0;
			adjusted.top = 0;
			adjusted.right = G->GAME_INTERNAL_WIDTH;
			adjusted.bottom = G->GAME_INTERNAL_HEIGHT;
			LogDebug("Hooked_ClipCursor GAME_INTERNAL_WIDTH - %i, GAME_INTERNAL_HEIGHT - %i, adjusted right - %i, adjusted bottom - %i \n", G->GAME_INTERNAL_WIDTH, G->GAME_INTERNAL_HEIGHT, adjusted.right, adjusted.bottom);
			return trampoline_ClipCursor(&adjusted);
		}
		else {

			CURSORINFO ci;
			ci.cbSize = sizeof(CURSORINFO);
			trampoline_GetCursorInfo(&ci);
			if (lpRect)
			{
				if (ci.flags & CURSOR_SHOWING)
					return trampoline_ClipCursor(nullptr);
			}
			else {
				if (!(ci.flags & CURSOR_SHOWING))
				{
					RECT adjusted;
					adjusted.left = 0;
					adjusted.top = 0;
					adjusted.right = G->GAME_INTERNAL_WIDTH;
					adjusted.bottom = G->GAME_INTERNAL_HEIGHT;
					LogDebug("Hooked_ClipCursor GAME_INTERNAL_WIDTH - %i, GAME_INTERNAL_HEIGHT - %i, adjusted right - %i, adjusted bottom - %i \n", G->GAME_INTERNAL_WIDTH, G->GAME_INTERNAL_HEIGHT, adjusted.right, adjusted.bottom);
					return trampoline_ClipCursor(&adjusted);
				}
			}
		}
	}
	BOOL rc = trampoline_ClipCursor(lpRect);
	LogDebug("Hooked_ClipCursor right - %i, bottom - %i \n", lpRect ? lpRect->right : -1, lpRect ? lpRect->bottom : -1);
	return rc;
}
int Hooked_ShowCursor(
	BOOL bShow
)
{
	if (G->upscaling_hooks_enabled && !G->disable_cursor_pos_hooking_if_hidden && G->cursor_clip_hooks_armed)
	{
		CURSORINFO ci;
		ci.cbSize = sizeof(CURSORINFO);
		trampoline_GetCursorInfo(&ci);
		bool is_show_before = (ci.flags & CURSOR_SHOWING);
		int is_shown_after = trampoline_ShowCursor(bShow);
		if (is_show_before != (is_shown_after >= 0))
		{
			if (is_shown_after >= 0)
				trampoline_ClipCursor(nullptr);
			else {
				RECT rect;
				rect.top = 0;
				rect.left = 0;
				rect.right = G->GAME_INTERNAL_WIDTH;
				rect.bottom = G->GAME_INTERNAL_HEIGHT;
				trampoline_ClipCursor(&rect);
			}
			
		}
		return is_shown_after;
	}else
		return trampoline_ShowCursor(bShow);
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

	fail |= InstallHookLate(hUser32, "GetCursorInfo", (void**)&trampoline_GetCursorInfo, Hooked_GetCursorInfo);
	fail |= InstallHookLate(hUser32, "SetCursorPos", (void**)&trampoline_SetCursorPos, Hooked_SetCursorPos);
	fail |= InstallHookLate(hUser32, "GetCursorPos", (void**)&trampoline_GetCursorPos, Hooked_GetCursorPos);
	fail |= InstallHookLate(hUser32, "ScreenToClient", (void**)&trampoline_ScreenToClient, Hooked_ScreenToClient);
	fail |= InstallHookLate(hUser32, "ClipCursor", (void**)&trampoline_ClipCursor, Hooked_ClipCursor);
	fail |= InstallHookLate(hUser32, "ShowCursor", (void**)&trampoline_ShowCursor, Hooked_ShowCursor);

	fail |= InstallHookLate(hUser32, "GetClientRect", (void**)&trampoline_GetClientRect, Hooked_GetClientRect);
	
	fail |= InstallHookLate(hUser32, "SetWindowLongPtrA", (void**)&trampoline_SetWindowLongPtrA, Hooked_SetWindowLongPtrA);
	fail |= InstallHookLate(hUser32, "SetWindowLongPtrW", (void**)&trampoline_SetWindowLongPtrW, Hooked_SetWindowLongPtrW);

	fail |= InstallHookLate(hUser32, "SetWindowLongA", (void**)&trampoline_SetWindowLongA, Hooked_SetWindowLongA);
	fail |= InstallHookLate(hUser32, "SetWindowLongW", (void**)&trampoline_SetWindowLongW, Hooked_SetWindowLongW);

	if (fail) {
		LogOverlay(LOG_DIRE, "Failed to hook mouse cursor functions - hide_cursor will not work\n");
		return;
	}

	LogInfo("Successfully hooked mouse cursor functions for hide_cursor\n");
}

void InternalDimensionsSet()
{
	LogDebug("GAME_INTERNAL_WIDTH = %i, GAME_INTERNAL_HEIGHT = %i \n", G->GAME_INTERNAL_WIDTH, G->GAME_INTERNAL_HEIGHT);
	if (G->SCREEN_UPSCALING > 0 && !G->upscaling_hooks_enabled)
	{
		G->upscaling_hooks_enabled = true;
		//if (G->disable_cursor_pos_hooking_if_hidden)
		//{
		//	RECT rect;
		//	rect.top = 0;
		//	rect.left = 0;
		//	rect.right = G->GAME_INTERNAL_WIDTH;
		//	rect.bottom = G->GAME_INTERNAL_HEIGHT;
		//	trampoline_ClipCursor(&rect);
		//}
		CURSORINFO ci;
		trampoline_GetCursorInfo(&ci);
		if (ci.hCursor != nullptr)
		{
			current_cursor = ci.hCursor;
			if (G->hide_cursor)
				trampoline_SetCursor(InvisibleCursor());
			/*if (!G->disable_cursor_pos_hooking_if_hidden && (ci.flags & CURSOR_SHOWING))
				trampoline_ClipCursor(nullptr);*/
		}
	}
}

void ClipCursor(bool fullscreen)
{
	if (G->upscaling_hooks_enabled)
	{
		G->cursor_clip_hooks_armed = true;
		CURSORINFO ci;
		if (fullscreen && (G->disable_cursor_pos_hooking_if_hidden || (trampoline_GetCursorInfo(&ci) && (ci.hCursor == nullptr || !(ci.flags & CURSOR_SHOWING)))))
		{
			RECT rect;
			rect.top = 0;
			rect.left = 0;
			rect.right = G->GAME_INTERNAL_WIDTH;
			rect.bottom = G->GAME_INTERNAL_HEIGHT;
			trampoline_ClipCursor(&rect);
		}
		else
			trampoline_ClipCursor(nullptr);
	}
}
