#pragma once

#include <Windows.h>
#include <d3d11_1.h>
#include <dxgi1_2.h>
#include <vector>
#include <unordered_map>

void InitD311();
void DestroyDLL();

void NvAPIOverride();
void ActiveEyePtr(int* activeEyePtr);
bool FakeDirectMode();
extern std::unordered_map<HMONITOR, std::pair<UINT, std::pair<IDXGIOutput*, IDXGIAdapter*>>> monitors;
extern IDXGIOutput* outputGame;
extern IDXGIOutput* outputOverride;
extern IDXGIAdapter* adapterOverride;
void OutputTarget(HWND outputWindow, IDXGIAdapter* pAdapter);
IDXGIOutput* NearestOutputFromRect(int left, int top, int width, int height);
HMONITOR NearestMonitorFromRect(int left, int top, int width, int height);
IDXGIOutput* NearestOutputFromRect(RECT rect);
HMONITOR NearestMonitorFromRect(RECT rect);
extern bool imgui_init;
void ImguiInit(ID3D11Device1* pOrigDevice, ID3D11DeviceContext1* pOrigContext);
void ImguiDeinit();
struct MoveBetweenMonitorsKeyCodes {
	int moveLeftKeyCode;
	int moveRightKeyCode;
	std::vector<int> modifiers;
	MoveBetweenMonitorsKeyCodes() : modifiers{ VK_LWIN, VK_SHIFT }, moveLeftKeyCode{ VK_LEFT }, moveRightKeyCode{ VK_RIGHT } {}
};
extern MoveBetweenMonitorsKeyCodes moveBetweenMonitorKeyCodes;
void ShowDebugInfo(ID3D11Device *origDevice);

extern "C" HMODULE (__stdcall *fnOrigLoadLibraryExW)(
	_In_       LPCWSTR lpLibFileName,
	_Reserved_ HANDLE  hFile,
	_In_       DWORD   dwFlags
	);

extern "C" HMODULE __stdcall Hooked_LoadLibraryExW(_In_ LPCWSTR lpLibFileName, _Reserved_ HANDLE hFile, _In_ DWORD dwFlags);

extern "C" HMODULE(__stdcall *fnOrigLoadLibraryExA)(
	_In_       LPCSTR lpLibFileName,
	_Reserved_ HANDLE  hFile,
	_In_       DWORD   dwFlags
	);

extern "C" HMODULE __stdcall Hooked_LoadLibraryExA(_In_ LPCSTR lpLibFileName, _Reserved_ HANDLE hFile, _In_ DWORD dwFlags);

extern "C" HMODULE(__stdcall *fnOrigLoadLibraryA)(
	_In_       LPCSTR lpLibFileName
	);

extern "C" HMODULE __stdcall Hooked_LoadLibraryA(_In_ LPCSTR lpLibFileName);

extern "C" HMODULE(__stdcall *fnOrigLoadLibraryW)(
	_In_       LPCWSTR lpLibFileName
	);

extern "C" HMODULE __stdcall Hooked_LoadLibraryW(_In_ LPCWSTR lpLibFileName);

struct EOS_Platform_RTCOptions {
	/** API Version: Set this to EOS_PLATFORM_RTCOPTIONS_API_LATEST. */
	int ApiVersion;
	/**
	 * This field is for platform specific initialization if any.
	 *
	 * If provided then the structure will be located in <System>/eos_<System>.h.
	 * The structure will be named EOS_<System>_RTCOptions.
	 */
	void* PlatformSpecificOptions;
};
struct EOS_Platform_ClientCredentials {
	/** Client ID of the service permissions entry. Set to NULL if no service permissions are used. */
	const char* ClientId;
	/** Client secret for accessing the set of permissions. Set to NULL if no service permissions are used. */
	const char* ClientSecret;
};
typedef int EOS_Bool;
struct EOS_Platform_Options
{
	/** API Version: Set this to EOS_PLATFORM_OPTIONS_API_LATEST. */
	int ApiVersion;
	/** A reserved field that should always be nulled. */
	void* Reserved;
	/** The product ID for the running application, found on the dev portal */
	const char* ProductId;
	/** The sandbox ID for the running application, found on the dev portal */
	const char* SandboxId;
	/** Set of service permissions associated with the running application */
	EOS_Platform_ClientCredentials ClientCredentials;
	/** Set this to EOS_FALSE if the application is running as a client with a local user, otherwise set to EOS_TRUE (e.g. for a dedicated game server) */
	EOS_Bool bIsServer;
	/** Used by Player Data Storage and Title Storage. Must be null initialized if unused. 256-bit Encryption Key for file encryption in hexadecimal format (64 hex chars)*/
	const char* EncryptionKey;
	/** The override country code to use for the logged in user. (EOS_COUNTRYCODE_MAX_LENGTH)*/
	const char* OverrideCountryCode;
	/** The override locale code to use for the logged in user. This follows ISO 639. (EOS_LOCALECODE_MAX_LENGTH)*/
	const char* OverrideLocaleCode;
	/** The deployment ID for the running application, found on the dev portal */
	const char* DeploymentId;
	/** Platform creation flags, e.g. EOS_PF_LOADING_IN_EDITOR. This is a bitwise-or union of the defined flags. */
	UINT Flags;
	/** Used by Player Data Storage and Title Storage. Must be null initialized if unused. Cache directory path. Absolute path to the folder that is going to be used for caching temporary data. The path is created if it's missing. */
	const char* CacheDirectory;
	/**
	 * A budget, measured in milliseconds, for EOS_Platform_Tick to do its work. When the budget is met or exceeded (or if no work is available), EOS_Platform_Tick will return.
	 * This allows your game to amortize the cost of SDK work across multiple frames in the event that a lot of work is queued for processing.
	 * Zero is interpreted as "perform all available work".
	 */
	UINT TickBudgetInMilliseconds;
	/** RTC options. Setting to NULL will disable RTC features (e.g. voice) */
	const EOS_Platform_RTCOptions* RTCOptions;
	/**
	 * A handle that contains all the options for setting up integrated platforms.
	 * When set to NULL, the default integrated platform behavior for the host platform will be used.
	 */
	 //EOS_HIntegratedPlatformOptionsContainer IntegratedPlatformOptionsContainerHandle;
	DWORD_PTR* IntegratedPlatformOptionsContainerHandle;
};
#define EOS_PF_DISABLE_OVERLAY					0x00002
typedef DWORD_PTR*(__stdcall* EOSPlatformCreate)(const EOS_Platform_Options* Options);
extern "C" EOSPlatformCreate fnEOSPlatformCreate;

extern "C" DWORD_PTR* __stdcall Hooked_EOS_Platform_Create(const EOS_Platform_Options * Options);

typedef BOOL(WINAPI *isSandBoxStereoEnabled_Type)();
typedef void (WINAPI *CheckCompatibility_Type)(DWORD_PTR arg_0);
typedef BOOL (WINAPI *IsMonitorPoweredOff_Type)();
typedef BOOL (WINAPI *StereoAllowed_Type)();
typedef void (WINAPI *checkAndDisableMSStereo_Type)();
typedef BOOL (WINAPI *isAdapterQuadro_Type)();
typedef BOOL(WINAPI *isCardCompatible_Type)();
typedef BOOL(WINAPI *isDisplayQualified_Type)();
typedef BOOL(WINAPI *isForceModeEnumerationRequired_Type)();
typedef BOOL(WINAPI *isStereoObjInitialized_Type)();

typedef void (WINAPI *GetAutoStereoInterface_Type)();
typedef void (WINAPI *GetSVCInterface_Type)();
typedef void (WINAPI *RefreshStereoForEDIDRead_Type)();
typedef void (WINAPI *StereoObjFactory_Type)();
typedef void (WINAPI *StereoObjFactory1_Type)();
typedef void (WINAPI *getAegisDTLicense_Type)();
typedef void (WINAPI *getLastActiveWindowHandle_Type)(DWORD_PTR arg_0, DWORD_PTR arg_4, DWORD_PTR arg_8, DWORD_PTR arg_C);
typedef void (WINAPI *getSandBoxStereoDefaultProfile_Type)(DWORD_PTR arg_0, DWORD_PTR arg_4, DWORD_PTR arg_8);
typedef void (WINAPI *getSandBoxStereoMode_Type)(DWORD_PTR arg_0);

typedef void (WINAPI *setDWMSyncWar_Type)(BYTE arg_0);
typedef void (WINAPI *setMode_Type)(DWORD_PTR arg_0, DWORD_PTR arg_4);
typedef void (WINAPI *syncMSNVStereo_Type)();

typedef void (WINAPI *StereoSvcInterfaceFactory_Type)();

//extern "C" HMODULE __stdcall Hooked_LoadLibraryW(_In_ LPCWSTR lpLibFileName);
extern isSandBoxStereoEnabled_Type fnisSandBoxStereoEnabled;

extern CheckCompatibility_Type fnCheckCompatibility;
extern IsMonitorPoweredOff_Type fnIsMonitorPoweredOff;
extern StereoAllowed_Type fnStereoAllowed;
extern IsMonitorPoweredOff_Type fnisSandBoxStereoEnabled;
extern checkAndDisableMSStereo_Type fncheckAndDisableMSStereo;
extern isAdapterQuadro_Type fnisAdapterQuadro;
extern isCardCompatible_Type fnisCardCompatible;

extern isDisplayQualified_Type fnisDisplayQualified;
extern isForceModeEnumerationRequired_Type fnisForceModeEnumerationRequired;
extern isAdapterQuadro_Type fnisAdapterQuadro;
extern isStereoObjInitialized_Type fnisStereoObjInitialized;

extern GetAutoStereoInterface_Type fnGetAutoStereoInterface;
extern GetSVCInterface_Type fnGetSVCInterface;
extern RefreshStereoForEDIDRead_Type fnRefreshStereoForEDIDRead;
extern StereoObjFactory_Type fnStereoObjFactory;
extern StereoObjFactory1_Type fnStereoObjFactory1;
extern getAegisDTLicense_Type fngetAegisDTLicense;
extern getLastActiveWindowHandle_Type fngetLastActiveWindowHandle;
extern getSandBoxStereoDefaultProfile_Type fngetSandBoxStereoDefaultProfile;
extern getSandBoxStereoMode_Type fngetSandBoxStereoMode;

extern setDWMSyncWar_Type fnsetDWMSyncWar;
extern setMode_Type fnsetMode;
extern syncMSNVStereo_Type fnsyncMSNVStereo;

extern StereoSvcInterfaceFactory_Type fnStereoSvcInterfaceFactory;

bool heuristic_could_be_possible_resolution(unsigned width, unsigned height);

// These are moved up to the header file so we can call them from elsewhere.
// We can't include d3d11.lib as a linker connection, because we are reimplementing
// all those routines, and thus get duplicate symbols.

extern "C" PFN_D3D11_CREATE_DEVICE _D3D11CreateDevice;
extern "C" PFN_D3D11_CREATE_DEVICE_AND_SWAP_CHAIN _D3D11CreateDeviceAndSwapChain;

#ifdef NTDDI_WIN10
// 11On12 requires Win 10 SDK
#include <d3d11on12.h>

extern "C" PFN_D3D11ON12_CREATE_DEVICE _D3D11On12CreateDevice;
#endif

bool GameProfile();
bool CreateGameProfile();
std::vector<uint8_t> EncryptDecryptGP(const uint8_t* input, uint32_t size);

void globals_from_profile();