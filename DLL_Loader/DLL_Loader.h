#pragma once

#include <Windows.h>
#include <stdio.h>

/* skipped for now.  Maybe revive if we want to make this the actual wrapper.
extern bool SCREEN_ALLOW_COMMANDS;
extern bool SCREEN_FULLSCREEN;
extern int SCREEN_WIDTH;
extern int SCREEN_HEIGHT;
extern int SCREEN_REFRESH;
extern int FILTER_REFRESH[11];
*/

extern FILE* LogFile;

#ifdef __cplusplus
extern "C" {
#endif

	// --- Legacy D3DKMT & Compatibility Exports ---
	HRESULT WINAPI D3DKMTCloseAdapter();
	HRESULT WINAPI D3DKMTDestroyAllocation();
	HRESULT WINAPI D3DKMTDestroyContext();
	HRESULT WINAPI D3DKMTDestroyDevice();
	HRESULT WINAPI D3DKMTDestroySynchronizationObject();
	HRESULT WINAPI D3DKMTSetDisplayPrivateDriverFormat();
	HRESULT WINAPI D3DKMTSignalSynchronizationObject();
	HRESULT WINAPI D3DKMTUnlock();
	HRESULT WINAPI D3DKMTWaitForSynchronizationObject();
	HRESULT WINAPI D3DKMTCreateAllocation();
	HRESULT WINAPI D3DKMTCreateContext();
	HRESULT WINAPI D3DKMTCreateDevice();
	HRESULT WINAPI D3DKMTCreateSynchronizationObject();
	HRESULT WINAPI D3DKMTEscape();
	HRESULT WINAPI D3DKMTGetContextSchedulingPriority();
	HRESULT WINAPI D3DKMTGetDisplayModeList();
	HRESULT WINAPI D3DKMTGetMultisampleMethodList();
	HRESULT WINAPI D3DKMTGetRuntimeData();
	HRESULT WINAPI D3DKMTGetSharedPrimaryHandle();
	HRESULT WINAPI D3DKMTLock();
	HRESULT WINAPI D3DKMTPresent();
	HRESULT WINAPI D3DKMTQueryAllocationResidency();
	HRESULT WINAPI D3DKMTRender();
	HRESULT WINAPI D3DKMTSetAllocationPriority();
	HRESULT WINAPI D3DKMTSetContextSchedulingPriority();
	HRESULT WINAPI D3DKMTSetDisplayMode();
	HRESULT WINAPI D3DKMTSetGammaRamp();
	HRESULT WINAPI D3DKMTSetVidPnSourceOwner();
	HRESULT WINAPI D3DKMTWaitForVerticalBlankEvent();
	HRESULT WINAPI D3DKMTQueryAdapterInfo(struct _D3DKMT_QUERYADAPTERINFO* info);
	HRESULT WINAPI OpenAdapter10(struct D3D10DDIARG_OPENADAPTER* adapter);
	HRESULT WINAPI OpenAdapter10_2(struct D3D10DDIARG_OPENADAPTER* adapter);
	int WINAPI D3DKMTGetDeviceState(int a);
	int WINAPI D3DKMTOpenAdapterFromHdc(int a);
	int WINAPI D3DKMTOpenResource(int a);
	int WINAPI D3DKMTQueryResourceInfo(int a);

	// --- Core DXGI Exports ---
	HRESULT WINAPI CreateDXGIFactory(REFIID riid, void** ppFactory);
	HRESULT WINAPI CreateDXGIFactory1(REFIID riid, void** ppFactory);
	HRESULT WINAPI CreateDXGIFactory2(UINT Flags, REFIID riid, void** ppFactory);
	void WINAPI DXGIDumpJournal(void(__stdcall* function)(const char*));
	HRESULT WINAPI DXGID3D10CreateDevice(HMODULE d3d10core, struct IDXGIFactory* factory, struct IDXGIAdapter* adapter, UINT flags, void* unknown0, void** device);
	HRESULT WINAPI DXGID3D10CreateLayeredDevice(int a, int b, int c, int d, int e);
	HRESULT WINAPI DXGID3D10GetLayeredDeviceSize(const void* pLayers, UINT NumLayers);
	HRESULT WINAPI DXGID3D10RegisterLayers(const struct dxgi_device_layer* layers, UINT layer_count);
	HRESULT WINAPI DXGIReportAdapterConfiguration(int a);

	// --- Modern Windows 10 & Windows 11 Exports ---
	HRESULT WINAPI ApplyCompatResolutionQuirking(UINT* p1, UINT* p2);
	HRESULT WINAPI CompatString(const char* p1, DWORD* p2, char* p3, bool p4);
	HRESULT WINAPI CompatValue(const char* p1, UINT64* p2);
	HRESULT WINAPI DXGID3D10ETWRundown();
	HRESULT WINAPI DXGIGetDebugInterface1(UINT Flags, REFIID riid, void** pDebug);
	HRESULT WINAPI DXGIRevertToSxS();
	HRESULT WINAPI PIXBeginCapture(UINT p1, void* p2);
	HRESULT WINAPI PIXEndCapture();
	HRESULT WINAPI PIXGetCaptureState();
	HRESULT WINAPI SetAppCompatStringPointer(SIZE_T p1, const char* p2);
	HRESULT WINAPI UpdateHMDEmulationStatus(bool p1);
	HRESULT WINAPI DXGIDeclareAdapterRemovalSupport();
	HRESULT WINAPI DXGIDisableVBlankVirtualization();

#ifdef __cplusplus
}
#endif
