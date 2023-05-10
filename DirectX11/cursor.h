#pragma once

#include <windows.h>
#include <unordered_map>
#include <unordered_set>
#define WM_SwapChainInit WM_USER + 101
extern WNDPROC fOrigWndProc;
class OverlayDMIMGUITruGame;
extern OverlayDMIMGUITruGame* wndProcOverlay;
//LRESULT CALLBACK fPassthroughWndProc(HWND hwnd, UINT umessage, WPARAM wparam, LPARAM lparam);
LRESULT CALLBACK fProxyUpscalingWndProc(HWND hwnd, UINT umessage, WPARAM wparam, LPARAM lparam);
LRESULT CALLBACK fProxyWndProc(HWND hwnd, UINT umessage, WPARAM wparam, LPARAM lparam);
BOOL WINAPI real_GetClientRect(_In_ HWND hWnd, _Out_ LPRECT lpRect);
BOOL WINAPI real_GetWindowInfo(_In_ HWND hWnd, _Inout_ PWINDOWINFO pwi);
BOOL WINAPI real_ClipCursor(const RECT* lpRect);
BOOL WINAPI real_GetCursorPos(_Out_ LPPOINT lpPoint);
HCURSOR WINAPI real_SetCursor(_In_opt_ HCURSOR hCursor);
HCURSOR WINAPI real_GetCursor(void);
int WINAPI real_ShowCursor(_In_ BOOL bShow);
BOOL WINAPI real_GetCursorInfo(_Inout_ PCURSORINFO pci);
SHORT WINAPI real_GetAsyncKeyState(int vKey);
void SetCurrentCursor();
//LONG_PTR WINAPI real_GetWindowLongPtrW(_In_ HWND hWnd, int nIndex);
//LONG_PTR WINAPI real_SetWindowLongPtrW(_In_ HWND hWnd, int nIndex, LONG_PTR dwNewLong);
// These functions will bypass our hooks *if* the option to do so has been enabled:
BOOL WINAPI CursorUpscalingBypass_GetClientRect(_In_ HWND hWnd, _Out_ LPRECT lpRect);
BOOL WINAPI CursorUpscalingBypass_GetCursorInfo(_Inout_ PCURSORINFO pci);
BOOL WINAPI CursorUpscalingBypass_ScreenToClient(_In_ HWND hWnd, LPPOINT lpPoint);

int InstallHookLate(HINSTANCE module, char *func, void **trampoline, void *hook);
void InstallMouseHooks(bool hide);
void InstallLateTargetMonitorHooks();
void InstallGetSetWindowLongHooks();
void InternalDimensionsSet();
void Clip(bool fullscreen);
void Clip();
void UpdateClip();
bool heuristic_could_be_possible_resolution(unsigned width, unsigned height);

WNDPROC GetWndProc();
void SetWndProc(WNDPROC wndproc);
void SetStyle(DWORD style);
void SetExStyle(DWORD exstyle);
//void UpdateWindowRect();
extern std::unordered_map<int, std::unordered_set<int>> key_bypass;