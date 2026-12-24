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

FILE* LogFile = 0;
bool gLogDebug = false;

// -----------------------------------------------------------------------------
// CRT-dependent logging setup, split out so it can be deferred when the DLL is
// entered before the CRT has initialized (see SetAppCompatStringPointer).
// Logs to '<renamed>_log.txt'.  We log to different file names, because with
// multiple renamed loader DLLs in the same game folder, sharing one file would
// overwrite info.
// 
// This logging is legal now because of the static link forcing our d3d11.dll to load.

// Our name will be whatever the user renamed it, to get early load.

static void GetSelfName(HMODULE hinstDLL, wchar_t* selfName, size_t selfNameSize)
{
	wchar_t path[MAX_PATH];
	if (!GetModuleFileNameW(hinstDLL, path, MAX_PATH))
		return;

	wchar_t* slash = wcsrchr(path, L'\\');
	wchar_t* name = slash ? slash + 1 : path;
	wchar_t* ext = wcsrchr(name, L'.');
	if (ext)
		*ext = 0;

	if (name[0])
		wcsncpy_s(selfName, selfNameSize, name, _TRUNCATE);
}

static void InitializeLogging(HINSTANCE hinstDLL)
{
	if (LogFile) 
		return;

	wchar_t selfName[MAX_PATH] = L"dll_loader";
	GetSelfName(hinstDLL, selfName, MAX_PATH);

	wchar_t iniPath[MAX_PATH];
	GetModuleFileNameW(0, iniPath, MAX_PATH);
	wchar_t* exeSlash = wcsrchr(iniPath, L'\\');
	if (exeSlash)
		exeSlash[1] = 0;
	wcscat_s(iniPath, L"d3dx.ini");

	if (GetPrivateProfileInt(L"Logging", L"calls", 1, iniPath))
	{
		wchar_t logName[MAX_PATH];
		swprintf_s(logName, L"%s_log.txt", selfName);
		LogFile = _wfsopen(logName, L"w", _SH_DENYNO);
		LOG_INFO("\n *** %ls DLL starting init  -  %s\n\n", selfName, log_time().c_str());
	}
	
	gLogDebug = GetPrivateProfileInt(L"Logging", L"debug", 0, iniPath) == 1;

	// If specified in Logging section, wait for Attach by Debugger.
	int waitfordebugger = GetPrivateProfileInt(L"Logging", L"waitfordebugger", 0, iniPath);
	if (waitfordebugger > 0)
	{
		do
		{
			Sleep(250);
		} while (!IsDebuggerPresent());
		if (waitfordebugger > 1)
			__debugbreak();
	}

	if (LogFile && GetPrivateProfileInt(L"Logging", L"unbuffered", 0, iniPath))
	{
		int unbuffered = setvbuf(LogFile, NULL, _IONBF, 0);
		LOG_INFO("  unbuffered=1  return: %d\n", unbuffered);
	}

	// Set the CPU affinity based upon d3dx.ini setting.  Useful for debugging and shader hunting in AC3.
	if (GetPrivateProfileInt(L"Logging", L"force_cpu_affinity", 0, iniPath))
	{
		DWORD one = 0x01;
		BOOL result = SetProcessAffinityMask(GetCurrentProcess(), one);
		LOG_INFO("  CPU Affinity forced to 1- no multithreading: %s\n", result ? "true" : "false");
	}

	if (LogFile)
	{
		LOG_INFO("[Logging]\n");
		LOG_INFO("  calls=1\n");
		LOG_DEBUG("  debug=1\n");
		if (waitfordebugger > 0) LOG_INFO("  waitfordebugger=1\n");

		// Diagnostic: report the full path of whichever d3d11.dll is actually loaded. Our
		// d3d11.dll is forced in as a static import (see the hidden/secret forced-load
		// comment at the top of this file), so by now it should already be present in the
		// process. Logging its path confirms we got geo-11's copy from the game folder,
		// and not, say, the system copy pulled in first by some other component.
		HMODULE hD3D11 = GetModuleHandleW(L"d3d11.dll");
		if (hD3D11)
		{
			wchar_t d3d11Path[MAX_PATH];
			if (GetModuleFileNameW(hD3D11, d3d11Path, MAX_PATH))
				LOG_INFO_W(L" *** d3d11.dll loaded from: %s\n", d3d11Path);
		}
		else
		{
			LOG_INFO(" *** WARNING: d3d11.dll is not loaded at InitializeLogging time! *** \n");
		}
	}
}

void StopLogging()
{
	if (LogFile)
	{
		LOG_INFO("Destroying DLL...\n");
		fclose(LogFile);
		LogFile = 0;
	}
}


// We need to get control as early as possible in order to pre-load our 
// d3d11 and nvapi64 dlls.  This will get called at static load time to
// get us hooked into place.  
//
// Be Careful of the restrictions on this entry point. No LOG_INFO, No LoadLibrary e.g.
//
// This entry point does no real work: geo-11's d3d11.dll is pulled in automatically
// by the forced static import (D3D11CreateDevice) set up at the top of this file (the 
// hidden/secret forced load), so it loads as soon as this dxgi.dll does. We deliberately
// do NOT LoadLibrary here -- that would be unsafe under the loader lock.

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
		InitializeLogging(hinstDLL);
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
