#pragma once

#include <windows.h>

BOOL WINAPI real_GetClientRect(_In_ HWND hWnd, _Out_ LPRECT lpRect);
BOOL WINAPI real_ClipCursor(const RECT* lpRect);
// These functions will bypass our hooks *if* the option to do so has been enabled:
BOOL WINAPI CursorUpscalingBypass_GetClientRect(_In_ HWND hWnd, _Out_ LPRECT lpRect);
BOOL WINAPI CursorUpscalingBypass_GetCursorInfo(_Inout_ PCURSORINFO pci);
BOOL WINAPI CursorUpscalingBypass_ScreenToClient(_In_ HWND hWnd, LPPOINT lpPoint);

int InstallHookLate(HINSTANCE module, char *func, void **trampoline, void *hook);
void InstallMouseHooks(bool hide);
void InternalDimensionsSet();
void ClipCursor();