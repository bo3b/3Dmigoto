#pragma once

#include <d3d11_1.h>

class vr
{
public:
    vr();
    ~vr();

    void         CreateFileMappedIPC();
    void         ReleaseFileMappedIPC();

    void         CreateCaptureMutex();
    void         DisposeCaptureMutex();
    void         CaptureSetupMutex();
    void         ReleaseSetupMutex();

    virtual void CreateSharedTexture(IUnknown* game_texture) = 0;
    void         DestroySharedTexture();

protected:
    // For the IPC between the game here with Reshade enabled, and the Katanga VR.
    HANDLE    mappedFile       = NULL;
    LPVOID    mappedView       = nullptr;

    // The surface that we copy the current stereo game frame into. It is shared.
    // It starts as a Texture so that it is created stereo, and is shared
    // via file mapped IPC. This is IUnknown because we need to create shared surfaces
    // from each API.  On the Katanga side, it will just see the share.
    IUnknown* sharedTexture    = nullptr;

    // The gameSharedHandle is set always a 32 bit value, not a pointer.  Even for
    // x64 games, because Windows maps these.  Unity side will always use x32 value.
    // The gameSharedHandle is the shared reference to the actual _shared_texture.
    HANDLE    gameSharedHandle = NULL;

    // The Named Mutex to prevent the VR side from interfering with game side, during
    // the creation or reset of the graphic device.
    HANDLE    setupMutex       = NULL;
};
