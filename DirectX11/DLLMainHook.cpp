#include "DLLMainHook.h"

#include "HookedDXGI.h"
#include "D3D11Wrapper.h"
#include "util_min.h"
#include "globals.h"
//#include "OldNvAPI.h"
#include "IniHandler.h"
#include "ThreadPool.h"
HINSTANCE migoto_handle;

// ----------------------------------------------------------------------------
// Add in Deviare in-proc for hooking system traps using a Detours approach.  We need access to the
// LoadLibrary call to fix the problem of nvapi.dll bypassing our local patches to the d3d11, when
// it does GetSystemDirectory to get System32, and directly access ..\System32\d3d11.dll
// If we get a failure, we'll just log it, it's not fatal.
//
// Pretty sure this is safe at DLLMain, because we are only accessing kernel32 stuff which is sure
// to be loaded.
//
// It's important to note this will be called from DLLMain, where there are a
// lot of restrictions on what can be called here.  Avoid everything possible.
// Anything that might change the load order of the dlls will make it crash or hang.
//
// Specifically- we cannot legally call LoadLibrary here.
// For libraries we need at DLLMain load time, they need to be linked to the
// d3d11.dll directly using the appropriate .lib file.
// ----------------------------------------------------------------------------


// Used for other hooking. extern in the .h file.
// Only one instance of CNktHookLib is allowed for a given process.
// Automatically instantiated by C++
CNktHookLib cHookMgr;

// ----------------------------------------------------------------------------
// Use this logging when at DLLMain which is too early to do anything with the file system.
#if _DEBUG
bool bLog = true;
#else
bool bLog = false;
#endif

// Special logging for this strange moment at runtime.
// We cannot log to our normal file, because this is too early, in DLLMain.
// Nektra provides a safe log though, so we will use this when debugging.

static void LogHooking(char *fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);

	if (bLog)
		NktHookLibHelpers::DebugVPrint(fmt, ap);

	va_end(ap);
}


// ----------------------------------------------------------------------------
static HRESULT InstallHookDLLMain(LPCWSTR moduleName, char *func, void **trampoline, void *hook)
{
	HINSTANCE module;
	SIZE_T hook_id;
	DWORD dwOsErr;
	void *fnOrig;

	module = NktHookLibHelpers::GetModuleBaseAddress(moduleName);
	if (module == NULL)
	{
		LogHooking("*** Failed to GetModuleBaseAddress for %s\n", moduleName);
		return E_FAIL;
	}

	fnOrig = NktHookLibHelpers::GetProcedureAddress(module, func);
	if (fnOrig == NULL) {
		LogHooking("*** Failed to get address of %s\n", func);
return E_FAIL;
	}

	dwOsErr = cHookMgr.Hook(&hook_id, trampoline, fnOrig, hook);
	if (dwOsErr != ERROR_SUCCESS) {
		LogHooking("*** Failed to hook %s: 0x%x\n", func, dwOsErr);
		return E_FAIL;
	}

	return NOERROR;
}


// ----------------------------------------------------------------------------
// Only ExW version for now, used by nvapi.
// Safe: Kernel32.dll known to be linked directly to our d3d11.dll

//typedef void (WINAPI *StereoSvcInterfaceFactory_Type)();

isSandBoxStereoEnabled_Type fnisSandBoxStereoEnabled;
CheckCompatibility_Type fnCheckCompatibility;
IsMonitorPoweredOff_Type fnIsMonitorPoweredOff;
StereoAllowed_Type fnStereoAllowed;
//isSandBoxStereoEnabled_Type fnisSandBoxStereoEnabled;
checkAndDisableMSStereo_Type fncheckAndDisableMSStereo;
isAdapterQuadro_Type fnisAdapterQuadro;
isCardCompatible_Type fnisCardCompatible;

isDisplayQualified_Type fnisDisplayQualified;
isForceModeEnumerationRequired_Type fnisForceModeEnumerationRequired;
//isAdapterQuadro_Type fnisAdapterQuadro;
isStereoObjInitialized_Type fnisStereoObjInitialized;

GetAutoStereoInterface_Type fnGetAutoStereoInterface;
GetSVCInterface_Type fnGetSVCInterface;
RefreshStereoForEDIDRead_Type fnRefreshStereoForEDIDRead;
StereoObjFactory_Type fnStereoObjFactory;
StereoObjFactory1_Type fnStereoObjFactory1;
getAegisDTLicense_Type fngetAegisDTLicense;
getLastActiveWindowHandle_Type fngetLastActiveWindowHandle;
getSandBoxStereoDefaultProfile_Type fngetSandBoxStereoDefaultProfile;
getSandBoxStereoMode_Type fngetSandBoxStereoMode;

setDWMSyncWar_Type fnsetDWMSyncWar;
setMode_Type fnsetMode;
syncMSNVStereo_Type fnsyncMSNVStereo;

StereoSvcInterfaceFactory_Type fnStereoSvcInterfaceFactory;
void WINAPI Hooked_StereoSvcInterfaceFactory()
{
	(*fnStereoSvcInterfaceFactory)();
}

BOOL WINAPI Hooked_isSandBoxStereoEnabled()
{
	BOOL orig = (*fnisSandBoxStereoEnabled)();
	return orig;
}
void WINAPI Hooked_CheckCompatibility(DWORD_PTR arg_0)
{
	(*fnCheckCompatibility)(arg_0);
}
BOOL WINAPI Hooked_IsMonitorPoweredOff()
{
	BOOL orig = (*fnIsMonitorPoweredOff)();
	return orig;
}
BOOL WINAPI Hooked_StereoAllowed()
{
	BOOL orig = (*fnStereoAllowed)();
	return orig;
}
void WINAPI Hooked_checkAndDisableMSStereo()
{
	(*fncheckAndDisableMSStereo)();
}
BOOL WINAPI Hooked_isAdapterQuadro()
{
	BOOL orig = (*fnisAdapterQuadro)();
	return orig;
}
BOOL WINAPI Hooked_isCardCompatible()
{
	BOOL orig = (*fnisCardCompatible)();
	return orig;
}
BOOL WINAPI Hooked_isDisplayQualified()
{
	BOOL orig = (*fnisDisplayQualified)();
	return orig;
}
BOOL WINAPI Hooked_isForceModeEnumerationRequired()
{
	BOOL orig = (*fnisForceModeEnumerationRequired)();
	return orig;
}
BOOL WINAPI Hooked_isStereoObjInitialized()
{
	BOOL orig = (*fnisStereoObjInitialized)();
	return orig;
}
void WINAPI Hooked_GetAutoStereoInterface()
{
	(*fnGetAutoStereoInterface)();
}
void WINAPI Hooked_GetSVCInterface()
{
	(*fnGetSVCInterface)();
}
void WINAPI Hooked_RefreshStereoForEDIDRead()
{
	(*fnRefreshStereoForEDIDRead)();
}
void WINAPI Hooked_StereoObjFactory()
{
	(*fnStereoObjFactory)();
}
void WINAPI Hooked_StereoObjFactory1()
{
	(*fnStereoObjFactory1)();
}
void WINAPI Hooked_getAegisDTLicense()
{
	(*fngetAegisDTLicense)();
}
void WINAPI Hooked_getLastActiveWindowHandle(DWORD_PTR arg_0, DWORD_PTR arg_4, DWORD_PTR arg_8, DWORD_PTR arg_C)
{
	(*fngetLastActiveWindowHandle)(arg_0, arg_4, arg_8, arg_C);
}
void WINAPI Hooked_getSandBoxStereoDefaultProfile(DWORD_PTR arg_0, DWORD_PTR arg_4, DWORD_PTR arg_8)
{
	(*fngetSandBoxStereoDefaultProfile)(arg_0, arg_4, arg_8);
}
void WINAPI Hooked_getSandBoxStereoMode(DWORD_PTR arg_0)
{
	(*fngetSandBoxStereoMode)(arg_0);
}
void WINAPI Hooked_setDWMSyncWar(BYTE arg_0)
{
	(*fnsetDWMSyncWar)(arg_0);
}
void WINAPI Hooked_setMode(DWORD_PTR arg_0, DWORD_PTR arg_4)
{
	(*fnsetMode)(arg_0, arg_4);
}
void WINAPI Hooked_syncMSNVStereo()
{
	(*fnsyncMSNVStereo)();
}


isSandBoxStereoEnabled_Type fnisSandBoxStereoEnabled64;
CheckCompatibility_Type fnCheckCompatibility64;
IsMonitorPoweredOff_Type fnIsMonitorPoweredOff64;
StereoAllowed_Type fnStereoAllowed64;
//isSandBoxStereoEnabled_Type fnisSandBoxStereoEnabled;
checkAndDisableMSStereo_Type fncheckAndDisableMSStereo64;
isAdapterQuadro_Type fnisAdapterQuadro64;
isCardCompatible_Type fnisCardCompatible64;

isDisplayQualified_Type fnisDisplayQualified64;
isForceModeEnumerationRequired_Type fnisForceModeEnumerationRequired64;
//isAdapterQuadro_Type fnisAdapterQuadro;
isStereoObjInitialized_Type fnisStereoObjInitialized64;

GetAutoStereoInterface_Type fnGetAutoStereoInterface64;
GetSVCInterface_Type fnGetSVCInterface64;
RefreshStereoForEDIDRead_Type fnRefreshStereoForEDIDRead64;
StereoObjFactory_Type fnStereoObjFactory64;
StereoObjFactory1_Type fnStereoObjFactory164;
getAegisDTLicense_Type fngetAegisDTLicense64;
getLastActiveWindowHandle_Type fngetLastActiveWindowHandle64;
getSandBoxStereoDefaultProfile_Type fngetSandBoxStereoDefaultProfile64;
getSandBoxStereoMode_Type fngetSandBoxStereoMode64;

setDWMSyncWar_Type fnsetDWMSyncWar64;
setMode_Type fnsetMode64;
syncMSNVStereo_Type fnsyncMSNVStereo64;

StereoSvcInterfaceFactory_Type fnStereoSvcInterfaceFactory64;



void WINAPI Hooked_StereoSvcInterfaceFactory64()
{
	(*fnStereoSvcInterfaceFactory64)();
}

BOOL WINAPI Hooked_isSandBoxStereoEnabled64()
{
	BOOL orig = (*fnisSandBoxStereoEnabled64)();
	return orig;
}
void WINAPI Hooked_CheckCompatibility64(DWORD_PTR arg_0)
{
	(*fnCheckCompatibility64)(arg_0);
}
BOOL WINAPI Hooked_IsMonitorPoweredOff64()
{
	BOOL orig = (*fnIsMonitorPoweredOff64)();
	return orig;
}
BOOL WINAPI Hooked_StereoAllowed64()
{
	BOOL orig = (*fnStereoAllowed64)();
	return orig;
}
void WINAPI Hooked_checkAndDisableMSStereo64()
{
	(*fncheckAndDisableMSStereo64)();
}
BOOL WINAPI Hooked_isAdapterQuadro64()
{
	BOOL orig = (*fnisAdapterQuadro64)();
	return orig;
}
BOOL WINAPI Hooked_isCardCompatible64()
{
	BOOL orig = (*fnisCardCompatible64)();
	return orig;
}
BOOL WINAPI Hooked_isDisplayQualified64()
{
	BOOL orig = (*fnisDisplayQualified64)();
	return orig;
}
BOOL WINAPI Hooked_isForceModeEnumerationRequired64()
{
	BOOL orig = (*fnisForceModeEnumerationRequired64)();
	return orig;
}
BOOL WINAPI Hooked_isStereoObjInitialized64()
{
	BOOL orig = (*fnisStereoObjInitialized)();
	return orig;
}
void WINAPI Hooked_GetAutoStereoInterface64()
{
	(*fnGetAutoStereoInterface64)();
}
void WINAPI Hooked_GetSVCInterface64()
{
	(*fnGetSVCInterface64)();
}
void WINAPI Hooked_RefreshStereoForEDIDRead64()
{
	(*fnRefreshStereoForEDIDRead64)();
}
void WINAPI Hooked_StereoObjFactory64()
{
	(*fnStereoObjFactory64)();
}
void WINAPI Hooked_StereoObjFactory164()
{
	(*fnStereoObjFactory164)();
}
void WINAPI Hooked_getAegisDTLicense64()
{
	(*fngetAegisDTLicense64)();
}
void WINAPI Hooked_getLastActiveWindowHandle64(DWORD_PTR arg_0, DWORD_PTR arg_4, DWORD_PTR arg_8, DWORD_PTR arg_C)
{
	(*fngetLastActiveWindowHandle64)(arg_0, arg_4, arg_8, arg_C);
}
void WINAPI Hooked_getSandBoxStereoDefaultProfile64(DWORD_PTR arg_0, DWORD_PTR arg_4, DWORD_PTR arg_8)
{
	(*fngetSandBoxStereoDefaultProfile64)(arg_0, arg_4, arg_8);
}
void WINAPI Hooked_getSandBoxStereoMode64(DWORD_PTR arg_0)
{
	(*fngetSandBoxStereoMode64)(arg_0);
}
void WINAPI Hooked_setDWMSyncWar64(BYTE arg_0)
{
	(*fnsetDWMSyncWar64)(arg_0);
}
void WINAPI Hooked_setMode64(DWORD_PTR arg_0, DWORD_PTR arg_4)
{
	(*fnsetMode64)(arg_0, arg_4);
}
void WINAPI Hooked_syncMSNVStereo64()
{
	(*fnsyncMSNVStereo64)();
}
static HRESULT HooknvSCPAPI()
{
	HMODULE orig = LoadLibrary(L"C:\\Program Files (x86)\\NVIDIA Corporation\\3D Vision\\nvSCPAPI.dll");
	fnisSandBoxStereoEnabled = (isSandBoxStereoEnabled_Type)GetProcAddress(orig, "isSandBoxStereoEnabled");


	fnCheckCompatibility = (CheckCompatibility_Type)GetProcAddress(orig, "CheckCompatibility");
	fnIsMonitorPoweredOff = (IsMonitorPoweredOff_Type)GetProcAddress(orig, "IsMonitorPoweredOff");
	fnStereoAllowed = (StereoAllowed_Type)GetProcAddress(orig, "StereoAllowed");
	fncheckAndDisableMSStereo = (checkAndDisableMSStereo_Type)GetProcAddress(orig, "checkAndDisableMSStereo");
	fnisAdapterQuadro = (isAdapterQuadro_Type)GetProcAddress(orig, "isAdapterQuadro");
	fnisCardCompatible = (isCardCompatible_Type)GetProcAddress(orig, "isCardCompatible");

	fnisDisplayQualified = (isDisplayQualified_Type)GetProcAddress(orig, "isDisplayQualified");
	fnisForceModeEnumerationRequired = (isForceModeEnumerationRequired_Type)GetProcAddress(orig, "isForceModeEnumerationRequired");
	fnisStereoObjInitialized = (isStereoObjInitialized_Type)GetProcAddress(orig, "isStereoObjInitialized");
	fnStereoSvcInterfaceFactory = (StereoSvcInterfaceFactory_Type)GetProcAddress(orig, "StereoSvcInterfaceFactory");

	fnGetAutoStereoInterface = (GetAutoStereoInterface_Type)GetProcAddress(orig, "GetAutoStereoInterface");
	fnGetSVCInterface = (GetSVCInterface_Type)GetProcAddress(orig, "GetSVCInterface");
	fnRefreshStereoForEDIDRead = (RefreshStereoForEDIDRead_Type)GetProcAddress(orig, "RefreshStereoForEDIDRead");

	fnStereoObjFactory = (StereoObjFactory_Type)GetProcAddress(orig, "StereoObjFactory");
	fnStereoObjFactory1 = (StereoObjFactory1_Type)GetProcAddress(orig, "StereoObjFactory1");
	fngetAegisDTLicense = (getAegisDTLicense_Type)GetProcAddress(orig, "getAegisDTLicense");

	fngetLastActiveWindowHandle = (getLastActiveWindowHandle_Type)GetProcAddress(orig, "getLastActiveWindowHandle");
	fngetSandBoxStereoDefaultProfile = (getSandBoxStereoDefaultProfile_Type)GetProcAddress(orig, "getSandBoxStereoDefaultProfile");
	fngetSandBoxStereoMode = (getSandBoxStereoMode_Type)GetProcAddress(orig, "getSandBoxStereoMode");

	fnsetDWMSyncWar = (setDWMSyncWar_Type)GetProcAddress(orig, "setDWMSyncWar");
	fnsetMode = (setMode_Type)GetProcAddress(orig, "setMode");
	fnsyncMSNVStereo = (syncMSNVStereo_Type)GetProcAddress(orig, "syncMSNVStereo");


	HRESULT hr = InstallHookDLLMain(L"nvSCPAPI.dll", "StereoSvcInterfaceFactory", (LPVOID*)&fnStereoSvcInterfaceFactory, Hooked_StereoSvcInterfaceFactory);
	if (FAILED(hr))
		return E_FAIL;

	hr = InstallHookDLLMain(L"nvSCPAPI.dll", "isSandBoxStereoEnabled", (LPVOID*)&fnisSandBoxStereoEnabled, Hooked_isSandBoxStereoEnabled);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI.dll", "CheckCompatibility", (LPVOID*)&fnCheckCompatibility, Hooked_CheckCompatibility);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI.dll", "IsMonitorPoweredOff", (LPVOID*)&fnIsMonitorPoweredOff, Hooked_IsMonitorPoweredOff);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI.dll", "StereoAllowed", (LPVOID*)&fnStereoAllowed, Hooked_StereoAllowed);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI.dll", "checkAndDisableMSStereo", (LPVOID*)&fncheckAndDisableMSStereo, Hooked_checkAndDisableMSStereo);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI.dll", "isAdapterQuadro", (LPVOID*)&fnisAdapterQuadro, Hooked_isAdapterQuadro);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI.dll", "isCardCompatible", (LPVOID*)&fnisCardCompatible, Hooked_isCardCompatible);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI.dll", "isDisplayQualified", (LPVOID*)&fnisDisplayQualified, Hooked_isDisplayQualified);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI.dll", "isForceModeEnumerationRequired", (LPVOID*)&fnisForceModeEnumerationRequired, Hooked_isForceModeEnumerationRequired);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI.dll", "isStereoObjInitialized", (LPVOID*)&fnisStereoObjInitialized, Hooked_isStereoObjInitialized);
	if (FAILED(hr))
		return E_FAIL;

	hr = InstallHookDLLMain(L"nvSCPAPI.dll", "GetAutoStereoInterface", (LPVOID*)&fnGetAutoStereoInterface, Hooked_GetAutoStereoInterface);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI.dll", "GetSVCInterface", (LPVOID*)&fnGetSVCInterface, Hooked_GetSVCInterface);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI.dll", "StereoObjFactory", (LPVOID*)&fnStereoObjFactory, Hooked_StereoObjFactory);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI.dll", "StereoObjFactory1", (LPVOID*)&fnStereoObjFactory1, Hooked_StereoObjFactory1);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI.dll", "getAegisDTLicense", (LPVOID*)&fngetAegisDTLicense, Hooked_getAegisDTLicense);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI.dll", "getLastActiveWindowHandle", (LPVOID*)&fngetLastActiveWindowHandle, Hooked_getLastActiveWindowHandle);
	if (FAILED(hr))
		return E_FAIL;
//	hr = InstallHookDLLMain(L"nvSCPAPI.dll", "getSandBoxStereoDefaultProfile", (LPVOID*)&fngetSandBoxStereoDefaultProfile, Hooked_getSandBoxStereoDefaultProfile);
//	if (FAILED(hr))
	//	return E_FAIL;
	//hr = InstallHookDLLMain(L"nvSCPAPI.dll", "getSandBoxStereoMode", (LPVOID*)&fngetSandBoxStereoMode, Hooked_getSandBoxStereoMode);
	//if (FAILED(hr))
		//return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI.dll", "setDWMSyncWar", (LPVOID*)&fnsetDWMSyncWar, Hooked_setDWMSyncWar);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI.dll", "setMode", (LPVOID*)&fnsetMode, Hooked_setMode);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI.dll", "syncMSNVStereo", (LPVOID*)&fnsyncMSNVStereo, Hooked_syncMSNVStereo);
	if (FAILED(hr))
		return E_FAIL;

	//(*fnisSandBoxStereoEnabled)();

	return NOERROR;
}
static HRESULT HooknvSCPAPI64()
{
	HMODULE orig = LoadLibrary(L"C:\\Program Files (x86)\\NVIDIA Corporation\\3D Vision\\nvSCPAPI64.dll");
	fnisSandBoxStereoEnabled64 = (isSandBoxStereoEnabled_Type)GetProcAddress(orig, "isSandBoxStereoEnabled");


	fnCheckCompatibility64 = (CheckCompatibility_Type)GetProcAddress(orig, "CheckCompatibility");
	fnIsMonitorPoweredOff64 = (IsMonitorPoweredOff_Type)GetProcAddress(orig, "IsMonitorPoweredOff");
	fnStereoAllowed64 = (StereoAllowed_Type)GetProcAddress(orig, "StereoAllowed");
	fncheckAndDisableMSStereo64 = (checkAndDisableMSStereo_Type)GetProcAddress(orig, "checkAndDisableMSStereo");
	fnisAdapterQuadro64 = (isAdapterQuadro_Type)GetProcAddress(orig, "isAdapterQuadro");
	fnisCardCompatible64 = (isCardCompatible_Type)GetProcAddress(orig, "isCardCompatible");

	fnisDisplayQualified64 = (isDisplayQualified_Type)GetProcAddress(orig, "isDisplayQualified");
	fnisForceModeEnumerationRequired64 = (isForceModeEnumerationRequired_Type)GetProcAddress(orig, "isForceModeEnumerationRequired");
	fnisStereoObjInitialized64 = (isStereoObjInitialized_Type)GetProcAddress(orig, "isStereoObjInitialized");
	fnStereoSvcInterfaceFactory64 = (StereoSvcInterfaceFactory_Type)GetProcAddress(orig, "StereoSvcInterfaceFactory");

	fnGetAutoStereoInterface64 = (GetAutoStereoInterface_Type)GetProcAddress(orig, "GetAutoStereoInterface");
	fnGetSVCInterface64 = (GetSVCInterface_Type)GetProcAddress(orig, "GetSVCInterface");
	fnRefreshStereoForEDIDRead64 = (RefreshStereoForEDIDRead_Type)GetProcAddress(orig, "RefreshStereoForEDIDRead");

	fnStereoObjFactory64 = (StereoObjFactory_Type)GetProcAddress(orig, "StereoObjFactory");
	fnStereoObjFactory164 = (StereoObjFactory1_Type)GetProcAddress(orig, "StereoObjFactory1");
	fngetAegisDTLicense64 = (getAegisDTLicense_Type)GetProcAddress(orig, "getAegisDTLicense");

	fngetLastActiveWindowHandle64 = (getLastActiveWindowHandle_Type)GetProcAddress(orig, "getLastActiveWindowHandle");
	fngetSandBoxStereoDefaultProfile64 = (getSandBoxStereoDefaultProfile_Type)GetProcAddress(orig, "getSandBoxStereoDefaultProfile");
	fngetSandBoxStereoMode64 = (getSandBoxStereoMode_Type)GetProcAddress(orig, "getSandBoxStereoMode");

	fnsetDWMSyncWar64 = (setDWMSyncWar_Type)GetProcAddress(orig, "setDWMSyncWar");
	fnsetMode64 = (setMode_Type)GetProcAddress(orig, "setMode");
	fnsyncMSNVStereo64 = (syncMSNVStereo_Type)GetProcAddress(orig, "syncMSNVStereo");


	HRESULT hr = InstallHookDLLMain(L"nvSCPAPI64.dll", "StereoSvcInterfaceFactory", (LPVOID*)&fnStereoSvcInterfaceFactory64, Hooked_StereoSvcInterfaceFactory64);
	if (FAILED(hr))
		return E_FAIL;

	hr = InstallHookDLLMain(L"nvSCPAPI64.dll", "isSandBoxStereoEnabled", (LPVOID*)&fnisSandBoxStereoEnabled64, Hooked_isSandBoxStereoEnabled64);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI64.dll", "CheckCompatibility", (LPVOID*)&fnCheckCompatibility64, Hooked_CheckCompatibility64);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI64.dll", "IsMonitorPoweredOff", (LPVOID*)&fnIsMonitorPoweredOff64, Hooked_IsMonitorPoweredOff64);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI64.dll", "StereoAllowed", (LPVOID*)&fnStereoAllowed64, Hooked_StereoAllowed64);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI64.dll", "checkAndDisableMSStereo", (LPVOID*)&fncheckAndDisableMSStereo64, Hooked_checkAndDisableMSStereo64);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI64.dll", "isAdapterQuadro", (LPVOID*)&fnisAdapterQuadro64, Hooked_isAdapterQuadro64);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI64.dll", "isCardCompatible", (LPVOID*)&fnisCardCompatible64, Hooked_isCardCompatible64);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI64.dll", "isDisplayQualified", (LPVOID*)&fnisDisplayQualified64, Hooked_isDisplayQualified64);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI64.dll", "isForceModeEnumerationRequired", (LPVOID*)&fnisForceModeEnumerationRequired64, Hooked_isForceModeEnumerationRequired64);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI64.dll", "isStereoObjInitialized", (LPVOID*)&fnisStereoObjInitialized64, Hooked_isStereoObjInitialized64);
	if (FAILED(hr))
		return E_FAIL;

	hr = InstallHookDLLMain(L"nvSCPAPI64.dll", "GetAutoStereoInterface", (LPVOID*)&fnGetAutoStereoInterface64, Hooked_GetAutoStereoInterface64);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI64.dll", "GetSVCInterface", (LPVOID*)&fnGetSVCInterface64, Hooked_GetSVCInterface64);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI64.dll", "StereoObjFactory", (LPVOID*)&fnStereoObjFactory64, Hooked_StereoObjFactory64);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI64.dll", "StereoObjFactory1", (LPVOID*)&fnStereoObjFactory164, Hooked_StereoObjFactory164);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI64.dll", "getAegisDTLicense", (LPVOID*)&fngetAegisDTLicense64, Hooked_getAegisDTLicense64);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI64.dll", "getLastActiveWindowHandle", (LPVOID*)&fngetLastActiveWindowHandle64, Hooked_getLastActiveWindowHandle64);
	if (FAILED(hr))
		return E_FAIL;
	//	hr = InstallHookDLLMain(L"nvSCPAPI.dll", "getSandBoxStereoDefaultProfile", (LPVOID*)&fngetSandBoxStereoDefaultProfile, Hooked_getSandBoxStereoDefaultProfile);
	//	if (FAILED(hr))
		//	return E_FAIL;
		//hr = InstallHookDLLMain(L"nvSCPAPI.dll", "getSandBoxStereoMode", (LPVOID*)&fngetSandBoxStereoMode, Hooked_getSandBoxStereoMode);
		//if (FAILED(hr))
			//return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI64.dll", "setDWMSyncWar", (LPVOID*)&fnsetDWMSyncWar64, Hooked_setDWMSyncWar64);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI64.dll", "setMode", (LPVOID*)&fnsetMode64, Hooked_setMode64);
	if (FAILED(hr))
		return E_FAIL;
	hr = InstallHookDLLMain(L"nvSCPAPI64.dll", "syncMSNVStereo", (LPVOID*)&fnsyncMSNVStereo64, Hooked_syncMSNVStereo64);
	if (FAILED(hr))
		return E_FAIL;

	//(*fnisSandBoxStereoEnabled)();

	return NOERROR;
}
bool loadLibraryHooked = false;
HRESULT HookLoadLibraryExW()
{
	HRESULT hr = InstallHookDLLMain(L"Kernel32.dll", "LoadLibraryExW", (LPVOID*)&fnOrigLoadLibraryExW, Hooked_LoadLibraryExW);
	if (FAILED(hr))
		return E_FAIL;

	return NOERROR;
}
HRESULT HookLoadLibraryExA()
{
	HRESULT hr = InstallHookDLLMain(L"Kernel32.dll", "LoadLibraryExA", (LPVOID*)&fnOrigLoadLibraryExA, Hooked_LoadLibraryExA);
	if (FAILED(hr))
		return E_FAIL;

	return NOERROR;
}
HRESULT HookLoadLibraryW()
{
	HRESULT hr = InstallHookDLLMain(L"Kernel32.dll", "LoadLibraryW", (LPVOID*)&fnOrigLoadLibraryW, Hooked_LoadLibraryW);
	if (FAILED(hr))
		return E_FAIL;

	return NOERROR;
}
HRESULT HookLoadLibraryA()
{
	HRESULT hr = InstallHookDLLMain(L"Kernel32.dll", "LoadLibraryA", (LPVOID*)&fnOrigLoadLibraryA, Hooked_LoadLibraryA);
	if (FAILED(hr))
		return E_FAIL;

	return NOERROR;
}
static bool EOSHooked = false;
HRESULT HookEOS()
{
	if (EOSHooked)
		return D3D_OK;
	EOSHooked = true;
	HRESULT hr = E_FAIL;
	HMODULE orig = nullptr;
#ifdef _WIN64
	orig = LoadLibrary(L"EOSSDK-Win64-Shipping.dll");
#else
	orig = LoadLibrary(L"EOSSDK-Win32-Shipping.dll");
#endif
	if (!orig)
		return hr;
	fnEOSPlatformCreate = (EOSPlatformCreate)GetProcAddress(orig, "EOS_Platform_Create");
	if (!fnEOSPlatformCreate)
		return hr;
#ifdef _WIN64
	hr = InstallHookDLLMain(L"EOSSDK-Win64-Shipping.dll", "EOS_Platform_Create", (LPVOID*)&fnEOSPlatformCreate, Hooked_EOS_Platform_Create);
	if (FAILED(hr))
		return E_FAIL;
#else
	hr = InstallHookDLLMain(L"EOSSDK-Win32-Shipping.dll", "EOS_Platform_Create", (LPVOID*)&fnEOSPlatformCreate, Hooked_EOS_Platform_Create);
	if (FAILED(hr))
		return E_FAIL;
#endif 
	return NOERROR;
}
// ----------------------------------------------------------------------------
// Object			OS				DXGI version	Feature level
// IDXGIFactory		Win7			1.0				11.0
// IDXGIFactory1	Win7			1.0				11.0
// IDXGIFactory2	Platform update	1.2				11.1
// IDXGIFactory3	Win8.1			1.3
// IDXGIFactory4					1.4
// IDXGIFactory5					1.5
//
// IDXGIFactory2 is *not* exported until Win8.1 DLLs, and is specifically
// not part of a Win7 platform_update runtime.
static bool DXGIFactoriesHooked = false;
HRESULT HookDXGIFactories()
{
	if (DXGIFactoriesHooked)
		return D3D_OK;
	DXGIFactoriesHooked = true;
	HRESULT hr;

	hr = InstallHookDLLMain(L"dxgi.dll", "CreateDXGIFactory", (LPVOID*)&fnOrigCreateDXGIFactory, Hooked_CreateDXGIFactory);
	if (FAILED(hr))
		return E_FAIL;

	hr = InstallHookDLLMain(L"dxgi.dll", "CreateDXGIFactory1", (LPVOID*)&fnOrigCreateDXGIFactory1, Hooked_CreateDXGIFactory1);
	if (FAILED(hr))
		return E_FAIL;

	// We do not care if this fails - this function does not exist on Win7
	InstallHookDLLMain(L"dxgi.dll", "CreateDXGIFactory2", (LPVOID*)&fnOrigCreateDXGIFactory2, Hooked_CreateDXGIFactory2);

	return NOERROR;
}

static HRESULT HookD3D11(HINSTANCE our_dll)
{
	HRESULT hr;

	LogHooking("Hooking d3d11.dll...\n");

	// TODO: What if d3d11.dll isn't loaded in the process yet? We can't
	// use LoadLibrary() from DllMain. Does Nektra handle this somehow, or
	// should we defer the hook until later (perhaps our LoadLibrary hook)?

	hr = InstallHookDLLMain(L"d3d11.dll", "D3D11CreateDevice",
			(LPVOID*)&_D3D11CreateDevice, D3D11CreateDevice);
	if (FAILED(hr))
		return E_FAIL;

	// Directly using D3D11CreateDeviceAndSwapChain was giving an
	// unresolved external - looks like the function signature doesn't
	// quite match the prototype in the Win 10 SDK. Whatever - it's
	// compatible, so just use GetProcAddress() rather than fight it.
	hr = InstallHookDLLMain(L"d3d11.dll", "D3D11CreateDeviceAndSwapChain",
			(LPVOID*)&_D3D11CreateDeviceAndSwapChain,
			GetProcAddress(our_dll, "D3D11CreateDeviceAndSwapChain"));
	if (FAILED(hr))
		return E_FAIL;

	return S_OK;
}


// ----------------------------------------------------------------------------
static void RemoveHooks()
{
	cHookMgr.UnhookAll();
}

// ----------------------------------------------------------------------------

static bool verify_intended_target(HINSTANCE our_dll)
{
	wchar_t our_path[MAX_PATH], exe_path[MAX_PATH];
	wchar_t *our_basename, *exe_basename;
	DWORD filesize, readsize;
	bool rc = false;
	char *buf;
	const char *section;
	char target[MAX_PATH];
	wchar_t target_w[MAX_PATH];
	size_t target_len, exe_len;
	HANDLE f;

	if (!GetModuleFileName(our_dll, our_path, MAX_PATH))
		return false;
	if (!GetModuleFileName(NULL, exe_path, MAX_PATH))
		return false;

	our_basename = wcsrchr(our_path, L'\\');
	exe_basename = wcsrchr(exe_path, L'\\');
	if (!our_basename || !exe_basename)
		return false;

	*(our_basename++) = L'\0';
	*(exe_basename++) = L'\0';

	// If our DLL is located in the same directory as the exe than we are
	// either in the common case where are being loaded out of the game
	// directory, or this is the instance of the DLL loaded into the
	// injector app, and we are okay with being loaded.
	if (!_wcsicmp(our_path, exe_path))
		return true;

	LogHooking("3DMigoto loaded from outside game directory\n"
	           "Exe directory: \"%S\" basename: \"%S\"\n"
	           "Our directory: \"%S\" basename: \"%S\"\n",
		   exe_path, exe_basename, our_path, our_basename);

	// Restore the path separator so we can include game directories in the
	// comparison in the event that the game's executable name is too
	// generic to match by itself:
	*(exe_basename-1) = L'\\';

	// Check if we are being loaded as the profile helper. In this case we
	// are loaded via rundll32, so we are not going to be in the same
	// directory as the exe and the above check will have failed, but we
	// also don't want to blanket pass rundll32 since the injector approach
	// could get us into unrelated rundlls the same as anything else.
	// For this case we will check if the command line contains our profile
	// helper entry point. We won't bother with any further checks if it
	// doesn't match, because the profile helper is the only reason we
	// would ever want to be running inside rundll.
	if (!_wcsicmp(exe_basename, L"rundll32.exe"))
		return !!wcsstr(GetCommandLine(), L",Install3DMigotoDriverProfile ");

	// Otherwise we are being loaded into some random task, and we need to
	// filter ourselves out of any tasks that are not the intended target
	// so that we don't cause any unintended side effects, and so that our
	// DLL doesn't get locked by random tasks making it a pain to update
	// during development, or for an end user to delete.
	//
	// To check if we are the intended task we are going to open the
	// d3dx.ini in the directory where our DLL is located (i.e. the one
	// shipped with the injector), find the [Loader] section and locate
	// the target setting to verify that it matches this executable.
	//
	// We need to be careful not to do anything that could trigger a
	// LoadLibrary since we are still running in DllMain, so rather than
	// use our main config load function we will use a minimal parser here
	// that restricts itself to Kernel32.dll API calls and the statically
	// linked standard library that should be fairly safe, and will be
	// faster than the main parser since we aren't populating our data
	// structures as yet, so we can bail out of unwanted targets sooner.

	wcsncat_s(our_path, MAX_PATH, L"\\d3dx.ini", _TRUNCATE);
	f = CreateFile(our_path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (f == INVALID_HANDLE_VALUE)
		return false;

	filesize = GetFileSize(f, NULL);
	buf = new char[filesize + 1];
	if (!buf)
		goto out_close;

	if (!ReadFile(f, buf, filesize, &readsize, 0) || filesize != readsize)
		goto out_free;

	buf[filesize] = '\0';

	section = find_ini_section_lite(buf, "loader");
	if (!section)
		goto out_free;

	if (!find_ini_setting_lite(section, "target", target, MAX_PATH))
		goto out_free;

	// Convert to UTF16 to match the Win32 API in case there are any
	// non-ASCII characters somewhere in the path:
	if (!MultiByteToWideChar(CP_UTF8, 0, target, -1, target_w, MAX_PATH))
		goto out_free;

	// If we are injecting into an application with a generic name like
	// "game.exe" we may want to check part of the directory structure as
	// well, so we will do the comparison using the end of the full
	// executable path.
	target_len = wcslen(target_w);
	exe_len = wcslen(exe_path);
	if (exe_len < target_len)
		goto out_free;

	// Unless we are matching a full path we do expect the match be
	// immediately following a directory separator, even if this was
	// not explicitly stated in the target string:
	if (target_w[0] != L'\\' && exe_len > target_len && exe_path[exe_len - target_len - 1] != L'\\')
		goto out_free;

	rc = !_wcsicmp(exe_path + exe_len - target_len, target_w);

	if (rc) {
		// Bump our refcount so we don't get unloaded if the injector
		// application exits before the game has started initialising DirectX
		HMODULE handle = NULL;
		GetModuleHandleEx(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
				(LPCWSTR)verify_intended_target, &handle);
	}

out_free:
	delete [] buf;
out_close:
	CloseHandle(f);
	return rc;
}


// ----------------------------------------------------------------------------
// Now doing hooking for every build, x32 and x64.  Release and Debug.
// Originally created to solve a problem Nvidia introduced by changing the
// dll search path, this is also now used for DXGI Present hooking.
//
// If we return false here, then the game will error out and not run.


DWORD tls_idx = TLS_OUT_OF_INDEXES;

BOOL WINAPI DllMain(
	_In_  HINSTANCE hinstDLL,
	_In_  DWORD fdwReason,
	_In_  LPVOID lpvReserved)
{
	switch (fdwReason)
	{
		case DLL_PROCESS_ATTACH:
			migoto_handle = hinstDLL;
			cHookMgr.SetEnableDebugOutput(bLog);

			// If we are loaded via injection we will end up in
			// every newly task in the system. We don't want that,
			// so bail early if this is not the intended target
			if (!verify_intended_target(hinstDLL))
				return false;

			// Hook d3d11.dll if we are loaded via injection either
			// under a different name, or just not as the primary
			// d3d11.dll. I'm not positive if this is the "best"
			// way to check for this, but it seems to work:
			if (hinstDLL != GetModuleHandleA("d3d11.dll"))
				HookD3D11(hinstDLL);

			if (!loadLibraryHooked)
			{
				loadLibraryHooked = true;
				if (FAILED(HookLoadLibraryExW()))
					return false;
				if (FAILED(HookLoadLibraryExA()))
					return false;
				if (FAILED(HookLoadLibraryW()))
					return false;
				if (FAILED(HookLoadLibraryA()))
					return false;
			}
			if (FAILED(HookDXGIFactories()))
				return false;
			HookEOS();


			tls_idx = TlsAlloc();
			if (tls_idx == TLS_OUT_OF_INDEXES)
				return false;

			break;

		case DLL_PROCESS_DETACH:
			RemoveHooks();
			if (tls_idx != TLS_OUT_OF_INDEXES) {
				// FIXME: If we are being dynamically unloaded
				// (lpvReserved == NULL), we should delete the
				// TLS structure from all other threads, but we
				// don't have an easy way to get that at the
				// moment. On program termination (lpvReserved
				// != NULL) we are not permitted to do that, so
				// for now just release the TLS structure from
				// the current thread (if allocated) and
				// release the TLS index allocated for the DLL.
				delete TlsGetValue(tls_idx);
				TlsFree(tls_idx);
			}
			DestroyDLL();
			break;

		case DLL_THREAD_ATTACH:
			// Do thread-specific initialization.

			// We could allocate a TLS structure here, but why
			// bother? This isn't called for threads that already
			// exist when we were attached and get_tls() will
			// allocate the structure on demand as needed.

			break;

		case DLL_THREAD_DETACH:
			if (!G->saving_config.load())
			{
				boost::asio::thread_pool* pool = get_save_config_pool();
				if (pool)
				{
					G->saving_config.store(true);
					boost::asio::post(*pool, []()
						{
							SaveConfig();
						});
				}
			}

			// Do thread-specific cleanup.
			delete TlsGetValue(tls_idx);
			break;
	}

	return true;
}
