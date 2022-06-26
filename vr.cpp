// This code is for the VR connection to HelixVision. The runtime display app
// is named 'katanga', and is a Unity VR app.  If we setup the buffer as expected,
// then katanga needs no changes, it will see the shared double width buffer.
//
// This code was originally built into a version of Reshade, as a prototype to
// show SuperDepth3D inside VR with full-sbs.
//
// Copied from 3Dmigoto version with HelixVision, but modified to remove all nvidia
// 3D Vision requirements.
//
// This is the base class for the vr objects, with subclasses
// for the DX11 case, to handle the variance in the texture
// structures being passed.  The output double-width texture to Katanga
// will remain as a DX11 object as Katanga will remain DX11, and using
// surface sharing, we can copy into that DX11 Texture 2D.

#include "vr.hpp"

#include "log.h"
#include "util.h"

// -----------------------------------------------------------------------------

vr::vr()
{
}

vr::~vr()
{
}

// -----------------------------------------------------------------------------

// Creates the file mapped IPC to share the gameSharedHandle with the VR/Unity/Katanga
// side, so that it can display the shared surface.  The only thing we need for this
// is the Handle, from which a shared surface is created.  The Handle is written
// into the _mapped_view here, and read in Katanga.

void vr::CreateFileMappedIPC()
{
    TCHAR szName[] = TEXT("Local\\KatangaMappedFile");

    mappedFile     = CreateFileMapping(
        INVALID_HANDLE_VALUE,  // use paging file
        NULL,                  // default security
        PAGE_READWRITE,        // read/write access
        0,                     // maximum object size (high-order DWORD)
        sizeof(UINT),          // maximum object size (low-order DWORD)
        szName);               // name of mapping object
    if (mappedFile == NULL)
    {
        LogInfo("vr: could not CreateFileMapping for VR IPC: %x\n", GetLastError());
        return;
    }
    mappedView = MapViewOfFile(
        mappedFile,           // handle to map file object
        FILE_MAP_ALL_ACCESS,  // read/write permission
        0,                    // No offset in file
        0,
        sizeof(UINT));  // Map full buffer
    if (mappedView == NULL)
    {
        LogInfo("vr: could not MapViewOfFile for VR IPC: %x\n", GetLastError());
        return;
    }

    LogInfo("vr: Mapped file created for VR IPC: %p -> %x\n", mappedView, *(UINT*)(mappedView));
}

void vr::ReleaseFileMappedIPC()
{
    LogInfo("vr: Unmap file for %p\n", mappedFile);
    if (mappedFile != NULL)
    {
        UnmapViewOfFile(mappedView);
        CloseHandle(mappedFile);
    }
}

//-----------------------------------------------------------

// Setup shared mutex, either side can have created it, because we don't
// know which will launch first.
// We will grab mutex to lock their drawing, whenever we are setting up
// the shared surface.  This is created only once during CaptureSetupMutex
// as a late binding.  Both sides call CreateMutex, so we don't need
// to verify which happens first.

void vr::CreateCaptureMutex()
{
    setupMutex = CreateMutex(nullptr, false, L"KatangaSetupMutex");

    LogInfo("vr: CreateMutex called: %p\n", setupMutex);

    if (setupMutex == NULL)
        LogInfo("vr: could not create KatangaSetupMutex: %x\n", GetLastError());
}

void vr::DisposeCaptureMutex()
{
    LogInfo("vr: CloseHandle on Mutex called: %p\n", setupMutex);

    if (setupMutex != NULL)
        CloseHandle(setupMutex);
}

// Used for blocking around the CopySubResourceRegion for updating the frame.
// Does not block contention, that seems to not be a problem, but it can help
// keep the game side and katanga in better sync, so that katanga is not starved.
//
// We should be OK using a 1 second wait here, if we cannot grab the mutex from the
// Katanga side in 1 second, something is definitely broken.

void vr::CaptureSetupMutex()
{
    DWORD waitResult;

    if (setupMutex == NULL)
        CreateCaptureMutex();

    LogDebug("-> CaptureSetupMutex mutex: %p\n", setupMutex);

    waitResult = WaitForSingleObject(setupMutex, 1000);
    if (waitResult != WAIT_OBJECT_0)
    {
        wchar_t info[512];
        DWORD   hr = GetLastError();
        swprintf_s(info, _countof(info), L"CaptureSetupMutex: WaitForSingleObject failed.\nwaitResult: 0x%x, err: 0x%x\n", waitResult, hr);
        LogInfoW(info);
    }

    LogDebug("  WaitForSingleObject mutex: %p, result: %x\n", setupMutex, waitResult);
}

// Release use of shared mutex, so the VR side can grab the mutex, and thus know that
// it can fetch the shared surface and use it to draw.  Normal operation is that the
// VR side grabs and releases the mutex for every frame, and is only blocked when
// we are setting up the graphics environment here, either as first run where this
// side creates the mutex as active and locked, or when Reset/Resize is called and we grab
// the mutex to lock out the VR side.

void vr::ReleaseSetupMutex()
{
    LogDebug("<- ReleaseSetupMutex mutex: %p\n", setupMutex);

    BOOL ok = ReleaseMutex(setupMutex);
    if (!ok)
    {
        DWORD hr = GetLastError();
        LogInfo("ReleaseSetupMutex failed, err: 0x%x\n", hr);
    }

    LogDebug("  ReleaseSetupMutex mutex: %p, result: %p\n", setupMutex, (ok ? "OK" : "FAIL"));
}

// -----------------------------------------------------------------------------

// When the DoubleTex is unloaded, our shared handle becomes invalid.  This can happen
// if they turn off the effect, but also when the game calls ResizeBuffers.  It will
// be rebuilt automatically when the CaptureVRFrame is next called. Setting gameSharedHandle
// to null, tells the Katanga side to switch to grey screen and stop any use of the old share.
//
// gameSharedHandle cannot be be properly disposed because it's not a real handle. More
// Microsoft genius APIs.

void vr::DestroySharedTexture()
{
    LogInfo("vr:DX11 DestroySharedTexture called. _shared_texture: %p,  gameSharedHandle: %p, _mapped_view: %p\n", sharedTexture, gameSharedHandle, mappedView);

    // Save possible prior usage to be disposed after we recreate.
    IUnknown* oldGameTexture = sharedTexture;

    // Tell Katanga it's gone, so it can drop its buffers.
    gameSharedHandle         = NULL;
    *(PUINT)(mappedView)     = PtrToUint(gameSharedHandle);

    if (oldGameTexture)
    {
        LogInfo("  Release stale _shared_texture:  %p\n", oldGameTexture);

        oldGameTexture->Release();
        sharedTexture = nullptr;
    }
}
