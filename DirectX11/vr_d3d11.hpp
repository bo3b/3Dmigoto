#pragma once

#include "vr.hpp"

#include <d3d11_1.h>

class vr_d3d11 : public vr
{
public:
    vr_d3d11(IDXGISwapChain* swapchain);
    ~vr_d3d11();

    void CreateSharedTexture(IUnknown* gameDoubleTex);
    void CaptureVRFrame(ID3D11Texture2D* doubleTex);

private:
    IDXGISwapChain* swapChain = nullptr;
};
