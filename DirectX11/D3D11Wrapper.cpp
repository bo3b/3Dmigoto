#include "D3D11Wrapper.h"

#include "log.h"
#include "Globals.h"
#include "IniHandler.h"
#include "HookedDXGI.h"
#include "HackerContextDirectMode3DV.h"
#include "FrameAnalysis.h"
#include "HackerDXGI.h"
#include "HackerSwapChainOutput.h"
#include <filesystem>

#if(_WIN64)
#define EGO_DLL L"EOSOVH-Win64-Shipping.dll"
#else
#define EGO_DLL L"EOSOVH-Win32-Shipping.dll"
#endif
//#include "OldNvAPI.h"

//#include <dxgidebug.h>
//#include <Shlobj.h>
//#include <Winuser.h>
//#include <map>
//#include <vector>
//#include <set>
//#include <iterator>
//#include <string>
//
//#include "util.h"
//#include "Override.h"
//#include "HackerDevice.h"
//#include "HackerContext.h"
#include "ThreadPool.h"

// The Log file and the Globals are both used globally, and these are the actual
// definitions of the variables.  All other uses will be via the extern in the 
// globals.h and log.h files.

// Globals used to be allocated on the heap, which is pointless given that it
// is global, and fragile given that we now have a second entry point for the
// profile helper that does not use the same init paths as the regular dll.
// Statically allocate it as StaticG and point the old G pointer to it to avoid
// needing to change every reference.
Globals StaticG;
Globals *G = &StaticG;

FILE *LogFile = 0;		// off by default.
bool gLogDebug = false;


// This critical section must be held to avoid race conditions when creating
// any resource. The nvapi functions used to set the resource creation mode
// affect global state, so if multiple threads are creating resources
// simultaneously it is possible for a StereoMode override or stereo/mono copy
// on one thread to affect another. This should be taken before setting the
// surface creation mode and released only after it has been restored. If the
// creation mode is not being set it should still be taken around the actual
// CreateXXX call.
CRITICAL_SECTION resource_creation_mode_lock;

// This function checks if 3DMigoto is running in the intended executable - it
// is similar to verify_intended_target() that we use in DllMain to bail out of
// unwanted executables when using the 3DMigoto loader, and uses the same
// [Loader]target ini setting (because adding a second setting would be
// confusing). But in this case we could be loaded from the game directory so
// we can't simply unload outselves and still need to pass d3d11.dll exported
// functions through to the original. We just will skip wrapping/hooking the
// device/context or intercepting the swap chain.
static bool verify_intended_target_late()
{
	wchar_t exe_path[MAX_PATH];
	wchar_t target[MAX_PATH];
	size_t target_len, exe_len;

	if (!GetIniBool(L"Loader", L"check_target_even_without_loader", false, NULL))
		return true;

	if (GetIniString(L"Loader", L"Target", NULL, target, MAX_PATH) == 0)
		return true;

	if (!GetModuleFileName(NULL, exe_path, MAX_PATH))
		return false;

	// If we are loading into an application with a generic name like
	// "game.exe" we may want to check part of the directory structure as well,
	// so we will do the comparison using the end of the full executable path.
	target_len = wcslen(target);
	exe_len = wcslen(exe_path);
	if (exe_len < target_len)
		return false;

	// Unless we are matching a full path we do expect the match be immediately
	// following a directory separator, even if this was not explicitly stated
	// in the target string:
	if (target[0] != L'\\' && exe_len > target_len && exe_path[exe_len - target_len - 1] != L'\\')
		return false;

	return !_wcsicmp(exe_path + exe_len - target_len, target);
}

// During the initialize, we will also Log every setting that is enabled, so that the log
// has a complete list of active settings.  This should make it more accurate and clear.

static bool InitializeDLL()
{
	if (G->gInitialized)
		return true;

	wchar_t iniFile[MAX_PATH], logFilename[MAX_PATH];
	G->gInitialized = true;

	if (!GetModuleFileName(migoto_handle, iniFile, MAX_PATH))
		DoubleBeepExit();
	wcsrchr(iniFile, L'\\')[1] = 0;
	wcscpy(logFilename, iniFile);
	wcscat(iniFile, INI_FILENAME);
	wcscat(logFilename, L"d3d11_log.txt");
	warn_of_conflicting_d3dx(iniFile);
	if (GetPrivateProfileString(L"Rendering", L"base_path_override", 0, G->BASE_PATH_OVERRIDE, MAX_PATH, iniFile))
	{
		while (G->BASE_PATH_OVERRIDE[wcslen(G->BASE_PATH_OVERRIDE) - 1] == L' ')
			G->BASE_PATH_OVERRIDE[wcslen(G->BASE_PATH_OVERRIDE) - 1] = 0;

		if (G->BASE_PATH_OVERRIDE[wcslen(G->BASE_PATH_OVERRIDE) - 1] != L'\\')
			wcscat(G->BASE_PATH_OVERRIDE, L"\\");
	}
	//do
	//{
	//	Sleep(250);
	//} while (!IsDebuggerPresent());
	//	__debugbreak();
	bool gp = GameProfile();
	LoadConfigFile(gp, iniFile, logFilename);

	G->bIntendedTargetExe = verify_intended_target_late();
	if (!G->bIntendedTargetExe) {
		LogInfo("Executable does not match [Loader]Target setting, disabling core functionality\n");
		return false;
	}

	G->bIntendedTargetExe = verify_intended_target_late();
	if (!G->bIntendedTargetExe) {
		LogInfo("Executable does not match [Loader]Target setting, disabling core functionality\n");
		return false;
	}

	// Preload OUR nvapi before we call init because we need some of our calls.
#if(_WIN64)
#define NVAPI_DLL L"nvapi64.dll"
#else
#define NVAPI_DLL L"nvapi.dll"
#endif

	wchar_t nvapi_path[MAX_PATH];
	if (G->BASE_PATH_OVERRIDE[0] != 0)
	{
		wcscpy_s(nvapi_path, G->BASE_PATH_OVERRIDE);
		wcscat(nvapi_path, NVAPI_DLL);
		LoadLibrary(nvapi_path);
	}
	else {
		// Load our nvapi wrapper from the same directory as our DLL, for injection cases
		if (GetModuleFileName(migoto_handle, nvapi_path, MAX_PATH)) {
			wcsrchr(nvapi_path, L'\\')[1] = '\0';
			wcscat(nvapi_path, NVAPI_DLL);
			LoadLibrary(nvapi_path);
		}
	}

	NvAPI_ShortString errorMessage;
	NvAPI_Status status;

	//if (G->gForceStereo == 2 && G->gDirectMode == 0)
	//{
	//	
	//}

	//NvAPIOverride();
	//status = Profiling::NvAPI_Stereo_Enable();
	//if (status != NVAPI_OK)
	//{
	//	NvAPI_GetErrorMessage(status, errorMessage);
	//	LogInfo("  NvAPI_Stereo_Enable failed: %s\n", errorMessage);
	//	return false;
	//}
	//(*fnisSandBoxStereoEnabled)();
	// Tell our nvapi.dll that it's us calling, and it's OK.
	NvAPIOverride();
	status = NvAPI_Initialize();
	if (status != NVAPI_OK)
	{
		NvAPI_GetErrorMessage(status, errorMessage);
		LogInfo("  NvAPI_Initialize failed: %s\n", errorMessage);
		return false;
	}

	log_nv_driver_version();
	log_check_and_update_nv_profiles();
	globals_from_profile();

	// This sequence is to make the force_no_nvapi work.  When the game pCars
	// starts it calls NvAPI_Initialize that we want to return an error for.
	// But, the NV stereo driver ALSO calls NvAPI_Initialize, and we need to let
	// that one go through.  So by calling Stereo_Enable early here, we force
	// the NV stereo to load and take advantage of the pending NvAPIOverride,
	// then all subsequent game calls to Initialize will return an error.
	if (G->gForceNoNvAPI)
	{
		NvAPIOverride();
		status = Profiling::NvAPI_Stereo_Enable();
		if (status != NVAPI_OK)
		{
			NvAPI_GetErrorMessage(status, errorMessage);
			LogInfo("  NvAPI_Stereo_Enable failed: %s\n", errorMessage);
			return false;
		}
	}
	//status = CheckStereo();
	//if (status != NVAPI_OK)
	//{
	//	NvAPI_GetErrorMessage(status, errorMessage);
	//	LogInfo("  *** stereo is disabled: %s  ***\n", errorMessage);
	//	return false;
	//}

	// If we are going to use 3D Vision Direct Mode, we need to set the driver 
	// into that mode early, before any possible CreateDevice occurs.
	if (G->gForceStereo == 2)
	{
		if (G->gDirectMode == Nvidia_DX11 || G->gDirectMode == Nvidia_DX9)
		{
			NvAPIOverride();
			status = NvAPI_Stereo_SetDriverMode(NVAPI_STEREO_DRIVER_MODE_DIRECT);
			if (status != NVAPI_OK)
			{
				NvAPI_GetErrorMessage(status, errorMessage);
				LogInfo("*** NvAPI_Stereo_SetDriverMode to Direct, failed: %s\n", errorMessage);
				return false;
			}
			LogInfo("  NvAPI_Stereo_SetDriverMode successfully set to Direct Mode\n");
			NvAPIOverride();
			status = Profiling::NvAPI_Stereo_Enable();
			if (status != NVAPI_OK)
			{
				NvAPI_GetErrorMessage(status, errorMessage);
				LogInfo("  NvAPI_Stereo_Enable failed: %s\n", errorMessage);
				return false;
			}
			//NvU8 IsStereoEnabled;
			//status = NvAPI_Stereo_IsEnabled(&IsStereoEnabled);
			//LogInfo("  NvAPI_Stereo_IsEnabled: %i\n", IsStereoEnabled);
		}
		//else if (G->gDirectMode != 0){
		//	status = NvAPI_Stereo_Disable();
		//	if (status != NVAPI_OK)
		//	{
		//		NvAPI_GetErrorMessage(status, errorMessage);
		//		LogInfo("*** NvAPI_Stereo_Disable, failed: %s\n", errorMessage);
		//		return false;
		//	}
		//	//if (G->gDirectMode == 0)
		//	//{
		//		//G->nvusb_ctx = nvstusb_init(nullptr);
		//	//}
		//}
		else 
		{
			status = NvAPI_Stereo_Disable();
			if (status != NVAPI_OK)
			{
				NvAPI_GetErrorMessage(status, errorMessage);
				LogInfo("*** NvAPI_Stereo_Disable, failed: %s\n", errorMessage);
				return false;
			}
			/*status = NvAPI_Stereo_SetDriverMode(NVAPI_STEREO_DRIVER_MODE_DIRECT);
			if (status != NVAPI_OK)
			{
				NvAPI_GetErrorMessage(status, errorMessage);
				LogInfo("*** NvAPI_Stereo_SetDriverMode to Direct, failed: %s\n", errorMessage);
				return false;
			}*/
		}
		
		//LogInfo("  test Direct Mode\n"); 

		//nvstusb_context *ctx = nvstusb_init(nullptr);
	}

	LogInfo("\n***  D3D11 DLL successfully initialized.  ***\n\n");
	return true;
}

void DestroyDLL()
{
	ImguiDeinit();
	boost::asio::thread_pool* pool = get_save_config_pool();
	if (pool)
	{
		boost::asio::post(*pool, []()
			{
				SaveConfig();
			});
	}
	else
		SavePersistentSettings();

	if (LogFile)
	{
		LogInfo("Destroying DLL...\n");
		fclose(LogFile);
	}
}

int WINAPI D3DKMTCloseAdapter()
{
	LogDebug("D3DKMTCloseAdapter called.\n");

	return 0;
}
int WINAPI D3DKMTDestroyAllocation()
{
	LogDebug("D3DKMTDestroyAllocation called.\n");

	return 0;
}
int WINAPI D3DKMTDestroyContext()
{
	LogDebug("D3DKMTDestroyContext called.\n");

	return 0;
}
int WINAPI D3DKMTDestroyDevice()
{
	LogDebug("D3DKMTDestroyDevice called.\n");

	return 0;
}
int WINAPI D3DKMTDestroySynchronizationObject()
{
	LogDebug("D3DKMTDestroySynchronizationObject called.\n");

	return 0;
}
int WINAPI D3DKMTSetDisplayPrivateDriverFormat()
{
	LogDebug("D3DKMTSetDisplayPrivateDriverFormat called.\n");

	return 0;
}
int WINAPI D3DKMTSignalSynchronizationObject()
{
	LogDebug("D3DKMTSignalSynchronizationObject called.\n");

	return 0;
}
int WINAPI D3DKMTUnlock()
{
	LogDebug("D3DKMTUnlock called.\n");

	return 0;
}
int WINAPI D3DKMTWaitForSynchronizationObject()
{
	LogDebug("D3DKMTWaitForSynchronizationObject called.\n");

	return 0;
}
int WINAPI D3DKMTCreateAllocation()
{
	LogDebug("D3DKMTCreateAllocation called.\n");

	return 0;
}
int WINAPI D3DKMTCreateContext()
{
	LogDebug("D3DKMTCreateContext called.\n");

	return 0;
}
int WINAPI D3DKMTCreateDevice()
{
	LogDebug("D3DKMTCreateDevice called.\n");

	return 0;
}
int WINAPI D3DKMTCreateSynchronizationObject()
{
	LogDebug("D3DKMTCreateSynchronizationObject called.\n");

	return 0;
}
int WINAPI D3DKMTEscape()
{
	LogDebug("D3DKMTEscape called.\n");

	return 0;
}
int WINAPI D3DKMTGetContextSchedulingPriority()
{
	LogDebug("D3DKMTGetContextSchedulingPriority called.\n");

	return 0;
}
int WINAPI D3DKMTGetDisplayModeList()
{
	LogDebug("D3DKMTGetDisplayModeList called.\n");

	return 0;
}
int WINAPI D3DKMTGetMultisampleMethodList()
{
	LogDebug("D3DKMTGetMultisampleMethodList called.\n");

	return 0;
}
int WINAPI D3DKMTGetRuntimeData()
{
	LogDebug("D3DKMTGetRuntimeData called.\n");

	return 0;
}
int WINAPI D3DKMTGetSharedPrimaryHandle()
{
	LogDebug("D3DKMTGetRuntimeData called.\n");

	return 0;
}
int WINAPI D3DKMTLock()
{
	LogDebug("D3DKMTLock called.\n");

	return 0;
}
int WINAPI D3DKMTPresent()
{
	LogDebug("D3DKMTPresent called.\n");

	return 0;
}
int WINAPI D3DKMTQueryAllocationResidency()
{
	LogDebug("D3DKMTQueryAllocationResidency called.\n");

	return 0;
}
int WINAPI D3DKMTRender()
{
	LogDebug("D3DKMTRender called.\n");

	return 0;
}
int WINAPI D3DKMTSetAllocationPriority()
{
	LogDebug("D3DKMTSetAllocationPriority called.\n");

	return 0;
}
int WINAPI D3DKMTSetContextSchedulingPriority()
{
	LogDebug("D3DKMTSetContextSchedulingPriority called.\n");

	return 0;
}
int WINAPI D3DKMTSetDisplayMode()
{
	LogDebug("D3DKMTSetDisplayMode called.\n");

	return 0;
}
int WINAPI D3DKMTSetGammaRamp()
{
	LogDebug("D3DKMTSetGammaRamp called.\n");

	return 0;
}
int WINAPI D3DKMTSetVidPnSourceOwner()
{
	LogDebug("D3DKMTSetVidPnSourceOwner called.\n");

	return 0;
}

typedef ULONG 	D3DKMT_HANDLE;
typedef int		KMTQUERYADAPTERINFOTYPE;

typedef struct _D3DKMT_QUERYADAPTERINFO
{
	D3DKMT_HANDLE           hAdapter;
	KMTQUERYADAPTERINFOTYPE Type;
	VOID                    *pPrivateDriverData;
	UINT                    PrivateDriverDataSize;
} D3DKMT_QUERYADAPTERINFO;

typedef void *D3D10DDI_HRTADAPTER;
typedef void *D3D10DDI_HADAPTER;
typedef void D3DDDI_ADAPTERCALLBACKS;
typedef void D3D10DDI_ADAPTERFUNCS;
typedef void D3D10_2DDI_ADAPTERFUNCS;

typedef struct D3D10DDIARG_OPENADAPTER
{
	D3D10DDI_HRTADAPTER           hRTAdapter;
	D3D10DDI_HADAPTER             hAdapter;
	UINT                          Interface;
	UINT                          Version;
	const D3DDDI_ADAPTERCALLBACKS *pAdapterCallbacks;
	union {
		D3D10DDI_ADAPTERFUNCS   *pAdapterFuncs;
		D3D10_2DDI_ADAPTERFUNCS *pAdapterFuncs_2;
	};
} D3D10DDIARG_OPENADAPTER;

static HMODULE hD3D11 = 0;

typedef int (WINAPI *tD3DKMTQueryAdapterInfo)(_D3DKMT_QUERYADAPTERINFO *);
static tD3DKMTQueryAdapterInfo _D3DKMTQueryAdapterInfo;

typedef int (WINAPI *tOpenAdapter10)(D3D10DDIARG_OPENADAPTER *adapter);
static tOpenAdapter10 _OpenAdapter10;

typedef int (WINAPI *tOpenAdapter10_2)(D3D10DDIARG_OPENADAPTER *adapter);
static tOpenAdapter10_2 _OpenAdapter10_2;

typedef int (WINAPI *tD3D11CoreCreateDevice)(__int32, int, int, LPCSTR lpModuleName, int, int, int, int, int, int);
static tD3D11CoreCreateDevice _D3D11CoreCreateDevice;

typedef HRESULT(WINAPI *tD3D11CoreCreateLayeredDevice)(const void *unknown0, DWORD unknown1, const void *unknown2, REFIID riid, void **ppvObj);
static tD3D11CoreCreateLayeredDevice _D3D11CoreCreateLayeredDevice;

typedef SIZE_T(WINAPI *tD3D11CoreGetLayeredDeviceSize)(const void *unknown0, DWORD unknown1);
static tD3D11CoreGetLayeredDeviceSize _D3D11CoreGetLayeredDeviceSize;

typedef HRESULT(WINAPI *tD3D11CoreRegisterLayers)(const void *unknown0, DWORD unknown1);
static tD3D11CoreRegisterLayers _D3D11CoreRegisterLayers;

typedef int (WINAPI *tD3DKMTGetDeviceState)(int a);
static tD3DKMTGetDeviceState _D3DKMTGetDeviceState;

typedef int (WINAPI *tD3DKMTOpenAdapterFromHdc)(int a);
static tD3DKMTOpenAdapterFromHdc _D3DKMTOpenAdapterFromHdc;

typedef int (WINAPI *tD3DKMTOpenResource)(int a);
static tD3DKMTOpenResource _D3DKMTOpenResource;

typedef int (WINAPI *tD3DKMTQueryResourceInfo)(int a);
static tD3DKMTQueryResourceInfo _D3DKMTQueryResourceInfo;

PFN_D3D11_CREATE_DEVICE _D3D11CreateDevice;
PFN_D3D11_CREATE_DEVICE_AND_SWAP_CHAIN _D3D11CreateDeviceAndSwapChain;

#ifdef NTDDI_WIN10
PFN_D3D11ON12_CREATE_DEVICE _D3D11On12CreateDevice;
#endif
std::map<int, std::map<int, std::pair<IDXGIOutput*, IDXGIAdapter*>>> orderedMonitors;
std::unordered_map<HMONITOR, std::pair<UINT, std::pair<IDXGIOutput*, IDXGIAdapter*>>> monitors;
IDXGIOutput* outputGame = nullptr;
IDXGIOutput* outputOverride = nullptr;
IDXGIAdapter* adapterOverride = nullptr;
void EnumerateOutputs(IDXGIAdapter* pAdapter, std::map<int, std::map<int, std::pair<IDXGIOutput*, IDXGIAdapter*>>> *pOrderedMonitors)
{
	UINT x = 0;
	IDXGIOutput* pOutput;
	while (pAdapter->EnumOutputs(x, &pOutput) != DXGI_ERROR_NOT_FOUND)
	{
		DXGI_OUTPUT_DESC desc;
		pOutput->GetDesc(&desc);

		(*(pOrderedMonitors))[desc.DesktopCoordinates.left][desc.DesktopCoordinates.top] = std::make_pair(pOutput, pAdapter);

		++x;
	}
}
double distance(double x1, double y1, double x2, double y2) {
	double dx = x2 - x1;
	double dy = y2 - y1;
	return sqrt(dx * dx + dy * dy);
}
int IntersectionArea(const RECT rect1, const RECT rect2) {
	int left = max(rect1.left, rect2.left);
	int top = max(rect1.top, rect2.top);
	int right = min(rect1.right, rect2.right);
	int bottom = min(rect1.bottom, rect2.bottom);
	int width = right - left;
	int height = bottom - top;
	return max(0, width) * max(0, height);
}
HMONITOR NearestMonitorFromRect(RECT rect) {
	bool upscaling_hooks_armed = get_tls()->upscaling_hooks_armed;
	get_tls()->upscaling_hooks_armed = false;
	HMONITOR top_lef_mon = MonitorFromPoint(POINT{ rect.left, rect.top }, 0);
	HMONITOR bottom_right_mon = MonitorFromPoint(POINT{ rect.right, rect.bottom}, 0);
	
	if (top_lef_mon == bottom_right_mon) {
		get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
		return top_lef_mon;
	}
	HMONITOR mon = nullptr;
	double max_area = 0;
	for (auto it : orderedMonitors)
	{
		for (auto _it : it.second)
		{
			DXGI_OUTPUT_DESC desc;
			_it.second.first->GetDesc(&desc);
			double area = IntersectionArea(desc.DesktopCoordinates, rect);
			if (area > max_area)
			{
				max_area = area;
				mon = desc.Monitor;
			}
		}
	}
	get_tls()->upscaling_hooks_armed = upscaling_hooks_armed;
	return mon;
}
IDXGIOutput* NearestOutputFromRect(RECT rect) {
	HMONITOR mon = NearestMonitorFromRect(rect);
	if (!mon)
		return nullptr;
	auto it = monitors.find(mon);
	if (it == monitors.end())
		return nullptr;
	return it->second.second.first;
}

HMONITOR NearestMonitorFromRect(int left, int top, int width, int height)
{
	return NearestMonitorFromRect(RECT{ left, top, left + width, top + height });
}
IDXGIOutput* NearestOutputFromRect(int left, int top, int width, int height)
{
	return NearestOutputFromRect(RECT{ left, top, left + width, top + height });
}
MoveBetweenMonitorsKeyCodes GetMoveBetweenMonitorsKeyCodes() {
	//HKEY hKey;
	//LONG queryResult = RegOpenKeyEx(HKEY_CURRENT_USER, L"Control Panel\\Desktop", 0, KEY_QUERY_VALUE, &hKey);
	MoveBetweenMonitorsKeyCodes result = MoveBetweenMonitorsKeyCodes();
	return result;
	//if (queryResult != ERROR_SUCCESS) {
	//	return result;
	//}

	//DWORD type;
	//DWORD valueSize;
	//queryResult = RegQueryValueEx(hKey, L"UserPreferencesMask", nullptr, &type, nullptr, &valueSize);
	//if (queryResult != ERROR_SUCCESS || type != REG_BINARY || valueSize < 72) {
	//	RegCloseKey(hKey);
	//	return result;
	//}

	//std::vector<BYTE> valueData(valueSize);
	//queryResult = RegGetValue(hKey, nullptr, L"UserPreferencesMask", RRF_RT_REG_BINARY, nullptr, valueData.data(), &valueSize);
	//RegCloseKey(hKey);
	//if (queryResult != ERROR_SUCCESS) {
	//	return result;
	//}

	////std::vector<int> modifiers;
	////for (int i = 0; i < 8; i++) {
	////	DWORD modifierKeyCode = 0;
	////	DWORD bitPosition = i * 3 + 24;
	////	DWORD bitMask = 0x7 << bitPosition;
	////	DWORD bitField = (valueData[41] & bitMask) >> bitPosition;

	////	if (bitField != 0) {
	////		switch (bitField) {
	////		case 1:
	////			modifierKeyCode = VK_SHIFT;
	////			break;
	////		case 2:
	////			modifierKeyCode = VK_CONTROL;
	////			break;
	////		case 3:
	////			modifierKeyCode = VK_MENU;
	////			break;
	////		case 6:
	////			modifierKeyCode = VK_CONTROL | VK_MENU;
	////			break;
	////		case 7:
	////			modifierKeyCode = VK_SHIFT | VK_CONTROL | VK_MENU;
	////			break;
	////		default:
	////			// Unsupported bit field value
	////			return result;
	////		}
	////		modifiers.push_back(modifierKeyCode);
	////	}
	////}
	////for (int i = 0; i < 256; i++) {
	////	if (std::find(modifiers.begin(), modifiers.end(), i) != modifiers.end()) {
	////		continue; // Skip modifiers
	////	}

	////	// Test if key code moves window to the left monitor
	////	if (TestMoveBetweenMonitorsKey(i, valueData, 0)) {
	////		result.moveLeftKeyCode = i;
	////	}

	////	// Test if key code moves window to the right monitor
	////	if (TestMoveBetweenMonitorsKey(i, valueData, 1)) {
	////		result.moveRightKeyCode = i;
	////	}
	////}
	//BYTE* modifierByte = &valueData[48];
	//std::vector<int> modifiers;
	//for (int i = 0; i < 8; ++i) {
	//	UINT bitMask = 1 << i;
	//	if ((*modifierByte & bitMask) != 0) {
	//		if (i == 0) {
	//			modifiers.push_back(VK_SHIFT);
	//		}
	//		else if (i == 1) {
	//			modifiers.push_back(VK_CONTROL);
	//		}
	//		else if (i == 2) {
	//			modifiers.push_back(VK_MENU);
	//		}
	//		else if (i == 3) {
	//			modifiers.push_back(VK_LWIN);
	//		}
	//		else if (i == 4) {
	//			modifiers.push_back(VK_RWIN);
	//		}
	//		else if (i == 5) {
	//			modifiers.push_back(VK_APPS);
	//		}
	//		else if (i == 6) {
	//			modifiers.push_back(VK_LWIN);
	//		}
	//		else if (i == 7) {
	//			modifiers.push_back(VK_RWIN);
	//		}
	//	}
	//}
	//int moveLeftKeyCode = -1;
	//int moveRightKeyCode = -1;
	//for (int i = 0; i < 256; ++i) {
	//	if (std::find(modifiers.begin(), modifiers.end(), i) != modifiers.end()) {
	//		continue; // Skip modifiers
	//	}
	//	BYTE* keyCodeData = &valueData[8];
	//	BYTE* leftKeyCodeByte = &keyCodeData[2];
	//	BYTE* rightKeyCodeByte = &keyCodeData[3];

	//	if (i == *leftKeyCodeByte && (keyCodeData[1] & 0x1) != 0) {
	//		moveLeftKeyCode = i;
	//	}

	//	if (i == *rightKeyCodeByte && (keyCodeData[1] & 0x2) != 0) {
	//		moveRightKeyCode = i;
	//	}
	//}

	//// If we couldn't find valid key codes, return the default ones
	//if (result.moveLeftKeyCode == 0 || result.moveRightKeyCode == 0) {
	//	return result;
	//}
	//else {
	//	result.modifiers = modifiers;
	//}

	//return result;
}
void SetOutputOverride(IDXGIOutput *pOutput, IDXGIAdapter *pAdapter, HWND outputWindow)
{
	outputOverride = pOutput;
	outputOverride->AddRef();
	DXGI_OUTPUT_DESC desc;
	outputOverride->GetDesc(&desc);
	G->override_desktop = desc.DesktopCoordinates;
	adapterOverride = pAdapter;

	G->SCREEN_WIDTH = G->override_desktop.right - G->override_desktop.left;
	G->SCREEN_HEIGHT = G->override_desktop.bottom - G->override_desktop.top;

	if (outputWindow)
	{
		WINDOWINFO info;
		real_GetWindowInfo(outputWindow, &info);
		IDXGIOutput* pGame = NearestOutputFromRect(info.rcClient);
		if (!pGame && !outputGame)
		{
			outputOverride->Release();
			outputOverride = nullptr;
			G->override_desktop = RECT{ 0, 0, 0, 0 };
			return;
		}
		if (pGame)
		{
			if (outputGame)
				outputGame->Release();
			outputGame = pGame;
			outputGame->AddRef();
			DXGI_OUTPUT_DESC desc;
			outputGame->GetDesc(&desc);
			G->game_desktop = desc.DesktopCoordinates;
			if (G->target_display_mode)
				InstallLateTargetMonitorHooks();
		}
	}
}
MoveBetweenMonitorsKeyCodes moveBetweenMonitorKeyCodes;
void OutputTarget(HWND outputWindow, IDXGIAdapter *pGameAdapter)
{
	if ((G->target_display < 0 && G->target_display_device_name == L"") || (outputOverride && outputGame) || (!outputWindow && !pGameAdapter))
		return;
	if (outputOverride)
	{
		if (!outputWindow)
			return;
		WINDOWINFO info;
		real_GetWindowInfo(outputWindow, &info);
		IDXGIOutput *pGame = NearestOutputFromRect(info.rcClient);
		if (!pGame && !outputGame)
		{
			outputOverride->Release();
			outputOverride = nullptr;
			G->override_desktop = RECT{ 0, 0, 0, 0 };
			return;
		}
		if (pGame)
		{
			if (outputGame)
				outputGame->Release();
			outputGame = pGame;
			outputGame->AddRef();
			DXGI_OUTPUT_DESC desc;
			outputGame->GetDesc(&desc);
			G->game_desktop = desc.DesktopCoordinates;
			if (G->target_display_mode)
				InstallLateTargetMonitorHooks();

		}
		return;
	}

	moveBetweenMonitorKeyCodes = GetMoveBetweenMonitorsKeyCodes();

	IDXGIFactory* pFactory = NULL;
	if (FAILED(CreateDXGIFactory(__uuidof(IDXGIFactory), (void**)&pFactory)) || !pFactory)
		return;
	IDXGIAdapter* pAdapter = nullptr;
	for (UINT i = 0;
		pFactory->EnumAdapters(i, &pAdapter) != DXGI_ERROR_NOT_FOUND;
		++i)
	{
		EnumerateOutputs(pAdapter, &orderedMonitors);
	}
	int x = 0;
	IDXGIOutput* pOutputByID = nullptr;
	IDXGIAdapter* pAdapterByID = nullptr;
	for (auto it : orderedMonitors)
	{
		for (auto _it : it.second)
		{
			DXGI_OUTPUT_DESC desc;
			_it.second.first->GetDesc(&desc);
			LogInfo("display left - %i, top - %i, x - %i\n", desc.DesktopCoordinates.left, desc.DesktopCoordinates.top, x);
			monitors[desc.Monitor] = std::make_pair(x, _it.second);
			if (G->target_display_device_name != L"" && !pOutputByID && G->target_display_device_name == desc.DeviceName)
			{
				G->target_display_device_name_override = true;
				pOutputByID = _it.second.first;
				pAdapterByID = _it.second.second;
			}
			x++;
		}
	}
	if (monitors.size() > 1)
	{
		if (pOutputByID)
		{
			SetOutputOverride(pOutputByID, pAdapterByID, outputWindow);
		}
		else {
			if (monitors.size() < (G->target_display + 1))
				monitors.clear();
			for (auto it : monitors)
			{
				if (it.second.first == G->target_display)
				{
					SetOutputOverride(it.second.second.first, it.second.second.second, outputWindow);
					break;
				}
			}
		}
	}
	if (!outputOverride)
		monitors.clear();
	pFactory->Release();

}
void InitD311()
{
	UINT ret;

	if (hD3D11) return;

	InitializeCriticalSectionPretty(&G->mCriticalSection);
	InitializeCriticalSectionPretty(&G->mResourcesLock);
	InitializeCriticalSectionPretty(&resource_creation_mode_lock);
	InitializeCriticalSectionPretty(&G->shader_regex_cs);
	InitializeCriticalSectionPretty(&G->shader_regex_compile_cs);

	InitializeDLL();
	

	// Chain through to the either the original DLL in the system, or to a proxy
	// DLL with the same interface, specified in the d3dx.ini file.
	// In the proxy load case, the load_library_redirect flag must be set to
	// zero, otherwise the proxy d3d11.dll will call back into us, and create
	// an infinite loop.

	if (G->CHAIN_DLL_PATH[0])
	{
		LogInfo("Proxy loading active, Forcing load_library_redirect=0\n");
		G->load_library_redirect = 0;

		wchar_t sysDir[MAX_PATH] = {0};
		if (G->BASE_PATH_OVERRIDE[0] != 0)
		{
			wcscpy_s(sysDir, G->BASE_PATH_OVERRIDE);
		}
		else
		{
			if (!GetModuleFileName(migoto_handle, sysDir, MAX_PATH)) {
				LogInfo("GetModuleFileName failed\n");
				DoubleBeepExit();
			}
			wcsrchr(sysDir, L'\\')[1] = 0;
		}
		wcscat(sysDir, G->CHAIN_DLL_PATH);
		if (LogFile)
		{
			char path[MAX_PATH];
			wcstombs(path, sysDir, MAX_PATH);
			LogInfo("trying to chain load %s\n", path);
		}
		hD3D11 = LoadLibrary(sysDir);
		if (!hD3D11)
		{
			if (LogFile)
			{
				char path[MAX_PATH];
				wcstombs(path, G->CHAIN_DLL_PATH, MAX_PATH);
				LogInfo("load failed. Trying to chain load %s\n", path);
			}
			hD3D11 = LoadLibrary(G->CHAIN_DLL_PATH);
		}
		LogInfo("Proxy loading result: %p\n", hD3D11);
	}
	else
	{
		// We'll look for this in DLLMainHook to avoid callback to self.		
		// Must remain all lower case to be matched in DLLMainHook.
		// We need the system d3d11 in order to find the original proc addresses.
		// We hook LoadLibraryExW, so we need to use that here.
		LogInfo("Trying to load original_d3d11.dll\n");
		hD3D11 = LoadLibraryEx(L"original_d3d11.dll", NULL, 0);
		if (hD3D11 == NULL)
		{
			wchar_t libPath[MAX_PATH];
			LogInfo("*** LoadLibrary on original_d3d11.dll failed.\n");

			// Redirected load failed. Something (like Origin's IGO32.dll
			// hook in ntdll.dll LdrLoadDll) is interfering with our hook.
			// Fall back to using the full path after suppressing 3DMigoto's
			// redirect to make sure we don't get a reference to ourselves:

			LoadLibraryEx(L"SUPPRESS_3DMIGOTO_REDIRECT", NULL, 0);

			ret = GetSystemDirectoryW(libPath, ARRAYSIZE(libPath));
			if (ret != 0 && ret < ARRAYSIZE(libPath)) {
				wcscat_s(libPath, MAX_PATH, L"\\d3d11.dll");
				LogInfoW(L"Trying to load %ls\n", libPath);
				hD3D11 = LoadLibraryEx(libPath, NULL, 0);
			}
		}
	}
	if (hD3D11 == NULL)
	{
		LogInfo("*** LoadLibrary on original or chained d3d11.dll failed.\n");
		DoubleBeepExit();
	}

	_D3DKMTQueryAdapterInfo = (tD3DKMTQueryAdapterInfo)GetProcAddress(hD3D11, "D3DKMTQueryAdapterInfo");
	_OpenAdapter10 = (tOpenAdapter10)GetProcAddress(hD3D11, "OpenAdapter10");
	_OpenAdapter10_2 = (tOpenAdapter10_2)GetProcAddress(hD3D11, "OpenAdapter10_2");
	_D3D11CoreCreateDevice = (tD3D11CoreCreateDevice)GetProcAddress(hD3D11, "D3D11CoreCreateDevice");
	_D3D11CoreCreateLayeredDevice = (tD3D11CoreCreateLayeredDevice)GetProcAddress(hD3D11, "D3D11CoreCreateLayeredDevice");
	_D3D11CoreGetLayeredDeviceSize = (tD3D11CoreGetLayeredDeviceSize)GetProcAddress(hD3D11, "D3D11CoreGetLayeredDeviceSize");
	_D3D11CoreRegisterLayers = (tD3D11CoreRegisterLayers)GetProcAddress(hD3D11, "D3D11CoreRegisterLayers");
	if (!_D3D11CreateDevice)
		_D3D11CreateDevice = (PFN_D3D11_CREATE_DEVICE)GetProcAddress(hD3D11, "D3D11CreateDevice");
	if (!_D3D11CreateDeviceAndSwapChain)
		_D3D11CreateDeviceAndSwapChain = (PFN_D3D11_CREATE_DEVICE_AND_SWAP_CHAIN)GetProcAddress(hD3D11, "D3D11CreateDeviceAndSwapChain");
	_D3DKMTGetDeviceState = (tD3DKMTGetDeviceState)GetProcAddress(hD3D11, "D3DKMTGetDeviceState");
	_D3DKMTOpenAdapterFromHdc = (tD3DKMTOpenAdapterFromHdc)GetProcAddress(hD3D11, "D3DKMTOpenAdapterFromHdc");
	_D3DKMTOpenResource = (tD3DKMTOpenResource)GetProcAddress(hD3D11, "D3DKMTOpenResource");
	_D3DKMTQueryResourceInfo = (tD3DKMTQueryResourceInfo)GetProcAddress(hD3D11, "D3DKMTQueryResourceInfo");

#ifdef NTDDI_WIN10
	_D3D11On12CreateDevice = (PFN_D3D11ON12_CREATE_DEVICE)GetProcAddress(hD3D11, "D3D11On12CreateDevice");
#endif
}

int WINAPI D3DKMTQueryAdapterInfo(_D3DKMT_QUERYADAPTERINFO *info)
{
	InitD311();
	LogInfo("D3DKMTQueryAdapterInfo called.\n");

	return (*_D3DKMTQueryAdapterInfo)(info);
}

int WINAPI OpenAdapter10(struct D3D10DDIARG_OPENADAPTER *adapter)
{
	InitD311();
	LogInfo("OpenAdapter10 called.\n");

	return (*_OpenAdapter10)(adapter);
}

int WINAPI OpenAdapter10_2(struct D3D10DDIARG_OPENADAPTER *adapter)
{
	InitD311();
	LogInfo("OpenAdapter10_2 called.\n");

	return (*_OpenAdapter10_2)(adapter);
}

int WINAPI D3D11CoreCreateDevice(__int32 a, int b, int c, LPCSTR lpModuleName, int e, int f, int g, int h, int i, int j)
{
	InitD311();
	LogInfo("D3D11CoreCreateDevice called.\n");

	return (*_D3D11CoreCreateDevice)(a, b, c, lpModuleName, e, f, g, h, i, j);
}


HRESULT WINAPI D3D11CoreCreateLayeredDevice(const void *unknown0, DWORD unknown1, const void *unknown2, REFIID riid, void **ppvObj)
{
	InitD311();
	LogInfo("D3D11CoreCreateLayeredDevice called.\n");

	return (*_D3D11CoreCreateLayeredDevice)(unknown0, unknown1, unknown2, riid, ppvObj);
}

SIZE_T WINAPI D3D11CoreGetLayeredDeviceSize(const void *unknown0, DWORD unknown1)
{
	InitD311();
	LogInfo("D3D11CoreGetLayeredDeviceSize called.\n");

	return (*_D3D11CoreGetLayeredDeviceSize)(unknown0, unknown1);
}

HRESULT WINAPI D3D11CoreRegisterLayers(const void *unknown0, DWORD unknown1)
{
	InitD311();
	LogInfo("D3D11CoreRegisterLayers called.\n");
	//(*fnisSandBoxStereoEnabled)();
	HRESULT hr = (*_D3D11CoreRegisterLayers)(unknown0, unknown1);
	//(*fnisSandBoxStereoEnabled)();
	return hr;
}

int WINAPI D3DKMTGetDeviceState(int a)
{
	InitD311();
	LogInfo("D3DKMTGetDeviceState called.\n");

	return (*_D3DKMTGetDeviceState)(a);
}

int WINAPI D3DKMTOpenAdapterFromHdc(int a)
{
	InitD311();
	LogInfo("D3DKMTOpenAdapterFromHdc called.\n");

	return (*_D3DKMTOpenAdapterFromHdc)(a);
}

int WINAPI D3DKMTOpenResource(int a)
{
	InitD311();
	LogInfo("D3DKMTOpenResource called.\n");

	return (*_D3DKMTOpenResource)(a);
}

int WINAPI D3DKMTQueryResourceInfo(int a)
{
	InitD311();
	LogInfo("D3DKMTQueryResourceInfo called.\n");

	return (*_D3DKMTQueryResourceInfo)(a);
}


// -----------------------------------------------------------------------------------------------

// Only where _DEBUG_LAYER=1, typically debug builds.  Set the flags to
// enable GPU debugging.  This makes the GPU dramatically slower but can
// catch bogus setup or bad calls to the GPU environment.
// The prevent threading optimizations can help show if we have a multi-threading problem.

static UINT EnableDebugFlags(UINT flags)
{
    flags |= D3D11_CREATE_DEVICE_DEBUG;
    if (G->debugger_prevent_threading_optimizations)
        flags |= D3D11_CREATE_DEVICE_PREVENT_INTERNAL_THREADING_OPTIMIZATIONS;
    LogInfo("  D3D11CreateDevice _DEBUG_LAYER flags set: %#x\n", flags);

	return flags;
}


// Only where _DEBUG_LAYER=1.  This enables the debug layer for the GPU
// itself, which will show GPU errors, warnings, and leaks in the console output.
// This call shows that the layer is active, and the initial LiveObjectState.
// And enable debugger breaks for errors that we might be introducing.

void ShowDebugInfo(ID3D11Device *origDevice)
{
	ID3D11Debug *d3dDebug = nullptr;
	if (origDevice != nullptr)
	{
		if (SUCCEEDED(origDevice->QueryInterface(__uuidof(ID3D11Debug), (void**)&d3dDebug)))
		{
			ID3D11InfoQueue *d3dInfoQueue = nullptr;

			if (SUCCEEDED(d3dDebug->QueryInterface(__uuidof(ID3D11InfoQueue), (void**)&d3dInfoQueue)))
			{
				d3dInfoQueue->SetBreakOnSeverity(D3D11_MESSAGE_SEVERITY_CORRUPTION, true);
				if (G->debugger_break_on_d3d_error)
					d3dInfoQueue->SetBreakOnSeverity(D3D11_MESSAGE_SEVERITY_ERROR, true);
				d3dInfoQueue->Release();
			}
		}
		d3dDebug->ReportLiveDeviceObjects(D3D11_RLDO_SUMMARY | D3D11_RLDO_DETAIL);
		d3dDebug->Release();
	}
	//IDXGIInfoQueue *dxgiInfoQueue;
	//typedef HRESULT(WINAPI * LPDXGIGETDEBUGINTERFACE)(REFIID, void **);
	//HMODULE dxgidebug = LoadLibraryEx(L"dxgidebug.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
	//if (dxgidebug)
	//{
	//	
	//	auto dxgiGetDebugInterface = reinterpret_cast<LPDXGIGETDEBUGINTERFACE>(
	//		reinterpret_cast<void*>(GetProcAddress(dxgidebug, "DXGIGetDebugInterface")));
	////	if (SUCCEEDED(d3dDebug->QueryInterface(__uuidof(ID3D11InfoQueue), (void**)&d3dInfoQueue)))
	//	if (SUCCEEDED(dxgiGetDebugInterface(__uuidof(IDXGIInfoQueue), (void**)&dxgiInfoQueue)))
	//	{
	//		dxgiInfoQueue->SetBreakOnSeverity(DXGI_DEBUG_ALL, DXGI_INFO_QUEUE_MESSAGE_SEVERITY_ERROR, true);
	//		dxgiInfoQueue->SetBreakOnSeverity(DXGI_DEBUG_ALL, DXGI_INFO_QUEUE_MESSAGE_SEVERITY_CORRUPTION, true);
	//	}
	//	IDXGIDebug *dxgiDebug;
	//	if (SUCCEEDED(dxgiGetDebugInterface(__uuidof(IDXGIDebug), (void**)&dxgiDebug)))
	//	{
	//		dxgiDebug->ReportLiveObjects(D3D11_RLDO_DETAIL);
	//	}
	//}
}


// Any request for greater than 11.0 DX needs an E_INVALIDARG return, to match the
// documented behavior. We want to return an error for any higher level requests,
// at least for the time being, to avoid having to implement all the possible
// variants past 11.0, with nothing to show for it.  There's no performance or
// graphic advantage at present, and game devs need to support Win7, no evil-update
// until the market shrinks, or there is some compelling advance.
// Feature level D3D_FEATURE_LEVEL_11_1 requires Win8 (WDDM 1.2)
// https://msdn.microsoft.com/en-us/library/windows/desktop/ff476875(v=vs.85).aspx
//
// Also, when we are called with down-level requests, we need to not wrap the objects
// and not generate iniParams or StereoTextures, because a bunch of features are 
// missing there, and can cause problems.  FarCry4 hangs on Win10 because they
// call with pFeatureLevels=9.2.  As seen in the link, CreateTexture1D does not
// exist in 9.x, so it's not legal to call that with a 9.x Device.  We will 
// assume that they don't plan to use that device for the game, and will look
// only for a DX11 device. No point in supporting DX10 here, too few games to matter.
// https://msdn.microsoft.com/en-us/library/windows/desktop/ff476150(v=vs.85).aspx#ID3D11Device_CreateTexture1D
//
// So current approach is to just force an error for any request that is not 11.0.
// That seems pretty heavy handed, but testing this technique worked on 15 games,
// half x32, half x64.  And fixes a hang in FC4 on Win10, and makes Watch_Dogs work.
// We'd expect this to make games error out, but it's actually working very well
// during testing.  If this proves problematic later, it's probably worth keeping
// it as a .ini option to force this mode.
// (Can be an array. We are looking only at first element. Seems OK.)
//
// 7-21-16: Now adding the ability to disable this forcing function, because Marlow 
// Briggs and Narco Terror do not launch when we do this.  
// This will now make it a option in the d3dx.ini, default to force DX11, but can be
// disabled, or forced to always use DX11.
//
// pFeatureLevels can be modified here because we have changed the signature from const.
// If pFeatureLevels comes in null, that is OK, because the default behavior for
// CreateDevice is to create a DX11 Device.
// 
// Returns true if we need to error out with E_INVALIDARG, which is default in d3dx.ini.

static bool ForceDX11(D3D_FEATURE_LEVEL *featureLevels)
{
	if (!featureLevels)
	{
		LogInfo("->Feature level null, defaults to D3D_FEATURE_LEVEL_11_0.\n");
		return false;
	}

	if (G->enable_create_device == 1)
	{
		LogInfo("->Feature level allowed through unchanged: %#x\n", *featureLevels);
		return false;
	}
	if (G->enable_create_device == 2)
	{
		*featureLevels = D3D_FEATURE_LEVEL_11_0;

		LogInfo("->Feature level forced to 11.0: %#x\n", *featureLevels);
		return false;
	}

	// Error out if we aren't looking for D3D_FEATURE_LEVEL_11_0.
	if (*featureLevels != D3D_FEATURE_LEVEL_11_0)
	{
		LogInfo("->Feature level != 11.0: %#x, returning E_INVALIDARG\n", *featureLevels);
		return true;
	}

	return false;
}
static HackerDevice* wrap_d3d11_device_and_context(ID3D11Device **ppDevice, ID3D11DeviceContext **ppImmediateContext, UINT UAVSlotCount)
{
	// Optional parameters means these might be null.
	ID3D11Device *retDevice = ppDevice ? *ppDevice : nullptr;
	ID3D11DeviceContext *retContext = ppImmediateContext ? *ppImmediateContext : nullptr;

	// We now want to always upconvert to ID3D11Device1 and ID3D11DeviceContext1,
	// and will only use the downlevel objects if we get an error on QueryInterface.
	ID3D11Device1 *origDevice1 = nullptr;
	ID3D11DeviceContext1 *origContext1 = nullptr;
	HRESULT res;
	if (retDevice != nullptr)
	{
		res = retDevice->QueryInterface(IID_PPV_ARGS(&origDevice1));
		LogInfo("  QueryInterface(ID3D11Device1) returned result = %x, device1 handle = %p\n", res, origDevice1);
		if (SUCCEEDED(res))
			retDevice->Release();
		else
			origDevice1 = static_cast<ID3D11Device1*>(retDevice);
	}
	if (retContext != nullptr)
	{
		res = retContext->QueryInterface(IID_PPV_ARGS(&origContext1));
		LogInfo("  QueryInterface(ID3D11DeviceContext1) returned result = %x, context1 handle = %p\n", res, origContext1);
		if (SUCCEEDED(res))
			retContext->Release();
		else
			origContext1 = static_cast<ID3D11DeviceContext1*>(retContext);
	}
	// Create a wrapped version of the original device to return to the game.
	HackerDevice* deviceWrap = nullptr;
	// Create a wrapped version of the original context to return to the game.
	HackerContext* contextWrap = nullptr;
		if (origDevice1 != nullptr)
		{
			deviceWrap = new HackerDevice(origDevice1, origContext1, UAVSlotCount);

			if (G->enable_hooks & EnableHooks::DEVICE)
				deviceWrap->HookDevice();
			else
				*ppDevice = deviceWrap;
			LogInfo("  HackerDevice %p created to wrap %p\n", deviceWrap, origDevice1);

			// Add the HackerDevice to the DirectX device's private data,
			// which we can use as a last resort to allow us to always find
			// our HackerDevice even if we are handed an unwrapped IUnknown
			// that violates the COM identity rule, as happens with ReShade
			// in certain games (e.g. Resident Evil 2 remake). Not using
			// SetPrivateDataInterface for now because I suspect that will
			// screw up refcounting (though it might be worthwhile using it
			// to ensure we always get notification of device release):
			origDevice1->SetPrivateData(IID_HackerDevice, sizeof(HackerDevice*), &deviceWrap);
		}

		if (origContext1 != nullptr)
		{
			contextWrap = HackerContextFactory(origDevice1, origContext1, UAVSlotCount);

			if (G->enable_hooks & EnableHooks::IMMEDIATE_CONTEXT)
				contextWrap->HookContext();
			else
				*ppImmediateContext = contextWrap;
			LogInfo("  HackerContext %p created to wrap %p\n", contextWrap, origContext1);
		}

		// Let each of the new Hacker objects know about the other, needed for unusual
		// calls in the Hacker objects where we want to return the Hacker versions.
		if (deviceWrap != nullptr)
			deviceWrap->SetHackerContext(contextWrap);
		if (contextWrap != nullptr)
			contextWrap->SetHackerDevice(deviceWrap);

		//deviceWrap->AddRef();
		//ULONG test = deviceWrap->Release();
		// With all the interacting objects set up, we can now safely finish the HackerDevice init.
		if (deviceWrap != nullptr)
			deviceWrap->Create3DMigotoResources();

		//deviceWrap->AddRef();
		//test = deviceWrap->Release();

		if (contextWrap != nullptr) {
			contextWrap->Bind3DMigotoResources();
			if (!G->constants_run)
				contextWrap->InitIniParams();
		}
	
	LogInfo("-> device handle = %p, device wrapper = %p, context handle = %p, context wrapper = %p\n",
		origDevice1, deviceWrap, origContext1, contextWrap);

	return deviceWrap;
}
static HackerDeviceDirectMode* wrap_d3d11_device_and_context_dm(ID3D11Device** ppDevice, ID3D11DeviceContext** ppImmediateContext, UINT UAVSlotCount)
{
	// Optional parameters means these might be null.
	ID3D11Device* retDevice = ppDevice ? *ppDevice : nullptr;
	ID3D11DeviceContext* retContext = ppImmediateContext ? *ppImmediateContext : nullptr;

	// We now want to always upconvert to ID3D11Device1 and ID3D11DeviceContext1,
	// and will only use the downlevel objects if we get an error on QueryInterface.
	ID3D11Device1* origDevice1 = nullptr;
	ID3D11DeviceContext1* origContext1 = nullptr;
	HRESULT res;
	if (retDevice != nullptr)
	{
		res = retDevice->QueryInterface(IID_PPV_ARGS(&origDevice1));
		LogInfo("  QueryInterface(ID3D11Device1) returned result = %x, device1 handle = %p\n", res, origDevice1);
		if (SUCCEEDED(res))
			retDevice->Release();
		else
			origDevice1 = static_cast<ID3D11Device1*>(retDevice);
	}
	if (retDevice && !retContext)
	{
		retDevice->GetImmediateContext(&retContext);
		retContext->Release();
	}
	if (retContext != nullptr)
	{
		res = retContext->QueryInterface(IID_PPV_ARGS(&origContext1));
		LogInfo("  QueryInterface(ID3D11DeviceContext1) returned result = %x, context1 handle = %p\n", res, origContext1);
		if (SUCCEEDED(res))
			retContext->Release();
		else
			origContext1 = static_cast<ID3D11DeviceContext1*>(retContext);
	}
	// Create a wrapped version of the original device to return to the game.
	HackerDeviceDirectMode* deviceWrap = nullptr;
	// Create a wrapped version of the original context to return to the game.
	HackerContextDirectMode* contextWrap = nullptr;

		bool fakeDirectMode = FakeDirectMode();
		if (origDevice1 != nullptr)
		{
			if (fakeDirectMode)
				deviceWrap = new HackerDeviceDirectMode3DV(origDevice1, origContext1, UAVSlotCount);
			else
				deviceWrap = new HackerDeviceDirectMode(origDevice1, origContext1, UAVSlotCount);
			if (G->enable_hooks & EnableHooks::DEVICE)
				deviceWrap->HookDevice();
			else
				*ppDevice = deviceWrap;
			LogInfo("  HackerDeviceDirectMode %p created to wrap %p\n", deviceWrap, origDevice1);

			// Add the HackerDevice to the DirectX device's private data,
			// which we can use as a last resort to allow us to always find
			// our HackerDevice even if we are handed an unwrapped IUnknown
			// that violates the COM identity rule, as happens with ReShade
			// in certain games (e.g. Resident Evil 2 remake). Not using
			// SetPrivateDataInterface for now because I suspect that will
			// screw up refcounting (though it might be worthwhile using it
			// to ensure we always get notification of device release):
			origDevice1->SetPrivateData(IID_HackerDevice, sizeof(HackerDeviceDirectMode*), &deviceWrap);
		}
		if (origContext1 != nullptr)
		{
			contextWrap = HackerContextFactoryDM(origDevice1, origContext1, UAVSlotCount);
			if (G->enable_hooks & EnableHooks::IMMEDIATE_CONTEXT)
				contextWrap->HookContext();
			else if (ppImmediateContext)
				*ppImmediateContext = contextWrap;
			LogInfo("  HackerContextDM %p created to wrap %p\n", contextWrap, origContext1);
		}

		// Let each of the new Hacker objects know about the other, needed for unusual
		// calls in the Hacker objects where we want to return the Hacker versions.
		if (deviceWrap != nullptr)
			deviceWrap->SetHackerContext(contextWrap);
		if (fakeDirectMode)
		{
			if (contextWrap != nullptr)
				reinterpret_cast<HackerContextDirectMode3DV*>(contextWrap)->SetHackerDevice(reinterpret_cast<HackerDeviceDirectMode3DV*>(deviceWrap));
		}
		else {
			if (contextWrap != nullptr)
				contextWrap->SetHackerDevice(deviceWrap);
		}
		

		// With all the interacting objects set up, we can now safely finish the HackerDevice init.
		if (deviceWrap != nullptr)
			deviceWrap->Create3DMigotoResources();

		if (contextWrap != nullptr) {
			contextWrap->Bind3DMigotoResources();
			if (!G->constants_run)
				contextWrap->InitIniParamsDM();
		}
	LogInfo("-> device handle = %p, device wrapper = %p, context handle = %p, context wrapper = %p\n",
		origDevice1, deviceWrap, origContext1, contextWrap);

	return deviceWrap;
}
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//
// For creating the device, we need to call the original D3D11CreateDevice in order to initialize
// Direct3D, and collect the original Device and original Context.  Both of those will be handed
// off to the wrapped HackerDevice and HackerContext objects, so they can call out to the originals
// as needed.  Both Hacker objects need access to both Context and Device, so since both are 
// created here, it's easy enough to provide them upon instantiation.
//
// Now intended to be fully null safe- as games seem to have a lot of variance.
//
// 1-8-18: Switching tacks to always return ID3D11Device1 objects, which are the 
// platform_update required type.  Since it's a superset, we can in general just
// the reference as a normal ID3D11Device.
// In the no platform_update case, the mOrigDevice1 will actually be an ID3D11Device.
//
// This is the actual routine that is wrapping the d3d11.dll function. Because
// it's a wrapper, and not a hook, we can have scenarios where another tool
// will hook this function. In the past we attempted to call this from
// CreateDeviceAndSwapChain to simplify our init paths, however doing so
// interacted badly with SpecialK, which has a similar init path simplification
// where they implement CreateDevice by calling CreateDeviceAndSwapChain,
// creating an infinite recursive loop between the two. Previously we resolved
// that via the use of internal-only "unhookable" routines, however our
// CreateDeviceAndSwapChain change had also inconsistently broken the Steam
// overlay so we have now reverted all of that and once again implement
// CreateDeviceAndSwapChain and CreateDevice separately, with utility routines
// to reduce duplicated code between the two.
//
// The takeaway lessons are:
// 1. Don't reimplement DirectX routines in terms of others as we may break
//    assumptions other tools rely on.
// 2. Each routine called from the game should call through to the same routine
//    in DirectX.
// 3. Simplify similar routines via utility functions or templates, not by
//    calling one from the other, if the routines may have been hooked by an
//    external tool (DLL exports or public COM methods).

HRESULT WINAPI D3D11CreateDevice(
	_In_opt_        IDXGIAdapter        *pAdapter,
	D3D_DRIVER_TYPE     DriverType,
	HMODULE             Software,
	UINT                Flags,
	_In_reads_opt_(FeatureLevels) const D3D_FEATURE_LEVEL   *pFeatureLevels,
	UINT                FeatureLevels,
	UINT                SDKVersion,
	_Out_opt_       ID3D11Device        **ppDevice,
	_Out_opt_       D3D_FEATURE_LEVEL   *pFeatureLevel,
	_Out_opt_       ID3D11DeviceContext **ppImmediateContext)
{
	if (get_tls()->hooking_quirk_protection) {
		LogInfo("Hooking Quirk: Unexpected call back into D3D11CreateDevice, passing through\n");
		// Known case: Present() may call D3D11CreateDevice in Optimus laptops,
		//             triggering this if we have hooked that call, as we do
		//             when we have been injected from outside the game
		//             directory. Cause of crash in DOA6:
		//             https://github.com/bo3b/3Dmigoto/issues/106
		return _D3D11CreateDevice(pAdapter, DriverType, Software,
				Flags, pFeatureLevels, FeatureLevels,
				SDKVersion, ppDevice, pFeatureLevel,
				ppImmediateContext);
	}

	InitD311();

	LogInfo("\n\n *** D3D11CreateDevice called with\n");
	LogInfo("    pAdapter = %p\n", pAdapter);
	LogInfo("    Flags = %#x\n", Flags);
	LogInfo("    pFeatureLevels = %#x\n", pFeatureLevels ? *pFeatureLevels : 0);
	LogInfo("    FeatureLevels = %d\n", FeatureLevels);
	LogInfo("    ppDevice = %p\n", ppDevice);
	LogInfo("    pFeatureLevel = %#x\n", pFeatureLevel ? *pFeatureLevel : 0);
	LogInfo("    ppImmediateContext = %p\n", ppImmediateContext);

	if (!G->bIntendedTargetExe) {
		LogInfo("   Not intended target exe, passing through to real DX\n");
		return _D3D11CreateDevice(pAdapter, DriverType, Software,
			Flags, pFeatureLevels, FeatureLevels,
			SDKVersion, ppDevice, pFeatureLevel,
			ppImmediateContext);
	}

	if (ForceDX11(const_cast<D3D_FEATURE_LEVEL*>(pFeatureLevels)))
		return E_INVALIDARG;

#if _DEBUG_LAYER
	Flags = EnableDebugFlags(Flags);
#endif
	//const D3D_FEATURE_LEVEL *p_feature_levels = pFeatureLevels;
	//D3D_FEATURE_LEVEL feature_level;
	//UINT feature_levels = FeatureLevels;
	/*if (G->gForceStereo == 2 && G->gDirectMode == 0)
	{
		if (!pFeatureLevels)
		{
			feature_level = D3D_FEATURE_LEVEL_11_1;
			p_feature_levels = &feature_level;
			feature_levels = 1;
			LogInfo("    overwritten pFeatureLevels = %#x\n", p_feature_levels);
		}
		else
		{
			D3D_FEATURE_LEVEL top_level = pFeatureLevels[0];
			if (top_level != D3D_FEATURE_LEVEL_11_1 || top_level != D3D_FEATURE_LEVEL_12_0 || top_level != D3D_FEATURE_LEVEL_12_1) {
				feature_level = D3D_FEATURE_LEVEL_11_1;
				p_feature_levels = &feature_level;
				feature_levels = 1;
				LogInfo("    overwritten pFeatureLevels = %#x\n", p_feature_levels);
			}
		}
	}*/

	OutputTarget(nullptr, pAdapter);
	
	get_tls()->hooking_quirk_protection = true;
	HRESULT ret = (*_D3D11CreateDevice)(adapterOverride ? adapterOverride : pAdapter, DriverType, Software, Flags, pFeatureLevels,
		FeatureLevels, SDKVersion, ppDevice, pFeatureLevel, ppImmediateContext);
	get_tls()->hooking_quirk_protection = false;

	if (FAILED(ret))
	{
		LogInfo("->failed with HRESULT=%x\n", ret);
		return ret;
	}

	// Optional parameters means these might be null.
	ID3D11Device *retDevice = ppDevice ? *ppDevice : nullptr;
	ID3D11DeviceContext *retContext = ppImmediateContext ? *ppImmediateContext : nullptr;

	LogInfo("  D3D11CreateDevice returned device handle = %p, context handle = %p\n",
		retDevice, retContext);

	//retDevice->AddRef();
	//ULONG test = retDevice->Release();

	analyse_iunknown(retDevice);
	analyse_iunknown(retContext);

	//retDevice->AddRef();
//	test = retDevice->Release();

#if _DEBUG_LAYER
	ShowDebugInfo(retDevice);
#endif
	//retDevice->AddRef();
//	test = retDevice->Release();
	if (G->gForceStereo == 2 && (G->direct_mode_wrap_devices_with_video_support || !(Flags & D3D11_CREATE_DEVICE_VIDEO_SUPPORT)) && ppDevice && *ppDevice && (*ppDevice)->GetFeatureLevel() >= D3D_FEATURE_LEVEL_11_0)// && (*ppDevice)->GetFeatureLevel() < 0xc000)
		wrap_d3d11_device_and_context_dm(ppDevice, ppImmediateContext, ppDevice && *ppDevice && (*ppDevice)->GetFeatureLevel() >= D3D_FEATURE_LEVEL_11_1 ? D3D11_1_UAV_SLOT_COUNT : D3D11_PS_CS_UAV_REGISTER_COUNT);
	else
		wrap_d3d11_device_and_context(ppDevice, ppImmediateContext, ppDevice && *ppDevice && (*ppDevice)->GetFeatureLevel() >= D3D_FEATURE_LEVEL_11_1 ? D3D11_1_UAV_SLOT_COUNT : D3D11_PS_CS_UAV_REGISTER_COUNT);

	//(*ppDevice)->AddRef();
	//test = (*ppDevice)->Release();

	LogInfo("->D3D11CreateDevice result = %x\n", ret);

	return ret;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// Additional strategy here, after learning from games.  Several games like DragonAge
// and Watch Dogs pass nullptr for some of these parameters, including the returned
// ppSwapChain.  Why you would call CreateDeviceAndSwapChain, then pass null is anyone's
// guess.  Because of that sort of silliness, these routines are now trying to be fully
// null safe, and never access anything without checking first.
//
// See notes in CreateDevice.
//
// 2019-06-07:
// This procedure has now gone through several incarnations and obsolete
// comments have now been removed. The current code is actually more similar to
// much older versions of the code than other interim versions, except using
// utility routines to reduce duplicated code between this and CreateDevice /
// CreateSwapChain. It is important to understand why some of the interim
// versions are no longer in use so we don't repeat the same mistakes:
//
// At one point we had D3D11CreateDeviceAndSwapChain reimplemented by calling
// the above D3D11CreateDevice and IDXGIFactory::CreateSwapChain with the goal
// of reducing our init path complexity. This caused issues with SpecialK and
// the Steam overlay because it broke assumptions that they had made on how
// DirectX init works. In the case of SpecialK it reimplemented
// D3D11CreateDevice by calling D3D11CreateDeviceAndSwapChain, which created an
// infinite recursion loop between the two. In the case of Steam this
// reimplemetation was able to bypass their hook on CreateSwapChain (depending
// on hooking order) by calling the Deviare trampoline to go through to the
// original function rather than calling the hooked CreateSwapChain.
//
// At some point we had an incarnation of this routine that depended on DirectX
// internally calling CreateSwapChain and triggering our hook on that routine.
// This caused all sorts of trouble since it handed our hook a DirectX device
// while we expected a HackerDevice. It's worth noting that this code path now
// technically exists once again, but we have since introduced detection for
// this particular quirk and our CreateSwapChain hook will notice this and pass
// the call straight through to DirectX without the rest of the processing that
// call would usually do, and we instead wrap the swap chain from here.

HRESULT WINAPI D3D11CreateDeviceAndSwapChain(
	_In_opt_			IDXGIAdapter         *pAdapter,
						D3D_DRIVER_TYPE      DriverType,
						HMODULE              Software,
						UINT                 Flags,
	_In_opt_ const		D3D_FEATURE_LEVEL    *pFeatureLevels,
						UINT                 FeatureLevels,
						UINT                 SDKVersion,
	_In_opt_			DXGI_SWAP_CHAIN_DESC *pSwapChainDesc,
	_Out_opt_			IDXGISwapChain		 **ppSwapChain,
	_Out_opt_			ID3D11Device         **ppDevice,
	_Out_opt_			D3D_FEATURE_LEVEL    *pFeatureLevel,
	_Out_opt_			ID3D11DeviceContext  **ppImmediateContext)
{
    HRESULT hr;
	DXGI_SWAP_CHAIN_DESC origSwapChainDesc;
    IDirect3DDevice9Ex*  dx9_device = nullptr;

	if (get_tls()->hooking_quirk_protection) {
		LogInfo("Hooking Quirk: Unexpected call back into D3D11CreateDeviceAndSwapChain, passing through\n");
		// Known case: DirectX implements D3D11CreateDevice by calling
		//             D3D11CreateDeviceAndSwapChain, triggering this
		//             if we call the former and have hooked the later.
		return _D3D11CreateDeviceAndSwapChain(pAdapter, DriverType,
				Software, Flags, pFeatureLevels, FeatureLevels,
				SDKVersion, pSwapChainDesc, ppSwapChain,
				ppDevice, pFeatureLevel, ppImmediateContext);
	}

	InitD311();

	LogInfo("\n\n *** D3D11CreateDeviceAndSwapChain called with\n");
	LogInfo("    pAdapter = %p\n", pAdapter);
	LogInfo("    Flags = %#x\n", Flags);
	LogInfo("    pFeatureLevels = %#x\n", pFeatureLevels ?  *pFeatureLevels : 0);
	LogInfo("    FeatureLevels = %d\n", FeatureLevels);
	LogInfo("    pSwapChainDesc = %p\n", pSwapChainDesc);
	LogInfo("    ppSwapChain = %p\n", ppSwapChain);
	LogInfo("    ppDevice = %p\n", ppDevice);
	LogInfo("    pFeatureLevel = %#x\n", pFeatureLevel ? *pFeatureLevel: 0);
	LogInfo("    ppImmediateContext = %p\n", ppImmediateContext);

	if (!G->bIntendedTargetExe) {
		LogInfo("   Not intended target exe, passing through to real DX\n");
		return _D3D11CreateDeviceAndSwapChain(pAdapter, DriverType,
			Software, Flags, pFeatureLevels, FeatureLevels,
			SDKVersion, pSwapChainDesc, ppSwapChain,
			ppDevice, pFeatureLevel, ppImmediateContext);
	}

	if (ForceDX11(const_cast<D3D_FEATURE_LEVEL*>(pFeatureLevels)))
		return E_INVALIDARG;

#if _DEBUG_LAYER
	Flags = EnableDebugFlags(Flags);
#endif

	if (pSwapChainDesc && pSwapChainDesc->OutputWindow)
		OutputTarget(pSwapChainDesc->OutputWindow, pAdapter);
	else
		OutputTarget(nullptr, pAdapter);

	bool dm = (G->gForceStereo == 2 && (G->direct_mode_wrap_devices_with_video_support || !(Flags & D3D11_CREATE_DEVICE_VIDEO_SUPPORT)) && (!pFeatureLevels || (FeatureLevels > 0 && pFeatureLevels[0] >= D3D_FEATURE_LEVEL_11_0)));//&& pFeatureLevels[0] < 0xc000)));
	bool upscaling = G->SCREEN_UPSCALING > 0;
	override_swap_chain(pSwapChainDesc, &origSwapChainDesc, nullptr, &dm, &upscaling);

    if (G->gDirectMode == DirectMode::Nvidia_DX9)
    {
		HWND child_hwnd = HackerSwapChainD3D9::CreateChildWindow();
		if (child_hwnd == nullptr)
        {
            LogInfo("->Failed HackerSwapChainD3D9::CreateChildWindow\n\n");
            return E_FAIL;
        }

        // Using that new child_hwnd, we can now create the DX11 swapchain to be returned.
        pSwapChainDesc->OutputWindow = child_hwnd;
        pSwapChainDesc->Windowed     = true;  // DX11 swap chain is never full screen.
    }

	get_tls()->hooking_quirk_protection = true;
    {
        hr = (*_D3D11CreateDeviceAndSwapChain)(adapterOverride ? adapterOverride : pAdapter, DriverType, Software, Flags, pFeatureLevels,
              FeatureLevels, SDKVersion, pSwapChainDesc, ppSwapChain, ppDevice, pFeatureLevel, ppImmediateContext);
    }
	get_tls()->hooking_quirk_protection = false;
	if (FAILED(hr))
	{
		LogInfo("->failed with HRESULT=%x\n", hr);
		*pSwapChainDesc = origSwapChainDesc;
		return hr;
	}

	// Optional parameters means these might be null.
	ID3D11Device *retDevice = ppDevice ? *ppDevice : nullptr;
	ID3D11DeviceContext *retContext = ppImmediateContext ? *ppImmediateContext : nullptr;
	IDXGISwapChain *retSwapChain = ppSwapChain ? *ppSwapChain : nullptr;

	LogInfo("  D3D11CreateDeviceAndSwapChain returned device handle = %p, context handle = %p, swap chain = %p\n", retDevice, retContext, retSwapChain);

	analyse_iunknown(retDevice);
	analyse_iunknown(retContext);
	analyse_iunknown(retSwapChain);

#if _DEBUG_LAYER
	ShowDebugInfo(retDevice);
#endif

    HackerDeviceDirectMode* device_wrap_dm = nullptr;
    HackerDevice*           device_wrap    = nullptr;
    HackerSwapChain*        swapchain_wrap = nullptr;

	if (ppSwapChain)
	{
		dm = dm && pSwapChainDesc && ppDevice && *ppDevice;
		if (dm)
		{
			D3D11_TEXTURE2D_DESC desc;
			desc.Format = MakeNonSRGB(origSwapChainDesc.BufferDesc.Format);
			desc.Width = G->GAME_CLIENTRECT_WIDTH;
			desc.Height = G->GAME_CLIENTRECT_HEIGHT;
			desc.MipLevels = 1;
			desc.ArraySize = 2;
			desc.BindFlags = D3D11_BIND_FLAG::D3D11_BIND_RENDER_TARGET | D3D11_BIND_FLAG::D3D11_BIND_SHADER_RESOURCE;
			desc.CPUAccessFlags = 0;
			desc.MiscFlags = 0;
			desc.SampleDesc.Count = 1;
			desc.SampleDesc.Quality = 0;
			desc.Usage = D3D11_USAGE_DEFAULT;

			dm = ((*ppDevice)->CreateTexture2D(&desc, nullptr, nullptr) == S_FALSE);
		}
	}
	
    if (dm)
        device_wrap_dm = wrap_d3d11_device_and_context_dm(ppDevice, ppImmediateContext, ppDevice && *ppDevice && (*ppDevice)->GetFeatureLevel() >= D3D_FEATURE_LEVEL_11_1 ? D3D11_1_UAV_SLOT_COUNT : D3D11_PS_CS_UAV_REGISTER_COUNT);
    else
        device_wrap = wrap_d3d11_device_and_context(ppDevice, ppImmediateContext, ppDevice && *ppDevice && (*ppDevice)->GetFeatureLevel() >= D3D_FEATURE_LEVEL_11_1 ? D3D11_1_UAV_SLOT_COUNT : D3D11_PS_CS_UAV_REGISTER_COUNT);

	if (ppSwapChain)
	{
		if (dm && retSwapChain)
		{
			if (G->gDirectMode == Nvidia_DX9)
			{
				swapchain_wrap = new HackerSwapChainD3D9(device_wrap_dm, device_wrap_dm->GetHackerContext(), pSwapChainDesc, retSwapChain, upscaling);
				if (swapchain_wrap == nullptr)
				{
					LogInfo(" D3D11CreateDeviceAndSwapChain new HackerSwapChainD3D9 wrap failed\n");
					return E_FAIL;
				}
			}
			else if (G->gDirectMode == DirectMode::Katanga_VR)
			{
				swapchain_wrap = new HackerSwapChainKatanga(device_wrap_dm, device_wrap_dm->GetHackerContext(), pSwapChainDesc, retSwapChain, upscaling);
				if (swapchain_wrap == nullptr)
				{
					LogInfo(" D3D11CreateDeviceAndSwapChain wrap for HackerSwapChainKatanga failed\n");
					return E_FAIL;
				}
			}
			else
			{
				swapchain_wrap = wrap_swap_chain(device_wrap_dm, &origSwapChainDesc, pSwapChainDesc, retSwapChain, upscaling);
				if (swapchain_wrap == nullptr)
				{
					LogInfo(" D3D11CreateDeviceAndSwapChain wrap for HackerSwapChainDirectMode failed\n");
					return E_FAIL;
				}
			}
		}
		else  // non-DM, normal 3Dmigoto
		{
			swapchain_wrap = wrap_swap_chain(device_wrap, &origSwapChainDesc, pSwapChainDesc, retSwapChain, upscaling);
			if (swapchain_wrap == nullptr)
			{
				LogInfo(" D3D11CreateDeviceAndSwapChain wrap_swap_chain for HackerSwapChain failed\n");
				return E_FAIL;
			}
		}

		if (pSwapChainDesc != nullptr)
			*pSwapChainDesc = origSwapChainDesc;

		// Successfully created a HackerSwapChain wrap.  Return this to the game.
		if (retSwapChain != nullptr)
		{
			*ppSwapChain = swapchain_wrap;
			LogInfo("   %s@%p wrapper of ppSwapChain = %p)\n", type_name(swapchain_wrap), swapchain_wrap, retSwapChain);
		}
	}

    LogInfo("->D3D11CreateDeviceAndSwapChain result = %x\n\n", hr);

    return hr;
}

// -----------------------------------------------------------------------------------------------
// We used to call nvapi_QueryInterface directly, however that puts nvapi.dll /
// nvapi64.dll in our dependencies list and the Windows dynamic linker will
// refuse to load us if that doesn't exist, which is a problem on AMD or Intel
// hardware and a problem for some of our users who are interested in 3DMigoto
// for reasons beyond 3D Vision modding. The way nvapi is supposed to work is
// that we call functions in the nvapi *static* library and it will try to load
// the dynamic library, and gracefully fail if it could not, but directly
// calling nvapi_QueryInterface thwarts that because that call does not come
// from the static library - it is how the static library calls into the
// dynamic library.
//
// Instead we now load nvapi.dll at runtime in the same way that the static
// library does, failing gracefully if we could not.

static HMODULE nvDLL;
static bool nvapi_failed = false;
typedef NvAPI_Status *(__cdecl *nvapi_QueryInterfaceType)(unsigned int offset);
static nvapi_QueryInterfaceType nvapi_QueryInterfacePtr;

void NvAPIOverride()
{
	static bool warned = false;

	if (nvapi_failed)
		return;

	if (!nvDLL) {
		// Use GetModuleHandleEx instead of GetModuleHandle to bump the
		// refcount on our nvapi wrapper since we are storing a
		// function pointer from the library. This is important, since
		// if we aren't running on an nvidia system the nvapi static
		// library will unload the dynamic library, which would lead to
		// a crash when we later try to call the NvAPI_QueryInterface
		// function pointer.
		GetModuleHandleEx(0, L"nvapi64.dll", &nvDLL);
		if (!nvDLL) {
			GetModuleHandleEx(0, L"nvapi.dll", &nvDLL);
		}
		if (!nvDLL) {
			LogInfo("Can't get nvapi handle\n");
			nvapi_failed = true;
			return;
		}
	}
	if (!nvapi_QueryInterfacePtr) {
		nvapi_QueryInterfacePtr = (nvapi_QueryInterfaceType)GetProcAddress(nvDLL, "nvapi_QueryInterface");
		LogDebug("nvapi_QueryInterfacePtr @ 0x%p\n", nvapi_QueryInterfacePtr);
		if (!nvapi_QueryInterfacePtr) {
			LogInfo("Unable to call NvAPI_QueryInterface\n");
			nvapi_failed = true;
			return;
		}
	}

	// One shot, override custom settings.
	intptr_t ret = (intptr_t)nvapi_QueryInterfacePtr(0xb03bb03b);
	if (!warned && (ret & 0xffffffff) != 0xeecc34ab) {
		LogInfo("  overriding NVAPI wrapper failed.\n");
		warned = true;
	}
}
typedef NvAPI_Status* (__cdecl* GetFakeDirectMode)(bool *fakeDirectMode);
static GetFakeDirectMode _GetFakeDirectMode = nullptr;
bool FakeDirectMode()
{
	static bool warned = false;
	bool fakeDirectMode = false;
	if (!_GetFakeDirectMode) {
		if (nvapi_failed)
			return false;

		if (!nvDLL) {
			// Use GetModuleHandleEx instead of GetModuleHandle to bump the
			// refcount on our nvapi wrapper since we are storing a
			// function pointer from the library. This is important, since
			// if we aren't running on an nvidia system the nvapi static
			// library will unload the dynamic library, which would lead to
			// a crash when we later try to call the NvAPI_QueryInterface
			// function pointer.
			GetModuleHandleEx(0, L"nvapi64.dll", &nvDLL);
			if (!nvDLL) {
				GetModuleHandleEx(0, L"nvapi.dll", &nvDLL);
			}
			if (!nvDLL) {
				LogInfo("Can't get nvapi handle\n");
				nvapi_failed = true;
				return false;
			}
		}
		if (!nvapi_QueryInterfacePtr) {
			nvapi_QueryInterfacePtr = (nvapi_QueryInterfaceType)GetProcAddress(nvDLL, "nvapi_QueryInterface");
			LogDebug("nvapi_QueryInterfacePtr @ 0x%p\n", nvapi_QueryInterfacePtr);
			if (!nvapi_QueryInterfacePtr) {
				LogInfo("Unable to call NvAPI_QueryInterface\n");
				nvapi_failed = true;
				return false;
			}
		}

		_GetFakeDirectMode = (GetFakeDirectMode)nvapi_QueryInterfacePtr(0x3d113d11a);
		if (!warned && !_GetFakeDirectMode) {
			LogInfo("  unable to retrieve GetFakeDirectMode from NVAPI wrapper.\n");
			warned = true;
			return false;
		}
	}
	if (_GetFakeDirectMode)
	{
		_GetFakeDirectMode(&fakeDirectMode);
		return fakeDirectMode;
	} 
	return false;
}
bool imgui_init = false;
void ImguiInit(ID3D11Device1* pOrigDevice, ID3D11DeviceContext1* pOrigContext)
{
	if (!imgui_init)
	{
		ImGui::CreateContext();
		ImGui_ImplWin32_Init(G->hWnd);
		ImGui_ImplDX11_Init(pOrigDevice, pOrigContext);
		ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
		imgui_init = true;
		ImGui::GetIO().IniFilename = NULL;

		if (G->imgui_config.size() > 0)
			ImGui::LoadIniSettingsFromMemory(G->imgui_config.data(), G->imgui_config.size());

	}
}
void ImguiDeinit()
{
	if (imgui_init)
	{
		ImGui::PopStyleColor();
		ImGui_ImplDX11_Shutdown();
		ImGui_ImplWin32_Shutdown();
		ImGui::DestroyContext();
		imgui_init = false;
		wndProcOverlay = nullptr;
	}
}
typedef NvAPI_Status* (__cdecl* SetActiveEyePtr)(int* activeEyePtr);
static SetActiveEyePtr _SetActiveEyePtr = nullptr;
void ActiveEyePtr(int *activeEyePtr)
{
	static bool warned = false;
	if (!_SetActiveEyePtr) {
		if (nvapi_failed)
			return;

		if (!nvDLL) {
			// Use GetModuleHandleEx instead of GetModuleHandle to bump the
			// refcount on our nvapi wrapper since we are storing a
			// function pointer from the library. This is important, since
			// if we aren't running on an nvidia system the nvapi static
			// library will unload the dynamic library, which would lead to
			// a crash when we later try to call the NvAPI_QueryInterface
			// function pointer.
			GetModuleHandleEx(0, L"nvapi64.dll", &nvDLL);
			if (!nvDLL) {
				GetModuleHandleEx(0, L"nvapi.dll", &nvDLL);
			}
			if (!nvDLL) {
				LogInfo("Can't get nvapi handle\n");
				nvapi_failed = true;
				return;
			}
		}
		if (!nvapi_QueryInterfacePtr) {
			nvapi_QueryInterfacePtr = (nvapi_QueryInterfaceType)GetProcAddress(nvDLL, "nvapi_QueryInterface");
			LogDebug("nvapi_QueryInterfacePtr @ 0x%p\n", nvapi_QueryInterfacePtr);
			if (!nvapi_QueryInterfacePtr) {
				LogInfo("Unable to call NvAPI_QueryInterface\n");
				nvapi_failed = true;
				return;
			}
		}

		_SetActiveEyePtr = (SetActiveEyePtr)nvapi_QueryInterfacePtr(0x3d113d11b);
		if (!warned && !_SetActiveEyePtr) {
			LogInfo("  unable to retrieve SetActiveEyePtr from NVAPI wrapper.\n");
			warned = true;
			return;
		}
	}
	if (_SetActiveEyePtr)
		_SetActiveEyePtr(activeEyePtr);
}

// -----------------------------------------------------------------------------------------------
// This is our hook for LoadLibraryExW, handling the loading of our original_* libraries.
//
// The hooks are actually installed during load time in DLLMainHook, but called here
// whenever the game or system calls LoadLibraryExW.  These are here because at this
// point in the runtime, it is OK to do normal calls like LoadLibrary, and logging
// is available.  This is normal runtime.


static HMODULE ReplaceOnMatch(LPCWSTR lpLibFileName, HANDLE hFile, DWORD dwFlags,
	LPCWSTR our_name, LPCWSTR library)
{
	WCHAR fullPath[MAX_PATH];
	UINT ret;

	// We can use System32 for all cases, because it will be properly rerouted
	// to SysWow64 by LoadLibraryEx itself.

	ret = GetSystemDirectoryW(fullPath, ARRAYSIZE(fullPath));
	if (ret == 0 || ret >= ARRAYSIZE(fullPath))
		return NULL;
	wcscat_s(fullPath, MAX_PATH, L"\\");
	wcscat_s(fullPath, MAX_PATH, library);

	// Bypass the known expected call from our wrapped d3d11 & nvapi, where it needs
	// to call to the system to get APIs. This is a bit of a hack, but if the string
	// comes in as original_d3d11/nvapi/nvapi64, that's from us, and needs to switch
	// to the real one. The test string should have no path attached.

	if (_wcsicmp(lpLibFileName, our_name) == 0)
	{
		LogInfoW(L"Hooked_LoadLibraryExW switching to original dll: %s to %s.\n",
			lpLibFileName, fullPath);

		return fnOrigLoadLibraryExW(fullPath, hFile, dwFlags);
	}

	// For this case, we want to see if it's the game loading d3d11 or nvapi directly
	// from the system directory, and redirect it to the game folder if so, by stripping
	// the system path. This is to be case insensitive as we don't know if NVidia will
	// change that and otherwise break it it with a driver upgrade.

	if (_wcsicmp(lpLibFileName, fullPath) == 0)
	{
		// If we are loaded via injection we should load from directory
		// where the 3DMigoto DLL resides rather than the game directory.
		// However, if the request is for nvapi and that file is missing
		// attempting the LoadLibrary by the abolute path will fail. So,
		// try by the absolute path first, then fall back to just the
		// library name.
		if (G->BASE_PATH_OVERRIDE[0] != 0)
		{
			wcscpy_s(fullPath, G->BASE_PATH_OVERRIDE);
			wcscat(fullPath, library);

			LogInfoW(L"Replaced Hooked_LoadLibraryExW for: %s to %s.\n",
				lpLibFileName, fullPath);

			HMODULE ret = fnOrigLoadLibraryExW(fullPath, hFile, dwFlags);
			if (ret)
				return ret;
		}
		else {
			if (GetModuleFileName(migoto_handle, fullPath, MAX_PATH)) {
				wcsrchr(fullPath, L'\\')[1] = '\0';
				wcscat(fullPath, library);

				LogInfoW(L"Replaced Hooked_LoadLibraryExW for: %s to %s.\n",
					lpLibFileName, fullPath);

				HMODULE ret = fnOrigLoadLibraryExW(fullPath, hFile, dwFlags);
				if (ret)
					return ret;
			}
		}
		LogInfoW(L"Replaced Hooked_LoadLibraryExW fallback for: %s to %s.\n", lpLibFileName, library);

		return fnOrigLoadLibraryExW(library, hFile, dwFlags);
	}

	return NULL;
}
static HMODULE ReplaceOnMatch(LPCWSTR lpLibFileName,
	LPCWSTR our_name, LPCWSTR library)
{
	WCHAR fullPath[MAX_PATH];
	UINT ret;

	// We can use System32 for all cases, because it will be properly rerouted
	// to SysWow64 by LoadLibraryEx itself.

	ret = GetSystemDirectoryW(fullPath, ARRAYSIZE(fullPath));
	if (ret == 0 || ret >= ARRAYSIZE(fullPath))
		return NULL;
	wcscat_s(fullPath, MAX_PATH, L"\\");
	wcscat_s(fullPath, MAX_PATH, library);

	// Bypass the known expected call from our wrapped d3d11 & nvapi, where it needs
	// to call to the system to get APIs. This is a bit of a hack, but if the string
	// comes in as original_d3d11/nvapi/nvapi64, that's from us, and needs to switch
	// to the real one. The test string should have no path attached.

	if (_wcsicmp(lpLibFileName, our_name) == 0)
	{
		LogInfoW(L"Hooked_LoadLibraryExW switching to original dll: %s to %s.\n",
			lpLibFileName, fullPath);

		return fnOrigLoadLibraryW(fullPath);
	}

	// For this case, we want to see if it's the game loading d3d11 or nvapi directly
	// from the system directory, and redirect it to the game folder if so, by stripping
	// the system path. This is to be case insensitive as we don't know if NVidia will
	// change that and otherwise break it it with a driver upgrade.

	if (_wcsicmp(lpLibFileName, fullPath) == 0)
	{
		// If we are loaded via injection we should load from directory
		// where the 3DMigoto DLL resides rather than the game directory.
		// However, if the request is for nvapi and that file is missing
		// attempting the LoadLibrary by the abolute path will fail. So,
		// try by the absolute path first, then fall back to just the
		// library name.
		if (G->BASE_PATH_OVERRIDE[0] != 0)
		{
			wcscpy_s(fullPath, G->BASE_PATH_OVERRIDE);
			wcscat(fullPath, library);

			LogInfoW(L"Replaced Hooked_LoadLibraryExW for: %s to %s.\n",
				lpLibFileName, fullPath);

			HMODULE ret = fnOrigLoadLibraryW(fullPath);
			if (ret)
				return ret;
		}
		else {
			if (GetModuleFileName(migoto_handle, fullPath, MAX_PATH)) {
				wcsrchr(fullPath, L'\\')[1] = '\0';
				wcscat(fullPath, library);

				LogInfoW(L"Replaced Hooked_LoadLibraryExW for: %s to %s.\n",
					lpLibFileName, fullPath);

				HMODULE ret = fnOrigLoadLibraryW(fullPath);
				if (ret)
					return ret;
			}
		}
		LogInfoW(L"Replaced Hooked_LoadLibraryExW fallback for: %s to %s.\n", lpLibFileName, library);

		return fnOrigLoadLibraryW(library);
	}

	return NULL;
}
static HMODULE ReplaceOnMatch(LPCSTR lpLibFileName, HANDLE hFile, DWORD dwFlags,
	LPCSTR our_name, LPCSTR library)
{
	CHAR fullPath[MAX_PATH];
	UINT ret;

	// We can use System32 for all cases, because it will be properly rerouted
	// to SysWow64 by LoadLibraryEx itself.

	ret = GetSystemDirectoryA(fullPath, ARRAYSIZE(fullPath));
	if (ret == 0 || ret >= ARRAYSIZE(fullPath))
		return NULL;
	strcat_s(fullPath, MAX_PATH, "\\");
	strcat_s(fullPath, MAX_PATH, library);

	// Bypass the known expected call from our wrapped d3d11 & nvapi, where it needs
	// to call to the system to get APIs. This is a bit of a hack, but if the string
	// comes in as original_d3d11/nvapi/nvapi64, that's from us, and needs to switch
	// to the real one. The test string should have no path attached.

	if (_stricmp(lpLibFileName, our_name) == 0)
	{
		LogInfo("Hooked_LoadLibraryExW switching to original dll: %s to %s.\n",
			lpLibFileName, fullPath);

		return fnOrigLoadLibraryExA(fullPath, hFile, dwFlags);
	}

	// For this case, we want to see if it's the game loading d3d11 or nvapi directly
	// from the system directory, and redirect it to the game folder if so, by stripping
	// the system path. This is to be case insensitive as we don't know if NVidia will
	// change that and otherwise break it it with a driver upgrade.

	if (_stricmp(lpLibFileName, fullPath) == 0)
	{
		// If we are loaded via injection we should load from directory
		// where the 3DMigoto DLL resides rather than the game directory.
		// However, if the request is for nvapi and that file is missing
		// attempting the LoadLibrary by the abolute path will fail. So,
		// try by the absolute path first, then fall back to just the
		// library name.
		if (G->BASE_PATH_OVERRIDE[0] != 0)
		{
			char path_override[MAX_PATH];
			wcstombs(path_override, G->BASE_PATH_OVERRIDE, MAX_PATH);
			strcpy_s(fullPath, path_override);
			strcat(fullPath, library);

			LogInfo("Replaced Hooked_LoadLibraryExW for: %s to %s.\n",
				lpLibFileName, fullPath);

			HMODULE ret = fnOrigLoadLibraryExA(fullPath, hFile, dwFlags);
			if (ret)
				return ret;
		}
		else {
			if (GetModuleFileNameA(migoto_handle, fullPath, MAX_PATH)) {
				strrchr(fullPath, '\\')[1] = '\0';
				strcat(fullPath, library);

				LogInfo("Replaced Hooked_LoadLibraryExW for: %s to %s.\n",
					lpLibFileName, fullPath);

				HMODULE ret = fnOrigLoadLibraryExA(fullPath, hFile, dwFlags);
				if (ret)
					return ret;
			}
		}
	
		LogInfo("Replaced Hooked_LoadLibraryExW fallback for: %s to %s.\n", lpLibFileName, library);

		return fnOrigLoadLibraryExA(library, hFile, dwFlags);
	}

	return NULL;
}
static HMODULE ReplaceOnMatch(LPCSTR lpLibFileName,
	LPCSTR our_name, LPCSTR library)
{
	CHAR fullPath[MAX_PATH];
	UINT ret;

	// We can use System32 for all cases, because it will be properly rerouted
	// to SysWow64 by LoadLibraryEx itself.

	ret = GetSystemDirectoryA(fullPath, ARRAYSIZE(fullPath));
	if (ret == 0 || ret >= ARRAYSIZE(fullPath))
		return NULL;
	strcat_s(fullPath, MAX_PATH, "\\");
	strcat_s(fullPath, MAX_PATH, library);

	// Bypass the known expected call from our wrapped d3d11 & nvapi, where it needs
	// to call to the system to get APIs. This is a bit of a hack, but if the string
	// comes in as original_d3d11/nvapi/nvapi64, that's from us, and needs to switch
	// to the real one. The test string should have no path attached.

	if (_stricmp(lpLibFileName, our_name) == 0)
	{
		LogInfo("Hooked_LoadLibraryExW switching to original dll: %s to %s.\n",
			lpLibFileName, fullPath);

		return fnOrigLoadLibraryA(fullPath);
	}

	// For this case, we want to see if it's the game loading d3d11 or nvapi directly
	// from the system directory, and redirect it to the game folder if so, by stripping
	// the system path. This is to be case insensitive as we don't know if NVidia will
	// change that and otherwise break it it with a driver upgrade.

	if (_stricmp(lpLibFileName, fullPath) == 0)
	{
		// If we are loaded via injection we should load from directory
		// where the 3DMigoto DLL resides rather than the game directory.
		// However, if the request is for nvapi and that file is missing
		// attempting the LoadLibrary by the abolute path will fail. So,
		// try by the absolute path first, then fall back to just the
		// library name.
		if (G->BASE_PATH_OVERRIDE[0] != 0)
		{
			char path_override[MAX_PATH];
			wcstombs(path_override, G->BASE_PATH_OVERRIDE, MAX_PATH);
			strcpy_s(fullPath, path_override);
			strcat(fullPath, library);

			LogInfo("Replaced Hooked_LoadLibraryExW for: %s to %s.\n",
				lpLibFileName, fullPath);

			HMODULE ret = fnOrigLoadLibraryA(fullPath);
			if (ret)
				return ret;
		}
		else {
			if (GetModuleFileNameA(migoto_handle, fullPath, MAX_PATH)) {
				strrchr(fullPath, L'\\')[1] = '\0';
				strcat(fullPath, library);

				LogInfo("Replaced Hooked_LoadLibraryExW for: %s to %s.\n",
					lpLibFileName, fullPath);

				HMODULE ret = fnOrigLoadLibraryA(fullPath);
				if (ret)
					return ret;
			}
		}
		LogInfo("Replaced Hooked_LoadLibraryExW fallback for: %s to %s.\n", lpLibFileName, library);

		return fnOrigLoadLibraryA(library);
	}

	return NULL;
}
// Function called for every LoadLibraryExW call once we have hooked it.
// We want to look for overrides to System32 that we can circumvent.  This only happens
// in the current process, not system wide.
//
// We need to do two things here.  First, we need to bypass all calls that go
// directly to the System32 folder, because that will circumvent our wrapping
// of the d3d11 and nvapi APIs. The nvapi itself does this specifically as fake
// security to avoid proxy DLLs like us.
// Second, because we are now forcing all LoadLibraryExW calls back to the game
// folder, we need somehow to allow us access to the original dlls so that we can
// get the original proc addresses to call.  We do this with the original_* names
// passed in to this routine.
//
// There three use cases:
// x32 game on x32 OS
//	 LoadLibraryExW("C:\Windows\system32\d3d11.dll", NULL, 0)
//	 LoadLibraryExW("C:\Windows\system32\nvapi.dll", NULL, 0)
// x64 game on x64 OS
//	 LoadLibraryExW("C:\Windows\system32\d3d11.dll", NULL, 0)
//	 LoadLibraryExW("C:\Windows\system32\nvapi64.dll", NULL, 0)
// x32 game on x64 OS
//	 LoadLibraryExW("C:\Windows\SysWOW64\d3d11.dll", NULL, 0)
//	 LoadLibraryExW("C:\Windows\SysWOW64\nvapi.dll", NULL, 0)
//
// To be general and simplify the init, we are going to specifically do the bypass
// for all variants, even though we only know of this happening on x64 games.
//
// An important thing to remember here is that System32 is automatically rerouted
// to SysWow64 by the OS as necessary, so we can use System32 in all cases.
//
// It's not clear if we should also hook LoadLibraryW, but we don't have examples
// where we need that yet.


// The storage for the original routine so we can call through.

HMODULE(__stdcall *fnOrigLoadLibraryExW)(
	_In_       LPCWSTR lpLibFileName,
	_Reserved_ HANDLE  hFile,
	_In_       DWORD   dwFlags
	) = LoadLibraryExW;


//typedef BOOL (WINAPI *isSandBoxStereoEnabled_Type)();
//BOOL WINAPI isSandBoxStereoEnabled()
//{
//	isSandBoxStereoEnabled_Type orig_func = (isSandBoxStereoEnabled_Type)GetProcAddress(orig, "isSandBoxStereoEnabled");
//	return (*orig_func)();
//}
HMODULE __stdcall Hooked_LoadLibraryExW(_In_ LPCWSTR lpLibFileName, _Reserved_ HANDLE hFile, _In_ DWORD dwFlags)
{
	HMODULE module;
	static bool hook_enabled = true;

	LogDebugW(L"   Hooked_LoadLibraryExW load: %s.\n", lpLibFileName);

	std::experimental::filesystem::path path = lpLibFileName;
	if (G->epic_games_overlay == 0 && path.filename().wstring() == EGO_DLL)
	{
		return NULL;
	}
	//if (_wcsicmp(lpLibFileName, L"C:\\Windows\\System32\\DriverStore\\FileRepository\\nv_dispi.inf_amd64_b2dd7130a686a22f\\nvwgf2um.dll") == 0) {
	//	//HANDLE blah = GetModuleHandle(L"nvwgf2um.dll");
	//	//int x = 0;
	//	HMODULE ret = fnOrigLoadLibraryExW(L"C:\\Users\\david\\Desktop\\3d working driver\\nvwgf2um.dll", hFile, dwFlags);
	//	if (ret)
	//		return ret;
	//}
	//	WCHAR fullPath[MAX_PATH];
	//	UINT ret;

	//	// We can use System32 for all cases, because it will be properly rerouted
	//	// to SysWow64 by LoadLibraryEx itself.

	//	ret = GetSystemDirectoryW(fullPath, ARRAYSIZE(fullPath));
	//	if (ret == 0 || ret >= ARRAYSIZE(fullPath))
	//		return NULL;
	//	wcscat_s(fullPath, MAX_PATH, L"\\");
	//	wcscat_s(fullPath, MAX_PATH, L"nvStereoApiI.dll");

	//	if (GetModuleFileName(migoto_handle, fullPath, MAX_PATH)) {
	//		wcsrchr(fullPath, L'\\')[1] = '\0';
	//		wcscat(fullPath, L"nvStereoApiI.dll");

	//		LogInfoW(L"Replaced Hooked_LoadLibraryExW for: %s to %s.\n",
	//			lpLibFileName, fullPath);

	//		HMODULE ret = fnOrigLoadLibraryExW(fullPath, hFile, dwFlags);
	//		if (ret)
	//			return ret;
	//	}
	//}
	//if (_wcsicmp(lpLibFileName, L"C:\\Program Files (x86)\\NVIDIA Corporation\\3D Vision\\nvSCPAPI.dll") == 0) {

	//	WCHAR fullPath[MAX_PATH];
	//	UINT ret;

	//	// We can use System32 for all cases, because it will be properly rerouted
	//	// to SysWow64 by LoadLibraryEx itself.

	//	ret = GetSystemDirectoryW(fullPath, ARRAYSIZE(fullPath));
	//	if (ret == 0 || ret >= ARRAYSIZE(fullPath))
	//		return NULL;
	//	wcscat_s(fullPath, MAX_PATH, L"\\");
	//	wcscat_s(fullPath, MAX_PATH, L"NvSCPAPI.dll");

	//	if (GetModuleFileName(migoto_handle, fullPath, MAX_PATH)) {
	//		wcsrchr(fullPath, L'\\')[1] = '\0';
	//		wcscat(fullPath, L"NvSCPAPI.dll");

	//		LogInfoW(L"Replaced Hooked_LoadLibraryExW for: %s to %s.\n",
	//			lpLibFileName, fullPath);

	//		HMODULE ret = fnOrigLoadLibraryExW(fullPath, hFile, dwFlags);
	//		if (ret)
	//			return ret;
	//	}
	//}
	if (_wcsicmp(lpLibFileName, L"SUPPRESS_3DMIGOTO_REDIRECT") == 0) {
		// Something (like Origin's IGO32.dll hook in ntdll.dll
		// LdrLoadDll) is interfering with our hook and the caller is
		// about to attempt the load again using the full path. Disable
		// our redirect for the next call to make sure we don't give
		// them a reference to themselves. Subsequent calls will be
		// armed again in case we still need the redirect.
		hook_enabled = false;
		return NULL;
	}

	// Only do these overrides if they are specified in the d3dx.ini file.
	//  load_library_redirect=0 for off, allowing all through unchanged.
	//  load_library_redirect=1 for nvapi.dll override only, forced to game folder.
	//  load_library_redirect=2 for both d3d11.dll and nvapi.dll forced to game folder.
	// This flag can be set by the proxy loading, because it must be off in that case.
	if (hook_enabled) {

		if (G->load_library_redirect > 1)
		{
			module = ReplaceOnMatch(lpLibFileName, hFile, dwFlags, L"original_d3d11.dll", L"d3d11.dll");
			if (module)
				return module;
		}

		if (G->load_library_redirect > 0)
		{
			module = ReplaceOnMatch(lpLibFileName, hFile, dwFlags, L"original_nvapi64.dll", L"nvapi64.dll");
			if (module)
				return module;

			module = ReplaceOnMatch(lpLibFileName, hFile, dwFlags, L"original_nvapi.dll", L"nvapi.dll");
			if (module)
				return module;
		}
	} else
		hook_enabled = true;

	// Normal unchanged case.
	return fnOrigLoadLibraryExW(lpLibFileName, hFile, dwFlags);
}
HMODULE(__stdcall *fnOrigLoadLibraryW)(
	_In_       LPCWSTR lpLibFileName
	) = LoadLibraryW;
HMODULE __stdcall Hooked_LoadLibraryW(_In_ LPCWSTR lpLibFileName)
{
	HMODULE module;
	static bool hook_enabled = true;

	LogDebugW(L"   Hooked_LoadLibraryW load: %s.\n", lpLibFileName);

	std::experimental::filesystem::path path = lpLibFileName;
	if (G->epic_games_overlay == 0 && path.filename().wstring() == EGO_DLL)
	{
		return NULL;
	}
	//if (_wcsicmp(lpLibFileName, L"C:\\Windows\\System32\\DriverStore\\FileRepository\\nv_dispi.inf_amd64_b2dd7130a686a22f\\nvwgf2um.dll") == 0) {
	//	//HANDLE blah = GetModuleHandle(L"nvwgf2um.dll");
	//	//int x = 0;
	//	HMODULE ret = fnOrigLoadLibraryW(L"C:\\Users\\david\\Desktop\\3d working driver\\nvwgf2um.dll");
	//	if (ret)
	//		return ret;
	//}
	if (_wcsicmp(lpLibFileName, L"SUPPRESS_3DMIGOTO_REDIRECT") == 0) {
		// Something (like Origin's IGO32.dll hook in ntdll.dll
		// LdrLoadDll) is interfering with our hook and the caller is
		// about to attempt the load again using the full path. Disable
		// our redirect for the next call to make sure we don't give
		// them a reference to themselves. Subsequent calls will be
		// armed again in case we still need the redirect.
		hook_enabled = false;
		return NULL;
	}

	// Only do these overrides if they are specified in the d3dx.ini file.
	//  load_library_redirect=0 for off, allowing all through unchanged.
	//  load_library_redirect=1 for nvapi.dll override only, forced to game folder.
	//  load_library_redirect=2 for both d3d11.dll and nvapi.dll forced to game folder.
	// This flag can be set by the proxy loading, because it must be off in that case.
	if (hook_enabled) {

		if (G->load_library_redirect > 1)
		{
			module = ReplaceOnMatch(lpLibFileName, L"original_d3d11.dll", L"d3d11.dll");
			if (module)
				return module;
		}

		if (G->load_library_redirect > 0)
		{
			module = ReplaceOnMatch(lpLibFileName, L"original_nvapi64.dll", L"nvapi64.dll");
			if (module)
				return module;

			module = ReplaceOnMatch(lpLibFileName, L"original_nvapi.dll", L"nvapi.dll");
			if (module)
				return module;
		}
	}
	else
		hook_enabled = true;

	// Normal unchanged case.
	return fnOrigLoadLibraryW(lpLibFileName);
}
HMODULE(__stdcall *fnOrigLoadLibraryExA)(
	_In_       LPCSTR lpLibFileName,
	_Reserved_ HANDLE  hFile,
	_In_       DWORD   dwFlags
	) = LoadLibraryExA;

HMODULE __stdcall Hooked_LoadLibraryExA(_In_ LPCSTR lpLibFileName, _Reserved_ HANDLE hFile, _In_ DWORD dwFlags)
{
	HMODULE module;
	static bool hook_enabled = true;

	LogDebug("   Hooked_LoadLibraryExA load: %s.\n", lpLibFileName);

	std::experimental::filesystem::path path = lpLibFileName;
	if (G->epic_games_overlay == 0 && path.filename().wstring() == EGO_DLL)
	{
		return NULL;
	}
	//if (_stricmp(lpLibFileName, "C:\\Windows\\System32\\DriverStore\\FileRepository\\nv_dispi.inf_amd64_b2dd7130a686a22f\\nvwgf2um.dll") == 0) {
	//	//HANDLE blah = GetModuleHandle(L"nvwgf2um.dll");
	//	//int x = 0;
	//	HMODULE ret = fnOrigLoadLibraryExW(L"C:\\Users\\david\\Desktop\\3d working driver\\nvwgf2um.dll", hFile, dwFlags);
	//	if (ret)
	//		return ret;
	//}
	if (_stricmp(lpLibFileName, "SUPPRESS_3DMIGOTO_REDIRECT") == 0) {
		// Something (like Origin's IGO32.dll hook in ntdll.dll
		// LdrLoadDll) is interfering with our hook and the caller is
		// about to attempt the load again using the full path. Disable
		// our redirect for the next call to make sure we don't give
		// them a reference to themselves. Subsequent calls will be
		// armed again in case we still need the redirect.
		hook_enabled = false;
		return NULL;
	}

	// Only do these overrides if they are specified in the d3dx.ini file.
	//  load_library_redirect=0 for off, allowing all through unchanged.
	//  load_library_redirect=1 for nvapi.dll override only, forced to game folder.
	//  load_library_redirect=2 for both d3d11.dll and nvapi.dll forced to game folder.
	// This flag can be set by the proxy loading, because it must be off in that case.
	if (hook_enabled) {

		if (G->load_library_redirect > 1)
		{
			module = ReplaceOnMatch(lpLibFileName, hFile, dwFlags, "original_d3d11.dll", "d3d11.dll");
			if (module)
				return module;
		}

		if (G->load_library_redirect > 0)
		{
			module = ReplaceOnMatch(lpLibFileName, hFile, dwFlags, "original_nvapi64.dll", "nvapi64.dll");
			if (module)
				return module;

			module = ReplaceOnMatch(lpLibFileName, hFile, dwFlags, "original_nvapi.dll", "nvapi.dll");
			if (module)
				return module;
		}
	}
	else
		hook_enabled = true;

	// Normal unchanged case.
	return fnOrigLoadLibraryExA(lpLibFileName, hFile, dwFlags);
}
HMODULE(__stdcall *fnOrigLoadLibraryA)(
	_In_       LPCSTR lpLibFileName
	) = LoadLibraryA;

HMODULE __stdcall Hooked_LoadLibraryA(_In_ LPCSTR lpLibFileName)
{
	HMODULE module;
	static bool hook_enabled = true;

	LogDebug("   Hooked_LoadLibraryA load: %s.\n", lpLibFileName);

	std::experimental::filesystem::path path = lpLibFileName;
	if (G->epic_games_overlay == 0 && path.filename().wstring() == EGO_DLL)
	{
		return NULL;
	}
	//if (_stricmp(lpLibFileName, "C:\\Windows\\System32\\DriverStore\\FileRepository\\nv_dispi.inf_amd64_b2dd7130a686a22f\\nvwgf2um.dll") == 0) {
	//	//HANDLE blah = GetModuleHandle(L"nvwgf2um.dll");
	//	//int x = 0;
	//	HMODULE ret = fnOrigLoadLibraryA("C:\\Users\\david\\Desktop\\3d working driver\\nvwgf2um.dll");
	//	if (ret)
	//		return ret;
	//}
	//if (_stricmp(lpLibFileName, "C:\\Program Files (x86)\\NVIDIA Corporation\\3D Vision\\nvSCPAPI.dll") == 0) {

	//	CHAR fullPath[MAX_PATH];
	//	UINT ret;

	//	// We can use System32 for all cases, because it will be properly rerouted
	//	// to SysWow64 by LoadLibraryEx itself.

	//	ret = GetSystemDirectoryA(fullPath, ARRAYSIZE(fullPath));
	//	if (ret == 0 || ret >= ARRAYSIZE(fullPath))
	//		return NULL;
	//	strcat_s(fullPath, MAX_PATH, "\\");
	//	strcat_s(fullPath, MAX_PATH, "NvSCPAPI.dll");

	//	if (GetModuleFileNameA(migoto_handle, fullPath, MAX_PATH)) {
	//		strrchr(fullPath, '\\')[1] = '\0';
	//		strcat_s(fullPath, "NvSCPAPI.dll");

	//		LogInfoW(L"Replaced Hooked_LoadLibraryExW for: %s to %s.\n",
	//			lpLibFileName, fullPath);

	//		HMODULE ret = fnOrigLoadLibraryA(fullPath);
	//		if (ret)
	//			return ret;
	//	}
	//}
	if (_stricmp(lpLibFileName, "SUPPRESS_3DMIGOTO_REDIRECT") == 0) {
		// Something (like Origin's IGO32.dll hook in ntdll.dll
		// LdrLoadDll) is interfering with our hook and the caller is
		// about to attempt the load again using the full path. Disable
		// our redirect for the next call to make sure we don't give
		// them a reference to themselves. Subsequent calls will be
		// armed again in case we still need the redirect.
		hook_enabled = false;
		return NULL;
	}

	// Only do these overrides if they are specified in the d3dx.ini file.
	//  load_library_redirect=0 for off, allowing all through unchanged.
	//  load_library_redirect=1 for nvapi.dll override only, forced to game folder.
	//  load_library_redirect=2 for both d3d11.dll and nvapi.dll forced to game folder.
	// This flag can be set by the proxy loading, because it must be off in that case.
	if (hook_enabled) {

		if (G->load_library_redirect > 1)
		{
			module = ReplaceOnMatch(lpLibFileName, "original_d3d11.dll", "d3d11.dll");
			if (module)
				return module;
		}

		if (G->load_library_redirect > 0)
		{
			module = ReplaceOnMatch(lpLibFileName, "original_nvapi64.dll", "nvapi64.dll");
			if (module)
				return module;

			module = ReplaceOnMatch(lpLibFileName, "original_nvapi.dll", "nvapi.dll");
			if (module)
				return module;
		}
	}
	else
		hook_enabled = true;
	// Normal unchanged case.
	return fnOrigLoadLibraryA(lpLibFileName);
};
DWORD_PTR*(__stdcall *fnEOSPlatformCreate)(
	const EOS_Platform_Options* Options) = nullptr;
DWORD_PTR* __stdcall Hooked_EOS_Platform_Create(const EOS_Platform_Options* Options)
{
	EOS_Platform_Options opt = *Options;
	if (!(opt.Flags & EOS_PF_DISABLE_OVERLAY))
	{
		InitD311();
		if (G->epic_games_overlay == 0 || (G->epic_games_overlay < 0 && G->gDirectMode == DirectMode::Spatial_Labs))
			opt.Flags |= EOS_PF_DISABLE_OVERLAY;
	}
	return fnEOSPlatformCreate(&opt);
}
// This callback proc allows us to hook into any application we need. It is
// installed from an external program (of matching bit size) with code like:
//
// HMODULE module = LoadLibraryA("d3d11.dll");
// HOOKPROC fn = (HOOKPROC)GetProcAddress(module, "CBTProc");
// HHOOK hook = SetWindowsHookEx(WH_CBT, fn, module, 0);
// ... launch the game ...
// UnhookWindowsHookEx(hook);
//
// If it loads us named d3d11.dll it seems we may actually be able to just work
// with no further heroics (confirmed in Unity games at least), but beware that
// we will be hooked into *every* application, including core OS components,
// which we may want to bail from in DllMain.
//
// This method can even get us into Windows Store apps, if the external program
// installing the hook has the permissions to do so (UIAccess=true, digitally
// signed by a trusted root certificate, run from Program Files), but beware
// that by itself is not enough for us to be functional inside a Windows Store
// app - we don't automatically intercept the real d3d11.dll, and any attempt
// to breach the container (say, by accessing one of our files outside of where
// the container allows) may result in us being mercilessly killed.
LRESULT CALLBACK CBTProc(_In_ int nCode, _In_ WPARAM wParam, _In_ LPARAM lParam)
{
	return CallNextHookEx(0, nCode, wParam, lParam);
}
template<typename T>
void EncryptDecryptGP(std::vector<T>* data)
{
	char key[11] = "aIfEorFoTB";
	for (int x = 0; x < data->size(); x += 10)
	{
		for (int y = 0; y < 10; y++)
		{
			if (x + y >= data->size())
				break;
			(*data)[x + y] = (*data)[x + y] ^ key[y];
		}
	}
}
std::vector<uint8_t> EncryptDecryptGP(const uint8_t* input, uint32_t size)
{
	std::vector<uint8_t> output = std::vector<uint8_t>(input, input + size);
	EncryptDecryptGP(&output);
	return output;
}
static bool LoadGameProfileFile(char *fileDirectory, char *fileName, std::vector<uint8_t> *pData)
{
	char path[MAX_PATH];
	strcpy_s(path, MAX_PATH, fileDirectory);
	strcat(path, "\\");
	strcat(path, fileName);
	HANDLE f;
	DWORD codeSize, readSize;

	f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (f == INVALID_HANDLE_VALUE)
		return false;

	codeSize = GetFileSize(f, 0);
	*pData = std::vector<uint8_t>(codeSize);
	if (!ReadFile(f, pData->data(), codeSize, &readSize, 0)
		|| codeSize != readSize)
	{
		LogInfo("    Error reading file.\n");
		goto bail_close_handle;
	}

	LogInfo("    File loaded. Size = %Iu\n", codeSize);
	CloseHandle(f);

	return true;

bail_close_handle:
	CloseHandle(f);
	return false;
}
static std::vector<char> buffer;
static bool LoadGameProfile(__out const Geo11::GameProfile*& pGameProfile)
{
	wchar_t path[MAX_PATH];
	wchar_t path_e[MAX_PATH];
	if (G->BASE_PATH_OVERRIDE[0] != 0)
	{
		wcscpy_s(path, G->BASE_PATH_OVERRIDE);
		wcscat(path, L"Main.gp");

		wcscpy_s(path_e, G->BASE_PATH_OVERRIDE);
		wcscat(path_e, L"Main_e.gp");
	}
	else {
		GetModuleFileName(GetModuleHandle(NULL), path, MAX_PATH);
		wcscpy_s(path_e, path);
		wcsrchr(path, L'\\')[1] = 0;
		wcscat(path, L"Main.gp");

		wcsrchr(path_e, L'\\')[1] = 0;
		wcscat(path_e, L"Main_e.gp");
	}
	HANDLE f;
	DWORD codeSize, readSize;

	f = CreateFile(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (f == INVALID_HANDLE_VALUE) {
		f = CreateFile(path_e, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
		if (f == INVALID_HANDLE_VALUE)
			return false;
		G->encrypt_entire_gp_file = true;
	}

	codeSize = GetFileSize(f, 0);
	buffer = std::vector<char>(codeSize);
	if (!ReadFile(f, buffer.data(), codeSize, &readSize, 0)
		|| codeSize != readSize)
	{
		LogInfo("    Error reading flat buffer file.\n");
		goto bail_close_handle;
	}
	LogInfo("    Flat buffer loaded. Size = %Iu\n", codeSize);
	CloseHandle(f);

	if (G->encrypt_entire_gp_file)
		EncryptDecryptGP(&buffer);

	pGameProfile = Geo11::GetGameProfile(buffer.data());

	if (!pGameProfile)
		return false;

	return true;

bail_close_handle:
	CloseHandle(f);
	return false;
}
static std::vector<char> buffer_lsf;
static bool LoadGameProfileLocalSF(__out const Geo11Local::ShaderFixes*& pGameProfileLocalSF)
{
	wchar_t path[MAX_PATH];
	if (G->BASE_PATH_OVERRIDE[0] != 0)
	{
		wcscpy_s(path, G->BASE_PATH_OVERRIDE);
		wcscat(path, L"LocalSF.gp");
	}
	else {
		GetModuleFileName(GetModuleHandle(NULL), path, MAX_PATH);
		wcsrchr(path, L'\\')[1] = 0;
		wcscat(path, L"LocalSF.gp");
	}
	HANDLE f;
	DWORD codeSize, readSize;

	f = CreateFile(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (f == INVALID_HANDLE_VALUE)
		return false;

	codeSize = GetFileSize(f, 0);
	buffer_lsf = std::vector<char>(codeSize);
	if (!ReadFile(f, buffer_lsf.data(), codeSize, &readSize, 0)
		|| codeSize != readSize)
	{
		LogInfo("    Error reading flat buffer file.\n");
		goto bail_close_handle;
	}
	LogInfo("    Flat buffer loaded. Size = %Iu\n", codeSize);
	CloseHandle(f);

	if (G->encrypt_entire_gp_file)
		EncryptDecryptGP(&buffer_lsf);
	
	pGameProfileLocalSF = Geo11Local::GetShaderFixes(buffer_lsf.data());

	if (!pGameProfileLocalSF)
		return false;

	return true;

bail_close_handle:
	CloseHandle(f);
	return false;
}
static std::vector<char> buffer_sc;
static bool LoadGameProfileSC(__out const Geo11::ShaderCaches*& pGameProfileSC)
{
	wchar_t path[MAX_PATH];
	if (G->BASE_PATH_OVERRIDE[0] != 0)
	{
		wcscpy_s(path, G->BASE_PATH_OVERRIDE);
		wcscat(path, L"LocalSC.gp");
	}
	else {
		GetModuleFileName(GetModuleHandle(NULL), path, MAX_PATH);
		wcsrchr(path, L'\\')[1] = 0;
		wcscat(path, L"LocalSC.gp");
	}
	HANDLE f;
	DWORD codeSize, readSize;

	f = CreateFile(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (f == INVALID_HANDLE_VALUE)
		return false;

	codeSize = GetFileSize(f, 0);
	buffer_sc = std::vector<char>(codeSize);
	if (!ReadFile(f, buffer_sc.data(), codeSize, &readSize, 0)
		|| codeSize != readSize)
	{
		LogInfo("    Error reading flat buffer file.\n");
		goto bail_close_handle;
	}
	LogInfo("    Flat buffer loaded. Size = %Iu\n", codeSize);
	CloseHandle(f);

	if (G->encrypt_entire_gp_file)
		EncryptDecryptGP(&buffer_sc);

	pGameProfileSC = Geo11::GetShaderCaches(buffer_sc.data());

	if (!pGameProfileSC)
		return false;

	return true;

bail_close_handle:
	CloseHandle(f);
	return false;
}
static std::vector<char> buffer_luc;
static bool LoadGameProfileLocalUC(__out const Geo11Local::UserConfig*& pGameProfileLocalUC)
{
	wchar_t path[MAX_PATH];
	if (G->BASE_PATH_OVERRIDE[0] != 0)
	{
		wcscpy_s(path, G->BASE_PATH_OVERRIDE);
		wcscat(path, L"LocalUC.gp");
	}
	else {
		GetModuleFileName(GetModuleHandle(NULL), path, MAX_PATH);
		wcsrchr(path, L'\\')[1] = 0;
		wcscat(path, L"LocalUC.gp");
	}
	HANDLE f;
	DWORD codeSize, readSize;

	f = CreateFile(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (f == INVALID_HANDLE_VALUE)
		return false;

	codeSize = GetFileSize(f, 0);
	buffer_luc = std::vector<char>(codeSize);
	if (!ReadFile(f, buffer_luc.data(), codeSize, &readSize, 0)
		|| codeSize != readSize)
	{
		LogInfo("    Error reading flat buffer file.\n");
		goto bail_close_handle;
	}
	LogInfo("    Flat buffer loaded. Size = %Iu\n", codeSize);
	CloseHandle(f);

	if (G->encrypt_entire_gp_file)
		EncryptDecryptGP(&buffer_luc);
	
	pGameProfileLocalUC = Geo11Local::GetUserConfig(buffer_luc.data());
	
	if (!pGameProfileLocalUC)
		return false;

	return true;

bail_close_handle:
	CloseHandle(f);
	return false;
}
int strEndWith(char* str, const char* suffix)
{
	size_t strLen = strlen(str);
	size_t suffixLen = strlen(suffix);
	if (suffixLen <= strLen) {
		return strncmp(str + strLen - suffixLen, suffix, suffixLen) == 0;
	}
	return 0;
}
bool LoadGameProfileDirectory(flatbuffers::FlatBufferBuilder* pBuilder, char* name, std::vector<flatbuffers::Offset<Geo11::File>>* pFiles, std::vector<flatbuffers::Offset<Geo11::File>>* pEncryptedFiles)
{
	WIN32_FIND_DATAA ffd;
	LARGE_INTEGER filesize;
	TCHAR szDir[MAX_PATH];
	size_t length_of_arg;
	HANDLE hFind = INVALID_HANDLE_VALUE;
	DWORD dwError = 0;

	char dirpath[MAX_PATH];
	char searchpath[MAX_PATH];
	if (G->BASE_PATH_OVERRIDE[0] != 0)
	{
		char path_override[MAX_PATH];
		wcstombs(path_override, G->BASE_PATH_OVERRIDE, MAX_PATH);
		strcpy_s(dirpath, path_override);
	}
	else
	{
		GetModuleFileNameA(migoto_handle, dirpath, MAX_PATH);
	}
	strrchr(dirpath, '\\')[1] = 0;
	strcat(dirpath, name);
	strcpy_s(searchpath, MAX_PATH, dirpath);
	strcat(searchpath, "\\*");

	hFind = FindFirstFileA(searchpath, &ffd);

	if (INVALID_HANDLE_VALUE == hFind)
	{
		return dwError;
	}

	do
	{
		if (strncmp(ffd.cFileName, ".", 1) && strncmp(ffd.cFileName, "..", 2))
		{
			if (ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
			{
				_tprintf(TEXT("  %s   <DIR>\n"), ffd.cFileName);
				char folderPath[MAX_PATH];
				strcpy_s(folderPath, name);
				strcat(folderPath, "\\");
				strcat(folderPath, ffd.cFileName);
				LoadGameProfileDirectory(pBuilder, folderPath, pFiles, pEncryptedFiles);
			}
			else
			{
				filesize.LowPart = ffd.nFileSizeLow;
				filesize.HighPart = ffd.nFileSizeHigh;
				_tprintf(TEXT("  %s   %ld bytes\n"), ffd.cFileName, filesize.QuadPart);
				std::vector<uint8_t> data;
				if (LoadGameProfileFile(dirpath, ffd.cFileName, &data))
				{
					char filePath[MAX_PATH];
					strcpy_s(filePath, name);
					strcat(filePath, "\\");
					strcat(filePath, ffd.cFileName);
					char* ext = strrchr(ffd.cFileName, '.');
					auto name = pBuilder->CreateString(filePath);
					if (ext && strcmp(ext, ".ini") == 0)
						data.emplace_back('\0');
					if (!G->encrypt_entire_gp_file && ext && (strcmp(ext, ".ini") == 0 || strcmp(ext, ".txt") == 0 || strcmp(ext, ".hlsl") == 0)) {
						auto fileData = pBuilder->CreateVector(EncryptDecryptGP(data.data(), data.size()));
						auto file = Geo11::CreateFile(*pBuilder, name, fileData);
						pEncryptedFiles->emplace_back(file);
						G->GP.GPDecryptedFiles[filePath] = data;
					}else
					{
						auto fileData = pBuilder->CreateVector(data);
						auto file = Geo11::CreateFile(*pBuilder, name, fileData);
						pFiles->emplace_back(file);
					}
				}
			}
		}
	} while (FindNextFileA(hFind, &ffd) != 0);

	dwError = GetLastError();
	if (dwError != ERROR_NO_MORE_FILES)
	{
		//DisplayErrorBox(TEXT("FindFirstFile"));
	}

	FindClose(hFind);
	return dwError;
}
struct Fix
{
	std::vector<uint8_t> hlsl_bin;
	std::vector<uint8_t> asm_bin;
	std::vector<uint8_t> hlsl_txt;
	std::vector<uint8_t> asm_txt;
};
bool LoadGameProfileShaderFixes(flatbuffers::FlatBufferBuilder* pBuilder, char* name, std::vector<flatbuffers::Offset<Geo11::File>>* pFiles, std::vector<flatbuffers::Offset<Geo11::File>>* pEncryptedFiles, flatbuffers::Offset<Geo11::ShaderFixes>* pShaderFixes)
{
	WIN32_FIND_DATAA ffd;
	LARGE_INTEGER filesize;
	TCHAR szDir[MAX_PATH];
	size_t length_of_arg;
	HANDLE hFind = INVALID_HANDLE_VALUE;
	DWORD dwError = 0;

	char dirpath[MAX_PATH];
	char searchpath[MAX_PATH];
	if (G->BASE_PATH_OVERRIDE[0] != 0)
	{
		char path_override[MAX_PATH];
		wcstombs(path_override, G->BASE_PATH_OVERRIDE, MAX_PATH);
		strcpy_s(dirpath, path_override);
	}
	else
	{
		GetModuleFileNameA(migoto_handle, dirpath, MAX_PATH);
	}
	strrchr(dirpath, '\\')[1] = 0;
	strcat(dirpath, name);
	strcpy_s(searchpath, MAX_PATH, dirpath);
	strcat(searchpath, "\\*");

	hFind = FindFirstFileA(searchpath, &ffd);

	if (INVALID_HANDLE_VALUE == hFind)
	{
		return dwError;
	}

	// List all the files in the directory with some info about them.
	std::unordered_map<UINT64, Fix> vs_shader_fixes;
	std::unordered_map<UINT64, Fix> ps_shader_fixes;
	std::unordered_map<UINT64, Fix> ds_shader_fixes;
	std::unordered_map<UINT64, Fix> hs_shader_fixes;
	std::unordered_map<UINT64, Fix> gs_shader_fixes;
	std::unordered_map<UINT64, Fix> cs_shader_fixes;
	do
	{
		if (strncmp(ffd.cFileName, ".", 1) && strncmp(ffd.cFileName, "..", 2))
		{
			if (ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
			{
				_tprintf(TEXT("  %s   <DIR>\n"), ffd.cFileName);
				char folderPath[MAX_PATH];
				strcpy_s(folderPath, name);
				strcat(folderPath, "\\");
				strcat(folderPath, ffd.cFileName);
				LoadGameProfileDirectory(pBuilder, folderPath, pFiles, pEncryptedFiles);
			}
			else
			{
				filesize.LowPart = ffd.nFileSizeLow;
				filesize.HighPart = ffd.nFileSizeHigh;
				_tprintf(TEXT("  %s   %ld bytes\n"), ffd.cFileName, filesize.QuadPart);
				std::vector<uint8_t> data;
				if (LoadGameProfileFile(dirpath, ffd.cFileName, &data))
				{
					size_t length = strlen(ffd.cFileName);
					int ret;
					UINT64 shader_hash;
					char shader_type[MAX_PATH];
					char ext[MAX_PATH];
					ret = sscanf_s(ffd.cFileName, "%016llx-%[^'.'].%s\n", &shader_hash, shader_type, _countof(shader_type), ext, _countof(ext));
					if (ret == 3)
					{
						std::unordered_map<UINT64, Fix>* pShaderFixes = nullptr;
						switch (shader_type[0])
						{
						case 'v':
							pShaderFixes = &vs_shader_fixes;
							break;
						case 'p':
							pShaderFixes = &ps_shader_fixes;
							break;
						case 'h':
							pShaderFixes = &hs_shader_fixes;
							break;
						case 'd':
							pShaderFixes = &ds_shader_fixes;
							break;
						case 'g':
							pShaderFixes = &gs_shader_fixes;
							break;
						case 'c':
							pShaderFixes = &cs_shader_fixes;
							break;

						}
						if (pShaderFixes)
						{
							if (strlen(shader_type) == 10 && strncmp(&shader_type[2], "_replace", 8) == 0)
							{
								if (strcmp(ext, "bin") == 0)
									(*pShaderFixes)[shader_hash].hlsl_bin = data; 
								else if (strcmp(ext, "txt") == 0)
									(*pShaderFixes)[shader_hash].hlsl_txt = data;
							}
							else if (strlen(shader_type) == 2)
							{
								if (strcmp(ext, "bin") == 0) 
									(*pShaderFixes)[shader_hash].asm_bin = data;
								else if (strcmp(ext, "txt") == 0) 
									(*pShaderFixes)[shader_hash].asm_txt = data;
							}
						}
					}
					else
					{
						char filePath[MAX_PATH];
						strcpy_s(filePath, name);
						strcat(filePath, "\\");
						strcat(filePath, ffd.cFileName);
						char* ext = strrchr(ffd.cFileName, '.');
						auto name = pBuilder->CreateString(filePath);
						if (ext && strcmp(ext, ".ini") == 0)
							data.emplace_back('\0');
						if (!G->encrypt_entire_gp_file && ext && (strcmp(ext, ".ini") == 0 || strcmp(ext, ".txt") == 0 || strcmp(ext, ".hlsl") == 0)) {
							auto fileData = pBuilder->CreateVector(EncryptDecryptGP(data.data(), data.size()));
							auto file = Geo11::CreateFile(*pBuilder, name, fileData);
							pEncryptedFiles->emplace_back(file);
							G->GP.GPDecryptedFiles[filePath] = data;
						}
						else
						{
							auto fileData = pBuilder->CreateVector(data);
							auto file = Geo11::CreateFile(*pBuilder, name, fileData);
							pFiles->emplace_back(file);
						}
					}
				}
			}
		}
	} while (FindNextFileA(hFind, &ffd) != 0);

	std::vector<flatbuffers::Offset<Geo11::ShaderFix>> vs_fixes;
	std::vector<flatbuffers::Offset<Geo11::ShaderFix>> ps_fixes;
	std::vector<flatbuffers::Offset<Geo11::ShaderFix>> ds_fixes;
	std::vector<flatbuffers::Offset<Geo11::ShaderFix>> hs_fixes;
	std::vector<flatbuffers::Offset<Geo11::ShaderFix>> gs_fixes;
	std::vector<flatbuffers::Offset<Geo11::ShaderFix>> cs_fixes;
	for (auto fix : vs_shader_fixes)
	{
		if (fix.second.hlsl_bin.size() > 0)
		{
			vs_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, pBuilder->CreateVector(fix.second.hlsl_bin)));
		}
		else if (fix.second.asm_bin.size() > 0)
		{
			vs_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, pBuilder->CreateVector(fix.second.asm_bin)));
		}
		else if (fix.second.hlsl_txt.size() > 0)
		{
			if (!G->encrypt_entire_gp_file)
				vs_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, 0, pBuilder->CreateVector(EncryptDecryptGP(fix.second.hlsl_txt.data(), fix.second.hlsl_txt.size()))));
			else
				vs_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, 0, pBuilder->CreateVector(fix.second.hlsl_txt)));
		}
		else if (fix.second.asm_txt.size() > 0)
		{
			if (!G->encrypt_entire_gp_file)
				vs_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, 0, 0, pBuilder->CreateVector(EncryptDecryptGP(fix.second.asm_txt.data(), fix.second.asm_txt.size()))));
			else
				vs_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, 0, 0, pBuilder->CreateVector(fix.second.asm_txt)));
		}
	}
	for (auto fix : ps_shader_fixes)
	{
		if (fix.second.hlsl_bin.size() > 0)
		{
			ps_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, pBuilder->CreateVector(fix.second.hlsl_bin)));
		}
		else if (fix.second.asm_bin.size() > 0)
		{
			ps_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, pBuilder->CreateVector(fix.second.asm_bin)));
		}
		else if (fix.second.hlsl_txt.size() > 0)
		{
			if (!G->encrypt_entire_gp_file)
				ps_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, 0, pBuilder->CreateVector(EncryptDecryptGP(fix.second.hlsl_txt.data(), fix.second.hlsl_txt.size()))));
			else
				ps_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, 0, pBuilder->CreateVector(fix.second.hlsl_txt)));
		}
		else if (fix.second.asm_txt.size() > 0)
		{
			if (!G->encrypt_entire_gp_file)
				ps_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, 0, 0, pBuilder->CreateVector(EncryptDecryptGP(fix.second.asm_txt.data(), fix.second.asm_txt.size()))));
			else
				ps_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, 0, 0, pBuilder->CreateVector(fix.second.asm_txt)));
		}
	}
	for (auto fix : ds_shader_fixes)
	{
		if (fix.second.hlsl_bin.size() > 0)
		{
			ds_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, pBuilder->CreateVector(fix.second.hlsl_bin)));
		}
		else if (fix.second.asm_bin.size() > 0)
		{
			ds_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, pBuilder->CreateVector(fix.second.asm_bin)));
		}
		else if (fix.second.hlsl_txt.size() > 0)
		{
			if (!G->encrypt_entire_gp_file)
				ds_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, 0, pBuilder->CreateVector(EncryptDecryptGP(fix.second.hlsl_txt.data(), fix.second.hlsl_txt.size()))));
			else
				ds_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, 0, pBuilder->CreateVector(fix.second.hlsl_txt)));
		}
		else if (fix.second.asm_txt.size() > 0)
		{
			if (!G->encrypt_entire_gp_file)
				ds_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, 0, 0, pBuilder->CreateVector(EncryptDecryptGP(fix.second.asm_txt.data(), fix.second.asm_txt.size()))));
			else
				ds_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, 0, 0, pBuilder->CreateVector(fix.second.asm_txt)));
		}
	}
	for (auto fix : hs_shader_fixes)
	{
		if (fix.second.hlsl_bin.size() > 0)
		{
			hs_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, pBuilder->CreateVector(fix.second.hlsl_bin)));
		}
		else if (fix.second.asm_bin.size() > 0)
		{
			hs_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, pBuilder->CreateVector(fix.second.asm_bin)));
		}
		else if (fix.second.hlsl_txt.size() > 0)
		{
			if (!G->encrypt_entire_gp_file)
				hs_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, 0, pBuilder->CreateVector(EncryptDecryptGP(fix.second.hlsl_txt.data(), fix.second.hlsl_txt.size()))));
			else
				hs_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, 0, pBuilder->CreateVector(fix.second.hlsl_txt)));
		}
		else if (fix.second.asm_txt.size() > 0)
		{
			if (!G->encrypt_entire_gp_file)
				hs_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, 0, 0, pBuilder->CreateVector(EncryptDecryptGP(fix.second.asm_txt.data(), fix.second.asm_txt.size()))));
			else
				hs_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, 0, 0, pBuilder->CreateVector(fix.second.asm_txt)));
		}
	}
	for (auto fix : gs_shader_fixes)
	{
		if (fix.second.hlsl_bin.size() > 0)
		{
			gs_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, pBuilder->CreateVector(fix.second.hlsl_bin)));
		}
		else if (fix.second.asm_bin.size() > 0)
		{
			gs_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, pBuilder->CreateVector(fix.second.asm_bin)));
		}
		else if (fix.second.hlsl_txt.size() > 0)
		{
			if (!G->encrypt_entire_gp_file)
				gs_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, 0, pBuilder->CreateVector(EncryptDecryptGP(fix.second.hlsl_txt.data(), fix.second.hlsl_txt.size()))));
			else
				gs_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, 0, pBuilder->CreateVector(fix.second.hlsl_txt)));
		}
		else if (fix.second.asm_txt.size() > 0)
		{
			if (!G->encrypt_entire_gp_file)
				gs_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, 0, 0, pBuilder->CreateVector(EncryptDecryptGP(fix.second.asm_txt.data(), fix.second.asm_txt.size()))));
			else
				gs_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, 0, 0, pBuilder->CreateVector(fix.second.asm_txt)));
		}
	}
	for (auto fix : cs_shader_fixes)
	{
		if (fix.second.hlsl_bin.size() > 0)
		{
			cs_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, pBuilder->CreateVector(fix.second.hlsl_bin)));
		}
		else if (fix.second.asm_bin.size() > 0)
		{
			cs_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, pBuilder->CreateVector(fix.second.asm_bin)));
		}
		else if (fix.second.hlsl_txt.size() > 0)
		{
			if (!G->encrypt_entire_gp_file)
				cs_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, 0, pBuilder->CreateVector(EncryptDecryptGP(fix.second.hlsl_txt.data(), fix.second.hlsl_txt.size()))));
			else
				cs_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, 0, pBuilder->CreateVector(fix.second.hlsl_txt)));
		}
		else if (fix.second.asm_txt.size() > 0)
		{
			if (!G->encrypt_entire_gp_file)
				cs_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, 0, 0, pBuilder->CreateVector(EncryptDecryptGP(fix.second.asm_txt.data(), fix.second.asm_txt.size()))));
			else
				cs_fixes.emplace_back(Geo11::CreateShaderFix(*pBuilder, fix.first, 0, 0, pBuilder->CreateVector(fix.second.asm_txt)));
		}
	}
	*pShaderFixes = CreateShaderFixes(*pBuilder, pBuilder->CreateVectorOfSortedTables(vs_fixes.data(), vs_fixes.size()), pBuilder->CreateVectorOfSortedTables(ps_fixes.data(), ps_fixes.size()), pBuilder->CreateVectorOfSortedTables(ds_fixes.data(), ds_fixes.size()), pBuilder->CreateVectorOfSortedTables(hs_fixes.data(), hs_fixes.size()), pBuilder->CreateVectorOfSortedTables(gs_fixes.data(), gs_fixes.size()), pBuilder->CreateVectorOfSortedTables(cs_fixes.data(), cs_fixes.size()));

	dwError = GetLastError();
	if (dwError != ERROR_NO_MORE_FILES)
	{
		//DisplayErrorBox(TEXT("FindFirstFile"));
	}

	FindClose(hFind);
	return dwError;
}
struct Cache
{
	flatbuffers::Offset<flatbuffers::Vector<uint8_t>> bin;
	flatbuffers::Offset<flatbuffers::Vector<uint8_t>> dat;
};
bool LoadGameProfileShaderCacheDM(flatbuffers::FlatBufferBuilder* pBuilder, char* name, std::vector<flatbuffers::Offset<Geo11::File>>* pFiles, std::vector<flatbuffers::Offset<Geo11::File>>* pEncryptedFiles, flatbuffers::Offset<Geo11::ShaderCaches>* pShaderCaches)
{

	WIN32_FIND_DATAA ffd;
	LARGE_INTEGER filesize;
	TCHAR szDir[MAX_PATH];
	size_t length_of_arg;
	HANDLE hFind = INVALID_HANDLE_VALUE;
	DWORD dwError = 0;

	char dirpath[MAX_PATH];
	char searchpath[MAX_PATH];
	if (G->BASE_PATH_OVERRIDE[0] != 0)
	{
		char path_override[MAX_PATH];
		wcstombs(path_override, G->BASE_PATH_OVERRIDE, MAX_PATH);
		strcpy_s(dirpath, path_override);
	}
	else
	{
		GetModuleFileNameA(migoto_handle, dirpath, MAX_PATH);
	}
	strrchr(dirpath, '\\')[1] = 0;
	strcat(dirpath, name);
	strcpy_s(searchpath, MAX_PATH, dirpath);
	strcat(searchpath, "\\*");

	hFind = FindFirstFileA(searchpath, &ffd);

	if (INVALID_HANDLE_VALUE == hFind)
	{
		return dwError;
	}

	// List all the files in the directory with some info about them.

	std::unordered_map<UINT64, Cache> vs_shader_cache;
	std::unordered_map<UINT64, Cache> ps_shader_cache;
	std::unordered_map<UINT64, Cache> ds_shader_cache;
	std::unordered_map<UINT64, Cache> hs_shader_cache;
	std::unordered_map<UINT64, Cache> gs_shader_cache;
	std::unordered_map<UINT64, Cache> cs_shader_cache;
	do
	{
		if (strncmp(ffd.cFileName, ".", 1) && strncmp(ffd.cFileName, "..", 2))
		{
			if (ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
			{
				_tprintf(TEXT("  %s   <DIR>\n"), ffd.cFileName);
				char folderPath[MAX_PATH];
				strcpy_s(folderPath, name);
				strcat(folderPath, "\\");
				strcat(folderPath, ffd.cFileName);
				LoadGameProfileDirectory(pBuilder, folderPath, pFiles, pEncryptedFiles);
			}
			else
			{
				filesize.LowPart = ffd.nFileSizeLow;
				filesize.HighPart = ffd.nFileSizeHigh;
				_tprintf(TEXT("  %s   %ld bytes\n"), ffd.cFileName, filesize.QuadPart);
				std::vector<uint8_t> data;
				if (LoadGameProfileFile(dirpath, ffd.cFileName, &data))
				{
					size_t length = strlen(ffd.cFileName);
					int ret;
					UINT64 shader_hash;
					char shader_type[MAX_PATH];
					char ext[MAX_PATH];
					ret = sscanf_s(ffd.cFileName, "%016llx-%[^'_']_regex.%s\n", &shader_hash, shader_type, _countof(shader_type), ext, _countof(ext));
					if (ret == 3)
					{
						std::unordered_map<UINT64, Cache>* pShaderCache = nullptr;
						switch (shader_type[0])
						{
						case 'v':
							pShaderCache = &vs_shader_cache;
							break;
						case 'p':
							pShaderCache = &ps_shader_cache;
							break;
						case 'h':
							pShaderCache = &hs_shader_cache;
							break;
						case 'd':
							pShaderCache = &ds_shader_cache;
							break;
						case 'g':
							pShaderCache = &gs_shader_cache;
							break;
						case 'c':
							pShaderCache = &cs_shader_cache;
							break;

						}
						if (pShaderCache)
						{
							if (strcmp(ext, "bin") == 0)
								(*pShaderCache)[shader_hash].bin = G->GP.builderSC.CreateVector(data);
							else if (strcmp(ext, "dat") == 0) 
								(*pShaderCache)[shader_hash].dat = G->GP.builderSC.CreateVector(data);
						}
					}else
					{
						char filePath[MAX_PATH];
						strcpy_s(filePath, name);
						strcat(filePath, "\\");
						strcat(filePath, ffd.cFileName);
						char* ext = strrchr(ffd.cFileName, '.');
						auto name = pBuilder->CreateString(filePath);
						if (ext && strcmp(ext, ".ini") == 0)
							data.emplace_back('\0');
						if (!G->encrypt_entire_gp_file && ext && (strcmp(ext, ".ini") == 0 || strcmp(ext, ".txt") == 0 || strcmp(ext, ".hlsl") == 0)) {
							auto fileData = pBuilder->CreateVector(EncryptDecryptGP(data.data(), data.size()));
							auto file = Geo11::CreateFile(*pBuilder, name, fileData);
							pEncryptedFiles->emplace_back(file);
							G->GP.GPDecryptedFiles[filePath] = data;
						}
						else
						{
							auto fileData = pBuilder->CreateVector(data);
							auto file = Geo11::CreateFile(*pBuilder, name, fileData);
							pFiles->emplace_back(file);
						}
					}
				}
			}
		}
	} while (FindNextFileA(hFind, &ffd) != 0);

	std::vector<flatbuffers::Offset<Geo11::ShaderCache>> vs_cache;
	std::vector<flatbuffers::Offset<Geo11::ShaderCache>> ps_cache;
	std::vector<flatbuffers::Offset<Geo11::ShaderCache>> ds_cache;
	std::vector<flatbuffers::Offset<Geo11::ShaderCache>> hs_cache;
	std::vector<flatbuffers::Offset<Geo11::ShaderCache>> gs_cache;
	std::vector<flatbuffers::Offset<Geo11::ShaderCache>> cs_cache;
	std::vector<uint8_t> empty_data;
	bool has_cache = false;
	for (auto cache : vs_shader_cache)
	{
		has_cache = true;
		if (cache.second.dat.IsNull())
			cache.second.dat = G->GP.builderSC.CreateVector(empty_data);
		if (cache.second.bin.IsNull())
			cache.second.bin = G->GP.builderSC.CreateVector(empty_data);
		vs_cache.emplace_back(Geo11::CreateShaderCache(G->GP.builderSC, cache.first, cache.second.dat, cache.second.bin));
	}
	for (auto cache : ps_shader_cache)
	{
		has_cache = true;
		if (cache.second.dat.IsNull())
			cache.second.dat = G->GP.builderSC.CreateVector(empty_data);
		if (cache.second.bin.IsNull())
			cache.second.bin = G->GP.builderSC.CreateVector(empty_data);
		ps_cache.emplace_back(Geo11::CreateShaderCache(G->GP.builderSC, cache.first, cache.second.dat, cache.second.bin));
	}
	for (auto cache : ds_shader_cache)
	{
		has_cache = true;
		if (cache.second.dat.IsNull())
			cache.second.dat = G->GP.builderSC.CreateVector(empty_data);
		if (cache.second.bin.IsNull())
			cache.second.bin = G->GP.builderSC.CreateVector(empty_data);
		ds_cache.emplace_back(Geo11::CreateShaderCache(G->GP.builderSC, cache.first, cache.second.dat, cache.second.bin));
	}
	for (auto cache : hs_shader_cache)
	{
		has_cache = true;
		if (cache.second.dat.IsNull())
			cache.second.dat = G->GP.builderSC.CreateVector(empty_data);
		if (cache.second.bin.IsNull())
			cache.second.bin = G->GP.builderSC.CreateVector(empty_data);
		hs_cache.emplace_back(Geo11::CreateShaderCache(G->GP.builderSC, cache.first, cache.second.dat, cache.second.bin));
	}
	for (auto cache : gs_shader_cache)
	{
		has_cache = true;
		if (cache.second.dat.IsNull())
			cache.second.dat = G->GP.builderSC.CreateVector(empty_data);
		if (cache.second.bin.IsNull())
			cache.second.bin = G->GP.builderSC.CreateVector(empty_data);
		gs_cache.emplace_back(Geo11::CreateShaderCache(G->GP.builderSC, cache.first, cache.second.dat, cache.second.bin));
	}
	for (auto cache : cs_shader_cache)
	{
		has_cache = true;
		if (cache.second.dat.IsNull())
			cache.second.dat = G->GP.builderSC.CreateVector(empty_data);
		if (cache.second.bin.IsNull())
			cache.second.bin = G->GP.builderSC.CreateVector(empty_data);
		cs_cache.emplace_back(Geo11::CreateShaderCache(G->GP.builderSC, cache.first, cache.second.dat, cache.second.bin));
	}
	if (has_cache)
		*pShaderCaches = CreateShaderCaches(G->GP.builderSC, G->GP.builderSC.CreateVectorOfSortedTables(vs_cache.data(), vs_cache.size()), G->GP.builderSC.CreateVectorOfSortedTables(ps_cache.data(), ps_cache.size()), G->GP.builderSC.CreateVectorOfSortedTables(ds_cache.data(), ds_cache.size()), G->GP.builderSC.CreateVectorOfSortedTables(hs_cache.data(), hs_cache.size()), G->GP.builderSC.CreateVectorOfSortedTables(gs_cache.data(), gs_cache.size()), G->GP.builderSC.CreateVectorOfSortedTables(cs_cache.data(), cs_cache.size()));

	dwError = GetLastError();
	if (dwError != ERROR_NO_MORE_FILES)
	{
		//DisplayErrorBox(TEXT("FindFirstFile"));
	}

	FindClose(hFind);
	return dwError;
}
bool LoadGameProfileShaderCache(flatbuffers::FlatBufferBuilder* pBuilder, char* name, std::vector<flatbuffers::Offset<Geo11::File>>* pFiles, std::vector<flatbuffers::Offset<Geo11::File>>* pEncryptedFiles)
{

	WIN32_FIND_DATAA ffd;
	LARGE_INTEGER filesize;
	TCHAR szDir[MAX_PATH];
	size_t length_of_arg;
	HANDLE hFind = INVALID_HANDLE_VALUE;
	DWORD dwError = 0;

	char dirpath[MAX_PATH];
	char searchpath[MAX_PATH];
	if (G->BASE_PATH_OVERRIDE[0] != 0)
	{
		char path_override[MAX_PATH];
		wcstombs(path_override, G->BASE_PATH_OVERRIDE, MAX_PATH);
		strcpy_s(dirpath, path_override);
	}
	else
	{
		GetModuleFileNameA(migoto_handle, dirpath, MAX_PATH);
	}
	strrchr(dirpath, '\\')[1] = 0;
	strcat(dirpath, name);
	strcpy_s(searchpath, MAX_PATH, dirpath);
	strcat(searchpath, "\\*");

	hFind = FindFirstFileA(searchpath, &ffd);

	if (INVALID_HANDLE_VALUE == hFind)
	{
		return dwError;
	}

	// List all the files in the directory with some info about them.

	do
	{
		if (strncmp(ffd.cFileName, ".", 1) && strncmp(ffd.cFileName, "..", 2))
		{
			if (ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
			{
				_tprintf(TEXT("  %s   <DIR>\n"), ffd.cFileName);
				char folderPath[MAX_PATH];
				strcpy_s(folderPath, name);
				strcat(folderPath, "\\");
				strcat(folderPath, ffd.cFileName);
				LoadGameProfileDirectory(pBuilder, folderPath, pFiles, pEncryptedFiles);
			}
			else
			{
				filesize.LowPart = ffd.nFileSizeLow;
				filesize.HighPart = ffd.nFileSizeHigh;
				_tprintf(TEXT("  %s   %ld bytes\n"), ffd.cFileName, filesize.QuadPart);
				std::vector<uint8_t> data;
				if (LoadGameProfileFile(dirpath, ffd.cFileName, &data))
				{
					size_t length = strlen(ffd.cFileName);
					int ret;
					UINT64 shader_hash;
					char shader_type[MAX_PATH];
					char ext[MAX_PATH];
					ret = sscanf_s(ffd.cFileName, "%016llx-%[^'_']_regex.%s\n", &shader_hash, shader_type, _countof(shader_type), ext, _countof(ext));
					if (ret == 3)
					{
			
					}
					else
					{
						char filePath[MAX_PATH];
						strcpy_s(filePath, name);
						strcat(filePath, "\\");
						strcat(filePath, ffd.cFileName);
						char* ext = strrchr(ffd.cFileName, '.');
						auto name = pBuilder->CreateString(filePath);
						if (ext && strcmp(ext, ".ini") == 0)
							data.emplace_back('\0');
						if (!G->encrypt_entire_gp_file && ext && (strcmp(ext, ".ini") == 0 || strcmp(ext, ".txt") == 0 || strcmp(ext, ".hlsl") == 0)) {
							auto fileData = pBuilder->CreateVector(EncryptDecryptGP(data.data(), data.size()));
							auto file = Geo11::CreateFile(*pBuilder, name, fileData);
							pEncryptedFiles->emplace_back(file);
							G->GP.GPDecryptedFiles[filePath] = data;
						}
						else
						{
							auto fileData = pBuilder->CreateVector(data);
							auto file = Geo11::CreateFile(*pBuilder, name, fileData);
							pFiles->emplace_back(file);
						} 
					}
				}
			}
		}
	} while (FindNextFileA(hFind, &ffd) != 0);

	dwError = GetLastError();
	if (dwError != ERROR_NO_MORE_FILES)
	{
		//DisplayErrorBox(TEXT("FindFirstFile"));
	}

	FindClose(hFind);
	return dwError;
}
static const Geo11::GameProfile* gameProfile = nullptr;
static const Geo11Local::ShaderFixes* gameProfileLocalSF = nullptr;
static const Geo11::ShaderCaches* gameProfileSC = nullptr;
static const Geo11Local::UserConfig* gameProfileLocalUC = nullptr;
bool GameProfile()
{
	if (LoadGameProfile(gameProfile))
	{
		if (LoadGameProfileLocalSF(gameProfileLocalSF))
		{

		}
		if (LoadGameProfileSC(gameProfileSC))
		{

		}
		if (LoadGameProfileLocalUC(gameProfileLocalUC))
		{

		}
		G->InitGP(gameProfile, gameProfileLocalSF, gameProfileSC, gameProfileLocalUC);
		if (!G->encrypt_entire_gp_file)
		{
			const Geo11::File* file = nullptr;
			for (int i = 0; i < gameProfile->encrypted_files()->size(); i++)
			{
				file = gameProfile->encrypted_files()->Get(i);
				G->GP.GPDecryptedFiles[file->name()->c_str()] = EncryptDecryptGP(file->bytes()->data(), file->bytes()->size());
			}
			G->GP.GPDecryptedD3DXini = EncryptDecryptGP(G->GP.GP->d3dx()->data(), G->GP.GP->d3dx()->size());
			G->GP.GPDecryptedD3DXDMini = EncryptDecryptGP(G->GP.GP->d3dxdm()->data(), G->GP.GP->d3dxdm()->size());

		}
		return true;
	}
	return false;
}

bool CreateGameProfile()
{
	std::vector<flatbuffers::Offset<Geo11::File>> files;
	std::vector<flatbuffers::Offset<Geo11::File>> encrypted_files;
	flatbuffers::Offset<Geo11::ShaderFixes> shaderFixes;
	flatbuffers::Offset<Geo11::ShaderFixes> shaderFixesDM;
	flatbuffers::Offset<Geo11::ShaderCaches> shaderCacheDM;

	char SFPath[MAX_PATH];
	char SFDMPath[MAX_PATH];
	char SCPath[MAX_PATH];
	char SCDMPath[MAX_PATH];
	wcstombs(SFPath, G->SHADERFIXES_SUFFIX, MAX_PATH);
	wcstombs(SCPath, G->SHADERCACHE_SUFFIX, MAX_PATH);
	wcstombs(SFDMPath, G->SHADERFIXESDM_SUFFIX, MAX_PATH);
	wcstombs(SCDMPath, G->SHADERCACHEDM_SUFFIX, MAX_PATH);
	if (LoadGameProfileShaderFixes(&G->GP.builder, SFPath, &files, &encrypted_files, &shaderFixes))
	{

	}
	if (LoadGameProfileShaderFixes(&G->GP.builder, SFDMPath, &files, &encrypted_files, &shaderFixesDM))
	{

	}
	if (LoadGameProfileShaderCache(&G->GP.builder, SCPath, &files, &encrypted_files))
	{

	}
	if (LoadGameProfileShaderCacheDM(&G->GP.builder, SCDMPath, &files, &encrypted_files, &shaderCacheDM))
	{
		
	}

	char dirpath[MAX_PATH];
	if (G->BASE_PATH_OVERRIDE[0] != 0)
	{
		char path_override[MAX_PATH];
		wcstombs(path_override, G->BASE_PATH_OVERRIDE, MAX_PATH);
		strcpy_s(dirpath, path_override);
	}
	else
	{
		GetModuleFileNameA(migoto_handle, dirpath, MAX_PATH);
	}
	strrchr(dirpath, '\\')[1] = 0;
	strrchr(dirpath, '\\')[0] = 0;
	std::vector<uint8_t> d3dxini;
	if (LoadGameProfileFile(dirpath, "d3dx.ini", &d3dxini))
	{
		d3dxini.emplace_back('\0');
	}
	std::vector<uint8_t> d3dxdmini;
	if (LoadGameProfileFile(dirpath, "d3dxdm.ini", &d3dxdmini))
	{
		d3dxdmini.emplace_back('\0');
	}

	std::vector<uint8_t> d3dxuser;
	if (LoadGameProfileFile(dirpath, "d3dx_user.ini", &d3dxuser) && d3dxuser.size() > 0)
	{
		d3dxuser.emplace_back('\0');
	}
	flatbuffers::Offset <Geo11::GameProfile> gp;
	if (!G->encrypt_entire_gp_file)
		gp = Geo11::CreateGameProfile(G->GP.builder, shaderFixes, shaderFixesDM, G->GP.builder.CreateVectorOfSortedTables(files.data(), files.size()), G->GP.builder.CreateVector(encrypted_files.data(), encrypted_files.size()), G->GP.builder.CreateVector(EncryptDecryptGP(d3dxini.data(), d3dxini.size())), G->GP.builder.CreateVector(EncryptDecryptGP(d3dxdmini.data(), d3dxdmini.size())), G->GP.builder.CreateVector(d3dxuser));
	else
		gp = Geo11::CreateGameProfile(G->GP.builder, shaderFixes, shaderFixesDM,  G->GP.builder.CreateVectorOfSortedTables(files.data(), files.size()), G->GP.builder.CreateVector(encrypted_files.data(), encrypted_files.size()), G->GP.builder.CreateVector(d3dxini), G->GP.builder.CreateVector(d3dxdmini), G->GP.builder.CreateVector(d3dxuser));
	G->GP.builder.Finish(gp);
	gameProfile = Geo11::GetGameProfile(G->GP.builder.GetBufferPointer());

	if (!shaderCacheDM.IsNull()) {
		G->GP.builderSC.Finish(shaderCacheDM);
		gameProfileSC = Geo11::GetShaderCaches(G->GP.builderSC.GetBufferPointer());

		wchar_t path[MAX_PATH];
		FILE* fw;
		if (G->BASE_PATH_OVERRIDE[0] != 0)
		{
			wcscpy_s(path, G->BASE_PATH_OVERRIDE);
			wcscat(path, L"LocalSC.gp");
		}
		else {
			GetModuleFileName(GetModuleHandle(NULL), path, MAX_PATH);
			wcsrchr(path, L'\\')[1] = 0;
			wcscat(path, L"LocalSC.gp");
		}
		wfopen_ensuring_access(&fw, path, L"wb");
		if (fw)
		{
			LogInfoW(L"    storing fix package to %s\n", path);
			if (!G->encrypt_entire_gp_file)
				fwrite((char*)G->GP.builderSC.GetBufferPointer(), 1, G->GP.builderSC.GetSize(), fw);
			else {
				std::vector<uint8_t> encrypted = EncryptDecryptGP(G->GP.builderSC.GetBufferPointer(), G->GP.builderSC.GetSize());
				fwrite((char*)encrypted.data(), 1, encrypted.size(), fw);
			}
			fclose(fw);
		}
		else
		{
			LogInfoW(L"    error storing fix package to %s\n", path);
		}
	}

	G->InitGP(gameProfile, gameProfileLocalSF, gameProfileSC, gameProfileLocalUC);

	wchar_t path[MAX_PATH];
	FILE* fw;
	if (G->BASE_PATH_OVERRIDE[0] != 0)
	{
		wcscpy_s(path, G->BASE_PATH_OVERRIDE);
		if (!G->encrypt_entire_gp_file)
			wcscat(path, L"Main.gp");
		else
			wcscat(path, L"Main_e.gp");
	}
	else {
		GetModuleFileName(GetModuleHandle(NULL), path, MAX_PATH);
		wcsrchr(path, L'\\')[1] = 0;
		if (!G->encrypt_entire_gp_file)
			wcscat(path, L"Main.gp");
		else
			wcscat(path, L"Main_e.gp");
	}
	wfopen_ensuring_access(&fw, path, L"wb");
	if (fw)
	{
		LogInfoW(L"    storing fix package to %s\n", path);
		if (!G->encrypt_entire_gp_file)
			fwrite((char*)G->GP.builder.GetBufferPointer(), 1, G->GP.builder.GetSize(), fw);
		else {
			std::vector<uint8_t> encrypted = EncryptDecryptGP(G->GP.builder.GetBufferPointer(), G->GP.builder.GetSize());
			fwrite((char*)encrypted.data(), 1, encrypted.size(), fw);
		}
		fclose(fw);
	}
	else
	{
		LogInfoW(L"    error storing fix package to %s\n", path);
	}
	return true;
}
void globals_from_profile()
{
	if (G->gForceStereo == 2) {
		update_globals_from_profile_flags();
		if (G->gDirectMode == DirectMode::Spatial_Labs)
		{
			G->dm_separation = G->osd_depth;
			G->dm_actual_separation = G->osd_depth;
			float delta = (G->osd_popout - G->osd_popout_base);
			G->dm_actual_convergence = G->dm_convergence * (delta == 0.0f ? 1.0f : (pow((delta > 0 ? G->popout_conv_step_up_multi : G->popout_conv_step_down_multi), abs(delta))));
		}
		else {
			G->dm_actual_separation = G->dm_separation;
			G->dm_actual_convergence = G->dm_convergence;
		}

		G->dm_prev_convergence = G->dm_actual_convergence;
		G->dm_prev_final_separation = G->dm_actual_separation * 0.01 * G->dm_eye_separation;

		G->dm_convergence_persisted = G->dm_convergence;
		G->dm_separation_persisted = G->dm_separation;
	}
}