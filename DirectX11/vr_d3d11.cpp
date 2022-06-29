// This code is for the VR connection to HelixVision.
//
// It's not set up as a C++ object, because the wrapper objects can only be one
// level deep because of the COM connection. So subclasses don't work, because the
// vtable doesn't match.  Also, we need to call out to CaptureVRFrame from Present,
// and a subclass would not have the right location without duplicating code.
// Setting this up as static routines with file specific variables seems simplest.
//
// Keeping this in a separate file, as opposed to directly modifying HackerDXGI,
// because we might need to merge in future 3Dmigoto changes, and keeping the changes
// minimized there will improve the compatibility.  And keeps all this VR and IPC
// stuff in one clear spot.
//
// Copied from 3Dmigoto version with HelixVision, but modified to remove all nvidia
// 3D Vision requirements.  Backbuffer will be a SBS image.

#include "vr_d3d11.hpp"

#include "log.h"
#include "util.h"

#include <iomanip>

// ----------------------------------------------------------------------

vr_d3d11::vr_d3d11(IDXGISwapChain* swapchain)
{
    mSwapChain = swapchain;
    CreateFileMappedIPC();
}
vr_d3d11::~vr_d3d11()
{
    ReleaseFileMappedIPC();
}

// ----------------------------------------------------------------------
// For when we need to create the offscreen Texture2D for our stereo
// copy.  This is created when the CreateSwapChain is called, and also whenever
// ResizeBuffers is called, because we need to change our destination copy
// to always match what the game is drawing. Buffer width is already 2x game size,
// as it comes from SuperDepth doubleTex.
//
// This is the override of the virtual function, which is done here for the
// specific DX11 case, so that we can copy the DX11 backbuffer into this DX11
// shared texture.
//
// This will also rewrite the global gameSharedHandle with a new HANDLE as
// needed, and the Unity side is expected to notice a change and setup a new
// drawing texture as well.  This is thus polling on the Unity side, which is
// not ideal, but it is one call here to fetch the 4 byte HANDLE every 11ms.
// There does not appear to be a good way for this code to notify the C# code,
// although using a TriggerEvent with some C# interop might work.  We'll only
// do that work if this proves to be a problem.

void vr_d3d11::CreateSharedTexture()
{
    HRESULT       hr;
    IUnknown*     oldGameTexture = sharedTexture;
    ID3D11Device* pDevice        = nullptr;
    DXGI_FORMAT   format         = DXGI_FORMAT_UNKNOWN;
    UINT          width;
    UINT          height;

    LogInfo("vr::CreateSharedTexture called. _shared_texture: %p, gameSharedHandle: %p, _mapped_view: %p\n", sharedTexture, gameSharedHandle, mappedView);

    DXGI_SWAP_CHAIN_DESC chain_desc;
    mSwapChain->GetDesc(&chain_desc);
    width  = chain_desc.BufferDesc.Width * 2;
    height = chain_desc.BufferDesc.Height;
    format = chain_desc.BufferDesc.Format;

    //reinterpret_cast<ID3D11Texture2D*>(gameDoubleTex)->GetDesc(&desc);
    //reinterpret_cast<ID3D11Texture2D*>(gameDoubleTex)->GetDevice(&pDevice);

    LogInfo("  | DoubleTex                               |                                         |");
    LogInfo("  +-----------------------------------------+-----------------------------------------+");
    LogInfo("  | Width                                   | %s%d |\n", std::setw(39), width);
    LogInfo("  | Height                                  | %s%d |\n", std::setw(39), height);
    const char* format_string = TexFormatStr(format);
    if (format_string != "UNKNOWN")
        LogInfo("  | Format                                  | %s%S |\n", std::setw(39), format_string);
    else
        LogInfo("  | Format                                  | %s%d |\n", std::setw(39), format);
    LogInfo("  +-----------------------------------------+-----------------------------------------+");

    // Some games like TheSurge and Dishonored2 will specify a DXGI_FORMAT_R8G8B8A8_UNORM_SRGB
    // as their backbuffer.  This doesn't work for us because our output is going to the VR HMD,
    // and thus we get a doubled up sRGB/gamma curve, which makes it too dark, and the in-game
    // slider doesn't have enough range to correct.
    // If we get one of these sRGB formats, we are going to strip that and return the Linear
    // version instead, so that we avoid this problem.  This allows us to use Gamma for the Unity
    // app itself, which matches 90% of the games, and still handle these oddball games automatically.

    if (format == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB)
        format = DXGI_FORMAT_R8G8B8A8_UNORM;
    if (format == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB)
        format = DXGI_FORMAT_B8G8R8A8_UNORM;

    LogInfo("  | Final Format                            | %s | %s\n", std::setw(39), TexFormatStr(format));

    // This texture needs to use the Shared flag, so that we can share it to
    // another Device.  Because these are all DX11 objects, the share will work.

    D3D11_TEXTURE2D_DESC texture_2d_desc = {};
    texture_2d_desc.Width                = width;
    texture_2d_desc.Height               = height;
    texture_2d_desc.Format               = format;
    texture_2d_desc.ArraySize            = 1;
    texture_2d_desc.MipLevels            = 1;  // Not sure why but we need at least one level here.
    texture_2d_desc.SampleDesc.Count     = 1;
    texture_2d_desc.SampleDesc.Quality   = 0;
    texture_2d_desc.BindFlags |= D3D11_BIND_SHADER_RESOURCE;  // Must add bind flag, so SRV can be created in Unity.
    texture_2d_desc.BindFlags |= D3D11_BIND_RENDER_TARGET;    // Required when generating mips
    texture_2d_desc.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
    texture_2d_desc.MiscFlags |= D3D11_RESOURCE_MISC_SHARED;  // To be shared. maybe D3D11_RESOURCE_MISC_SHARED_KEYEDMUTEX is better
                                                              // But we never seem to see any contention between game and Katanga.
    hr = mSwapChain->GetDevice(__uuidof(ID3D11Device), reinterpret_cast<void**>(&pDevice));
    if (FAILED(hr))
        LogInfo("Fail to mSwapChain->GetDevice: %x\n", hr);

    hr = pDevice->CreateTexture2D(&texture_2d_desc, NULL, reinterpret_cast<ID3D11Texture2D**>(&sharedTexture));
    if (FAILED(hr))
        LogInfo("Fail to create shared stereo Texture: %x\n", hr);

    // Now create the HANDLE which is used to share surfaces.  This follows the model from:
    // https://docs.microsoft.com/en-us/windows/desktop/api/d3d11/nf-d3d11-id3d11device-opensharedresource

    IDXGIResource* pDXGIResource = NULL;
    hr                           = sharedTexture->QueryInterface(__uuidof(IDXGIResource), (LPVOID*)&pDXGIResource);
    {
        if (FAILED(hr))
            LogInfo("Fail to QueryInterface on shared surface", hr);

        hr = pDXGIResource->GetSharedHandle(&gameSharedHandle);
        if (FAILED(hr) || gameSharedHandle == NULL)
            LogInfo("Fail to pDXGIResource->GetSharedHandle: %x\n", hr);
    }
    pDXGIResource->Release();

    LogInfo("  Successfully created new DX11 _shared_texture: %p, new shared gameSharedHandle: &p\n", sharedTexture, gameSharedHandle);

    // Move that shared handle into the MappedView to IPC the Handle to Katanga.
    // The HANDLE is always 32 bit, even for 64 bit processes.
    // https://docs.microsoft.com/en-us/windows/win32/winprog64/interprocess-communication
    //
    // This magic line of code will fire off the Katanga side rebuilding of its drawing pipeline and surface.

    *(PUINT)(mappedView) = PtrToUint(gameSharedHandle);

    // If we already had created one, let the old one go.  We do it after the recreation
    // here fills in the prior globals, to avoid possible dead structure usage in the
    // Unity app.

    LogInfo("  Release stale _shared_texture: &p\n", oldGameTexture);
    if (oldGameTexture)
        oldGameTexture->Release();
}

// ----------------------------------------------------------------------

// Capture the double width texture and transfer the data across the MappedFileIPC to the VR app.
// We do the initialization check here at every frame so we can use a late-binding
// approach for the sharing of the data, which is more reliable.  This is called for every
// Present call.

void vr_d3d11::CaptureVRFrame(ID3D11ShaderResourceView* res_view_array)
{
    D3D11_TEXTURE2D_DESC desc;
    ID3D11Device*        pDevice    = nullptr;
    ID3D11DeviceContext* pContext   = nullptr;
    ID3D11Texture2D*     backBuffer = nullptr;
    ID3D11Resource*      pSrcResource;
    HRESULT              hr;

    // Create the shared texture at first Present, or whenever the gameSharedHandle is
    // zeroed out as part of a ResizeBuffers.
    if (gameSharedHandle == NULL)
        CreateSharedTexture();

    // Copy the current frame data from doubleTex texture into our shared texture.
    if (res_view_array != nullptr && sharedTexture != nullptr)
    {
        reinterpret_cast<ID3D11Texture2D*>(sharedTexture)->GetDesc(&desc);
        res_view_array->GetDevice(&pDevice);
        pDevice->GetImmediateContext(&pContext);
        res_view_array->GetResource(&pSrcResource);

        //D3D11_BOX leftEye  = {desc.Width / 2, 0, 0, desc.Width, desc.Height, 1};
        //D3D11_BOX rightEye = {0, 0, 0, desc.Width / 2, desc.Height, 1};

        // SBS needs eye swap to match 3D Vision R/L cross-eyed format of Katanga
        pContext->CopySubresourceRegion(reinterpret_cast<ID3D11Texture2D*>(sharedTexture), 0, 0, 0, 0, pSrcResource, 1, nullptr);               // right, uses subresource 1
        pContext->CopySubresourceRegion(reinterpret_cast<ID3D11Texture2D*>(sharedTexture), 0, desc.Width / 2, 0, 0, pSrcResource, 0, nullptr);  // left

        pSrcResource->Release();
        pContext->Release();
        pDevice->Release();
    }
}
