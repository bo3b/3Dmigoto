// 4-8-15: Changing this subproject to be just a logging based project.
//	Previously is was actively used for hooking dxgi, but was disabled
//  a while back to make the tool work on 8.1.  This has been broken
//  since then.
//
//  The goal of making it a logger, is to inspect game use of dxgi in
//  order to understand what we need.
//
// While still part of the overal project, this is a subpiece not shipped
// with game fixes.
// 
// 11-7-15: Reviving this subproject because Dying Light uses an odd loading
//	technique that winds up loading dxgi.dll *before* we ever get our first
//	instruction in d3d11 hooking.  So we cannot hook dxgi before it gets the
//	wrong one, and leads to not being able to use the overlay or advanced features.
//
//	This will just be a loader, like the D3D_Compiler46, not required.
//
// 3-21-18: Added Win10 support by changing the .def file to include CreateDXGIFactory2,
//  as a direct export. This makes it work as a loader on both Win10 and Win7.
//  Removed the LoadLibrary function by adding the ID3D11CreateDevice external
//  load requirement as part of the Link in project file.  This makes the DLL loader
//  in Windows directly load our d3d11.dll without any code or other requirements.
//
// 6-19-26: Kept the forced static-import load -- it resolves d3d11.dll at dll-load
//  time, application/game directory first, before any game code runs, which is the
//  earliest and simplest way to get geo-11's d3d11.dll into the process. Moved the
//  force out of the (hidden) project settings and into explicit #pragma directives
//  in this file (see below), and added a diagnostic in HookDXGI that logs the full
//  path of whichever d3d11.dll actually loaded, so a wrong (system) load is visible.


#include <Windows.h>

#include "DLL_Loader.h"

#include "log.h"
#include <share.h>
#include <wchar.h>
#include <cstdio>
#include <intrin.h>
#include <sal.h>


// --- Hidden/secret forced load of geo-11's d3d11.dll -----------------------------
//
// This proxy's whole job is to get geo-11's d3d11.dll loaded into the process. We do
// that with a deliberately *implicit* trick rather than a LoadLibrary call: we force
// the linker to add a static import of D3D11CreateDevice (and link d3d11.lib). Because
// of that import, the Windows loader resolves d3d11.dll as a dependency the instant
// our dxgi.dll loads -- and the application (game) directory is searched first, so
// geo-11's d3d11.dll sitting next to us wins, before any game code runs. No
// LoadLibrary is needed (and none would be safe here anyway -- see DllMain's
// loader-lock note). HookDXGI later logs which d3d11.dll actually loaded as a check.
//
// This used to live invisibly in the .vcxproj (Linker > Force Symbol References +
// d3d11.lib); it is spelled out here so the mechanism isn't a mystery. The symbol is
// decorated differently per architecture (stdcall name-mangling on x86).
#ifdef _WIN64
#pragma comment(linker, "/include:D3D11CreateDevice")
#else
#pragma comment(linker, "/include:_D3D11CreateDevice@40")
#endif
#pragma comment(lib, "d3d11.lib")
// ---------------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// CRT-dependent logging setup, split out so it can be deferred when the DLL is
// entered before the CRT has initialized (see SetAppCompatStringPointer).
// Logs to 'renamed.dll_log.txt'.  We log to different file name, because with
// multi-thread dlls, if we use the same file it can overwrite info.
// 
// This logging is legal now because of the static link forcing our d3d11.dll to load.

static void InitializeLogging()
{
	if (LogFile) 
		return;

	wchar_t gIniPath[MAX_PATH];
	GetModuleFileName(0, gIniPath, MAX_PATH);
	wcsrchr(gIniPath, L'\\')[1] = 0;
	wcscat(gIniPath, L"d3dx.ini");

	if (GetPrivateProfileInt(L"Logging", L"calls", 1, gIniPath))
	{
		LogFile = _fsopen("dxgi_log.txt", "w", _SH_DENYNO);
		LogInfo("\n *** DXGI DLL starting init  -  %s\n\n", LogTime().c_str());
	}
	
	gLogDebug = GetPrivateProfileInt(L"Logging", L"debug", 0, gIniPath) == 1;

	// If specified in Logging section, wait for Attach by Debugger.
	bool waitfordebugger = false;
	int debugger = GetPrivateProfileInt(L"Logging", L"waitfordebugger", 0, gIniPath);
	if (debugger > 0)
	{
		waitfordebugger = true;
		do
		{
			Sleep(250);
		} while (!IsDebuggerPresent());
		if (debugger > 1)
			__debugbreak();
	}

	if (LogFile && GetPrivateProfileInt(L"Logging", L"unbuffered", 0, gIniPath))
	{
		int unbuffered = setvbuf(LogFile, NULL, _IONBF, 0);
		LogInfo("  unbuffered=1  return: %d\n", unbuffered);
	}

	// Set the CPU affinity based upon d3dx.ini setting.  Useful for debugging and shader hunting in AC3.
	if (GetPrivateProfileInt(L"Logging", L"force_cpu_affinity", 0, gIniPath))
	{
		DWORD one = 0x01;
		BOOL result = SetProcessAffinityMask(GetCurrentProcess(), one);
		LogInfo("  CPU Affinity forced to 1- no multithreading: %s\n", result ? "true" : "false");
	}

	if (LogFile)
	{
		LogInfo("[Logging]\n");
		LogInfo("  calls=1\n");
		LogDebug("  debug=1\n");
		if (waitfordebugger) LogInfo("  waitfordebugger=1\n");
	}
}

void StopLogging()
{
	if (LogFile)
	{
		LogInfo("Destroying DLL...\n");
		fclose(LogFile);
		LogFile = 0;
	}
}


// We need to get control as early as possible in order to pre-load our 
// d3d11 and nvapi64 dlls.  This will get called at static load time to
// get us hooked into place.  
//
// Be Careful of the restrictions on this entry point. No LogInfo, No LoadLibrary e.g.
//
// This entry point does no real work: geo-11's d3d11.dll is pulled in automatically
// by the forced static import (D3D11CreateDevice) set up at the top of this file (the 
// hidden/secret forced load), so it loads as soon as this dxgi.dll does. We deliberately
// do NOT LoadLibrary here -- that would be unsafe under the loader lock.

FILE* LogFile = 0;
bool gLogDebug = false;
static wchar_t gIniPath[MAX_PATH];

BOOL WINAPI DllMain(
	_In_  HINSTANCE hinstDLL,
	_In_  DWORD fdwReason,
	_In_  LPVOID lpvReserved)
{
	bool result = true;

	switch (fdwReason)
	{
		// Setting up logging here is legal now, because of the forced static load
		// to our d3d11.dll ensuring load order does not change.
	case DLL_PROCESS_ATTACH:
		if (!LogFile)
			InitializeLogging();
		break;

	case DLL_PROCESS_DETACH:
		StopLogging();
		break;

	case DLL_THREAD_ATTACH:
		break;

	case DLL_THREAD_DETACH:
		break;
	}

	return result;
}
