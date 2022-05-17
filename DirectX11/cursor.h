#pragma once

#include <windows.h>
extern WNDPROC fOrigWndProc;
LRESULT CALLBACK fProxyWndProc(HWND hwnd, UINT umessage, WPARAM wparam, LPARAM lparam);
LRESULT WINAPI real_DefWindowProcW(_In_ HWND hWnd,
    _In_ UINT Msg,
    _In_ WPARAM wParam,
    _In_ LPARAM lParam);
BOOL WINAPI real_GetClientRect(_In_ HWND hWnd, _Out_ LPRECT lpRect);
BOOL WINAPI real_ClipCursor(const RECT* lpRect);
// These functions will bypass our hooks *if* the option to do so has been enabled:
BOOL WINAPI CursorUpscalingBypass_GetClientRect(_In_ HWND hWnd, _Out_ LPRECT lpRect);
BOOL WINAPI CursorUpscalingBypass_GetCursorInfo(_Inout_ PCURSORINFO pci);
BOOL WINAPI CursorUpscalingBypass_ScreenToClient(_In_ HWND hWnd, LPPOINT lpPoint);

int InstallHookLate(HINSTANCE module, char *func, void **trampoline, void *hook);
void InstallMouseHooks(bool hide);
void InternalDimensionsSet();
void ClipCursor(bool fullscreen);
bool heuristic_could_be_possible_resolution(unsigned width, unsigned height);